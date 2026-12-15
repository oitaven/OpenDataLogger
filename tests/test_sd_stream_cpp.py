#!/usr/bin/env python3
"""Compile/exercise RC3's real sdDownloadService C++ with fake File/WiFiClient.
Does NOT replace Verify/Upload on the actual UNO R4 WiFi.
"""
from pathlib import Path
import subprocess, tempfile

root = Path(__file__).resolve().parents[1]
src = (root / "OptionalSD.h").read_text()
finish = src[src.index("void sdDownloadFinish(bool success){"):src.index("bool beginSdDownload(WiFiClient &c,const String &url){")]
service = src[src.index("void sdDownloadService(){"):]
mock = r'''
#include <cassert>
#include <cstdint>
#include <algorithm>
#include <vector>
#include <cstring>
using std::size_t;
#define ODL_ENABLE_SD 1
uint32_t clockMs=100;
uint32_t millis(){return clockMs;}
uint32_t micros(){return clockMs*1000;}
constexpr uint8_t CAPTURE_QUEUE_SIZE=64;
volatile uint8_t captureWrite=0,captureRead=0;
bool acquisitionTimerReady=true,sdLogging=false;
void noInterrupts(){}void interrupts(){}
struct File {
  std::vector<uint8_t> input;
  size_t position=0;
  bool closed=false;
  void close(){closed=true;}
  int available(){return position<input.size() ? int(input.size()-position) : 0;}
  int read(uint8_t* dst, size_t n){
    n=std::min(n,input.size()-position);
    memcpy(dst,input.data()+position,n);position+=n;
    return (int)n;
  }
};
struct WiFiClient {
  std::vector<uint8_t> output;
  size_t maxWrite=17;
  bool zeroWrite=false;
  bool stopped=false;
  uint32_t writeLatencyMs=0;
  size_t write(const uint8_t* src,size_t n){
    clockMs+=writeLatencyMs;
    if(zeroWrite)return 0;
    n=std::min(n,maxWrite);
    output.insert(output.end(),src,src+n);
    return n;
  }
  void stop(){stopped=true;}
};
File sdDownloadFile;
WiFiClient sdDownloadClient;
uint8_t sdDownloadBuffer[1024];
uint16_t sdDownloadLength=0,sdDownloadOffset=0;
uint32_t sdDownloadLastProgressMs=0;
uint32_t sdDownloadBytesSent=0;
uint32_t sdDownloadExpectedBytes=0;
uint32_t sdDownloadCompleted=0;
uint32_t sdDownloadAborted=0;
uint32_t sdDownloadMaxWriteUs=0;
uint32_t sdDownloadWriteCalls=0,sdDownloadSlowWrites=0;
uint16_t sdDownloadChunkBytes=1024;
uint8_t sdDownloadFastWrites=0;
uint32_t sdDownloadDeferrals=0,sdDownloadLastWriteUs=0;
bool sdDownloadActive=false;
'''
exercise = r'''
int main(){
  std::vector<uint8_t> content(10001);
  for(size_t i=0;i<content.size();i++)content[i]=uint8_t(i*37);
  sdDownloadFile.input=content;
  sdDownloadActive=true;
  sdDownloadExpectedBytes=content.size();
  sdDownloadLastProgressMs=millis();
  for(int n=0;n<10000 && sdDownloadActive;n++){
    sdDownloadService();clockMs+=3;
  }
  assert(!sdDownloadActive);
  assert(sdDownloadCompleted==1 && sdDownloadAborted==0);
  assert(sdDownloadBytesSent==content.size());
  assert(sdDownloadClient.output==content);
  assert(sdDownloadFile.closed && sdDownloadClient.stopped);

  // Simulate network backpressure with zero accepted bytes for >15 s.
  sdDownloadFile=File();sdDownloadFile.input=content;
  sdDownloadClient=WiFiClient();sdDownloadClient.zeroWrite=true;
  sdDownloadActive=true;sdDownloadLength=sdDownloadOffset=0;
  sdDownloadBytesSent=0;sdDownloadExpectedBytes=content.size();
  sdDownloadLastProgressMs=clockMs;
  sdDownloadService();
  clockMs+=15001;
  sdDownloadService();
  assert(!sdDownloadActive);
  assert(sdDownloadCompleted==1 && sdDownloadAborted==1);
  assert(sdDownloadFile.closed && sdDownloadClient.stopped);

  // Backlogged GPT FIFO defers writes before calling WiFiS3.
  sdDownloadFile=File();sdDownloadFile.input=content;
  sdDownloadClient=WiFiClient();
  sdDownloadActive=true;sdDownloadLength=sdDownloadOffset=0;
  sdDownloadBytesSent=0;sdDownloadExpectedBytes=content.size();
  sdDownloadLastProgressMs=clockMs;
  captureWrite=12;captureRead=0;
  const uint32_t callsBefore=sdDownloadWriteCalls;
  sdDownloadService();
  assert(sdDownloadWriteCalls==callsBefore && sdDownloadDeferrals>0);
  captureRead=captureWrite;
  // 600 ms write -> next slice halves, without losing output.
  sdDownloadClient.writeLatencyMs=600;
  sdDownloadService();
  assert(sdDownloadChunkBytes==512);
  assert(sdDownloadBytesSent>0);
  return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'sd_stream_test.cpp'; exe=Path(d)/'sd_stream_test'
    cpp.write_text(mock+finish+'\n'+service+'\n'+exercise)
    subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror',str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
print('PASS: actual C++ SD streaming service under partial writes and timeout (mock client)')
