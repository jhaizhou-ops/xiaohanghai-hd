#!/usr/bin/env python3
"""把日志里“离程序开头多远”换成函数名。where.py <程序.exe> <日志>"""
import bisect,re,subprocess as sp,sys
from pathlib import Path
def names(exe):
    b=next((Path(__file__).resolve().parents[1]/'dl/mingw').glob('llvm-mingw-*'))/'bin/llvm-nm';L=[l.split() for l in sp.run([str(b),'-n','--defined-only',str(exe)],capture_output=True,text=True).stdout.splitlines()];S=[(int(x[0],16)-0x140000000,x[2]) for x in L if len(x)==3 and x[1] in 'tT'];K=[a for a,_ in S]
    return lambda v:(lambda i:f'{S[i][1]}+{v-S[i][0]:#x}' if i>=0 else hex(v))(bisect.bisect_right(K,v)-1)
if __name__=='__main__':
    f=names(sys.argv[1])
    for l in Path(sys.argv[2]).read_text(errors='replace').splitlines():
        if l.startswith(('[线程]','[约定]','[崩]')):h,*v=l.split();print(h,' ← '.join([v[0]]*(h!='[约定]')+[f(int(x,16)) for x in v[h!='[约定]':]])[:700])
