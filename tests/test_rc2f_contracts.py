#!/usr/bin/env python3
from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'OpenDataLogger.ino').read_text()
w=(r/'WebPage.html').read_text()
sd=(r/'OptionalSD.h').read_text()
assert '#define ODL_FIRMWARE_VERSION "1.2.0"' in s
assert s.index('#include "AdvancedFeatures.h"') < s.index('#include "DigitalProcessing.h"') < s.index('#include "OptionalSD.h"')
assert s.index('void observeAcEdge(') < s.index('void observeDigitalEdge(')
assert 'observeAcEdge(idx,stamp.ms);' in s
assert 'digitalModeForChannel(id)!=0' in s
assert 'saveDigitalProcessing();' in s
assert 'digitalProcessing.mode[e.channel-6]!=DIGITAL_MODE_EDGES' in s
assert 'sdLastEdgeSeq=found.sequence;' in sd
assert 'if(state==sdAcRecordedLevel[idx])continue;' in sd
assert 'sdAcRecordedLevel[idx]=state;' in sd
assert 'uint8_t sdDownloadBuffer[1024]' in sd
assert 'downloadSlowWrites' in sd
assert 'id="analogSmooth"' in w and 'id="minTemperatureSpan"' in w
assert 'plotValueCache.set(c.id,series)' in w
assert 'const targetSpan=c.type===2?minTemperatureSpan:0;' in w
assert 'Number(c.digitalMode||0)===0' in w
assert 'id="digitalMode${c.id}"' in w
assert (r/'WebPageCompressed.h').is_file()
print('PASS RC2g integration contracts: version, includes, capture, SD, UI, encoded Web')
