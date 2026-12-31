#!/usr/bin/env python3
"""编 Intel 芯片的 Mac 版。源码就是 main/ 里那一份，机器换成 x86_64，规则内核用 port/build.py 出的译文，着色器带 PLAIN_GPU（补上普通显卡没有的几样）。
build.py [程序｜着色器]，不写就都编。先要 cd main && ./main-build all（素材、表、原程序的机器码从那里来）。产物在 port/gen/mac：world、shade/。"""
import os,re,shutil,subprocess as sp,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
HERE=Path(__file__).resolve().parent;PORT=HERE.parent;ROOT=PORT.parent;sys.path[:0]=[str(PORT),str(HERE)]
import build as xl,host
MAIN=ROOT/'main';SAIL=MAIN/'coasts/sailing';OUT=PORT/'gen/mac';O=OUT/'o';SHADE=OUT/'shade'
AS=PORT/'dl/astc/astc-encoder-5.1.0/Source'      # ARM 的 astc-encoder 5.1.0，Apache 2.0，和 Windows 版用同一份；用时重下，见 port/gpu/结论.md
MIN='-mmacosx-version-min=14.0'
# 能装 macOS 14 的 Intel Mac 最老是 2017 年底的，都有 AVX2。BOOL 照苹果芯片当真假值：Intel 上它默认是一个字节的整数，0x100 这种会被砍成假
F=['-arch','x86_64','-march=x86-64-v3',MIN,'-Werror=unguarded-availability','-U__OBJC_BOOL_IS_BOOL','-D__OBJC_BOOL_IS_BOOL=1','-Wno-builtin-macro-redefined','-DPLAIN_GPU=1','-include',str(HERE/'mac.h'),'-w']
SHY=['-DlbLock=sv_lbLock','-Dlb_tidy=sv_lb_tidy']      # 仪表和日志是同一套画法编两份，这两个名字会撞；Windows 版也这样改
CPP=['-std=c++17','-O3','-fno-c++-static-destructors','-fobjc-arc']
FORGE=('plan.cpp','build.cpp','clay.cpp','own.cpp','paint.mm','share.mm','stage.mm','bench.mm')      # 玩家捏的船，和 main/coasts/sailing/build.py 的 units 同一张单子
def deps(d):return [Path(x.replace('\\ ',' ')) for x in re.findall(r'(?:[^\s\\]|\\ )+',d.read_text().split(':',1)[1])] if d.exists() else None
STAMP={}
def when(p):
    if p not in STAMP:STAMP[p]=p.stat().st_mtime if p.exists() else 1e18
    return STAMP[p]
def make(jobs):
    """jobs：[(成品, 源文件, 命令, 在哪编)]。依赖照编译器记的 .d，命令变了也重编"""
    def go(j):
        o,s,c,cwd=j;o.parent.mkdir(parents=True,exist_ok=True);d=Path(str(o)+'.d');k=Path(str(o)+'.cmd');L=deps(d);c=[*c,*([] if s.suffix=='.S' else ['-MD','-MF',str(d)]),'-c',str(s),'-o',str(o)]
        if o.exists() and k.exists() and k.read_text()==repr(c) and all(when(p if p.is_absolute() else cwd/p)<=o.stat().st_mtime for p in (L or [s])):return 0
        r=sp.run(c,cwd=cwd,capture_output=True,text=True)
        if r.returncode:o.unlink(missing_ok=True);return s,r.stderr
        k.write_text(repr(c));return 1
    with ThreadPoolExecutor(int(os.environ.get('N',max(2,os.cpu_count()-4)))) as p:R=list(p.map(go,jobs))
    bad=[r for r in R if isinstance(r,tuple)]
    for s,e in bad:print('== 没编过',s,'\n'+'\n'.join('   '+l[:260] for l in e.splitlines() if 'error' in l)[:1800])
    print(f'{len(jobs)} 个文件，重编 {sum(r==1 for r in R)} 个，没过 {len(bad)} 个',flush=True)
    if bad:sys.exit(1)
    return sum(R)
APPLE=re.compile(r'\bMTL4\w+|MTLTileRenderPipeline\w*|setTile\w+|dispatchThreadsPerTile|imageblockSampleLength|threadgroupMemoryLength *=|MTLPixelFormat(?:PVRTC|EAC|ETC2|BGR10_XR|BGRA10_XR|B5G6R5|A1BGR5|ABGR4|BGR5A1|R8Unorm_sRGB|RG8Unorm_sRGB|ASTC_\d+x\d+_(?:sRGB|HDR))\w*|MTLPixelFormatASTC_(?!4x4_LDR|5x5_LDR|6x6_LDR|8x8_LDR)\w+|MTLFX\w+|gpuResourceID|gpuAddress|rasterizationRateMap')
def gate():
    """谁在 main/ 里用了普通显卡没有、垫片也没补的接口，当场报。扫的是真编进来的那些文件（照编译器记的依赖）"""
    A={p.resolve() for d in O.rglob('*.o.d') for p in (deps(d) or []) if str(p).startswith(str(MAIN)) and p.suffix!='.metal'};bad=[]
    for p in sorted(A):
        for n,l in enumerate(p.read_text(errors='ignore').splitlines(),1):
            if m:=APPLE.search(l.split('//')[0]):bad.append(f'{p.relative_to(MAIN)}:{n} {m[0]}')
    if bad:sys.exit('普通显卡没有这些，Intel 版还没补：\n  '+'\n  '.join(bad[:20])+'\n补在 port/mac/plain.mm，或者用 PLAIN_GPU 换写法，办法见 交接/交付/Intel Mac.md')
    print(f'苹果独有的接口：扫了 {len(A)} 个文件，0 处',flush=True);t=OUT/'pick';sp.run(['clang++','-std=c++17','-fobjc-arc','-w',str(HERE/'test/pick.mm'),'-framework','Foundation','-framework','Metal','-o',str(t)],check=True);sp.run([str(t)],check=True)
def program():
    a=xl.lib();K=[];H=host.HOST;over=host.over();inc=['-I',str(PORT/'rt'),'-include',str(PORT/'rt/pre.h'),*over]
    # 规则内核和城镇：清单照 kernel/host/Makefile。这一段的浮点不许并成一步算，和译文对账时一样
    for cc,src,g in host.plan():K.append((O/'core'/(re.sub(r'[^\w.]','_',src)+'.o'),H/src,[cc,*F,'-fwrapv','-ffp-contract=off',*inc,*g],H))
    pl=next(x[2] for x in host.plan() if x[1].endswith('bridge.c'));K+=[(O/'core/host_x86.o',PORT/'rt/host_x86.c',['clang',*F,*inc,*pl],H),(O/'core/absent.o',PORT/'rt/absent.c',['clang',*F,'-DPORT_GAME=1','-O1'],H)]
    paths=[x for p in(SAIL/'source',MAIN,MAIN/'ui/logbook',SAIL/'build') for x in('-iquote',str(p))]
    S=[(O/f'{n}.o',MAIN/f'{n}.mm',['clang++',*F,*CPP,'-DVOYAGE97=1',*paths],MAIN) for n in('ocean','sea_make','sea_step','sea_draw','sea_shapes','sea_battle','sea_voyage','sea_slip')]
    S+=[(O/'instruments.o',SAIL/'source/instruments.m',['clang',*F,'-O2','-fobjc-arc','-fvisibility=hidden',*SHY,'-I',str(MAIN/'ui/logbook'),'-I',str(SAIL/'source'),'-iquote',str(MAIN)],MAIN)]
    S+=[(O/f'forge_{n.split(".")[0]}.o',MAIN/f'forge/{n}',['clang++',*F,*CPP,'-DVOYAGE97=1',*paths],MAIN) for n in FORGE]
    S+=[(O/f'melee_{n}.o',MAIN/f'melee/{n}.mm',['clang++',*F,*CPP],MAIN/'melee') for n in('melee','bout','foley','spell','show','spar','board','ear','brawl','street','scene')]
    S+=[(O/f'{p.stem}.o',p,['clang++',*F,'-std=c++17','-O2','-fobjc-arc','-I',str(AS)],MAIN) for p in sorted(HERE.glob('*.mm'))]
    S+=[(O/f'{p.stem}.o',p,['clang++','-arch','x86_64','-march=x86-64-v3',MIN,'-std=c++14','-O3','-w','-DASTCENC_DECOMPRESS_ONLY=1','-DASTCENC_SSE=41','-DASTCENC_AVX=2','-DASTCENC_POPCNT=1','-DASTCENC_F16C=1','-DASTCENC_NEON=0','-DASTCENC_SVE=0'],MAIN) for p in sorted(AS.glob('astcenc_*.cpp')) if not p.stem.startswith('astcenccli')]
    n=make(K+S);gate();w=OUT/'world'
    if n or not w.exists() or Path(__file__).stat().st_mtime>w.stat().st_mtime or a.stat().st_mtime>w.stat().st_mtime:
        # 苹果芯片版先用 ld -r 把内核收成一块、藏起名字再链；x86 上这样做，链接器会把内核里一千多句不同的字当成同一句合掉（2026-12-26 查出来的），所以直接链，撞名的在编的时候改（SHY）
        r=sp.run(['clang++','-arch','x86_64',MIN,*host.FW,*[str(j[0]) for j in K+S],str(a),'-o',str(w)],capture_output=True,text=True)
        if r.returncode:sys.exit(f'没链上：{r.stderr[:3000]}')
        import words
        k,no=words.lost(w,[j[0] for j in K+S])
        if no:w.unlink();sys.exit(f'链完丢了 {len(no)} 句字：{no[:8]}')
        print(f'字串 {k} 种，丢 0')
    print(w,f'{w.stat().st_size/1e6:.0f} MB')
def shaders():
    SHADE.mkdir(parents=True,exist_ok=True);P=[x for p in(SAIL/'source',MAIN,MAIN/'ui/logbook',SAIL/'build') for x in('-iquote',str(p))]
    M=['xcrun','-sdk','macosx','metal',MIN,'-w','-DPLAIN_GPU=1'];J=[('ocean',MAIN/'ocean.metal',['-std=metal3.1','-O3','-DVOYAGE97=1',*P]),('duel',MAIN/'ocean.metal',['-std=metal3.1','-O3','-DVOYAGE97=1','-DDUEL_DAMAGE=1',*P]),('melee',MAIN/'melee/melee.metal',['-std=metal3.1','-O3'])]
    for n,w,a in(('ocean_own','ocean',[]),('duel_own','duel',['-DDUEL_DAMAGE=1'])):      # 捏船那两份：先裁再编，见 main/forge/trim.py
        s,d,t=O/f'{n}.metal',O/f'{n}.metal.d',MAIN/'forge/trim.py'
        if not s.exists() or any(p.stat().st_mtime>s.stat().st_mtime for p in [t,Path(__file__),*(p if p.is_absolute() else MAIN/p for p in deps(d) or [t])]):sp.run([sys.executable,'-B','forge/trim.py',str(s),str(d),w,*M,'-std=metal3.1','-DVOYAGE97=1','-DFORGE_SHIP=1',*a,*P],cwd=MAIN,check=True)
        J.append((n,s,['-std=metal3.1','-O3']))
    L=make([(O/f'{n}.air',s,[*M,*a],MAIN) for n,s,a in J])
    for n,_,_ in J:
        f=SHADE/f'{n}.metallib'
        if not f.exists() or f.stat().st_mtime<(O/f'{n}.air').stat().st_mtime:sp.run(['xcrun','-sdk','macosx','metallib',str(O/f'{n}.air'),'-o',str(f)],check=True)
    sp.run(['zsh',str(MAIN/'towns/host/shaders.sh')],check=True,env=dict(os.environ,MIN=f'{MIN} -DPLAIN_GPU=1',OUT=str(SHADE/'town')))      # 城镇的十来份照它自己那份单子编；它会删掉目录里自己不认识的，所以单独一个目录
    import forge
    bad={f.stem:r for f in sorted(SHADE.rglob('*.metallib')) if (r:=forge.only(f))}
    if bad:sys.exit(f'这些着色器用了苹果独有的写法，Intel 版没补：{bad}\n照 melee.metal 的 BENEATH、shadow44.inc 的 KEEP44，用 PLAIN_GPU 另写一份')
    print(f'苹果独有的着色器写法：扫了 {len(list(SHADE.rglob("*.metallib")))} 份成品，0 处')
def dice():
    """只给走查用的：换过骰子，海战开打就单挑（RAM_MELEE=0）或群战（1），RAM_ART=1 招招奥义。换哪几句照 main/pack/ram/ram.py。两种机器各编一份，好并排：port/gen/mac/dice/{intel,apple}"""
    import json
    D=OUT/'dice';D.mkdir(parents=True,exist_ok=True);src=(MAIN/'pack/ram/ram.py').read_text();a=src.index("G='getenv(\"RAM_MELEE\")';swap={");W={};exec(src[a:src.index('    roots=[]',a)].replace('\n     ','\n'),W);roots=[]
    for n,R in W['swap'].items():
        t=(MAIN/n).read_text()
        for x,y in R:assert t.count(x)==1,(n,x);t=t.replace(x,y)
        f=D/n
        if not f.exists() or f.read_text()!=t:f.write_text(t)
        roots.append(dict(type='file',name=str(MAIN/n),**{'external-contents':str(f)}))
    y=D/'dice.yaml';y.write_text(json.dumps(dict(version=0,roots=roots)));paths=[x for p in(SAIL/'source',MAIN,MAIN/'ui/logbook',SAIL/'build') for x in('-iquote',str(p))];N=('ocean','sea_make','sea_step','sea_draw','sea_shapes','sea_battle','sea_voyage','sea_slip');J=[]
    for who,A in(('intel',F),('apple',[MIN,'-w'])):J+=[(D/who/f'{n}.o',MAIN/f'{n}.mm',['clang++',*A,*CPP,'-DVOYAGE97=1',*paths,'-ivfsoverlay',str(y)],MAIN) for n in N]
    make(J);rest=[*[p for p in sorted((O/'core').iterdir()) if p.suffix=='.o'],xl.GEN/'xl.a',O/'instruments.o',*sorted(O.glob('forge_*.o')),*sorted(O.glob('melee_*.o')),*[O/f'{p.stem}.o' for p in HERE.glob('*.mm')],*sorted(O.glob('astcenc_*.o'))]
    for who,arch,L in(('intel','x86_64',rest),('apple','arm64',[SAIL/'build/bin/instruments.o',*[SAIL/f'build/bin/{n.split(".")[0]}.o' for n in FORGE],MAIN/'bin/melee.o',MAIN/'bin/melee_scene.o',host.HOST/'town.o'])):
        sp.run(['clang++','-arch',arch,MIN,'-w',*host.FW,*[str(D/who/f'{n}.o') for n in N],*map(str,L),'-o',str(D/who/'world')],check=True)
    print('骰子两份',D)
def bench():
    """城里的台子（kernel/host/bench 的 x86 版），霸者之证、小游戏这类走查用它"""
    make([(O/'bench.o',MAIN/'towns/host/bench.m',['clang',*F,'-fobjc-arc',*[x for x in next(x[2] for x in host.plan() if x[1].endswith('town.m')) if x.startswith('-I')]],host.HOST)])
    sp.run(['clang++','-arch','x86_64',MIN,'-w',str(O/'bench.o'),*[str(p) for p in sorted((O/'core').iterdir()) if p.suffix=='.o'],str(xl.GEN/'xl.a'),*[str(p) for p in sorted(O.glob('melee_*.o')) if p.stem!='melee_scene'],*[str(O/f'{p.stem}.o') for p in HERE.glob('*.mm')],*map(str,sorted(O.glob('astcenc_*.o'))),*host.FW,'-undefined','dynamic_lookup','-o',str(OUT/'bench')],check=True);print('台子',OUT/'bench')
def tree():
    """开发时跑的那棵树：port/gen/mac/tree/main，别的全是指回 main/ 的链接，只有程序和着色器是 Intel 版自己的，存档夹子另起。在 tree/main/coasts/sailing 里跑 bin/world"""
    T=OUT/'tree/main'
    def fan(rel,skip):      # rel 这一层自己建，底下除了 skip 都链回去
        d=T/rel;d.mkdir(parents=True,exist_ok=True);s=MAIN/rel;have={p.name for p in s.iterdir()}
        for p in d.iterdir():
            if p.is_symlink() and p.name not in have:p.unlink()
        for n in have-set(skip):
            if not (d/n).is_symlink():(d/n).symlink_to(os.path.realpath(s) + '/' + n)
    def own(a,rel):
        q=T/rel;q.unlink(missing_ok=True);q.symlink_to(a)
    fan('.',['bin','coasts','towns','save']);fan('bin',['melee.metallib']);fan('coasts',['sailing']);fan('coasts/sailing',['bin','build','save']);fan('coasts/sailing/build',['bin']);fan('coasts/sailing/build/bin',['world','ocean.metallib','duel.metallib','ocean_own.metallib','duel_own.metallib','海路.app']);fan('towns',['assets']);fan('towns/assets',['shaders'])
    (T/'towns/assets/shaders').mkdir(exist_ok=True);(T/'save').mkdir(exist_ok=True);(T/'coasts/sailing/save').mkdir(exist_ok=True)
    b=T/'coasts/sailing/bin'
    if not b.is_symlink():b.symlink_to('build/bin')
    own(OUT/'world','coasts/sailing/build/bin/world');own(SHADE/'melee.metallib','bin/melee.metallib')
    for n in('ocean','duel','ocean_own','duel_own'):own(SHADE/f'{n}.metallib',f'coasts/sailing/build/bin/{n}.metallib')
    for f in(SHADE/'town').iterdir():own(f,f'towns/assets/shaders/{f.name}')
    return T
if __name__=='__main__':
    a=sys.argv[1:]
    if not a or '着色器' in a:shaders()
    if not a or '程序' in a:program()
    tree()
    if '骰子' in a:dice()
    if '台子' in a:bench()
