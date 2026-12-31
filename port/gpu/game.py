#!/usr/bin/env python3
"""整个游戏编成 Windows 程序。game.py 编 [文件名…]：编（可只编几个看错）；链在全编过以后。源码都是 main/ 里原来的，替身在 port/gpu、port/win，规则内核的译文是 port/win/build.py 出的 xl.a。
替身：kit（窗口、图层）、fnd（Foundation）、mtl（Metal→Vulkan）、cg（画板、文字）、av（声音、视频）。"""
import json,os,re,subprocess as sp,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
HERE=Path(__file__).resolve().parent;PORT=HERE.parent;sys.path[:0]=[str(HERE)]
import win,cg as CGP,av as AVP
MAIN=win.MAIN;ROOT=win.ROOT;O=PORT/'gen/gpu/game';O.mkdir(parents=True,exist_ok=True)
F=[*win.F,'-DPORT_GAME=1','-include',str(HERE/'game.h')];SAIL=['-DVOYAGE97=1','-iquote','coasts/sailing/source','-iquote','.','-iquote','ui/logbook','-iquote','coasts/sailing/build']
KIN=['pages','sealink','pen','town','easel','crest','paint','table','sound','shelf','room','front','input']      # 规则内核那边的 .m：城镇、页面、标题、赌场、纹章、起内核
def kernel(C):
    """标志照 kernel/host/Makefile（port/host.py 的清单），源码走内核那份覆盖表（port/win/over.py）"""
    sys.path[:0]=[str(PORT),str(PORT/'win')];from importlib.util import spec_from_file_location as sf,module_from_spec as mf
    q=sf('whost',PORT/'win/host.py');h=mf(q);q.loader.exec_module(h);global HK;HK=h;L=[];fl=h.OV.flags();skip=win.over()
    for cc,s,a in h.host.plan():
        n=Path(s).stem
        if s.endswith('.m') and n in KIN and '..' in s:L.append((n,(h.host.HOST/s).resolve(),[*fl,*[x for x in C if x not in skip],'-I',str(PORT/'rt'),'-include',str(PORT/'rt/pre.h'),*[x if not x.startswith('-I') else '-I'+str((h.host.HOST/x[2:]).resolve()) for x in a if x!='-fobjc-arc'],'-w','-fwrapv','-iquote',str(Path((h.host.HOST/s).resolve()).parent)],h.host.HOST))
    return L
def jobs():
    V=win.over();M=[*win.OBJC,*V];C=[x for x in M if x!='-std=c++20'];J=[(n,MAIN/f'{n}.mm',[*M,*SAIL]) for n in('sea_make','sea_step','sea_draw','sea_shapes','sea_battle','sea_voyage','sea_slip')]
    J+=[('forge_'+n.split('.')[0],MAIN/f'forge/{n}',[*M,*SAIL]) for n in('plan.cpp','build.cpp','clay.cpp','own.cpp','paint.mm','share.mm','stage.mm','bench.mm')]      # 玩家捏的船
    J+=[('instruments',MAIN/'coasts/sailing/source/instruments.m',[*C,'-DlbLock=sv_lbLock','-Dlb_tidy=sv_lb_tidy','-I','ui/logbook','-I','coasts/sailing/source','-iquote','.'])]
    J+=[('melee_'+n,MAIN/f'melee/{n}.mm',M) for n in('melee','bout','foley','spell','show','spar','board','ear','brawl','street','scene')]
    J+=kernel(C)
    J+=[(n,HERE/f'{n}.mm',[*win.OBJC,'-DVK_NO_PROTOTYPES','-I',str(win.AS)]) for n in('fnd','kit','mtl','odds','ui','remote')]+[('start',HERE/'start.mm',[*M,'-I','.']),('pack',PORT/'win/pack.cpp',['-std=c++20']),('guard',PORT/'win/guard.c',['-fms-extensions'])]
    J+=[('root',HERE/'root.cpp',['-fobjc-runtime=gnustep-2.0','-I',str(HERE)])]+[tuple(j) for m in(CGP,AVP) for j in m.jobs()]
    return J
LEFTC=re.compile(r'(hle_album|hle_movie|hle_movie_av1|hle_movie_avc|hle_movie_vpx|hle_codec_video)\.c$')      # 原版放影片、拍照用的，我们不走
def core():
    """规则内核外面那一圈 C：清单、改写都和 port/win/host.py 一样，只是这回画面、页面、声音是真的"""
    kernel([]);h=HK;W=h.W;H=h.host.HOST;OUT=O/'core';OUT.mkdir(exist_ok=True);P=h.host.plan();pl=next(x[2] for x in P if x[1].endswith('bridge.c'));inc=[f'-I{H}',f'-I{MAIN}/ui/logbook',f'-I{MAIN}/towns/host',f'-I{H}/../gfx/nvn']
    G=[*W.F,'-I',str(HERE),'-DPORT_GAME=1','-include',str(PORT/'rt/pre.h'),*h.OV.flags(),*h.G];L=[(s,a,H/s) for cc,s,a in P if s.endswith('.c') and not LEFTC.search(s)]+[('left.c',[*pl,*inc,'-DPORT_GAME=1'],PORT/'win/left.c'),('host_x86.c',pl,PORT/'rt/host_x86.c')]+[(str(win.LZ/x),None,win.LZ/x) for x in('lzfse_decode.c','lzfse_decode_base.c','lzfse_encode.c','lzfse_encode_base.c','lzfse_fse.c','lzvn_decode_base.c','lzvn_encode_base.c')]+[('apple.c',None,PORT/'win/apple.c')]
    J=[]
    for s,a,p in L:
        o=OUT/(re.sub(r'[^\w.]','_',s.split('/')[-1])+'.o');J.append((o,p,[W.CC,*([*W.F,*h.G,'-DPORT_WIN_POSIX','-DPORT_OBJC'] if a is None else [*G,*[x for x in a if x!='-fobjc-arc'],*inc])]))
    return J,H,str(W.lib())
def corebuild():
    J,H,lib=core()
    def go(j):
        o,p,c=j;d=o.with_suffix('.d');L=deps(d);k=o.with_suffix('.cmd');c=[*c,*([] if p.suffix=='.S' else ['-MD','-MF',str(d)]),'-c',str(p),'-o',str(o)];L=L or ([p] if p.suffix=='.S' else None)
        if o.exists() and L and k.exists() and k.read_text()==repr(c) and newer(L,o):return None
        r=sp.run(c,cwd=H,capture_output=True,text=True)
        if r.returncode:o.unlink(missing_ok=True);return p,r.stderr
        k.write_text(repr(c))
    with ThreadPoolExecutor(max(4,os.cpu_count()-4)) as p:bad=[r for r in p.map(go,J) if r]
    for p,e in bad:print('==',p.name);print('\n'.join('  '+l.split('/')[-1][:220] for l in e.splitlines() if 'error' in l)[:1500])
    print(f'内核 {len(J)} 个，没过 {len(bad)} 个');return None if bad else ([j[0] for j in J],lib)
def dice():
    """只用来走查的那份：海战开打几秒就单挑或群战（RAM_MELEE=0、1）。换哪几句照 main/pack/ram/ram.py 的 variant()，不另记一份"""
    import json
    src=(MAIN/'pack/ram/ram.py').read_text();a=src.index("G='getenv(\"RAM_MELEE\")';swap={");swap={};exec("G='getenv(\"RAM_MELEE\")'\n"+src[a:src.index('    roots=[]',a)].strip().split(';',1)[1],W:={});swap=W['swap'];D=O/'dice';D.mkdir(exist_ok=True);T=win.load('winover',PORT/'win/over.py').text;y=json.loads((win.D/'over.yaml').read_text());byn={r['name']:r for r in y['roots']}
    for n,R in swap.items():
        t=(MAIN/n).read_text()
        for p,q in R:assert t.count(p)==1,(n,p);t=t.replace(p,q)
        f=D/n;u=T(t);f.exists() and f.read_text()==u or f.write_text(u);k=str(MAIN/n)
        if k in byn:byn[k]['external-contents']=str(f)
        else:y['roots'].append({'type':'file','name':k,'external-contents':str(f)})
    (D/'over.yaml').write_text(json.dumps(y));own={};J=[j for j in jobs() if any(x in swap for d in[deps(O/f'{j[0]}.d') or []] for x in{Path(str(z)).name for z in d})]
    def go(j):
        o=D/f'{j[0]}.o';c=[win.CXX,*F,*[str(D/'over.yaml') if x==str(win.D/'over.yaml') else x for x in j[2]],'-c',str(j[1]),'-o',str(o)];r=sp.run(c,cwd=MAIN,capture_output=True,text=True);return j[0],o,r.stderr if r.returncode else ''
    with ThreadPoolExecutor(8) as p:R=list(p.map(go,J))
    for n,o,e in R:
        if e:print('==',n,e[:800]);return False
        own[n]=o
    print('换了骰子的',*own);return link(own,'骰子.exe')
def link(own=None,name='小航海时代.exe'):
    sp.run([sys.executable,'-B',str(HERE/'own.py')],check=True)
    c=corebuild()
    if not c or not build():return False
    ico=O/'sail.ico'
    if not ico.exists():from PIL import Image;Image.open(MAIN/'app/icon/AppIcon.appiconset/icon.png').save(ico,sizes=[(16,16),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)])
    for f in('game.rc','game.manifest'):(O/f).write_bytes((HERE/f).read_bytes())
    sp.run([str(win.BIN/'x86_64-w64-mingw32-windres'),'-c','65001','game.rc','-o','rc.o'],cwd=O,check=True)
    sp.run([win.CXX,'-x','c','-march=x86-64','-O1','-fno-stack-protector','-mno-stack-arg-probe','-c',str(HERE/'gate.c'),'-o',str(O/'gate.o')],check=True)      # 真入口，见 gate.c
    A=win.OB.parents[1]/'b/libobjc.a';objs=[(own or {}).get(j[0],O/f'{j[0]}.o') for j in jobs()]+c[0]+sorted((win.O).glob('astcenc_*.o'))+[O/'rc.o',O/'gate.o'];e=O/name;rsp=O/'link.rsp';rsp.write_text('\n'.join(f'"{x}"' for x in objs))
    r=sp.run([win.CXX,'@'+str(rsp),c[1],str(A),*CGP.LIBS,*AVP.LIBS,'-mwindows','-lpthread','-lsynchronization','-lwinmm','-lgdi32','-luser32','-limm32','-ldwmapi','-lshell32','-lole32','-lwinhttp','-static','-Wl,--stack,67108864','-Wl,--entry=hailuGate','-Wl,--error-limit=0',*[f'-Wl,--delayload={p.name}' for p in(*CGP.SHIP,*AVP.DLLS)],'-ldelayimp',*[f'-Wl,--wrap={n}' for n in('open','close','read','access','fopen','fstat64')],'-Wl,--allow-multiple-definition','-o',str(e)],capture_output=True,text=True)
    dup=sorted(set(re.findall(r'duplicate symbol: (?!\.weak)(\S+)',r.stderr)))
    if dup:print('重名：',*dup[:60])
    if r.returncode:
        miss=sorted(set(re.findall(r'undefined symbol: (.*)',r.stderr)));print(f'缺 {len(miss)} 个：');print(' '.join(miss)[:7000]);print('\n'.join([l for l in r.stderr.splitlines() if 'error' in l and 'undefined' not in l][:12]));return False
    b=e.read_bytes();here=str(MAIN.parent).encode();e.write_bytes(b.replace(here,b'src'.ljust(len(here),b'/')))      # 断言里带着源文件的全路径，有本机用户名。别人的库是现成编好的，加编译开关管不着，就在成品里等长换掉
    print(e,f'{e.stat().st_size/1e6:.0f} MB');return True
TIME={}
import threading
COPY={};GATE=threading.Lock()
def copies():
    """改写出来的副本：依赖清单里记的是原文件的名字，副本变了它不知道。按文件名对，宁可多编一个"""
    import json
    with GATE:                                             # 几十条线程一起来问：填好了才放行
        if not COPY:
            for y in PORT.glob('gen/**/over.yaml'):
                for r in json.loads(y.read_text())['roots']:COPY.setdefault(Path(r['name']).name,[]).append(r['external-contents'])
            COPY.setdefault('',[])
    return COPY
def newer(L,o):
    """成品比它包含的都新。同一个头几百个文件都包含，时间只问一次"""
    t=o.stat().st_mtime;C=copies()
    for x in [y for x in L for y in (x,*C.get(Path(str(x)).name,()))]:
        x=str(x)
        if x not in TIME:
            try:TIME[x]=os.stat(x.replace('\\ ',' ')).st_mtime
            except OSError:TIME[x]=1e18
        if TIME[x]>t:return False
    return True
def deps(d):
    if not d.exists():return None
    return [Path(x) for x in re.split(r'(?<!\\)\s+',d.read_text().replace('\\\n',' ').split(': ',1)[-1].strip()) if x]
def build(only=()):
    J=[j for j in jobs() if not only or j[0] in only];n=int(os.environ.get('N',25))
    def go(j):
        name,src,a=j[:3];o=O/f'{name}.o';d=O/f'{name}.d';L=deps(d);cmd=[win.CXX if src.suffix in('.mm','.cpp','.cc') else win.CXX[:-2],*F,*a,'-MD','-MF',str(d),'-c',str(src),'-o',str(o)];k=O/f'{name}.cmd'
        if o.exists() and L and k.exists() and k.read_text()==repr(cmd) and newer(L,o):return name,0,''
        r=sp.run(cmd,cwd=j[3] if len(j)>3 else MAIN,capture_output=True,text=True);k.write_text(repr(cmd)) if not r.returncode else o.unlink(missing_ok=True);return name,r.returncode,r.stderr
    with ThreadPoolExecutor(max(4,os.cpu_count()-4)) as p:R=list(p.map(go,J))
    bad=[r for r in R if r[1]]
    for name,_,e in bad:
        L=[l for l in e.splitlines() if 'error:' in l];print(f'== {name} {len(L)} 处');S=set()
        for l in L:
            m=re.sub(r'^.*?/(main|port)/','',l);key=re.sub(r'^[^ ]+ ','',m)
            if key not in S:S.add(key);print('  '+m[:210]) if len(S)<=n else None
    print(f'{len(J)} 个里编过 {len(J)-len(bad)} 个');return not bad
# ---------- 摆成一个文件夹 ----------
SHADE={'coasts/sailing/build/bin':[('ocean','航行'),('duel','海战'),('ocean_own','捏航行'),('duel_own','捏海战'),('kit','kit')],'bin':[('melee','melee')],'towns/assets/shaders':[(n,n) for n in 'breeze casino crest easel games glass lisbon north plaza proof rite transition'.split()]}
def papers(win=True):
    """用了别人的东西，许可证跟着走。win：Windows 版多几样"""
    D=PORT/'dl';L={};W={'MinGW-w64','winpthreads'}
    for n,p in {'Skia':D/'cg/skia/LICENSE-skia','Skia 里带的':D/'cg/skia/THIRD-PARTY-NOTICES.txt','SkiaSharp':D/'cg/skia/LICENSE.txt','HarfBuzz':D/'cg/harfbuzz-15.2.0/COPYING','libavif':D/'cg/libavif-1.4.2/LICENSE','dav1d':next((D/'cg/dav1d').rglob('licenses/dav1d/*'),None),'FFmpeg（LGPL，动态库可替换）':D/'av/ff/COPYING.LGPLv2.1','libobjc2':D/'objc/libobjc2-2.3/COPYING','robin-map':D/'objc/x/clang64/share/licenses/robin-map/LICENSE','astc-encoder':D/'astc/astc-encoder-5.1.0/LICENSE.txt','lzfse':D/'lzfse/lzfse-lzfse-1.0/LICENSE','LLVM':D/next(p.relative_to(D) for p in (D/'mingw').glob('*/LICENSE.TXT')),'MinGW-w64':next((D/'mingw').glob('*/x86_64-w64-mingw32/share/mingw32/COPYING.MinGW-w64-runtime.txt')),'winpthreads':next((D/'mingw').glob('*/x86_64-w64-mingw32/share/mingw32/COPYING.winpthreads.txt')),'字体 Baskervville（OFL）':HERE/'font/OFL.txt'}.items():
        if n in W and not win:continue
        if p:L[f'许可/{n}.txt']=p
        else:print('没找到许可证：',n)
    return L
def content():
    """{文件夹里的名字: 本机文件}。素材清单和手机包同一份（main/pack/manifest.py），着色器换成转好的，规则内核多带改好的原程序数据"""
    sys.path[:0]=[str(MAIN/'pack')];import manifest
    B=MAIN/'coasts/sailing/build';L={'小航海时代.exe':O/'小航海时代.exe',**({'骰子.exe':O/'骰子.exe'} if (O/'骰子.exe').exists() else {})};g='game/main/'
    saves={p for s in re.findall(r'"(towns/[^"]+/save)"',(B/'tables.h').read_text()) for p in (MAIN/s).rglob('*') if p.is_file()}
    for f in {*manifest.files(MAIN),*saves,*(MAIN/'towns/host/baked').glob('*')}:L[g+str(f.relative_to(MAIN))]=f
    L[g+'coasts/sailing/build/fairways.bin']=B/'fairways.bin';L[g+'coasts/sailing/build/bin/pipes.json']=MAIN/'coasts/sailing/bin/pipes.json'
    L[g+'coasts/sailing/build/bin/shapes.txt']=HERE/'shapes.txt'
    for d,N in SHADE.items():
        for n,o in N:
            at=(PORT/'gen/gpu'/os.environ.get('SHADERS','all')/(o+('护栏' if os.environ.get('GUARD') and (PORT/'gen/gpu'/os.environ.get('SHADERS','all')/(o+'护栏')).exists() else '')));J=set(json.loads((at/'shaders.json').read_text()))
            for p in at.iterdir():
                if p.suffix=='.spv' and p.stem not in J:continue      # 别的版本编出来留在夹子里的不收：下回同名不同版就画错（2026-12-28 作者核 4403 挑出六份）
                if p.suffix in('.spv','.json','.bin'):L[f'{g}{d}/{n}.vk/{p.name}']=p;J.discard(p.stem) if p.suffix=='.spv' else None
            if J:sys.exit(f'不打包：{n} 的清单里有、夹子里没有 {sorted(J)[:6]}')
            for p in (PORT/'gen/gpu'/os.environ.get('SHADERS','all')/o/'own').glob('*/*'):L[f'{g}{d}/{n}.vk/own/{p.parent.name}/{p.name}']=p
            import hashlib;h=hashlib.md5(''.join(f'{p.name}{p.stat().st_size}{p.stat().st_mtime_ns}' for p in sorted((PORT/'gen/gpu'/os.environ.get('SHADERS','all')/o).iterdir())).encode()).hexdigest();q=O/'sign';q.mkdir(exist_ok=True);q=q/f'{n}.metallib'      # 招牌：源码先问这个文件在不在，再拿它的大小、时间认新旧
            if not q.exists() or q.read_text()!=h:q.write_text(h)
            L[f'{g}{d}/{n}.metallib']=q
    for p in [*CGP.SHIP,*AVP.DLLS]:L[p.name]=p
    L.update(papers())
    return L
def free():
    """没有“同一点按次序读回再写”的显卡用的那几个，和安卓版同一个办法出（port/android/shade.py），放在各库的 free/ 底下，mtl.mm 开机看显卡再挑。安卓另有垫底的（*Plain）、印颜色的（*Ink）、位置先算好的（*Seat），都是给骁龙的，这边不带"""
    import json;at=os.getcwd();s=win.load('shade_',PORT/'android/shade.py');s.ALL=PORT/'gen/gpu/all';s.OUT=PORT/'gen/gpu/free';s.SEA=[]      # 安卓那边用的是不带 64 位整数的一套，电脑显卡用原来的
    try:F=s.files()
    finally:os.chdir(at)
    # 单挑那两个要读屏上原来的颜色：老英特尔核显读不了没写明格式的图，目标又是写不明的 BGRA8，改从普通贴图表里读同一点（mtl.mm 的 fill 把号填在 63）
    w=PORT/'gen/gpu/free/melee.win';w.mkdir(exist_ok=True)
    for n in('sceneF','hushF'):
        g=PORT/f'gen/gpu/free/melee.vk/{n}.glsl';o=w/f'{n}.spv';t=g.read_text();k='imageLoad(i2[A.t[56]],ivec2(gl_FragCoord.xy))';assert t.count(k)==1,n;t=t.replace(k,'texelFetch(t2[A.t[63]],ivec2(gl_FragCoord.xy),0)').replace('#extension GL_EXT_shader_image_load_formatted : require\n','');t=re.sub(r'uniform (u?image)',r'uniform writeonly \1',t)
        if not o.exists() or not (w/f'{n}.glsl').exists() or (w/f'{n}.glsl').read_text()!=t:(w/f'{n}.glsl').write_text(t);s.spv(w/f'{n}.glsl',o)
        F[next(x for x in F if x.endswith(f'/melee.vk/{n}.spv'))]=o
    L={};D=O/'free';D.mkdir(exist_ok=True);src={'ocean':'航行','duel':'海战','ocean_own':'捏航行','duel_own':'捏海战','melee':'melee'}
    for lib in src:
        J={};old=json.loads((PORT/'gen/gpu/all'/src[lib]/'shaders.json').read_text());new=next((json.loads(p.read_text()) for n,p in F.items() if n.endswith(f'/{lib}.vk/shaders.json')),old)
        for n,p in F.items():
            if f'/{lib}.vk/' in n and n.endswith('.spv') and 'Plain' not in p.name and not n.endswith('Seat.spv'):J[p.stem]=new[p.stem];L['game/'+n.rsplit('/',1)[0]+'/free/'+p.name]=p;d='game/'+n.rsplit('/',1)[0]
        q=D/f'{lib}.json';t=json.dumps(J,ensure_ascii=False,indent=0);q.exists() and q.read_text()==t or q.write_text(t);L[d+'/free/shaders.json']=q
    assert sum(n.endswith('.spv') for n in L)==6,L;return L
TOLD=[]
def ship():
    """Windows 包里真带的：资源包里有、内容又一样的不带（交接/分包.md，由 main/pack/res.py 比）；别的都带，再加 res.txt 和版本号"""
    sys.path[:0]=[str(MAIN/'pack')];import res,importlib.util as u;A,need,told=res.split(work=O);R=res.load()[2];TOLD or (TOLD.append(1),print(told));q=u.spec_from_file_location('stamp',MAIN/'app/stamp.py');m=u.module_from_spec(q);q.loader.exec_module(m)
    L={**{n:p for n,p in content().items() if not n.startswith('game/') or n[5:] not in R},**{'game/'+n:p for n,p in A.items()}}
    L.update(free())
    for n,b in(('res.txt',need),('stamp.txt',m.stamp()[1])):p=O/n;p.exists() and p.read_text()==b or p.write_text(b);L['game/'+n]=p
    return L
HOME=os.environ.get('DESK','小航海时代')                                             # 装给人玩的那份，桌面图标指着它；和我走查用的 game/ 分开
def install():
    """从 game/ 抄一份干净的到 小航海时代/（只抄清单里有的），资源包放旁边（同一个盘，用硬链接，不占第二份），桌面放图标。它开着就不动。DESK=别的名字：试装，不碰桌面那份，也不放图标"""
    push();import res;R=res.name(res.load()[0]);icon=HOME=='小航海时代';f=O/'list.txt';f.write_text('\n'.join(sorted(n for n in ship() if n!='骰子.exe')),encoding='utf-8');sp.run(['scp','-q',*win.SSH,str(f),f'{win.HOST}:{win.FAR}/{FAR}/list.txt'],check=True)
    print(win.ps(f'''if(Get-Process 小航海时代 -EA 0|?{{(Split-Path $_.Path) -eq "$pwd\\{HOME}"}}){{"它正开着，没动";exit}};mkdir {HOME} -Force|Out-Null;$o=Get-Item {HOME}\\{R} -EA 0;if($o -and $o.Length -ne (Get-Item {R}).Length){{[IO.File]::Delete($o.FullName);$o=$null}};if(!$o){{New-Item -ItemType HardLink -Path {HOME}\\{R} -Target $pwd\\{R}|Out-Null}}
$want=@{{'{R}'=1}};$n=0;foreach($r in Get-Content {FAR}/list.txt -Encoding UTF8){{$r=$r.Replace("/","\\");$want[$r]=1;$a=Get-Item -LiteralPath "{FAR}\\$r";$t="{HOME}\\$r";$b=Get-Item -LiteralPath $t -EA 0;if(!$b -or $b.Length -ne $a.Length -or $b.LastWriteTime -ne $a.LastWriteTime){{$d=Split-Path $t;if(!(Test-Path -LiteralPath $d)){{mkdir $d -Force|Out-Null}};Copy-Item -LiteralPath $a.FullName $t -Force;$n++}}}}
$gone=0;$all=[IO.Directory]::EnumerateFiles("$pwd\\{HOME}","*","AllDirectories");foreach($p in $all){{$r=$p.Substring("$pwd\\{HOME}\\".Length);if(!$want[$r] -and $r -notmatch "coasts\\\\sailing\\\\(bin|model|shore)\\\\"){{[IO.File]::Delete($p);$gone++}}}}
"抄了 $n 个，清掉 $gone 个";if(!{int(icon)}){{exit}};$w=New-Object -ComObject WScript.Shell;$desk=[Environment]::GetFolderPath("Desktop");$l=$w.CreateShortcut("$desk\\小航海时代.lnk");$l.TargetPath="$pwd\\{HOME}\\小航海时代.exe";$l.WorkingDirectory="$pwd\\{HOME}";$l.IconLocation="$pwd\\{HOME}\\小航海时代.exe,0";$l.Description="整个游戏，Windows 版";$l.Save();"图标放好了：$desk";Get-ChildItem $desk -Filter *航*.lnk|%{{$_.Name}}''',900)[1])
def stale():
    """程序是不是照现在的源码编的。返回头一处不对的，都对就是空。原版机器码没照现在的挂钩重烤、重翻，打出来的包一开就停（iPhone 上撞过）"""
    T=lambda p:p.stat().st_mtime if p.exists() else 0;K=MAIN/'towns/host/baked/main.patched.bin';G=PORT/'gen';e=O/'小航海时代.exe';n=lambda p:p.relative_to(ROOT) if p.is_relative_to(ROOT) else p
    import hashlib;sys.path[:0]=[str(MAIN/'app')];import stamp
    try:stamp.hooked()                                      # 比指纹，和游戏开机时比的是同一个。宏的写法改了它不知道，所以下面时间也比
    except SystemExit as x:return f'{x}。Windows 的跑 zsh port/gpu/studio.sh，重烤重翻一起做'.replace('不打包：','')
    for x in (MAIN/'towns/host/bake.c',MAIN/'ui/logbook/hooks.h',MAIN/'ui/logbook/hookbase.h',ROOT/'build/patched_v131072/main.patched.bin'):
        if T(x)>T(K):return f'原版机器码没重烤：{n(x)} 比 {n(K)} 新。先跑 zsh port/gpu/studio.sh'
    f=G/'baked.sha256'
    if not f.exists() or f.read_text()!=hashlib.sha256(K.read_bytes()).hexdigest():return '译文不是照现在这份机器码翻的。先跑 zsh port/gpu/studio.sh'
    for x in (PORT/'xlate/xlate.py',PORT/'xlate/insn.py'):
        if T(x)>T(G/'report.txt'):return f'翻译的规矩改过，没重翻：{n(x)}。先跑 zsh port/gpu/studio.sh'
    C=[*(G/'c').glob('*.c'),*G.glob('tab_*.c')]
    if len(C)<9 or any(T(x)>T(G/'w/xl.a') for x in C):return f'译文 {len(C)} 个文件，没重编。先跑 zsh port/gpu/studio.sh'
    if T(G/'w/xl.a')>T(e):return '重编过，没重链。先跑 zsh port/gpu/link.sh'
    R=[Path(x) for x in re.findall('"(.+)"',(O/'link.rsp').read_text())];S={Path(str(x).replace('\\ ',' ')) for r in R for x in deps((O/'core' if r.parent.name=='core' else O)/(r.stem+'.d')) or []};S=[x for x in S if x.is_relative_to(ROOT) and not {'gen','dl'}&set(x.relative_to(ROOT).parts)]      # 只看真链进去的，夹子里还留着以前的
    if len(S)<300:return f'依赖清单只认出 {len(S)} 个源文件，核不了'
    late=[x for x in S if not x.exists() or T(x)>T(e)]
    if late:return f'{len(late)} 个源文件比程序新，头一个 {n(late[0])}。先跑 zsh port/gpu/link.sh'
    sys.path[:0]=[str(MAIN/'pack')];import metals;D=PORT/'gen/gpu'/os.environ.get('SHADERS','all');k=D/'转.tag';M=metals.metals(MAIN)      # 比内容指纹，all.sh 转的时候记下的；时间会被拷贝带旧
    if not k.exists() or k.read_text()!=metals.mark(MAIN):return '着色器不是照现在的源码转的。先跑 zsh port/gpu/all.sh'
    print(f'程序照现在的源码编的：机器码、译文、{len(S)} 个源文件都核过；着色器 {len(M)} 个源文件也核过');return ''
TRACE=re.compile(rb'/Users/(?!runner/)[\w.-]+|/private/(?:tmp|var)/|@gmail\.com')      # runner 是编译器官方编译机的名字
def stamped(b,said):
    """程序属性里的版本，照 stamp.txt 那一句等长填。said：0.1.4235（e136362b）"""
    import struct;hole='@版号'+'@'*24;n=int(said.split('（')[0].split('.')[2]);w=hole.encode('utf-16le');num=struct.pack('<HHHH',1,0,51966,48879)
    if (b.count(w),b.count(num*2))!=(2,1) or len(said)>len(hole):sys.exit('不打包：程序属性里没有填版号的位置')
    return b.replace(w,said.encode('utf-16le').ljust(len(w),b'\0')).replace(num*2,struct.pack('<HHHH',1,0,0,n)*2)
def sealed(b):
    """程序文件的校验和写进文件头，真入口 gate.c 开门前照着核。算法是 Windows 自己那套，要在别的都填完以后算"""
    import array,struct;b=bytearray(b);at=struct.unpack_from('<I',b,0x3c)[0]+24+64;b[at:at+4]=bytes(4);w=array.array('H',bytes(b[:len(b)&~1]));s=sum(w)+(b[-1] if len(b)&1 else 0)
    while s>>16:s=(s&0xffff)+(s>>16)
    b[at:at+4]=struct.pack('<I',s+len(b));return bytes(b)
def zipped(to=None):
    """出给玩家的压缩包：只装 ship() 那些，里头一层“小航海时代”夹子，资源包另发。包 [放哪]，默认 port/gen/发布/"""
    import hashlib,zipfile;bad=stale()
    if bad:sys.exit('不打包：'+bad)
    dirty=sp.run(['git','-c','core.quotepath=off','status','--porcelain','-uno'],cwd=ROOT,capture_output=True,text=True,check=True).stdout.strip()
    if dirty:sys.exit('不打包：有没提交的改动，版本号对不上内容\n'+dirty[:400])
    # 急修包：BASE=从前放行的那个压缩包。只有程序、版号、着色器用新编的，别的字节全照底子原样装；多出来的不带。主仓那时已经往前走了，不能拿主仓当准
    base=zipfile.ZipFile(os.environ['BASE']) if os.environ.get('BASE') else None;fresh=lambda n:n=='小航海时代.exe' or n=='game/stamp.txt' or '.vk/' in n or n.endswith('.metallib')
    if not base:os.environ['HAILU_FORMAL']='1'
    L={n:p for n,p in ship().items() if n!='骰子.exe'};lost=[n for n,p in L.items() if not p.exists()]
    if base:old={n.split('/',1)[1] for n in base.namelist()};gone=sorted(n for n in L if n not in old and not fresh(n));L={n:p for n,p in L.items() if n in old or fresh(n)};gonner=sorted(n for n in old-set(L) if fresh(n));short=sorted(old-set(L)-set(gonner));kept=[];print('底子里有、这回不收的着色器',len(gonner),'份',[n.rsplit('/',1)[1] for n in gonner][:12])
    if base:print('底子',Path(os.environ['BASE']).name,'不带新冒出来的',len(gone),'个',gone[:6]);lost+=short
    if lost:sys.exit(f'不打包：缺 {len(lost)} 个 '+' '.join(lost[:9]))
    ver=(O/'stamp.txt').read_text().split('（')[0].strip();d=Path(to) if to else PORT/'gen/发布';d.mkdir(parents=True,exist_ok=True);z=d/f'小航海时代-Windows-{ver}.zip';t=z.with_suffix('.part');hit=[]
    with zipfile.ZipFile(t,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as Z:
        for n,p in sorted(L.items()):      # 改动时间照留：游戏凭它认着色器换没换过
            b=p.read_bytes()
            if base and not fresh(n):
                was=base.read('小航海时代/'+n);kept+=[n] if was!=b else [];b=was
            b=sealed(stamped(b,(O/'stamp.txt').read_text().strip())) if n=='小航海时代.exe' else b;m=None if n.startswith(('许可/','game/main/licenses/')) else TRACE.search(b);i=zipfile.ZipInfo.from_file(p.resolve(),'小航海时代/'+n);i.compress_type=zipfile.ZIP_DEFLATED;i.create_system=0;i.external_attr=0;Z.writestr(i,b)      # 许可证上的署名是作者定的，不算
            if m:hit.append((n,m.group()))
    if base:print('照底子换回去的',len(kept),'个',kept[:8])
    if hit:t.unlink();sys.exit(f'不打包：夹带了本机路径或人名 {hit[:5]}')
    with zipfile.ZipFile(t) as Z:I=Z.infolist();assert Z.testzip() is None and len(I)==len(L) and all(i.flag_bits&0x800 or i.filename.isascii() for i in I)
    os.replace(t,z);print(z,f'{z.stat().st_size/1e6:.0f} MB，{len(L)} 个文件，解开 {sum(i.file_size for i in I)/1e6:.0f} MB，SHA-256',hashlib.sha256(z.read_bytes()).hexdigest());return z
FAR='game'                                                  # 真机上在 uw4-gpu 底下
def parcel():
    """资源包只送一回，放在 uw4-gpu/ 底下：走查的几个目录都从上一层认它"""
    top=Path(sp.run(['git','rev-parse','--path-format=absolute','--git-common-dir'],cwd=HERE,capture_output=True,text=True,check=True).stdout.strip()).parent;import res;p=top/'交接/资源包'/res.name(res.load()[0])
    if win.ps(f'(Get-Item {p.name} -EA 0).Length',60)[1].strip()!=str(p.stat().st_size):print('送资源包',p.name,flush=True);sp.run(['scp','-q',*win.SSH,str(p),f'{win.HOST}:{win.FAR}/new.part'],check=True);print(win.ps(f'if((Get-Item new.part).Length -eq {p.stat().st_size}){{[IO.File]::Delete("$pwd\\{p.name}");[IO.File]::Move("$pwd\\new.part","$pwd\\{p.name}");"换上了"}}else{{"没送全"}}',300)[1])      # 先送成另一个文件再顶替：桌面那份和留底都是旧包的硬链接，直接写进去会把它们一起改掉
    return p.name
def push():
    """没变的不送：大小和改动时间没变就当没变；只有改动时间变了的（取回来的着色器回回都是新时间），再比内容。素材两个多 G，压不动，直接流过去解"""
    import json,tarfile
    L=ship();lost=[n for n,p in L.items() if not p.exists()]
    if lost:sys.exit(f'缺 {len(lost)} 个：'+' '.join(lost[:12]))
    k={n:[p.stat().st_size,p.stat().st_mtime_ns] for n,p in L.items()};note=O/'sent.json';was=json.loads(note.read_text()) if note.exists() and win.ps(f'Test-Path {FAR}/小航海时代.exe',60)[1].strip()=='True' else {}
    import hashlib;md=lambda n:hashlib.md5(L[n].read_bytes()).hexdigest();new=[]
    for n in L:
        w=was.get(n,[]);s=w[2] if len(w)>2 else ''
        if w[:2]!=k[n]:s2=md(n);(w[:1]!=k[n][:1] or s!=s2) and new.append(n);s=s2
        k[n].append(s)
    gone=[n for n in was if n not in k]
    parcel()
    if not new and not gone:
        if was:note.write_text(json.dumps(k))
        return
    print(f'要送 {len(new)} 个，{sum(k[n][0] for n in new)/1e6:.0f} MB',flush=True);win.ps(f'mkdir {FAR} -Force|Out-Null',60)
    c=sp.Popen(['ssh',*win.SSH,win.HOST,f'cd /d %USERPROFILE%\\{win.FAR}\\{FAR} && tar --options hdrcharset=UTF-8 -xf -'],stdin=sp.PIPE,stderr=sp.PIPE)
    with tarfile.open(fileobj=c.stdin,mode='w|',format=tarfile.PAX_FORMAT,bufsize=1<<20) as z:
        for n in new:z.add(L[n].resolve(),n)
    c.stdin.close();e=c.stderr.read().decode('gbk','replace')
    if c.wait():sys.exit('没送成：'+e[-600:])
    if gone:
        f=O/'gone.txt';f.write_text('\n'.join(gone));sp.run(['scp','-q',*win.SSH,str(f),f'{win.HOST}:{win.FAR}/{FAR}/gone.txt'],check=True);win.ps(f'cd {FAR};Get-Content gone.txt -Encoding UTF8|%{{Remove-Item -LiteralPath $_ -EA 0}};del gone.txt')
    note.write_text(json.dumps(k));print('送完')
def shut(at=None):
    """关掉这个目录里我自己开着的那个：先请它退，八秒不退就停掉。别的目录里的（走查那份、桌面图标打开的）不碰"""
    return win.ps(f'cd {at or FAR};$q=Get-Process 小航海时代,骰子 -EA 0|?{{(Split-Path $_.Path) -eq "$pwd"}};if($q){{Set-Content {"walk/" if at else ""}remote.txt quit;for($i=0;$i -lt 32 -and @($q|?{{!$_.HasExited}}).Count;$i++){{Start-Sleep -Milliseconds 250}};$q|?{{!$_.HasExited}}|%{{"没自己退，停掉";$_|Stop-Process -Force}}}}',60)[1]
BOX=os.environ.get('BOX','walkbox')                                               # 走查用另一个目录：程序各拷一份，素材是同一套（目录联接）。这边接着改、接着送，不打断它
def go(env,g='Intel',exe='小航海时代'):
    """在那台电脑的桌面上打开整个游戏。远程登录进去的程序看不见桌面，借计划任务拉起来，拉起就删。默认不出声"""
    print(shut(),end="");push();E={'GPU':g,'SILENT':'1','REMOTE':r'%~dp0remote.txt','GAME_HOME':r'%~dp0home',**env};c=O/'go.cmd';v=O/'go.vbs'
    c.write_text('@echo off\r\nchcp 65001>nul\r\ncd /d %~dp0\r\n'+''.join(f'set "{a}={b}"\r\n' for a,b in E.items() if b!='')+f'"{exe}.exe" > run.log 2>&1\r\n>>run.log echo 退出 %errorlevel%\r\n',newline='')
    v.write_text('CreateObject("WScript.Shell").Run Chr(34) & Replace(WScript.ScriptFullName,".vbs",".cmd") & Chr(34),0,True\r\n',newline='');sp.run(['scp','-q',*win.SSH,str(c),str(v),f'{win.HOST}:{win.FAR}/{FAR}/'],check=True)
    return win.ps(f'cd {FAR};del run.log,remote.txt -EA 0;$v="$pwd\\go.vbs";schtasks /create /tn uw4game /tr "wscript.exe $v" /sc once /st 23:59 /it /f 2>&1|Out-Null;schtasks /run /tn uw4game|Out-Null;Start-Sleep {os.environ.get("NAP","20")};schtasks /delete /tn uw4game /f|Out-Null;Get-Content run.log -Encoding UTF8 -Tail {os.environ.get("TAIL","60")}',300)[1]
def tell(lines,wait=60):
    """遥控几句，等它做完；shot 的图取回来存成 PNG。返回这一段日志"""
    from PIL import Image
    import time
    f=O/'remote.txt';f.write_text('\n'.join(lines)+'\n');sp.run(['scp','-q',*win.SSH,str(f),f'{win.HOST}:{win.FAR}/{FAR}/r.tmp'],check=True)
    old=''.join(f'del game/main/coasts/sailing/{l.split()[1]} -EA 0;' for l in lines if l.startswith('shot '))      # 上回的同名图先删：这回没拍成时，别把旧图当新的取回来
    r=win.ps(f'cd {FAR};{old}$k=@(Select-String -Path run.log -Pattern "做完" -Encoding UTF8).Count;$n=@(Get-Content run.log -Encoding UTF8).Count;move r.tmp remote.txt -Force;for($i=0;$i -lt {int(wait*4)};$i++){{Start-Sleep -Milliseconds 250;if(@(Select-String -Path run.log -Pattern "做完" -Encoding UTF8).Count -gt $k){{break}};if(!(Get-Process 小航海时代,骰子 -EA 0)){{"没在跑了";break}}}};Get-Content run.log -Encoding UTF8|Select -Skip $n|Select -Last 80',wait+60)[1]
    S=[l.split()[1] for l in lines if l.startswith('shot ')]
    for n in S:
        p=O/'shots';p.mkdir(exist_ok=True);q=p/n;q.unlink(missing_ok=True);sp.run(['scp','-q',*win.SSH,f'{win.HOST}:{win.FAR}/{FAR}/game/main/coasts/sailing/{n}',str(q)])
        if q.exists():
            b=q.read_bytes();w,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');Image.frombytes('RGB',(w,h),b[8:],'raw','BGRX').save(p/(n+'.png'));q.unlink();r+=f'\n图 {p/(n+".png")} {w}x{h}'
    return '\n'.join(l for l in r.split('\n') if not re.match(r'GPU_BUDGET|LENS97|STEP |SHOW |TICK |FRAME |RESOLUTION|\[dm\] (\[(longframe|nvn)|audio:)',l.lstrip()))
if __name__=='__main__' and sys.argv[1]=='开':print(go(dict(x.split('=',1) for x in os.environ.get('SCENE','').split('|') if x),*sys.argv[2:4]));sys.exit()
if __name__=='__main__' and sys.argv[1]=='关':print(shut());sys.exit()
def qa():
    """main/ 里各处的走查脚本，摆法不变"""
    import tarfile;t=O/'qa.tgz'
    with tarfile.open(t,'w:gz') as z:
        for f in [MAIN/'coasts/sailing/townwalk.py',*MAIN.glob('play/*/qa/*.py'),*MAIN.glob('figure/qa/*.py'),MAIN/'qa/长跑/soak.py',MAIN/'qa/认行.py',MAIN/'qa/红字.py',*(MAIN/'qa/运河').glob('*.py'),*(MAIN/'qa/海图').glob('*.py'),*(MAIN/'qa/修这批').glob('*.py'),*(MAIN/'qa/停泊').glob('*.py'),*(MAIN/'qa/拖船').glob('*.py'),*(MAIN/'qa/捏船').glob('*.py'),*(MAIN/'qa/捏船/图纸').glob('*.ship'),MAIN/'ui/logbook/art/paper.jpg',*MAIN.glob('play/cheat/qa/*.py'),*MAIN.glob('play/landmark/*.h'),MAIN/'qa/长跑/城里存.py',MAIN/'qa/长跑/卡不卡.py',MAIN/'qa/长跑/翻船.py',MAIN/'qa/输入/删存档.py',MAIN/'qa/输入/右键.py',MAIN/'qa/输入/喂.m',MAIN/'qa/长跑/换画.m',*MAIN.glob('play/shells/*.h'),*MAIN.glob('towns/ports/coast/qa/session.py'),*(p for p in (MAIN/'towns/ports/atlas/cases/P59').rglob('*') if p.is_file()),*(ROOT/'交接/创新/新船型/工具').glob('*.py')]:z.add(f,str(f.relative_to(ROOT)))
    return t
def walk(args,g='Intel',env={},wait=100,run='walkwin.py'):
    """走查：townwalk.py 原样搬过去在那边的桌面里跑，回来看它的话。wait 秒内没走完就先回来，再用 走着 看"""
    push();win.ps(f'mkdir {BOX} -Force|Out-Null;cd {BOX};Get-CimInstance Win32_Process -Filter "Name=\'python.exe\'"|?{{$_.CommandLine -match \'[\\\\/]{BOX}[\\\\/]\'}}|%{{Stop-Process -Id $_.ProcessId -Force}}',60);print(shut(BOX),end="")
    win.ps(f'Copy-Item {FAR}/*.exe,{FAR}/*.dll {BOX}/ -Force;if(!(Test-Path {BOX}/game)){{cmd /c mklink /J {BOX}\\game {FAR}\\game|Out-Null}}',60);E={'GPU':g,'PYTHONUTF8':'1','WALK_DIR':r'%~dp0walk',**env};c=O/'walk.cmd';v=O/'walk.vbs'
    c.write_text('@echo off\r\nchcp 65001>nul\r\ncd /d %~dp0\r\n'+''.join(f'set "{a}={b}"\r\n' for a,b in E.items() if b!='')+f'python -B "%~dp0{run}" {" ".join(args)} > walk.log 2>&1\r\n',newline='');v.write_text('CreateObject("WScript.Shell").Run Chr(34) & Replace(WScript.ScriptFullName,".vbs",".cmd") & Chr(34),0,True\r\n',newline='')
    sp.run(['scp','-q',*win.SSH,str(c),str(v),str(HERE/'walkwin.py'),str(MAIN/'coasts/sailing/townwalk.py'),str(HERE/'same.py'),*[str(HERE/n) for n in('runwin.py','runwin_.py','savewin.py','lookwin.py','swapread.py','leave.py','bringwin.py','carrywin.py','seatwin.py','stormwin.py','newwin.py','shipswin.py','tapwin.py','freshwin.py','oldwin.py')],str(qa()),f'{win.HOST}:{win.FAR}/{BOX}/'],check=True)
    win.ps(f'cd {BOX};Remove-Item src -Recurse -Force -EA 0;mkdir src|Out-Null;tar xzf qa.tgz -C src;Remove-Item walk -Recurse -Force -EA 0;del walk.log -EA 0;$v="$pwd\\walk.vbs";schtasks /create /tn uw4walk /tr "wscript.exe $v" /sc once /st 23:59 /it /f 2>&1|Out-Null;schtasks /run /tn uw4walk|Out-Null;Start-Sleep 3;schtasks /delete /tn uw4walk /f|Out-Null',60);return walking(wait)
def album(name,n,cols=4):
    """把 album 拍的取回来拼一张"""
    from PIL import Image
    D=O/'shots';D.mkdir(exist_ok=True);at=f'{win.HOST}:{win.FAR}/{FAR}/game/main/coasts/sailing';got=[]
    sp.run(['scp','-q','-C',*win.SSH,*[f'{at}/{name}{i}' for i in range(n)],str(D)],stderr=sp.DEVNULL)
    for i in range(n):
        q=D/f'{name}{i}'
        if q.exists():b=q.read_bytes();w,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');Image.frombytes('RGB',(w,h),b[8:],'raw','BGRX').save(str(q)+'.png');q.unlink();got.append(q.name)
    win.ps(f'del {FAR}/game/main/coasts/sailing/{name}?,{FAR}/game/main/coasts/sailing/{name}?? -EA 0');sp.run([sys.executable,str(HERE/'sheet.py'),str(D/f'{name}.png'),str(cols),*got]);return str(D/f'{name}.png'),len(got)
def pics(where,cols=6,most=48):
    """走查存下的小图取回来拼一张。where：walkbox 里的目录名"""
    from PIL import Image
    D=O/'shots'/where;import shutil;shutil.rmtree(D,ignore_errors=True);sp.run(['scp','-q','-r','-C',*win.SSH,f'{win.HOST}:{win.FAR}/{BOX}/{where}',str(D)],check=True);L=sorted(D.glob('*.jpg'));R=[]
    for k in range(0,len(L),most):
        I=[Image.open(p) for p in L[k:k+most]];w=1800//cols;h=round(w*I[0].height/I[0].width);o=Image.new('RGB',(1800,h*(-(-len(I)//cols))))
        for i,p in enumerate(I):o.paste(p.resize((w,h)),(i%cols*w,i//cols*h))
        o.save(q:=O/'shots'/f'{where}-{k//most}.png');R.append(str(q))
    return R
if __name__=='__main__' and sys.argv[1]=='图':print(*pics(*sys.argv[2:3]),sep='\n');sys.exit()
def ask(lines):f=O/'r.tmp';f.write_text('\n'.join(lines)+'\n');sp.run(['scp','-q',*win.SSH,str(f),f'{win.HOST}:{win.FAR}/{BOX}/walk/r.tmp'],check=True);win.ps(f'move {BOX}/walk/r.tmp {BOX}/walk/remote.txt -Force')
if __name__=='__main__' and sys.argv[1]=='拍':ask([f'album {sys.argv[2]} {sys.argv[3]} {sys.argv[4]}']);sys.exit()
if __name__=='__main__' and sys.argv[1]=='取':print(*album(sys.argv[2],int(sys.argv[3]),int(sys.argv[4]) if len(sys.argv)>4 else 4));sys.exit()
def shapes():
    """走查时遇到的计算程序是几乘几一组，并进随包的那份：玩家头一次打开就能照单子全先编好"""
    was=set((HERE/'shapes.txt').read_text().split('\n')) if (HERE/'shapes.txt').exists() else set();n=len(was)
    for at in('home','../walkbox/home','fresh3','game/main/coasts/sailing'):was|=set(win.ps(f'Get-Content {FAR}/{at}/shapes.txt -EA 0')[1].replace('\r','').split('\n'))
    was-={''};was={l for l in was if not any(m.startswith(l+' ') for m in was)};      # 少一个数的是旧写法
    (HERE/'shapes.txt').write_text('\n'.join(sorted(was))+'\n');print('形状',n,'→',len(was))
if __name__=='__main__' and sys.argv[1]=='形状':shapes();sys.exit()
def walking(wait=1):
    return win.ps(f'cd {BOX};for($i=0;$i -lt {int(wait)};$i++){{if(Select-String -Path walk.log -Pattern "走完|^Traceback|^SyntaxError" -Encoding UTF8 -EA 0){{break}};Start-Sleep 1}};Get-Content walk.log -Encoding UTF8 -Tail 40;"---- 日志里的红字";Get-Content walk/log.txt -Encoding UTF8|?{{$_ -notmatch "^FRAME" -and $_ -match "\\[崩|\\[显卡|出错|缺图|缺字|没转好|missing|error|CRASH|没有"}}|Select -First 14',wait+60)[1]
if __name__=='__main__' and sys.argv[1]=='走':print(walk(sys.argv[2:],os.environ.get('G','Intel'),dict(x.split('=',1) for x in os.environ.get('SCENE','').split('|') if x),float(os.environ.get('WAIT','70'))));sys.exit()
if __name__=='__main__' and sys.argv[1]=='专项':print(walk(sys.argv[2:],os.environ.get('G','Intel'),dict(x.split('=',1) for x in os.environ.get('SCENE','').split('|') if x),float(os.environ.get('WAIT','70')),'runwin.py'));sys.exit()
if __name__=='__main__' and sys.argv[1]=='存读':print(walk(sys.argv[2:] or ['out'],os.environ.get('G','Intel'),{},float(os.environ.get('WAIT','70')),'savewin.py'));sys.exit()
if __name__=='__main__' and sys.argv[1]=='导入':print(walk(['daoru',*sys.argv[2:]],'Intel',{},float(os.environ.get('WAIT','200')),'bringwin.py'));sys.exit()
if __name__=='__main__' and sys.argv[1]=='搬':print(walk(['ban'],'Intel',{},float(os.environ.get('WAIT','120')),'carrywin.py'));sys.exit()
if __name__=='__main__' and sys.argv[1]=='连开':print(walk(['lian',sys.argv[2]],'Intel',{},float(os.environ.get('WAIT','200')),'stormwin.py'));sys.exit()
if __name__=='__main__' and sys.argv[1]=='走着':print(walking(float(os.environ.get('WAIT','1'))));sys.exit()
if __name__=='__main__' and sys.argv[1]=='说':print(tell(sys.argv[2:],float(os.environ.get('WAIT','60'))));sys.exit()
if __name__=='__main__' and sys.argv[1]=='装':install();sys.exit()
if __name__=='__main__' and sys.argv[1]=='包':zipped(*sys.argv[2:3]);sys.exit()
if __name__=='__main__' and sys.argv[1]=='送':push();sys.exit()
if __name__=='__main__':sys.exit(not (dice() if sys.argv[1]=='骰子' else link() if sys.argv[1]=='链' else build(set(sys.argv[2:]))))
