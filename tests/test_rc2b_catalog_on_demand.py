#!/usr/bin/env python3
from pathlib import Path
r=Path(__file__).resolve().parents[1]
w=(r/'WebPage.html').read_text()
assert 'if(!historyMode && useExtendedLive())backfillExtendedLive();' not in w
assert "if(useExtendedLive())backfillExtendedLive(true);" in w
assert "backfillExtendedLive(true);" in w
assert "const files=(await getSdCatalog()).filter" in w  # Historical requests still work
assert "if(name==='sessions'){renderSessionInfo();refreshSdFiles();}" in w
assert 'loadSdFileDetails(true)' in w  # Manual refresh still works
assert 'Date.now()-sdCatalogCheckedAt<300000' in w
assert 'Date.now()-sdFileTableCheckedAt<300000' in w
s=(r/'OpenDataLogger.ino').read_text()
assert '#define ODL_FIRMWARE_VERSION "1.2.0"' in s
assert '#define ODL_WIFI_AUTO_RECOVERY 0' in s
assert 'const unsigned long epoch=WiFi.getTime();' in s  # NTP query inside bounded service
assert s.count('syncClock();')==3  # prototype + startup + AP->STA recovery
print('PASS: user-driven catalog preserved and bounded NTP retry integrated')
