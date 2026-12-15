#!/usr/bin/env python3
"""Compile and execute exact Wi-Fi helper functions with fake WiFiS3 replies.
This catches C++-level mistakes, but NOT UNO R4 linker/ESP32-S3 behaviour.
"""
from pathlib import Path
import subprocess, tempfile
r=Path(__file__).resolve().parents[1]
s=(r/'OpenDataLogger.ino').read_text()
a=s.index('// Diagnostic STA connect helper.')
b=s.index('// Only supervises STA mode.',a)
snippet=s[a:b]
header=r'''#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <cassert>
using std::uint32_t;using std::uint16_t;using std::uint8_t;
#define F(a) a
#define WL_NO_MODULE 255
#define WL_IDLE_STATUS 0
#define WL_CONNECTED 3
#define WL_CONNECT_FAILED 4
#define WL_AP_LISTENING 7
#define ODL_AP_STA_RECOVERY 1
struct IPAddress {int a,b,c,d; IPAddress(int a_=0,int b_=0,int c_=0,int d_=0):a(a_),b(b_),c(c_),d(d_){} bool operator==(const IPAddress&o)const{return a==o.a&&b==o.b&&c==o.c&&d==o.d;}};
struct FakeSerial {template<class T> void print(const T&){} template<class T>void println(const T&){} void println(){} } Serial;
uint32_t currentMs=0;
uint32_t millis(){return currentMs;}
void delay(uint32_t n){currentMs+=n;}
void consumeCaptureQueue(){}
void serviceSimulatedEdges(uint32_t){}
void processDigitalAlarmEvents(){}
void serviceMatrix(uint32_t){}
struct Settings{char ssid[2][40]={{"RedePrincipal"},{"RedeSecundaria"}};char password[2][40]={{"pass"},{"pass"}};char apName[40]="OpenDataLogger";char apPassword[40]="pass";} networkSettings;
struct FakeWifi {
  std::vector<int> replies;std::vector<std::string> tried;unsigned i=0;
  int result=4;bool ap=false;
  void setHostname(const char*){}
  int status() const{return result;}
  int begin(const char *ssid,const char *){tried.emplace_back(ssid); assert(i<replies.size()); result=replies[i++]; ap=false;currentMs+=800;return result;}
  void end(){result=WL_CONNECT_FAILED;ap=false;}
  int beginAP(const char *,const char *){result=WL_AP_LISTENING;ap=true;return result;}
  IPAddress localIP()const{return result==WL_CONNECTED?IPAddress(192,168,5,121):IPAddress(192,168,4,1);}
  IPAddress gatewayIP()const{return IPAddress(192,168,5,254);}
  IPAddress dnsIP()const{return IPAddress(192,168,5,254);}
} WiFi;
struct Server{int starts=0,stops=0;void begin(){++starts;}void end(){++stops;}}server;
bool usingAccessPoint=false;
bool sdDownloadActive=false;
uint32_t lastHttpActivityMs=0;
constexpr uint32_t ODL_AP_RETRY_INTERVAL_MS=120000UL;
uint32_t wifiApEnteredMs=0,wifiApLastAttemptMs=0;
uint16_t wifiBootLastBeginDurationMs=0;
uint8_t wifiBootAttempts=0,wifiBootLastStatus=WL_IDLE_STATUS;
uint16_t wifiApRetryAttempts=0,wifiApRecoveries=0;
int ntpStarts=0;void syncClock(){++ntpStarts;}
'''
# snippet contains a `void syncClock();` harmless forward decl
cases=r'''
void reset(){WiFi.replies.clear();WiFi.tried.clear();WiFi.i=0;WiFi.result=4;WiFi.ap=false;usingAccessPoint=false;currentMs=0;wifiApEnteredMs=0;wifiApLastAttemptMs=0;wifiBootAttempts=0;wifiApRetryAttempts=0;wifiApRecoveries=0;lastHttpActivityMs=0;sdDownloadActive=false;server.starts=server.stops=0;ntpStarts=0;}
int main(){
 reset();WiFi.replies={3};connectWiFi();assert(!usingAccessPoint && WiFi.tried==std::vector<std::string>{"RedePrincipal"});
 reset();WiFi.replies={4,3};connectWiFi();assert(!usingAccessPoint && (WiFi.tried==std::vector<std::string>{"RedePrincipal","RedePrincipal"}));
 reset();WiFi.replies={4,4,3};connectWiFi();assert(!usingAccessPoint && (WiFi.tried==std::vector<std::string>{"RedePrincipal","RedePrincipal","RedeSecundaria"}));
 reset();WiFi.replies={4,4,4,3};connectWiFi();assert(usingAccessPoint && WiFi.ap);assert(wifiBootAttempts==3);
 currentMs=130000;lastHttpActivityMs=129900;wifiApRecoveryService();assert(wifiApRetryAttempts==0);
 lastHttpActivityMs=0;sdDownloadActive=true;wifiApRecoveryService();assert(wifiApRetryAttempts==0);
 sdDownloadActive=false;wifiApRecoveryService();assert(wifiApRetryAttempts==1 && wifiApRecoveries==1 && !usingAccessPoint);assert(ntpStarts==1 && server.starts==1 && server.stops==1);
 reset();WiFi.replies={4,4,4,4};connectWiFi();assert(usingAccessPoint);currentMs=130000;wifiApRecoveryService();assert(wifiApRetryAttempts==1 && wifiApRecoveries==0 && usingAccessPoint && WiFi.ap);assert(server.starts==1 && server.stops==1);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
  cc=Path(d)/'wifi.cpp';ex=Path(d)/'wifi';cc.write_text(header+snippet+cases)
  subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror',str(cc),'-o',str(ex)],check=True)
  subprocess.run([str(ex)],check=True)
print('PASS FIX3 C++: primary/secondary priority and AP recovery/fallback')
