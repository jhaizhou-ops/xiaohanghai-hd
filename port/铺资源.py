#!/usr/bin/env python3
"""把编译用零件铺进代码仓：铺资源.py [零件的 zip] [资源包 .hailu]，不写就到仓库根目录里找。哪个系统都能跑，不用装别的。重铺一遍也行，改过的代码不会被盖掉。
零件里的 编译/ 照原位铺开，素材/ 整夹换新。资源包不用解开：装好游戏以后导入它；这里只核一遍它对不对、全不全。编 Mac、iPhone 的把 苹果/ 也放在根目录，那时才从资源包里取素材。
铺好的文件时刻都记成“刚才”，这样编译脚本才知道素材比代码新，不会去重新生成它们。"""
import hashlib,os,shutil,sys,time,zipfile
from pathlib import Path
if sys.platform=='win32' and not sys.flags.utf8_mode:import subprocess;sys.exit(subprocess.run([sys.executable,'-X','utf8',*sys.argv]).returncode)      # Windows 默认的编码印不出中文
ROOT=Path(__file__).resolve().parents[1];MAC=sys.platform=='darwin';now=time.time();A=[Path(x).resolve() for x in sys.argv[1:]]
def find(tail,what):
    L=[p for p in A if p.name.endswith(tail)] or sorted(ROOT.glob('*'+tail))
    if len(L)>1:sys.exit(f'{what}有 {len(L)} 份，把要用的那份写在后面：'+'、'.join(p.name for p in L))
    return L[0] if L else None
def put(f,to):
    to.parent.mkdir(parents=True,exist_ok=True);to.unlink(missing_ok=True)
    with to.open('wb') as o:shutil.copyfileobj(f,o,1<<20)
    os.utime(to,(now,now))
bag=find('.zip','零件');res=find('.hailu','资源包');food=ROOT/'素材'
if not bag:sys.exit(f'没找到编译用零件：把“小航海时代-编译用零件.zip”放到 {ROOT}，或者把它的位置写在后面')
with zipfile.ZipFile(bag) as z:
    L=[i for i in z.infolist() if not i.is_dir()]
    if '素材/res.txt' not in z.namelist() or not all(i.filename.startswith(('编译/','素材/')) for i in L):sys.exit(f'{bag.name} 不是编译用零件')
    if food.exists():shutil.rmtree(food)
    for i in L:
        with z.open(i) as f:put(f,ROOT/(i.filename[3:] if i.filename.startswith('编译/') else i.filename))
print('零件',len(L),'个，铺好了');_,_,v,want=(food/'res.txt').read_text(encoding='utf-8').split('\n')[0].split('\t')
if not res:print(f'没找到资源包：安卓现在能编；要玩、要编 Mac 和 iPhone，还得有第 {v} 版（小航海时代-资源包-{v}.hailu）');sys.exit()
with zipfile.ZipFile(res) as z:
    b=z.read('res.tsv')
    if hashlib.sha256(b).hexdigest()!=want:sys.exit(f"{res.name} 是第 {b.split(chr(9).encode())[2].decode()} 版或者坏了，这份零件要配第 {v} 版")
    S=dict(reversed(l.split('\t')[::2]) for l in b.decode().splitlines()[1:]);bad=set(S)-set(z.namelist())
    for n,s in S.items():
        if n in bad:continue
        try:
            with z.open(n) as f:h=hashlib.file_digest(f,'sha256').hexdigest()
        except zipfile.BadZipFile:h=''
        if h!=s:bad.add(n)
    if bad:sys.exit(f'{res.name} 有 {len(bad)} 个文件坏了或缺了，请重新传一次：{sorted(bad)[:3]}')
    print(f'资源包是第 {v} 版，{len(S)} 个文件都对')
    if MAC and (ap:=ROOT/'苹果').is_dir():
        L=[p for p in ap.rglob('*') if p.is_file() and p.name not in('.DS_Store','借素材.txt','快捷方式.txt')]
        for p in L:
            with p.open('rb') as f:put(f,ROOT/p.relative_to(ap))
        K=(ap/'借素材.txt').read_text(encoding='utf-8').splitlines()
        for n in K:
            with ((food/n).open('rb') if (food/n).is_file() else z.open(n)) as f:put(f,ROOT/n)
        for l in (ap/'快捷方式.txt').read_text(encoding='utf-8').splitlines():
            n,to=l.split('\t');q=ROOT/n;q.parent.mkdir(parents=True,exist_ok=True);q.unlink(missing_ok=True);q.symlink_to(to)
        print('苹果',len(L),'个，另从资源包和素材里取',len(K),'个')
