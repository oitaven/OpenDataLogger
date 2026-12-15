#!/usr/bin/env python3
from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'OpenDataLogger.ino').read_text()
p=s.index('#define ODL_WIFI_AUTO_RECOVERY 0')
assert p < s.index('void sendDiagnostics(') if 'void sendDiagnostics(' in s else p<s.index('wifiAutoRecovery')
assert '#if ODL_WIFI_AUTO_RECOVERY\n  wifiRecoveryService();\n#endif' in s
assert s.count('wifiRecoveryService();') == 1
assert 'WiFi.begin(networkSettings.ssid[idx],networkSettings.password[idx])' in s, 'STA connect helper retains WiFi.begin'
assert s.count('server.end();') == 2, 'One AP transition and one optional STA recovery close listeners'
assert 'out.print(F(",\\"wifiAutoRecovery\\":"));out.print(ODL_WIFI_AUTO_RECOVERY ? 1 : 0);' in s
assert '#define ODL_FIRMWARE_VERSION "1.2.0"' in s
print('PASS RC2a: active reconnect opt-out and diagnostics exposed')
