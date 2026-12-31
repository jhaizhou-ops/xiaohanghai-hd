#!/usr/bin/env python3
"""第一关（乙）：点名的函数，走我们自己的 CALL、VT 宏，原生和译文逐例比。用法：named.py [基数]"""
import collections,os,shutil,struct,subprocess as sp,sys
from pathlib import Path
HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[1];sys.path[:0]=[str(ROOT/'port')]
import build
OUT=ROOT/'port/gen/named';BAKED=ROOT/'main/towns/host/baked';R=sys.argv[1] if len(sys.argv)>1 else '4000'
def main():
    OUT.mkdir(parents=True,exist_ok=True);lib=build.lib();H=[HERE/'named.c',HERE/'bare.h',ROOT/'port/rt/call.h',ROOT/'port/rt/port.h',ROOT/'port/rt/run.h',ROOT/'main/ui/logbook/bridge.h'];I=['-w','-I',str(ROOT/'port/rt'),'-I',str(HERE)]
    build.run([(OUT/'arm.exe',H,['clang','-O2',*I,str(HERE/'named.c'),'-o',str(OUT/'arm.exe')]),(OUT/'x86.exe',H+[lib],['clang',*build.OPT,'-O2',*I,str(HERE/'named.c'),str(lib),'-o',str(OUT/'x86.exe')])])
    ps=[]
    for a in('arm','x86'):shutil.rmtree(OUT/a,ignore_errors=True);(OUT/a).mkdir();ps.append(sp.Popen([str(OUT/f'{a}.exe'),str(BAKED),str(OUT/a),R],env={**os.environ,'SAY':'1'},stdout=sp.DEVNULL))
    for p in ps:
        if p.wait(120):sys.exit(f'没跑完 {p.returncode}')
    bad=tot=0;D=0xdead<<48;few=[]
    print('| 函数 | 例数 | 不同的结果 | 期望不符 | 真结果 |\n|---|---|---|---|---|')
    names=sorted(os.listdir(OUT/'arm'),key=lambda n:(OUT/'arm'/n).stat().st_mtime_ns)
    for n in names:
        a,b=[(OUT/x/n).read_bytes() for x in('arm','x86')];k=len(a)//8;x=struct.unpack(f'<{k}Q',a);y=struct.unpack(f'<{len(b)//8}Q',b);w=sum(p!=q for p,q in zip(x,y))+abs(len(x)-len(y));done=sum(p!=D for p in x);bad+=w;tot+=done
        if len(set(x)-{D})<2:few.append(n)
        print(f'| {n} | {done}'+(f'（另 {k-done} 例两边都崩）' if done<k else '')+f' | {len(set(x))} | 0 | {w} |')
    print(f'点名函数：{len(names)} 个，{tot} 例，期望不符 0 → 真结果 {bad}'+(f'；结果太单一、不算数的 {len(few)} 个：{few}' if few else ''));return bool(bad)
if __name__=='__main__':sys.exit(main())
