from pathlib import Path
p=Path(__file__).resolve().parents[1]
m=(p/'OpenDataLogger.ino').read_text();s=(p/'OptionalSD.h').read_text();w=(p/'WebPage.html').read_text()
assert 'void serviceExtendedTime()' in m and 'epochForSample' in m
assert 'uptimeExtendedMs+=(uint32_t)(now-previousUptimeTick)' in m
assert 'void setClockAnchor' in m and 'setClockAnchor((uint32_t)epoch,1)' in m
assert 'constexpr uint8_t HEALTH_EVENTS=32;' in m
assert 'void sendHealthEvents' in m and '/api/events' in m
assert '# SESSION_BEGIN=1;CLEAN_END_REQUIRED=1' in s
assert '# END;%lu;%lu' in s and 'sdInspectPreviousFile' in s
assert 'previousIncomplete' in s
assert 'void adaptiveReviewFrame' in m and 'void adaptiveService' in m
assert '# RATE;%lu;%lu;%u' in s
assert 'adaptiveService();' in m and 'adaptiveReviewFrame(frame);' in m
assert 'if(sdLogging){sendHttpError(c,"409 Conflict","Configurar adaptacao antes de iniciar gravacao");}' in m
assert 'if(adaptive.enabled && param(url,"action")!="continuous")' in m
assert 'Reconfigurar' not in m or 'configureDigitalInterrupt' in m
for name in ['captureTimerCallback','observeDigitalEdge']:
    import re
    match=re.search(r'void\s+'+re.escape(name)+r'\([^;]*?\)\s*\{',m)
    assert match, name
    start=match.start()
    end=m.index('\n}',start)
    fragment=m[start:end]
    for forbidden in ('SD.open','SD.begin','Serial.println','WiFi.begin','sdAppend','adaptiveService'):
        assert forbidden not in fragment, (name,forbidden)
assert 'function showAdaptive()' in w and 'function loadHealthEvents()' in w
print('PASS RC1 source contracts — acquisition ISR isolation, headers, event journal and adaptive API')
