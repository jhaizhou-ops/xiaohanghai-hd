from pathlib import Path
import csv,os,json,sys,hashlib,subprocess as sp
ROOT=Path(__file__).resolve().parents[1]
REF=ROOT/'reference'
SRC=ROOT/'cities'
OUT=ROOT/'build'
QA=ROOT/'review'
KIT=ROOT/'kit'
PYTHON=[sys.executable,'-B']
def read(f):return json.loads(f.read_text())
def write(f,a):
    f.parent.mkdir(exist_ok=True,parents=True)
    f.write_text(json.dumps(a,ensure_ascii=False,indent=2)+'\n')
def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
def hashes(root):
    return {str(p.relative_to(root)):digest(p) for p in sorted(root.rglob('*')) if p.is_file() and not p.name.startswith('.') and '__pycache__' not in p.parts}
def check():
    exp=read(ROOT/'P11.lock.json')
    actual=hashes(REF)
    if exp!=actual:
        raise SystemExit('基准不一致 '+str([k for k in set(exp)|set(actual) if exp.get(k)!=actual.get(k)]))
    print('P11 基准完整',len(exp),'files')
def sites():
    def rows(name):
        with (REF/'atlas'/name).open() as f:return list(csv.DictReader(f))
    index={s['id']:s for s in rows('sites.csv')}
    game=rows('game.csv')
    assert len(game)==len(index)
    for r in game:
        p=index[r['table_row']]
        assert (p['name'],p['x'],p['y'])==(r['game_name'],r['game_x'],r['game_y'])
    return index
def project(k):
    if k not in sites():raise SystemExit('港口编号不在游戏表中')
    p=read(SRC/k/'port.json')
    assert (k,p['name'])==(p['id'],sites()[k]['name'])
    return p
def link(p,target):
    if p.is_symlink() and p.resolve()==target.resolve():return
    if p.is_symlink():p.unlink()
    p.symlink_to(os.path.relpath(target,p.parent))
def engine():
    """Use the locked engine and Metal library. Adapt ONLY file routing and
    vessel count. Build the Objective-C++ driver once for all ports."""
    d=OUT/'engine';d.mkdir(exist_ok=True,parents=True)
    (d/'shore').mkdir(exist_ok=True)
    for f in ('ocean.mm','shore/chart.inc','shore/citizens.inc'):
        s=(REF/f).read_text().replace('@"lisboa/"','@"port/"').replace('getenv("LISBOA")','getenv("PORT_SCENE")')
        s=s.replace('riverSeats.length!=24*16','!riverSeats.length || riverSeats.length%16 || riverSeats.length>24*16')
        s=s.replace('远洋 XXIII · 沿岸航行','港口试航 · 整船视角')
        p=d/f
        if not p.exists() or p.read_text()!=s:p.write_text(s)
    dst=d/'bin';dst.mkdir(exist_ok=True)
    link(dst/'ocean.metallib',REF/'bin/ocean.metallib')
    if not (dst/'ocean').exists() or max((d/f).stat().st_mtime_ns for f in ['ocean.mm','shore/chart.inc','shore/citizens.inc'])>(dst/'ocean').stat().st_mtime_ns:
        args=['clang++','-std=c++17','-O3','-fobjc-arc','-I',str(REF)]
        for lib in ['Foundation','Metal','AppKit','MetalKit','QuartzCore']:args+=['-framework',lib]
        sp.run(args+['ocean.mm','-o','bin/ocean.tmp'],cwd=d,check=True)
        (dst/'ocean.tmp').replace(dst/'ocean')
    return d
def runtime(k):
    d=OUT/k;d.mkdir(exist_ok=True,parents=True)
    if k=='P11':
        renderer=engine()
    else:
        from fast import build
        renderer=build()
    link(d/'bin',renderer/'bin')
    for name in ('model','shore'):link(d/name,REF/name)
    link(d/'atlas',ROOT/'atlas' if (ROOT/'atlas/index.html').exists() else REF/'atlas')
    if k=='P11':link(d/'port',REF/'lisboa')
    return d
def env(p,**opts):
    base={k:os.environ[k] for k in ['HOME','LANG','PATH','TMPDIR','LC_ALL','USER','LOGNAME','SHELL','TERM','__CF_USER_TEXT_ENCODING'] if k in os.environ}
    c=dict(PORT_SCENE=1,LISBOA=1,OCEAN_CAPE=1,SHOT=3,INSIGNIA=1,SEA=1,HOUR=14.25,DAY_CYCLE=0,YAW=3.16,WIND=2.24,THROTTLE=.64,CHART_X=112,CHART_Z=62)
    c.update(p.get('camera',{}));c.update(opts)
    return {**base,**{k:str(v) for k,v in c.items()}}
