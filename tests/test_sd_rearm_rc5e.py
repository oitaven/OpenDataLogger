#!/usr/bin/env python3
"""Compile/exercise the actual SD recovery methods with minimal mocks.
This does not replace Verify on UNO R4 WiFi, especially Arduino SPI.h."""
from pathlib import Path
import subprocess, tempfile

root=Path(__file__).resolve().parents[1]
src=(root/'OptionalSD.h').read_text()
srcpart=src[src.index('void sdRecoveryService(){'):src.index('void sdStop(){')]
mock=r'''
#include <cassert>
#include <cstdint>
#include <string>
#define ODL_ENABLE_SD 1
// Tests the deliberate bench-only opt-in (disabled in production RC5g).
#define ODL_SD_SPI_SERIAL_DIAG 1
#define ODL_SD_CS_PIN 10
#define ODL_SD_AUTOSTART 1
#define OUTPUT 1
#define HIGH 1
#define F(x) x
static uint32_t clockMs=1000;
uint32_t millis(){return clockMs;}
void delay(uint32_t n){clockMs+=n;}
void digitalWrite(uint8_t, uint8_t){}
void pinMode(uint8_t, uint8_t){}
struct MockSerial {
  std::string input;
  int available(){return (int)input.size();}
  int read(){int ch=input.front();input.erase(0,1);return ch;}
  void print(const char*){}
  void print(uint32_t){}
  void println(const char*){}
  void println(uint32_t){}
} Serial;
struct MockSPI {
  int ends=0,begins=0;
  void end(){++ends;}
  void begin(){++begins;}
} SPI;
struct MockSD {
  int attempts=0;
  bool returnValue=false;
  bool begin(uint8_t){++attempts;clockMs+=2100;return returnValue;}
} SD;
bool sdReady=false,sdLogging=false,sdDownloadActive=false;
uint32_t sdLastInitAttemptMs=1000,sdInitAttempts=1,sdRecoveries=0,sdLastRetryDurationMs=0;
uint32_t sdSpiRearmAttempts=0,sdSpiRearmSuccesses=0,sdLastSpiRearmDurationMs=0;
uint32_t lastHttpActivityMs=0;
static const uint32_t SD_RETRY_INTERVAL_MS=45000UL;
static const uint8_t SD_MAX_AUTO_INIT_ATTEMPTS=3;
bool sdStart(){sdLogging=true;return true;}
void sdInspectPreviousFile(){}
'''
exercise=r'''
int main(){
  // Initial failed SD.begin() counts as attempt 1.
  clockMs=46000;
  sdRecoveryService();
  assert(SD.attempts==1 && sdInitAttempts==2);
  clockMs=sdLastInitAttemptMs+45000;
  sdRecoveryService();
  assert(SD.attempts==2 && sdInitAttempts==3);
  clockMs=sdLastInitAttemptMs+20*45000;
  sdRecoveryService();
  assert(SD.attempts==2 && sdInitAttempts==3); // no infinite retries

  // Manual S resets SPI exactly once and does not invent electrical power cycle.
  Serial.input="S";
  sdSerialDiagnosticService();
  assert(SPI.ends==1 && SPI.begins==1);
  assert(SD.attempts==3 && sdInitAttempts==4);
  assert(!sdReady && !sdLogging && sdSpiRearmAttempts==1);
  assert(sdLastSpiRearmDurationMs>=2100);

  // If the controller responds on the next explicit test, recording autostarts.
  SD.returnValue=true;
  clockMs+=100;
  Serial.input="s";
  sdSerialDiagnosticService();
  assert(sdReady && sdLogging);
  assert(sdSpiRearmAttempts==2 && sdSpiRearmSuccesses==1 && sdRecoveries==1);

  // A command cannot reset SPI while a recorder is active.
  clockMs+=100;
  Serial.input="S";
  sdSerialDiagnosticService();
  assert(SPI.ends==2 && SPI.begins==2 && SD.attempts==4);
  return 0;
}
'''
with tempfile.TemporaryDirectory() as work:
    cpp=Path(work)/'sd_recovery.cpp'
    exe=Path(work)/'sd_recovery'
    cpp.write_text(mock+srcpart+'\n'+exercise)
    subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror',str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
print('PASS: bounded auto-retries, manual SPI rearm, automatic SD restart, active-card safety')
