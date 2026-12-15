#!/usr/bin/env python3
"""Compile and execute the real time-alignment header on the host."""
from pathlib import Path
import subprocess,tempfile
r=Path(__file__).resolve().parents[1]
code=r"""
#include <cassert>
#include <cstdint>
#include "DigitalTimestamp.h"
int main(){
 auto check=[](uint32_t realMs,uint16_t part,uint32_t snapshotMs){
   uint32_t us=(uint32_t)((uint64_t)realMs*1000U+part);
   DigitalTimestamp got=alignDigitalTimestamp(snapshotMs,us);
   assert(got.aligned && got.ms==realMs && got.subUs==part);
 };
 check(1000,123,1000);
 check(1000,999,999);
 check(1000,0,1001);
 check(4294967,800,4294967); // micros() wraps here
 check(4294968,200,4294968);
 check(4294968,0,4294967);
 check(UINT32_MAX,999,UINT32_MAX);
 check(0,0,UINT32_MAX); // millis() wraps
 assert(!alignDigitalTimestamp(120,126123).aligned); // mismatched clocks
 return 0;
}
"""
with tempfile.TemporaryDirectory() as td:
 p=Path(td)/'a.cpp';exe=Path(td)/'a';p.write_text(code)
 subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-I',str(r),str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
print('PASS: RC2h timestamp alignment across millis and micros rollovers')
