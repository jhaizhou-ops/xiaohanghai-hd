#!/usr/bin/env python3
"""把规则内核的宿主层编成 x86-64（无画面）。清单照 kernel/host/Makefile 的 town.o，只换两样：目标机器（源文件里带 __x86_64__ 的几处）；
原版代码换成译文 xl.a。host.py [--试] 只编不链，列出每个文件的错。"""
import json,os,re,shlex,subprocess as sp,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
PORT=Path(__file__).resolve().parent;ROOT=PORT.parent;sys.path[:0]=[str(PORT)]
import build
MAIN=ROOT/'main';HOST=MAIN/'kernel/host';GEN=PORT/'gen';OBJ=GEN/'host'
SKIP=re.compile(r'\.S$')
def plan():
    """编哪些文件、带什么参数。清单在 port/plan.json，入库：在 Mac 上每次照 Makefile 核一遍，变了就改；别的系统直接读"""
    f=PORT/'plan.json'
    if sys.platform!='darwin':return [tuple(x) for x in json.loads(f.read_text(encoding='utf-8'))]
    out=sp.run(['make','-n','-B','town.o'],cwd=HOST,capture_output=True,text=True,check=True).stdout;L=[]
    for l in out.splitlines():
        if not re.match(r'clang(\+\+)? .* -c ',l):continue
        a=shlex.split(l);src=a[a.index('-c')+1];o=a.index('-o')
        if SKIP.search(src):continue
        keep=[x for i,x in enumerate(a) if i not in(0,o,o+1,a.index('-c'),a.index('-c')+1) and x not in('-MMD','-MP','-g','-Wall','-Werror=unguarded-availability') and not x.startswith('-mmacosx')]
        L.append((a[0],src,keep))
    t='[\n'+',\n'.join(json.dumps(x,ensure_ascii=False) for x in L)+'\n]\n'
    if not f.exists() or f.read_text(encoding='utf-8')!=t:f.write_text(t,encoding='utf-8')
    return L
def over():
    """我们的规则代码用的宏（bridge.h）定义完，再换成 x86 的：映射一份末尾多一行的"""
    B=MAIN/'ui/logbook/bridge.h';o=GEN/'over/bridge.h';y=GEN/'over.yaml';o.parent.mkdir(parents=True,exist_ok=True);b=B.read_text()+'\n#include "doors.h"\n'
    if not o.exists() or o.read_text()!=b:o.write_text(b)
    t=json.dumps({'version':0,'case-sensitive':'false','roots':[{'type':'file','name':str(B),'external-contents':str(o)}]})
    if not y.exists() or y.read_text()!=t:y.write_text(t)
    return ['-ivfsoverlay',str(y)]
def flags():return [*build.OPT,'-w','-fwrapv','-ffp-contract=off','-I',str(PORT/'rt'),'-include',str(PORT/'rt/pre.h'),*over()]
def main():
    build.lib();F=flags();jobs=[];deps=[PORT/'rt/pre.h',PORT/'rt/call.h',PORT/'rt/doors.h',GEN/'over/bridge.h',*HOST.glob('*.h'),*(HOST.parent/'gfx').rglob('*.h')]
    for cc,src,a in plan():
        s=(HOST/src).resolve();o=OBJ/(re.sub(r'[^\w.]','_',src)+'.o');d=[x for x in [s,*deps] if x.exists()];jobs.append((o,d,[cc,*F,*a,'-c',str(HOST/src),'-o',str(o)]))
    def go(j):
        o,d,c=j
        if o.exists() and all(x.stat().st_mtime<=o.stat().st_mtime for x in d):return None
        o.parent.mkdir(parents=True,exist_ok=True);r=sp.run(c,cwd=HOST,capture_output=True,text=True);return (c[c.index('-c')+1],r.stderr) if r.returncode else 1
    with ThreadPoolExecutor(os.cpu_count()) as pool:R=list(pool.map(go,jobs))
    bad=[r for r in R if isinstance(r,tuple)];print(f'宿主 {len(jobs)} 个文件，编了 {sum(r==1 for r in R)} 个，没过 {len(bad)} 个')
    for s,e in bad:print('==',os.path.relpath(s,HOST),'\n   '+'\n   '.join([l.split('/')[-1][:230] for l in e.splitlines() if 'error' in l][:6]))
    return jobs,bad
FW=[x for f in 'Cocoa Security WebKit UserNotifications QuartzCore Metal MetalFX GameController CoreBluetooth IOBluetooth CoreHaptics IOKit IOUSBHost AudioToolbox CoreAudio AVFAudio CoreFoundation CoreGraphics VideoToolbox CoreMedia CoreVideo ImageIO UniformTypeIdentifiers Foundation Network MetalPerformanceShaders MetalKit AVFoundation IOSurface CoreText Accelerate'.split() for x in('-framework',f)]+['-lc++','-lz','-lcompression','-lsqlite3']
def link(driver,name,strict=False):
    """原生和译文各链一个：同一份宿主源码、同一个 driver（port/check 里的 .m），差别只在机器和原版代码的跑法"""
    jobs,bad=main()
    if bad:sys.exit(1)
    F=flags();O=GEN/'o';d=[PORT/'check'/driver,PORT/'rt/call.h',PORT/'rt/run.h'];inc=[f'-I{HOST}',f'-I{MAIN}/ui/logbook',f'-I{MAIN}/towns/host',f'-I{HOST}/../gfx/nvn','-fobjc-arc','-w'];N=GEN/'native';N.mkdir(exist_ok=True)
    build.run([(O/'host_x86.o',[PORT/'rt/host_x86.c',PORT/'rt/run.h',PORT/'rt/port.h'],['clang',*F,'-O2',*inc,'-c',str(PORT/'rt/host_x86.c'),'-o',str(O/'host_x86.o')]),(O/'absent.o',[PORT/'rt/absent.c'],['clang',*build.OPT,'-w','-O1','-c',str(PORT/'rt/absent.c'),'-o',str(O/'absent.o')]),
        (O/f'{name}.o',d,['clang',*F,'-O2',*inc,'-c',str(PORT/'check'/driver),'-o',str(O/f'{name}.o')]),(N/f'{name}.o',d,['clang','-O2',*inc,'-I',str(PORT/'rt'),'-c',str(PORT/'check'/driver),'-o',str(N/f'{name}.o')])])
    # 剧本把 bridge.c 包进来编，两边都用它顶掉原来那一份
    w=PORT/'check/world.c';pl=next(x for x in plan() if x[1].endswith('bridge.c'));wd=[w,*(MAIN/'ui/logbook').glob('*.[hc]'),*(MAIN/'play').rglob('*.h'),PORT/'rt/call.h',PORT/'rt/doors.h']
    def cc(extra,o):return ['sh','-c','cd "$0" && exec "$@"',str(HOST),'clang',*extra,*pl[2],'-w','-c',str(w),'-o',str(o)]
    build.run([(O/'world.o',wd,cc(F,O/'world.o')),(N/'world.o',wd,cc(['-mmacosx-version-min=14.0'],N/'world.o'))])
    arm=sorted(x for x in (HOST/'gen/obj').rglob('*.o') if x.name!='bridge.c.o')+[N/'world.o',MAIN/'bin/melee.o']
    x86=[j[0] for j in jobs if 'bridge.c' not in j[0].name]+[O/'world.o',O/'host_x86.o',O/'absent.o',O/f'{name}.o',build.strict() if strict else GEN/'xl.a'];r=[]
    for arch,L,out in(('x86_64',x86,GEN/f'{name}-strict'),) if strict else (('arm64',[*arm,N/f'{name}.o'],N/name),('x86_64',x86,GEN/name)):
        q=sp.run(['clang++','-arch',arch,'-mmacosx-version-min=14.0','-w',*map(str,L),*FW,'-o',str(out)],capture_output=True,text=True)
        if q.returncode:
            miss=re.findall(r'^  "_?([^"]+)", referenced',q.stderr,re.M);print(arch,'没链上',len(miss),miss[:80] or q.stderr[:1500]);r.append(miss)
    return r
if __name__=='__main__':sys.exit(bool(main()[1]))
