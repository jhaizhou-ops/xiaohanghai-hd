#!/usr/bin/env python3
"""真 Windows 上重跑对拍：Mac 这头 ARM 原生出标准答案，那头跑译文，逐例比。check.py [ops] [ties] [atoms] [race] [named] [fuzz]，不写就全跑。先跑过 port/run.py（标准答案的程序是它编的）"""
import collections,os,re,struct,subprocess as sp,sys
from pathlib import Path
HERE=Path(__file__).resolve().parent;PORT=HERE.parent;ROOT=PORT.parent;sys.path[:0]=[str(HERE),str(PORT/'check')]
from importlib.util import spec_from_file_location as sf,module_from_spec as mf
q=sf('winbuild',HERE/'build.py');w=mf(q);q.loader.exec_module(w)
GEN,W,C=PORT/'gen',PORT/'gen/w',PORT/'check';BAKED=ROOT/'main/towns/host/baked';T=[]
def note(what,want,got,ok):T.append((what,want,got,ok));print(f'{"过" if ok else "没过"}  {what}：期望 {want} → {got}',flush=True)
def bins():                                                # 改写过的代码文件，运行时要装进内存。只送一次
    r,o=w.ps("(Get-ChildItem baked -EA SilentlyContinue | measure Length -Sum).Sum");L=[f for f in BAKED.iterdir() if re.fullmatch(r'(main|sdk)\.(patched\.bin|fixups\.tsv)',f.name)];n=sum(f.stat().st_size for f in L)
    if o.strip()!=str(n).encode():w.ps('mkdir baked -Force');w.put(*L,to='baked')
def ops():
    o=GEN/'ops'
    if not (o/'native').exists():sys.exit('先跑 port/check/ops.py')
    e=W/'ops.exe';srcs=[*sorted(o.glob('t*.c')),PORT/'rt/math.c'];O=W/'ops';O.mkdir(exist_ok=True)
    w.build.run([(O/(s.name+'.o'),[s,PORT/'rt/port.h'],[w.CC,*w.F,*w.X,'-I',str(o),'-c',str(s),'-o',str(O/(s.name+'.o'))]) for s in srcs]+[(O/'ops.o',[C/'ops.c',o/'cases.h'],[w.CC,*w.F,*w.X,'-DXL','-I',str(o),'-c',str(C/'ops.c'),'-o',str(O/'ops.o')]),(O/'posix.o',[HERE/'posix.c'],[w.CC,*w.F,'-O2','-w','-c',str(HERE/'posix.c'),'-o',str(O/'posix.o')])])
    sp.run([w.CC,*[str(x) for x in O.glob('*.o')],'-static','-o',str(e)],check=True);w.put(e);r,_=w.ps('cmd /c "ops.exe > ops.out"; exit $LASTEXITCODE');w.get('ops.out',to=W);a=sp.run([str(o/'native')],stdout=sp.PIPE).stdout;b=(W/'ops.out').read_bytes()
    bad=sum(a[i:i+8]!=b[i:i+8] for i in range(0,len(a),8)) if len(a)==len(b) else -1;note('指令对拍',f'{len(a)//8} 例不符 0',f'{bad}（退出 {r}）' if bad>=0 else f'长度不对 {len(b)}/{len(a)}（退出 {r}）',not bad and not r)
def ties():
    r=sp.run([sys.executable,'-B',str(C/'ties.py'),'win'],capture_output=True,text=True);note('舍入边角','不符 0',r.stdout.splitlines()[-1].split('真结果 ')[-1],not r.returncode)
def atoms():
    bins();w.put(w.exe('atoms',[C/'atoms.c']));r,o=w.ps('.\\atoms.exe baked; exit $LASTEXITCODE');print(o.decode());note('原子操作和内存次序','0 项不对',f'{r} 项',r==0 and b'\xe7\x9c\x9f' in o)
def race():
    bins();w.put(w.exe('race',[C/'race.cc'],'-DWAY=1','-std=c++20','-lpsapi',cxx=True));_,a=w.ps('.\\race.exe baked');w.ps('Start-Sleep 1');_,b=w.ps('.\\race.exe baked')
    sp.run(['zsh',str(C/'race.sh')],check=True,stdout=sp.DEVNULL,stderr=sp.DEVNULL);L=lambda s:[l.split('\t') for l in s.strip().splitlines()];N,M=[L((GEN/f'race/{i}.txt').read_text()) for i in(0,1)];A,B=L(a.decode()),L(b.decode())
    print('| 函数 | Mac 原生 纳秒 | Mac Rosetta | 真 Windows（两趟） | 比 Mac 原生 | 比 Rosetta | 结果一致 |\n|---|---|---|---|---|---|---|');same=len(A)==len(N)>8
    for n,m,x,y in zip(N,M,A,B):
        if len(n)<4:print('|',n[0],'|',n[1],'|',m[1],'|',x[1],'/',y[1],'| | | |');continue
        t=min(float(x[1]),float(y[1]));ok=n[3]==x[3]==y[3];same&=ok;print(f'| {n[0]} | {n[1]} | {m[1]} | {x[1]} / {y[1]} | {t/float(n[1]):.1f} 倍 | {t/float(m[1]):.2f} 倍 | {"是" if ok else "否"} |')
    note('速度那 8 个函数的结果','和原生全同','全同' if same else '有不同',same)
def named():
    import named as N
    bins();w.put(w.exe('named',[C/'named.c']));O=GEN/'named'
    if not (O/'arm').exists():sys.exit('先跑 port/check/named.py')
    n=len((O/'arm'/'换日历_1781c0').read_bytes())//32
    r,o=w.ps(f'Remove-Item named.out -Recurse -Force -EA SilentlyContinue; mkdir named.out | Out-Null; .\\named.exe baked named.out {n}; $r=$LASTEXITCODE; tar -cf named.tar named.out; exit $r');w.get('named.tar',to=W);sp.run(['rm','-rf',str(W/'named.out')]);sp.run(['tar','-xf',str(W/'named.tar'),'-C',str(W)],check=True)
    D=0xdead<<48;tot=bad=0;L=sorted(os.listdir(O/'arm'))
    for f in L:
        a=(O/'arm'/f).read_bytes();p=W/'named.out'/f;b=p.read_bytes() if p.exists() else b'';x=struct.unpack(f'<{len(a)//8}Q',a);y=struct.unpack(f'<{len(b)//8}Q',b);k=sum(i!=j for i,j in zip(x,y))+abs(len(x)-len(y));bad+=k;tot+=sum(i!=D for i in x)
        if k:print('  不符',f,k,'/',len(x))
    note(f'点名函数 {len(L)} 个',f'{tot} 例不符 0',f'{bad}（退出 {r}）',not bad and not r)
FAR='''import subprocess as sp,struct,sys,os
from concurrent.futures import ThreadPoolExecutor
mod,n,runs,J,fill,cnt=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]),sys.argv[5],int(sys.argv[6])
def go(k):
    out=b"";left=len(range(k,cnt,J))*runs*24
    while len(out)<left:
        r=sp.run(["fuzz.exe","baked",n,mod+".txt",str(k+J*(len(out)//24//runs)),str(J),str(runs)],stdout=sp.PIPE,stderr=sp.DEVNULL,creationflags=0x4000,env={**os.environ,"MS":"120",**({"FILL":"7"} if fill=="1" else {})}).stdout;r=r[:len(r)//24*24]
        out+=r[:left-len(out)];odd=len(out)//24%runs
        if len(out)<left:out+=struct.pack("<QQQ",5,0,0)*((runs-odd) if odd or not r else 0) or struct.pack("<QQQ",5,0,0)*runs
    return out
with ThreadPoolExecutor(12) as p:R=list(p.map(go,range(J)))
open("fuzz.out","wb").write(b"".join(R))
'''
def fuzz():
    import fuzz as Z,contextlib,io
    bins();e=w.exe('fuzz',[C/'fuzz.c']);(W/'far.py').write_text(FAR);J=12
    for mod,runs,fill in(('main',12,False),('main',12,True),('sdk',5,False)):
        E=Z.entries(mod);l=Z.OUT/f'{mod}.txt';l.write_text('\n'.join(f'{a:x}' for a in E));w.put(e,W/'far.py',l);a=Z.shards('arm',mod,l,E,runs,J,fill)
        w.ps(f'python far.py {mod} {Z.xlate.MODS.index(mod)} {runs} {J} {int(fill)} {len(E)}',timeout=600);w.get('fuzz.out',to=W);d=(W/'fuzz.out').read_bytes();b=[];o=0
        for k in range(J):n=len(E[k::J])*runs*24;b.append((0,d[o:o+n]));o+=n
        s=io.StringIO()
        with contextlib.redirect_stdout(s):r=Z.compare(a+b,mod,E,runs,J,fill)
        t=s.getvalue();m=re.search(r'真结果 (.*?)；不算数',t);print('\n'.join(t.splitlines()[:-1][:12]));note(('主程序' if mod=='main' else '系统库')+'全函数随机数'+('（全局量填上数）' if fill else ''),'不符 0',m[1] if m else t[-200:],not r)
if __name__=='__main__':
    w.mkdir();want=sys.argv[1:] or ['ops','ties','atoms','race','named','fuzz'];[globals()[x]() for x in want]
    print('\n| 量什么 | 期望 | 真结果 | 过没过 |\n|---|---|---|---|');[print('|',' | '.join((a,b,c,'过' if d else '**没过**')),'|') for a,b,c,d in T];sys.exit(not all(t[3] for t in T))
