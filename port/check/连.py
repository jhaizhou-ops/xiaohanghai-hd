"""不带画面的那四份各连一遍，看缺哪些名字：连.py [原生 安卓 窗 台子]，不写就全连，约一分。main/ 里的内核、页面新叫了海面或捏船那头的函数以后跑
补在哪：原生 port/check/voyage.m，安卓和 Windows 都是 port/win/left.c，台子 main/towns/host/bench.m（它带着缺也连得上，走到才崩，所以另查）。要往回填东西的函数得真填，不能只回 0"""
import importlib.util as u,re,subprocess as sp,sys
from pathlib import Path
R=Path(__file__).resolve().parents[1];H=R.parent/'main/kernel/host';sys.path[:0]=[str(R/'android'),str(R)];要=sys.argv[1:] or ['原生','安卓','窗','台子'];sys.argv=['x'];坏=[]
real=sp.run
def run(c,**k):                                              # 原生那步连不上时只抛异常，把缺的名字挑出来
    if isinstance(c,list) and c[0]=='clang++' and c[-2]=='-o' and Path(c[-1]).name=='voyage':
        r=real(c,capture_output=True,text=True);缺=re.findall(r'"_(\w+)", referenced from:\n\s+(.*)',r.stderr);print('  缺',缺) if 缺 else None;r.check_returncode();return r
    return real(c,**k)
def 窗():
    q=u.spec_from_file_location('wh',R/'win/host.py');m=u.module_from_spec(q);q.loader.exec_module(m);return m.main()
def 台子():
    e=H/'bench';e.unlink(missing_ok=True);real(['make','bench'],cwd=H,check=True,capture_output=True);装=real(['nm','-g',str(H/'town.o')],capture_output=True,text=True).stdout;缺=[]
    for l in real(['nm','-m','-u',str(e)],capture_output=True,text=True).stdout.splitlines():
        if 'dynamically looked up' in l:缺.append(l.split()[2 if '(' in l else 1])
    return [x for x in 缺 if not re.match(r'_bench_',x)]     # 捏船台那些：台子报没开着，走不到
for n in 要:
    print('==',n,flush=True)
    try:
        if n=='原生':
            import check;sp.run=run;(R/'gen/native/voyage').unlink(missing_ok=True);check.native();q=[]
        elif n=='安卓':import core;core.link();q=[]
        else:q=窗() if n=='窗' else 台子()
    except (sp.CalledProcessError,SystemExit):q=['见上']
    finally:sp.run=real
    if q:print('  缺',q);坏.append(n)
print('没连上的',坏 or '没有');sys.exit(bool(坏))
