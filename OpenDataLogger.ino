
#include <Arduino.h>
#include <WiFiS3.h>
#include <Arduino_LED_Matrix.h>
#include <EEPROM.h>
#include <math.h>
#include <FspTimer.h>
#include "DigitalTimestamp.h"

// Suporte SD compilado por omissao: detecta a presença no arranque.
// Sem cartão ou modulo, a aquisição continua em RAM e na Web.
#define ODL_ENABLE_SD 1
#define ODL_SD_CS_PIN 10
// Inicia automaticamente nova sessão, apenas se detectar um cartão válido.
#define ODL_SD_AUTOSTART 1
// RC2a: no application-driven WiFi STA reconnection during this trial.
// Restart the Arduino to reconnect manually after a genuine disconnection.
// The coprocessor may still autonomously reconnect; outside sketch control.
#ifndef ODL_WIFI_AUTO_RECOVERY
#define ODL_WIFI_AUTO_RECOVERY 0
#endif

// OpenDataLogger RC2i: boot FIFO protection, independent NTP retry, loss provenance.
#define ODL_FIRMWARE_VERSION "1.2.0"
// Hardware: Arduino UNO R4 WiFi
// Web, 8 canais configuraveis, ring buffer,
// EEPROM, simulacao, matriz LED e relogio.

// As credenciais sao mantidas num ficheiro local excluido do Git.
#include "arduino_secrets.h"
// By default use real SNTP/UDP rather than relying on the coprocessor's
// own clock being synchronised. Override ODL_NTP_SERVER in arduino_secrets.h.
// To recover the legacy coprocessor method define ODL_NTP_USE_COPROCESSOR.
#if !defined(ODL_NTP_SERVER) && !defined(ODL_NTP_USE_COPROCESSOR)
#define ODL_NTP_SERVER "pool.ntp.org"
#endif
#ifdef ODL_NTP_SERVER
#include <WiFiUdp.h>
#endif

// Configuracao compatível com ficheiros arduino_secrets.h de versões antigas.
// Para autorizar a mudança de Wi-Fi, adicionar neste ficheiro:
// #define ODL_WEB_ADMIN_KEY "uma-chave-forte-com-mais-de-12-caracteres"
#ifndef ODL_WEB_ADMIN_KEY
#define ODL_WEB_ADMIN_KEY "ALTERAR_CODIGO_ADMIN_FORTE"
#endif

// ---------- HARDWARE ----------
constexpr uint8_t CHANNELS = 8;
// UNO R4 WiFi: 32 KiB SRAM. RC2i doubled the 20-byte capture FIFO,
// causing the linker 8 KiB heap reservation to overlap the 1 KiB stack.
// Free 1024 bytes in the less-critical in-memory Web history, keeping
// the 128-frame IRQ FIFO and both 512B SD write / 1024B download buffers.
// Full history remains available on the SD card.
constexpr uint16_t HISTORY_BYTES = 3072;

const uint8_t channelPins[CHANNELS] = {
  A0, A1, A2, A3, A4, A5, 2, 3
};

enum ChannelType : uint8_t {
  OFF = 0,
  VOLTAGE = 1,
  NTC = 2,
  CURRENT = 3,
  POWER = 4,
  CUSTOM = 5,
  DIGITAL = 6
};

struct Channel {
  char name[20];
  char color[8];
  uint8_t type;
  uint8_t autoScale;

  float gain;
  float offset;
  float yMin;
  float yMax;

  float rFixed;
  float r25;
  float beta;
  float temperatureTrim;
};

#include "ChannelDefaults.h"

Channel channels[CHANNELS];

uint32_t sampleMs = 1000;
// Inicia a medir as entradas REAIS; DEMO e uma escolha explicita na Web.
bool simulation = false;
uint8_t matrixChannel = 0;

// ---------- ARMAZENAMENTO ----------
uint8_t history[HISTORY_BYTES];
uint8_t activeIds[CHANNELS];
uint8_t activeCount = 0;

uint8_t recordBytes = 4;
uint16_t capacity = 0;
uint16_t used = 0;
uint16_t head = 0;
uint32_t historyGeneration = 1;  // Distingue reinicios logicos do ring buffer.
// Instante da ultima composicao/calibracao: todos os canais recomeçam na
// mesma época de visualizacao, sem reinicializar as IRQ D2/D3.
uint32_t layoutEpochMs = 0;

uint16_t latest[CHANNELS] = { 0 };
uint32_t lastSampleMs = 0;

// O temporizador recolhe valores brutos num FIFO independente do HTTP.
// IMPORTANTE: analogRead() na ISR e experimental no core Renesas 1.6.0;
// validar na placa. ADC fica exclusivamente sob controlo da aquisicao.
// Nao usar Serial, String, WiFi, EEPROM ou renderBitmap na ISR.
// 128 frames = 127 usable slots (one slot distinguishes full/empty).
// At 100 ms this buffers ~12.7 s while WiFi.begin() blocks at boot.
constexpr uint8_t CAPTURE_QUEUE_SIZE = 128;
static_assert(CAPTURE_QUEUE_SIZE <= 255, "FIFO indices are uint8_t");
struct CaptureFrame {
  uint32_t timeMs;
  uint16_t values[CHANNELS];
};
CaptureFrame captureQueue[CAPTURE_QUEUE_SIZE];
volatile uint8_t captureWrite = 0;
volatile uint8_t captureRead = 0;
volatile uint32_t captureOverflows = 0;
// Snapshot at the end of setup, separating losses before HTTP is ready
// from new losses during HTTP requests, SD recording and downloads.
uint32_t bootQueueDrops = 0;
volatile uint32_t captureTicks = 0;
volatile uint32_t maxIrqIntervalErrorMs = 0;
volatile uint32_t skippedIrqPeriods = 0;
volatile uint32_t lastIrqMs = 0;
volatile uint8_t maxQueueDepth = 0;
volatile bool acquisitionTimerActive = false;
bool acquisitionTimerReady = false;
FspTimer acquisitionTimer;

uint16_t readChannel(uint8_t id, uint32_t now);
void captureTimerCallback(timer_callback_args_t *args);
void adaptiveReviewFrame(const CaptureFrame &frame);
void adaptiveService();
void stopTimedAcquisition();
void restartTimedAcquisition();
void clearCaptureQueue();
void consumeCaptureQueue();
void loadAdvancedSettings();
void saveAdvancedSettings();
void evaluateAlarms(uint32_t timestamp);
void processDigitalAlarmEvents();
void resetAlarms();
float calibratedNTC(uint8_t id,uint16_t raw);
void sdLogFrame(const CaptureFrame &frame);
void sdService();
void sdSetup();
void sdStop();
bool sdStart(bool preserveEdgeCursor=false);
void sdRotateIfNeeded();
void sdLogRateMarker(uint32_t rate,uint8_t reason);
void sdLogClockMarker(uint32_t epoch,uint32_t uptime,uint8_t source);
void sdRecoveryService();
void sdSerialDiagnosticService();
extern bool sdLogging;
extern bool sdResumePending;
void sendAdvancedStatus(Print &out);

// Instrumentacao: a amostragem e cooperativa, atrasos HTTP podem
// fazer perder instantes de aquisicao. Nao inventamos amostras.
uint32_t acquiredSamples = 0;
uint32_t missedSlots = 0;
uint32_t maxSampleLateMs = 0;
uint32_t lastSampleLateMs = 0;
uint32_t lastHttpUs = 0;
uint32_t maxHttpUs = 0;
uint32_t httpRequests = 0;
// Minimal HTTP timing profiler. Category identifiers are documented by
// TEST_PLAN_1.1.0_RC5_PT.md and decoded in the System tab.
uint8_t httpLastEndpoint=0;
uint8_t httpSlowEndpoint=0;
uint32_t httpLastHandlerUs=0;
uint32_t httpLastFlushUs=0;
uint32_t httpLastStopUs=0;
uint32_t httpMaxHandlerUs=0;
uint32_t httpMaxFlushUs=0;
uint32_t httpMaxStopUs=0;
uint32_t httpSlowRequests=0; // >2 seconds, excluding delegated CSV body transfer.
uint32_t httpSlowestMs=0;
uint32_t lastHttpActivityMs = 0; // A request was accepted: the link is usable.
uint32_t lastLoopGapMs = 0;
uint32_t maxLoopGapMs = 0;
uint32_t previousLoopMs = 0;

// Marcadores de arranque: tempos absolutos desde o reset (millis).
// Sem temporizadores adicionais nem escrita na EEPROM/SD.
uint32_t bootGptMs=0;
uint32_t bootWifiMs=0;
uint32_t bootClockMs=0;
uint32_t bootHttpReadyMs=0;
uint32_t bootSdInitMs=0;
uint32_t bootSdRecordingMs=0;
uint32_t bootFirstHttpMs=0;
uint8_t bootClockNtpOk=0;


// FASE 3: aquisicao continua ou captura por trigger.
// 0 = continuo; 1 = armado; 2 = a capturar pos-trigger; 3 = congelado.
volatile uint8_t triggerState = 0;
uint8_t triggerChannel = 6;    // D2 por defeito
uint8_t triggerCondition = 1;  // 1: subida, 2: descida, 3: superior, 4: inferior
float triggerLevel = 2.5f;     // unidade fisica do canal, para analogicos
uint32_t triggerPreMs = 5000UL;
uint32_t triggerPostMs = 5000UL;
uint32_t triggerTimeMs = 0;
uint16_t triggerPostCount = 0;
uint16_t triggerPostTarget = 0;
float triggerPrevValue = NAN;
volatile bool pendingDigitalTrigger = false;
volatile uint32_t pendingDigitalTimeMs = 0;

// Historico de transicoes independente das amostras analogicas.
// D2/D3 sao capturados por CHANGE, com a hora do evento.
// Circular de 128 transicoes, sobrescreve as mais antigas sem bloquear a ISR.
// Cada entrada ocupa 12 bytes; o envio Web e agrupado com /api/bin.
constexpr uint8_t DIGITAL_EVENT_CAPACITY = 128;
constexpr uint8_t DIGITAL_EVENT_BATCH = 32;
struct DigitalEdge {
  uint32_t sequence;
  uint32_t timeMs;
  uint16_t microPart; // fraccao aproximada de 1 ms, 0...999
  uint8_t channel;    // 6=D2, 7=D3
  uint8_t level;      // 0=OFF, 1=ON
};
DigitalEdge digitalEdges[DIGITAL_EVENT_CAPACITY];
volatile uint8_t digitalEdgeHead = 0;   // proxima posicao de escrita
volatile uint8_t digitalEdgeUsed = 0;
volatile uint32_t digitalEdgeSerial = 0;
volatile uint32_t digitalEdgeOverwritten = 0;
volatile uint32_t digitalTimestampUnaligned = 0;
volatile uint8_t digitalPrevious[2] = {0, 0};
uint32_t nextSimEdgeMs[2] = {0, 0};

void appendDigitalEdge(uint8_t id, uint8_t level,
                       uint32_t instantMs, uint16_t microPart) {
  DigitalEdge &e = digitalEdges[digitalEdgeHead];
  e.sequence = ++digitalEdgeSerial;
  e.timeMs = instantMs;
  e.microPart = microPart;
  e.channel = id;
  e.level = level;
  digitalEdgeHead = (uint8_t)((digitalEdgeHead + 1) % DIGITAL_EVENT_CAPACITY);
  if (digitalEdgeUsed < DIGITAL_EVENT_CAPACITY) ++digitalEdgeUsed;
  else ++digitalEdgeOverwritten;
}

void resetDigitalEdgeTracking() {
  noInterrupts();
  digitalEdgeHead = 0;
  digitalEdgeUsed = 0;
  // Nao repor digitalEdgeSerial: o browser reconhece a mudanca pela geracao.
  interrupts();
  const uint32_t now=millis();
  for (uint8_t index=0; index<2; ++index) {
    const uint32_t period = index == 0 ? 10000UL : 8000UL;
    const uint32_t onMs   = index == 0 ?  5000UL :  250UL;
    const uint32_t phase = now % period;
    digitalPrevious[index] = simulation
      ? (phase < onMs)
      : (digitalRead(channelPins[index+6]) == LOW);
    nextSimEdgeMs[index] = now + (phase < onMs ? onMs-phase : period-phase);
  }
}

void recordPhysicalEdge(uint8_t idx,uint32_t instantMs);
void observeAcEdge(uint8_t idx,uint32_t instantMs);

// Simulacao temporal exacta: mesmo que o loop atrase, recupera os
// flancos sintéticos que ocorreram, com a data devida, nao com a data
// tardia da leitura. O modo fisico usa as interrupcoes D2/D3.
void serviceSimulatedEdges(uint32_t now) {
  if (!simulation || triggerState == 3) return;
  // Intercalar os flancos de D2 e D3 pela sua data/hora, em vez de
  // criar todos os eventos de um canal antes dos do outro.
  for (uint8_t steps=0; steps<64; ++steps) {
    int8_t chosen=-1;
    for (uint8_t index=0; index<2; ++index) {
      if ((int32_t)(now-nextSimEdgeMs[index])<0) continue;
      if (chosen<0 || (int32_t)(nextSimEdgeMs[index]-nextSimEdgeMs[chosen])<0)
        chosen=index;
    }
    if (chosen<0) break;
    const uint8_t index=(uint8_t)chosen;
    const uint8_t id=index+6;
    const uint32_t period=index==0 ? 10000UL : 8000UL;
    const uint32_t onMs=index==0 ? 5000UL : 250UL;
    const uint32_t boundary=nextSimEdgeMs[index];
    const uint8_t level=!digitalPrevious[index];
    digitalPrevious[index]=level;
    nextSimEdgeMs[index]+=level ? onMs : (period-onMs);
    if(channels[id].type != DIGITAL) continue;
    appendDigitalEdge(id,level,boundary,0);
    recordPhysicalEdge(index,boundary);
    observeAcEdge(index,boundary);
    if(triggerState==1 && !pendingDigitalTrigger &&
       triggerChannel==id &&
       ((triggerCondition==1 && level)||(triggerCondition==2 && !level))) {
      pendingDigitalTimeMs=boundary;
      pendingDigitalTrigger=true;
    }
  }
}

// The implementations are included after AdvancedFeatures.h; these lightweight
// forward declarations keep the original ISR and ADC order intact.
void observeAcEdge(uint8_t idx,uint32_t instantMs);
void recordPhysicalEdge(uint8_t idx,uint32_t instantMs);
uint8_t acPresenceLevel(uint8_t idx,uint32_t atMs);
uint8_t digitalModeForChannel(uint8_t id);
uint8_t processedDigitalLevel(uint8_t idx,uint32_t atMs);
void digitalStateService(uint32_t now);  // FIX1: declaração antes da primeira chamada

void observeDigitalEdge(uint8_t id) {
  // Na simulacao, as transicoes sinteticas sao criadas por acquire().
  if (simulation || channels[id].type != DIGITAL || triggerState == 3) return;
  // ISR: sem Serial, sem memoria dinamica, sem servidor Web.
  const uint8_t idx = id - 6;
  const uint8_t level = (digitalRead(channelPins[id]) == LOW) ? 1 : 0;
  if (level == digitalPrevious[idx]) return;
  digitalPrevious[idx] = level;
  const uint32_t stampUs = micros();
  const DigitalTimestamp stamp = alignDigitalTimestamp(millis(),stampUs);
  if(!stamp.aligned)++digitalTimestampUnaligned;
  appendDigitalEdge(id,level,stamp.ms,stamp.subUs);
  recordPhysicalEdge(idx,stamp.ms);
  observeAcEdge(idx,stamp.ms);
  const uint32_t tms=stamp.ms;

  if (triggerState == 1 && !pendingDigitalTrigger &&
      triggerChannel == id &&
      ((triggerCondition == 1 && level) ||
       (triggerCondition == 2 && !level))) {
    pendingDigitalTimeMs = tms;
    pendingDigitalTrigger = true;
  }
}
void digitalIsrD2() { observeDigitalEdge(6); }
void digitalIsrD3() { observeDigitalEdge(7); }

// ---------- RELOGIO ----------
// 64-bit monotonic time is updated in loop; ISR timestamps remain 32-bit.
uint32_t epochAnchor = 0;
uint32_t millisAnchor = 0;
uint8_t clockSource = 0;
uint64_t uptimeExtendedMs=0;
uint64_t clockAnchorExtendedMs=0;
uint32_t previousUptimeTick=0;
void serviceExtendedTime(){
  const uint32_t now=millis();
  uptimeExtendedMs+=(uint32_t)(now-previousUptimeTick);
  previousUptimeTick=now;
}
uint32_t epochForSample(uint32_t sampleTimeMs){
  if(!clockSource || !epochAnchor)return 0;
  serviceExtendedTime();
  const uint32_t age=(uint32_t)(millis()-sampleTimeMs);
  const int64_t frameExtended=(int64_t)uptimeExtendedMs-(int64_t)age;
  const int64_t epoch=(int64_t)epochAnchor+(frameExtended-(int64_t)clockAnchorExtendedMs)/1000LL;
  return epoch>=1700000000LL && epoch<=4294967295LL?(uint32_t)epoch:0;
}
void setClockAnchor(uint32_t epoch,uint8_t source);
// 0: sem hora; 1: NTP; 2: navegador


// Lightweight in-RAM incident journal; persistence uses the existing CSV
// write buffer, NEVER SD I/O inside an ISR or in this function.
enum HealthCode : uint8_t {
  EV_BOOT=1, EV_SD_ON=2, EV_SD_OFF=3, EV_SD_FAIL=4,
  EV_WIFI_RETRY=5, EV_WIFI_OK=6, EV_CLOCK=7, EV_LAYOUT=8,
  EV_RATE=9, EV_FIFO_LOSS=10, EV_PRIOR_UNCLEAN=11, EV_SLOW_HTTP=12
};
constexpr uint8_t HEALTH_EVENTS=32;
struct HealthEvent{uint32_t seq,timeMs;int32_t detail;uint8_t code;};
HealthEvent healthEvents[HEALTH_EVENTS]={};
uint8_t healthNext=0;
uint32_t healthSerial=0;
uint32_t healthOverwrites=0;
uint32_t healthSavedSeq=0;
void healthEvent(uint8_t code,int32_t detail=0){
  HealthEvent &e=healthEvents[healthNext];
  e.seq=++healthSerial;e.timeMs=millis();e.detail=detail;e.code=code;
  healthNext=(uint8_t)((healthNext+1)%HEALTH_EVENTS);
  if(healthSerial>HEALTH_EVENTS)++healthOverwrites;
}
void setClockAnchor(uint32_t epoch,uint8_t source){
  if(epoch<1700000000UL)return;
  serviceExtendedTime();
  epochAnchor=epoch;
  millisAnchor=millis();
  clockAnchorExtendedMs=uptimeExtendedMs;
  clockSource=source;
  healthEvent(EV_CLOCK,(int32_t)source);
  // If a CSV was opened without time, preserve this anchor as a marker.
  // Older unknown-time rows are NEVER retrospectively dated.
  sdLogClockMarker(epoch,millisAnchor,source);
}

// ---------- REDE E MATRIZ ----------
WiFiServer server(80);
bool usingAccessPoint = false;
// Cooperative STA recovery. These counters are diagnostic; WiFi.begin()
// itself may still block in the WiFiS3 firmware, so no hard real-time claim.
uint32_t wifiRecoveryAttempts=0;
uint32_t wifiRecoveries=0;
uint32_t wifiUnhealthySinceMs=0;
uint32_t wifiLastRecoveryAttemptMs=0;
uint32_t wifiLastGoodMs=0;
bool wifiLinkPreviouslyHealthy=false;
bool wifiLinkHealthy=false;
uint8_t wifiNextNetwork=0;
// Separate AP fallback recovery from the deliberately disabled STA link
// recovery experiment. Only one STA attempt per AP recovery interval.
#ifndef ODL_AP_STA_RECOVERY
#define ODL_AP_STA_RECOVERY 1
#endif
constexpr uint32_t ODL_AP_RETRY_INTERVAL_MS=120000UL;
uint32_t wifiApEnteredMs=0;
uint32_t wifiApLastAttemptMs=0;
uint16_t wifiBootLastBeginDurationMs=0;
uint8_t wifiBootAttempts=0;
uint8_t wifiBootLastStatus=WL_IDLE_STATUS;
uint16_t wifiApRetryAttempts=0;
uint16_t wifiApRecoveries=0;

ArduinoLEDMatrix matrix;

// Matriz 12 x 8: as mesmas fontes temporizadas utilizadas na Web.
// Analogicos: historico circular da aquisicao GPT.
// Digitais: historico de transicoes D2/D3 (tambem em modo simulacao).
// Nao criamos um segundo historico a partir de latest[]: essa era
// a causa do atraso e do desaparecimento intermitente dos impulsos.
uint32_t matrixWindowMs = 10000UL;
constexpr uint32_t MATRIX_RENDER_MS = 40UL;
constexpr uint8_t MATRIX_W = 12;
constexpr uint8_t MATRIX_H = 8;
uint8_t matrixTrackedChannel = 255;
uint8_t matrixTrackedType = 255;
uint32_t lastMatrixRenderMs = 0;

// ---------- EEPROM ----------
constexpr uint32_t SETTINGS_MAGIC = 0x4F444C33;
constexpr uint16_t SETTINGS_VERSION = 3;

struct StoredSettings {
  uint32_t magic;
  uint16_t version;
  uint32_t rate;
  Channel channel[CHANNELS];
};

// ---------- CONFIGURACAO ----------
void defaults() {
  // So o perfil inicial; nunca substitui uma configuracao EEPROM valida.
  memcpy(channels, ODL_DEFAULT_CHANNELS, sizeof(channels));
  sampleMs = 1000;
}

void loadSettings() {
  StoredSettings s = {};
  EEPROM.get(0, s);

  if (s.magic != SETTINGS_MAGIC || s.version != SETTINGS_VERSION || s.rate < 100 || s.rate > 10000) {
    defaults();
    return;
  }

  for (uint8_t i = 0; i < CHANNELS; i++) {
    const Channel &c = s.channel[i];

    if (c.type > DIGITAL || (i >= 6 && c.type != OFF && c.type != DIGITAL) || c.name[19] != '\0' || c.color[7] != '\0' || !isfinite(c.gain) || !isfinite(c.beta)) {
      defaults();
      return;
    }
  }

  memcpy(channels, s.channel, sizeof(channels));
  sampleMs = s.rate;
}

void saveSettings() {
  StoredSettings s = {};
  s.magic = SETTINGS_MAGIC;
  s.version = SETTINGS_VERSION;
  s.rate = sampleMs;

  memcpy(s.channel, channels, sizeof(channels));
  EEPROM.put(0, s);
  saveAdvancedSettings();
}

// Configurar apenas A0..A5. D2/D3 têm IRQ ativa; chamar pinMode()
// nesses pinos depois de attachInterrupt() remove IRQ_ENABLE no core Renesas.
void configurePins() {
  for (uint8_t i=0; i<6; ++i) pinMode(channelPins[i],INPUT);
}

// Só no arranque, antes de instalar as interrupções.
void configureDigitalInputs() {
  for(uint8_t i=6; i<CHANNELS; ++i)
    pinMode(channelPins[i],channels[i].type==DIGITAL?INPUT_PULLUP:INPUT);
}

// Reconfigurar o IRQ exclusivamente quando o PRÓPRIO canal digital muda.
void configureDigitalInterrupt(uint8_t id) {
  if(id<6 || id>=CHANNELS) return;
  const uint8_t pin=channelPins[id];
  detachInterrupt(digitalPinToInterrupt(pin));
  pinMode(pin,channels[id].type==DIGITAL?INPUT_PULLUP:INPUT);
  if(channels[id].type==DIGITAL){
    if(id==6) attachInterrupt(digitalPinToInterrupt(pin),digitalIsrD2,CHANGE);
    else attachInterrupt(digitalPinToInterrupt(pin),digitalIsrD3,CHANGE);
  }
}

// Reserva automatica por numero de canais.
// Cada registo: timestamp 4 bytes +
// 2 bytes por canal activo.
void rebuildHistory(bool preserveDigitalEdges=false) {
  // Um ficheiro SD tem lista fixa de canais; nao mudar o formato a meio.
  if(sdLogging){sdStop();sdResumePending=true;}
  ++historyGeneration;
  layoutEpochMs = millis();
  activeCount = 0;

  for (uint8_t i = 0; i < CHANNELS; i++) {
    if (channels[i].type != OFF) {
      activeIds[activeCount++] = i;
    }
  }

  recordBytes = 4 + activeCount * 2;
  capacity = activeCount
               ? HISTORY_BYTES / recordBytes
               : 0;

  head = 0;
  used = 0;
  memset(latest, 0, sizeof(latest));
  matrixTrackedChannel = 255;  // Reconstruir plot se mudar configuracao/simulacao.
  triggerState = 0;   // Mudanca da disposicao invalida captura anterior.
  pendingDigitalTrigger = false;
  configurePins(); // somente canais ANALOGICOS; preservar IRQ de D2/D3
  resetAlarms();
  healthEvent(EV_LAYOUT,(int32_t)historyGeneration);
  if(!preserveDigitalEdges) resetDigitalEdgeTracking();
}

// ---------- AQUISICAO ----------
// Sinusoide de demonstracao A1 por tabela pre-calculada (64 pontos).
// Sem sinf() na interrupcao GPT: custo curto e previsivel.
static const uint16_t ODL_SINE_64[64] = {
  2048, 2239, 2428, 2614, 2794, 2967, 3131, 3285,
  3427, 3555, 3669, 3768, 3850, 3914, 3961, 3989,
  3998, 3989, 3961, 3914, 3850, 3768, 3669, 3555,
  3427, 3285, 3131, 2967, 2794, 2614, 2428, 2239,
  2048, 1857, 1668, 1482, 1302, 1129, 965, 811,
  669, 541, 427, 328, 246, 182, 135, 107,
  98, 107, 135, 182, 246, 328, 427, 541,
  669, 811, 965, 1129, 1302, 1482, 1668, 1857
};
uint16_t simulatedRaw(uint8_t id, uint32_t now) {
  if (id == 1) {
    // 9,5 s por periodo: interpolacao linear de amostras da LUT.
    const uint32_t duration=9500UL;
    const uint32_t position=(now%duration)*64UL;
    const uint8_t index=(uint8_t)(position/duration);
    const uint32_t fraction=position%duration;
    const int32_t left=ODL_SINE_64[index];
    const int32_t delta=(int32_t)ODL_SINE_64[(index+1U)&63U]-left;
    return (uint16_t)(left+delta*(int32_t)fraction/(int32_t)duration);
  }
  if (id == 6) {
    return (now % 10000UL) < 5000UL;
  }

  if (id == 7) {
    return (now % 8000UL) < 250UL;
  }

  uint32_t period = 8000UL + id * 1500UL;
  uint32_t phase = now % period;
  uint32_t half = period / 2;

  uint32_t triangle = phase < half
                        ? phase * 4000UL / half
                        : (period - phase) * 4000UL / half;

  return 48 + triangle;
}

uint16_t readChannel(uint8_t id, uint32_t now) {
  if (simulation) {
    return simulatedRaw(id, now);
  }

  if (channels[id].type == DIGITAL) {
    if(id>=6 && digitalModeForChannel(id)!=0)
      return processedDigitalLevel(id-6,now);
    return digitalRead(channelPins[id]) == LOW;
  }

  return analogRead(channelPins[id]);
}

float temperature(uint8_t id, uint16_t raw);

float sampleValue(uint8_t id, uint16_t raw) {
  const Channel &ch = channels[id];
  if (ch.type == DIGITAL) return raw ? 1.0f : 0.0f;
  if (ch.type == NTC) return temperature(id, raw);
  return (raw * (5.0f / 4095.0f)) * ch.gain + ch.offset;
}

void activateTrigger(uint32_t momentMs) {
  if (triggerState != 1) return;
  ++historyGeneration;
  triggerTimeMs = momentMs;
  triggerState = 2;
  triggerPostCount = 0;

  // Historico circular: retira apenas as amostras anteriores em excesso.
  const uint16_t requestedPost =
      (uint16_t)((triggerPostMs + sampleMs - 1) / sampleMs);
  triggerPostTarget = min((uint16_t)(capacity > 0 ? capacity - 1 : 0),
                          requestedPost);
  const uint16_t maxPre = capacity > triggerPostTarget
      ? capacity - triggerPostTarget : 0;
  const uint16_t requestedPre =
      (uint16_t)((triggerPreMs + sampleMs - 1) / sampleMs);
  used = min(used, min(maxPre, requestedPre));
  if (triggerPostTarget == 0) triggerState = 3;
}

void armTrigger() {
  ++historyGeneration;
  noInterrupts();
  pendingDigitalTrigger = false;
  interrupts();
  head = 0;
  used = 0;
  noInterrupts();
  digitalEdgeHead = 0;
  digitalEdgeUsed = 0;
  interrupts();
  triggerPostCount = 0;
  triggerTimeMs = 0;
  triggerPrevValue = NAN;
  lastSampleMs = millis();
  triggerState = 1;
}

void servicePendingTrigger() {
  if (triggerState != 1) return;
  uint32_t moment = 0;
  bool pending = false;
  noInterrupts();
  if (pendingDigitalTrigger) {
    moment = pendingDigitalTimeMs;
    pendingDigitalTrigger = false;
    pending = true;
  }
  interrupts();
  if (pending) activateTrigger(moment);
}

// ISR: executa-se mesmo quando o servidor HTTP bloqueia o loop().
// So faz ADC/GPIO e coloca amostras brutas em RAM. A ISR digital continua
// independente. Se o FIFO encher, descartamos a amostra nova e contabilizamos.
void captureTimerCallback(timer_callback_args_t *args) {
  (void)args;
  if (!acquisitionTimerActive || triggerState == 3 || activeCount == 0) return;
  const uint32_t now = millis();
  if (lastIrqMs) {
    const uint32_t elapsed = now - lastIrqMs;
    const uint32_t err = elapsed > sampleMs ? elapsed - sampleMs : sampleMs - elapsed;
    if (err > maxIrqIntervalErrorMs) maxIrqIntervalErrorMs = err;
    if (elapsed >= sampleMs * 2UL) skippedIrqPeriods += elapsed/sampleMs - 1;
  }
  lastIrqMs = now;
  ++captureTicks;

  const uint8_t next = (uint8_t)((captureWrite+1) % CAPTURE_QUEUE_SIZE);
  if (next == captureRead) {
    ++captureOverflows;
    return;
  }
  CaptureFrame &frame = captureQueue[captureWrite];
  frame.timeMs = now;
  for (uint8_t n = 0; n < activeCount; ++n) {
    frame.values[n] = readChannel(activeIds[n], now);
  }
  captureWrite = next; // Publicar a frame so depois da copia completa.
  const uint8_t depth = (uint8_t)((captureWrite+CAPTURE_QUEUE_SIZE-captureRead)%CAPTURE_QUEUE_SIZE);
  if (depth > maxQueueDepth) maxQueueDepth = depth;
}

void clearCaptureQueue() {
  noInterrupts();
  captureRead = captureWrite;
  lastIrqMs = 0;
  interrupts();
}

void stopTimedAcquisition() {
  acquisitionTimerActive = false;
  if (acquisitionTimerReady) acquisitionTimer.stop();
}

void restartTimedAcquisition() {
  clearCaptureQueue();
  if (!acquisitionTimerReady) return;
  // set_frequency so e chamado depois de begin/open (core 1.6.0).
  if (!acquisitionTimer.set_frequency(1000.0f/(float)sampleMs)) {
    acquisitionTimerReady = false;
    return;
  }
  lastIrqMs = 0;
  acquisitionTimerActive = true;
  if (!acquisitionTimer.start()) {
    acquisitionTimerActive = false;
    acquisitionTimerReady = false;
  }
}

void setupTimedAcquisition() {
  uint8_t type = GPT_TIMER;
  const int8_t timerIndex = FspTimer::get_available_timer(type);
  if (timerIndex < 0 ||
      !acquisitionTimer.begin(TIMER_MODE_PERIODIC, type, (uint8_t)timerIndex,
                             1000.0f/(float)sampleMs, 0.0f, captureTimerCallback) ||
      !acquisitionTimer.setup_overflow_irq(9) ||
      !acquisitionTimer.open()) {
    acquisitionTimerReady = false;
    Serial.println("Aviso: sem timer GPT; aquisicao cooperativa de reserva");
    return;
  }
  acquisitionTimerReady = true;
  restartTimedAcquisition();
  Serial.println("Aquisicao temporizada GPT iniciada");
}

void commitFrame(const CaptureFrame &frame) {
  if (!capacity || triggerState == 3) return;
  const uint32_t now = frame.timeMs;
  uint8_t *p = history + head * recordBytes;
  memcpy(p, &now, 4);
  p += 4;

  for (uint8_t n = 0; n < activeCount; n++) {
    uint8_t id = activeIds[n];
    uint16_t raw = frame.values[n];

    if (triggerState == 1 && id == triggerChannel &&
        id < 6 && (triggerCondition == 3 || triggerCondition == 4)) {
      float value = sampleValue(id, raw);
      if (isfinite(value) && isfinite(triggerPrevValue)) {
        if ((triggerCondition == 3 &&
             triggerPrevValue <= triggerLevel && value > triggerLevel) ||
            (triggerCondition == 4 &&
             triggerPrevValue >= triggerLevel && value < triggerLevel)) {
          pendingDigitalTimeMs = now;
          pendingDigitalTrigger = true;
        }
      }
      triggerPrevValue = value;
    }
    latest[id] = raw;
    memcpy(p, &raw, 2);
    p += 2;
  }

  head = (head + 1) % capacity;
  if (used < capacity) ++used;
  ++acquiredSamples;
  sdLogFrame(frame);
  adaptiveReviewFrame(frame);
  evaluateAlarms(now);

  // O trigger analogico detectado nesta amostra inclui a amostra de disparo.
  if (triggerState == 1 && pendingDigitalTrigger) {
    uint32_t moment = pendingDigitalTimeMs;
    pendingDigitalTrigger = false;
    activateTrigger(moment);
  } else if (triggerState == 2) {
    if (++triggerPostCount >= triggerPostTarget) triggerState = 3;
  }
}

// Utilizado apenas antes de ligar o temporizador ou com ele parado.
void acquire() {
  CaptureFrame frame = {};
  frame.timeMs = millis();
  for (uint8_t n=0; n<activeCount; ++n)
    frame.values[n] = readChannel(activeIds[n], frame.timeMs);
  commitFrame(frame);
}

void consumeCaptureQueue() {
  // A aquisicao tem prioridade sobre a renderizacao e o HTTP.
  // Copiamos cada frame numa secção critica de ~20 bytes.
  CaptureFrame frame;
  for (uint8_t n=0; n<CAPTURE_QUEUE_SIZE; ++n) {
    bool hasFrame=false;
    noInterrupts();
    if (captureRead != captureWrite) {
      frame = captureQueue[captureRead];
      captureRead = (uint8_t)((captureRead+1)%CAPTURE_QUEUE_SIZE);
      hasFrame=true;
    }
    interrupts();
    if (!hasFrame) break;
    if (triggerState != 3) commitFrame(frame);
  }
}


// Adaptive acquisition: explicitly enabled, never auto-enabled on boot.
// A baseline interval is shortened after a measured analog step or D2/D3
// interrupt, and returns after the hold interval. Existing pre-event rows
// remain at the baseline cadence; no retroactive high-rate samples exist.
struct AdaptiveState {
  bool enabled=false,bursting=false,pending=false;
  uint32_t baselineMs=1000,fastMs=250,holdMs=10000,thresholdRaw=40;
  uint32_t lastEventMs=0,lastRateChangeMs=0,lastEdgeSerial=0;
  uint32_t transitions=0;
  bool primed[6] = {false,false,false,false,false,false};
  uint16_t lastRaw[6] = {};
} adaptive;
void adaptiveReviewFrame(const CaptureFrame &frame){
  if(!adaptive.enabled||triggerState!=0)return;
  bool change=false;
  for(uint8_t i=0;i<activeCount;++i){
    const uint8_t id=activeIds[i];
    if(id>=6)continue;
    const uint16_t raw=frame.values[i];
    if(adaptive.primed[id]){
      const uint16_t old=adaptive.lastRaw[id];
      const uint16_t delta=raw>old?raw-old:old-raw;
      if(delta>=adaptive.thresholdRaw)change=true;
    }
    adaptive.lastRaw[id]=raw;adaptive.primed[id]=true;
  }
  if(change){adaptive.pending=true;adaptive.lastEventMs=frame.timeMs;}
}
void adaptiveService(){
  if(!adaptive.enabled||triggerState!=0)return;
  uint32_t serial;
  noInterrupts();serial=digitalEdgeSerial;interrupts();
  if(serial!=adaptive.lastEdgeSerial){
    adaptive.lastEdgeSerial=serial;
    adaptive.pending=true;
    adaptive.lastEventMs=millis();
  }
  const uint32_t now=millis();
  const bool wantBurst=adaptive.pending||
    (adaptive.bursting&&(uint32_t)(now-adaptive.lastEventMs)<adaptive.holdMs);
  if(wantBurst==adaptive.bursting){adaptive.pending=false;return;}
  // Avoid rapid timer reconfiguration and preserve priority for a backed-up FIFO.
  if(adaptive.lastRateChangeMs && (uint32_t)(now-adaptive.lastRateChangeMs)<500UL)return;
  if(!acquisitionTimerReady)return;
  // No FIFO frames are dropped intentionally: stop the timer, drain, rearm.
  stopTimedAcquisition();
  consumeCaptureQueue();
  const uint32_t newRate=wantBurst?adaptive.fastMs:adaptive.baselineMs;
  sampleMs=newRate;
  restartTimedAcquisition();
  if(!acquisitionTimerReady){
    adaptive.enabled=false;adaptive.bursting=false;
    healthEvent(EV_SD_FAIL,-3);return;
  }
  adaptive.bursting=wantBurst;
  adaptive.pending=false;
  adaptive.lastRateChangeMs=millis();
  ++adaptive.transitions;
  healthEvent(EV_RATE,(int32_t)newRate);
  sdLogRateMarker(newRate,adaptive.bursting?1:0);
}

void getRecord(uint16_t index,
               uint32_t &timestamp,
               uint16_t values[]) {
  uint16_t slot =
    (head + capacity - used + index) % capacity;

  const uint8_t *p =
    history + slot * recordBytes;

  memcpy(&timestamp, p, 4);
  p += 4;

  for (uint8_t n = 0; n < activeCount; n++) {
    memcpy(&values[n], p, 2);
    p += 2;
  }
}

// ---------- TEMPERATURA NTC ----------
// NTC ligada entre ADC e GND;
// resistencia fixa entre +5V e ADC.
float temperature(uint8_t id, uint16_t raw) {
  return calibratedNTC(id,raw);
}

// ---------- LED MATRIX: mesma base temporal da Web ----------
// O eixo temporal tem 12 colunas e 8 niveis; um impulso mais curto que
// uma coluna ocupa uma coluna, sem piscar devido a reamostragem tardia.
// A Web e a matriz usam as mesmas amostras / os mesmos flancos.
void getRecord(uint16_t index, uint32_t &timestamp, uint16_t values[]);

void resetMatrixTrace(uint32_t now) {
  matrixTrackedChannel = matrixChannel;
  matrixTrackedType = channels[matrixChannel].type;
  lastMatrixRenderMs = now - MATRIX_RENDER_MS;
}

void matrixPixel(uint8_t img[8][12], int x, int y) {
  if (x >= 0 && x < MATRIX_W && y >= 0 && y < MATRIX_H) img[y][x] = 1;
}

int matrixY(float v, float lo, float hi) {
  if (!(hi > lo)) return 4;
  const float position = (v - lo) / (hi - lo);
  return constrain((int)lroundf((1.0f - position) * 7.0f), 0, 7);
}

void matrixVertical(uint8_t img[8][12], int x, int y1, int y2) {
  if (y1 > y2) { int t=y1; y1=y2; y2=t; }
  for (int y=y1; y<=y2; ++y) matrixPixel(img,x,y);
}

void matrixLine(uint8_t img[8][12], int x1, int y1, int x2, int y2) {
  int dx=abs(x2-x1), sx=(x1<x2)?1:-1;
  int dy=-abs(y2-y1), sy=(y1<y2)?1:-1;
  int err=dx+dy;
  for(;;){
    matrixPixel(img,x1,y1);
    if(x1==x2 && y1==y2)break;
    const int e2=2*err;
    if(e2>=dy){err+=dy;x1+=sx;}
    if(e2<=dx){err+=dx;y1+=sy;}
  }
}

int matrixColumn(uint32_t t, uint32_t start) {
  const uint32_t offset=t-start;
  if(offset>=matrixWindowMs) return MATRIX_W-1;
  return constrain((int)((uint64_t)offset*MATRIX_W/matrixWindowMs),0,MATRIX_W-1);
}

// Estados digitais: reproduzir a forma de onda com os flancos exactos.
// Cada evento e copiado com interrupcoes desactivadas por poucos ciclos.
void drawMatrixDigital(uint8_t img[8][12], uint8_t id,
                       uint32_t start, uint32_t end) {
  const uint8_t idx=id-6;
  uint8_t snapHead,snapUsed,currentLevel;
  uint32_t snapSerial;
  noInterrupts();
  snapHead=digitalEdgeHead;
  snapUsed=digitalEdgeUsed;
  snapSerial=digitalEdgeSerial;
  currentLevel=digitalPrevious[idx];
  interrupts();

  // Encontrar o estado no inicio da janela: ultimo flanco anterior ou
  // estado oposto ao primeiro flanco posterior, se o anterior expirou.
  uint8_t initial=currentLevel;
  bool seenBefore=false, seenAfter=false;
  for(uint8_t i=0;i<snapUsed;++i){
    const uint8_t pos=(uint8_t)((snapHead+DIGITAL_EVENT_CAPACITY-snapUsed+i)%DIGITAL_EVENT_CAPACITY);
    DigitalEdge e;
    noInterrupts();e=digitalEdges[pos];interrupts();
    if((int32_t)(e.sequence-snapSerial)>0 || e.channel!=id)continue;
    if((int32_t)(e.timeMs-start)<0) {initial=e.level;seenBefore=true;}
    else if(!seenBefore && !seenAfter && (int32_t)(end-e.timeMs)>=0){
      initial=(uint8_t)!e.level;seenAfter=true;
    }
  }

  uint8_t level=initial;
  int previousX=0;
  for(uint8_t i=0;i<snapUsed;++i){
    const uint8_t pos=(uint8_t)((snapHead+DIGITAL_EVENT_CAPACITY-snapUsed+i)%DIGITAL_EVENT_CAPACITY);
    DigitalEdge e;
    noInterrupts();e=digitalEdges[pos];interrupts();
    if((int32_t)(e.sequence-snapSerial)>0 || e.channel!=id)continue;
    if((int32_t)(e.timeMs-start)<0 || (int32_t)(end-e.timeMs)<0)continue;
    const int x=matrixColumn(e.timeMs,start);
    const int y=level?0:7;
    for(int xx=previousX;xx<=x;++xx)matrixPixel(img,xx,y);
    if(level!=e.level)matrixVertical(img,x,0,7);
    level=e.level;
    previousX=x;
  }
  for(int x=previousX;x<MATRIX_W;++x)matrixPixel(img,x,level?0:7);
}

// Analogicos: utilizar apenas as amostras com timestamp do historico
// principal; nunca a variavel latest[] lida num instante posterior.
// Mostrador analogico com 1 pixel por coluna. As amostras REAIS sao
// agregadas por coluna; lacunas interiores sao interpoladas apenas para
// apresentacao na matriz. O historico/CSV permanece sempre sem filtragem.
// Isto evita o ziguezague produzido pelo algoritmo Bresenham quando
// duas amostras vizinhas saltam varios dos apenas 8 niveis verticais.
void drawMatrixAnalog(uint8_t img[8][12],uint8_t id,
                      uint32_t start,uint32_t end) {
  int position=-1;
  for(uint8_t k=0;k<activeCount;++k)
    if(activeIds[k]==id){position=k;break;}
  if(position<0 || !used)return;
  float sum[MATRIX_W]={};
  uint16_t amount[MATRIX_W]={};
  float values[MATRIX_W]={};
  bool valid[MATRIX_W]={};
  uint16_t raw[CHANNELS];
  for(int i=(int)used-1;i>=0;--i){
    uint32_t t;
    getRecord((uint16_t)i,t,raw);
    if((int32_t)(t-start)<0)break;
    if((int32_t)(end-t)<0)continue;
    const int x=matrixColumn(t,start);
    const float v=sampleValue(id,raw[position]);
    if(!isfinite(v))continue;
    sum[x]+=v;
    ++amount[x];
  }
  int first=-1,last=-1;
  for(int x=0;x<MATRIX_W;++x){
    if(!amount[x])continue;
    values[x]=sum[x]/(float)amount[x];
    valid[x]=true;
    if(first<0)first=x;
    last=x;
  }
  if(first<0)return;
  // Preencher apenas os intervalos entre colunas com dados reais,
  // sem inventar amostras antes/depois do intervalo medido.
  int prev=first;
  for(int x=first+1;x<=last;++x){
    if(!valid[x])continue;
    if(x>prev+1){
      const float a=values[prev],b=values[x];
      for(int k=prev+1;k<x;++k){
        values[k]=a+(b-a)*(float)(k-prev)/(float)(x-prev);
        valid[k]=true;
      }
    }
    prev=x;
  }
  float lo=INFINITY, hi=-INFINITY;
  for(int x=first;x<=last;++x){
    if(!valid[x])continue;
    lo=min(lo,values[x]);hi=max(hi,values[x]);
  }
  const Channel &ch=channels[id];
  if(!ch.autoScale && isfinite(ch.yMin) && isfinite(ch.yMax) && ch.yMax>ch.yMin){
    lo=ch.yMin;hi=ch.yMax;
  }else if(hi-lo<0.0001f){
    lo-=0.5f;hi+=0.5f;
  }
  // Uma unica celula por coluna para os analogicos; flancos digitais
  // continuam a usar tracos verticais em drawMatrixDigital().
  for(int x=first;x<=last;++x)
    if(valid[x])matrixPixel(img,x,matrixY(values[x],lo,hi));
}

void drawMatrixTrace(uint32_t now) {
  uint8_t img[8][12]={};
  const uint8_t id=matrixChannel;
  if(id>=CHANNELS || channels[id].type==OFF){
    matrix.renderBitmap(img,8,12);return;
  }
  uint32_t end=now;
  if(triggerState==3){
    // Captura congelada: a matriz nao deve continuar a deslocar os
    // dados depois de terminar a aquisicao por trigger.
    if(used){
      uint16_t values[CHANNELS];
      getRecord(used-1,end,values);
    } else if(triggerTimeMs) end=triggerTimeMs;
  }
  const uint32_t start=end-matrixWindowMs;
  if(channels[id].type==DIGITAL)drawMatrixDigital(img,id,start,end);
  else drawMatrixAnalog(img,id,start,end);
  matrix.renderBitmap(img,8,12);
}

void serviceMatrix(uint32_t now) {
  if(matrixChannel>=CHANNELS)return;
  if(matrixTrackedChannel!=matrixChannel ||
     matrixTrackedType!=channels[matrixChannel].type)resetMatrixTrace(now);
  if((uint32_t)(now-lastMatrixRenderMs)>=MATRIX_RENDER_MS){
    lastMatrixRenderMs=now;
    drawMatrixTrace(now);
  }
}

// Durante respostas Web extensas, manter a matriz responsiva.
// Nao altera o historico durante a transferencia binaria em curso.
void serviceMatrixDuringHttp() { serviceMatrix(millis()); }

// Na transferencia inicial do HTML podemos descarregar a FIFO entre blocos.
void serviceBackgroundDuringPage() {
  const uint32_t now=millis();
  serviceSimulatedEdges(now);
  digitalStateService(now);
  processDigitalAlarmEvents();
  servicePendingTrigger();
  if(acquisitionTimerReady)consumeCaptureQueue();
  // HTTP transfers must not starve SD flushes or digital-edge journaling.
  // This is invoked only outside ISRs and not from within sdService().
  sdService();
  serviceMatrix(now);
}

// Print com buffer: milhares de print() curtos para o modulo WiFiS3
// passam a escritas de blocos. A resposta Web permanece em streaming,
// sem copiar o JSON inteiro para RAM.
void headers(Print &c,const char *contentType);
class BufferedHttpPrint : public Print {
public:
  explicit BufferedHttpPrint(WiFiClient &client):client_(client){}
  using Print::write;
  size_t write(uint8_t c) override {
    if(failed_)return 0;
    if(filled_==sizeof(bytes_))flushBlock();
    if(failed_)return 0;
    bytes_[filled_++]=c;
    return 1;
  }
  size_t write(const uint8_t *buf,size_t len) override {
    size_t accepted=0;
    while(len && !failed_){
      if(filled_==sizeof(bytes_))flushBlock();
      if(failed_)break;
      const size_t n=min(len,sizeof(bytes_)-filled_);
      memcpy(bytes_+filled_,buf,n);
      filled_+=n;buf+=n;len-=n;accepted+=n;
    }
    return accepted;
  }
  // WiFiS3 may briefly reject a block while its TX queue is busy.
  // Never discard its unwritten suffix: that corrupts streamed JSON.
  // Retry with a bounded timeout, servicing the acquisition queue.
  void flushBlock() {
    if(failed_||!filled_)return;
    size_t written=0;
    uint32_t lastProgressMs=millis();
    while(written<filled_){
      const size_t n=client_.write(bytes_+written,filled_-written);
      if(n){
        written+=n;
        lastProgressMs=millis();
        continue;
      }
      if(!client_.connected() || (uint32_t)(millis()-lastProgressMs)>1200UL){
        failed_=true;
        break;
      }
      serviceBackgroundDuringPage();
      delay(1);
    }
    filled_=0;
    serviceMatrixDuringHttp();
  }
  void finish(){if(!failed_ && filled_)flushBlock();}
  bool failed()const{return failed_;}
private:
  WiFiClient &client_;
  uint8_t bytes_[256];
  size_t filled_=0;
  bool failed_=false;
};

void sendShortJson(WiFiClient &c,const char* body){
  BufferedHttpPrint out(c);
  headers(out,"application/json");
  out.print(body);
  out.finish();
}

// Resposta pequena para alteracoes simples: evita transmitir novamente
// todos os canais a cada seleccao na Web.
void sendControlAck(WiFiClient &c,bool trigger=false) {
  char buf[240];
  if(trigger){
    snprintf(buf,sizeof(buf),
      "{\"ok\":true,\"trigger\":{\"state\":%u,\"channel\":%u,\"condition\":%u,\"level\":%.4f,\"preMs\":%lu,\"postMs\":%lu,\"momentMs\":%lu}}",
      (unsigned)triggerState,(unsigned)triggerChannel,(unsigned)triggerCondition,
      (double)triggerLevel,(unsigned long)triggerPreMs,
      (unsigned long)triggerPostMs,(unsigned long)triggerTimeMs);
  } else {
    snprintf(buf,sizeof(buf),"{\"ok\":true,\"matrix\":%u,\"matrixWindowMs\":%lu}",
      (unsigned)matrixChannel,(unsigned long)matrixWindowMs);
  }
  sendShortJson(c,buf);
}

// ---------- UTILITARIOS HTTP ----------
void headers(Print &c,
             const char *contentType) {
  c.println(F("HTTP/1.1 200 OK"));
  c.print(F("Content-Type: "));
  c.println(contentType);
  c.println(F("Cache-Control: no-store"));
  c.println(F("Connection: close"));
  c.println();
}

int hexValue(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

String decodeUrl(const String &s) {
  String result;
  result.reserve(s.length());

  for (unsigned int i = 0; i < s.length(); i++) {
    if (s[i] == '+') {
      result += ' ';
    } else if (s[i] == '%' && i + 2 < s.length()) {
      int a = hexValue(s[i + 1]);
      int b = hexValue(s[i + 2]);

      if (a >= 0 && b >= 0) {
        result += char((a << 4) | b);
        i += 2;
      }
    } else {
      result += s[i];
    }
  }

  return result;
}

String param(const String &url, const char *name) {
  String key = String(name) + "=";
  int p = url.indexOf(key);

  if (p < 0) return "";

  p += key.length();
  int e = url.indexOf('&', p);

  if (e < 0) e = url.length();

  return decodeUrl(url.substring(p, e));
}

void jsonText(Print &c, const char *s) {
  c.print('"');

  while (*s) {
    if (*s == '"' || *s == '\\') {
      c.print('\\');
    }

    if ((uint8_t)*s >= 32) {
      c.print(*s);
    }

    s++;
  }

  c.print('"');
}

#include "AdvancedFeatures.h"
#include "DigitalProcessing.h"
#include "OptionalSD.h"
#include "SDHistory.h"


void sendHealthEvents(WiFiClient &c){
  BufferedHttpPrint out(c);headers(out,"application/json");
  out.print(F("{\"serial\":"));out.print(healthSerial);
  out.print(F(",\"events\":["));
  const uint8_t count=(uint8_t)min((uint32_t)HEALTH_EVENTS,healthSerial);
  for(uint8_t i=0;i<count;++i){
    const uint8_t index=(uint8_t)((healthNext+HEALTH_EVENTS-count+i)%HEALTH_EVENTS);
    const HealthEvent &e=healthEvents[index];
    if(i)out.print(',');
    out.print('[');out.print(e.seq);out.print(',');out.print(e.timeMs);
    out.print(',');out.print(e.code);out.print(',');out.print(e.detail);out.print(']');
  }
  out.println(F("]}"));out.finish();
}

void sendStatus(WiFiClient &c) {
  BufferedHttpPrint out(c);
  headers(out, "application/json");

  out.print(F("{\"version\":\""));
  out.print(ODL_FIRMWARE_VERSION);
  out.print(F("\","));
  out.print(F("\"simulation\":"));
  out.print(simulation ? 1 : 0);

  out.print(F(",\"sampleMs\":"));
  out.print(sampleMs);

  out.print(F(",\"bytes\":"));
  out.print(HISTORY_BYTES);

  out.print(F(",\"layoutEpochMs\":"));
  out.print(layoutEpochMs);

  out.print(F(",\"recordBytes\":"));
  out.print(recordBytes);

  out.print(F(",\"capacity\":"));
  out.print(capacity);

  out.print(F(",\"used\":"));
  out.print(used);

  out.print(F(",\"retentionMs\":"));
  out.print(capacity
            ? (uint32_t)(capacity - 1) * sampleMs
            : 0);

  out.print(F(",\"matrix\":"));
  out.print(matrixChannel);
  out.print(F(",\"matrixWindowMs\":"));
  out.print(matrixWindowMs);
  out.print(F(",\"trigger\":{"));
  out.print(F("\"state\":")); out.print(triggerState);
  out.print(F(",\"channel\":")); out.print(triggerChannel);
  out.print(F(",\"condition\":")); out.print(triggerCondition);
  out.print(F(",\"level\":")); out.print(triggerLevel, 4);
  out.print(F(",\"preMs\":")); out.print(triggerPreMs);
  out.print(F(",\"postMs\":")); out.print(triggerPostMs);
  out.print(F(",\"momentMs\":")); out.print(triggerTimeMs);
  out.print(F("}"));

  out.print(F(",\"epoch\":"));
  out.print(epochAnchor);

  out.print(F(",\"clockMillis\":"));
  out.print(millisAnchor);

  out.print(F(",\"clockSource\":"));
  out.print(clockSource);
  out.print(F(",\"adaptive\":{\"enabled\":"));out.print(adaptive.enabled?1:0);
  out.print(F(",\"burst\":"));out.print(adaptive.bursting?1:0);
  out.print(F(",\"baseMs\":"));out.print(adaptive.baselineMs);
  out.print(F(",\"fastMs\":"));out.print(adaptive.fastMs);
  out.print(F(",\"holdMs\":"));out.print(adaptive.holdMs);
  out.print(F(",\"deltaRaw\":"));out.print(adaptive.thresholdRaw);
  out.print(F(",\"transitions\":"));out.print(adaptive.transitions);out.print('}');

  out.print(F(",\"ip\":"));
  jsonText(out, WiFi.localIP().toString().c_str());

  out.print(F(",\"gateway\":"));
  jsonText(out, WiFi.gatewayIP().toString().c_str());

  out.print(F(",\"dns\":"));
  jsonText(out, WiFi.dnsIP().toString().c_str());

  out.print(F(",\"channels\":["));

  for (uint8_t i = 0; i < CHANNELS; i++) {
    if (i) out.print(',');

    Channel &ch = channels[i];

    out.print(F("{\"id\":"));
    out.print(i);

    if(i>=6){
      out.print(F(",\"digitalMode\":"));out.print(digitalProcessing.mode[i-6]);
      out.print(F(",\"digitalInvert\":"));out.print(digitalProcessing.invert[i-6]);
      out.print(F(",\"digitalDebounceMs\":"));out.print(digitalProcessing.debounceMs[i-6]);
    }
    out.print(F(",\"pin\":"));
    jsonText(out, i < 6
                  ? (String("A") + i).c_str()
                  : (i == 6 ? "D2" : "D3"));

    out.print(F(",\"name\":"));
    jsonText(out, ch.name);

    out.print(F(",\"color\":"));
    jsonText(out, ch.color);

    out.print(F(",\"type\":"));
    out.print(ch.type);

    out.print(F(",\"auto\":"));
    out.print(ch.autoScale);

    out.print(F(",\"gain\":"));
    out.print(ch.gain, 5);

    out.print(F(",\"offset\":"));
    out.print(ch.offset, 5);

    out.print(F(",\"min\":"));
    out.print(ch.yMin, 4);

    out.print(F(",\"max\":"));
    out.print(ch.yMax, 4);

    out.print(F(",\"rfixed\":"));
    out.print(ch.rFixed, 1);

    out.print(F(",\"r25\":"));
    out.print(ch.r25, 1);

    out.print(F(",\"beta\":"));
    out.print(ch.beta, 1);

    out.print(F(",\"trim\":"));
    out.print(ch.temperatureTrim, 3);

    out.print('}');
  }

  out.print(F("]"));
  sendAdvancedStatus(out);
  out.println(F("}"));
  out.finish();
}

// Forward declarations for the NTP diagnostics below. The definitions and
// initializations are kept together with the NTP retry logic later in this file.
extern uint8_t ntpQueries;
extern bool ntpRetryDone;
extern uint32_t ntpLastQueryDurationMs;
extern uint32_t ntpMaxQueryDurationMs;
#ifdef ODL_NTP_SERVER
extern uint8_t ntpUdpReplies;
extern uint8_t ntpUdpTimeouts;
extern uint8_t ntpUdpErrors;
extern uint32_t ntpUdpLastRoundtripMs;
#endif

void sendDiagnostics(WiFiClient &c) {
  BufferedHttpPrint out(c);
  headers(out,"application/json");
  out.print(F("{\"acquired\":")); out.print(acquiredSamples);
  out.print(F(",\"missedSlots\":")); out.print(missedSlots);
  out.print(F(",\"lastLateMs\":")); out.print(lastSampleLateMs);
  out.print(F(",\"maxLateMs\":")); out.print(maxSampleLateMs);
  out.print(F(",\"lastHttpUs\":")); out.print(lastHttpUs);
  out.print(F(",\"maxHttpUs\":")); out.print(maxHttpUs);
  out.print(F(",\"httpRequests\":")); out.print(httpRequests);
  out.print(F(",\"uptimeMs\":"));out.print(millis());
  out.print(F(",\"uptimeWraps\":"));out.print((uint32_t)(uptimeExtendedMs>>32));
  out.print(F(",\"healthEvents\":"));out.print(healthSerial);
  out.print(F(",\"healthOverwrites\":"));out.print(healthOverwrites);
  out.print(F(",\"adaptiveTransitions\":"));out.print(adaptive.transitions);
  out.print(F(",\"bootGptMs\":"));out.print(bootGptMs);
  out.print(F(",\"bootWifiMs\":"));out.print(bootWifiMs);
  out.print(F(",\"bootClockMs\":"));out.print(bootClockMs);
  out.print(F(",\"bootHttpReadyMs\":"));out.print(bootHttpReadyMs);
  out.print(F(",\"bootSdInitMs\":"));out.print(bootSdInitMs);
  out.print(F(",\"bootSdRecordingMs\":"));out.print(bootSdRecordingMs);
  out.print(F(",\"bootFirstHttpMs\":"));out.print(bootFirstHttpMs);
  out.print(F(",\"bootClockNtpOk\":"));out.print(bootClockNtpOk);
  out.print(F(",\"ntpQueries\":"));out.print(ntpQueries);
  out.print(F(",\"ntpRetryDone\":"));out.print(ntpRetryDone?1:0);
  out.print(F(",\"ntpSynced\":"));out.print(clockSource==1?1:0);
  out.print(F(",\"ntpLastQueryMs\":"));out.print(ntpLastQueryDurationMs);
  out.print(F(",\"ntpMaxQueryMs\":"));out.print(ntpMaxQueryDurationMs);
  out.print(F(",\"ntpMode\":"));out.print(
#ifdef ODL_NTP_SERVER
    2
#else
    1
#endif
  ); // 1=coprocessor, 2=explicit UDP server
#ifdef ODL_NTP_SERVER
  out.print(F(",\"ntpUdpReplies\":"));out.print(ntpUdpReplies);
  out.print(F(",\"ntpUdpTimeouts\":"));out.print(ntpUdpTimeouts);
  out.print(F(",\"ntpUdpErrors\":"));out.print(ntpUdpErrors);
  out.print(F(",\"ntpUdpLastRoundtripMs\":"));out.print(ntpUdpLastRoundtripMs);
#endif
  out.print(F(",\"lastLoopGapMs\":")); out.print(lastLoopGapMs);
  out.print(F(",\"maxLoopGapMs\":")); out.print(maxLoopGapMs);
  out.print(F(",\"matrixWindowMs\":")); out.print(matrixWindowMs);
  uint32_t qDrops, ticks, irqErr, irqSkipped;
  uint8_t maxDepth, depth;
  noInterrupts();
  qDrops = captureOverflows;
  ticks = captureTicks;
  irqErr = maxIrqIntervalErrorMs;
  irqSkipped = skippedIrqPeriods;
  maxDepth = maxQueueDepth;
  depth = (uint8_t)((captureWrite+CAPTURE_QUEUE_SIZE-captureRead)%CAPTURE_QUEUE_SIZE);
  interrupts();
  out.print(F(",\"timerMode\":")); out.print(acquisitionTimerReady ? 1 : 0);
  out.print(F(",\"irqTicks\":")); out.print(ticks);
  out.print(F(",\"queueDrops\":")); out.print(qDrops);
  out.print(F(",\"queueCapacity\":"));out.print(CAPTURE_QUEUE_SIZE-1);
  out.print(F(",\"queueDropsBoot\":"));out.print(bootQueueDrops);
  out.print(F(",\"queueDropsRuntime\":"));out.print(qDrops-bootQueueDrops);
  out.print(F(",\"queueDepth\":")); out.print(depth);
  out.print(F(",\"maxQueueDepth\":")); out.print(maxDepth);
  out.print(F(",\"maxIrqJitterMs\":")); out.print(irqErr);
  out.print(F(",\"skippedIrqPeriods\":")); out.print(irqSkipped);
  uint8_t edgeCount;
  uint32_t edgeLost, edgeSerial;
  noInterrupts();
  edgeCount=digitalEdgeUsed;
  edgeLost=digitalEdgeOverwritten;
  edgeSerial=digitalEdgeSerial;
  interrupts();
  out.print(F(",\"edgesStored\":")); out.print(edgeCount);
  out.print(F(",\"edgesOverwritten\":")); out.print(edgeLost);
  out.print(F(",\"edgesSerial\":")); out.print(edgeSerial);
  out.print(F(",\"timestampUnaligned\":")); out.print(digitalTimestampUnaligned);
  out.print(F(",\"digital\":["));
  for(uint8_t i=0;i<2;++i){
    if(i)out.print(',');
    uint8_t raw;uint32_t total,last;
    noInterrupts();raw=digitalPrevious[i];total=physicalEdgeCount[i];last=physicalLastEdgeMs[i];interrupts();
    out.print(F("{\"pin\":\"D"));out.print(i+2);
    out.print(F("\",\"mode\":"));out.print(digitalProcessing.mode[i]);
    out.print(F(",\"raw\":"));out.print(raw);
    out.print(F(",\"state\":"));out.print(processedDigitalLevel(i,millis()));
    out.print(F(",\"inverted\":"));out.print(digitalProcessing.invert[i]);
    out.print(F(",\"debounceMs\":"));out.print(digitalProcessing.debounceMs[i]);
    out.print(F(",\"edgesTotal\":"));out.print(total);
    out.print(F(",\"edgesPerSecond\":"));out.print(edgeRatePerSecond[i]);
    out.print(F(",\"lastEdgeAgeMs\":"));out.print(total?millis()-last:0);
    out.print('}');
  }
  out.print(']');
  out.print(F(",\"alarmTotal\":"));out.print(alarmTotal);
  out.print(F(",\"alarmEdgeGaps\":"));out.print(alarmEdgeGaps);
  out.print(F(",\"sdLogging\":"));out.print(sdLogging?1:0);
  out.print(F(",\"sdReady\":"));out.print(sdReady?1:0);
  out.print(F(",\"sdInitAttempts\":"));out.print(sdInitAttempts);
  out.print(F(",\"sdRecoveries\":"));out.print(sdRecoveries);
  out.print(F(",\"sdRetryHalted\":"));out.print((!sdReady&&sdInitAttempts>=SD_MAX_AUTO_INIT_ATTEMPTS)?1:0);
  out.print(F(",\"sdSpiRearmAttempts\":"));out.print(sdSpiRearmAttempts);
  out.print(F(",\"sdSpiRearmSuccesses\":"));out.print(sdSpiRearmSuccesses);
  out.print(F(",\"sdPartialWrites\":"));out.print(sdPartialWrites);
  out.print(F(",\"sdDroppedBytes\":"));out.print(sdDroppedBytes);
  out.print(F(",\"wifiStatus\":"));out.print((int)WiFi.status());
  out.print(F(",\"wifiIpValid\":"));out.print(WiFi.localIP() == IPAddress(0,0,0,0) ? 0 : 1);
  out.print(F(",\"wifiAutoRecovery\":"));out.print(ODL_WIFI_AUTO_RECOVERY ? 1 : 0);
  out.print(F(",\"wifiRecoveryAttempts\":"));out.print(wifiRecoveryAttempts);
  out.print(F(",\"wifiRecoveries\":"));out.print(wifiRecoveries);
  out.print(F(",\"wifiBootAttempts\":"));out.print(wifiBootAttempts);
  out.print(F(",\"wifiBootLastStatus\":"));out.print(wifiBootLastStatus);
  out.print(F(",\"wifiBootLastBeginMs\":"));out.print(wifiBootLastBeginDurationMs);
  out.print(F(",\"wifiApAutoRecovery\":"));out.print(ODL_AP_STA_RECOVERY ? 1 : 0);
  out.print(F(",\"wifiApRetryAttempts\":"));out.print(wifiApRetryAttempts);
  out.print(F(",\"wifiApRecoveries\":"));out.print(wifiApRecoveries);
  out.print(F(",\"httpLastEndpoint\":"));out.print(httpLastEndpoint);
  out.print(F(",\"httpSlowEndpoint\":"));out.print(httpSlowEndpoint);
  out.print(F(",\"httpLastHandlerUs\":"));out.print(httpLastHandlerUs);
  out.print(F(",\"httpLastFlushUs\":"));out.print(httpLastFlushUs);
  out.print(F(",\"httpLastStopUs\":"));out.print(httpLastStopUs);
  out.print(F(",\"httpMaxHandlerUs\":"));out.print(httpMaxHandlerUs);
  out.print(F(",\"httpMaxFlushUs\":"));out.print(httpMaxFlushUs);
  out.print(F(",\"httpMaxStopUs\":"));out.print(httpMaxStopUs);
  out.print(F(",\"httpSlowRequests\":"));out.print(httpSlowRequests);
  out.print(F(",\"httpSlowestMs\":"));out.print(httpSlowestMs);
  out.print(F(",\"lastHttpActivityAgeMs\":"));out.print(lastHttpActivityMs?(uint32_t)(millis()-lastHttpActivityMs):0);
  out.print(F(",\"wifiUnhealthyMs\":"));
#if ODL_WIFI_AUTO_RECOVERY
  out.print(wifiLinkHealthy?0:(wifiUnhealthySinceMs?(uint32_t)(millis()-wifiUnhealthySinceMs):0));
#else
  out.print(0); // Recovery monitor was deliberately disabled.
#endif
  out.print(F(",\"sdDownloadActive\":"));out.print(sdDownloadActive?1:0);
  out.print(F(",\"sdDownloadCompleted\":"));out.print(sdDownloadCompleted);
  out.print(F(",\"sdDownloadAborted\":"));out.print(sdDownloadAborted);
  out.println('}');
  out.finish();
}

void sendData(WiFiClient &c, const String &url) {
  String afterText = param(url, "after");
  bool incremental = afterText.length() > 0;
  uint32_t after = strtoul(
    afterText.c_str(), nullptr, 10);

  bool reset = false;

  if (incremental && used > 0) {
    uint32_t newest;
    uint16_t values[CHANNELS];
    getRecord(used - 1, newest, values);

    // O Arduino pode ter reiniciado.
    if ((int32_t)(newest - after) < 0) {
      incremental = false;
      reset = true;
    }
  }

  headers(c, "application/json");

  c.print(F("{\"ids\":["));
  for (uint8_t i = 0; i < activeCount; i++) {
    if (i) c.print(',');
    c.print(activeIds[i]);
  }

  c.print(F("],\"reset\":"));
  c.print(reset ? F("true") : F("false"));

  c.print(F(",\"used\":"));
  c.print(used);
  c.print(F(",\"capacity\":"));
  c.print(capacity);
  c.print(F(",\"recordBytes\":"));
  c.print(recordBytes);
  c.print(F(",\"sampleMs\":"));
  c.print(sampleMs);

  c.print(F(",\"retentionMs\":"));
  c.print(capacity ?
    (uint32_t)(capacity - 1) * sampleMs : 0);

  c.print(F(",\"triggerState\":")); c.print(triggerState);
  c.print(F(",\"triggerMomentMs\":")); c.print(triggerTimeMs);
  c.print(F(",\"rows\":["));

  char buffer[384];
  char line[128];
  size_t buffered = 0;
  bool first = true;

  uint16_t values[CHANNELS];

  for (uint16_t i = 0; i < used; i++) {
    uint32_t t;
    getRecord(i, t, values);

    if (incremental &&
        (int32_t)(t - after) <= 0) {
      continue;
    }

    size_t len = snprintf(
      line, sizeof(line),
      "%s[%lu",
      first ? "" : ",",
      (unsigned long)t);

    for (uint8_t n = 0; n < activeCount; n++) {
      len += snprintf(
        line + len,
        sizeof(line) - len,
        ",%u", (unsigned)values[n]);
    }

    line[len++] = ']';
    first = false;

    if (buffered + len > sizeof(buffer)) {
      c.write((const uint8_t*)buffer, buffered);
      buffered = 0;
    }

    memcpy(buffer + buffered, line, len);
    buffered += len;
  }

  if (buffered) {
    c.write((const uint8_t*)buffer, buffered);
  }

  c.println(F("]}"));
}

// ---------- TRANSFERENCIA RAPIDA HTTP ----------
// ODLB v2 Little Endian. Header 64 bytes; amostras e depois transicoes.
// Primeiros 48 bytes mantem os offsets ODLB v1.
// 48: edgeCount(u16); 50: latestSeq(u32); 54: overwritten(u32).
// Eventos: 12B [serial:u32,timeMs:u32,subUs:u16,id:u8,level:u8].
// Flags: 1=historico redefinido, 2=transicoes perdidas pelo cliente.
static void put16(uint8_t *b, uint16_t x) {
  b[0]=(uint8_t)x; b[1]=(uint8_t)(x>>8);
}
static void put32(uint8_t *b, uint32_t x) {
  b[0]=(uint8_t)x; b[1]=(uint8_t)(x>>8);
  b[2]=(uint8_t)(x>>16); b[3]=(uint8_t)(x>>24);
}

void sendFastData(WiFiClient &c, const String &url) {
  serviceSimulatedEdges(millis());
  const String afterText=param(url,"after");
  const String genText=param(url,"gen");
  const bool wantsDelta=afterText.length() && genText.length();
  const uint32_t after=strtoul(afterText.c_str(),nullptr,10);
  const uint32_t clientGen=strtoul(genText.c_str(),nullptr,10);
  uint32_t oldest=0,newest=0;
  uint16_t scratch[CHANNELS];
  if(used) {
    getRecord(0,oldest,scratch);
    getRecord(used-1,newest,scratch);
  }
  const bool reset = !wantsDelta || clientGen != historyGeneration ||
    (used && ((int32_t)(newest-after)<0 ||
      (int32_t)(oldest-after) > (int32_t)sampleMs));
  uint16_t start=0;
  if(!reset) {
    start=used;
    while(start>0) {
      uint32_t stamp;
      getRecord(start-1,stamp,scratch);
      if((int32_t)(stamp-after)<=0)break;
      --start;
    }
  }
  const uint16_t count=used-start;
  const uint16_t stride=recordBytes;

  // Um unico bloco pequeno de transicoes por pedido, para nao atrasar
  // o WiFiS3. Copia atomica antes de escrever na rede.
  DigitalEdge edgeBatch[DIGITAL_EVENT_BATCH];
  uint8_t edgeCount=0;
  bool eventGap=false;
  const String edgeAfterText=param(url,"edgeAfter");
  const bool edgeDelta=wantsDelta && !reset && edgeAfterText.length();
  const uint32_t edgeAfter=strtoul(edgeAfterText.c_str(),nullptr,10);
  uint32_t edgeNewestSerial, overwrittenCount;
  noInterrupts();
  const uint8_t eventCountSnapshot=digitalEdgeUsed;
  const uint8_t firstSlot=(uint8_t)((digitalEdgeHead+DIGITAL_EVENT_CAPACITY-eventCountSnapshot)%DIGITAL_EVENT_CAPACITY);
  edgeNewestSerial=digitalEdgeSerial;
  overwrittenCount=digitalEdgeOverwritten;
  if(edgeDelta && eventCountSnapshot &&
     digitalProcessing.mode[0]==DIGITAL_MODE_EDGES &&
     digitalProcessing.mode[1]==DIGITAL_MODE_EDGES &&
     (int32_t)(digitalEdges[firstSlot].sequence-edgeAfter)>1) eventGap=true;
  for(uint8_t i=0;i<eventCountSnapshot && edgeCount<DIGITAL_EVENT_BATCH;++i) {
    const DigitalEdge &e=digitalEdges[(firstSlot+i)%DIGITAL_EVENT_CAPACITY];
    if(e.channel>=6 && e.channel<=7 &&
       digitalProcessing.mode[e.channel-6]!=DIGITAL_MODE_EDGES)continue;
    if(!edgeDelta || (int32_t)(e.sequence-edgeAfter)>0)
      edgeBatch[edgeCount++]=e;
  }
  interrupts();

  const uint32_t bodyLen=64UL+(uint32_t)count*stride+(uint32_t)edgeCount*12UL;
  char headersBuf[170];
  const int hlen=snprintf(headersBuf,sizeof(headersBuf),
    "HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\n"
    "Cache-Control: no-store\r\nConnection: close\r\n"
    "Content-Length: %lu\r\n\r\n", (unsigned long)bodyLen);
  if(hlen<=0 || (size_t)hlen>=sizeof(headersBuf))return;
  c.write((const uint8_t*)headersBuf,(size_t)hlen);
  serviceMatrixDuringHttp();

  uint8_t header[64]={};
  header[0]='O';header[1]='D';header[2]='L';header[3]='B';
  header[4]=2;
  header[5]=(reset?1:0)|(eventGap?2:0);
  header[6]=activeCount;header[7]=triggerState;
  put16(header+8,capacity);put16(header+10,used);
  put32(header+12,sampleMs);put32(header+16,triggerTimeMs);
  put32(header+20,historyGeneration);
  put32(header+24,oldest);put32(header+28,newest);
  put16(header+32,count);put16(header+34,stride);
  for(uint8_t i=0;i<activeCount;++i)header[36+i]=activeIds[i];
  put32(header+44,acquiredSamples);
  put16(header+48,edgeCount);
  put32(header+50,edgeNewestSerial);
  put32(header+54,overwrittenCount);
  put32(header+58,millis()); // Device uptime for browser's timeline.
  // Two previously unused bytes in ODLB/v2: opt-in live adaptive state.
  // ODLB v2 byte62 bits 0-1=adaptive (legacy); bits 2-3=live D2/D3,
  // bits 4-5=raw D2/D3; bits 6-7 mark live fields as valid.
  const uint32_t liveAt=millis();
  header[62]=(adaptive.enabled?1:0)|(adaptive.bursting?2:0)|
    (processedDigitalLevel(0,liveAt)?4:0)|(processedDigitalLevel(1,liveAt)?8:0)|
    (digitalPrevious[0]?16:0)|(digitalPrevious[1]?32:0)|192;
  header[63]=(uint8_t)(adaptive.transitions&0xffU);
  c.write(header,sizeof(header));
  serviceMatrixDuringHttp();

  uint8_t packet[384];
  size_t bytes=0;
  for(uint16_t i=start;i<used;++i) {
    uint32_t stamp;
    getRecord(i,stamp,scratch);
    if(bytes+stride>sizeof(packet)) {
      c.write(packet,bytes);bytes=0;
      serviceMatrixDuringHttp();
    }
    put32(packet+bytes,stamp);bytes+=4;
    for(uint8_t k=0;k<activeCount;++k) {
      put16(packet+bytes,scratch[k]);bytes+=2;
    }
  }
  if(bytes){c.write(packet,bytes);serviceMatrixDuringHttp();}

  uint8_t edgeWire[DIGITAL_EVENT_BATCH*12];
  for(uint8_t i=0;i<edgeCount;++i){
    uint8_t *rec=edgeWire+i*12;
    const DigitalEdge &e=edgeBatch[i];
    put32(rec,e.sequence);put32(rec+4,e.timeMs);
    put16(rec+8,e.microPart);rec[10]=e.channel;rec[11]=e.level;
  }
  if(edgeCount){c.write(edgeWire,(size_t)edgeCount*12U);serviceMatrixDuringHttp();}
}

void updateTrigger(const String &url) {
  const String action = param(url, "action");
  if (action == "continuous") {
    triggerState = 0;
    pendingDigitalTrigger = false;
    // Uma captura congelada nao deve criar flancos retroactivos
    // ao regressar ao modo continuo.
    resetDigitalEdgeTracking();
    ++historyGeneration;
    return;
  }
  if (action == "stop") {
    triggerState = 3;
    pendingDigitalTrigger = false;
    return;
  }
  if (action != "arm") return;

  int id = param(url, "id").toInt();
  int condition = param(url, "condition").toInt();
  float level = param(url, "level").toFloat();
  uint32_t pre = (uint32_t)param(url, "pre").toInt();
  uint32_t post = (uint32_t)param(url, "post").toInt();
  if (id < 0 || id >= CHANNELS || channels[id].type == OFF ||
      !isfinite(level) || pre > 30000 || post > 30000 ||
      post == 0 || pre == 0) return;
  pre = max(pre, sampleMs);
  post = max(post, sampleMs);
  if (channels[id].type == DIGITAL) {
    if (condition != 1 && condition != 2) return;
  } else if (condition != 3 && condition != 4) return;

  triggerChannel = (uint8_t)id;
  triggerCondition = (uint8_t)condition;
  triggerLevel = level;
  triggerPreMs = pre;
  triggerPostMs = post;
  armTrigger();
}

void updateChannel(const String &url) {
  int id = param(url, "id").toInt();
  if (id < 0 || id >= CHANNELS) return;

  int type = param(url, "type").toInt();

  if (type < OFF || type > DIGITAL) return;
  if (id >= 6 && type != OFF && type != DIGITAL)
    return;

  Channel &ch = channels[id];
  const bool layoutChanged = ch.type != type;
  const bool analogOnlyChange=layoutChanged && id<6;
  if(layoutChanged){stopTimedAcquisition();consumeCaptureQueue();}
  String name = param(url, "name");
  String color = param(url, "color");

  name.trim();

  if (name.length() > 0 && name.length() < 20) {
    name.toCharArray(ch.name, sizeof(ch.name));
  }

  if (color.length() == 7 && color[0] == '#') {
    bool valid = true;

    for (int i = 1; i < 7; i++) {
      if (hexValue(color[i]) < 0) valid = false;
    }

    if (valid) {
      color.toCharArray(ch.color, sizeof(ch.color));
    }
  }

  ch.type = type;
  ch.autoScale = param(url, "auto").toInt() ? 1 : 0;

  float gain = param(url, "gain").toFloat();
  float offset = param(url, "offset").toFloat();
  float ymin = param(url, "min").toFloat();
  float ymax = param(url, "max").toFloat();
  float beta = param(url, "beta").toFloat();
  float r25 = param(url, "r25").toFloat();
  float fixed = param(url, "rfixed").toFloat();

  if (isfinite(gain) && fabsf(gain) < 100000)
    ch.gain = gain;

  if (isfinite(offset) && fabsf(offset) < 100000)
    ch.offset = offset;

  if (isfinite(ymin) && isfinite(ymax) && ymax > ymin) {
    ch.yMin = ymin;
    ch.yMax = ymax;
  }

  if (beta >= 1000 && beta <= 10000)
    ch.beta = beta;

  if (r25 > 0 && r25 <= 1000000)
    ch.r25 = r25;

  if (fixed > 0 && fixed <= 1000000)
    ch.rFixed = fixed;

  // A configuracao fisica mudou:
  // reiniciamos o historico para nao reinterpretar
  // registos com uma configuracao diferente.
  if(layoutChanged){
    // Reinstalar IRQ só quando D2/D3 mudam. Nunca chamar pinMode()
    // sobre D2/D3 ao ativar/desativar A0..A5.
    if(id>=6) configureDigitalInterrupt((uint8_t)id);
    rebuildHistory(analogOnlyChange);
    lastSampleMs = millis();
    acquire();
    restartTimedAcquisition();
  }
}

void calibrateNTC(const String &url) {
  int id = param(url, "id").toInt();

  if (id < 0 || id >= CHANNELS || channels[id].type != NTC || simulation) return;

  float reference = param(url, "temp").toFloat();

  if (!isfinite(reference) || reference < -100 || reference > 150)
    return;

  stopTimedAcquisition();
  uint16_t raw = analogRead(channelPins[id]);
  float current = temperature(id, raw);

  if (isfinite(current)) {
    channels[id].temperatureTrim +=
      reference - current;
    rebuildHistory(true); // calibrar analogico nao apaga flancos digitais
  }
  restartTimedAcquisition();
}

// ---------- SERVIDOR WEB ----------
// Endpoint categories: 0=other, 1=status, 2=diagnostics, 3=bin,
// 4=catalog, 5=history, 6=CSV transfer setup, 7=delete, 8=page,
// 9=SD status, 10=other SD, 11=data, 12=control.
static uint8_t httpEndpointCategory(const String &url){
  if(url=="/api/status")return 1;
  if(url=="/api/diagnostics")return 2;
  if(url.startsWith("/api/bin"))return 3;
  if(url.startsWith("/api/sd/catalog"))return 4;
  if(url.startsWith("/api/sd/history"))return 5;
  if(url.startsWith("/api/sd/download"))return 6;
  if(url=="/api/sd/delete")return 7;
  if(url=="/" || url=="/index.html")return 8;
  if(url.startsWith("/api/sd/status"))return 9;
  if(url.startsWith("/api/sd/"))return 10;
  if(url.startsWith("/api/data"))return 11;
  if(url.startsWith("/api/"))return 12;
  return 0;
}
static void recordHttpTiming(uint8_t kind,uint32_t totalUs){
  httpLastEndpoint=kind;
  lastHttpUs=totalUs;
  if(totalUs>maxHttpUs)maxHttpUs=totalUs;
  if(totalUs>2000000UL){
    ++httpSlowRequests;
    if(totalUs/1000UL>httpSlowestMs){
      httpSlowestMs=totalUs/1000UL;
      httpSlowEndpoint=kind;
    }
  }
  ++httpRequests;
}
extern const uint8_t WEB_PAGE_GZIP[];
extern const size_t WEB_PAGE_GZIP_LEN;

void handleWeb() {
  // accept() does not reuse the active downloader socket, unlike
  // WiFiS3 available() which can return a cached connected client.
  WiFiClient c = server.accept();
  if (!c) return;
  lastHttpActivityMs=millis();
  if(bootFirstHttpMs==0)bootFirstHttpMs=lastHttpActivityMs;
  const uint32_t beganUs=micros();
  c.setTimeout(180);

  String request = c.readStringUntil('\n');
  int p = request.indexOf(' ');
  int q = request.indexOf(' ', p + 1);

  if (p < 0 || q < 0) {
    c.stop();
    return;
  }

  String url = request.substring(p + 1, q);
  const uint8_t endpointKind=httpEndpointCategory(url);
  // A CSV transfer keeps its own client socket open across loop() passes.
  bool delegatedDownload=false;
  const bool post=request.startsWith("POST ");
  if(post && (url=="/api/wifi"||url=="/api/sd/delete")){
    int contentLength=-1;
    for(uint8_t i=0;i<25;++i){
      String h=c.readStringUntil('\n');h.trim();
      if(h.length()==0)break;
      if(h.startsWith("Content-Length:")){
        contentLength=h.substring(15).toInt();
      }
    }
    if(contentLength<=0||contentLength>768){
      sendHttpError(c,"413 Payload Too Large","Formulario invalido ou demasiado longo");
    }else{
      // readBytes respeita o timeout e espera pelo corpo completo,
      // mesmo que o TCP entregue headers e dados em pacotes diferentes.
      char postBody[769] = {};
      c.setTimeout(1000);
      const size_t received=c.readBytes(postBody,(size_t)contentLength);
      if((int)received!=contentLength){
        sendHttpError(c,"400 Bad Request","Corpo incompleto");
      }else if(url=="/api/sd/delete"){
        handleSdDelete(c,String(postBody));
      }else if(applyNetworkPost(String(postBody))){
        sendShortJson(c,"{\"ok\":true,\"rebootRequired\":true}");
      }else{
        sendHttpError(c,"403 Forbidden","Codigo admin invalido ou campos incorrectos");
      }
    }
  } else if(post){
    sendHttpError(c,"405 Method Not Allowed","Metodo nao suportado");
  }else if (url.startsWith("/api/status")) {
    sendStatus(c);

  } else if (url.startsWith("/api/diagnostics")) {
    sendDiagnostics(c);

  } else if(url.startsWith("/api/alarmlog")){
    sendAlarmLog(c);

  } else if(url.startsWith("/api/alarm?")){
    updateAlarm(url);sendControlAck(c);

  } else if(url.startsWith("/api/virtual?")){
    updateVirtual(url);sendControlAck(c);

  } else if(url.startsWith("/api/calpoint?")){
    if(simulation && param(url,"action")!="clear"){
      sendHttpError(c,"409 Conflict","Calibracao NTC exige aquisicao real");
    }else{
      updateCalibrationPoint(url);sendControlAck(c);
    }

  } else if(url.startsWith("/api/sd/status")){
    sendSdStatus(c);

  } else if(url.startsWith("/api/sd/list")){
    sendSdList(c);

  } else if(url.startsWith("/api/sd/catalog")){
    sendSdCatalog(c);

  } else if(url.startsWith("/api/sd/history?")){
    sendSdHistory(c,url);

  } else if(url.startsWith("/api/sd/download?")){
    delegatedDownload=beginSdDownload(c,url);

  } else if(url.startsWith("/api/sd/start")){
    if(sdStart())sendShortJson(c,"{\"ok\":true}");
    else sendHttpError(c,"503 Service Unavailable","Cartao nao disponivel ou sessao activa");

  } else if(url.startsWith("/api/sd/stop")){
    sdResumePending=false;sdStop();sendShortJson(c,"{\"ok\":true}");

  } else if (url.startsWith("/api/bin")) {
    sendFastData(c, url);

  } else if (url.startsWith("/api/data")) {
    sendData(c, url);

  } else if (url.startsWith("/api/trigger?")) {
    if(adaptive.enabled && param(url,"action")!="continuous"){
      sendHttpError(c,"409 Conflict","Desativar modo adaptativo antes do trigger classico");
    }else{
      consumeCaptureQueue();
      updateTrigger(url);
      sendControlAck(c,true);
    }

  } else if (url.startsWith("/api/digital?")) {
    if(sdLogging){
      sendHttpError(c,"409 Conflict","Parar SD antes de alterar o modo digital");
    }else{
      const int id=param(url,"id").toInt();
      const int mode=param(url,"mode").toInt();
      const int invert=param(url,"invert").toInt();
      const int debounce=param(url,"debounce").toInt();
      if((id!=6 && id!=7) || mode<0 || mode>2 ||
         (invert!=0 && invert!=1) ||
         (debounce!=0 && debounce!=25 && debounce!=100 &&
          debounce!=250 && debounce!=500 && debounce!=1000)){
        sendHttpError(c,"400 Bad Request","Parametros digitais invalidos");
      }else{
        digitalProcessing.mode[id-6]=(uint8_t)mode;
        digitalProcessing.invert[id-6]=(uint8_t)invert;
        digitalProcessing.debounceMs[id-6]=(uint16_t)debounce;
        resetDigitalEdgeTracking();
        resetDigitalProcessingRuntime();
        rebuildHistory(); // Separar layouts de significado diferente.
        saveDigitalProcessing();
        sendControlAck(c);
      }
    }

  } else if (url.startsWith("/api/channel?")) {
    // Snapshot imutavel de canais por ficheiro CSV: primeiro parar SD.
    if(sdLogging) sendHttpError(c,"409 Conflict",
      "Parar gravacao SD antes de alterar canais");
    else {updateChannel(url);sendControlAck(c);}

  } else if (url.startsWith("/api/events")) {
    sendHealthEvents(c);

  } else if (url.startsWith("/api/adaptive?")) {
    if(sdLogging){sendHttpError(c,"409 Conflict","Configurar adaptacao antes de iniciar gravacao");}
    else if(triggerState!=0){sendHttpError(c,"409 Conflict","Utilizar em modo continuo");}
    else {
      const bool enabled=param(url,"on").toInt()!=0;
      const uint32_t fast=(uint32_t)param(url,"fast").toInt();
      const uint32_t hold=(uint32_t)param(url,"hold").toInt();
      const uint32_t delta=(uint32_t)param(url,"delta").toInt();
      if(enabled && !(fast>=100&&fast<sampleMs&&hold>=1000&&hold<=60000&&delta>=1&&delta<=4095)){
        sendHttpError(c,"400 Bad Request","Intervalos adaptativos invalidos");
      }else{
        if(adaptive.bursting){stopTimedAcquisition();consumeCaptureQueue();sampleMs=adaptive.baselineMs;restartTimedAcquisition();}
        adaptive=AdaptiveState{};
        adaptive.enabled=enabled;
        adaptive.baselineMs=sampleMs;
        if(enabled){adaptive.fastMs=fast;adaptive.holdMs=hold;adaptive.thresholdRaw=delta;}
        noInterrupts();adaptive.lastEdgeSerial=digitalEdgeSerial;interrupts();
        sendControlAck(c);
      }
    }

  } else if (url.startsWith("/api/rate?")) {
    if(adaptive.enabled){sendHttpError(c,"409 Conflict","Desativar aquisicao adaptativa antes de alterar intervalo");}
    else if(sdLogging) {
      sendHttpError(c,"409 Conflict","Parar gravacao SD antes de alterar intervalo");
    } else {
    uint32_t v = param(url, "ms").toInt();

    if (v == 100 || v == 250 || v == 500 || v == 1000 || v == 2000 || v == 5000 || v == 10000) {
      stopTimedAcquisition();
      consumeCaptureQueue();
      sampleMs = v;
      lastSampleMs = millis();
      restartTimedAcquisition();
    }
    sendControlAck(c);
    }

  } else if (url.startsWith("/api/sim?")) {
    if(sdLogging){sendHttpError(c,"409 Conflict","Parar gravacao SD antes de alterar fonte");}
    else {
    stopTimedAcquisition();
    simulation = param(url, "on").toInt() != 0;
    if (!simulation) {
      digitalPrevious[0] = (digitalRead(2) == LOW) ? 1 : 0;
      digitalPrevious[1] = (digitalRead(3) == LOW) ? 1 : 0;
    }
    rebuildHistory();
    acquire();
    restartTimedAcquisition();
    sendControlAck(c);
    }

  } else if (url.startsWith("/api/matrix?")) {
    String vText=param(url,"id");
    if(vText.length()){
      int v=vText.toInt();
      if(v>=0 && v<CHANNELS && matrixChannel!=v){
        matrixChannel=v;
        matrixTrackedChannel=255;
      }
    }
    String wText=param(url,"window");
    if(wText.length()){
      uint32_t w=(uint32_t)wText.toInt();
      if((w==1000UL||w==3000UL||w==10000UL||w==30000UL) && matrixWindowMs!=w){
        matrixWindowMs=w;
        matrixTrackedChannel=255;
      }
    }
    sendControlAck(c);

  } else if (url.startsWith("/api/cal?")) {
    if(sdLogging){sendHttpError(c,"409 Conflict","Parar gravacao SD antes de calibrar");}
    else if(simulation){
      sendHttpError(c,"409 Conflict","Calibracao NTC exige aquisicao real");
    }else{
      calibrateNTC(url);sendControlAck(c);
    }

  } else if (url.startsWith("/api/time?")) {
    if (clockSource != 1) {
      uint32_t epoch = strtoul(
        param(url, "epoch").c_str(), nullptr, 10);

      if (epoch > 1700000000UL) {
        setClockAnchor(epoch,2);
      }
    }

    // Tiny response: client can update its clock without downloading all settings.
    char answer[116];
    snprintf(answer,sizeof(answer),
      "{\"ok\":true,\"epoch\":%lu,\"clockMillis\":%lu,\"clockSource\":%u}",
      (unsigned long)epochAnchor,(unsigned long)millisAnchor,(unsigned)clockSource);
    sendShortJson(c,answer);

  } else if (url.startsWith("/api/save")) {
    consumeCaptureQueue();
    saveSettings(); // A IRQ continua activa durante a gravacao EEPROM.
    consumeCaptureQueue();
    sendControlAck(c);

  } else {
    // A compacted copy of WebPage.html is stored in FLASH.
    // Browsers, including Safari/iOS, decompress gzip automatically.
    // Keep acquisition/SD serviced between HTTP chunks.
    c.println(F("HTTP/1.1 200 OK"));
    c.println(F("Content-Type: text/html; charset=utf-8"));
    c.println(F("Content-Encoding: gzip"));
    c.print(F("Content-Length: "));
    c.println(WEB_PAGE_GZIP_LEN);
    c.println(F("Cache-Control: no-store"));
    c.println(F("Vary: Accept-Encoding"));
    c.println(F("Connection: close"));
    c.println();
    // The compressed page is ~40 KiB. 512-byte writes need about half as
    // many WiFiS3 modem transactions as the former 256-byte chunks.
    // Keep serving acquisition/SD between writes, not inside the ISR.
    const size_t pageTxChunk=512;
    for(size_t start=0;start<WEB_PAGE_GZIP_LEN;start+=pageTxChunk){
      const size_t length=min(pageTxChunk,WEB_PAGE_GZIP_LEN-start);
      size_t sent=0;
      uint8_t retries=0;
      while(sent<length && retries<3){
        const size_t n=c.write(WEB_PAGE_GZIP+start+sent,length-sent);
        if(n==0){
          ++retries;
          serviceBackgroundDuringPage();
        }else{
          sent+=n;
          retries=0;
        }
      }
      if(sent<length)break; // Incomplete Content-Length: browser rejects response.
      serviceBackgroundDuringPage();
    }
  }

  // Profile response construction vs WiFiS3 flush/close separately. Each
  // modem operation can block. No Wi-Fi commands run in acquisition ISRs.
  const uint32_t preparedUs=micros();
  httpLastHandlerUs=preparedUs-beganUs;
  if(httpLastHandlerUs>httpMaxHandlerUs)httpMaxHandlerUs=httpLastHandlerUs;
  if(delegatedDownload){
    // sdDownloadService() owns this socket until the body is transmitted.
    httpLastFlushUs=0;httpLastStopUs=0;
    recordHttpTiming(endpointKind,preparedUs-beganUs);
    return;
  }
  c.flush();
  const uint32_t flushedUs=micros();
  httpLastFlushUs=flushedUs-preparedUs;
  if(httpLastFlushUs>httpMaxFlushUs)httpMaxFlushUs=httpLastFlushUs;
  c.stop();
  const uint32_t stoppedUs=micros();
  httpLastStopUs=stoppedUs-flushedUs;
  if(httpLastStopUs>httpMaxStopUs)httpMaxStopUs=httpLastStopUs;
  recordHttpTiming(endpointKind,stoppedUs-beganUs);
}

// ---------- WI-FI ----------

// Diagnostic STA connect helper. WiFiS3 WiFi.begin() may block internally
// for ~10 s; don't add another blind 8-second wait after it returns.
// Acquisition IRQ keeps running; consume the FIFO between attempts.
static void serviceWiFiBootQueue(){
  consumeCaptureQueue();
  serviceSimulatedEdges(millis());
  processDigitalAlarmEvents();
  serviceMatrix(millis());
}

static bool tryStationNetwork(uint8_t idx,uint8_t attempt){
  if(idx>=2 || !networkSettings.ssid[idx][0])return false;
  Serial.print(F("Wi-Fi STA: rede "));
  Serial.print(networkSettings.ssid[idx]);
  Serial.print(F(", tentativa "));
  Serial.println(attempt);

  // WiFi.end() is handled by the caller between *failed* attempts.
  const uint32_t began=millis();
  const int beginStatus=WiFi.begin(networkSettings.ssid[idx],networkSettings.password[idx]);
  const uint32_t elapsed=millis()-began;
  if(!wifiApRetryAttempts){
    if(wifiBootAttempts<255)++wifiBootAttempts;
    wifiBootLastBeginDurationMs=elapsed>65535UL?65535:(uint16_t)elapsed;
    wifiBootLastStatus=(uint8_t)beginStatus;
  }
  Serial.print(F("WiFi.begin: estado="));Serial.print(beginStatus);
  Serial.print(F(", duracao="));Serial.print(elapsed);
  Serial.println(F(" ms"));
  serviceWiFiBootQueue();

  // Some coprocessor versions return IDLE while connecting. Only poll in
  // that specific case, for up to 1.5 s, and do not spin after hard failure.
  if(beginStatus==WL_IDLE_STATUS){
    const uint32_t waitStart=millis();
    while(WiFi.status()==WL_IDLE_STATUS &&
          (uint32_t)(millis()-waitStart)<1500UL){
      delay(100);
      serviceWiFiBootQueue();
    }
  }
  const int finalStatus=WiFi.status();
  if(finalStatus!=WL_CONNECTED){
    Serial.print(F("Wi-Fi STA: sem ligacao, estado="));
    Serial.println(finalStatus);
    return false;
  }
  // Association is not usable until DHCP grants a non-zero address.
  const uint32_t dhcpStart=millis();
  while(WiFi.localIP()==IPAddress(0,0,0,0) &&
        (uint32_t)(millis()-dhcpStart)<4000UL){
    delay(200);
    serviceWiFiBootQueue();
  }
  if(WiFi.localIP()==IPAddress(0,0,0,0)){
    Serial.println(F("Wi-Fi STA: associado, mas DHCP sem IP"));
    return false;
  }
  usingAccessPoint=false;
  Serial.println(F("Modo Station activo"));
  Serial.print(F("IP: "));Serial.println(WiFi.localIP());
  Serial.print(F("Gateway: "));Serial.println(WiFi.gatewayIP());
  Serial.print(F("DNS: "));Serial.println(WiFi.dnsIP());
  return true;
}

static void clearWiFiAttempt(){
  WiFi.end();
  // In addition to allowing the modem to settle, use the idle time to
  // drain the 128-frame IRQ FIFO before another blocking WiFi.begin().
  for(uint8_t n=0;n<3;++n){delay(100);serviceWiFiBootQueue();}
}

static bool startFallbackAccessPoint(){
  Serial.println(F("Wi-Fi: modo Access Point de contingencia"));
  const int status=WiFi.beginAP(networkSettings.apName,networkSettings.apPassword);
  if(status!=WL_AP_LISTENING){
    Serial.print(F("ERRO: Access Point nao iniciou, estado="));
    Serial.println(status);
    usingAccessPoint=false;
    return false;
  }
  usingAccessPoint=true;
  wifiApEnteredMs=millis();
  delay(300);
  serviceWiFiBootQueue();
  Serial.println(F("Access Point activo!"));
  Serial.print(F("SSID: "));Serial.println(networkSettings.apName);
  Serial.print(F("Abrir: http://"));Serial.println(WiFi.localIP());
  return true;
}

void connectWiFi(){
  WiFi.setHostname("opendatalogger");
  if(WiFi.status()==WL_NO_MODULE){
    Serial.println(F("ERRO: Modulo Wi-Fi indisponivel!"));
    return;
  }

  // The primary network is known to be present in the usual location.
  // Give it a second chance *before* attempting any secondary SSID.
  if(networkSettings.ssid[0][0]){
    if(tryStationNetwork(0,1))return;
    clearWiFiAttempt();
    WiFi.setHostname("opendatalogger");
    if(tryStationNetwork(0,2))return;
    clearWiFiAttempt();
  }
  if(networkSettings.ssid[1][0]){
    WiFi.setHostname("opendatalogger");
    if(tryStationNetwork(1,1))return;
    clearWiFiAttempt();
  }
  Serial.println(F("Nenhuma rede STA ligada; a activar AP temporario."));
  startFallbackAccessPoint();
}

// The AP fallback was previously permanent. Try the primary SSID every
// two minutes when AP is idle, but preserve AP service on failure.
// This is *not* automatic STA link recovery (that stays opt-out).
void syncClock();
void wifiApRecoveryService(){
#if ODL_AP_STA_RECOVERY
  if(!usingAccessPoint || !networkSettings.ssid[0][0])return;
  const uint32_t now=millis();
  if((uint32_t)(now-wifiApEnteredMs)<ODL_AP_RETRY_INTERVAL_MS)return;
  if(wifiApLastAttemptMs && (uint32_t)(now-wifiApLastAttemptMs)<ODL_AP_RETRY_INTERVAL_MS)return;
  if(sdDownloadActive)return;
  // Don't evict an AP client that is actively using the logger.
  if(lastHttpActivityMs && (uint32_t)(now-lastHttpActivityMs)<30000UL)return;
  wifiApLastAttemptMs=now;
  ++wifiApRetryAttempts;
  Serial.println(F("AP: a tentar regressar a rede principal..."));
  server.end();
  clearWiFiAttempt();
  WiFi.setHostname("opendatalogger");
  if(tryStationNetwork(0,1)){
    ++wifiApRecoveries;
    server.begin();
    syncClock(); // May start async UDP NTP, no long wait here.
    Serial.println(F("AP: rede principal recuperada; HTTP STA activo"));
    return;
  }
  clearWiFiAttempt();
  startFallbackAccessPoint();
  server.begin();
  Serial.println(F("AP: rede principal ainda indisponivel"));
#endif
}

// Only supervises STA mode. In AP mode there are no STA retries.
// A lost association or an unresolved DHCP address must persist for 15 s
// before a recovery attempt. At most one WiFi.begin() every 30 s.
// Never retry while an SD download socket is active.
void wifiRecoveryService(){
  if(usingAccessPoint)return;
  static uint32_t lastCheckMs=0;
  const uint32_t now=millis();
  if((uint32_t)(now-lastCheckMs)<5000UL)return;
  lastCheckMs=now;
  // Receiving Web requests proves STA is usable. Avoid modem probes and
  // needless WiFi.begin() while the browser is actively communicating.
  if(lastHttpActivityMs && (uint32_t)(now-lastHttpActivityMs)<20000UL){
    wifiLinkHealthy=true;
    wifiLinkPreviouslyHealthy=true;
    wifiUnhealthySinceMs=0;
    wifiLastGoodMs=now;
    return;
  }
  const bool good=WiFi.status()==WL_CONNECTED &&
                  !(WiFi.localIP()==IPAddress(0,0,0,0));
  if(good){
    if(!wifiLinkHealthy){
      if(wifiRecoveryAttempts && wifiLinkPreviouslyHealthy){
        ++wifiRecoveries;
        Serial.println(F("Wi-Fi: STA recovered"));
      }
      // WiFiS3 may have dropped the listener when STA disconnected.
      server.begin();
      healthEvent(EV_WIFI_OK,(int32_t)wifiRecoveryAttempts);
      wifiLinkPreviouslyHealthy=true;
    }
    wifiLinkHealthy=true;
    wifiUnhealthySinceMs=0;
    wifiLastGoodMs=now;
    return;
  }
  if(wifiLinkHealthy || wifiUnhealthySinceMs==0){
    wifiUnhealthySinceMs=now;
    wifiLinkHealthy=false;
  }
  if((uint32_t)(now-wifiUnhealthySinceMs)<15000UL)return;
  if((uint32_t)(now-wifiLastRecoveryAttemptMs)<30000UL)return;
  if(sdDownloadActive)return;
  for(uint8_t n=0;n<2;++n){
    const uint8_t idx=(wifiNextNetwork+n)%2;
    if(!strlen(networkSettings.ssid[idx]))continue;
    wifiNextNetwork=(idx+1)%2;
    wifiLastRecoveryAttemptMs=now;
    ++wifiRecoveryAttempts;
    healthEvent(EV_WIFI_RETRY,(int32_t)wifiRecoveryAttempts);
    // WiFiServer.begin() is a no-op while its old socket handle exists.
    // Close that listener before reconnecting, then reopen on valid DHCP.
    server.end();
    Serial.print(F("Wi-Fi: STA reconnect attempt to "));
    Serial.println(networkSettings.ssid[idx]);
    // One-shot retry, no busy-wait or repeated 8-second polling loop.
    // WiFi.begin() can still block internally: watch acquisition diagnostics.
    WiFi.begin(networkSettings.ssid[idx],networkSettings.password[idx]);
    break;
  }
}

// NTP on the ESP32-S3 may not yet be ready when STA/DHCP becomes valid.
// WiFi.getTime() reads the module clock (synchronously); retry the query
// sparingly from loop(), not by sleeping in setup or touching GPT/IRQ.
// If Safari has supplied a provisional timestamp, continue bounded NTP
// attempts; NTP success is journalled with a # CLOCK marker in the CSV.
constexpr uint8_t ODL_NTP_MAX_QUERIES=5; // includes the first boot query
uint8_t ntpQueries=0;
bool ntpRetryDone=false;
uint32_t ntpNextQueryMs=0;
uint32_t ntpLastQueryDurationMs=0;
uint32_t ntpMaxQueryDurationMs=0;

#ifdef ODL_NTP_SERVER
// A server name in arduino_secrets.h selects a direct SNTP/UDP exchange.
// This is an optional alternative to the coprocessor's WiFi.getTime();
// it does NOT change the ESP32-S3 modem's internal time-server settings.
WiFiUDP ntpConfiguredUdp;
bool ntpUdpSocketOpen=false;
bool ntpUdpPending=false;
uint32_t ntpUdpRequestAtMs=0;
uint32_t ntpUdpNextPollMs=0;
uint32_t ntpUdpLastRoundtripMs=0;
uint8_t ntpUdpOriginToken[8]={0};
uint8_t ntpUdpReplies=0;
uint8_t ntpUdpTimeouts=0;
uint8_t ntpUdpErrors=0;
constexpr uint16_t ODL_NTP_LOCAL_PORT=23920;
constexpr uint32_t ODL_NTP_UDP_WAIT_MS=2500UL;
constexpr uint32_t ODL_NTP_UDP_POLL_MS=250UL;

void ntpUdpClose(){
  if(ntpUdpSocketOpen)ntpConfiguredUdp.stop();
  ntpUdpSocketOpen=false;
  ntpUdpPending=false;
}

bool ntpUdpSendRequest(){
  if(!ntpUdpSocketOpen){
    if(!ntpConfiguredUdp.begin(ODL_NTP_LOCAL_PORT)){++ntpUdpErrors;return false;}
    ntpUdpSocketOpen=true;
  }
  uint8_t packet[48]={0};
  packet[0]=0x23; // LI=0, NTP version 4, client mode 3
  packet[2]=6;
  packet[3]=0xEC;
  const uint32_t nonce=(millis()<<8)^(0x53D79000UL|(uint32_t)ntpQueries);
  packet[40]=(uint8_t)(nonce>>24);
  packet[41]=(uint8_t)(nonce>>16);
  packet[42]=(uint8_t)(nonce>>8);
  packet[43]=(uint8_t)nonce;
  for(uint8_t j=0;j<4;++j)packet[44+j]=(uint8_t)~packet[40+j];
  for(uint8_t j=0;j<8;++j)ntpUdpOriginToken[j]=packet[40+j];
  IPAddress serverIp;
  const bool addressParsed=serverIp.fromString(ODL_NTP_SERVER);
  const bool started=addressParsed
    ? (ntpConfiguredUdp.beginPacket(serverIp,123)!=0)
    : (ntpConfiguredUdp.beginPacket(ODL_NTP_SERVER,123)!=0);
  const bool sent=started &&
    ntpConfiguredUdp.write(packet,sizeof(packet))==sizeof(packet) &&
    ntpConfiguredUdp.endPacket()!=0;
  if(!sent){
    ++ntpUdpErrors;
    ntpUdpClose();
    return false;
  }
  ntpUdpRequestAtMs=millis();
  ntpUdpNextPollMs=ntpUdpRequestAtMs+ODL_NTP_UDP_POLL_MS;
  ntpUdpPending=true;
  return true;
}

// Called no more than once every 250ms while waiting for one answer.
// Does not busy-wait or sleep; the RA4M1 acquisition timer remains active.
void ntpUdpPollReply(){
  if(!ntpUdpPending)return;
  const uint32_t now=millis();
  if((int32_t)(now-ntpUdpNextPollMs)>=0){
    ntpUdpNextPollMs=now+ODL_NTP_UDP_POLL_MS;
    const int size=ntpConfiguredUdp.parsePacket();
    if(size>=48){
      uint8_t response[48]={0};
      const int readCount=ntpConfiguredUdp.read(response,sizeof(response));
      bool valid=readCount==48 && ntpConfiguredUdp.remotePort()==123 &&
        (response[0]&7)==4 && (response[0]>>6)!=3 &&
        response[1]>0 && response[1]<16;
      for(uint8_t j=0;valid&&j<8;++j)
        if(response[24+j]!=ntpUdpOriginToken[j])valid=false;
      const uint32_t ntpSeconds=((uint32_t)response[40]<<24)|
        ((uint32_t)response[41]<<16)|((uint32_t)response[42]<<8)|response[43];
      if(valid && ntpSeconds>2208988800UL &&
         (ntpSeconds-2208988800UL)>1700000000UL){
        ntpUdpLastRoundtripMs=millis()-ntpUdpRequestAtMs;
        ++ntpUdpReplies;
        ntpUdpClose();
        setClockAnchor(ntpSeconds-2208988800UL,1);
        ntpRetryDone=true;
        Serial.print(F("NTP UDP: hora sincronizada na tentativa "));
        Serial.println(ntpQueries);
        return;
      }
      ++ntpUdpErrors;
    }
  }
  if((uint32_t)(millis()-ntpUdpRequestAtMs)>=ODL_NTP_UDP_WAIT_MS){
    ++ntpUdpTimeouts;
    ntpUdpClose();
    if(ntpLastQueryDurationMs>1500UL){
      // A slow DNS/send must not be repeated during acquisition.
      ntpRetryDone=true;
      Serial.println(F("NTP UDP: envio lento; sem novas tentativas"));
    }
  }
}
#endif

bool ntpQueryOnce(){
  ++ntpQueries;
  const uint32_t began=millis();
#ifdef ODL_NTP_SERVER
  // Start one UDP transaction. Its response is received later by
  // ntpUdpPollReply(), without waiting inside this call.
  const bool sent=ntpUdpSendRequest();
  ntpLastQueryDurationMs=(uint32_t)(millis()-began);
  if(ntpLastQueryDurationMs>ntpMaxQueryDurationMs)
    ntpMaxQueryDurationMs=ntpLastQueryDurationMs;
  if(!sent)Serial.println(F("NTP UDP: pedido nao enviado; sera tentado novamente"));
  // There is never a clock answer during the initial UDP send.
  return false;
#else
  const unsigned long epoch=WiFi.getTime();
  ntpLastQueryDurationMs=(uint32_t)(millis()-began);
  if(ntpLastQueryDurationMs>ntpMaxQueryDurationMs)
    ntpMaxQueryDurationMs=ntpLastQueryDurationMs;
  if(epoch<=1700000000UL)return false;
  setClockAnchor((uint32_t)epoch,1);
  ntpRetryDone=true;
  return true;
#endif
}

bool ntpCallTooSlowForRetry(){
#ifdef ODL_NTP_SERVER
  // Even if DNS/send was slow, first collect the reply already in flight.
  if(ntpUdpPending)return false;
#endif
  return ntpLastQueryDurationMs>1500UL;
}

void syncClock(){
  if(ntpQueryOnce()){
    Serial.println(F("Hora sincronizada via rede"));
  }else if(ntpCallTooSlowForRetry()){
    // Never repeat unexpectedly slow modem calls during acquisition.
    ntpRetryDone=true;
    Serial.println(F("NTP lento no arranque; novas consultas omitidas para proteger aquisicao"));
  }else{
    ntpNextQueryMs=millis()+5000UL;
    Serial.println(F("NTP ainda sem hora; nova consulta em segundo plano"));
  }
}

void ntpRetryService(){
  if(usingAccessPoint||ntpRetryDone||ntpQueries==0)return;
  // Browser time (clockSource=2) remains a fallback, not an NTP success.
  // Only a verified network time (clockSource=1) ends further attempts.
  if(clockSource==1){
#ifdef ODL_NTP_SERVER
    ntpUdpClose();
#endif
    ntpRetryDone=true;return;
  }
#ifdef ODL_NTP_SERVER
  if(ntpUdpPending){ntpUdpPollReply();return;}
#endif
  const uint32_t now=millis();
  if((int32_t)(now-ntpNextQueryMs)<0)return;
  if(sdDownloadActive)return; // Never compete with a large CSV transfer.
  if(WiFi.status()!=WL_CONNECTED || WiFi.localIP()==IPAddress(0,0,0,0)){
    ntpNextQueryMs=now+10000UL; // no retry budget spent without STA/IP
    return;
  }
  if(ntpQueryOnce()){
    Serial.print(F("NTP: hora sincronizada na tentativa "));
    Serial.println(ntpQueries);
  }else if(ntpCallTooSlowForRetry()){
    ntpRetryDone=true;
    Serial.println(F("NTP: consulta lenta; retentativas suspensas para proteger aquisicao"));
  }else if(ntpQueries>=ODL_NTP_MAX_QUERIES){
    ntpRetryDone=true;
    Serial.println(F("NTP sem hora apos tentativas limitadas; Safari pode definir hora"));
  }else{
    // 10 s between further checks; never busy-wait in the main loop.
    ntpNextQueryMs=millis()+10000UL;
  }
}

// ---------- ARDUINO ----------
void setup() {
  // Deassert the SD chip-select as early as possible after an MCU-only reset.
  // This cannot power-cycle a hung card, but avoids leaving SPI CS floating.
#if ODL_ENABLE_SD
  digitalWrite(ODL_SD_CS_PIN,HIGH);
  pinMode(ODL_SD_CS_PIN,OUTPUT);
#endif
  Serial.begin(115200);
  delay(1200);

  loadSettings();
  loadAdvancedSettings();
  loadDigitalProcessing();
  configureDigitalInputs(); // antes de attachInterrupt no setup
  rebuildHistory();

  analogReadResolution(12);
  matrix.begin();

  // Captura digital independente da taxa de registo (D2 e D3).
  digitalPrevious[0] = (digitalRead(2) == LOW) ? 1 : 0;
  digitalPrevious[1] = (digitalRead(3) == LOW) ? 1 : 0;
  resetDigitalProcessingRuntime();
  attachInterrupt(digitalPinToInterrupt(2), digitalIsrD2, CHANGE);
  attachInterrupt(digitalPinToInterrupt(3), digitalIsrD3, CHANGE);

  Serial.print(F("OpenDataLogger "));
  Serial.print(ODL_FIRMWARE_VERSION);
  Serial.println(F(" TEST"));

  // ADC e GPT arrancam ANTES da ligacao Wi-Fi (pode demorar segundos).
  acquire();
  lastSampleMs = millis();
  for(uint8_t n=0;n<activeCount;++n){
    if(activeIds[n]<6&&!simulation)(void)analogRead(channelPins[activeIds[n]]);
  }
  setupTimedAcquisition();
  bootGptMs=millis();
  connectWiFi();
  bootWifiMs=millis();
#if !ODL_WIFI_AUTO_RECOVERY
  if(!usingAccessPoint)
    Serial.println(F("Wi-Fi: recuperacao STA automatica desligada (ensaio de estabilidade)"));
#endif

  if (!usingAccessPoint &&
      WiFi.status() == WL_CONNECTED) {
    syncClock();
  }
  bootClockMs=millis();
  bootClockNtpOk=(clockSource==1)?1:0;

  server.begin();
  sdSetup();  // O cartao e detectado em todos os arranques.
  bootSdInitMs=millis();
#if ODL_ENABLE_SD && ODL_SD_AUTOSTART
  if (sdReady) {
    if (sdStart()) Serial.println(F("SD: sessao iniciada automaticamente"));
    else Serial.println(F("SD: cartao detectado mas nao foi possivel iniciar sessao"));
  }
#endif

  bootSdRecordingMs=sdLogging?millis():0;
  bootHttpReadyMs=millis(); // Servidor pronto a atender após a preparação SD.
  noInterrupts(); bootQueueDrops=captureOverflows; interrupts();
  healthEvent(EV_BOOT,(int32_t)(sdReady?1:0));
  if(sdLogging)healthEvent(EV_SD_ON,0);

  if(!usingAccessPoint && WiFi.localIP()==IPAddress(0,0,0,0)){
    Serial.println(F("HTTP: IP ainda indisponivel; verificar DHCP antes de aceder"));
  }else{
    Serial.print("Abrir http://");
    Serial.println(WiFi.localIP());
  }
}

void loop() {
  serviceExtendedTime();
  const uint32_t now=millis();
  if(previousLoopMs){
    lastLoopGapMs=(uint32_t)(now-previousLoopMs);
    maxLoopGapMs=max(maxLoopGapMs,lastLoopGapMs);
  }
  previousLoopMs=now;

  serviceSimulatedEdges(now);
  digitalStateService(now);
  processDigitalAlarmEvents();
  servicePendingTrigger();
  if (acquisitionTimerReady) {
    consumeCaptureQueue();
  } else if (triggerState != 3 && (uint32_t)(now-lastSampleMs) >= sampleMs) {
    // Reserva se nao existir um temporizador GPT disponivel.
    uint32_t elapsed=now-lastSampleMs;
    uint32_t slots=elapsed/sampleMs;
    lastSampleLateMs=elapsed-sampleMs;
    maxSampleLateMs=max(maxSampleLateMs,lastSampleLateMs);
    if(slots>1) missedSlots+=(slots-1);
    lastSampleMs+=slots*sampleMs;
    acquire();
  }
  // Rate changes are deferred to loop, never run in a timer or GPIO ISR.
  adaptiveService();
  serviceMatrix(millis());
  sdService();
  if(sdResumePending){
    sdResumePending=false;
    if(sdReady&&!sdStart())Serial.println(F("SD: failed to resume recording"));
  }
  sdRotateIfNeeded();
  static uint32_t lastReportedDrops=0;
  if(captureOverflows!=lastReportedDrops){
    lastReportedDrops=captureOverflows;
    healthEvent(EV_FIFO_LOSS,(int32_t)lastReportedDrops);
  }
  // Retry only absent cards; never reinitialize a card already in use.
  sdRecoveryService();
  // Só reage a um comando explícito, e nunca toca no SPI com SD ativo.
  sdSerialDiagnosticService();
  // One short CSV transfer slice per pass, interleaved with acquisition and HTTP.
  sdDownloadService();
  // Sparse, bounded retry of the coprocessor NTP clock outside all ISRs.
  ntpRetryService();
  // Only AP fallback recovery; STA link recovery remains disabled.
  wifiApRecoveryService();
  // Diagnostic build: opt out of every application-driven STA retry.
  // Passive WiFiS3 modem behavior is outside the sketch's control.
#if ODL_WIFI_AUTO_RECOVERY
  wifiRecoveryService();
#endif
  handleWeb();
}
