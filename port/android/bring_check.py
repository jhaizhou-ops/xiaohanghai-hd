#!/usr/bin/env python3
"""导入资源包、存档备份、日志的尺子：在模拟器上照玩家的走法走一遍，造坏情形，看话说得对不对、重来成不成。
bring_check.py 某某.hailu [随机数的种子] [只跑哪几段，名字见 PARTS]。每段一分钟上下，各段互不相干；模拟器的盘上要空出 11 GB，电脑上不留东西。会清空这个包在模拟器里的数据。
点的是页面上真的按钮、系统真的选文件。期望都照资源包自己的目录、当场的剩余空间算，不看程序怎么说。没走完的那段，当时的画面留在 port/gen/android/shots/没走完-几.png"""
import bisect,hashlib,io,random,re,subprocess as sp,sys,time,zipfile
from pathlib import Path
import apk
PACK=Path(sys.argv[1]);SEED=int(sys.argv[2]) if len(sys.argv)>2 else 4;random.seed(SEED)
APP=apk.APP;ME=apk.ME;D='/sdcard/Download';T='/data/local/tmp';RES=f'{ME}/res';V=f'{ME}/voyage';BOOKS=f'{D}/小航海时代/存档备份'
with zipfile.ZipFile(PACK) as z:LIST=z.read('res.tsv');I=z.infolist();TAIL=z.start_dir
SUM=hashlib.sha256(LIST).hexdigest()[:16];VER=int(LIST.split(b'\t')[2]);SIZE=PACK.stat().st_size;END=f'{RES}/{SUM}.hailu'
EDGE=[i.header_offset for i in I[1:]]+[TAIL];BAD=len(I)*3//4      # EDGE：每个文件抄完时该在的位置；BAD：弄坏第几个
STRIDE=128<<20;SPARE=64<<20                                # 每抄这么多记一次；空间要多留这么多（bring.cpp）
su=apk.su;bad=[];count=0
def say(ok,what,got=''):global count;count+=1;print('过　' if ok else '不对',what,'→',got,flush=True);ok or bad.append(what)
def until(f,sec=40):
    end=time.time()+sec
    while time.time()<end:
        if x:=f():return x
        time.sleep(.2)
    return None
def mb(n):return f'{n/1e6:.0f}'
# ---------- 手机上的文件 ----------
def size(f):return int(su(f'stat -c %s {f} 2>/dev/null').strip() or 0)
def mark():return int(su(f'cat {END}.at 2>/dev/null').strip() or 0)      # 导入记到哪儿了
def free():a,b=su("stat -f -c '%a %S' /data").split();return int(a)*int(b)      # 应用用得上的。df 用 root 跑，会把系统自己留的一百多兆也算进来
def same(f=f'{D}/good.hailu'):return '一样' if su(f'cmp "{f}" {END} && echo 一样').strip()=='一样' else '不一样'
def give():apk.adb('push',str(PACK),f'{D}/good.hailu')
def hurt(f,where,flip=1):                                  # 翻一个比特；flip=0 是改回好的
    with PACK.open('rb') as b:b.seek(where);c=b.read(1)[0]^flip
    su(f"printf '\\{c:03o}' | dd of={f} bs=1 seek={where} conv=notrunc 2>/dev/null")
def full(left):                                            # 占盘，只留这么多。一次占不过 2 GB，一块一块来
    for i in range(20):
        n=free()-left
        if n<4096:return
        su(f'fallocate -l {min(n,1000000000)//4096*4096} {T}/fill{i}')
# ---------- 游戏：开、看日志、按按钮 ----------
def log():return su(f'cat {apk.LOG} 2>/dev/null')
def go(wipe=True):su(f"am force-stop {APP}; {'rm -rf '+ME+'/logs;' if wipe else ''} am start -n {APP}/.Sea --es SILENT 1 --es NO_OWN 1 --es TITLE_FIRST 1")
def ready():until(lambda:'先译' in log(),60);time.sleep(1)
def fresh():su(f'am force-stop {APP}; pm clear {APP}; appops set --uid {APP} MANAGE_EXTERNAL_STORAGE default');go();ready()
def page():return (re.findall(r'\[资源包\] 说：(.*)［(.*)］',log()) or [('','')])[-1]      # 页面上最近说的一句，和底下几颗按钮
def spoke():return len(re.findall(r'\[资源包\] 说：',log()))
def told(was):return until(lambda:spoke()>was and page()[0],40) or '没说话'
def said(was=0):return until(lambda:(re.findall(r'\[资源包\] 导入 [\d.]+ 秒：(.*)',log())[was:] or [None])[-1],90) or '没回话'      # 导入回了什么话；was：在它前头已经回过几次
def tap(x,y):su(f'input tap {int(x)} {int(y)}')
def btn(name):
    """按页面上写着这几个字的按钮。它们在纸的下沿居中一排，每颗宽二十乘字数再加五十六，隔十四；屏宽算一千。“帮我找”画得小，字十五，边窄"""
    L=until(lambda:name in (l:=page()[1].split('｜')) and l,20);assert L,f'页面上没有“{name}”，只有“{page()[1]}”';time.sleep(.8)
    a,b=map(int,re.search(r'(\d+)x(\d+)',su('wm size')).groups());w,h=max(a,b),min(a,b);W=[15*len(n)+34 if n=='帮我找' else 20*len(n)+56 for n in L];k=L.index(name);tap((633-(sum(W)+14*(len(L)-1))/2+sum(W[:k])+14*k+W[k]/2)*w/1000,h-w/20)
# ---------- 系统的页面 ----------
FOLDER='content://com.android.externalstorage.documents/document/primary%3ADownload'
def ui():su('uiautomator dump /sdcard/u.xml >/dev/null 2>&1');return su('cat /sdcard/u.xml')
def find(name):m=re.search(rf'text="{re.escape(name)}"[^>]*?bounds="\[(\d+),(\d+)\]\[(\d+),(\d+)\]"',ui(),re.I);return m and [*map(int,m.groups())]
def seek(name,sec=20):                                     # 文件管理的格子高，名字常落在屏外：头两眼没看见，往上推一把
    end=time.time()+sec;n=0
    while time.time()<end:
        if b:=find(name):return b
        n+=1;n==2 and 'documentsui' in su('dumpsys activity activities | grep -m1 ResumedActivity') and su('input swipe 1200 900 1200 500 300');time.sleep(.2)
    assert 0,f'系统页面上没看见“{name}”'
def press(name,sec=20):b=seek(name,sec);tap((b[0]+b[2])/2,min((b[1]+b[3])/2,1060));time.sleep(.4)
def picking():return 'documentsui' in su('dumpsys activity activities | grep -m1 ResumedActivity')
def key(k):su(f'input keyevent {k}')
def pick(name,*down):
    """点“选资源包”，一层层点进夹子，再点那份文件。回：在它前头已经回过几次话"""
    n=len(re.findall(r'\] 导入 ',log()));btn(page()[1].split('｜')[0]);assert until(picking,10),'系统的选文件没出来'
    for x in (*down,name):press(x)
    return n
def manager():su(f'for p in $(pm list packages documentsui | cut -d: -f2); do am force-stop $p; done; am start -a android.intent.action.VIEW -d {FOLDER} -t vnd.android.document/directory')      # 打开系统的文件管理，停在“下载”。先关掉：它记着上回的夹子
def share(name,*down):
    """在系统的文件管理里长按那份文件，点分享，选我们。命令行代发的不算：系统不给读的权限"""
    manager();time.sleep(1.5)
    for x in down:press(x)
    b=seek(name);x,y=(b[0]+b[2])//2,min((b[1]+b[3])//2,1040);su(f'input swipe {x} {y} {x} {y} 900');m=until(lambda:re.search(r'content-desc="Share"[^>]*?bounds="\[(\d+),(\d+)\]\[(\d+),(\d+)\]"',ui()),10);assert m,'没有分享的按钮';a=[*map(int,m.groups())];tap((a[0]+a[2])/2,(a[1]+a[3])/2);press(apk.TRY)
def leave():                                               # 没选，从系统的选文件退回来。返回键一回退一层夹子
    btn(page()[1].split('｜')[0]);until(picking,10);time.sleep(.8)
    for _ in range(6):
        if not picking():return
        key('BACK');time.sleep(.8)
# ==================== 导入的坏情形 ====================
def talk():
    """拿错的、坏的，一份一份选：话要说对，抄好的要留着"""
    k=PACK.open('rb').read(40000).index(b'hailu\t1\t');su(f"cd {D}; cp good.hailu flip.hailu; head -c {SIZE//3} good.hailu > half.hailu; head -c 3000000 /dev/urandom > junk.hailu; head -c 2000000 good.hailu > other.hailu; printf '{(VER+1)%10}' | dd of=other.hailu bs=1 seek={k+8} conv=notrunc 2>/dev/null");where=I[BAD].header_offset+20000;hurt(f'{D}/flip.hailu',where)
    fresh();su(f'mkdir -p {RES}; echo x > {RES}/deadbeefdeadbeef.hailu; chown -R $(stat -c %u:%g {ME}) {RES}')
    for name,want,what in(('junk','不是《小航海时代》的资源包','不是资源包'),('other',f'这是第 {(VER+1)%10} 版资源包，这个游戏还只认第 {VER} 版','拿错版本'),('half','还没下载完整','只传了三分之一'),('flip','有一处坏了','中间坏一个比特')):r=said(pick(f'{name}.hailu'));say(want in r,what,r)
    a=mark();h=su(f'ls {RES}').split();say(a==I[BAD].header_offset,'　坏的那处往前都留着',f'{mb(a)} MB');say('deadbeefdeadbeef.hailu' not in h,'　旧版的包清掉了',' '.join(h));say(page()[1]=='换一个','　不对的只有一颗“换一个”',page()[1])
    with PACK.open('rb') as b:b.seek(TAIL);d=b.read()
    q=I[len(I)//2].filename.encode();su(f'mv {D}/flip.hailu {D}/tail.hailu');hurt(f'{D}/tail.hailu',where,0);hurt(f'{D}/tail.hailu',TAIL+d.index(q)+len(q)-6)      # 改回好的，再坏末尾的目录里一个名字
    r=said(pick('tail.hailu'));say('这份资源包坏了' in r,'末尾的目录坏一个比特',r);su(f'cd {D}; rm tail.hailu half.hailu junk.hailu other.hailu')
    r=said(pick('good.hailu'));got=(re.findall(r'接着上回.*',log()) or ['没接上'])[-1];say(r=='好了' and got!='没接上' and same()=='一样','换一份好的，接着抄完，和原件逐字节比',f'{r}；{got}；{same()}')
def near():
    """差一点的，每种一句话"""
    b=PACK.open('rb').read(900000);o=io.BytesIO();old=bytearray(b);old[b.index(b'hailu\t1\t')+8]=ord('0')
    with zipfile.ZipFile(o,'w') as z:z.writestr('小航海时代-资源包-1.hailu',b)
    L=(('小航海时代-资源包-1.hailu.crdownload',b,'还没下载完整','没下载完（.crdownload）'),('小航海时代-资源包.zip',o.getvalue(),'外面还套着一层压缩包','套在压缩包里'),('旧的.hailu',bytes(old),f'这是第 0 版资源包，现在的游戏要用第 {VER} 版','旧版'),('度假照片.zip',b'PK\3\4'+bytes(5000),'不是《小航海时代》的资源包','不相干的压缩包'))
    p=apk.C.GEN/'near.bin'
    for n,x,_,_ in L:p.write_bytes(x);apk.adb('push',str(p),f'{D}/{n}')
    p.unlink();fresh()
    for n,_,want,what in L:r=said(pick(n));say(want in r,what,r)
def later():
    """装好以后那份又坏了：下回打开认得出。原件还在、还没答删不删，就自己拿它重来；不占两份"""
    fresh();r=said(pick('good.hailu'));su(f'am force-stop {APP}');hurt(END,TAIL+2);a=free();go();r=said();knew='还没有资源包' in log();left=a-free();say(knew and r=='好了' and same()=='一样' and left<SIZE//10,'装好的那份后来坏了，重开自己重来',f'{"认出来了" if knew else "没认出来"}；{r}；{same()}；多占 {mb(left)} MB')
def sour():
    """那份文件自己不行：下回打开不再自动拿它去试，停在导入页，写清上回为什么没成；原件还在；换一份好的接着抄。用数据线拷进应用自己夹子的也一样"""
    tried=lambda:re.findall(r'\[资源包\] (从头抄|接着上回|内容不对|导入 [\d.]+ 秒)',log());why=f'{RES}.why'
    su(f'cd {D}; cp good.hailu flip.hailu');hurt(f'{D}/flip.hailu',I[BAD].header_offset+20000);fresh();r=said(pick('flip.hailu'));say(f'有一处坏了（{I[BAD].filename}）' in r,'选了坏的：写出是哪个文件',r)
    for k in ('重开一回','再重开一回'):
        go();ready();time.sleep(3);w,b=page();say(w.startswith('上回没导成。') and I[BAD].filename in w and b=='换一个' and not tried(),f'{k}：停在这一页，写着上回为什么，没自己去试',f'{w}［{b}］，试过 {len(tried())} 回')
    a=mark();say(size(f'{D}/flip.hailu')==SIZE and a==I[BAD].header_offset,'原来那份没删，抄好的也留着',f'{mb(size(f"{D}/flip.hailu"))} MB，抄好 {mb(a)} MB')
    r=said(pick('flip.hailu'));say('有一处坏了' in r,'玩家自己再选它，照样试',r)
    r=said(pick('good.hailu'));say(r=='好了' and same()=='一样' and f'从 {mb(a)} MB 起' in log(),'换一份好的，接着抄好',f'{r}，{same()}');say(not su(f'ls {why} 2>/dev/null').strip(),'导好了，那句话就清掉')
    own=f'/sdcard/Android/data/{APP}/files';fresh();su(f'am force-stop {APP}; mkdir -p {own}; mv {D}/flip.hailu {own}/a.hailu; chown -R $(stat -c %u:%g {ME}) {own}/a.hailu');go();r=said();say('有一处坏了' in r,'数据线拷进来的坏了：头一回自己试，说坏了',r)
    go();ready();time.sleep(5);w,b=page();say(w.startswith('上回没导成。') and not tried() and '还是上回不行的那份' in log(),'　下回打开认得还是它，不再试',f'{w}［{b}］，试过 {len(tried())} 回');su(f'rm -f {own}/a.hailu')
def cuts():
    """选一次，往后每回开机自己接着抄。掐在随机的位置上：盯着抄到哪儿，到了就杀，不看钟点。
    该留下多少：抄完的文件往回数，最多少记一段（STRIDE）；正好停在一个文件的末尾，就是还在落盘，没记上的可能还多这一个文件。位置过了 2 GB，安卓的 shell 比不了大小，所以用 find"""
    fresh();pick('good.hailu');kept=[];was=0;P=f'{END}.part'
    for i in range(10):
        until(lambda:'接着上回' in (t:=log()) or '从头抄' in t,20);goal=int(TAIL*(i+random.random())/10.2);su(f'n=0; while [ -z "$(find {P} -size +{goal}c 2>/dev/null)" ] && [ $n -lt 4000 ]; do n=$((n+1)); done; kill -9 $(pidof {APP}); am force-stop {APP}')
        s,a,t=size(P),mark(),log();k=bisect.bisect(EDGE,s)-1;e=EDGE[k] if k>=0 else 0;low=(EDGE[k-1] if k>0 and s==e else e)-STRIDE
        if not(s>=goal and low<=a<=e and (not was or f'从 {mb(was)} MB 起' in t)):say(False,f'第 {i+1} 次掐断',f'该掐在 {goal}，掐在 {s}；该记到 {low} 到 {e} 之间，记了 {a}；上回记到 {was}')
        kept.append((s,a));was=a;go()
    r=said();say(r=='好了' and same()=='一样','随机掐断十次，每回自己接着抄',f'{r}，{same()}；掐在／留下 '+'、'.join(f'{mb(s)}／{mb(a)}' for s,a in kept)+' MB')
def room():
    """盘满：一上来就不够；抄到一半被别人占满"""
    def short(r,lo,hi):m=re.search(r'空间不够，还差 ([\d.]+) (GB|MB)',r);return m and lo-1e7<=float(m[1])*(1e9 if m[2]=='GB' else 1e6)<=hi+1.1e8      # 话里的数往上进一位
    fresh();full(1200000000);a=free();r=said(pick('good.hailu'));b=free();lo,hi=(SIZE+SPARE-x for x in(max(a,b),min(a,b)));say(short(r,lo,hi),'空位不够，说得出差多少',f'{r}（照当时剩的 {mb(a)}、{mb(b)} MB 算，差 {lo/1e9:.2f} 到 {hi/1e9:.2f} GB）')
    su(f'rm {T}/fill*');n=pick('good.hailu');until(lambda:size(f'{END}.part')>300e6,20);full(20000000);r=said(n);a=mark();s=size(f'{END}.part');want=SIZE+SPARE-s-free();say(short(r,want,want+21e6),'抄到一半盘满',f'{r}（写到 {mb(s)} MB，照这个算差 {want/1e9:.2f} GB；留下 {mb(a)} MB）');su(f'rm {T}/fill*')
    r=said(pick('good.hailu'));say(r=='好了' and same()=='一样' and a>0 and f'从 {mb(a)} MB 起' in log(),'腾出来再选一次，接着抄',f'{r}，{same()}')
# ==================== 玩家找得到包的几条路 ====================
def hunt():
    """平常一颗按钮；没选成才有“帮我找”。包放在第五层、名字带 (1)、后缀改成 .zip；解压开的；解压开又少了一样"""
    deep=f'{D}/微信/一/二/三/四';odd=f'{deep}/小航海时代-资源包-1(1).hailu.zip';su(f'mkdir -p {deep}; mv {D}/good.hailu "{odd}"');allow=lambda:su(f'appops set --uid {APP} MANAGE_EXTERNAL_STORAGE allow')
    fresh();say(page()[1]=='选资源包','平常只有一颗按钮',page()[1]);leave();say(page()[1]=='选资源包｜帮我找','没选就回来，多一颗“帮我找”','；'.join(page()))
    n=spoke();btn('帮我找');until(lambda:find('All files access'),15);key('BACK');r=told(n);say('没有这个权限' in r,'“帮我找”，不给权限',r)
    leave();n=spoke();btn('帮我找');press('Allow access to manage all files');key('BACK');r=said();at=(re.findall(r'找到 (.*)',log()) or ['没找到'])[-1];say(odd.split('/')[-1] in at and r=='好了' and same(odd)=='一样','给了权限，第五层、改过名的也找得到，直接就导',f'{at}；{r}，{same(odd)}')
    su(f'am force-stop {APP}; pm clear {APP}; mkdir {D}/解开; cd {D}/解开; unzip -q "{odd}"; rm -r {D}/微信');fresh();allow();leave();btn('帮我找');r=said();z=size(END);want=TAIL+22+sum(46+len(i.filename.encode()) for i in I);say(r=='好了' and z==want,'包已经解压开了，也直接导',f'{r}，{z} 字节，该是 {want}')      # 内容的位置和原包一样，末尾的目录不带垫的空字节
    su(f'rm {D}/解开/{I[len(I)//2].filename}');fresh();allow();leave();n=spoke();btn('帮我找');r=told(n);say('少了文件' in r,'解压开的，少了一样',r)
def come():
    """不用按钮：没开着游戏，在文件管理里点它；从别的应用分享过来"""
    su(f'am force-stop {APP}; pm clear {APP}');manager();press('good.hailu');until(lambda:'Just once' in ui(),15);find(apk.TRY) and press(apk.TRY);press('Just once');r=said();say(r=='好了' and same()=='一样','在文件管理里点它',f'{r}，{same()}')
    su(f'am force-stop {APP}; pm clear {APP}');share('good.hailu');r=said();say(r=='好了' and same()=='一样','从别的应用分享过来',f'{r}，{same()}')
# ==================== 存档备份 ====================
SRC=apk.MAIN/'towns/host/run/save'
def own():su(f'chown -R $(stat -c %u:%g /data/data/{APP}) {V}; chcon -R $(stat -c %C {ME}) {V}')      # 安全标签里有这次安装的编号，不改应用读不了
def sums():return dict(l.split()[::-1] for l in su(f'cd {V} && sha256sum save/* 2>/dev/null').splitlines())
def files():return su(f'ls "{BOOKS}" 2>/dev/null').split()
def unlike(was):now=sums();return [k for k in sorted({*now,*was}) if now.get(k)!=was.get(k)]
def seed(word):                                            # 摆一份存档进去：两格，加一本小账
    su(f'mkdir -p {V}/save')
    for n in('sc_slot00','system'):apk.adb('push',str(SRC/n),f'{V}/save/{n}')
    su(f'cp {V}/save/sc_slot00 {V}/save/sc_slot07; echo {word} > {V}/save/crest_07; echo 0 > {V}/voyage');own()
def playing():go();until(lambda:'出声' in log(),40);time.sleep(2)
def home():n=log().count('[备份]');key('HOME');return until(lambda:log().count('[备份]')>n and log().split('[备份]')[-1].splitlines()[0].strip(),6)
def install():su(f'rm -rf {D}/小航海时代');fresh();su(f'am force-stop {APP}');apk.bring(PACK)
def books():
    """退到后台自动出一份进“下载”，没变化不出；一天只留最后一份，留五天"""
    install();t0=int(time.time());seed('头一天');playing();r=home();say(r and '放好了' in r and len(files())==1 and files()[0].endswith('.hlsave'),'退到后台，自动出一份',f'{r}；{files()}');playing();r=home();say(not r and len(files())==1,'没变化不再出',r)
    su('settings put global auto_time 0')
    try:
        for i in range(1,7):su(f'date @{t0+i*86400} >/dev/null');seed(f'第{i}天');playing();home()
    finally:su(f'date @{int(time.time())} >/dev/null; settings put global auto_time 1')
    L=files();say(len(L)==5,'玩了七天，留最近五天',' '.join(re.sub(r'\D*(\d{8})-.*',r'\1',x) for x in L))
def back():
    """卸载重装以后备份还在，选它就恢复，逐字节一样"""
    install();seed('卸载以前');playing();home();was=sums();last=files()[-1];su(f'pm uninstall {APP}');apk.install();L=files();say(L==[last],'卸载重装，备份还在',f'{len(L)} 份')
    fresh();su(f'mkdir -p {V}/save; echo 旧的 > {V}/save/sc_slot03');own();pick(last,'小航海时代','存档备份');press('不恢复');say(list(sums())==['save/sc_slot03'],'选了备份，说不恢复，存档没动',' '.join(sums()));time.sleep(.8)
    pick(last,'小航海时代','存档备份');ask=until(lambda:(m:=re.search(r'text="(恢复这份[^"]*)"',ui())) and m[1]) or '没问';press('恢复');r=until(lambda:(m:=re.search(r'\[恢复\] (.*)',log())) and m[1]);say(not unlike(was),'选了备份，恢复，逐字节一样',f'{ask.replace("&#10;","／")}；{r}；{len(was)} 个文件，不同 {unlike(was)}');L=files();say(any('恢复前' in x for x in L),'　恢复前先留了一份',f'{len(L)} 份')
def live():
    """游戏开着时恢复：先不动正在用的，自己重开再换上。新后缀的在文件管理里点，老后缀 .zip 的从分享进来"""
    install();seed('要恢复的');playing();home();was=sums();last='小航海时代存档-20261220-1200.hlsave';su(f'mv "{BOOKS}/{files()[-1]}" "{BOOKS}/{last}"; am force-stop {APP}')      # 改个日子：名字只到分钟，马上又要出一份，会盖掉它
    seed('后来玩的');playing();pid=su(f'pidof {APP}').strip();manager();time.sleep(1.5);[press(x) for x in ('小航海时代','存档备份',last)];until(lambda:'Just once' in ui() or '恢复这份' in ui(),15);find('Just once') and (find(apk.TRY) and press(apk.TRY),press('Just once'));q=until(lambda:'恢复这份' in ui(),15);say(q,'在文件管理里点备份，直接问要不要恢复','问了' if q else '没问');press('不恢复');time.sleep(1)
    su(f'mv "{BOOKS}/{last}" "{BOOKS}/{last[:-7]}.zip"');share(last[:-7]+'.zip','小航海时代','存档备份');press('恢复');until(lambda:'装好了，等重开' in log(),10);k=unlike(was);say(k,'游戏开着时恢复，先不动正在用的',f'和备份不同 {k}')
    press('重新打开');r=until(lambda:'存档换上了' in log(),30);time.sleep(1);new=su(f'pidof {APP}').strip();say(r and new and new!=pid and not unlike(was),'　自己重开，换上了',f'进程 {pid} → {new}，不同 {unlike(was)}')
# ==================== 日志 ====================
def crash():
    """崩一次：下回打开问一次，日志里有崩在哪，一点就发得出，里头没有存档；再开不问"""
    state=lambda:su(f'cat $(ls -d {ME}/logs/*/ | tail -1)state');fresh();su(f'kill -SEGV $(pidof {APP})');time.sleep(2);go(False);ready();old=su(f'cat $(ls -d {ME}/logs/*/ | tail -2 | head -1)*.txt');at=next((l for l in old.splitlines() if 'CRASH sig=11' in l),'没有');say('上一回　没有正常退出' in log() and at!='没有','崩了，下回认得出，日志里有崩在哪',at[:90]);ask=until(lambda:(m:=re.search(r'text="(上回游戏没有正常退出[^"]*)"',ui())) and m[1],15) or '没问';say(ask!='没问','问一次要不要发日志',ask.replace('&#10;','／'))
    press('发日志');u=until(lambda:'小航海时代日志-' in ui(),15);n=su(f'ls /data/data/{APP}/cache/发出/').strip();say(bool(u) and n,'一点就弹出系统的分享',n);p=apk.C.GEN/'log.zip';apk.adb('pull',f'/data/data/{APP}/cache/发出/{n}',str(p))
    with zipfile.ZipFile(p) as z:L=z.namelist();say(z.testzip() is None and len(L)==2 and all(i.endswith('.txt') for i in L),'　装的只有日志',' '.join(L))
    p.unlink();key('BACK');time.sleep(1);key('HOME');until(lambda:state().startswith('A'),6);go(False);ready();say('没有正常退出' not in ui(),'再开不问',page()[0]);a,b=map(int,re.search(r'(\d+)x(\d+)',su('wm size')).groups());w=max(a,b);tap(w*.93,w*.037);u=until(lambda:'小航海时代日志-' in ui(),15);say(bool(u),'导入页角上的“发日志”，一点就弹','弹了' if u else '没弹')
PARTS=dict(talk=talk,near=near,sour=sour,later=later,cuts=cuts,room=room,hunt=hunt,come=come,books=books,back=back,live=live,crash=crash)
def clean():su(f'rm -rf {D}/*.hailu* {D}/*.zip {D}/微信 {D}/解开 {D}/小航海时代 {T}/fill* /sdcard/u.xml')
apk.root();su(f'am force-stop {APP}; pm clear {APP}');clean();assert free()>11e9,f'模拟器的盘只剩 {free()/1e9:.1f} GB，要 11 GB'
try:
    for i,k in enumerate(sys.argv[3:] or PARTS):
        t0=time.time();clean();k in('near','crash','books','back','live') or give()
        try:PARTS[k]()
        except(AssertionError,OSError,IndexError) as e:                    # 页面不在该在的地方：留张图，记一笔，接着跑下一段
            f=apk.C.GEN/f'shots/没走完-{k}.png';f.parent.mkdir(exist_ok=True);f.write_bytes(sp.run([*apk.ADB,'exec-out','screencap','-p'],capture_output=True).stdout);say(False,f'{k} 没走完',f'{e}　{f}')
        print(f'　　（{k} {time.time()-t0:.0f} 秒）',flush=True)
finally:clean()
print(f'{"全过" if not bad else "没过："+"；".join(bad)}（{count} 项，掐断照第 {SEED} 号随机数）');sys.exit(len(bad))
