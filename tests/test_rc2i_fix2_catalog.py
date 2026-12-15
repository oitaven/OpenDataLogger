#!/usr/bin/env python3
"""Regression: sessions are ordered by file creation number, not unknown clock."""
from pathlib import Path
import subprocess, tempfile
root=Path(__file__).resolve().parents[1]
page=(root/'WebPage.html').read_text()
assert 'files.sort((a,b)=>a.name.localeCompare(b.name));' in page
assert 'const activeClockPending=' in page
assert '(!Number(f.start)||!Number(f.end))' in page
assert 'if(meta.anchorAddedLater &&' not in (root/'SDHistory.h').read_text()
js=r"""const files=[{name:'ODL0030.CSV',start:0},{name:'ODL0031.CSV',start:0},{name:'ODL0001.CSV',start:1796300000}];
files.sort((a,b)=>a.name.localeCompare(b.name));
if(files.map(f=>f.name).join('|')!=='ODL0001.CSV|ODL0030.CSV|ODL0031.CSV')process.exit(1);
"""
subprocess.run(['node','-e',js],check=True)
print('PASS FIX2 chronological SD listing and cache refresh policy')
