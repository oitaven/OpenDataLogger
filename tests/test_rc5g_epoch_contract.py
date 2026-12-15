#!/usr/bin/env python3
from pathlib import Path
r=Path(__file__).resolve().parents[1]
code=(r/'OpenDataLogger.ino').read_text()
web=(r/'WebPage.html').read_text()
sd=(r/'OptionalSD.h').read_text()
assert 'uint32_t layoutEpochMs = 0;' in code
assert 'layoutEpochMs = millis();' in code
assert 'out.print(layoutEpochMs);' in code
assert 'let liveLayoutEpochMs=0;' in web
assert 'Math.max(startTime,liveLayoutEpochMs)' in web
assert 'e.t>=epochStart&&e.t>=segment.start' in web
assert 'r[0]<liveLayoutEpochMs' in web
assert 'statusData.layoutEpochMs' in web
assert 'ODL_SD_SPI_SERIAL_DIAG 0' in sd
assert '#if ODL_ENABLE_SD && ODL_SD_SPI_SERIAL_DIAG' in sd
assert 'if(sdLogging) sendHttpError(c,"409 Conflict",' in code
print('PASS RC5g firmware-web epoch contract, SD safety and disabled serial test')
