"""导入那一页的尺子，在 Windows 上真开窗口走：bringwin.py out。下载、桌面、各盘都是假的（BRING_ROOT），不碰这台电脑主人的东西；点的是窗口里真的按钮。
每样各开一个干净的家：旁边有、下载第五层、桌面、盘上第三层、解压开的、没下完、套了一层、版号不对、坏一个字节、什么都没有、双击打开、已经开着又双击一个；再开一回不重核。"""
import hashlib,os,re,shutil,struct,subprocess as sp,sys,threading,time,zipfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
HERE=Path(__file__).resolve().parent;PACK=next(HERE.parent.glob('*.hailu'));T=Path(sys.argv[1]).resolve();sp.run(['powershell','-NoProfile','-Command',f"Get-Process|?{{$_.Path -like '{T}\\*'}}|Stop-Process -Force"]);time.sleep(.5);shutil.rmtree(T,ignore_errors=True);T.mkdir(parents=True)      # 上回没收干净的，只停自己这个目录里的
BAD=[];G=threading.Lock();NAME=PACK.name;OK='核对 .*好了'
def say(what,ok,got=''):
    with G:print('过　' if ok else '不对',what,got,flush=True);ok or BAD.append(what)
class Case:
    def __init__(s,name,args=(),app=None,home=None,**env):
        s.name=name;s.d=T/name;s.app=s.d/'app';s.home=home or s.d/'home';s.root=s.d/'root';[(s.root/n).mkdir(parents=True,exist_ok=True) for n in('Downloads','Desktop','disk')];s.home.mkdir(exist_ok=True)
        if not s.app.exists():
            s.app.mkdir();[os.link(f,s.app/f.name) for f in HERE.iterdir() if f.suffix in('.exe','.dll') and f.name!='骰子.exe'];sp.run(['cmd','/c','mklink','/J',str(s.app/'game'),str(HERE/'game')],stdout=sp.DEVNULL,check=True)
            [shutil.copy(f,s.home/f.name) for f in (HERE.parent/'game/home').glob('pipes-*.bin')]
        s.env=env
    def go(s,*args,n=0,**more):
        s.logf=s.d/f'log{n}.txt';s.rem=s.home/'remote.txt';e={**os.environ,'GPU':'Intel','SILENT':'1','BRING':'1','REMOTE':str(s.rem),'GAME_HOME':str(s.home),'BRING_ROOT':s.root.as_posix(),**more};e={k:v for k,v in e.items() if v}
        s.p=sp.Popen([str(s.app/'小航海时代.exe'),*args],cwd=s.app,env=e,stdout=s.logf.open('wb'),stderr=sp.STDOUT);return s
    def log(s):return s.logf.read_text(encoding='utf-8',errors='replace')
    def see(s,pat,t=70):
        end=time.time()+t
        while time.time()<end:
            m=re.search(pat,s.log())
            if m:return m
            if s.p.poll() is not None:break
            time.sleep(.1)
        return re.search(pat,s.log())
    def tell(s,*L):
        f=s.home/'r.tmp';f.write_text('\n'.join(L)+'\n',encoding='utf-8')
        for _ in range(100):
            if not s.rem.exists():break
            time.sleep(.05)
        os.replace(f,s.rem)
    def shot(s):s.tell('wait .4',f'shot BT_{s.name}');time.sleep(1.2)
    def end(s):
        if s.p.poll() is None:
            s.tell('quit')
            try:s.p.wait(12)
            except sp.TimeoutExpired:s.p.kill()
        return s.p.returncode
def said(c):m=re.findall(r'\[资源包\] 说：(.*)',c.log());return m[-1] if m else '（没说话）'
def title(c,what):m=c.see(r'\[准备\] .*');say(what,bool(m) and not re.search(r'\[RED\]|\[崩\]|缺图',c.log()),m[0][:60] if m else c.log()[-300:])
def found(name,put,moves=True):
    c=Case(name);put(c);c.go();title(c,f'{name}：不问，直接导，进标题');say(f'{name}：没停下来问',said(c)=='（没说话）',said(c));k=re.search(r'核对 ([\d.]+) 秒',c.log());print('    核对',k and k[1],'秒',flush=True);say(f'{name}：{"搬到了游戏旁边" if moves else "原地用"}',(c.app/NAME).exists()==moves);c.end();return c
def refuse(name,put,word):
    c=Case(name);put(c);c.go();c.see('说：.*］');say(f'{name}：说得清，只一颗按钮',word in said(c) and said(c).endswith('［换一个］' if name!='什么都没有' else '［选资源包］'),said(c));c.shot();say(f'{name}：不黑屏不停机，关得掉',c.p.poll() is None and c.end()==0)
def link(rel):
    def f(c):p=c.root/rel;p.parent.mkdir(parents=True,exist_ok=True);os.link(PACK,p)
    return f
def beside():
    c=Case('旁边');os.link(PACK,c.app/NAME);c.go();title(c,'旁边有：不问，直接进标题');say('旁边有：没停下来问',said(c)=='（没说话）',said(c));c.end();t=time.time();c.go(n=1);title(c,'再开一回');say('再开一回：不重核','核对' not in c.log(),f'{time.time()-t:.1f} 秒');c.end()
    os.remove(c.app/NAME);c.go(n=2);c.see('说：.*］');say('包被删了：回到导入那一页，一颗“选资源包”',said(c).startswith('还要导入资源包') and said(c).endswith('［选资源包］'),said(c));c.end()
def opened():
    def put(c):d=c.root/'Downloads/解开的';d.mkdir();sp.run(['tar','-xf',str(PACK),'-C',str(d)],check=True)
    c=found('解压开的',put,False);shutil.rmtree(c.root/'Downloads/解开的',ignore_errors=True)
def half():
    def put(c):
        with PACK.open('rb') as a,(c.root/'Downloads/小航海时代-资源包-1.hailu.crdownload').open('wb') as b:
            for _ in range(20):b.write(a.read(1<<26))
    refuse('没下完',put,'还没下载完整')
def nested():
    def put(c):
        with zipfile.ZipFile(c.root/'Desktop/资源包.zip','w') as z:z.writestr(NAME,b'x'*1000)
    refuse('套了一层',put,'外面还套着一层')
def other():
    def put(c):
        with zipfile.ZipFile(PACK) as z:b=z.read('res.tsv')
        L=b.split(b'\n');h=L[0].split(b'\t');h[2]=b'9';L[0]=b'\t'.join(h)
        with zipfile.ZipFile(c.root/'Downloads/小航海时代-资源包-9.hailu','w') as z:z.writestr('res.tsv',b'\n'.join(L))
    refuse('版号不对',put,'第 9 版')
def broken():
    c=Case('坏一个字节');p=c.app/NAME;shutil.copyfile(PACK,p)
    with p.open('r+b') as f:k=p.stat().st_size//2//16384*16384+100;f.seek(k);b=f.read(1);f.seek(k);f.write(bytes([b[0]^1]))
    c.go();c.see('说：.*］');say('坏一个字节：说得清','坏了' in said(c),said(c)+'｜'+''.join(re.findall(r'坏了：\S+',c.log())));c.shot();say('坏一个字节：关得掉',c.end()==0);p.unlink();os.link(PACK,p);c.go(n=1);title(c,'坏一个字节：换一份好的，能进');c.end()
def none():refuse('什么都没有',lambda c:None,'还要导入资源包才能开始玩')
def double():
    c=Case('双击打开');p=c.root/'别处/我的包.bin';p.parent.mkdir();os.link(PACK,p);c.go(str(p));title(c,'双击资源包：不问，直接导入进标题');c.end()
    c=Case('开着又双击');p=c.root/'别处/我的包.hailu';p.parent.mkdir();os.link(PACK,p);c.go(ONE_ONLY='1');c.see('说：还要');a=c.p,c.logf;c.go(str(p),n=1,ONE_ONLY='1',REMOTE='');q=c.p;r=q.wait(20);c.p,c.logf=a;say('开着又双击：第二个自己退',r==0,r);title(c,'开着又双击：头一个接着导入，进标题');c.end()
def disk():                                                  # 翻各盘慢，打开时不翻，点了“帮我找”才翻
    c=Case('盘上第三层');link('disk/x/y/z.bin')(c);c.go(BRING_PICK=' ');c.see('说：还要.*］');say('盘上第三层：打开时不翻，一颗“选资源包”',said(c).endswith('［选资源包］'),said(c));c.tell('click .633 .911');c.see('说：还没有选.*］');c.tell('click .70 .911');title(c,'盘上第三层：点“帮我找”，进标题');say('盘上第三层：搬到了游戏旁边',(c.app/NAME).exists());c.end()
def pick():                                                  # 点“选资源包”：没选、选了夹子、选错了文件。选文件那个系统的框点不着，用 BRING_PICK 顶替它的回话
    c=Case('没选');c.go(BRING_PICK=' ');c.see('说：还要');c.tell('click .633 .911');m=c.see('说：还没有选.*］');say('没选就退回来：多一颗“帮我找”',bool(m) and '［选资源包｜帮我找］' in m[0],m and m[0]);c.shot();p=c.root/'Desktop/后来下好的.hailu';os.link(PACK,p);c.tell('click .70 .911');title(c,'点“帮我找”：后来下好的找到了，进标题');c.end()
    c=Case('选夹子');p=c.root/'别处/深/更深/x.zip';p.parent.mkdir(parents=True);os.link(PACK,p);c.go(BRING_PICK=(c.root/'别处').as_posix());c.see('说：还要');c.tell('click .633 .911');title(c,'选了它在的夹子：往里翻到，进标题');c.end()
    c=Case('选错');p=c.root/'别处/照片.jpg';p.parent.mkdir();p.write_bytes(b'x'*9999);c.go(BRING_PICK=p.as_posix());c.see('说：还要');c.tell('click .633 .911');m=c.see('说：这个文件不是.*］');say('选错了文件：说得清，一颗“换一个”',bool(m) and m[0].endswith('［换一个］'),m and m[0]);c.shot();c.end()
def locked():                                                # 游戏夹子不许写（放在 Program Files 那样）：真抄一份，整夹拒写
    c=Case('不许写');os.rmdir(c.app/'game')
    for f in list(c.app.iterdir()):f.unlink();shutil.copy2(HERE/f.name,f)      # 硬链接共用一份权限，锁了这儿别处也锁
    sp.run(['robocopy',str((HERE/'game').resolve()),str(c.app/'game'),'/E','/XJ','/MT:8','/NFL','/NDL','/NJH','/NJS','/XD','out'],stdout=sp.DEVNULL);p=c.root/'Downloads'/NAME;os.link(PACK,p);look=lambda:sorted((str(f.relative_to(c.app)),f.stat().st_mtime_ns) for f in c.app.rglob('*'));was=look()
    sp.run(['icacls',str(c.app),'/deny','*S-1-1-0:(OI)(CI)(WD,AD,WEA,WA,DC,DE)'],stdout=sp.DEVNULL,check=True)
    try:
        try:(c.app/'试.txt').write_text('x');say('不许写：拒写真的生效',False)
        except PermissionError:say('不许写：拒写真的生效',True)
        c.go();title(c,'不许写：照样导入，进标题');say('不许写：退回直接读原处，不报错',p.exists() and not (c.app/NAME).exists(),''.join(re.findall(r'没搬成.*',c.log())));c.end();c.go(n=1);title(c,'不许写：再开一回');say('不许写：再开不重核','核对' not in c.log());c.end();say('不许写：游戏夹子里一个字没动',look()==was)
    finally:sp.run(['icacls',str(c.app),'/remove:d','*S-1-1-0'],stdout=sp.DEVNULL)
def killed():                                                # 导入时随处杀掉：两处加起来总有一份整的，不多不少；最后还能进
    import random;random.seed(5);c=Case('随处杀');a=c.root/'Downloads'/NAME;b=c.app/NAME;os.link(PACK,a);size=PACK.stat().st_size;R=[];moved=0
    for k in range(12):
        if b.exists():os.rename(b,a)
        (c.home/'资源包.txt').unlink(missing_ok=True);c.go(n=k);t=time.time();wait=random.uniform(1,9)
        while time.time()-t<(30 if k%2 else wait):           # 单数回：一看见搬过去就杀，正掐在搬完、还没记下来的当口
            if k%2 and b.exists():break
            time.sleep(.001 if k%2 else .02)
        c.p.kill();c.p.wait();have=[f for f in(a,b) if f.exists()];moved+=b.exists();R.append(len(have)==1 and have[0].stat().st_size==size)
    say('随处杀 12 回：每回都正好有一份整的',all(R),f'{sum(R)} 回对，其中 {moved} 回已经搬过去了');c.go(n=99);title(c,'随处杀以后：再开，能进');c.end();h=hashlib.sha256()
    with b.open('rb') as f:
        while x:=f.read(1<<22):h.update(x)
    say('随处杀以后：包一字不差',h.hexdigest()==hashlib.sha256(PACK.read_bytes()).hexdigest())
def cloud():
    def put(c):p=c.root/'Downloads'/NAME;p.write_bytes(b'x'*5000);sp.run(['attrib','+o',str(p)],check=True)
    refuse('网盘占位',put,'还在网盘里')
def held():                                                  # 别的程序攥着资源包：网盘、下载软件下完了还开着写，照样要能导；内容不对又还在写，是没下完；一样共享都不给，说清被谁占着（2026-12-27 前两种都报成“坏了”）
    c=Case('有人开着写');p=c.root/'Downloads'/NAME;shutil.copyfile(PACK,p)
    with p.open('r+b'):c.go();title(c,'有人开着写：照样导入，进标题');c.end()
    c=Case('还在写');p=c.root/'Downloads'/NAME;shutil.copyfile(PACK,p)
    with p.open('r+b') as f:f.seek(1500000100);b=f.read(1);f.seek(1500000100);f.write(bytes([b[0]^1]));f.flush();c.go();c.see('说：.*］');say('还在写：说没下完，不说坏了','还没下载完整' in said(c),said(c));c.end()
    p.unlink();c=Case('独占');p=c.root/'Downloads'/NAME;shutil.copyfile(PACK,p);import ctypes;k=ctypes.windll.kernel32;k.CreateFileW.restype=ctypes.c_void_p;h=k.CreateFileW(str(p),0xC0000000,0,None,3,0,None);c.go();c.see('说：.*］');say('独占：说被别的程序占着','正被别的程序占着' in said(c),said(c));c.end();k.CloseHandle(ctypes.c_void_p(h));p.unlink()
def unmapped():                                              # 网络盘、虚拟盘不让映射：抄一份到本机存档那边，照样能玩
    c=Case('映射不上');link('Downloads/'+NAME)(c);c.go(PACK_NOMAP='Downloads');title(c,'映射不上：抄到本机，进标题');say('映射不上：本机那份是整的',(c.home/NAME).exists() and (c.home/NAME).stat().st_size==PACK.stat().st_size,''.join(re.findall(r'抄了一份.*|没抄成.*|想抄.*',c.log())));c.end();c.go(n=1);title(c,'映射不上：再开一回');say('映射不上：再开不重核','核对' not in c.log());c.end();(c.home/NAME).unlink(missing_ok=True)
JOBS=[beside,lambda:found('下载第五层',link('Downloads/a/b/c/d/小航海时代-资源包-1(1).hailu.zip')),lambda:found('桌面',link('Desktop/新建文件夹/包')),disk,opened,half,nested,other,broken,none,double,cloud,pick,locked,killed,held,unmapped]
def run(f):
    try:f()
    except BaseException as e:import traceback;say(getattr(f,'__name__','')+' '+repr(e),False,traceback.format_exc()[-500:])
only=sys.argv[2:];JOBS=[j for i,j in enumerate(JOBS) if not only or str(i) in only]
with ThreadPoolExecutor(4) as e:list(e.map(run,JOBS))
S=HERE/'game/main/coasts/sailing';shutil.rmtree(T/'图',ignore_errors=True);(T/'图').mkdir();[shutil.move(str(f),str(T/'图'/f.name)) for f in S.glob('BT_*')]
print('不过的',BAD or '没有')
print('走完',flush=True)
