#!/usr/bin/env python3
"""原子操作和内存次序：说明见 atoms.c。原生、译文各跑一遍"""
import subprocess as sp,sys
from pathlib import Path
HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[1];sys.path[:0]=[str(ROOT/'port')]
import build
O=ROOT/'port/gen/atoms';O.mkdir(parents=True,exist_ok=True);lib=build.lib();I=['-w','-O2','-I',str(ROOT/'port/rt'),'-I',str(HERE)];r=0
sp.run(['clang',*I,str(HERE/'atoms.c'),'-o',str(O/'arm')],check=True);sp.run(['clang',*build.OPT,*I,str(HERE/'atoms.c'),str(lib),'-o',str(O/'x86')],check=True)
for w in('arm','x86'):print({'arm':'原生','x86':'x86 译文'}[w],flush=True);r|=sp.run([str(O/w),str(ROOT/'main/towns/host/baked')],stderr=sp.DEVNULL).returncode
sys.exit(r)
