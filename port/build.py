#!/usr/bin/env python3
"""翻译并编成 x86-64。build.py [-B 从头来]。产物在 port/gen：xl.a 是译文加运行时。译文没变的文件不重编。"""
import hashlib,os,subprocess as sp,sys,time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
PORT=Path(__file__).resolve().parent;ROOT=PORT.parent;GEN=PORT/'gen';PY=str(ROOT/'.venv/bin/python')
OPT=['-arch','x86_64','-march=x86-64-v2','-mmacosx-version-min=14.0']      # v2：2009 年以后的 Intel、2011 年以后的 AMD 都行
XF=['-O2','-w','-fwrapv','-fno-strict-aliasing','-ffp-contract=off','-fno-math-errno','-fno-stack-protector','-fomit-frame-pointer','-fno-exceptions','-fno-asynchronous-unwind-tables','-I',str(PORT/'rt')]
def run(jobs,fresh=None):
    """jobs：[(目标, 依赖们, 命令)]，过时的才跑"""
    def go(j):
        out,deps,cmd=j
        if out.exists() and all(d.stat().st_mtime<=out.stat().st_mtime for d in deps):return None
        out.parent.mkdir(parents=True,exist_ok=True);r=sp.run(cmd,capture_output=True,text=True);return (out,r.stderr) if r.returncode else 1
    with ThreadPoolExecutor(os.cpu_count()) as pool:R=list(pool.map(go,jobs))
    bad=[r for r in R if isinstance(r,tuple)]
    for o,e in bad[:6]:print('== 没编过',o,'\n'+'\n'.join([l for l in e.splitlines() if 'error' in l][:8]))
    if bad:sys.exit(f'{len(bad)} 个没编过')
    return sum(r==1 for r in R)
def arm():
    """同一份译文编成 ARM，只给 check/race.sh 拆账用"""
    lib();o=GEN/'arm';C=sorted((GEN/'c').glob('*.c'))+sorted(GEN.glob('tab_*.c'))+[PORT/'rt/port.c',PORT/'rt/math.c'];jobs=[(o/(c.name+'.o'),[c,PORT/'rt/port.h'],['clang',*XF,'-c',str(c),'-o',str(o/(c.name+'.o'))]) for c in C]
    a=GEN/'xl_arm.a'
    if run(jobs) or not a.exists():a.unlink(missing_ok=True);sp.run(['libtool','-static','-o',str(a),*[str(j[0]) for j in jobs]],check=True,capture_output=True)
def strict():
    """加严版：每次调用回来都查原程序是不是真从那里回来的（长跳转、手写汇编漏网的都会响）。产物 gen/xl_strict.a，慢一点，只查错用"""
    lib();o=GEN/'strict';C=sorted((GEN/'c').glob('*.c'))+sorted(GEN.glob('tab_*.c'))+[PORT/'rt/port.c',PORT/'rt/math.c',PORT/'rt/entry.S'];jobs=[(o/(c.name+'.o'),[c,PORT/'rt/port.h'],['clang',*OPT,*XF,'-DRETCHK','-c',str(c),'-o',str(o/(c.name+'.o'))]) for c in C]
    a=GEN/'xl_strict.a'
    if run(jobs) or not a.exists():a.unlink(missing_ok=True);sp.run(['libtool','-static','-o',str(a),*[str(j[0]) for j in jobs]],check=True,capture_output=True)
    return a
def lib():
    t=time.time();src=[PORT/'xlate/xlate.py',PORT/'xlate/insn.py'];mark=GEN/'report.txt';baked=ROOT/'main/towns/host/baked/main.patched.bin';note=GEN/'baked.sha256';now=hashlib.sha256(baked.read_bytes()).hexdigest()      # 照哪一份机器码翻的，记内容：拷来的可能时间旧、内容却不同
    if not mark.exists() or any(s.stat().st_mtime>mark.stat().st_mtime for s in src) or not note.exists() or note.read_text()!=now:sp.run([PY,'-B',str(src[0]),str(GEN)],check=True);note.write_text(now)
    t1=time.time();H=[PORT/'rt/port.h',PORT/'rt/table.h',PORT/'rt/run.h'];o=GEN/'o'
    C=sorted((GEN/'c').glob('*.c'))+sorted(GEN.glob('tab_*.c'))+[PORT/'rt/port.c',PORT/'rt/math.c',PORT/'rt/entry.S']
    jobs=[(o/(c.name+'.o'),[c]+H[:1 if 'gen/c' in str(c) else 3],['clang',*OPT,*XF,'-c',str(c),'-o',str(o/(c.name+'.o'))]) for c in C]
    n=run(jobs);a=GEN/'xl.a'
    if n or not a.exists():a.unlink(missing_ok=True);sp.run(['libtool','-static','-o',str(a),*[str(j[0]) for j in jobs]],check=True,capture_output=True)
    print(f'译 {t1-t:.0f} 秒，编 {n} 个文件 {time.time()-t1:.0f} 秒，{a.stat().st_size/1e6:.0f} MB');return a
if __name__=='__main__':
    if '-B' in sys.argv:
        import shutil;shutil.rmtree(GEN/'o',ignore_errors=True);shutil.rmtree(GEN/'c',ignore_errors=True);(GEN/'report.txt').unlink(missing_ok=True)
    arm() if '--arm' in sys.argv else lib()
