#!/usr/bin/env python3
"""RC2i source contracts, plus FIFO arithmetic for startup regression.
On-device interrupt/WiFi behavior still needs actual Arduino Verify+test.
"""
from pathlib import Path
import re
s=(Path(__file__).resolve().parents[1]/'OpenDataLogger.ino').read_text()
assert '#define ODL_FIRMWARE_VERSION "1.2.0"' in s
assert re.search(r'CAPTURE_QUEUE_SIZE\s*=\s*128',s)
assert 'uint8_t captureQueue[' not in s
assert 'CaptureFrame captureQueue[CAPTURE_QUEUE_SIZE];' in s
assert 'const uint8_t next = (uint8_t)((captureWrite+1) % CAPTURE_QUEUE_SIZE);' in s
assert 'for (uint8_t n=0; n<CAPTURE_QUEUE_SIZE; ++n)' in s
# One slot is reserved: full and empty are unambiguous.
N=128
for pending in (0,1,63,109,127):
    write=pending%N;read=0
    assert (write+N-read)%N==pending
    assert ((write+1)%N)==read if pending==127 else ((write+1)%N)!=read
# Snapshot occurs at end of setup, before processing requests.
assert 'noInterrupts(); bootQueueDrops=captureOverflows; interrupts();' in s
assert s.index('bootHttpReadyMs=millis();')<s.index('bootQueueDrops=captureOverflows')<s.index('void loop()')
assert 'out.print(F(",\\"queueDropsBoot\\":"));out.print(bootQueueDrops);' in s
assert 'out.print(F(",\\"queueDropsRuntime\\":"));out.print(qDrops-bootQueueDrops);' in s
assert 'ODL_NTP_USE_COPROCESSOR' in s
assert '#define ODL_NTP_SERVER "pool.ntp.org"' in s
assert 'if(clockSource==1)' in s
assert 'if(clockSource!=0)' not in s[s.index('void ntpRetryService()'):s.index('// ---------- ARDUINO ----------')]
print('PASS rc2i: FIFO 128, startup snapshot, NTP default and browser fallback')
