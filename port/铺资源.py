#!/usr/bin/env python3
"""把编译要的东西铺进代码仓：铺资源.py [放资源包的夹子]，不写就看仓库根目录和根目录下的 最终资源包/。哪个系统都能跑，不用装别的。重铺一遍也行，改过的代码不会被盖掉。
认两套，有哪套用哪套：
  “小航海时代-美术资源包.zip”（分了卷的是 .001、.002，不用先合卷）和“小航海时代-游戏资源包.zip”：先合成一整套，逐个核指纹，缺哪个、在哪个包里都会说，再铺。同时得到玩家导入用的 .hailu，放在仓库根目录。合一次要空出十来个 GB，用完自己清掉。
  “小航海时代-编译用零件.zip” 和 .hailu：早先单独给的那两样，照旧认。要编 Mac、iPhone 的把 苹果/ 也放在根目录。
铺好的文件时刻都记成“刚才”，这样编译脚本才知道素材比代码新，不会去重新生成它们。"""
import hashlib,os,shutil,sys,time,zipfile
from pathlib import Path
if sys.platform=='win32' and not sys.flags.utf8_mode:import subprocess;sys.exit(subprocess.run([sys.executable,'-X','utf8',*sys.argv]).returncode)      # Windows 默认的编码印不出中文
ROOT=Path(__file__).resolve().parents[1];MAC=sys.platform=='darwin';now=time.time();A=[Path(x).resolve() for x in sys.argv[1:]];food=ROOT/'素材'
sys.path.insert(0,str(Path(__file__).resolve().parent));sys.dont_write_bytecode=True;import 两包
def put(f,to):
    to.parent.mkdir(parents=True,exist_ok=True);to.unlink(missing_ok=True)
    with to.open('wb') as o:shutil.copyfileobj(f,o,1<<20)
    os.utime(to,(now,now))
def lay(names,open_,what):
    if food.exists():shutil.rmtree(food)
    for n in names:
        with open_(n) as f:put(f,ROOT/(n[3:] if n.startswith('编译/') else n))
    print(what,len(names),'个，铺好了')
def apple(ap,pick):
    L=[p for p in ap.rglob('*') if p.is_file() and p.name not in('.DS_Store','借素材.txt','快捷方式.txt')]
    for p in L:
        with p.open('rb') as f:put(f,ROOT/p.relative_to(ap))
    K=(ap/'借素材.txt').read_text(encoding='utf-8').splitlines()
    for n in K:
        with ((food/n).open('rb') if (food/n).is_file() else pick(n)) as f:put(f,ROOT/n)
    for l in (ap/'快捷方式.txt').read_text(encoding='utf-8').splitlines():
        n,to=l.split('\t');q=ROOT/n;q.parent.mkdir(parents=True,exist_ok=True);q.unlink(missing_ok=True);q.symlink_to(to)
    print('编 Mac、iPhone 用的',len(L),'个，另从资源包和素材里取',len(K),'个')
where=next((d for d in(*A,ROOT/'最终资源包',ROOT) if d.is_dir() and any(True for n in(两包.美,两包.游) for _ in d.glob(n+'*'))),None)
if where:
    T=ROOT/'.合.noindex';shutil.rmtree(T,ignore_errors=True)
    try:
        if 两包.join(where,T):sys.exit('没合全，仓库里什么都没动')
        lay([p.relative_to(T).as_posix() for d in('编译','素材') for p in sorted((T/d).rglob('*')) if p.is_file()],lambda n:(T/n).open('rb'),'编译用的')
        if MAC and (T/'苹果').is_dir():apple(T/'苹果',lambda n:(T/'资源包'/n).open('rb'))
        for q in T.glob('*.hailu'):os.replace(q,ROOT/q.name);print(q.name,'放在仓库根目录：装好游戏以后导入它')
    finally:shutil.rmtree(T,ignore_errors=True)
    sys.exit()
def find(tail,what):
    L=[p for p in A if p.name.endswith(tail)] or sorted(ROOT.glob('*'+tail))
    if len(L)>1:sys.exit(f'{what}有 {len(L)} 份，把要用的那份写在后面：'+'、'.join(p.name for p in L))
    return L[0] if L else None
bag=find('.zip','零件');res=find('.hailu','资源包')
if not bag:sys.exit(f'没找到资源包：把“{两包.游}”和“{两包.美}”（分了卷的，几卷都要）放到 {ROOT}，或者把放它们的夹子写在后面')
with zipfile.ZipFile(bag) as z:
    L=[i.filename for i in z.infolist() if not i.is_dir()]
    if '素材/res.txt' not in L or not all(n.startswith(('编译/','素材/')) for n in L):sys.exit(f'{bag.name} 不是编译用零件')
    lay(L,z.open,'零件')
_,_,v,want=(food/'res.txt').read_text(encoding='utf-8').split('\n')[0].split('\t')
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
    if MAC and (ROOT/'苹果').is_dir():apple(ROOT/'苹果',z.open)
