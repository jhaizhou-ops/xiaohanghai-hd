"""别家船的尾流底图：出包前推好装进 coasts/sailing/assets/wake.pack，进海直接读（livewake.inc 的 storedPrint87）。
用法（工作区根目录）：.venv/bin/python -B main/pack/wake.py        真推一遍和箱子比，变了就重装；./main-build all 每回都跑
                     .venv/bin/python -B main/pack/wake.py 查     只比不写，过期就失败；./main-build check 用
不靠记“改了哪些源码”，每回真推一遍来比：改了注释不用重烘，漏记一个文件也瞒不过去。推一遍一秒多。
箱子里六段：四级图（半精度四个数）；配方数和四级图加起来的总数，程序拿它认这张图对不对、坏没坏；在哪块显卡上烘的，只给这个脚本看。"""
import os,re,subprocess as sp,sys,tempfile
from pathlib import Path
import numpy as np
import box
M=Path(__file__).resolve().parents[1];SEA=M/'coasts/sailing';OUT=SEA/'assets/wake.pack'
FAR=.01,.25                                                # 均方根差到自己的几成算变了：同一款显卡；换了显卡（同一片海，安卓模拟器和 Mac 差到 0.10，看着是同一条尾流）
def cook():
    """当场推一遍：配方数、四级图、哪块显卡"""
    with tempfile.TemporaryDirectory() as d:
        r=sp.run(['bin/world','wake',d+'/w'],cwd=SEA,env=os.environ|{'WORLD_TEST':'1','SILENT':'1','DM_AUDIO_MUTE':'1'},capture_output=True,text=True)
        if r.returncode or not os.path.exists(d+'/w'):sys.exit(f'FAIL 尾流底图没推成，退 {r.returncode}：\n'+r.stderr[-800:])
        b=Path(d+'/w').read_bytes();gpu=re.search(r'推了一遍，(.*)，显卡',r.stderr)[1]
    w,h,n=np.frombuffer(b[:12],'<f4').astype(int);at=len(b)-sum((w>>i)*(h>>i)*8 for i in range(n));look=b[:at];levels=[]
    for i in range(n):k=(w>>i)*(h>>i)*8;levels.append(b[at:at+k]);at+=k
    return int(w),int(h),look,levels,gpu
def apart(a,b):
    """两张图差多少：均方根差比自己的均方根，浪和白沫各算各的，取大的"""
    a,b=(np.frombuffer(x,'<f2').reshape(-1,4)[:,:3].astype('f8') for x in (a,b))
    if not np.isfinite(b).all():sys.exit('FAIL 尾流底图里有不是数的数')
    return float((np.sqrt(((a-b)**2).mean(0))/np.sqrt((b**2).mean(0))).max())
w,h,look,levels,gpu=cook();why='还没有'
tally=lambda L:(sum(int(np.frombuffer(x,'<u8').sum()) for x in L)%2**64).to_bytes(8,'little')      # 照每 8 字节一个整数加起来
if OUT.exists():
    *_,old=box.read(OUT);was=[p[5] for p in old];maker=was.pop().decode(errors='replace')
    if was[-1][:-8]!=look or [len(x) for x in was[:-1]]!=[len(x) for x in levels]:why='配方变了'
    elif was[-1][-8:]!=tally(was[:-1]):why='坏了'
    else:d=max(map(apart,was[:-1],levels));why='' if d<FAR[maker!=gpu] else f'推出来差了 {d:.1%}'
if not why:print(f'PASS 尾流底图没过期，和当场推的差 {d:.3%}'+(f'（烘的是 {maker}，这台是 {gpu}）' if maker!=gpu else ''))
elif sys.argv[1:]==['查']:sys.exit(f'FAIL 尾流底图{why}，跑 .venv/bin/python -B main/pack/wake.py 重烘')
else:
    n=box.write(OUT,box.BYTES,w,h,[(i,0,0,0,0,x) for i,x in enumerate([*levels,look+tally(levels),gpu.encode()])]);print(f'尾流底图{why}，已重烘：{n/1e6:.2f} MB → {OUT.relative_to(M)}，要跟着 app 走')
