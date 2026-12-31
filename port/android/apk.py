#!/usr/bin/env python3
"""打包、装、开。apk.py 包 ｜ 正式 [试签｜急修] ｜ 建钥匙 ｜ 装 [哪个.apk] ｜ 资源 某某.hailu（把资源包直接送进机器，省得每次在页面上导入） ｜ 开 [名字=值…] ｜ 说 "tap .5 .5" "wait 2" "shot 名" … ｜ 看 [行数] ｜ 关
app 里是程序、着色器、常改的素材；大的在资源包里，头一次打开时导入（交接/分包.md）。现在的素材和冻住那版不一样的，打包时自动装进来盖住它。
不用 Gradle：aapt2、javac、d8、apksigner 一趟下来几秒。“包”用这台电脑自带的测试签名、开着调试，只给自己测；
“正式”是发给玩家的：关掉调试，用正式钥匙，只从主线打，见 release()。“正式 试签”不查这几样、拿测试签名签，只为验正式包的行为"""
import hashlib,os,re,shutil,subprocess as sp,sys,time,zipfile
from pathlib import Path
from importlib.util import spec_from_file_location as sf,module_from_spec as mf
os.environ.update(SHADERS='low',SPLIT='1')              # 安卓的着色器单出一套，不用 64 位整数（port/gpu/air.py 的 SPLIT）
HERE=Path(__file__).resolve().parent;q=sf('a_gpu',HERE/'gpu.py');U=mf(q);q.loader.exec_module(U);C=U.C;MAIN=C.MAIN;PORT=C.PORT;O=C.GEN/'apk';T=C.tools;BRING=PORT.parent/'素材'      # 素材/：编译用零件里带来的，app 该带的那些素材；有它就不从仓库里现比
APP='com.example.xhh';ME=f'/data/data/{APP}/files';NAME='小航海时代';TRY='测试·'+NAME      # TRY：测试包在桌面上的名字
ADB=[T.ADB,'-s',os.environ.get('EMU','emulator-5580')]
def adb(*a,**k):return sp.run([*ADB,*a],capture_output=True,text=True,errors='replace',**k).stdout
def su(c):return adb('shell',c)                             # 模拟器的 adb 已经是 root（见 root）
def root():
    if 'uid=0' not in adb('shell','id'):adb('root');sp.run([*ADB,'wait-for-device'],check=True);time.sleep(1)
zipfile.ZIP64_LIMIT=0xfffffff0                             # Python 过 2 GB 就要换新格式，安卓不认；老格式本来到 4 GB
def base(D,manifest,out,debug=True):
    """清单和图标编成的那个小包。开着调试的，外头能往里塞开关、能进它的夹子，不许发出去；桌面上的名字带“测试”，图标压一条红带子，一眼认得出"""
    n,v=C.load('a_stamp',MAIN/'app/stamp.py').stamp();res=D/'res/mipmap-xxxhdpi';res.mkdir(parents=True);from PIL import Image;i=Image.open(MAIN/'app/icon/AppIcon.appiconset/icon.png').convert('RGB').resize((192,192),Image.LANCZOS)
    if debug:
        from PIL import ImageDraw,ImageFont
        d=ImageDraw.Draw(i);d.rectangle((0,118,192,170),fill=(176,24,20));d.text((96,144),'测 试',(255,255,255),ImageFont.truetype(str(MAIN/'towns/navigation/fonts/LXGWWenKaiScreen.ttf'),42),'mm')
        t=Path(manifest).read_text();assert t.count(f'android:label="{NAME}"')==1;manifest=C.write(D/'测试.xml',t.replace(f'android:label="{NAME}"',f'android:label="{TRY}"'))
    i.save(res/'icon.png')
    for c in(['compile','--dir',D/'res','-o',D/'res.zip'],['link','-I',T.JAR,'--manifest',manifest,'--version-code',n,'--version-name',v,'--replace-version',*(['--debug-mode'] if debug else []),'-o',out,D/'res.zip']):sp.run(list(map(str,[T.BT/f'aapt2{T.X}',*c])),check=True)
KEY=Path.home()/'release-keys/release.keystore';ALIAS='hailu';CERT=os.environ.get('SIGN_CERT','没设');RING=('release','android-keystore')      # 正式钥匙放在版本库外头；口令在 Mac 的钥匙串里（账户、服务），哪个文件里都不写。丢了就再也不能给老玩家更新。CERT：证书指纹的开头，不是秘密，作者 2026-12-26 点头建的就是这把
def forge():
    """建那把正式钥匙，一辈子只建一次。口令当场随机出，直接进钥匙串，不打印、不过命令行"""
    import secrets
    if KEY.exists():sys.exit(f'已经有了：{KEY}。绝不重建，换了钥匙老玩家就更新不了')
    if not sp.run(['security','find-generic-password','-a',RING[0],'-s',RING[1]],capture_output=True).returncode:sys.exit('钥匙串里已经有口令，钥匙文件却不在：先找回文件，别重建')
    pw=secrets.token_hex(24);sp.run(['security','-i'],input=f'add-generic-password -a {RING[0]} -s {RING[1]} -w {pw}\n',text=True,capture_output=True,check=True);assert sp.run(['security','find-generic-password','-a',RING[0],'-s',RING[1],'-w'],capture_output=True,text=True).stdout.strip()==pw,'口令没存进钥匙串，没有建钥匙'
    KEY.parent.mkdir(mode=0o700,exist_ok=True);sp.run([T.java('keytool'),'-genkeypair','-keystore',str(KEY),'-storetype','PKCS12','-storepass:env','HAILU_PW','-alias',ALIAS,'-keyalg','RSA','-keysize','4096','-validity','36500','-dname','CN=XHH'],env=dict(os.environ,HAILU_PW=pw),check=True,capture_output=True);KEY.chmod(0o600)
    print(f'建好了 {KEY}\n口令在钥匙串里（账户 {RING[0]}，服务 {RING[1]}）。文件和口令都要另存一份到这台电脑以外')
def release(trial,hot=False):
    """正式包先过这几关，一关不过就不打。回签名用的 (钥匙, 口令, 别名)"""
    g=lambda *a:sp.run(['git',*a],cwd=PORT.parent,capture_output=True,text=True,check=True).stdout.strip();why=[]
    if not T.MAC:sys.exit('正式包只在 Mac 上打')
    if os.environ.get('DICE'):why.append('环境里还设着测试用的 DICE')
    if trial:ks=(T.key(),'android','androiddebugkey')
    else:
        if hot:print('急修：不在主线最新那一笔上，底子是主线的',g('log','-1','--format=%h %s',g('merge-base','HEAD','refs/heads/main'))[:60],'；这一支要接着并回主线，不然以后的版本号会比它小')
        elif g('rev-parse','HEAD')!=g('rev-parse','refs/heads/main'):why.append('不在主线最新那一笔上：版本号是提交数，分支上的数和主线对不上，以后会装不上去')
        if d:=g('status','--porcelain','-uno'):why.append('有没提交的改动：'+d.splitlines()[0].strip())
        pw=sp.run(['security','find-generic-password','-a',RING[0],'-s',RING[1],'-w'],capture_output=True,text=True).stdout.rstrip('\n')
        if not KEY.exists():why.append(f'没有正式钥匙 {KEY}')
        if not pw:why.append(f'钥匙串里没有口令（账户 {RING[0]}，服务 {RING[1]}）')
        ks=(KEY,pw,ALIAS)
    if why:sys.exit('正式包不打：\n  '+'\n  '.join(why))
    return ks
def proof(a,trial):
    """打好的正式包再从外头看一遍：关了调试没有、谁签的、夹没夹带本机路径和人名"""
    me=sp.run(['git','config','user.email'],cwd=PORT.parent,capture_output=True,text=True).stdout.strip();TRACE=re.compile(b'|'.join([rb'/Users/[\w.-]+',*(re.escape(x.encode()) for x in {me,me.split('@')[0]} if len(x)>3)]))
    w=sp.run([str(T.BT/f'aapt2{T.X}'),'dump','badging',str(a)],capture_output=True,text=True,check=True).stdout;assert 'application-debuggable' not in w,'还开着调试'
    s=sp.run([T.java('java'),'-jar',str(T.BT/'lib/apksigner.jar'),'verify','--print-certs',str(a)],capture_output=True,text=True,check=True).stdout;who=re.search(r'certificate DN: (.*)',s)[1];code=re.search(r'SHA-256 digest: (\w+)',s)[1];assert trial or code.startswith(CERT),f'不是那把正式钥匙签的（{who}）'
    with zipfile.ZipFile(a) as z:N=[i.filename for i in z.infolist()];hit=[(n,m.group().decode()) for n in N if '/licenses/' not in n and not n.endswith('.pack') for m in [TRACE.search(z.read(n))] if m]      # 许可证上的署名是作者定的，不算
    assert not hit,('夹带了本机路径或人名',len(hit),hit[:8]);v=re.search(r"versionCode='(\d+)'.*?(?:minSdkVersion|sdkVersion):?'?(\d+)",w,re.S)
    print(f'查过 {len(N)} 个文件：调试关着，没有夹带。版本 {v[1]}，最低安卓接口 {v[2]}，签名人 {who}，指纹 {code[:16]}；整包 SHA-256 {hashlib.sha256(a.read_bytes()).hexdigest()}')
def named(a,I):
    """底包里的包名和代码里的是不是一个：不是的，清单指着别人的类，编得过、装得上，一点就崩（公开版换过包名，零件里带的底包还是老名字）"""
    with zipfile.ZipFile(a) as z:t=z.read('AndroidManifest.xml')
    return I.encode() in t or I.encode('utf-16le') in t
def pack(formal=False,trial=False,hot=False):
    I=C.load('a_stamp',MAIN/'app/stamp.py').ID
    if APP!=I or f'package="{I}"' not in (HERE/'AndroidManifest.xml').read_text():sys.exit(f'不打：包名和 main/app/stamp.py 的 {I} 不一样')
    ks=release(trial,hot) if formal else (T.key(),'android','androiddebugkey')
    if T.MAC and (trial or not formal) and (PORT.parent/'交接/工具/备料.sh').exists() and not sp.run(['git','merge-base','--is-ancestor','refs/heads/main','HEAD'],cwd=PORT.parent).returncode:sp.run(['zsh','交接/工具/备料.sh'],cwd=PORT.parent,check=True)      # 素材不进版本库，合了代码不会跟着换；没合到最新主线时不换，免得新素材配旧代码
    U.link();names,_=C.image();shutil.rmtree(O,ignore_errors=True);lib=O/'lib/arm64-v8a';lib.mkdir(parents=True);run=lambda *c,**k:sp.run(list(map(str,c)),check=True,**k)
    for s in [U.dice() if os.environ.get('DICE') else U.OUT/'libvoyage.so',*(C.GEN/'image').glob('*.so'),*(C.LIBS/'ff/lib').glob('*.so'),C.LIBS/'skia/libSkiaSharp.so']:run(C.NDK/f'llvm-strip{T.X}','--strip-unneeded',s,'-o',lib/s.name)
    if formal:base(O,HERE/'AndroidManifest.xml',O/'base.apk',False)
    elif (GAPK:=C.GEN/'base.apk') and T.MAC and not BRING.is_dir() or not GAPK.exists() or not named(GAPK,I):base(O,HERE/'AndroidManifest.xml',O/'base.apk');shutil.copy(O/'base.apk',C.GEN/'base.apk')
    else:shutil.copy(GAPK,O/'base.apk')      # 图标和清单编好的样子，零件里带来的；要改它们就装 build-tools，删掉这个文件
    run(T.java('javac'),'-nowarn','-source','17','-target','17','-classpath',T.JAR,'-d',O/'cls',*(HERE/'java').rglob('*.java'),stderr=sp.DEVNULL);run(T.java('java'),'-cp',T.BT/'lib/d8.jar','com.android.tools.r8.D8','--release','--min-api',C.API,'--lib',T.JAR,'--output',O,*(O/'cls').rglob('*.class'))
    a=C.GEN/'小航海时代.apk';import struct
    if formal:a=C.GEN/f'发布/小航海时代-安卓-{"试签-" if trial else ""}0.1.{C.load("a_stamp",MAIN/"app/stamp.py").stamp()[0]}.apk';a.parent.mkdir(exist_ok=True)
    with zipfile.ZipFile(O/'base.apk') as b,zipfile.ZipFile(a,'w') as z:
        def put(name,src,how=zipfile.ZIP_STORED,to=4):       # 不压缩的要对齐：本地库按 16 K 直接映射；素材大的也是，小的 4 字节就够
            k=zipfile.ZipInfo(name,(2026,1,1,0,0,0));k.compress_type=how;k.external_attr=0o644<<16;q=0 if how else -(z.fp.tell()+30+len(name.encode()))%to
            if q:q+=to if q<4 else 0;k.extra=struct.pack('<HH',0xd935,q-4)+bytes(q-4)
            if isinstance(src,bytes):return z.writestr(k,src)
            k.file_size=src.stat().st_size
            with src.open('rb') as f,z.open(k,'w') as o:shutil.copyfileobj(f,o,1<<20)
        for i in b.infolist():put(i.filename,b.read(i),i.compress_type)
        put('classes.dex',(O/'classes.dex').read_bytes(),zipfile.ZIP_DEFLATED)
        for s in sorted(lib.iterdir()):put(f'lib/arm64-v8a/{s.name}',s,to=16384)
        L=goods(formal and not trial);lost=[n for n,p in L.items() if not p.exists()];assert not lost,('缺素材',lost[:8])
        for n,p in sorted(L.items()):put('assets/game/'+n,p,to=16384 if p.stat().st_size>=65536 else 4)      # 运行时由 pack.cpp 直接在包里读
    run(T.java('java'),'-jar',T.BT/'lib/apksigner.jar','sign','--alignment-preserved','true','--v4-signing-enabled','false','--ks',ks[0],'--ks-key-alias',ks[2],'--ks-pass','env:HAILU_PW','--key-pass','env:HAILU_PW',a,env=dict(os.environ,HAILU_PW=ks[1]));shutil.rmtree(O);formal and proof(a,trial);print(a,f'{a.stat().st_size/1e6:.0f} MB');return a
sys.path[:0]=[str(MAIN/'pack')];import metals as _m
def metals():return _m.metals(MAIN)
def fresh():
    """着色器的源文件或转换器变了就整套重转。新着色器常写在 .inc 里，靠人记会漏：漏了一开船就停机"""
    S=metals();h=_m.mark(MAIN)
    k=PORT/'gen/gpu/low/源.tag'
    if k.exists() and k.read_text()==h:return
    if not T.MAC:sys.exit('着色器的源文件和带来的 .spv 对不上：转着色器要用苹果的编译器，得回 Mac 上重出编译用零件')
    print(f'着色器变了（{len(S)} 个源文件），重转，约一分钟',flush=True);r=sp.run(['zsh',str(PORT/'gpu/all.sh')],capture_output=True,text=True).stdout
    n=[tuple(map(int,x)) for x in re.findall(r'(\d+) 个入口，转好 (\d+) 个',r)];assert len(n)==18 and all(a==b for a,b in n),('有着色器没转成',r[-1500:]);sp.run([sys.executable,'-B',str(PORT/'gpu/own.py')],check=True);k.write_text(h)
def content():
    """{game/ 底下的名字: 本机文件}：游戏运行时读的全部，不分 app 和资源包。单子和 iPhone 同一份，着色器换成转好的（port/gpu/game.py 的 content）"""
    sys.path[:0]=[str(PORT/'gpu'),str(PORT),str(PORT/'win')];G=C.load('w_game',PORT/'gpu/game.py');L={n[5:]:p for n,p in G.content().items() if n.startswith('game/')};L.update(G.papers(False));L.update(C.load('a_shade',HERE/'shade.py').files());L={n:p for n,p in L.items() if not (n.startswith('main/towns/host/baked/') and n.endswith('.bin'))}
    h=hashlib.md5()
    for n,p in sorted(L.items()):
        if '.vk/' in n and p.exists():h.update(n.encode()+p.read_bytes())
    f=C.write(C.GEN/'shaders.tag',h.hexdigest());return {**L,'main/shaders.tag':f}
def like(out):
    """补版：主仓往前走了，拿同一切点已经放出去的那份安卓包当准（HAILU_LIKE、HAILU_LIKE_SHA，核法见 main/pack/res.py）。素材多一个、少一个、差一个字节都不打；着色器许不同，点名列出来，由人看是不是只差要改的"""
    src=Path(os.environ['HAILU_LIKE']);at='assets/game/';sha=lambda b:hashlib.sha256(b).hexdigest();shade=lambda n:'.vk/' in n or n.endswith('.metallib') or n=='main/shaders.tag'
    if src.suffix!='.apk' or sha(src.read_bytes())!=os.environ.get('HAILU_LIKE_SHA','').lower():sys.exit(f'不打包：参照的不是安卓包，或者校验码没给、对不上：{src}')
    with zipfile.ZipFile(src) as z:ref={n[len(at):]:sha(z.read(n)) for n in z.namelist() if n.startswith(at) and not n.endswith('/')}
    mine={n:sha(Path(p).read_bytes()) for n,p in out.items()};more,less=sorted(set(mine)-set(ref)),sorted(set(ref)-set(mine));odd=sorted(n for n in mine if n in ref and mine[n]!=ref[n]);bad=[n for n in odd if not shade(n)]
    if len(ref)<100 or more or less or bad:sys.exit(f'不打包：和 {src.name} 不一样：多 {more[:20]}，少 {less[:20]}，内容不同 {bad[:20]}')
    print(f'照 {src.name} 核过：{len(ref)} 个，多 0，少 0，素材不同 0；着色器不同 {len(odd)} 个：'+'、'.join(n.split('/')[-1] for n in odd))
def goods(strict=False):
    """app 该带的：资源包里没有的，和它里头那份不一样的。变了什么由 main/pack/res.py 比，这里再补上安卓自己的"""
    fresh()
    if strict:os.environ['HAILU_FORMAL']='1'      # 素材、烘出来的，和主仓差一份就不打（main/pack/res.py）
    if BRING.is_dir():return {p.relative_to(BRING).as_posix():p for p in BRING.rglob('*') if p.is_file()}
    sys.path[:0]=[str(MAIN/'pack')];import res
    L=content();A,need,told=res.split(work=C.GEN);R=res.load()[2];k=res.Book();out={**A,**{n:p for n,p in L.items() if n not in R or k.of(p.resolve())!=R[n][0]}};k.save()
    if 'main/romfs.app.pack' in A:out.pop('main/romfs.pack',None)
    out['res.txt']=C.write(C.GEN/'res.txt','\n'.join([need.split('\n')[0],*sorted(set(R)-set(L))])+'\n');print(told.replace('\n','；'));'HAILU_LIKE' in os.environ and like(out);return out
def bring(f):
    """资源包直接送到位。真机要测试包才进得去它的夹子（run-as），先过一道 /data/local/tmp"""
    f=Path(f);import zipfile as z
    with z.ZipFile(f) as b:s=hashlib.sha256(b.read('res.tsv')).hexdigest()[:16]
    to=f'/data/local/tmp/{s}.hailu';adb('push',str(f),to);su(f'chmod 644 {to}');r=adb('shell',f'run-as {APP} sh -c "mkdir -p files/res && rm -f files/res/*.new && cp {to} files/res/{s}.hailu.new && mv files/res/{s}.hailu.new files/res/{s}.hailu && ls -l files/res || rm -f files/res/*.new"');su(f'rm -f {to}');print(r,end='')
    if s+'.hailu' not in r:sys.exit('没送进去。先装上游戏、开过一回；手机要空出资源包的两倍大，约 6 GB')
def install(a=None):      # 换了包名、签名的要先卸掉旧的
    a=a or C.GEN/'小航海时代.apk';r=sp.run([*ADB,'install','-r','-g','--no-incremental',str(a)],capture_output=True,text=True);print((r.stdout+r.stderr).strip());root();r.returncode and sys.exit(1)
def start(env,nap=12):
    root();su(f'am force-stop {APP}; rm -f {ME}/remote.txt; logcat -c');x=' '.join(f"--es {k} '{v}'" for k,v in {'SILENT':'1','NO_OWN':'1','REMOTE':f'{ME}/remote.txt',**env}.items());su(f'am start -n {APP}/.Sea {x}');time.sleep(nap);return look(40)+('' if su(f'pidof {APP}').strip() else '\n游戏已经不在跑了')
def names(pcs,so):
    """库里的偏移 → 函数和行号"""
    r=sp.run([str(C.NDK/f'llvm-symbolizer{T.X}'),'-e',str(so),'-Cp','-s',*pcs],capture_output=True,text=True).stdout;return [x.strip().split('\n')[0] for x in r.strip().split('\n\n')] if '\n\n' in r else r.strip().split('\n')
def crash():
    """最近一回崩在哪：系统记的那份，只留我们自己的几层"""
    import re
    L=[l.split(': ',1)[-1].strip() for l in adb('logcat','-d','-b','crash').splitlines() if ' DEBUG ' in l];k=[i for i,l in enumerate(L) if l.startswith('*** ***')];L=L[k[-1]:] if k else L;out=[l[:300] for l in L if l.startswith(('signal','Abort','Cause'))];F=[(m[1],m[2],m[3]) for l in L if (m:=re.match(r'#(\d+) pc ([0-9a-f]+)\s+(\S+.*)',l))];own=[f for f in F if 'libvoyage' in f[2]];N=dict(zip([f[1] for f in own],names(['0x'+f[1] for f in own],U.OUT/'libvoyage.so'))) if own else {}
    for a,pc,w in F[:26]:out.append(f'#{a} '+(N[pc][:230] if pc in N else w.split('/')[-1][:150]))
    J=[l[:260] for l in adb('logcat','-d','-b','main,crash').splitlines() if 'AndroidRuntime' in l and ' E ' in l];return '\n'.join(out or J[:14])
LOG=f'$(ls -d {ME}/logs/*/ | tail -1)*.txt'               # 这一回的日志：头一段，写满了还有末尾两段（main/app/box.h）
def look(n=40):
    r=su(f'cat {LOG} | tail -n {n}');return r+('' if su(f'pidof {APP}').strip() else '\n—— 没在跑了 ——\n'+crash())
def stacks():
    """各条线程眼下停在哪：一样的并在一起，只留走到我们自己代码里的"""
    import re,collections
    t=su(f'debuggerd -b $(pidof {APP})');G=collections.Counter();P=set();B=[]
    for b in re.split(r'\n\n(?=")',t):
        n=re.match(r'"([^"]*)"',b);F=re.findall(r'#\d+ pc ([0-9a-f]+)\s+(\S+)([^\n]*)',b);own=[f[0] for f in F if 'libvoyage' in f[1]+f[2]]
        if n and own:B.append((n[1],own[:9]));P|=set(own[:9])
    P=sorted(P);N=dict(zip(P,names(['0x'+x for x in P],U.OUT/'libvoyage.so'))) if P else {}
    for n,o in B:G[n+'：'+' < '.join(N[x][:90] for x in o)]+=1
    return '\n'.join(f'{c}× {k}' for k,c in G.most_common())
def tell(lines,wait=60):
    from PIL import Image
    n=int(su(f'cat {LOG} | grep -c 做完').strip() or 0);at=int(su(f'cat {LOG} | wc -l').strip() or 0);f=C.GEN/'remote.txt';S=C.GEN/'shots';S.mkdir(exist_ok=True);L=[l.replace('shot ',f'shot {ME}/s_') if l.startswith('shot ') else l for l in lines];f.write_text('\n'.join(L)+'\n');adb('push',str(f),'/data/local/tmp/r.txt');su(f'cp /data/local/tmp/r.txt {ME}/r.tmp; chmod 666 {ME}/r.tmp; mv {ME}/r.tmp {ME}/remote.txt');end=time.time()+wait
    while time.time()<end and int(su(f'cat {LOG} | grep -c 做完').strip() or 0)<=n and su(f'pidof {APP}').strip():time.sleep(.3)
    out=su(f'cat {LOG} | tail -n +{at+1}')
    for l in lines:
        if not l.startswith('shot '):continue
        k=l.split()[1];p=S/k;p.unlink(missing_ok=True);adb('pull',f'{ME}/s_{k}',str(p));su(f'rm -f {ME}/s_{k}')
        if p.exists():b=p.read_bytes();w,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');Image.frombytes('RGB',(w,h),b[8:],'raw','RGBX').save(S/f'{k}.png');p.unlink();out+=f'\n图 {S/k}.png {w}x{h}'
    return out
if __name__=='__main__':
    c,a=sys.argv[1],sys.argv[2:]
    if c=='包':pack()
    if c=='建钥匙':forge()
    if c=='正式':pack(True,a==['试签'],a==['急修'])
    if c=='试':pack();install();print(start(dict(x.split('=',1) for x in a),float(os.environ.get('NAP',8))))      # 编、装、开一气
    if c=='装':install(*a)
    if c=='资源':bring(a[0])
    if c=='开':print(start(dict(x.split('=',1) for x in a),float(os.environ.get('NAP',12))))
    if c=='说':print(tell(a,float(os.environ.get('WAIT',60)))[-int(os.environ.get('MAX',6000)):])
    if c=='看':print(look(int(a[0]) if a else 40))
    if c=='栈':print(stacks())
    if c=='崩':print(crash())
    if c=='关':su(f'am force-stop {APP}')
