#!/usr/bin/env python3
"""Compile/exercise the actual RC2e SD write/sync routines with a fake File.
Checks that frequent writes no longer postpone FAT flush indefinitely.
Not an Arduino IDE verification or physical fault-injection test.
"""
from pathlib import Path
import subprocess, tempfile
source=(Path(__file__).resolve().parents[1]/'OptionalSD.h').read_text()
chunk=source[source.index('void sdFlush(){'):source.index('void sdAppend(const char *text){')]
prefix=r'''
#include <cassert>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <algorithm>
#include <vector>
using std::size_t;
#define ODL_ENABLE_SD 1
bool sdLogging=true;
bool sdWriteFault=false;
uint32_t clockMs=10;
uint32_t millis(){return clockMs;}
uint32_t micros(){return clockMs*1000;}
constexpr uint8_t EV_SD_FAIL=4;
void healthEvent(uint8_t,int32_t){}
struct File {
 bool opened=true;
 std::vector<uint8_t> written;
 size_t maximum=512;
 size_t flushCount=0;
 explicit operator bool() const {return opened;}
 size_t write(const uint8_t*p,size_t n){
  n=std::min(n,maximum);
  written.insert(written.end(),p,p+n);
  return n;
 }
 void flush(){++flushCount;}
} sdFile;
char sdWriteBuffer[512]{};
uint16_t sdWriteUsed=0;
uint32_t sdBytesWritten=0,sdLastFlushMs=0;
uint32_t sdLastSyncMs=0,sdSyncCount=0,sdMaxWriteUs=0,sdMaxSyncUs=0;
uint32_t sdWriteErrors=0,sdPartialWrites=0,sdDroppedBytes=0;
bool sdNeedsSync=false;
static const uint32_t SD_SYNC_INTERVAL_MS=5000UL;
'''
checks=r'''
int main(){
 sdLastSyncMs=millis();
 // Frequent 512-byte writes over 6 seconds must not reset sync deadline.
 for(int i=0;i<60;++i){
  memset(sdWriteBuffer,i,sizeof(sdWriteBuffer));
  sdWriteUsed=sizeof(sdWriteBuffer);
  sdFlush();
  sdSyncIfDue();
  clockMs+=100;
 }
 assert(sdBytesWritten==60*512);
 assert(sdSyncCount==1);
 assert(sdFile.flushCount==1);
 assert(sdLastSyncMs>=5000 && sdLastSyncMs<6000);
 // If nothing else is written, no redundant FAT flush is necessary.
 clockMs+=10000;
 sdSyncIfDue();
 assert(sdSyncCount==2);
 sdSyncIfDue();
 assert(sdSyncCount==2);
 // A short write retains the unsent suffix and never claims it was saved.
 sdFile.maximum=12;
 memcpy(sdWriteBuffer,"abcdefghijklmnopqrst",20);
 sdWriteUsed=20;
 const size_t before=sdFile.written.size();
 sdFlush();
 assert(sdWriteUsed==8 && sdPartialWrites==1);
 assert(sdFile.written.size()==before+12);
 const auto prior=sdSyncCount;
 sdSyncIfDue(true); // will retry the remaining bytes before flushing.
 assert(sdWriteUsed==0 && sdSyncCount==prior+1);
 assert(sdFile.written.size()==before+20);
 assert(sdFile.written[before+19]=='t');
 return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'sd_sync.cpp';exe=Path(d)/'sd_sync'
 p.write_text(prefix+chunk+checks)
 subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror',str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
print('PASS RC2e: independent FAT sync clock, no redundant sync, short write recovery')
