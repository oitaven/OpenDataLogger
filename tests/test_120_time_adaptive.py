#!/usr/bin/env python3
"""Compile selected actual firmware functions against tiny host mocks.
Not a substitute for an Arduino Renesas build or hardware QA.
"""
from pathlib import Path
import subprocess, tempfile, re
src=Path(__file__).resolve().parents[1]/'OpenDataLogger.ino'
s=src.read_text()
def extract(start,end):
 i=s.index(start)
 j=s.index(end,i)
 return s[i:j]
clock=extract('uint32_t epochAnchor = 0;', '// ---------- REDE E MATRIZ ----------')
# Includes lightweight journal; remove mock-incompatible declaration of defaults? none.
adaptive=extract('struct AdaptiveState {', '\nvoid getRecord(uint16_t index,')
cpp=r'''
#include <cassert>
#include <cstdint>
#include <algorithm>
#include <cstdio>
using std::min;
static uint32_t fakeMs=0;
uint32_t millis(){return fakeMs;}
void noInterrupts(){}
void interrupts(){}
void healthEvent(uint8_t,int32_t){} // define only if not in clock extract
'''
# clock contains healthEvent implementation, no duplicate.
cpp=cpp.replace('void healthEvent(uint8_t,int32_t){} // define only if not in clock extract','')
cpp+='\nvoid sdLogClockMarker(uint32_t,uint32_t,uint8_t){}\n'+clock
cpp+='''
struct CaptureFrame{uint32_t timeMs;uint16_t values[8];};
uint32_t sampleMs=1000;
uint8_t triggerState=0,activeCount=2,activeIds[8]={0,6};
uint32_t digitalEdgeSerial=0;
bool acquisitionTimerReady=true;
int stopCalls=0,drainCalls=0,startCalls=0,markerCalls=0;
void stopTimedAcquisition(){++stopCalls;}
void consumeCaptureQueue(){++drainCalls;}
void restartTimedAcquisition(){++startCalls;}
void sdLogRateMarker(uint32_t,uint8_t){++markerCalls;}
'''
cpp+='\n'+adaptive
cpp+='''
int main(){
 fakeMs=0xfffffff0UL;
 serviceExtendedTime();
 setClockAnchor(1764350000UL,1);
 assert(epochForSample(0xfffffff0UL)==1764350000UL);
 fakeMs=0x00000500UL;
 assert(epochForSample(fakeMs)==1764350001UL);
 fakeMs=0x00003500UL;
 assert(epochForSample(fakeMs)==1764350013UL);
 assert((uint32_t)(uptimeExtendedMs>>32)==1);
 adaptive.enabled=true;adaptive.baselineMs=1000;adaptive.fastMs=250;
 adaptive.holdMs=5000;adaptive.thresholdRaw=40;
 fakeMs=10000;
 CaptureFrame a={fakeMs,{2000,0}};
 adaptiveReviewFrame(a);
 assert(!adaptive.pending);
 a.timeMs=11000;a.values[0]=2100;fakeMs=11000;
 adaptiveReviewFrame(a);
 assert(adaptive.pending);
 adaptiveService();
 assert(sampleMs==250&&adaptive.bursting&&markerCalls==1);
 assert(stopCalls==1&&drainCalls==1&&startCalls==1);
 fakeMs=17000;
 adaptiveService();
 assert(sampleMs==1000&&!adaptive.bursting&&markerCalls==2);
 fakeMs=18000;digitalEdgeSerial++;
 adaptiveService();
 assert(sampleMs==250&&adaptive.bursting&&markerCalls==3);
 puts("PASS actual C++ time wrap & adaptive timer transitions (host mocks)");
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'test.cpp';p.write_text(cpp)
 exe=Path(d)/'test'
 subprocess.run(['g++','-std=c++14','-Wall','-Wextra','-Werror','-O1',str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
