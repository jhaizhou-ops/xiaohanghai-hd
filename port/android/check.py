#!/usr/bin/env python3
"""规则内核对账：Mac 原生跑两遍（看尺子自己稳不稳）、安卓上跑一遍，每一步写出来的世界、货价、存档逐字节比。
不在 Mac 上时，和编译用零件带来的标准答案（port/gen/run/n1-几、n2-几，也是 Mac 原生跑的）比。
check.py [主角…｜全] [--弄坏：安卓那头故意多掷一次骰子，尺子要报]。剧本是 port/check/world.c，三头同一份。约半分钟；头一次要先推五百多 MB 数据"""
import io,os,subprocess as sp,sys,tarfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from importlib.util import spec_from_file_location as sf,module_from_spec as mf
HERE=Path(__file__).resolve().parent;q=sf('a_core',HERE/'core.py');C=mf(q);q.loader.exec_module(C);PORT=C.PORT;host=C.host;sys.path[:0]=[str(PORT/'check'),str(PORT)]
import go,month
def native():
    """Mac 那头：现成的内核目标文件加剧本，不编 x86"""
    N=PORT/'gen/native';N.mkdir(parents=True,exist_ok=True);H=host.HOST;MAIN=host.MAIN;e=N/'voyage';src=N/'world.c';t=(PORT/'check/world.c').read_text();t=C.OV.special('world.c',t);C.write(src,t)
    dep=[src,PORT/'check/voyage.m',*(MAIN/'ui/logbook').glob('*.[hc]'),*(MAIN/'play').rglob('*.h'),MAIN/'bin/melee.o',MAIN/'kernel/host/town.o']
    if e.exists() and all(p.stat().st_mtime<=e.stat().st_mtime for p in dep if p.exists()):return
    pl=next(x for x in host.plan() if x[1].endswith('bridge.c'));inc=[f'-I{H}',f'-I{MAIN}/ui/logbook',f'-I{MAIN}/towns/host',f'-I{H}/../gfx/nvn','-I',str(PORT/'rt')]
    sp.run(['clang','-mmacosx-version-min=14.0',*pl[2],'-I',str(PORT/'rt'),'-w','-c',str(src),'-o',str(N/'world.o')],cwd=H,check=True);sp.run(['clang','-O2',*inc,'-fobjc-arc','-w','-c',str(PORT/'check/voyage.m'),'-o',str(N/'voyage.o')],check=True)
    o=sorted(x for x in (H/'gen/obj').rglob('*.o') if x.name!='bridge.c.o');sp.run(['clang++','-mmacosx-version-min=14.0','-w',*map(str,[*o,N/'world.o',MAIN/'bin/melee.o',N/'voyage.o']),*host.FW,'-o',str(e)],check=True)
DEV='/data/local/tmp/uw';ADB=[C.tools.ADB,'-s',os.environ.get('EMU','emulator-5580')]
def sh(c):return sp.run([*ADB,'shell',c],capture_output=True,text=True,errors='replace').stdout
def crate():
    """原版数据包，和盖住它的小箱子。自己的工作区里是现成的；铺零件铺出来的，从旁边那份资源包里取一回"""
    if (p:=C.MAIN/'romfs.pack').exists():return p.resolve(),[]
    import zipfile,shutil
    L=sorted(PORT.parent.glob('*.hailu'));L or sys.exit(f'缺资源包：把 .hailu 放到 {PORT.parent}');p=C.GEN/'romfs.pack'
    with zipfile.ZipFile(L[-1]) as z:
        i=z.getinfo('main/romfs.pack')
        if not p.exists() or p.stat().st_size!=i.file_size or p.stat().st_mtime<L[-1].stat().st_mtime:
            with z.open(i) as f,p.open('wb') as o:shutil.copyfileobj(f,o,1<<20)
    a=PORT.parent/'素材/main/romfs.app.pack';return p,[a] if a.exists() else []
def send():
    """程序、原版模块、原版数据、挂钩的表、起始档。没变的不再推"""
    B=C.MAIN/'towns/host';M,more=crate();sh(f'mkdir -p {DEV}/data/baked {DEV}/data/save');go_=lambda to,L:sp.run([*ADB,'push','-q','--sync',*map(str,L),to],check=True)
    go_(f'{DEV}/',[C.OUT/'voyage',*sorted((C.GEN/'image').glob('*.so'))]);sh(f'rm -f {DEV}/data/romfs.app.pack');go_(f'{DEV}/data/',[M,*more]);go_(f'{DEV}/data/baked/',[p.resolve() for p in sorted((B/'baked').glob('*')) if p.suffix!='.bin']);go_(f'{DEV}/data/save/',sorted(p for p in (B/'run/save').glob('*') if p.is_file()));sh(f'chmod 755 {DEV}/voyage')
def play(h,slip):
    """在设备上无画面跑一遍剧本，写出来的东西抄回 gen/android/play/h几"""
    t=f'h{h}';d=C.GEN/f'play/{t}';import shutil;shutil.rmtree(d,ignore_errors=True);d.mkdir(parents=True)
    e=f'SCRIPT_LOAD=1 SCRIPT_HERO={h} SCRIPT_DAYS=30 SECS={os.environ.get("SECS","50")} UW_LIB={DEV} LD_LIBRARY_PATH={DEV} TMPDIR={DEV}/{t}/tmp HOME={DEV}/{t} SILENT=1'+(' SCRIPT_SLIP=1' if slip else '')
    r=sh(f'cd {DEV} && rm -rf {t} && mkdir -p {t}/out {t}/tmp && cp -r data/save {t}/save && {e} ./voyage data {t}/save {t}/out >{t}/log 2>&1; echo 退出 $?')
    with tarfile.open(fileobj=io.BytesIO(sp.run([*ADB,'exec-out',f'cd {DEV}/{t} && tar cf - out log'],capture_output=True).stdout)) as z:z.extractall(d,filter='data')
    return d,r
def main(heroes,slip):
    MAC=C.tools.MAC and not (PORT.parent/'素材').is_dir()      # 铺零件铺出来的，标准答案零件里带着，不现编 Mac 那份
    if MAC:native()
    C.link();send()
    def one(h):
        P=[month.one('native',f'n{k}-{h}',h,30) for k in(1,2)] if MAC else [];d,r=play(h,slip);[p.wait() for p in P]
        if not any('剧本做完' in l for l in (d/'log').read_text(errors='replace').splitlines()):print(f'主角 {h} 安卓没做完',r[-200:]);return 1
        A,B=[go.RUN/f'n{k}-{h}/out' for k in(1,2)]
        if not A.is_dir():sys.exit(f'没有主角 {h} 的标准答案 {A}，零件没铺全')
        return month.compare(A,B if B.is_dir() else A,d/'out',h,len(heroes)>1)
    with ThreadPoolExecutor(4) as p:R=list(p.map(one,heroes))
    print(f'{len(R)} 位主角：期望{"报出不同" if slip else "不同 0 份"} → 真结果 {sum(R)} 份不同');return sum(R)==0 if slip else sum(R)
if __name__=='__main__':
    a=[x for x in sys.argv[1:] if x[0]!='-'];sys.exit(bool(main(range(7) if '全' in a else [int(x) for x in a] or [0],'--弄坏' in sys.argv)))
