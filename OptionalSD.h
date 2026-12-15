// Optional microSD storage on SPI, with CS pin configured by the sketch.
// All card access runs outside acquisition and digital-edge interrupts.
#ifndef ODL_ENABLE_SD
#define ODL_ENABLE_SD 1
#endif
#ifndef ODL_SD_CS_PIN
#define ODL_SD_CS_PIN 10
#endif
#if ODL_ENABLE_SD
#include <SPI.h>
#include <SD.h>
#endif
bool sdReady=false;
bool sdLogging=false;
char sdFilename[13]="";
uint32_t sdBytesWritten=0;
uint32_t sdWriteErrors=0;
uint32_t sdLastEdgeSeq=0;
uint32_t sdMissedEdges=0;
uint8_t sdAcRecordedLevel[2]={0,0};
uint32_t sdAcStateChanges=0;
char sdWriteBuffer[512];
uint16_t sdWriteUsed=0;
uint32_t sdLastFlushMs=0; // Ultima escrita de buffer via File.write().
// Keep File.flush() on a *separate* clock: frequent buffered writes must not
// postpone FAT synchronisation indefinitely.
static const uint32_t SD_SYNC_INTERVAL_MS=5000UL;
uint32_t sdLastSyncMs=0;
bool sdNeedsSync=false;
uint32_t sdSyncCount=0;
uint32_t sdMaxWriteUs=0;
uint32_t sdMaxSyncUs=0;
uint32_t sdLastFrameMs=0;
uint32_t sdLoggedFrames=0;
uint32_t sdOpenedMs=0;
uint32_t sdVolumeKiB=0; // FAT data area (not the card manufacturer's nominal size).
bool sdResumePending=false;
// Non-destructive recovery and write-integrity diagnostics.
uint32_t sdLastInitAttemptMs=0;
uint32_t sdInitAttempts=0;
uint32_t sdRecoveries=0;
uint32_t sdLastRetryDurationMs=0;
// Diagnóstico de reconfiguração do controlador SPI. Nunca com SD ativo.
uint32_t sdSpiRearmAttempts=0;
uint32_t sdSpiRearmSuccesses=0;
uint32_t sdLastSpiRearmDurationMs=0;
uint32_t sdPartialWrites=0;
uint32_t sdDroppedBytes=0;
bool sdWriteFault=false;
// Recovery assessment is non-destructive: we never "repair" an incomplete CSV.
bool sdPreviousIncomplete=false;
char sdPreviousName[13]="";
uint32_t sdPreviousInspectionMs=0;
// Monotonic while older files remain on the card. Scan directory once per
// boot/recovery, then use an in-RAM next-number cursor. Never fill gaps.
uint16_t sdNextFileNumber=0; // 10000 means exhausted (no wrap/overwrite).
uint16_t sdLastKnownNumber=10000; // 10000 means none found.
bool sdDirectoryIndexed=false; // Never guess a sequence after a failed scan.


// Retry only a card that failed initial detection; never reinitialize
// an active recording. A hard power cycle may still be necessary.
static const uint32_t SD_RETRY_INTERVAL_MS=45000UL;
// Inclui a tentativa inicial. Repetir indefinidamente SD.begin() já
// demonstrou não recuperar o cartão e provoca pausas de ~2,1 s.
static const uint8_t SD_MAX_AUTO_INIT_ATTEMPTS=3;
static const uint32_t SD_ROTATE_AFTER_MS=3600000UL; // One hour per file.
static const uint32_t SD_ROTATE_AT_BYTES=1000000000UL; // Stay well below FAT32's 4 GiB limit.

#if ODL_ENABLE_SD
File sdFile;
// Exactly one active streamed CSV download, independent from sdFile writer.
// The socket is kept between loop() passes so /api/status remains serviceable.
WiFiClient sdDownloadClient;
File sdDownloadFile;
uint8_t sdDownloadBuffer[1024]; // RC2f size preserved; WiFiS3 write latency remains hardware-dependent.
uint16_t sdDownloadLength=0;
uint16_t sdDownloadOffset=0;
uint32_t sdDownloadLastProgressMs=0;
uint32_t sdDownloadBytesSent=0;
uint32_t sdDownloadExpectedBytes=0;
uint32_t sdDownloadCompleted=0;
uint32_t sdDownloadAborted=0;
uint32_t sdDownloadMaxWriteUs=0;
uint32_t sdDownloadStartedMs=0;
uint32_t sdDownloadSlowWrites=0;
uint32_t sdDownloadWriteCalls=0;
uint16_t sdDownloadChunkBytes=1024;
uint8_t sdDownloadFastWrites=0;
uint32_t sdDownloadDeferrals=0;
uint32_t sdDownloadLastWriteUs=0;
bool sdDownloadActive=false;
#else
// Same symbols exist when SD support is disabled for diagnostics/compilation.
bool sdDownloadActive=false;
uint32_t sdDownloadBytesSent=0;
uint32_t sdDownloadExpectedBytes=0;
uint32_t sdDownloadCompleted=0;
uint32_t sdDownloadAborted=0;
uint32_t sdDownloadMaxWriteUs=0;
uint32_t sdDownloadStartedMs=0;
uint32_t sdDownloadSlowWrites=0;
uint32_t sdDownloadWriteCalls=0;
uint16_t sdDownloadChunkBytes=1024;
uint32_t sdDownloadDeferrals=0;
uint32_t sdDownloadLastWriteUs=0;
#endif
void sdFlush(){
#if ODL_ENABLE_SD
  if(!sdLogging||!sdFile||!sdWriteUsed)return;
  const uint16_t requested=sdWriteUsed;
  const uint32_t beganUs=micros();
  const size_t n=sdFile.write((const uint8_t*)sdWriteBuffer,requested);
  const uint32_t elapsedUs=(uint32_t)(micros()-beganUs);
  if(elapsedUs>sdMaxWriteUs)sdMaxWriteUs=elapsedUs;
  sdBytesWritten+=(uint32_t)n;
  if(n)sdNeedsSync=true;
  sdLastFlushMs=millis();
  if(n<(size_t)requested){
    ++sdWriteErrors;
    ++sdPartialWrites;
    if(!sdWriteFault)healthEvent(EV_SD_FAIL,(int32_t)requested);
    sdWriteFault=true;
    // Preserve the unsent suffix; retry on the next service interval.
    if(n)memmove(sdWriteBuffer,sdWriteBuffer+n,requested-n);
    sdWriteUsed=(uint16_t)(requested-n);
    return;
  }
  sdWriteUsed=0;
#endif
}
// Flush outstanding FAT metadata/data at a bounded interval independently of
// the buffer-write clock. Does not close or reopen the session file.
void sdSyncIfDue(bool force=false){
#if ODL_ENABLE_SD
  if(!sdLogging||!sdFile)return;
  if(!force && (!sdNeedsSync ||
      (uint32_t)(millis()-sdLastSyncMs)<SD_SYNC_INTERVAL_MS))return;
  if(sdWriteUsed)sdFlush();
  if(sdWriteUsed)return; // A partial/failed write must not be hidden.
  const uint32_t beganUs=micros();
  sdFile.flush();
  const uint32_t elapsedUs=(uint32_t)(micros()-beganUs);
  if(elapsedUs>sdMaxSyncUs)sdMaxSyncUs=elapsedUs;
  ++sdSyncCount;
  sdLastSyncMs=millis();
  sdNeedsSync=false;
#else
  (void)force;
#endif
}
void sdAppend(const char *text){
#if ODL_ENABLE_SD
  if(!sdLogging)return;
  const size_t length=strlen(text);
  if(length>sizeof(sdWriteBuffer)){
    ++sdWriteErrors;sdDroppedBytes+=(uint32_t)length;sdWriteFault=true;return;
  }
  if(sdWriteUsed+length>sizeof(sdWriteBuffer))sdFlush();
  if(sdWriteUsed+length>sizeof(sdWriteBuffer)){
    // A previous SD.write() failed and there is no buffer space.
    // Never overflow the buffer or silently claim this row was stored.
    ++sdWriteErrors;sdDroppedBytes+=(uint32_t)length;sdWriteFault=true;return;
  }
  memcpy(sdWriteBuffer+sdWriteUsed,text,length);
  sdWriteUsed+=(uint16_t)length;
#else
  (void)text;
#endif
}
void sdLogFrame(const CaptureFrame &frame){
#if ODL_ENABLE_SD
  if(!sdLogging)return;
  ++sdLoggedFrames;sdLastFrameMs=frame.timeMs;
  char line[180];
  size_t offset=(size_t)snprintf(line,sizeof(line),"S;%lu;",(unsigned long)frame.timeMs);
  const uint32_t sec=epochForSample(frame.timeMs);
  offset+=(size_t)snprintf(line+offset,sizeof(line)-offset,"%lu;",(unsigned long)sec);
  for(uint8_t i=0;i<activeCount && offset+12<sizeof(line);++i){
    offset+=(size_t)snprintf(line+offset,sizeof(line)-offset,"%u;",(unsigned)frame.values[i]);
  }
  if(offset+2<sizeof(line)){line[offset++]='\n';line[offset]=0;sdAppend(line);}
#else
  (void)frame;
#endif
}
void sdLogRateMarker(uint32_t rate,uint8_t reason){
#if ODL_ENABLE_SD
  if(!sdLogging)return;
  char line[72];
  snprintf(line,sizeof(line),"# RATE;%lu;%lu;%u\n",
    (unsigned long)millis(),(unsigned long)rate,(unsigned)reason);
  sdAppend(line);
#else
  (void)rate;(void)reason;
#endif
}
void sdLogClockMarker(uint32_t epoch,uint32_t uptime,uint8_t source){
#if ODL_ENABLE_SD
  if(!sdLogging)return;
  char line[80];
  snprintf(line,sizeof(line),"# CLOCK;%lu;%lu;%u\n",
    (unsigned long)uptime,(unsigned long)epoch,(unsigned)source);
  sdAppend(line);
#else
  (void)epoch;(void)uptime;(void)source;
#endif
}
void sdLogQueuedHealthEvents(){
#if ODL_ENABLE_SD
  if(!sdLogging)return;
  uint8_t processed=0;
  while(healthSavedSeq<healthSerial && processed++<4){
    const uint32_t wanted=healthSavedSeq+1;
    const uint32_t oldest=healthSerial>=HEALTH_EVENTS?healthSerial-HEALTH_EVENTS+1:1;
    if(wanted<oldest){healthSavedSeq=oldest-1;continue;}
    const uint8_t index=(uint8_t)((healthNext+HEALTH_EVENTS-(healthSerial-wanted+1))%HEALTH_EVENTS);
    const HealthEvent &e=healthEvents[index];
    char line[96];
    snprintf(line,sizeof(line),"# EV;%lu;%lu;%u;%ld\n",
      (unsigned long)e.timeMs,
      (unsigned long)epochForSample(e.timeMs),
      (unsigned)e.code,(long)e.detail);
    sdAppend(line);
    healthSavedSeq=e.seq;
  }
#endif
}
void sdService(){
#if ODL_ENABLE_SD
  if(!sdLogging)return;
  sdLogQueuedHealthEvents();
  // Copy one event per short critical section. SD I/O is outside the ISR.
  for(uint8_t n=0;n<16;++n){
    DigitalEdge found={};bool available=false;
    noInterrupts();
    const uint8_t count=digitalEdgeUsed;
    if(count){
      const uint8_t first=(uint8_t)((digitalEdgeHead+DIGITAL_EVENT_CAPACITY-count)%DIGITAL_EVENT_CAPACITY);
      const uint32_t oldest=digitalEdges[first].sequence;
      uint32_t wanted=sdLastEdgeSeq+1;
      if(wanted<oldest){sdMissedEdges+=(oldest-wanted);wanted=oldest;}
      const uint32_t index=wanted-oldest;
      if(index<count){found=digitalEdges[(first+index)%DIGITAL_EVENT_CAPACITY];available=true;}
    }
    interrupts();
    if(!available)break;
    // State mode avoids both high-rate SD rows and expensive snprintf().
    // The IRQ still measures and counts every physical edge in RAM.
    if(found.channel<6||found.channel>7||
       digitalProcessing.mode[found.channel-6]==DIGITAL_MODE_EDGES){
      char line[96];
      snprintf(line,sizeof(line),"E;%lu;%lu;%u;%u;%u\n",
        (unsigned long)found.timeMs,(unsigned long)found.sequence,
        (unsigned)found.microPart,(unsigned)found.channel,(unsigned)found.level);
      sdAppend(line);
    }
    sdLastEdgeSeq=found.sequence;
  }
  // Store a synthetic digital E record only when the AC-presence or filtered DC state changes.
  // Its sequence is the underlying physical-edge cursor; deliberate gaps
  // in those numbers are expected in mode 1 and NOT lost CSV events.
  const uint32_t now=millis();
  for(uint8_t idx=0;idx<2;++idx){
    if(digitalProcessing.mode[idx]==DIGITAL_MODE_EDGES ||
       channels[idx+6].type!=DIGITAL)continue;
    const uint8_t state=processedDigitalLevel(idx,now);
    if(state==sdAcRecordedLevel[idx])continue;
    const uint32_t observed=digitalProcessing.mode[idx]==DIGITAL_MODE_AC_PRESENCE
      ? (state?now:(uint32_t)(acLastEdgeMs[idx]+DIGITAL_PRESENCE_RELEASE_MS))
      : dcStableSinceMs[idx];
    char derived[90];
    snprintf(derived,sizeof(derived),"E;%lu;%lu;0;%u;%u\n",
      (unsigned long)observed,(unsigned long)sdLastEdgeSeq,
      (unsigned)(idx+6),(unsigned)state);
    sdAppend(derived);
    sdAcRecordedLevel[idx]=state;
    ++sdAcStateChanges;
  }
  // Buffer-flush and FAT-sync clocks are deliberately independent.
  if(sdWriteUsed && (uint32_t)(millis()-sdLastFlushMs)>=2000UL)sdFlush();
  sdSyncIfDue();
#endif
}

// One bounded read of the newest pre-existing session on boot. Does not
// overwrite, truncate, repair or rename damaged files.
void sdInspectPreviousFile(){
#if ODL_ENABLE_SD
  sdPreviousIncomplete=false;sdPreviousName[0]=0;
  sdLastKnownNumber=10000;
  sdNextFileNumber=0;
  sdDirectoryIndexed=false;
  if(!sdReady)return;
  File root=SD.open("/");
  if(!root)return;
  int highest=-1;
  uint16_t entries=0;
  bool scanCapped=false;
  while(true){
    File entry=root.openNextFile();
    if(!entry)break;
    const String name=entry.name();
    if(!entry.isDirectory() && name.length()==11 &&
       name.startsWith("ODL") && name.endsWith(".CSV")){
      bool digits=true;
      for(uint8_t i=3;i<7;++i)if(name[i]<'0'||name[i]>'9')digits=false;
      if(digits){const int n=name.substring(3,7).toInt();
        if(n>highest){highest=n;strncpy(sdPreviousName,name.c_str(),sizeof(sdPreviousName)-1);}}
    }
    entry.close();
    // Never monopolize the CPU for a large card directory.
    if((++entries%8)==0)consumeCaptureQueue();
    if(entries>=10000){scanCapped=true;break;}
  }
  root.close();
  if(scanCapped)return; // A truncated directory cannot safely determine the maximum.
  sdDirectoryIndexed=true;
  if(highest<0)return;
  sdLastKnownNumber=(uint16_t)highest;
  sdNextFileNumber=(uint16_t)(highest+1); // 10000: IDs exhausted.
  File f=SD.open(sdPreviousName,FILE_READ);
  if(!f)return;
  const uint32_t size=f.size();
  char first[160]={},last[256]={};
  int readCount=f.read((uint8_t*)first,sizeof(first)-1);
  size_t n=readCount>0?(size_t)readCount:0;first[n]=0;
  const bool marked=strstr(first,"SESSION_BEGIN=1")!=nullptr;
  if(size>sizeof(last)-1)f.seek(size-(sizeof(last)-1));
  readCount=f.read((uint8_t*)last,sizeof(last)-1);
  n=readCount>0?(size_t)readCount:0;last[n]=0;
  f.close();
  const bool clean=strstr(last,"# END;")!=nullptr;
  if(marked && !clean){
    sdPreviousIncomplete=true;
    healthEvent(EV_PRIOR_UNCLEAN,highest);
  }
  sdPreviousInspectionMs=millis();
#endif
}

void sdSetup(){
#if ODL_ENABLE_SD
  // Keep the 1.0.3-compatible, single SD.begin() sequence.
  // Do not probe Sd2Card/SdVolume before the SD library owns the bus.
  sdVolumeKiB=0;
  sdLastInitAttemptMs=millis();
  ++sdInitAttempts;
  Serial.println(F("SD init: single SD.begin"));
  sdReady=SD.begin(ODL_SD_CS_PIN);
  if(sdReady)sdInspectPreviousFile();
  Serial.println(sdReady?"SD detectado no arranque":"SD nao detectado; modo RAM/Safari");
#else
  sdReady=false;
#endif
}
void sdRecoveryService(){
#if ODL_ENABLE_SD
  if(sdReady||sdLogging)return;
  // Depois de 3 tentativas automáticas, deixar de bloquear o loop.
  // A intervenção de diagnóstico é comandada explicitamente via Serial.
  if(sdInitAttempts>=SD_MAX_AUTO_INIT_ATTEMPTS)return;
  if((uint32_t)(millis()-sdLastInitAttemptMs)<SD_RETRY_INTERVAL_MS)return;
  // SD.begin() can block the Web server. Defer retries during active
  // monitoring; the logger will retry once the browser is disconnected.
  if(lastHttpActivityMs && (uint32_t)(millis()-lastHttpActivityMs)<20000UL)return;
  sdLastInitAttemptMs=millis();
  ++sdInitAttempts;
  // Not an electrical power cycle: a stuck SD controller may still refuse.
  const uint32_t began=millis();
  const bool ok=SD.begin(ODL_SD_CS_PIN);
  sdLastRetryDurationMs=(uint32_t)(millis()-began);
  if(!ok){
    if(sdInitAttempts>=SD_MAX_AUTO_INIT_ATTEMPTS)
      Serial.println(F("SD: tentativas automaticas esgotadas; gravacao em RAM/Safari"));
    return;
  }
  sdReady=true;
  ++sdRecoveries;
  sdInspectPreviousFile();
  Serial.println(F("SD: recovered after delayed retry"));
#if ODL_SD_AUTOSTART
  if(sdStart())Serial.println(F("SD: automatic recording resumed"));
  else Serial.println(F("SD: card recovered but recording failed"));
#endif
#endif
}
// Uma unica experiencia manual, apenas quando a inicializacao SD falhou.
// Enviar S no Serial Monitor a 115200 baud (sem terminador de linha).
// E uma reinicializacao do periférico SPI, NAO um corte eletrico do SD.
// O diagnostico manual S da RC5e era experimental. Na RC5f foram
// observados caracteres S repetidos sem o utilizador os ter enviado,
// provocando dezenas de mensagens e possivel pressao sobre Serial/WiFi.
// Desativar a escuta por defeito, sem tocar no SD que está a gravar.
// Para testes de bancada deliberados, mudar esta macro para 1.
#ifndef ODL_SD_SPI_SERIAL_DIAG
#define ODL_SD_SPI_SERIAL_DIAG 0
#endif
void sdSerialDiagnosticService(){
#if ODL_ENABLE_SD && ODL_SD_SPI_SERIAL_DIAG
  // Evitar interrogar a porta USB a cada passagem do loop de aquisição.
  static uint32_t lastSerialPollMs=0;
  if((uint32_t)(millis()-lastSerialPollMs)<100UL)return;
  lastSerialPollMs=millis();
  if(!Serial.available())return;
  const int cmd=Serial.read();
  if(cmd!='S' && cmd!='s')return;
  if(sdReady||sdLogging||sdDownloadActive){
    // Ignorar comandos quando o SD está ocupado, sem inundar a USB.
    return;
  }
  const uint32_t began=millis();
  ++sdSpiRearmAttempts;
  Serial.println(F("SD SPI test: end/begin peripheral, then SD.begin (no power cycle)"));
  digitalWrite(ODL_SD_CS_PIN,HIGH);
  pinMode(ODL_SD_CS_PIN,OUTPUT);
  SPI.end();
  delay(25);
  SPI.begin();
  delay(25);
  sdLastInitAttemptMs=millis();
  ++sdInitAttempts;
  const bool recovered=SD.begin(ODL_SD_CS_PIN);
  sdLastSpiRearmDurationMs=(uint32_t)(millis()-began);
  if(!recovered){
    Serial.print(F("SD SPI test failed after ms: "));
    Serial.println(sdLastSpiRearmDurationMs);
    Serial.println(F("Card may require complete electrical power cycle"));
    return;
  }
  sdReady=true;
  ++sdRecoveries;
  ++sdSpiRearmSuccesses;
  sdInspectPreviousFile();
  Serial.print(F("SD SPI test recovered after ms: "));
  Serial.println(sdLastSpiRearmDurationMs);
#if ODL_SD_AUTOSTART
  if(sdStart())Serial.println(F("SD: automatic recording started"));
  else Serial.println(F("SD: card available, but new session could not be opened"));
#endif
#endif
}
void sdStop(){
#if ODL_ENABLE_SD
  if(sdLogging){
    // A clean trailer is a best-effort marker: it cannot make FAT writes atomic.
    sdService();
    char trailer[72];
    snprintf(trailer,sizeof(trailer),"# END;%lu;%lu\n",
      (unsigned long)millis(),(unsigned long)sdLoggedFrames);
    if(!sdWriteFault)sdAppend(trailer);
    sdFlush();
    if(sdWriteUsed){
      // Closing after a failed partial write cannot guarantee this suffix.
      sdDroppedBytes+=sdWriteUsed;
      sdWriteFault=true;
      ++sdWriteErrors;
      sdWriteUsed=0;
    }
    // Always force a final FAT sync on a clean stop, including rotation.
    sdSyncIfDue(true);
    sdFile.close();
  }
#endif
  if(sdLogging)healthEvent(EV_SD_OFF,(int32_t)sdLoggedFrames);
  sdLogging=false;
}
bool sdStart(bool preserveEdgeCursor){
#if ODL_ENABLE_SD
  if(!sdReady||sdLogging||!sdDirectoryIndexed)return false;
  // Never reuse a deleted number or overwrite existing CSV files.
  // The directory is scanned during sdSetup/recovery, not on every rotation.
  uint16_t number=sdNextFileNumber;
  for(;number<10000;++number){
    snprintf(sdFilename,sizeof(sdFilename),"ODL%04u.CSV",(unsigned)(number%10000U));
    if(!SD.exists(sdFilename))break;
  }
  if(number>=10000){sdFilename[0]=0;return false;}
  sdFile=SD.open(sdFilename,FILE_WRITE);
  if(!sdFile){++sdWriteErrors;return false;}
  sdNextFileNumber=(uint16_t)(number+1);
  sdLastKnownNumber=number;
  sdLogging=true;sdWriteUsed=0;sdBytesWritten=0;sdMissedEdges=0;
  sdLoggedFrames=0;sdLastFrameMs=0;sdOpenedMs=millis();
  for(uint8_t i=0;i<2;++i)sdAcRecordedLevel[i]=0;
  sdLastSyncMs=sdOpenedMs;sdNeedsSync=false;
  // A new CSV must not inherit events from the preceding stopped session.
  // Older events remain available in the 32-entry RAM journal.
  healthSavedSeq=healthSerial;
  healthEvent(EV_SD_ON,(int32_t)sdInitAttempts);
  sdWriteFault=false;
  // A fresh user session starts now; automatic rotation must keep the
  // previous event cursor so no edge in the close/open interval is skipped.
  if(!preserveEdgeCursor){
    noInterrupts();sdLastEdgeSeq=digitalEdgeSerial;interrupts();
  }
  char firstLine[96];
  snprintf(firstLine,sizeof(firstLine),
    "# OpenDataLogger %s;S=sample;E=edge;format=raw\n",ODL_FIRMWARE_VERSION);
  sdAppend(firstLine);
  sdAppend("# SESSION_BEGIN=1;CLEAN_END_REQUIRED=1\n");
  if(sdPreviousIncomplete){
    char recovery[64];
    snprintf(recovery,sizeof(recovery),"# PREVIOUS_INCOMPLETE=%s\n",sdPreviousName);
    sdAppend(recovery);
  }
  if(adaptive.enabled){
    char policy[100];
    snprintf(policy,sizeof(policy),"# ADAPTIVE;baseline=%lu;fast=%lu;hold=%lu;deltaRaw=%lu\n",
      (unsigned long)adaptive.baselineMs,(unsigned long)adaptive.fastMs,
      (unsigned long)adaptive.holdMs,(unsigned long)adaptive.thresholdRaw);
    sdAppend(policy);
  }
  char meta[128];
  // Per-file time anchor keeps differences <1 h even across millis() wrap.
  const uint32_t fileEpoch=epochForSample(sdOpenedMs);
  snprintf(meta,sizeof(meta),"# sample_ms=%lu;epoch_anchor=%lu;clock_ms=%lu;channels=",
    (unsigned long)sampleMs,(unsigned long)fileEpoch,(unsigned long)sdOpenedMs);
  sdAppend(meta);
  for(uint8_t i=0;i<activeCount;++i){
    snprintf(meta,sizeof(meta),"%s%u",i?",":"",(unsigned)activeIds[i]);sdAppend(meta);
  }
  sdAppend("\n# S;uptime_ms;unix_s;raw_0;raw_1;...\n# E;uptime_ms;sequence;us;channel;level\n");
  for(uint8_t idx=0;idx<2;++idx){
    snprintf(meta,sizeof(meta),"# D;%u;mode=%u;invert=%u;debounce_ms=%u;presence_edge_min=%u;off_ms=%lu\n",
      (unsigned)(idx+6),(unsigned)digitalProcessing.mode[idx],
      (unsigned)digitalProcessing.invert[idx],(unsigned)digitalProcessing.debounceMs[idx],
      (unsigned)DIGITAL_PRESENCE_MIN_EDGES,(unsigned long)DIGITAL_PRESENCE_RELEASE_MS);
    sdAppend(meta);
  }
  for(uint8_t i=0;i<activeCount;++i){
    const uint8_t id=activeIds[i];const Channel &ch=channels[id];
    snprintf(meta,sizeof(meta),"# C;%u;%u;%.6f;%.6f;%.2f;%.2f;%.2f;%.3f\n",
      (unsigned)id,(unsigned)ch.type,(double)ch.gain,(double)ch.offset,
      (double)ch.rFixed,(double)ch.r25,(double)ch.beta,(double)ch.temperatureTrim);
    sdAppend(meta);
    // Channel name metadata (no effect on raw sample size).
    char safeName[20]={};
    strncpy(safeName,ch.name,sizeof(safeName)-1);
    for(size_t p=0;safeName[p];++p)if(safeName[p]==';'||safeName[p]=='\r'||safeName[p]=='\n')safeName[p]=' ';
    snprintf(meta,sizeof(meta),"# N;%u;%s\n",(unsigned)id,safeName);
    sdAppend(meta);
  }
  sdFlush();return true;
#else
  return false;
#endif
}
void sdRotateIfNeeded(){
#if ODL_ENABLE_SD
  if(!sdLogging||!sdReady||sdResumePending)return;
  if((uint32_t)(millis()-sdOpenedMs)<SD_ROTATE_AFTER_MS &&
     sdFile.size() < SD_ROTATE_AT_BYTES)return;
  sdStop();
  if(!sdStart(true))++sdWriteErrors;
#endif
}
void sendSdStatus(WiFiClient &c){
  BufferedHttpPrint out(c);headers(out,"application/json");
  out.print(F("{\"compiled\":"));out.print(ODL_ENABLE_SD);
  out.print(F(",\"ready\":"));out.print(sdReady?1:0);
  out.print(F(",\"logging\":"));out.print(sdLogging?1:0);
  out.print(F(",\"file\":"));jsonText(out,sdFilename);
  out.print(F(",\"bytes\":"));out.print(sdBytesWritten);
  out.print(F(",\"bufferedBytes\":"));out.print(sdWriteUsed);
  out.print(F(",\"frames\":"));out.print(sdLoggedFrames);
  out.print(F(",\"lastFrameMs\":"));out.print(sdLastFrameMs);
  out.print(F(",\"lastWriteAgeMs\":"));out.print(sdLogging?(uint32_t)(millis()-sdLastFlushMs):0);
  out.print(F(",\"lastSyncAgeMs\":"));out.print(sdLogging?(uint32_t)(millis()-sdLastSyncMs):0);
  out.print(F(",\"syncCount\":"));out.print(sdSyncCount);
  out.print(F(",\"maxSdWriteUs\":"));out.print(sdMaxWriteUs);
  out.print(F(",\"maxSdSyncUs\":"));out.print(sdMaxSyncUs);
  out.print(F(",\"sdNeedsSync\":"));out.print(sdNeedsSync?1:0);
  out.print(F(",\"volumeKiB\":"));out.print(sdVolumeKiB);
  out.print(F(",\"resumePending\":"));out.print(sdResumePending?1:0);
  out.print(F(",\"errors\":"));out.print(sdWriteErrors);
  out.print(F(",\"missedEdges\":"));out.print(sdMissedEdges);
  out.print(F(",\"initAttempts\":"));out.print(sdInitAttempts);
  out.print(F(",\"recoveries\":"));out.print(sdRecoveries);
  out.print(F(",\"lastRetryDurationMs\":"));out.print(sdLastRetryDurationMs);
  out.print(F(",\"retryHalted\":"));out.print((!sdReady&&sdInitAttempts>=SD_MAX_AUTO_INIT_ATTEMPTS)?1:0);
  out.print(F(",\"spiRearmAttempts\":"));out.print(sdSpiRearmAttempts);
  out.print(F(",\"spiRearmSuccesses\":"));out.print(sdSpiRearmSuccesses);
  out.print(F(",\"lastSpiRearmDurationMs\":"));out.print(sdLastSpiRearmDurationMs);
  out.print(F(",\"partialWrites\":"));out.print(sdPartialWrites);
  out.print(F(",\"droppedBytes\":"));out.print(sdDroppedBytes);
  out.print(F(",\"writeFault\":"));out.print(sdWriteFault?1:0);
  out.print(F(",\"previousIncomplete\":"));out.print(sdPreviousIncomplete?1:0);
  out.print(F(",\"previousFile\":"));jsonText(out,sdPreviousName);
  out.print(F(",\"nextFileNumber\":"));out.print(sdNextFileNumber);
  out.print(F(",\"directoryIndexed\":"));out.print(sdDirectoryIndexed?1:0);
  out.print(F(",\"downloadActive\":"));out.print(sdDownloadActive?1:0);
  out.print(F(",\"downloadBytesSent\":"));out.print(sdDownloadBytesSent);
  out.print(F(",\"downloadExpectedBytes\":"));out.print(sdDownloadExpectedBytes);
  out.print(F(",\"downloadsCompleted\":"));out.print(sdDownloadCompleted);
  out.print(F(",\"downloadsAborted\":"));out.print(sdDownloadAborted);
  out.print(F(",\"downloadMaxWriteUs\":"));out.print(sdDownloadMaxWriteUs);
  out.print(F(",\"downloadWriteCalls\":"));out.print(sdDownloadWriteCalls);
  out.print(F(",\"downloadSlowWrites\":"));out.print(sdDownloadSlowWrites);
  out.print(F(",\"downloadChunkBytes\":"));out.print(sdDownloadChunkBytes);
  out.print(F(",\"downloadDeferrals\":"));out.print(sdDownloadDeferrals);
  out.print(F(",\"downloadLastWriteUs\":"));out.print(sdDownloadLastWriteUs);
  out.print(F(",\"downloadAgeMs\":"));out.print(sdDownloadActive?millis()-sdDownloadStartedMs:0);
  out.print(F(",\"acStateChanges\":"));out.print(sdAcStateChanges);
  out.println('}');out.finish();
}
// Strict destructive-operation API. Only files generated by this logger
// may be removed; admin credential checked over POST. HTTP remains unencrypted,
// so only use on a trusted isolated LAN, never expose to the internet.
static bool sdSafeRecordName(const String &name){
  if(name.length()!=11||!name.startsWith("ODL")||!name.endsWith(".CSV"))return false;
  for(uint8_t i=3;i<7;++i)if(name[i]<'0'||name[i]>'9')return false;
  return true;
}
void handleSdDelete(WiFiClient &c,const String &body){
  const String supplied=param(body,"admin");
  if(strlen(ODL_WEB_ADMIN_KEY)<12 ||
     strcmp(ODL_WEB_ADMIN_KEY,"ALTERAR_CODIGO_ADMIN_FORTE")==0 ||
     supplied!=ODL_WEB_ADMIN_KEY){
    sendHttpError(c,"403 Forbidden","Codigo de administracao invalido");return;
  }
#if ODL_ENABLE_SD
  if(!sdReady){sendHttpError(c,"503 Service Unavailable","Cartao SD indisponivel");return;}
  if(sdDownloadActive){
    sendHttpError(c,"409 Conflict","Aguardar fim do download antes de apagar ficheiros");return;
  }
  const String action=param(body,"action");
  const String name=param(body,"name");
  if(action=="one"){
    if(!sdSafeRecordName(name)){sendHttpError(c,"400 Bad Request","Nome de ficheiro invalido");return;}
    if(sdLogging && name==sdFilename){
      sendHttpError(c,"409 Conflict","Nao apagar ficheiro aberto em gravacao");return;
    }
    if(!SD.exists(name.c_str())){
      sendHttpError(c,"404 Not Found","Ficheiro nao encontrado");return;
    }
    if(!SD.remove(name.c_str())){
      sendHttpError(c,"500 Internal Server Error","Falha ao apagar ficheiro");return;
    }
    sendShortJson(c,"{\"ok\":true,\"deleted\":1,\"failed\":0}");return;
  }
  if(action=="all"){
    // Close only the SD recording session; acquisition timer stays active.
    const bool restart=sdLogging;
    if(restart)sdStop();
    unsigned deleted=0,failed=0;
    // Re-open the directory for each iteration: deleting while iterating a
    // FAT directory can invalidate the iterator, so avoid that ambiguity.
    for(unsigned iteration=0;iteration<300;++iteration){
      File root=SD.open("/");
      if(!root){++failed;break;}
      String target="";
      while(true){
        File entry=root.openNextFile();
        if(!entry)break;
        const String candidate=entry.name();
        const bool good=!entry.isDirectory()&&sdSafeRecordName(candidate);
        entry.close();
        if(good){target=candidate;break;}
      }
      root.close();
      if(!target.length())break;
      if(SD.remove(target.c_str()))++deleted;
      else{++failed;break;}
      serviceBackgroundDuringPage();
    }
    bool resumed=true;
    if(restart)resumed=sdStart();
    char answer[120];
    snprintf(answer,sizeof(answer),"{\"ok\":%s,\"deleted\":%u,\"failed\":%u,\"resumed\":%s}",
      (failed==0&&resumed)?"true":"false",deleted,failed,resumed?"true":"false");
    if(failed||!resumed){
      c.println(F("HTTP/1.1 500 Internal Server Error"));
      c.println(F("Content-Type: application/json"));
      c.println(F("Cache-Control: no-store"));
      c.println(F("Connection: close"));c.println();c.println(answer);
    }else sendShortJson(c,answer);
    return;
  }
  sendHttpError(c,"400 Bad Request","Operacao de eliminacao invalida");
#else
  (void)body;sendHttpError(c,"501 Not Implemented","Suporte SD desactivado");
#endif
}
void sendSdList(WiFiClient &c){
  BufferedHttpPrint out(c);headers(out,"application/json");
  out.print(F("{\"files\":["));
#if ODL_ENABLE_SD
  if(sdReady){
    File root=SD.open("/");
    bool first=true;
    if(root){
      while(true){
        File f=root.openNextFile();if(!f)break;
        String name=f.name();
        if(!f.isDirectory()&&name.startsWith("ODL")&&name.length()<=12){
          if(!first)out.print(',');
          first=false;
          jsonText(out,name.c_str());
        }
        f.close();
      }
      root.close();
    }
  }
#endif
  out.println(F("]}"));out.finish();
}
// A streaming transfer is sliced across loop() iterations; the server can
// answer other requests while a large CSV is being sent. The source must be
// a closed file. File deletion is refused while the download is active.
void sdDownloadFinish(bool success){
#if ODL_ENABLE_SD
  if(!sdDownloadActive)return;
  sdDownloadFile.close();
  sdDownloadClient.stop();
  sdDownloadActive=false;
  sdDownloadLength=sdDownloadOffset=0;
  if(success)++sdDownloadCompleted;
  else ++sdDownloadAborted;
#else
  (void)success;
#endif
}

bool beginSdDownload(WiFiClient &c,const String &url){
#if ODL_ENABLE_SD
  const String file=param(url,"name");
  if(!sdReady || !sdSafeRecordName(file)){
    sendHttpError(c,"400 Bad Request","Nome de sessao invalido ou cartao indisponivel");return false;
  }
  if(sdDownloadActive){
    sendHttpError(c,"409 Conflict","Ja existe uma transferencia CSV activa");return false;
  }
  if(sdLogging && file==sdFilename){
    sendHttpError(c,"409 Conflict","Parar gravacao antes de descarregar esta sessao");return false;
  }
  sdDownloadFile=SD.open(file.c_str(),FILE_READ);
  if(!sdDownloadFile){
    sendHttpError(c,"404 Not Found","Sessao nao encontrada");return false;
  }
  // WiFiS3::write() may block for many seconds on network backpressure.
  // Refuse large downloads unless the browser explicitly acknowledges risk.
  const uint32_t fileBytes=(uint32_t)sdDownloadFile.size();
  if(fileBytes>1048576UL && param(url,"allowSlow")!="1"){
    sdDownloadFile.close();
    sendHttpError(c,"409 Conflict","CSV maior que 1 MB: confirme o download lento na interface");
    return false;
  }
  // Retain a copy of the WiFiClient socket handle in the transfer state.
  sdDownloadClient=c;
  sdDownloadActive=true;
  sdDownloadLength=sdDownloadOffset=0;
  sdDownloadBytesSent=0;
  sdDownloadExpectedBytes=(uint32_t)sdDownloadFile.size();
  sdDownloadLastProgressMs=millis();
  sdDownloadStartedMs=sdDownloadLastProgressMs;
  sdDownloadWriteCalls=0;sdDownloadSlowWrites=0;
  sdDownloadChunkBytes=1024;sdDownloadFastWrites=0;
  sdDownloadDeferrals=0;sdDownloadLastWriteUs=0;
  c.println(F("HTTP/1.1 200 OK"));
  c.println(F("Content-Type: text/csv; charset=utf-8"));
  c.print(F("Content-Length: "));c.println(sdDownloadExpectedBytes);
  c.println(F("Cache-Control: no-store"));
  c.print(F("Content-Disposition: attachment; filename=\""));
  c.print(file);c.println(F("\""));
  c.println(F("Connection: close"));c.println();
  return true;
#else
  (void)url;
  sendHttpError(c,"501 Not Implemented","Suporte SD desactivado");return false;
#endif
}

void sdDownloadService(){
#if ODL_ENABLE_SD
  if(!sdDownloadActive)return;
  const uint32_t now=millis();
  // WiFiClient.connected() triggers extra modem round trips on WiFiS3.
  // A no-progress timeout is cheaper during a large streaming transfer.
  if((uint32_t)(now-sdDownloadLastProgressMs)>15000UL){
    sdDownloadFinish(false);return;
  }
  // One <=1024-byte data chunk per loop iteration. Partial TCP writes are
  // retained and retried on subsequent iterations without losing bytes.
  if(sdDownloadOffset==sdDownloadLength){
    if(sdDownloadBytesSent>=sdDownloadExpectedBytes){
      sdDownloadFinish(true);return;
    }
    if(!sdDownloadFile.available()){
      sdDownloadFinish(false);return;
    }
    const int count=sdDownloadFile.read(sdDownloadBuffer,sizeof(sdDownloadBuffer));
    if(count<=0){sdDownloadFinish(false);return;}
    sdDownloadLength=(uint16_t)count;
    sdDownloadOffset=0;
  }
  // The GPT samples into a FIFO. Never initiate another WiFi write when
  // the queue is already accumulating frames; let the next loop drain it.
  uint8_t depth;
  noInterrupts();
  depth=(uint8_t)((captureWrite+CAPTURE_QUEUE_SIZE-captureRead)%CAPTURE_QUEUE_SIZE);
  interrupts();
  if(acquisitionTimerReady && depth>=8){++sdDownloadDeferrals;return;}
  const uint16_t pending=(uint16_t)(sdDownloadLength-sdDownloadOffset);
  const uint16_t slice=pending<sdDownloadChunkBytes?pending:sdDownloadChunkBytes;
  const uint32_t beganUs=micros();
  const size_t written=sdDownloadClient.write(sdDownloadBuffer+sdDownloadOffset,slice);
  const uint32_t elapsedUs=(uint32_t)(micros()-beganUs);
  sdDownloadLastWriteUs=elapsedUs;
  if(elapsedUs>sdDownloadMaxWriteUs)sdDownloadMaxWriteUs=elapsedUs;
  ++sdDownloadWriteCalls;
  if(elapsedUs>=250000UL)++sdDownloadSlowWrites;
  // A single WiFiS3 write can STILL block for seconds: adaptive sizing
  // reduces exposure on subsequent writes, not the current blocking call.
  if(elapsedUs>=500000UL){
    sdDownloadFastWrites=0;
    if(sdDownloadChunkBytes>128)sdDownloadChunkBytes/=2;
  }else if(written && elapsedUs<200000UL && !sdLogging){
    if(sdDownloadFastWrites<16)++sdDownloadFastWrites;
    if(sdDownloadFastWrites>=8 && sdDownloadChunkBytes<1024){
      sdDownloadChunkBytes*=2;sdDownloadFastWrites=0;
    }
  }else sdDownloadFastWrites=0;
  if(written){
    sdDownloadOffset+=(uint16_t)written;
    sdDownloadBytesSent+=(uint32_t)written;
    sdDownloadLastProgressMs=millis();
  }
#endif
}
