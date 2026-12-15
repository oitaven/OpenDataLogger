#!/usr/bin/env python3
"""Compile actual RC2d NTP source in both modes with lightweight host fakes.
Mocks are not a replacement for Arduino Renesas Verify and UNO R4 UDP tests.
"""
from pathlib import Path
import subprocess, tempfile
s=(Path(__file__).resolve().parents[1]/'OpenDataLogger.ino').read_text()
a=s.index('// NTP on the ESP32-S3 may not yet be ready')
b=s.index('// ---------- ARDUINO ----------', a)
clock=s[a:b]
common=r'''
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#define F(x) x
constexpr int WL_CONNECTED=3;
static uint32_t fakeMs=0;
uint32_t millis(){return fakeMs;}
struct IPAddress {int a=0,b=0,c=0,d=0;
 IPAddress()=default;IPAddress(int a,int b,int c,int d):a(a),b(b),c(c),d(d){}
 bool operator==(const IPAddress& o)const{return a==o.a&&b==o.b&&c==o.c&&d==o.d;}
 bool fromString(const char*){return false;}
};
struct WiFiMock{bool connected=true;unsigned long timeValue=0;int numQueries=0;
 int status(){return connected?WL_CONNECTED:0;}
 IPAddress localIP(){return connected?IPAddress(192,168,5,121):IPAddress(0,0,0,0);}
 unsigned long getTime(){++numQueries;return timeValue;}
}WiFi;
struct SerialMock{template<typename T>void print(const T&){} template<typename T>void println(const T&){} }Serial;
uint8_t clockSource=0;uint32_t anchor=0;
void setClockAnchor(uint32_t epoch,uint8_t source){clockSource=source;anchor=epoch;}
bool usingAccessPoint=false,sdDownloadActive=false;
'''
custom_udp=r'''
#define ODL_NTP_SERVER "pool.ntp.org"
struct WiFiUDP {
 bool opened=false,packetReady=false,validReply=true; int sent=0,stopped=0,packetReads=0;
 uint8_t outgoing[48]={0};
 uint8_t begin(uint16_t){opened=true;return 1;}
 int beginPacket(const char*,uint16_t){return 1;}
 int beginPacket(IPAddress,uint16_t){return 1;}
 size_t write(const uint8_t* b,size_t n){assert(n==48);memcpy(outgoing,b,n);return n;}
 int endPacket(){++sent;return 1;}
 int parsePacket(){return packetReady?48:0;}
 int read(uint8_t* b,size_t n){assert(n==48);memset(b,0,48);
  b[0]=0x24; b[1]=2;
  memcpy(b+24,outgoing+40,8);
  const uint32_t seconds=(1795910000UL+2208988800UL);
  b[40]=(uint8_t)(seconds>>24);b[41]=(uint8_t)(seconds>>16);b[42]=(uint8_t)(seconds>>8);b[43]=(uint8_t)seconds;
  if(!validReply)b[25]^=1;
  packetReady=false; ++packetReads; return 48;}
 int remotePort(){return 123;}
 void stop(){opened=false;++stopped;}
} ;
'''
with tempfile.TemporaryDirectory() as td:
 p=Path(td)/'test.cpp';exe=Path(td)/'test'
 cpp=common+clock+r'''
int main(){fakeMs=1000; syncClock();assert(ntpQueries==1&&ntpNextQueryMs==6000);
 WiFi.timeValue=1795910000UL;fakeMs=6000;ntpRetryService();
 assert(clockSource==1&&ntpQueries==2&&ntpRetryDone);
 puts("PASS existing coprocessor NTP fallback");}
'''
 p.write_text(cpp);subprocess.run(['g++','-std=c++14','-O1','-Wall','-Wextra','-Werror',str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
 cpp=common+custom_udp+clock+r'''
int main(){
 fakeMs=1000;syncClock();assert(ntpQueries==1&&ntpUdpPending&&clockSource==0);
 assert(ntpConfiguredUdp.sent==1&&ntpNextQueryMs==6000);
 fakeMs=1249;ntpRetryService();assert(ntpUdpPending);
 ntpConfiguredUdp.packetReady=true;fakeMs=1250;ntpRetryService();
 assert(clockSource==1&&anchor==1795910000UL&&ntpRetryDone);
 assert(ntpUdpReplies==1&&ntpConfiguredUdp.stopped==1);
 // New session with a packet spoofed by wrong origin token. It must not set the clock.
 ntpQueries=0;ntpRetryDone=false;clockSource=0;ntpNextQueryMs=0;ntpUdpReplies=0;
 ntpConfiguredUdp.validReply=false;
 fakeMs=10000;syncClock();ntpConfiguredUdp.packetReady=true;
 fakeMs=10250;ntpRetryService();assert(clockSource==0&&ntpUdpErrors==1);
 // Timeout does not block the firmware loop, and schedules next request.
 fakeMs=12500;ntpRetryService();assert(!ntpUdpPending&&ntpUdpTimeouts==1);
 ntpConfiguredUdp.validReply=true;fakeMs=15000;ntpRetryService();assert(ntpQueries==2&&ntpUdpPending);
 ntpConfiguredUdp.packetReady=true;fakeMs=15250;ntpRetryService();
 assert(clockSource==1&&ntpRetryDone&&ntpUdpReplies==1);
 // Browser fallback must not stop a pending valid NTP response.
 ntpQueries=0;ntpRetryDone=false;clockSource=0;ntpNextQueryMs=0;
 fakeMs=20000;syncClock();setClockAnchor(1795910002UL,2);
 fakeMs=20250;ntpRetryService();assert(!ntpRetryDone&&ntpUdpPending&&clockSource==2);
 puts("PASS explicit NTP UDP: request, reply, reject spoof, timeout, browser");
}
'''
 p.write_text(cpp);subprocess.run(['g++','-std=c++14','-O1','-Wall','-Wextra','-Werror',str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
