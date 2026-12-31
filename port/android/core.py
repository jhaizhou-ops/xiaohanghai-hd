#!/usr/bin/env python3
"""规则内核编成安卓程序。core.py 编 ｜ core.py 跑 [主角] [天数]：放到模拟器里跑一遍剧本（port/check/world.c），把每一步写的东西抄回来，和 Mac 原生的逐字节比。
原版代码：Mac、iPhone 用的那份补好的机器码（towns/host/baked），离线把“读苹果的线程寄存器”换成读安卓的，三段照原来的相对位置排成一个普通的 .so。"""
import os,re,shutil,struct,subprocess as sp,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from importlib.util import spec_from_file_location as sf,module_from_spec as mf
HERE=Path(__file__).resolve().parent;PORT=HERE.parent;ROOT=PORT.parent;MAIN=ROOT/'main';sys.path[:0]=[str(PORT),str(HERE)]
import tools
import host
from tools import CC,CXX,NDK,SDK,slash
def load(n,p):q=sf(n,p);m=mf(q);q.loader.exec_module(m);return m
OV=load('a_over',HERE/'over.py');GEN=PORT/'gen/android';LIBS=GEN/'lib';OUT=GEN/'core';API=33
T=[f'--target=aarch64-linux-android{API}',*tools.MORE]
BAKED=MAIN/'towns/host/baked';PG=0x4000
LZ=ROOT/'port/dl/lzfse/lzfse-lzfse-1.0/src'
SKIP=re.compile(r'bridge\.c$')
# char 照苹果按有符号算（安卓的 ARM 默认无符号）；乘加不许合并，和 Mac 一样算
NEAR=f'-ffile-prefix-map={ROOT}/='                          # 编译器给无名函数起名时会带上源文件的全路径，连着用户名一起进包；只留仓库里的那一截
F=[*T,NEAR,'-O2','-g1','-fPIC','-fsigned-char','-fblocks','-fwrapv','-fno-strict-aliasing','-ffp-contract=off','-D_FILE_OFFSET_BITS=64','-w','-Wno-error=incompatible-function-pointer-types','-Wno-error=incompatible-pointer-types','-Wno-error=implicit-function-declaration','-ferror-limit=0','-include',str(HERE/'unix.h')]
def write(p,t):
    p.parent.mkdir(parents=True,exist_ok=True)
    if not p.exists() or p.read_text()!=t:p.write_text(t)
    return p
def inc():
    """苹果那些头文件的名字 → port/win/inc 里的声明。只转发安卓系统没有的，系统自带的（sys/mman.h 这些）用系统的"""
    O=GEN/'inc';W=PORT/'win/inc'
    for p in W.rglob('*.h'):
        n=p.relative_to(W).as_posix()
        if n.startswith('sys/') and n not in('sys/clonefile.h','sys/sysctl.h','sys/xattr.h','sys/mount.h') or n in('dlfcn.h','dirent.h','fts.h','spawn.h','TargetConditionals.h','apple.h','crt_externs.h'):continue
        t=p.read_text();write(O/n,'#pragma once\n#include "apple.h"\n' if re.fullmatch(r'\s*(//[^\n]*\n)*\s*#pragma once\s*#include "\.\./apple\.h"\s*',t) else f'#pragma once\n#include "apple.h"\n#include "{slash(p)}"\n')
    write(O/'crt_externs.h','#pragma once\nextern char **environ;\n#ifdef __cplusplus\nextern "C"\n#endif\nchar ***w_argv(void);\n#define _NSGetEnviron() (&environ)\n#define _NSGetArgv() w_argv()\n');return ['-I',str(HERE/'inc'),'-I',str(O)]
def image():
    """原版的十个模块各成一个 .so。头一段只读可跑，中间可读写，末一段只读可跑，段与段的距离和原来一样，所以里头的相对寻址全都照旧。后面整段空白的不进文件，由系统给零页"""
    if tools.MAC:load('a_stamp',MAIN/'app/stamp.py').hooked()          # 零件里带来的机器码，出零件时核过
    import hashlib;O=GEN/'image';O.mkdir(parents=True,exist_ok=True);names=['main','sdk']+[l.split('\t')[0] for l in (BAKED/'nro.tsv').read_text().splitlines() if l and l[0]!='#' and not l.startswith('refused')];total=0;made=[]
    for n in names:
        src=BAKED/f'{n}.patched.bin';so=O/f'libuw_{n}.so';made.append(so)
        k=O/f'{n}.来源';want=hashlib.sha256(src.read_bytes()+Path(__file__).read_bytes()).hexdigest()      # 照内容比，不看时间：备料从主仓拷来的机器码，时间和新旧对不上
        done=lambda:f'{want} {hashlib.sha256(so.read_bytes()).hexdigest()}'      # 成品也记：studio.sh 把 Studio 上的旧 .so 整夹取回来盖过一次，来源没变，这里就一直以为是新的，带着旧机器码打包，一开就停（架构线，2026-12-28）
        if so.exists() and k.exists() and k.read_text()==done():continue
        h=dict(l[2:].split(maxsplit=1) for l in (BAKED/f'{n}.fixups.tsv').read_text().splitlines() if l.startswith('# '));te,po=int(h['TEXT_END'],16),int(h['PATCH_OFF'],16);b=bytearray(src.read_bytes());a=(te+PG-1)//PG*PG;assert po%PG==0 and po>a,n
        # MRS Xt,TPIDRRO_EL0 = D53BD060|t → TPIDR_EL0 = D53BD040|t。只改补丁区（改写器加的代码全在那里），原文区里不许有
        w=memoryview(b).cast('I') if len(b)%4==0 else memoryview(b)[:len(b)//4*4].cast('I');hit=0
        assert not any(x&0xffffffe0==0xD53BD060 for x in w[:a//4]),n
        for i in range(po//4,len(w)):
            if w[i]&0xffffffe0==0xD53BD060:w[i]&=~0x20;hit+=1
        w.release();total+=hit;mid=bytes(b[a:po]).rstrip(b'\0');keep=(len(mid)+PG-1)//PG*PG;end=(len(b)+PG-1)//PG*PG
        for x,d in(('x0',b[:a]),('w',(mid+bytes(keep-len(mid)))),('x1',b[po:]+bytes(end-len(b)))):(O/f'{n}.{x}').write_bytes(d)
        s=write(O/f'{n}.S',f'    .section .x0,"ax",%progbits\n    .globl uw_image\n    .hidden uw_image\nuw_image: .incbin "{slash(O)}/{n}.x0"\n    .section .w,"aw",%progbits\n    .incbin "{slash(O)}/{n}.w"\n    .section .wz,"aw",%nobits\n    .space {po-a-keep:#x}\n    .section .x1,"ax",%progbits\n    .incbin "{slash(O)}/{n}.x1"\n    .section .data.rel.ro,"aw"\n    .globl uw_{n}\nuw_{n}: .quad uw_image, {end:#x}\n    .section .note.GNU-stack,"",%progbits\n')
        ld=write(O/f'{n}.ld',f'''PHDRS {{ h PT_LOAD FILEHDR PHDRS FLAGS(4); d PT_LOAD FLAGS(6); x0 PT_LOAD FLAGS(5); w PT_LOAD FLAGS(6); x1 PT_LOAD FLAGS(5); dyn PT_DYNAMIC FLAGS(6); }}
SECTIONS {{ . = SIZEOF_HEADERS; .note : {{ *(.note*) }} :h .gnu.hash : {{ *(.gnu.hash) }} .hash : {{ *(.hash) }} .dynsym : {{ *(.dynsym) }} .dynstr : {{ *(.dynstr) }} .gnu.version : {{ *(.gnu.version) }} .gnu.version_r : {{ *(.gnu.version_r) }} .rela.dyn : {{ *(.rela*) }}
 . = ALIGN({PG:#x}); .dynamic : {{ *(.dynamic) }} :d :dyn .data.rel.ro : {{ *(.data.rel.ro) }} :d
 . = ALIGN({PG:#x}); .x0 : {{ *(.x0) }} :x0 .w : {{ *(.w) }} :w .wz (NOLOAD) : {{ *(.wz) }} :w .x1 : {{ *(.x1) }} :x1 /DISCARD/ : {{ *(.text .data .bss .comment .got* .plt* .eh_frame*) }} }}''')
        sp.run([CC,*T,'-shared','-nostdlib','-Wl,-z,max-page-size=16384','-Wl,-z,norelro','-Wl,--build-id=none','-Wl,--hash-style=gnu','-Wl,--pack-dyn-relocs=none','-T',str(ld),f'-Wl,-soname,libuw_{n}.so',str(s),'-o',str(so)],check=True);[(O/f'{n}.{x}').unlink() for x in('x0','w','x1')];k.write_text(done())
    if total:print(f'原版代码 {len(names)} 个模块，换了 {total} 处线程寄存器，合计 {sum(p.stat().st_size for p in made)/1e6:.0f} MB')
    return names,made
def gbk():
    """国标双字节区的表，照 Python 的 gb18030"""
    L=[]
    for h in range(0x81,0xff):
        for l in range(0x40,0xff):
            if l==0x7f:continue
            try:u=bytes([h,l]).decode('gb18030')
            except UnicodeDecodeError:u='\0'
            L.append(ord(u) if len(u)==1 and ord(u)<65536 else 0)
    assert len(L)==126*190;return write(GEN/'gb.c','#include <stdint.h>\nconst uint16_t a_gb[126*190]={'+','.join(map(str,L))+'};\n')
def compile(game=False):
    """game：整个游戏里的内核（画面、页面、声音是真的，在 gpu.py 编）；不然是无画面跑剧本的那份"""
    image();I=inc();V=OV.flags();H=host.HOST;P=host.plan();pl=next(x[2] for x in P if x[1].endswith('bridge.c'));own=[f'-I{H}',f'-I{MAIN}/ui/logbook',f'-I{MAIN}/towns/host',f'-I{H}/../gfx/nvn'];W=PORT/'win'
    B=[*F,*V,*I,*(['-DPORT_GAME=1','-DPORT_OBJC=1','-I',str(PORT/'gpu')] if game else [])];clean=lambda a:[x for x in a if x!='-fobjc-arc' and not x.startswith('-mcpu')]
    J=[(s,[*B,*clean(a),*own]) for cc,s,a in P if s.endswith('.c') and (game and s.endswith('bridge.c') or not SKIP.search(s))]
    J+=[(str(H/s),[*T,'-fPIC',*V]) for s in('entry.S',)]+[(str(W/'left.c'),[*B,*clean(pl),*own])]
    if not game:J+=[(str(p),[*B,*clean(pl),*own,'-I',str(PORT/'rt')]) for p in(PORT/'check/world.c',W/'front.c',W/'easel.c')]+[(str(MAIN/'ui/logbook/sealink.m'),['-x','c',*B,*clean(pl),*own])]
    own2=[*F,*V,*I,*(['-DA_GAME=1','-DPORT_OBJC=1'] if game else [])];J+=[(str(p),own2) for p in(HERE/'plat.c',PORT/'rt/queue.c',HERE/'module.c',gbk())]+[(str(LZ/x),F) for x in('lzfse_decode.c','lzfse_decode_base.c','lzfse_encode.c','lzfse_encode_base.c','lzfse_fse.c','lzvn_decode_base.c','lzvn_encode_base.c')]
    return build(J,GEN/'coregame' if game else OUT,H,V[1])
def build(J,out,cwd,yaml):
    """[(源文件, 参数)] → 目标文件。看编译器记下的依赖决定要不要重编；映射顶掉的文件，看顶上去的那份的时间"""
    import json;swap={r['name']:r['external-contents'] for r in json.loads(Path(yaml).read_text())['roots']};out.mkdir(parents=True,exist_ok=True);T0={}
    def when(p):
        if p not in T0:
            q=str(Path(os.path.join(cwd,p)).resolve());f=swap.get(q,q);T0[p]=os.stat(f).st_mtime if os.path.exists(f) else 1e18
        return T0[p]
    def go(j):
        s,a=j[:2];o=out/((j[2] if len(j)>2 else re.sub(r'[^\w.]','_',s.split('/')[-1]))+'.o');d=o.with_suffix('.d');k=o.with_suffix('.cmd');c=[CXX if s.endswith(('.mm','.cpp','.cc')) else CC,*a,'-MD','-MF',str(d),'-c',s,'-o',str(o)]
        if o.exists() and d.exists() and k.exists() and k.read_text()==repr(c) and all(when(x.replace('\\ ',' '))<=o.stat().st_mtime for x in re.split(r'(?<!\\)\s+',d.read_text().replace('\\\n',' ').split(': ',1)[-1].strip()) if x):return o,None
        r=sp.run(c,cwd=cwd,capture_output=True,text=True)
        if r.returncode:o.unlink(missing_ok=True);return s,r.stderr
        k.write_text(repr(c));return o,1
    with ThreadPoolExecutor(max(4,os.cpu_count()-4)) as p:R=list(p.map(go,J))
    bad=[r for r in R if isinstance(r[1],str)];print(f'{len(J)} 个文件，编了 {sum(r[1]==1 for r in R)} 个，没过 {len(bad)} 个')
    for s,e in bad:L=[l for l in e.splitlines() if 'error' in l];print('==',s.split('/')[-1],len(L),'处');print('\n'.join('   '+l.split('/')[-1][:230] for l in L[:int(os.environ.get('N',6))]))
    if bad:sys.exit(1)
    return [r[0] for r in R]
def link(name='voyage'):
    objs=compile();e=OUT/name;rsp=OUT/'link.rsp';rsp.write_text('\n'.join(f'"{slash(o)}"' for o in objs));r=sp.run([CXX,*T,'@'+str(rsp),'-static-libstdc++','-Wl,-z,max-page-size=16384','-Wl,--allow-multiple-definition','-Wl,--error-limit=0','-lz','-llog','-landroid','-ldl','-lm','-o',str(e)],capture_output=True,text=True)
    if r.returncode:
        miss=sorted(set(re.findall(r'undefined symbol: (\S+)',r.stderr)));print(f'缺 {len(miss)} 个：',' '.join(miss));print('\n'.join([l for l in r.stderr.splitlines() if 'error' in l and 'undefined symbol' not in l][:20]));sys.exit(1)
    print(e,f'{e.stat().st_size/1e6:.0f} MB');return e
if __name__=='__main__':
    if sys.argv[1:]==['改']:image();OV.flags();inc()
    else:link()
