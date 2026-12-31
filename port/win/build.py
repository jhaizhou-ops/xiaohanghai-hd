#!/usr/bin/env python3
"""在 Mac 上交叉编出 Windows 程序，送到真机上跑。工具链是 port/dl/mingw 下的 llvm-mingw（下载地址见 README 一行：github.com/mstorsjo/llvm-mingw，ucrt-macos）。
port/dl 用完就删，要用时重下两样：llvm-mingw 的 20261215 版（文件名 llvm-mingw-20261215-ucrt-macos-universal，解到 port/dl/mingw/）；
github.com/lzfse/lzfse 的 lzfse-1.0（解到 port/dl/lzfse/）。port/gen 是产物，跑 port/run.py 会从头生成。"""
import base64,os,subprocess as sp,sys
from pathlib import Path
PORT=Path(__file__).resolve().parents[1];ROOT=PORT.parent;GEN=PORT/'gen';W=GEN/'w';W.mkdir(parents=True,exist_ok=True);sys.path[:0]=[str(PORT)]
import build,machine
BIN=next((PORT/'dl/mingw').glob('llvm-mingw-*'))/'bin';CC=str(BIN/'x86_64-w64-mingw32-clang');CXX=CC+'++';HOST=machine.name('WINHOST');FAR='uw4-port'      # 真机上只动用户目录下这一个文件夹
F=['-march=x86-64-v2','-D_WIN32_WINNT=0x0A00','-I',str(PORT/'win'),'-isystem',str(PORT/'win/inc'),'-I',str(PORT/'rt'),'-include',str(PORT/'win/unix.h')]
X=[x for x in build.XF if x!='-fno-asynchronous-unwind-tables']      # Windows 的异常要靠展开表，留着
def lib():
    build.lib();o=W/'o';C=sorted((GEN/'c').glob('*.c'))+sorted(GEN.glob('tab_*.c'))+[PORT/'rt/port.c',PORT/'rt/math.c',PORT/'rt/entry.S',PORT/'win/posix.c',PORT/'win/abi.c'];H=[PORT/'rt/port.h',PORT/'rt/table.h',PORT/'rt/run.h',PORT/'win/unix.h',PORT/'win/abi.h']
    jobs=[(o/(c.name+'.o'),[c]+(H[:1] if 'gen/c' in str(c) else H),[CC,*(['-march=x86-64-v2','-I',str(PORT/'rt')] if 'gen/c' in str(c) or c.suffix=='.S' else [*F,'-DPORT_WIN_POSIX']),*X,'-c',str(c),'-o',str(o/(c.name+'.o'))]) for c in C]
    a=W/'xl.a';n=build.run(jobs)
    if n or not a.exists():
        a.unlink(missing_ok=True);r=W/'objs.rsp';r.write_text('\n'.join('"%s"'%str(j[0]) for j in jobs));sp.run([str(BIN/'llvm-ar'),'rcs',str(a),'@'+str(r)],check=True)
    return a
def exe(name,srcs,*more,cxx=False):
    e=W/f'{name}.exe';r=sp.run([CXX if cxx else CC,*F,'-O2','-w','-fno-strict-aliasing','-fwrapv','-ffp-contract=off','-I',str(PORT/'check'),*map(str,srcs),str(lib()),*more,'-lpthread','-static','-Wl,--stack,67108864','-Wl,--no-insert-timestamp','-o',str(e)],capture_output=True,text=True)
    if r.returncode:sys.exit('没编过 '+'\n'.join([l for l in r.stderr.splitlines() if 'error' in l or 'undefined' in l][:14]))
    return e
def ps(text,timeout=300):
    """真机上跑一段 PowerShell，返回标准输出（字节）"""
    t='$ProgressPreference="SilentlyContinue";[Console]::OutputEncoding=[Text.Encoding]::UTF8;Set-Location $env:USERPROFILE\\'+FAR+';'+text
    r=sp.run(['ssh','-o','BatchMode=yes','-o','LogLevel=ERROR',HOST,'powershell -NoProfile -EncodedCommand '+base64.b64encode(t.encode('utf-16le')).decode()],stdout=sp.PIPE,stderr=sp.DEVNULL,timeout=timeout);return r.returncode,r.stdout
def mkdir():sp.run(['ssh','-o','BatchMode=yes','-o','LogLevel=ERROR',HOST,f'if not exist {FAR} mkdir {FAR}'],check=True)
def put(*files,to=''):sp.run(['scp','-q','-C','-o','BatchMode=yes','-o','LogLevel=ERROR',*map(str,files),f'{HOST}:{FAR}/{to}'],check=True)
def get(*names,to):sp.run(['scp','-q','-C','-r','-o','BatchMode=yes','-o','LogLevel=ERROR',*[f'{HOST}:{FAR}/{n}' for n in names],str(to)],check=True)
if __name__=='__main__':print(lib(),f'{lib().stat().st_size/1e6:.0f} MB')
