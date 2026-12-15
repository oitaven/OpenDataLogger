#!/usr/bin/env python3
"""Validate time order for adjacent original OpenDataLogger CSV files.
Usage: python tests/test_csv_continuity.py /path/ODL0019.CSV /path/ODL0020.CSV
"""
import sys
from pathlib import Path

if len(sys.argv) != 3:
    raise SystemExit('Usage: python tests/test_csv_continuity.py first.csv second.csv')
count=0
last=None
for file in map(Path, sys.argv[1:]):
    n=0
    for line in file.open(encoding='utf-8'):
        if not line.startswith('S;'):
            continue
        columns=line.rstrip('\r\n').split(';')
        stamp=int(columns[1])
        if last is not None and stamp-last != 250:
            raise AssertionError(f'Gap/duplicate at {file.name}:{n+1}: {stamp-last} ms')
        last=stamp
        count+=1
        n+=1
    print(f'{file.name}: {n} samples')
print(f'PASS: {count} consecutive 250 ms samples across files')
