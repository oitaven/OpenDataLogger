#!/usr/bin/env python3
"""Structural regression for the Renesas INPUT_PULLUP/IRQ_ENABLE interaction.
This does not replace physical compile / electrical verification.
"""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
code=(root/'OpenDataLogger.ino').read_text()
web=(root/'WebPage.html').read_text()
def extract(name):
    m=re.search(r'(?:void|bool) '+re.escape(name)+r'\s*\([^)]*\)\s*\{',code)
    assert m, name
    start=m.end(); level=1
    for k in range(start,len(code)):
        if code[k]=='{': level+=1
        elif code[k]=='}':
            level-=1
            if not level: return code[start:k]
    raise AssertionError('unclosed '+name)
config=extract('configurePins')
assert 'i<6' in config and 'channelPins[i]' in config
assert 'INPUT_PULLUP' not in config
assert 'configureDigitalInputs();' in extract('setup')
assert extract('rebuildHistory').count('resetDigitalEdgeTracking()')==1
assert 'if(!preserveDigitalEdges)' in extract('rebuildHistory')
assert 'rebuildHistory(analogOnlyChange);' in extract('updateChannel')
assert 'if(id>=6) configureDigitalInterrupt' in extract('updateChannel')
assert 'detachInterrupt(' in extract('configureDigitalInterrupt')
assert 'attachInterrupt(' in extract('configureDigitalInterrupt')
assert 'if(sdLogging) sendHttpError(c,"409 Conflict",' in code
assert 'Parar gravacao SD antes de alterar canais' in code
assert 'await requireStoppedSdForChannels()' in web
assert 'await reload(!digitalChanged)' in web
assert 'const streamReset=digitalIdsChanged||streamRebooted' in web
assert 'const reset=force||clockRestarted' in web
print('PASS RC5f IRQ pinMode separation, analog reconfigure, SD lock, Web preservation')
