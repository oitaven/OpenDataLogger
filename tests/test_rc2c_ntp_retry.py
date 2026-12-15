#!/usr/bin/env python3
"""Exercise the firmware's actual bounded NTP retry functions with host mocks.
No physical UNO R4 or WiFiS3 device is exercised by this test.
"""
from pathlib import Path
import subprocess, tempfile
s=(Path(__file__).resolve().parents[1]/'OpenDataLogger.ino').read_text()
a=s.index('// NTP on the ESP32-S3 may not yet be ready')
b=s.index('// ---------- ARDUINO ----------', a)
clock=s[a:b]
cpp=r'''
#include <cassert>
#include <cstdint>
#include <cstdio>
#define F(x) x
constexpr int WL_CONNECTED=3;
static uint32_t fakeMs=0;
uint32_t millis(){return fakeMs;}
struct IPAddress {int a,b,c,d; IPAddress(int a,int b,int c,int d):a(a),b(b),c(c),d(d){} bool operator==(const IPAddress& o)const{return a==o.a&&b==o.b&&c==o.c&&d==o.d;}};
struct WiFiMock{
 bool connected=true; unsigned long timeValue=0; int numQueries=0;
 int status(){return connected?WL_CONNECTED:0;}
 IPAddress localIP(){return connected?IPAddress(192,168,5,121):IPAddress(0,0,0,0);}
 unsigned long getTime(){++numQueries;return timeValue;}
}WiFi;
struct SerialMock{template <typename T>void print(const T&){} template <typename T>void println(const T&){} }Serial;
uint8_t clockSource=0;
unsigned long anchor=0;
void setClockAnchor(uint32_t epoch,uint8_t source){clockSource=source;anchor=epoch;}
bool usingAccessPoint=false,sdDownloadActive=false;
'''
cpp+=clock
cpp+=r'''
int main(){
 fakeMs=11000; syncClock();
 assert(ntpQueries==1&&ntpNextQueryMs==16000&&clockSource==0);
 fakeMs=15999; WiFi.timeValue=1795900000UL; ntpRetryService();assert(ntpQueries==1);
 fakeMs=16000;ntpRetryService();assert(ntpQueries==2&&ntpRetryDone&&clockSource==1&&anchor==1795900000UL);
 ntpRetryService();assert(ntpQueries==2);
 // Reboot with a browser fallback: NTP retries must continue.
 ntpQueries=0;ntpRetryDone=false;ntpNextQueryMs=0;clockSource=0;
 fakeMs=1000;WiFi.timeValue=0;syncClock();assert(ntpQueries==1);
 fakeMs=3000;setClockAnchor(1795900002UL,2);
 fakeMs=7000;ntpRetryService();assert(!ntpRetryDone&&ntpQueries==2&&clockSource==2);
 // When disconnected, don't spend the retry budget.
 ntpQueries=0;ntpRetryDone=false;ntpNextQueryMs=0;clockSource=0;
 fakeMs=50000;syncClock();assert(ntpQueries==1);
 WiFi.connected=false;fakeMs=55000;ntpRetryService();assert(ntpQueries==1&&ntpNextQueryMs==65000);
 WiFi.connected=true;fakeMs=65000;ntpRetryService();assert(ntpQueries==2);
 // A long download must not trigger modem calls.
 sdDownloadActive=true;fakeMs=75000;ntpRetryService();assert(ntpQueries==2);
 sdDownloadActive=false;ntpRetryService();assert(ntpQueries==3);
 fakeMs=85000;ntpRetryService();assert(ntpQueries==4);
 fakeMs=95000;ntpRetryService();assert(ntpQueries==5&&ntpRetryDone);
 fakeMs=105000;ntpRetryService();assert(ntpQueries==5);
 // AP mode never schedules a STA clock query.
 ntpQueries=0;ntpRetryDone=false;usingAccessPoint=true;
 fakeMs=120000;ntpRetryService();assert(ntpQueries==0);
 puts("PASS RC2i NTP: browser fallback does not cancel later network time");
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'test.cpp';p.write_text(cpp)
 exe=Path(d)/'test'
 subprocess.run(['g++','-std=c++14','-Wall','-Wextra','-Werror','-O1',str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
