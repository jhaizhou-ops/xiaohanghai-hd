"""连着开机数崩几回：stormwin.py 输出目录 几回。四条道并着开，进到准备页备完就关掉重来。每回都当头一次：重新核资源包、走导入那一页，核完紧接着一起开库，2026-12-26 就是在这个当口撞上没上锁的名册"""
import os,re,shutil,subprocess as sp,sys,time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
HERE=Path(__file__).resolve().parent;T=Path(sys.argv[1]).resolve();N=int(sys.argv[2]);shutil.rmtree(T,ignore_errors=True);(HERE/'小航海时代-资源包-1.hailu').exists() or os.link(next(HERE.parent.glob('*.hailu')),HERE/'小航海时代-资源包-1.hailu')
def lane(k):
    H=T/str(k);H.mkdir(parents=True);[shutil.copy(f,H/f.name) for f in (HERE/'home').glob('pipes-*.bin')];R=[]
    for i in range(N//4):
        f=H/f'{i}.txt';(H/'资源包.txt').unlink(missing_ok=True);p=sp.Popen([str(HERE/'小航海时代.exe')],cwd=HERE,env=dict(os.environ,GPU='Intel',SILENT='1',REMOTE=str(H/'remote.txt'),GAME_HOME=str(H),BRING='1'),stdout=f.open('wb'),stderr=sp.STDOUT);end=time.time()+90;how='没等到'
        while time.time()<end:
            t=f.read_text(encoding='utf-8',errors='replace')
            if '[崩]' in t or p.poll() is not None:how='崩 '+' '.join(re.findall(r'\[崩\].*',t))[:160];break
            if '[准备]' in t:how='好';break
            time.sleep(.1)
        p.kill();p.wait();R.append(how)
    return R
with ThreadPoolExecutor(4) as e:R=sum(e.map(lane,range(4)),[])
bad=[r for r in R if r!='好'];print(f'开 {len(R)} 回，好 {len(R)-len(bad)}，不好 {len(bad)}');[print('  ',b) for b in bad[:12]];print('走完',flush=True)
