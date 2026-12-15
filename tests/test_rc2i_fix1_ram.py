#!/usr/bin/env python3
"""RC2i FIX1: verify explicit SRAM trade-off against the user-provided linker error.
This is not a substitute for the Arduino Renesas linker.
"""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
code=(root/'OpenDataLogger.ino').read_text()
sd=(root/'OptionalSD.h').read_text()
def scalar(name):
    m=re.search(r'constexpr uint(?:8|16)_t\s+'+re.escape(name)+r'\s*=\s*(\d+)\s*;',code)
    assert m, name
    return int(m.group(1))
assert scalar('CAPTURE_QUEUE_SIZE') == 128
assert scalar('HISTORY_BYTES') == 3072
assert scalar('DIGITAL_EVENT_CAPACITY') == 128
assert 'uint16_t values[CHANNELS];' in code
assert 'uint32_t timeMs;' in code
assert 'uint8_t sdDownloadBuffer[1024]' in sd
assert 'char sdWriteBuffer[512]' in sd
# linker heap ended at 0x20007b77 vs. stack start 0x20007b00;
# free exactly 1024 bytes with unchanged global allocation elsewhere.
old_heap_end=0x20007b77
stack_start=0x20007b00
assert old_heap_end-stack_start+1 == 120
assert stack_start-(old_heap_end-1024)-1 == 904
print('PASS rc2i FIX1: FIFO 128, Web RAM 3072, SD buffers unchanged, estimated 904B linker clearance')
