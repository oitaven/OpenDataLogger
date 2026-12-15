#!/usr/bin/env python3
"""Exercise the *actual* RC2g header with host mocks: modes, EEPROM, debounce/rate.
Host compile only; UNO R4 Verify and physical tests remain mandatory.
"""
from pathlib import Path
import subprocess, tempfile
root=Path(__file__).resolve().parents[1]
code=(root/'DigitalProcessing.h').read_text()
prefix=r'''
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
using std::size_t;
struct StoredSettings {uint8_t reserved[500];};
struct AdvancedStore {uint8_t reserved[250];};
struct NetSettings {uint8_t reserved[300];};
struct MockEEPROM {
  uint8_t bytes[2048]{};
  template<class T> void get(int off,T& obj){assert(off+(int)sizeof(T)<2048);memcpy(&obj,bytes+off,sizeof(T));}
  template<class T> void put(int off,const T& obj){assert(off+(int)sizeof(T)<2048);memcpy(bytes+off,&obj,sizeof(T));}
} EEPROM;
uint32_t checksumBytes(const void* ptr,size_t n){
 auto p=(const uint8_t*)ptr;uint32_t h=2166136261UL;
 for(size_t i=0;i<n;++i){h^=p[i];h*=16777619UL;}return h;
}
volatile uint8_t digitalPrevious[2]={0,0};
uint32_t mockNow=0;
uint32_t millis(){return mockNow;}
void noInterrupts(){}void interrupts(){}
'''
exercise=r'''
int main(){
  // Migrate old V1 storage: preserve modes, new debounce defaults to 100ms.
  DigitalProcessingSettingsV1 old{};
  old.magic=DIGITAL_PROCESSING_MAGIC;old.version=1;old.mode[0]=1;old.mode[1]=0;
  old.checksum=checksumBytes(&old,offsetof(DigitalProcessingSettingsV1,checksum));
  EEPROM.put(digitalConfigAddress(),old);
  loadDigitalProcessing();
  assert(digitalProcessing.mode[0]==DIGITAL_MODE_AC_PRESENCE);
  assert(digitalProcessing.debounceMs[1]==100);
  digitalProcessing.mode[0]=DIGITAL_MODE_STATE;
  digitalProcessing.invert[0]=1;
  digitalProcessing.debounceMs[0]=100;
  saveDigitalProcessing();
  digitalProcessingDefaults();loadDigitalProcessing();
  assert(digitalProcessing.mode[0]==2 && digitalProcessing.invert[0]==1);
  assert(digitalProcessing.debounceMs[0]==100);
  // Filter raw change, delay 100ms, then invert processed level.
  mockNow=100;digitalPrevious[0]=0;resetDigitalProcessingRuntime();
  assert(processedDigitalLevel(0,100)==1);
  digitalPrevious[0]=1;recordPhysicalEdge(0,200);
  digitalStateService(250);assert(processedDigitalLevel(0,250)==1);
  digitalStateService(300);assert(processedDigitalLevel(0,300)==0);
  // Repeated bounces should not change stable state before timeout.
  digitalPrevious[0]=0;recordPhysicalEdge(0,350);
  digitalPrevious[0]=1;recordPhysicalEdge(0,360);
  digitalStateService(450);assert(processedDigitalLevel(0,450)==0);
  digitalProcessing.mode[0]=DIGITAL_MODE_AC_PRESENCE;
  resetAcPresence();
  for(uint32_t t=1000;t<=1030;t+=10){recordPhysicalEdge(0,t);observeAcEdge(0,t);}
  assert(processedDigitalLevel(0,1030)==1);
  assert(processedDigitalLevel(0,1380)==0);
  // Approximate flanks/s computed in loop once a second, not in the ISR.
  edgeRateWindowMs=1000;edgeRateLastCount[0]=physicalEdgeCount[0];
  for(uint32_t i=0;i<100;++i)recordPhysicalEdge(0,1100+i*10);
  digitalStateService(2000);
  assert(edgeRatePerSecond[0]>=100);
  assert(physicalEdgeCount[1]==0);
  puts("PASS RC2g actual C++ modes + EEPROM migration + debounce + inversion + edge rates");
}
'''
with tempfile.TemporaryDirectory() as d:
 src=Path(d)/'rc2g.cpp';exe=Path(d)/'rc2g';src.write_text(prefix+code+exercise)
 subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror',str(src),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
