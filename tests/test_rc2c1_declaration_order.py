#!/usr/bin/env python3
"""Regression: NTP diagnostic globals must be declared before their use.

This detects the RC2c compiler error reported by the UNO R4 IDE:
'ntpQueries' was not declared in this scope.
"""
from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'OpenDataLogger.ino').read_text()
pos=s.index('void sendDiagnostics(WiFiClient &c)')
for name, decl in [
    ('ntpQueries', 'uint8_t ntpQueries=0;'),
    ('ntpRetryDone', 'bool ntpRetryDone=false;'),
    ('ntpLastQueryDurationMs','uint32_t ntpLastQueryDurationMs=0;'),
    ('ntpMaxQueryDurationMs','uint32_t ntpMaxQueryDurationMs=0;'),
    ('ntpNextQueryMs','uint32_t ntpNextQueryMs=0;'),
]:
    assert s.count(decl)==1, f'duplicate/missing NTP global {name}'
    if name != 'ntpNextQueryMs':
        expected = f'extern {"bool" if name=="ntpRetryDone" else "uint8_t" if name=="ntpQueries" else "uint32_t"} {name};'
        assert expected in s[:pos], f'missing forward declaration: {name}'
    else:
        assert s.index(decl)>pos  # internal retry variable, not needed by diagnostics
assert '#define ODL_FIRMWARE_VERSION "1.2.0"' in s
print('PASS: all NTP diagnostic globals declared before sendDiagnostics()')
