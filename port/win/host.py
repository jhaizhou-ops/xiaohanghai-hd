#!/usr/bin/env python3
"""宿主层（规则内核外面那一圈）编成 Windows 程序，无画面。清单、剧本都和 port/host.py 同一份；源码经 over.py 改写成副本再编，main/ 里一个字不动。"""
import os,re,subprocess as sp,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from importlib.util import spec_from_file_location as sf,module_from_spec as mf
HERE=Path(__file__).resolve().parent;PORT=HERE.parent;sys.path[:0]=[str(PORT)]
import build,host
def load(n):q=sf('win_'+n,HERE/f'{n}.py');m=mf(q);q.loader.exec_module(m);return m
W=load('build');OV=load('over');OUT=W.W/'host';LZ=PORT/'dl/lzfse/lzfse-lzfse-1.0/src'
LEFT=re.compile(r'(hle_album|hle_movie|hle_movie_av1|hle_movie_avc|hle_movie_vpx|hle_codec_video)\.c$|bridge\.c$')
G=['-D_FILE_OFFSET_BITS=64','-mno-ms-bitfields','-fblocks','-fwrapv','-fno-strict-aliasing','-ffp-contract=off','-w','-O2','-Wno-error=incompatible-function-pointer-types']
def main(name='voyage'):
    F=[*W.F,'-include',str(PORT/'rt/pre.h'),*OV.flags(),*G];over=Path(OV.D);jobs=[];P=host.plan();H=host.HOST
    hdr=max(f.stat().st_mtime for f in [*HERE.rglob('*.h'),*over.rglob('*.h'),PORT/'rt/doors.h',PORT/'rt/pre.h',PORT/'rt/call.h',PORT/'rt/run.h'])
    pl=next(x[2] for x in P if x[1].endswith('bridge.c'));inc=[f'-I{H}',f'-I{host.MAIN}/ui/logbook',f'-I{host.MAIN}/towns/host',f'-I{H}/../gfx/nvn']
    L=[(s,a) for cc,s,a in P if s.endswith('.c') and not LEFT.search(s)]+[(str(PORT/'check/world.c'),pl),('../../ui/logbook/sealink.m',['-x','c',*pl]),(str(HERE/'front.c'),pl),(str(HERE/'easel.c'),[*pl,*inc]),(str(PORT/'rt/host_x86.c'),pl),(str(HERE/'apple.c'),['-DPORT_WIN_POSIX']),(str(HERE/'left.c'),[*pl,*inc])]+[(str(LZ/x),[]) for x in('lzfse_decode.c','lzfse_decode_base.c','lzfse_encode.c','lzfse_encode_base.c','lzfse_fse.c','lzvn_decode_base.c','lzvn_encode_base.c')]
    for s,a in L:
        src=(H/s).resolve();o=OUT/(re.sub(r'[^\w.]','_',s.split('/')[-1])+'.o');v=over/os.path.relpath(src,PORT.parent);t=max(hdr if not s.endswith('.S') else 0,src.stat().st_mtime,v.stat().st_mtime if v.exists() else 0)
        base=[*W.F,*G] if str(LZ) in s or s.endswith('apple.c') else [] if s.endswith('.S') else F;jobs.append((o,t,s,[W.CC,*base,*[x for x in a if x!='-fobjc-arc'],*(inc if base is F else []),'-c',str(H/s),'-o',str(o)]))
    OUT.mkdir(parents=True,exist_ok=True)
    def go(j):
        o,t,s,c=j
        if o.exists() and o.stat().st_mtime>=t:return 0
        r=sp.run(c,cwd=H,capture_output=True,text=True);
        if r.returncode:o.unlink(missing_ok=True);return s,r.stderr
        return 1
    with ThreadPoolExecutor(os.cpu_count()) as pool:R=list(pool.map(go,jobs))
    bad=[r for r in R if isinstance(r,tuple)];print(f'宿主 {len(jobs)} 个文件，编了 {R.count(1)} 个，没过 {len(bad)} 个')
    for s,e in bad:print('==',s,'\n   '+'\n   '.join([l[-240:] for l in e.splitlines() if 'error' in l][:8]))
    if bad:sys.exit(1)
    e=W.W/f'{name}.exe';objs=[str(j[0]) for j in jobs];lib=str(W.lib())
    def link():
        rsp=W.W/'host.rsp';rsp.write_text('\n'.join(f'"{x}"' for x in objs));return sp.run([W.CC,'@'+str(rsp),lib,'-lpthread','-lsynchronization','-lwinmm','-static','-Wl,--stack,67108864','-Wl,--no-insert-timestamp','-Wl,--error-limit=0','-Wl,--allow-multiple-definition','-o',str(e)],capture_output=True,text=True)
    r=link();dup=sorted(set(re.findall(r'duplicate symbol: (?!\.weak)(\S+)',r.stderr)))      # 头文件里的弱定义每个目标文件一份，留头一份；别的重名要报
    if dup:print('重名：',*dup)
    if r.returncode:                                        # 缺的统一生成一份：走到就报名字停住
        miss=sorted(set(re.findall(r'undefined symbol: (\S+)',r.stderr)));other=[l for l in r.stderr.splitlines() if 'error' in l and 'undefined symbol' not in l]
        print(f'缺 {len(miss)} 个：',' '.join(miss));print('\n'.join(other[:20]));return miss
    print(e,f'{e.stat().st_size/1e6:.0f} MB');return []
if __name__=='__main__':main()
