#!/usr/bin/env python3
from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'OpenDataLogger.ino').read_text()
a=s.index('void connectWiFi(){')
b=s.index('// Only supervises STA mode.',a)
c=s[a:b]
assert c.index('tryStationNetwork(0,1)')<c.index('tryStationNetwork(0,2)')<c.index('tryStationNetwork(1,1)')
assert c.count('clearWiFiAttempt();')>=3
assert 'startFallbackAccessPoint();' in c
assert 'wifiApRecoveryService()' in c
assert 'if(!usingAccessPoint || !networkSettings.ssid[0][0])return;' in c
assert 'if(sdDownloadActive)return;' in c
assert '(uint32_t)(now-lastHttpActivityMs)<30000UL' in c
assert 'server.begin();' in c and 'syncClock();' in c
assert '1500UL' in s[s.index('static bool tryStationNetwork('):a] and '8000UL' not in c
assert 'ODL_AP_RETRY_INTERVAL_MS=120000UL' in s
assert 'wifiBootLastStatus' in s and 'wifiBootLastBeginMs' in s
assert 'ODL_WIFI_AUTO_RECOVERY 0' in s
assert 'CAPTURE_QUEUE_SIZE = 128' in s
assert 'HISTORY_BYTES = 3072' in s
print('PASS FIX3: STA primary-first retry, AP fallback and measured boot diagnostics')
