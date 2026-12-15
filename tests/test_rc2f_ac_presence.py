#!/usr/bin/env python3
"""Compile/exercise the actual AC-presence state detector and EEPROM extension.
Host simulation only; does not replace Arduino Renesas Verify or 50 Hz optocoupler tests.
"""
from pathlib import Path
import subprocess, tempfile
root=Path(__file__).resolve().parents[1]
code=(root/'DigitalProcessing.h').read_text()
prefix=r'''
#include <cassert>
#include <cmath>
#include <cstring>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>
using std::size_t;
struct StoredSettings {uint8_t reserved[500];};
struct AdvancedStore {uint8_t reserved[250];};
struct NetSettings {uint8_t reserved[300];};
struct MockEEPROM {
  uint8_t bytes[2048]{};
  template<typename T>void get(int off,T& obj){assert(off>=0 && off+(int)sizeof(T)<2048);memcpy(&obj,bytes+off,sizeof(T));}
  template<typename T>void put(int off,const T& obj){assert(off>=0 && off+(int)sizeof(T)<2048);memcpy(bytes+off,&obj,sizeof(T));}
} EEPROM;
uint32_t checksumBytes(const void* ptr,size_t n){
  auto p=(const uint8_t*)ptr;uint32_t h=2166136261UL;
  for(size_t i=0;i<n;++i){h^=p[i];h*=16777619UL;}
  return h;
}
volatile uint8_t digitalPrevious[2]={0,0};
uint32_t mockNow=0;
uint32_t millis(){return mockNow;}
void noInterrupts(){}void interrupts(){}
'''
exercise=r'''
int main(){
 loadDigitalProcessing();
 assert(digitalModeForChannel(6)==0 && digitalModeForChannel(7)==0);
 digitalProcessing.mode[0]=1;saveDigitalProcessing();
 digitalProcessing.mode[0]=0;loadDigitalProcessing();
 assert(digitalModeForChannel(6)==1 && digitalModeForChannel(7)==0);
 resetAcPresence();
 assert(acPresenceLevel(0,1000)==0);
 observeAcEdge(0,1000);observeAcEdge(0,1010);observeAcEdge(0,1020);
 assert(acPresenceLevel(0,1020)==0);
 observeAcEdge(0,1030);
 assert(acPresenceLevel(0,1030)==1);
 assert(acPresenceLevel(0,1379)==1);
 assert(acPresenceLevel(0,1380)==0);
 // Isolated spikes/bounces do not qualify as sustained AC.
 resetAcPresence();
 observeAcEdge(0,2000);observeAcEdge(0,2001);observeAcEdge(0,2002);
 assert(acPresenceLevel(0,2003)==0);
 observeAcEdge(0,2200);observeAcEdge(0,2210);observeAcEdge(0,2220);
 assert(acPresenceLevel(0,2220)==0);
 observeAcEdge(0,2230);assert(acPresenceLevel(0,2230)==1);
 // Once 50 Hz stops, presence is lost; it takes a fresh streak to re-arm.
 assert(acPresenceLevel(0,2580)==0);
 observeAcEdge(0,3000);assert(acPresenceLevel(0,3000)==0);
 observeAcEdge(0,3010);observeAcEdge(0,3020);observeAcEdge(0,3030);
 assert(acPresenceLevel(0,3030)==1);
 puts("PASS RC2g: EEPROM isolated, AC-state 50Hz streak, debounce, 350ms timeout");
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'ac.cpp';exe=Path(d)/'ac'
 p.write_text(prefix+code+exercise)
 subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror',str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
