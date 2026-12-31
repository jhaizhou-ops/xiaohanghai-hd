#!/usr/bin/env python3
"""真 Windows 上跑第三关的剧本（port/check/world.c），把每一步写出来的东西抄回来，和 Mac 原生的逐字节比。play.py 全｜真开局｜清｜[主角 0–6] [天数] """
import os,shutil,subprocess as sp,sys
from pathlib import Path
from importlib.util import spec_from_file_location as sf,module_from_spec as mf
HERE=Path(__file__).resolve().parent;q=sf('wh',HERE/'host.py');H=mf(q);q.loader.exec_module(H);W=H.W
def stock():
    """原版数据包、字库、烤好的代码、测试档送到真机的 uw4-port/data（约 590 MB）。大小对得上就不再送。用完跑 play.py 清 删掉"""
    R=HERE.parents[1];L={'romfs.pack':R/'main/romfs.pack','baked':R/'main/towns/host/baked','save':R/'main/towns/host/run/save'};size=lambda p:sum(f.stat().st_size for f in p.rglob('*') if f.is_file()) if p.is_dir() else p.stat().st_size
    W.mkdir();r,o=W.ps(f'mkdir data -Force|Out-Null;'+';'.join(f'"{n} "+[long](Get-ChildItem data\\{n} -Recurse -File -EA 0|measure Length -Sum).Sum' for n in L));have=dict(l.rsplit(' ',1) for l in o.decode().splitlines() if ' ' in l)
    for n,p in L.items():
        if have.get(n)!=str(size(p)):print('送',n,flush=True);sp.run(['scp','-q','-r','-o','BatchMode=yes','-o','LogLevel=ERROR',str(p),f'{W.HOST}:{W.FAR}/data/'],check=True)
def run(hero=0,days=30,secs=90,env={},tag=None):
    t=tag or f'h{hero}';s=';'.join(f'$env:{k}="{v}"' for k,v in {'SCRIPT_LOAD':'1','SCRIPT_HERO':hero,'SCRIPT_DAYS':days,'SECS':secs,**env}.items() if v is not None)
    r,o=W.ps(f'Remove-Item -Recurse -Force data\\{t} -EA 0;mkdir data\\{t}\\out|Out-Null;Copy-Item -Recurse data\\save data\\{t}\\save;{s};cmd /c "voyage.exe data data\\{t}\\save data\\{t}\\out > data\\{t}\\log 2>&1";"退出 $LASTEXITCODE";tar -cf {t}.tar -C data\\{t} out log',timeout=secs+60)
    d=W.W/'play'/t;shutil.rmtree(d,ignore_errors=True);d.mkdir(parents=True);W.get(f'{t}.tar',to=d);sp.run(['tar','xf',str(d/f'{t}.tar'),'-C',str(d)]);return d,o.decode(errors='replace').strip()
def check(heroes=range(7)):
    """七位主角各一遍，和 Mac 原生的逐字节比；再故意多掷一次骰子，看尺子报不报"""
    sys.path[:0]=[str(HERE.parent/'check')];import go,month;from concurrent.futures import ThreadPoolExecutor
    need=[h for h in heroes if not (go.RUN/f'n1-{h}/out/99-话').exists()];K=len(list((go.RUN/'n1-0/out').glob('*')))
    if need:sys.exit(f'缺 Mac 原生的标准答案（主角 {need}）：先跑 port/check/month.py all')
    bad=0;J=[(h,{},f'h{h}') for h in heroes]+[(0,{'SCRIPT_SLIP':'1'},'slip')]
    with ThreadPoolExecutor(4) as p:R=list(p.map(lambda j:run(j[0],30,60,j[1],j[2]),J))
    for (h,e,t),(d,o) in zip(J,R):
        if not any('剧本做完' in l for l in (d/'log').read_text(errors='replace').splitlines()):print(t,'没做完',o);bad+=1;continue
        if len(list((go.RUN/f'n1-{h}/out').glob('*')))!=K:print(t,'没比：Mac 那头的标准答案不齐，多半正在重跑');bad+=1;continue
        n=month.compare(go.RUN/f'n1-{h}/out',go.RUN/f'n2-{h}/out',d/'out',h,True)
        if e:print(f'尺子：故意多掷一次骰子，期望报出不同 → 真结果 {n} 份不同');bad+=not n
        else:bad+=bool(n)
    return bad
if __name__=='__main__':
    a=[x for x in sys.argv[1:] if x[0]!='-']
    if '清' in a:                                         # 只删自己那个文件夹
        W.ps('Set-Location $env:USERPROFILE;Remove-Item -Recurse -Force uw4-port');sys.exit()
    miss=H.main()
    if miss:sys.exit(1)
    stock();W.put(W.W/'voyage.exe')
    if '全' in sys.argv:sys.exit(bool(check()))
    if '真开局' in sys.argv:                               # 不接档：标题点“开始新游戏”，选主角、演完开场剧情再进城；原版片头要一分钟
        sys.path[:0]=[str(HERE.parent/'check')];import go,month;d,o=run(0,30,115,{'SCRIPT_LOAD':None},'rx');print(o,(d/'log').read_text(errors='replace')[-600:]);sys.exit(bool(month.compare(go.RUN/'r1/out',go.RUN/'r2/out',d/'out',0,True)))
    if '--只编' not in sys.argv:
        d,o=run(int(a[0]) if a else 0,int(a[1]) if len(a)>1 else 30,int(os.environ.get('SECS',90)),{k:v for k,v in os.environ.items() if k.startswith(('DM_','PORT_'))});print(o);sp.run([sys.executable,'-B',str(HERE/'where.py'),str(W.W/'voyage.exe'),str(d/'log')]);L=(d/'log').read_text(errors='replace').splitlines();print(len(L),'行');print('\n'.join(l[:230] for l in (L if len(L)<70 else L[:25]+['…']+L[-40:])))
