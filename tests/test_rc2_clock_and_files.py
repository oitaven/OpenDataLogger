#!/usr/bin/env python3
"""Compile selected RC2 C++ code with host mocks; verify time and filename policies.
Not a substitute for Arduino UNO R4 WiFi Verify/physical tests.
"""
from pathlib import Path
import subprocess, tempfile
root=Path(__file__).resolve().parents[1]
sd=(root/'OptionalSD.h').read_text()
h=(root/'SDHistory.h').read_text()

prefix=r'''
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <string>
#include <set>
using std::string;
#define ODL_ENABLE_SD 1
#define CHANNELS 8
struct Print { void write(uint8_t){} };
void serviceBackgroundDuringPage(){}
struct File {
  string content;
  size_t position=0;
  bool valid=true;
  explicit operator bool() const { return valid; }
  bool available() const { return position < content.size(); }
  int read() { return available()? (unsigned char)content[position++]: -1; }
  bool seek(size_t n) { position=n; return true; }
  size_t size() const { return content.size(); }
};
'''
actual=(h[h.index('static bool sdHistoryLine('):h.index('static bool sdHistoryFilename(')] +
        h[h.index('struct SDHistoryMeta {'):h.index('#endif',h.index('struct SDHistoryMeta {'))])
main=r'''
int main(){
 File early{string(
  "# sample_ms=250;epoch_anchor=0;clock_ms=1000;channels=0,1,6,7\n"
  "S;1000;0;23;24;0;0;\n"
  "# CLOCK;1500;1795896000;2\n"
  "S;2000;1795896000;23;24;0;0;\n"
  "E;2100;5;0;6;1\n")};
 const auto meta=sdHistoryReadMeta(early,true);
 assert(meta.anchorSeconds==1795896000U);
 assert(meta.anchorMillis==1500U);
 assert(meta.anchorAddedLater);
 uint64_t t=0;
 assert(sdHistoryParseTime("S;1000;0;23;24",meta,t));
 assert(t==1795895999500ULL);
 assert(sdHistoryParseTime("S;2000;1795896000;23;24",meta,t));
 assert(t==1795896000500ULL);
 assert(sdHistoryParseTime("E;2100;5;0;6;1",meta,t));
 // The correct marker must be found even if it is >4 KiB from the tail.
 File longFile{string("# sample_ms=250;epoch_anchor=0;clock_ms=0;channels=0\nS;1000;0;10;\n# CLOCK;1500;1795896000;2\n")+
  string(5000,'#')+"\nS;7000;1795896005;10;\n"};
 const auto first=sdHistoryReadMeta(longFile,true);
 assert(first.anchorMillis==1500U);
 assert(sdHistoryParseTime("S;1000;0;10;",first,t));
 assert(t==1795895999500ULL);
 assert(sdHistoryParseTime("S;7000;1795896005;10;",first,t));
 File never{string("# sample_ms=250;epoch_anchor=0;clock_ms=500;channels=0\nS;500;0;23;\nS;750;0;23;\n")};
 const auto none=sdHistoryReadMeta(never);
 assert(!none.anchorSeconds);
 assert(!sdHistoryParseTime("S;750;0;23;",none,t));
 File initial{string("# sample_ms=250;epoch_anchor=1795895000;clock_ms=500;channels=0\nS;500;1795895000;23;\n")};
 const auto start=sdHistoryReadMeta(initial);
 assert(start.anchorSeconds==1795895000U && !start.anchorAddedLater);
 assert(sdHistoryParseTime("S;500;1795895000;23;",start,t));
 puts("PASS RC2i FIX2 SDHistory parser: retrospectively anchored same-boot time, unsynced legacy");
}
'''

start_impl=sd[sd.index('bool sdStart(bool preserveEdgeCursor){'):sd.index('void sdRotateIfNeeded(){')]
# Avoid preprocessing disabled branch using ODL_ENABLE_SD=1.
files_prefix=r'''
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>
#include <set>
#include <vector>
using std::string;
#define ODL_ENABLE_SD 1
#define FILE_WRITE 1
struct File {bool open=false; explicit operator bool()const{return open;}};
struct MockSD {
 std::set<string> names={"ODL0034.CSV","ODL0042.CSV","ODL0043.CSV","ODL0045.CSV"};
 int opens=0;
 bool exists(const char* x)const{return names.count(x)>0;}
 File open(const char* x,int){++opens;names.insert(x);return File{true};}
} SD;
File sdFile;
bool sdReady=true,sdLogging=false,sdDirectoryIndexed=true,sdPreviousIncomplete=false;
char sdFilename[13]="",sdPreviousName[13]="";
uint16_t sdNextFileNumber=44,sdLastKnownNumber=43,sdWriteUsed=0;
uint32_t sdBytesWritten=0,sdMissedEdges=0,sdLoggedFrames=0,sdLastFrameMs=0,sdOpenedMs=0,sdLastEdgeSeq=0,digitalEdgeSerial=0;
uint8_t sdAcRecordedLevel[2]={0,0};
struct Processing {uint8_t mode[2]={0,0};uint8_t invert[2]={0,0};uint16_t debounceMs[2]={100,100};}digitalProcessing;
constexpr uint8_t DIGITAL_PRESENCE_MIN_EDGES=4;
constexpr uint32_t DIGITAL_PRESENCE_RELEASE_MS=350;
uint32_t sdInitAttempts=1,sdWriteErrors=0;
bool sdWriteFault=false;
uint32_t sdLastSyncMs=0;
bool sdNeedsSync=false;
#define ODL_FIRMWARE_VERSION "1.2.0-rc2g"
uint32_t healthSerial=10,healthSavedSeq=0;
constexpr uint8_t EV_SD_ON=2;
struct Adaptive {bool enabled=false;uint32_t baselineMs=1000,fastMs=250,holdMs=10000,thresholdRaw=40;}adaptive;
struct Channel {uint8_t type=0;float gain=1,offset=0,rFixed=4700,r25=4700,beta=3950,temperatureTrim=0;char name[20]="Demo";};
Channel channels[8];
uint8_t activeCount=1,activeIds[8]={0};
uint32_t sampleMs=250;
uint32_t millis(){return 2000;}
bool sdStart(bool preserveEdgeCursor=false);
uint32_t epochForSample(uint32_t){return 1795896000;}
void noInterrupts(){}void interrupts(){}
void sdAppend(const char*){}
void sdFlush(){}
void healthEvent(uint8_t,int32_t){++healthSerial;}
'''
files_main=r'''
int main(){
 assert(sdStart());
 assert(string(sdFilename)=="ODL0044.CSV");
 assert(sdNextFileNumber==45);
 assert(healthSavedSeq==10 && healthSerial==11); // no events inherited from prior session
 sdLogging=false;
 digitalEdgeSerial=123456;
 sdLastEdgeSeq=123440;
 assert(sdStart(true)); // rotating keeps the last committed event cursor
 assert(sdLastEdgeSeq==123440);
 assert(string(sdFilename)=="ODL0046.CSV"); // 0045 was externally created
 assert(sdNextFileNumber==47);
 sdLogging=false;
 digitalEdgeSerial=123500;
 sdLastEdgeSeq=123440;
 sdNextFileNumber=10000;
 const int opens=SD.opens;
 assert(!sdStart() && SD.opens==opens); // fail closed; never wrap or overwrite
 sdNextFileNumber=50;sdDirectoryIndexed=false;
 assert(!sdStart() && SD.opens==opens); // failed directory index cannot guess a name
 sdDirectoryIndexed=true;
 sdNextFileNumber=51;
 assert(sdStart(false)); // explicit new sessions discard older events
 assert(sdLastEdgeSeq==digitalEdgeSerial);
 puts("PASS RC2e actual C++ sdStart: rollover continuity, fresh reset, collision checks");
}
'''
with tempfile.TemporaryDirectory() as d:
 for name,source in [('clock',prefix+'\n'+actual+'\n'+main),('files',files_prefix+'\n'+start_impl+'\n'+files_main)]:
  p=Path(d)/f'{name}.cpp';exe=Path(d)/name
  p.write_text(source)
  subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-Wno-unused-function','-O1',str(p),'-o',str(exe)],check=True)
  subprocess.run([str(exe)],check=True)
