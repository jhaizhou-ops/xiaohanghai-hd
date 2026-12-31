#!/usr/bin/env python3
"""画面编成安卓程序。gpu.py 编 [文件名…]。源码是 main/ 里原来的，替身和 Windows 版同一份（port/gpu），这里只有安卓自己的那一层"""
import os,re,subprocess as sp,sys
from pathlib import Path
from importlib.util import spec_from_file_location as sf,module_from_spec as mf
HERE=Path(__file__).resolve().parent;q=sf('a_core',HERE/'core.py');C=mf(q);q.loader.exec_module(C)
PORT=C.PORT;MAIN=C.MAIN;G=PORT/'gpu';OUT=C.GEN/'gpu'
OBJCH=C.GEN/'lib/include'
F=[*C.T,C.NEAR,'-O2','-g1','-fPIC','-fsigned-char','-DPORT_GPU=1','-DPORT_OBJC=1','-D_FILE_OFFSET_BITS=64','-w','-fno-strict-aliasing','-ffp-contract=on','-ferror-limit=0','-I',str(G/'inc'),*C.inc(),'-I',str(C.LZ),'-isystem',str(OBJCH),'-include',str(HERE/'unix.h')]
OBJC=['-fobjc-runtime=gnustep-2.0','-fobjc-arc','-fblocks','-fno-c++-static-destructors','-std=c++20'];SAIL=['-DVOYAGE97=1','-iquote','coasts/sailing/source','-iquote','.','-iquote','ui/logbook','-iquote','coasts/sailing/build']
KIN=['pages','sealink','pen','town','easel','crest','paint','table','sound','shelf','room','front','input']      # 规则内核那边的 .m：城镇、页面、标题、赌场、纹章、起内核（port/gpu/game.py 同一份名单）
GAME=['-DPORT_GAME=1','-DPACK_IDLE=4','-include',str(HERE/'phone.h'),'-include',str(G/'game.h'),'-I',str(G),'-I',str(HERE)]      # PACK_IDLE：闲着的解码器留几路。iPhone 开一路硬解贵，留 24；这边是软解，开一路几乎不花钱，留多了一路白占两兆
CG=PORT/'dl/cg';HB=CG/'harfbuzz-15.2.0/src';AVIF=CG/'libavif-1.4.2';CGI=['-I',str(CG/'skia'),'-I',str(HB),'-I',str(AVIF/'include')];FFI=['-I',str(C.LIBS/'ff/include')]
WRAP='open close read pread lseek fopen stat lstat fstat fstatat access opendir readdir closedir dirfd realpath mmap'.split()      # 素材在包里读（pack.cpp）。片子、声音走 port/gpu/av_in.h，它用的就是这几个口子，别再单给 ffmpeg 接一层：叠两层，收的时候会放两回
def touch():
    """main/app/ios/view.m 的手势那半截（单指、捏合、舵轮旁第二根手指）原样用，后半换成安卓自己的"""
    t=(MAIN/'app/ios/view.m').read_text();i=t.index('// 外接键盘：HID 编号');return C.write(OUT/'touch.m',t[:i].replace('#import "../view.h"','#import "app/view.h"').replace('#include "../link.h"','#include "app/link.h"').replace('#include "../input.h"','#include "app/input.h"')+(HERE/'stage_tail.m').read_text())
def jobs():
    V=C.OV.flags();M=[*F,*GAME,*OBJC];N=[x for x in M if x!='-std=c++20'];J=[(str(HERE/'first.m'),N),(str(G/'root.cpp'),[*F,'-fobjc-runtime=gnustep-2.0','-I',str(G)])]+[(str(MAIN/f'{n}.mm'),[*M,*V,*SAIL]) for n in('sea_make','sea_step','sea_draw','sea_shapes','sea_battle','sea_voyage','sea_slip')]
    J+=[(str(MAIN/f'forge/{n}'),[*M,*V,*SAIL],'forge_'+n.split('.')[0]) for n in('plan.cpp','build.cpp','clay.cpp','own.cpp','paint.mm','share.mm','stage.mm','bench.mm')]      # 玩家捏的船
    J+=[(str(MAIN/'coasts/sailing/source/instruments.m'),[*N,'-DlbLock=sv_lbLock','-Dlb_tidy=sv_lb_tidy','-I','ui/logbook','-I','coasts/sailing/source','-iquote','.'])]+[(str(MAIN/f'melee/{n}.mm'),[*M,*V],'melee_'+n) for n in('melee','bout','foley','spell','show','spar','board','ear','brawl','street','scene')]
    for cc,s,a in C.host.plan():
        n=Path(s).stem
        if s.endswith('.m') and n in KIN and '..' in s:p=(C.host.HOST/s).resolve();J.append((str(p),[*N,*V,*[x if not x.startswith('-I') else '-I'+str((C.host.HOST/x[2:]).resolve()) for x in a if x!='-fobjc-arc' and not x.startswith('-mcpu')],'-w','-fwrapv','-iquote',str(p.parent),'-I',str(PORT/'rt')],'m_'+n))
    J+=[(str(G/f'{n}.mm'),[*M,'-DVK_NO_PROTOTYPES','-DKIT_SELF','-I',str(PORT/'dl/astc/astc-encoder-5.1.0/Source')]) for n in('fnd','kit','mtl','odds','ui','remote')]+[(str(HERE/'uikit.mm'),[*M,'-DKIT_SELF']),(str(HERE/'main_and.mm'),[*M,'-DKIT_SELF','-I','.','-iquote',str(G)]),(str(touch()),[*N,'-I','.'])]
    J+=[(str(G/f'{n}.mm'),[*M,*CGI]) for n in('cg','cg_image','cg_text')]+[(str(G/'cg_rc.cpp'),[*F,'-I',str(CG/'skia')]),(str(G/'av_out.cpp'),[*F,'-std=c++20']),(str(G/'av.mm'),[*M,*FFI]),(str(G/'av_vid.mm'),[*M,*FFI]),*[(str(HERE/f'{n}.cpp'),[*F,'-std=c++20']) for n in('pack','bring')]]
    return J
def dice():
    """只用来走查的那份：海战开打几秒就单挑或群战（RAM_MELEE=0、1）。换哪几句照 main/pack/ram/ram.py 的 variant()，不另记一份。DICE=1 apk.py 包 用它"""
    import json
    D=OUT/'dice';src=(MAIN/'pack/ram/ram.py').read_text();a=src.index("G='getenv");w={};exec(src[a:src.index('    roots=[]',a)].strip(),w);C.OV.flags();y=json.loads(C.OV.Y.read_text())
    for n,R in w['swap'].items():
        t=(MAIN/n).read_text()
        for p,q in R:assert t.count(p)==1,(n,p);t=t.replace(p,q)
        y['roots'].append({'type':'file','name':str((MAIN/n).resolve()),'external-contents':str(C.write(D/n,t))})
    Y=C.write(D/'over.yaml',json.dumps(y));J=[(s,[str(Y) if x==str(C.OV.Y) else x for x in A],*r) for s,A,*r in jobs() if Path(s).stem.startswith('sea_')];return link({o.name:o for o in C.build(J,D,MAIN,str(Y))},D/'libvoyage.so')
def link(own={},so=OUT/'libvoyage.so'):
    """整个游戏链成 libvoyage.so"""
    libs_=C.load("a_libs",HERE/"libs.py");L=C.LIBS;core=C.compile(True);objs=[own.get(o.name,o) for o in C.build(jobs(),OUT,MAIN,str(C.OV.Y))+core];rsp=OUT/'link.rsp';rsp.write_text('\n'.join(f'"{C.slash(o)}"' for o in objs))
    r=sp.run([C.CXX,*C.T,'-shared','@'+str(rsp),*[str(L/f'lib{n}.a') for n in('objc','harfbuzz','avif','dav1d')],*map(str,libs_.skia()),*[str(L/f'ff/lib/lib{n}.so') for n in('avformat','avcodec','avutil')],*[f'-Wl,--wrap={n}' for n in WRAP],'-static-libstdc++','-Wl,-z,max-page-size=16384','-Wl,--gc-sections','-Wl,-z,nostart-stop-gc','-Wl,-Bsymbolic',f'-Wl,--version-script={C.write(OUT/"names.map","{global: Java_*; local: *;};")}','-Wl,--allow-multiple-definition','-Wl,--error-limit=0','-Wl,--no-undefined','-Wl,-soname,libvoyage.so','-lz','-llog','-landroid','-lvulkan','-laaudio','-ldl','-lm','-o',str(so)],capture_output=True,text=True)
    if r.returncode:
        miss=sorted(set(re.findall(r'undefined symbol: (.*)',r.stderr)));print(f'缺 {len(miss)} 个：','；'.join(miss)[:5000]);print('\n'.join([l for l in r.stderr.splitlines() if 'error' in l and 'undefined symbol' not in l][:20]));sys.exit(1)
    print(so,f'{so.stat().st_size/1e6:.0f} MB');return so
if __name__=='__main__':
    if sys.argv[1]=='链':link();sys.exit()
    want=sys.argv[2:];y=str(C.OV.Y);C.OV.flags();C.build([j for j in jobs() if not want or (j[2] if len(j)>2 else Path(j[0]).stem) in want],OUT,MAIN,y)
