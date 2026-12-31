from base import *
import tempfile,time,shutil
from validate import inspect,typology,require
def new(k):
    item=sites().get(k)
    require(item is not None and k!='P11','选择未制作的游戏编号')
    d=SRC/k;d.mkdir(exist_ok=False)
    p=dict(id=k,name=item['name'],phase='待考证灰盒',epoch=1700,seed=int(k[1:])+1700,
           focus='未核实',view='待选定方向',geo=dict(lat=float(item['lat']),lon=float(item['lon']),heading=0,anchorZ=160,metresX=6,metresZ=6,distanceStretch=1,vertical=.17),
           camera={'CHART_X':112,'CHART_Z':62},shore=[[-700,164],[0,160],[700,169]],quayHeight=1.81,ground=[.31,.37,.24],
           typology=dict(ordinaryMaxStoreys=1,landmarkExceptions=[],basis='待核，仅作占位'),landmarks=[],
           berths=[[-74,11,5,0],[74,11,6,.21]],stairs=[-46,57],piers=[[-24,7,3],[29,8,3]],
           shots=[[112,14.25,1,'入口'],[20,14.25,1,'中段'],[-65,14.25,1,'尾段'],[54,17.55,1,'夕阳'],[-5,18.27,1,'初夜'],[59,14.25,3,'风暴'],[112,13.3,1,'连续变光']])
    write(d/'port.json',p)
    shutil.copyfile(KIT/'starter.py.in',d/'scene.py')
    (d/'证据.md').write_text(f"# {k} {p['name']} · 待核\n\n{item['reference']} · {item['status']} · {item['note']}\n\n## 年代与史料\n\n## 旧岸线和航路\n\n## 普通建筑、开间、进数、层数、屋顶等级\n\n## 地标、船型、人物与货物\n\n## 禁用的后世形制与待核假设\n")
    print('已建灰盒',d)
def stamp(k):
    files=[p for p in (SRC/k).rglob('*') if p.suffix in ('.py','.json')]+[KIT/f for f in ('geo.py','bake.py','furniture.py','base.py')]+[ROOT/'P11.lock.json']
    return {str(f.relative_to(ROOT)):digest(f) for f in files}
def bake(k,force=False):
    start=time.monotonic()
    p=project(k);q=QA/k;q.mkdir(parents=True,exist_ok=True)
    home=runtime(k);dest=home/'port'
    if k=='P11':raise ValueError('P11 只读')
    sig=stamp(k)
    require(len(p['shots'])==7 and p['epoch']>0 and 1<=len(p['berths'])<=24,'城市配置不完整')
    if not force and (home/'stamp.json').exists():
        prev=read(home/'stamp.json')
        if prev['input']==sig and dest.is_dir() and prev['assets']==hashes(dest):
            print('资源未变，复用已检查的构建',k)
            return dest
    with tempfile.TemporaryDirectory(dir=home) as tmp:
        stage=Path(tmp)
        with (q/'build.log').open('w') as f:
            done=sp.run(PYTHON+[KIT/'bake.py',k,stage],cwd=ROOT,stdout=f,stderr=sp.STDOUT)
        if done.returncode:raise SystemExit((q/'build.log').read_text()[-1600:])
        size=inspect(stage)
        counts=typology(stage,p)
        assets=hashes(stage)
        for linkfile in stage.iterdir():
            if linkfile.is_symlink():assets[linkfile.name]=digest(linkfile.resolve())
        # Preserve last successful output on validation failure.
        old=home/'previous'
        if old.exists():shutil.rmtree(old)
        if dest.exists():dest.rename(old)
        try:stage.rename(dest)
        except BaseException:
            if old.exists():old.rename(dest)
            raise
        write(home/'stamp.json',dict(input=sig,assets=assets,bytes=size,heights=counts,seconds=round(time.monotonic()-start,3)))
    print('built',k,read(home/'stamp.json')['seconds'],'s')
    return dest
