// RC2g digital processing. No allocations or IO in IRQ paths.
// Mode values retain RC2f EEPROM semantics: 0=RAW, 1=AC, 2=STATE.
#ifndef ODL_DIGITAL_PROCESSING_H
#define ODL_DIGITAL_PROCESSING_H
constexpr uint32_t DIGITAL_PROCESSING_MAGIC=0x4F444450UL;
constexpr uint8_t DIGITAL_MODE_EDGES=0;
constexpr uint8_t DIGITAL_MODE_AC_PRESENCE=1;
constexpr uint8_t DIGITAL_MODE_STATE=2;
constexpr uint8_t DIGITAL_PRESENCE_MIN_EDGES=4;
constexpr uint32_t DIGITAL_PRESENCE_MAX_GAP_MS=30UL;
constexpr uint32_t DIGITAL_PRESENCE_MIN_GAP_MS=2UL;
constexpr uint32_t DIGITAL_PRESENCE_RELEASE_MS=350UL;
struct DigitalProcessingSettingsV1 {
  uint32_t magic;
  uint8_t version;
  uint8_t mode[2];
  uint8_t reserved;
  uint32_t checksum;
};
struct DigitalProcessingSettings {
  uint32_t magic;
  uint8_t version;
  uint8_t mode[2];
  uint8_t reserved;
  uint8_t invert[2];
  uint16_t debounceMs[2];
  uint32_t checksum;
};
DigitalProcessingSettings digitalProcessing={};
int digitalConfigAddress(){return (int)(sizeof(StoredSettings)+sizeof(AdvancedStore)+sizeof(NetSettings));}
uint8_t digitalModeForChannel(uint8_t id){
  return id>=6 && id<8?digitalProcessing.mode[id-6]:DIGITAL_MODE_EDGES;
}
void digitalProcessingDefaults(){
  memset(&digitalProcessing,0,sizeof(digitalProcessing));
  digitalProcessing.magic=DIGITAL_PROCESSING_MAGIC;
  digitalProcessing.version=2;
  digitalProcessing.debounceMs[0]=100;
  digitalProcessing.debounceMs[1]=100;
}
void loadDigitalProcessing(){
  EEPROM.get(digitalConfigAddress(),digitalProcessing);
  const uint32_t check=checksumBytes(&digitalProcessing,offsetof(DigitalProcessingSettings,checksum));
  bool valid=digitalProcessing.magic==DIGITAL_PROCESSING_MAGIC &&
    digitalProcessing.version==2 && digitalProcessing.checksum==check;
  if(valid){
    for(uint8_t i=0;i<2;++i){
      if(digitalProcessing.mode[i]>DIGITAL_MODE_STATE || digitalProcessing.invert[i]>1 ||
         digitalProcessing.debounceMs[i]>1000)valid=false;
    }
  }
  if(valid)return;
  DigitalProcessingSettingsV1 older={};
  EEPROM.get(digitalConfigAddress(),older);
  const bool oldValid=older.magic==DIGITAL_PROCESSING_MAGIC &&
    older.version==1 && older.mode[0]<=1 && older.mode[1]<=1 &&
    older.checksum==checksumBytes(&older,offsetof(DigitalProcessingSettingsV1,checksum));
  digitalProcessingDefaults();
  if(oldValid){ // Keep the 2 earlier channel modes when upgrading.
    digitalProcessing.mode[0]=older.mode[0];
    digitalProcessing.mode[1]=older.mode[1];
  }
  // No automatic EEPROM writes at startup. Save on explicit config change.
}
void saveDigitalProcessing(){
  digitalProcessing.magic=DIGITAL_PROCESSING_MAGIC;
  digitalProcessing.version=2;
  digitalProcessing.checksum=checksumBytes(&digitalProcessing,offsetof(DigitalProcessingSettings,checksum));
  EEPROM.put(digitalConfigAddress(),digitalProcessing);
}
// IRQ-only counters and timestamps. Apart from raw-edge storage, the ISR
// does just a handful of volatile stores. Statistical division is in loop().
volatile uint8_t acEdgeStreak[2]={0,0};
volatile uint8_t acConfirmed[2]={0,0};
volatile uint32_t acLastEdgeMs[2]={0,0};
volatile uint32_t physicalEdgeCount[2]={0,0};
volatile uint32_t physicalLastEdgeMs[2]={0,0};
uint32_t edgeRateLastCount[2]={0,0};
uint32_t edgeRateWindowMs=0;
uint32_t edgeRatePerSecond[2]={0,0};
uint8_t dcStableLevel[2]={0,0};
uint32_t dcStableSinceMs[2]={0,0};
void recordPhysicalEdge(uint8_t idx,uint32_t instantMs){
  ++physicalEdgeCount[idx];
  physicalLastEdgeMs[idx]=instantMs;
}
void observeAcEdge(uint8_t idx,uint32_t instantMs){
  const uint32_t delta=(uint32_t)(instantMs-acLastEdgeMs[idx]);
  if(delta>=DIGITAL_PRESENCE_MIN_GAP_MS && delta<=DIGITAL_PRESENCE_MAX_GAP_MS){
    if(acEdgeStreak[idx]<DIGITAL_PRESENCE_MIN_EDGES)++acEdgeStreak[idx];
  }else if(delta>DIGITAL_PRESENCE_MAX_GAP_MS){
    acEdgeStreak[idx]=1;
    acConfirmed[idx]=0;
  }
  acLastEdgeMs[idx]=instantMs;
  if(acEdgeStreak[idx]>=DIGITAL_PRESENCE_MIN_EDGES)acConfirmed[idx]=1;
}
uint8_t acPresenceLevel(uint8_t idx,uint32_t atMs){
  return acConfirmed[idx] &&
    (uint32_t)(atMs-acLastEdgeMs[idx])<DIGITAL_PRESENCE_RELEASE_MS ? 1:0;
}
uint8_t dcFilteredLevel(uint8_t idx){
  const uint8_t level=dcStableLevel[idx];
  return level ^ (digitalProcessing.invert[idx]?1:0);
}
void digitalStateService(uint32_t now){
  if(!edgeRateWindowMs)edgeRateWindowMs=now;
  const uint32_t elapsed=(uint32_t)(now-edgeRateWindowMs);
  if(elapsed>=1000UL){
    noInterrupts();
    const uint32_t counts[2]={physicalEdgeCount[0],physicalEdgeCount[1]};
    interrupts();
    for(uint8_t idx=0;idx<2;++idx){
      edgeRatePerSecond[idx]=(uint32_t)(((uint64_t)(counts[idx]-edgeRateLastCount[idx])*1000ULL)/elapsed);
      edgeRateLastCount[idx]=counts[idx];
    }
    edgeRateWindowMs=now;
  }
  for(uint8_t idx=0;idx<2;++idx){
    uint8_t raw;
    uint32_t changed;
    noInterrupts();raw=digitalPrevious[idx];changed=physicalLastEdgeMs[idx];interrupts();
    if(raw==dcStableLevel[idx])continue;
    if((uint32_t)(now-changed)>=digitalProcessing.debounceMs[idx]){
      dcStableLevel[idx]=raw;
      dcStableSinceMs[idx]=changed+digitalProcessing.debounceMs[idx];
    }
  }
}
uint8_t processedDigitalLevel(uint8_t idx,uint32_t now){
  const uint8_t mode=digitalProcessing.mode[idx];
  if(mode==DIGITAL_MODE_AC_PRESENCE)return acPresenceLevel(idx,now);
  if(mode==DIGITAL_MODE_STATE)return dcFilteredLevel(idx);
  return digitalPrevious[idx];
}
void resetAcPresence(){
  noInterrupts();
  for(uint8_t i=0;i<2;++i){
    acEdgeStreak[i]=0;acConfirmed[i]=0;acLastEdgeMs[i]=0;
  }
  interrupts();
}
void resetDigitalProcessingRuntime(){
  resetAcPresence();
  const uint32_t now=millis();
  noInterrupts();
  for(uint8_t i=0;i<2;++i){
    dcStableLevel[i]=digitalPrevious[i];
    dcStableSinceMs[i]=now;
    physicalLastEdgeMs[i]=now;
    edgeRateLastCount[i]=physicalEdgeCount[i];
    edgeRatePerSecond[i]=0;
  }
  interrupts();
  edgeRateWindowMs=now;
}
#endif
