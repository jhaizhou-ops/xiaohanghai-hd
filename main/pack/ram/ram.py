"""内存账：真开游戏走一遍，量每个场景占多少、谁占的。
用法：ram.py 量 <输出目录> [城 海战 单挑 群战 奥义 …]   不写就全走一遍，几条路线同时开，约 2 分钟。先 ./main-build all
      ram.py 账 <输出目录> [场景] [now|peak]              打印总表；给了场景就打印这一个场景的细账
平时值是站定以后量的，最高点是这个场景里（含切进来的那一下）的最大值。数是系统判断该不该杀掉应用的那个“占用”，不是硬盘大小，也不含映射的文件。
每块显存、每块 64 KB 以上的内存都查得到是谁要的；查不到的列在“零碎和系统”。游戏本身不用改，记账件 ram.m 只在这里挂上去。"""
import collections,json,os,re,shutil,subprocess as sp,sys,time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
HERE=Path(__file__).resolve().parent;MAIN=HERE.parents[1];SAIL=MAIN/'coasts/sailing';sys.path.insert(0,str(SAIL))
def variant(out):
    """单挑和群战要贴上有提督的敌船再掷骰子，十次中一次，等不起。另编一份只用来量的程序：$RAM_MELEE 是 0 单挑、1 五组群战，海战开打几秒后直接演，人用原版名册里的。源码不动，编译器看到的是换过几行的副本。"""
    made=SAIL/'build/bin';exe=made/'world.dice'      # 和 world 放一起：挪到别处会找不到界面的图
    if exe.exists() and exe.stat().st_mtime>max((made/'world').stat().st_mtime,Path(__file__).stat().st_mtime):return exe
    G='getenv("RAM_MELEE")';swap={
     'solorules105.inc':[('const int mode=melee_call(',f'const int mode={G}?atoi({G}):melee_call(')],
     'stage105.inc':[('   if(s.called)return true;\n',f'   if({G}&&!s.called&&sea.frame105>500&&s.enter.crew[0]>=0)g.dare105(0,1);\n   if(s.called)return true;\n')],
     'solo105.inc':[(' if(!met97){alone105();return;}',f' if(!met97||{G}){{alone105();return;}}'),('a.any=a.hands[0].hp>0&&a.lord.hp>0;',f'if({G}&&atoi({G}))for(int i:{{1,2,3,4,5}}){{a.hands.push_back(roster105[i]);a.hands.back().post=7;a.hands.back().berth=3+i;}}if(getenv("RAM_ART"))a.hands[0].quick=a.lord.quick=999;a.any=a.hands[0].hp>0&&a.lord.hp>0;')]}
    roots=[]
    for n,R in swap.items():
        t=(MAIN/n).read_text()
        for a,b in R:assert t.count(a)==1,(n,a);t=t.replace(a,b)
        (out/n).write_text(t);roots.append(dict(type='file',name=str(MAIN/n),**{'external-contents':str(out/n)}))
    (out/'dice.yaml').write_text(json.dumps(dict(version=0,roots=roots)))
    P=[x for q in (SAIL/'source',MAIN,MAIN/'ui/logbook',SAIL/'build') for x in ('-iquote',str(q))];N=[p.stem for p in made.glob('sea_*.o')]+['ocean']
    R=[sp.Popen(['clang++','-std=c++17','-O1','-w','-fobjc-arc','-DVOYAGE97=1',*P,'-ivfsoverlay',str(out/'dice.yaml'),'-c',str(MAIN/f'{n}.mm'),'-o',str(out/f'{n}.o')],cwd=MAIN) for n in N];assert not any([x.wait() for x in R]),'编不过'
    link=re.search(r"frames=(\[.*?\])\n",(SAIL/'build.py').read_text(),re.S)[1];frames=eval(link)
    sp.run(['clang++',*frames,'-lcompression','-lz','-lc++',*[str(out/f'{n}.o') for n in N],str(made/'instruments.o'),'bin/melee.o','bin/melee_scene.o','kernel/host/town.o','-o',str(exe)],cwd=MAIN,check=True);return exe
class Run:
    """一条路线：一个程序，一个目录"""
    def __init__(s,out,lib,**env):
        import townwalk as T
        s.dir=out;shutil.rmtree(out,ignore_errors=True);out.mkdir(parents=True);real=sp.Popen
        def start(a,**k):
            if a==['bin/world']:a=[str(env.get('EXE') or os.environ.get('RAM_EXE') or 'bin/world')];k['env']=dict({x:y for x,y in k['env'].items() if x!='TOWN_TEST' and env.get(x,1) is not None},DYLD_INSERT_LIBRARIES=str(lib),RAM=str(out),**{x:y for x,y in env.items() if y is not None})
            return real(a,**k)
        T.sp=type('sp',(),dict(vars(sp),Popen=staticmethod(start)));s.T=T;s.g=T.Game(out,2)
    def say(s,*l):
        f=s.dir/'cmd'
        while f.exists():time.sleep(.01)
        t=s.dir/'cmd.part';t.write_text('\n'.join(l)+'\n');t.rename(f)
    def scene(s,n):s.last=n;s.say('scene '+n)
    def snap(s,rest=2.5,name=None):
        time.sleep(rest);s.say('snap');time.sleep(.6);n=s.last
        with (s.dir/f'{n}.vm').open('w') as f:sp.run(['vmmap','--summary',str(s.g.p.pid)],stdout=f,stderr=sp.DEVNULL)      # 用完没还给系统的空内存，只有它看得到
    def relief(s):s.say('relief');time.sleep(.5)                 # 试一下：用完的空内存叫系统收走，能省多少
    def key(s,code,ch):s.say(f'key {code} {ch}')
    def close(s):s.g.close()
def town(out,lib):
    r=Run(out,lib,STREAM_LOG='1');g=r.g;w=r.T.Walk(g)
    try:
        g.wait('TOWN awake',0,60);r.scene('海上');r.snap(4);r.relief();at=len(g.log());r.key(36,'~');time.sleep(1.5)
        r.scene('进城');r.key(35,'p');r.T.arrive(g,50,at);r.scene('街上');r.snap(3);g.shot(out/'街上.png')
        r.scene('广场');g.tap('A',1.5);r.snap();g.shot(out/'广场.png');g.tap('B',1.2)
        r.scene('造船厂');w.tap('Right',t=.9);g.shot(out/'选造船厂.png');g.tap('A',2);r.snap(3);g.shot(out/'造船厂.png');g.tap('B',1.5);g.tap('B',1)
        r.scene('逛过以后的街上');r.snap(3);at=len(g.log());g.shot(out/'逛过.png')
        w.to(r.T.QUAY,'Right','Down');r.scene('翻开码头');at=len(g.log())
        while '[厅堂] 翻开码头' not in g.log()[at:]:g.tap('A',.5)      # 有话先点完
        g.wait('SEA raised',at,20)                              # 站着不走：海在后台造
        r.snap(2);g.shot(out/'码头.png');r.scene('出港')
        while '[出海] 离开' not in g.log()[at:]:g.tap('A',.4);g.wait('TOWN asleep',at,20);time.sleep(2.5);r.scene('回到海上');r.snap(6);r.relief()
    finally:r.close()
def shops(out,lib):
    """逛店：酒馆喝一杯、请女招待（换好几幅整屏的画），再去交易所，回街上"""
    r=Run(out,lib);g=r.g;w=r.T.Walk(g)
    try:
        g.wait('TOWN awake',0,60);at=len(g.log());time.sleep(3);r.key(36,'~');time.sleep(1.5);r.key(35,'p');r.T.arrive(g,50,at);r.scene('街上');r.snap(3)
        w.to(5,'Left');g.tap('A',2);r.scene('酒馆');r.snap(3);g.shot(out/'酒馆.png')
        for i in range(7):g.tap('A',1);g.shot(out/f'酒馆{i}.png')
        r.scene('喝过几杯');r.snap(3)
        for _ in range(5):g.tap('B',.8)
        w.to(2,'Right','Down','Right');g.tap('A',2);r.scene('交易所');g.tap('A',1);r.snap(3);g.shot(out/'交易所.png')
        for _ in range(4):g.tap('B',.8)
        r.scene('逛过两家的街上');r.snap(3);g.shot(out/'街上.png')
    finally:r.close()
def fight(out,lib,mode,title=None,**more):
    r=Run(out,lib,**more,EXE=str(variant(out.parent)),RAM_MELEE=str(mode),WORLD_TEST='1',TEST_ENCOUNTER='1',DEST='47',AT_ANCHOR=None,DUEL_DEMO='1',STREAM_LOG='1',BATTLE_SECONDS='150');g=r.g;name=title or ('单挑','五组群战')[mode]
    try:
        r.scene('遇敌前的海上');g.wait('BATTLE97 opened',0,120);r.scene('海战');r.snap(3);g.wait('SOLO105 ready',0,60);r.scene(name);r.snap(6)
        end=time.monotonic()+40                                # 打到收场；奥义、换对手时的高点都记在最高里
        while time.monotonic()<end and not re.search(r'SOLO105 mode=\d opened',g.log()) and g.p.poll() is None:time.sleep(.3)
        if g.p.poll() is None:r.scene('打完回到海战');r.snap(3);r.relief()
    finally:
        if g.p.poll() is None:r.close()
ROUTES={'城':town,'逛店':shops,'单挑':lambda o,l:fight(o,l,0),'群战':lambda o,l:fight(o,l,1),
        '奥义':lambda o,l:fight(o,l,0,'奥义',SOLO_ME='3',SOLO_FOE='33',RAM_ART='1')}      # 运气拉满，差不多招招奥义
for i in range(38):                                          # 奥义13：只看 13 号那一部，由敌方放。编号照 melee/show.mm 的 figure
    if 0x22D39EF67A>>i&1:ROUTES[f'奥义{i}']=lambda o,l,i=i:fight(o,l,0,'奥义',SOLO_ME='7',SOLO_FOE=str(i),RAM_ART='1')
# ———— 看账
PASS=re.compile(r'^(pack_|air_texture|file_texture|town_pack|town_keep|crowdSheet|keep|tex|put|heap|pages|upload|buffer|image|operator new|std::|__|_?malloc|_?calloc|_?realloc|NSData|-\[|\+\[|invocation|block_|0x|dispatch|rom_|void std|.*::__)|allocat',re.I)
def names(out):
    L=[l.split('\t') for l in (out/'symbols').read_text(errors='replace').splitlines()];q=sp.run(['c++filt'],input='\n'.join(x[2] for x in L),capture_output=True,text=True).stdout.split('\n')
    return {x[0]:(x[1],re.sub(r'\(.*','',n) if n[:1] not in '-+_' else n,x[2]) for x,n in zip(L,q)}
# 谁的：看这个函数编在哪个 .o 里
def owners():
    G='kernel/host/gen/';B='coasts/sailing/build/bin/';P=[('模拟层',MAIN.glob(G+'obj/**/*.o')),('城镇',MAIN.glob(G+'obj/host/town.m.o')),('界面',[p for n in ('bridge.c','pages.m','sealink.m','pen.m') for p in MAIN.glob(G+f'obj/host/{n}.o')]+[MAIN/(B+'instruments.o')]),('海',MAIN.glob(B+'sea_*.o')),('海',[MAIN/(B+'ocean.o')]),('白刃战',[MAIN/'bin/melee.o',MAIN/'bin/melee_scene.o'])];O={}
    for who,fs in P:
        for f in fs:
            for l in sp.run(['nm','-U','-j',str(f)],capture_output=True,text=True,errors='replace').stdout.split('\n'):O[l.strip().removeprefix('_') if l[:1]=='_' else l.strip()]=who
    return O
def load(f):
    L=f.read_text(errors='replace').splitlines();h=dict(zip(L[0].split()[::2],map(int,L[0].split()[1::2])));I=[]
    for l in L[1:]:
        k,n,w,a=l.split('\t');I.append((int(k),int(n),w,a.split()))
    return h,I
def book(out,f):
    h,I=load(f);sym=names(out);G=collections.defaultdict(lambda:[0,0,collections.Counter()])
    for k,n,w,s in I:
        t=[sym.get(a,('?',a,a)) for a in s];mine=[n for m,n,_ in t if m.startswith(('world','ocean'))];who=next((x for x in mine if not PASS.search(x)),mine[0] if mine else next((f'〔{m}〕{n}' for m,n,_ in t if not re.search(r'malloc|libsystem',m)),'?'))
        q=G[who,k];q[0]+=n;q[1]+=1;q[2][w]+=n
    return h,G
def tally(d,f,O):
    """一个场景按归属汇总，MB。查得到的归到人；显卡实占比查得到的多出来的、内存里零碎的，单列"""
    h,I=load(f);sym=names(d);T=collections.Counter();card=0;film={}
    for k,n,w,s in I:
        if k==6:
            if w.startswith('视频图'):film[w]=n               # 一张图包了两层，按编号只算一遍
            continue                                         # 借来的，本主那边已经算过
        raw=[x for x in (sym.get(a) for a in s) if x]
        if any('vtRemoteDecoder' in x[1] for x in raw):continue      # 解码器寄来的视频图：Mac 不记在我们头上，手机记，下面单加
        own=[O[x[2]] for x in raw if x[0].startswith(('world','ocean')) and x[2] in O]
        who=own[0] if own else '上屏用的画布' if any('IOSurface' in x[1] for x in raw) else '界面' if any('PilotHUD' in x[1] or 'FrayHUD' in x[1] for x in raw) else '系统库'
        if who=='海' and any('HUD' in x[1] for x in raw):who='界面'
        if who=='海' and any('attle' in x[1] or re.search(r'84|85|88|Beast|Duel',x[1]) for x in raw):who='海战'
        T[who]+=n;card+=n if k<4 else 0
    # 手机口径：程序总数－显卡驱动多留的－原版代码＋视频图。别拿“普通内存＋Metal 自报”相加：处理器和显卡共用的缓冲两边各记一次，会多算 60–200。驱动多留的＝系统记的显存账－Metal 自报（扣掉共享画面）。Mac 的驱动另按显卡核数留一份（最小程序里每核 4.5 MB，用到大栈的计算每核 30 多 MB，闲下来自己还），
    # 40 核和 80 核能差几百兆，手机只有几个核，不算；原版代码手机上直接映射，也不算
    phone=0
    if h.get('metal'):
        code=sum(n for k,n,w,s in I if any(sym.get(a,('','',''))[1] in('load_modules','map_image') for a in s))
        lent=sum(n for k,n,_,_ in I if k==6);extra=max(0,h['graphics']-max(0,h['metal']-lent));real=h['total']-extra;T['驱动按核数留的']=extra;phone=real-code+sum(film.values())      # 视频图在测试手机（iPhone 17 Pro Max）上验过，算我们的，每格大小和 Mac 一样，见 pack/phone/。 共享画面（画布、视频解出来的图）在普通内存里算过一次，Metal 又按包了几层各报一次，扣掉
    vm=f.with_suffix('.vm');E=sum(float(m[1])*{'K':1e3,'M':1e6,'G':1e9}[m[2]]*1.048 for m in re.finditer(r'(?m)^Malloc \w+ \(empty\) +\S+ +\S+ +([\d.]+)([KMG])',vm.read_text())) if vm.exists() else 0
    if E:T['用完没还系统的']=E
    T['零碎']=h['total']-sum(T.values());T['视频图']=sum(film.values());return h['total'],phone,T
if __name__=='__main__':
    out=Path(sys.argv[2]).resolve()
    if sys.argv[1]=='量':
        out.mkdir(parents=True,exist_ok=True);lib=out/'ram.dylib';sp.run(['clang','-O2','-fobjc-arc','-w','-dynamiclib',HERE/'ram.m',*[x for f in ('AppKit','Metal','QuartzCore','IOSurface') for x in ('-framework',f)],'-o',lib],check=True)
        variant(out);W=[sp.Popen([sys.executable,'-B',__file__,'走',out,n],env=dict(os.environ,RAM_NTH=str(i))) for i,n in enumerate(sys.argv[3:] or list(ROUTES)[:4])];sys.exit(any([w.wait() for w in W]))
    elif sys.argv[1]=='走':ROUTES[sys.argv[3]](out/sys.argv[3],out/'ram.dylib')
    else:
        kinds={1:'贴图',2:'缓冲',3:'显存堆',4:'内存',5:'直接向系统要',6:'共享画面'};D=sorted({p.parent for p in out.rglob('*.now')}|{p.parent for p in out.rglob('*.peak')})
        if len(sys.argv)<4:
            for d in D:
                print(d.name)
                S=[l.split('\t') for l in (d/'series').read_text().splitlines()];order=list(dict.fromkeys(x[2] for x in S if len(x)==3))
                for n in order:
                    now=d/f'{n}.now';v=[int(x[1]) for x in S if len(x)==3 and x[2]==n];print(f'  {n}：平时 {load(now)[0]["total"]/1e6 if now.exists() else float("nan"):.0f} MB，最高 {max(v)/1e6:.0f} MB')
            O=owners();C=['模拟层','上屏用的画布','海','海战','城镇','白刃战','界面','驱动按核数留的','用完没还系统的','系统库','零碎','视频图'];print('\n| 场景 | 手机口径 | 手机口径最高 | 这台合计 | '+' | '.join(C)+' |\n|'+'---|'*(len(C)+4))
            for d in D:
                for f in sorted(d.glob('*.now'),key=lambda p:p.stat().st_mtime)+[f for f in d.glob('*.peak') if f.stem in('进城','出港')]:
                    t,ph,T=tally(d,f,O);top=f.with_suffix('.peak');hi=max(ph,tally(d,top,O)[1]) if top.exists() else ph;print(f'| {f.stem}{"（最高）" if f.suffix==".peak" else ""} | {ph/1e6:.0f} | {hi/1e6:.0f} | {t/1e6:.0f} | '+' | '.join(f'{T[c]/1e6:.0f}' if T[c]>5e5 or T[c]<-5e5 else '-' for c in C)+' |')
        else:
            kind=sys.argv[4] if len(sys.argv)>4 else 'now'
            for d in D:
                f=d/f'{sys.argv[3]}.{kind}'
                if not f.exists():continue
                h,G=book(d,f);print(d.name,f.name,{k:round(v/1e6) for k,v in h.items()},'查得到',round(sum(v[0] for v in G.values())/1e6))
                for (w,k),v in sorted(G.items(),key=lambda x:-x[1][0])[:40]:print(f'{v[0]/1e6:8.1f} MB {v[1]:5} 块 {kinds[k]:6} {w[:80]:80} {"；".join(f"{a or "-"} {b/1e6:.0f}" for a,b in v[2].most_common(3))[:150]}')
