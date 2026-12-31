"""“存档和日志”在 Windows 上真开着游戏走：carrywin.py out。存档是造的，文档夹在测试目录里，不碰这台电脑主人的东西。
自动备份、没变化不出第二份、手动备份、恢复一份 iPhone 出的（自己重开、逐字节一样、先留一份）、坏备份不动、发日志（没存档没用户名）、故意崩一次再开。"""
import getpass,hashlib,os,re,shutil,subprocess as sp,sys,time,zipfile
from pathlib import Path
HERE=Path(__file__).resolve().parent;T=Path(sys.argv[1]).resolve();sp.run(['powershell','-NoProfile','-Command',f"Get-Process|?{{$_.Path -like '{T}\\*'}}|Stop-Process -Force"]);time.sleep(.5);shutil.rmtree(T,ignore_errors=True);T.mkdir(parents=True)      # 上回没收干净的，只停自己这个目录里的
H=T/'home';V=H/'voyage';D=H/'文档';B=D/'存档备份';BAD=[];SRC=HERE/'game/main/towns/host/run/save';H.mkdir()
[shutil.copy(f,H/f.name) for f in (HERE.parent/'game/home').glob('pipes-*.bin')]
def say(what,ok,got=''):print('过　' if ok else '不对',what,got,flush=True);ok or BAD.append(what)
def files(d):return {p.relative_to(d).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in d.rglob('*') if p.is_file() and (p.parent.name in('save','save.homeport') or p.name in('voyage','voyage.port'))}
sha=lambda b:hashlib.sha256(b).hexdigest()
def save(k):                                               # 造一套存档：k 不同，内容不同
    b=bytearray((SRC/'sc_slot00').read_bytes());b[-9]=k;return {'save/sc_slot00':bytes(b),'save/sc_slot03':bytes(b),'save/system':(SRC/'system').read_bytes(),'save.homeport/bookA':b'A%d'%k}
for n,b in save(1).items():p=V/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b)
def bag(f,F,who):
    L=''.join(f'{sha(b)}\t{len(b)}\t{n}\n' for n,b in F.items());t=f'hailu-save\t1\t{len(F)}\t{sum(map(len,F.values()))}\t{int(time.time())-86400}\t{who}\n{L}'
    with zipfile.ZipFile(f,'w') as z:z.writestr('save.tsv',t);[z.writestr(n,b) for n,b in F.items()]
def runs():return sorted((H/'logs').glob('*')) if (H/'logs').exists() else []
def log(k=-1):R=runs();return ''.join((R[k]/n).read_text(encoding='utf-8',errors='replace') for n in('head.txt',) if (R[k]/n).exists()) if R else ''
def see(pat,t=40):
    end=time.time()+t
    while time.time()<end:
        m=re.search(pat,log())
        if m:return m
        time.sleep(.1)
def tell(*L):
    r=H/'remote.txt';f=H/'r.tmp';f.write_text('\n'.join(L)+'\n',encoding='utf-8');end=time.time()+5
    while r.exists() and time.time()<end:time.sleep(.05)
    os.replace(f,r)
env=dict(os.environ,GPU='Intel',SILENT='1',REMOTE=str(H/'remote.txt'),GAME_HOME=str(H),BOX='1')
def start():
    n=len(runs());p=sp.Popen([str(HERE/'小航海时代.exe')],cwd=HERE,env=env);end=time.time()+20
    while len(runs())==n and time.time()<end:time.sleep(.1)
    return p
def bags():return sorted(p.name for p in B.glob('*.*')) if B.exists() else []
p=start();m=see(r'\[准备\]');say('日志写进文件，开头有版本、机型、系统',all(w in log() for w in('版本　　0.1.','机型','Windows')),re.sub(r'\s+',' ',log()[:330]));say('开机自动备份一份，名字带“-自动”',len(bags())==1 and bags()[0].endswith('-自动.hlsave'),bags())
tell('quit');p.wait(15);say('退出时没变化，不出第二份',len(bags())==1,bags())
p=start();see(r'\[准备\]');say('上回正常退出，认得出','上一回　正常退出' in log(),re.findall('上一回.*',log()));tell('carry 0');m=see(r'\[搬\] 备份：(.*)');see(r'\[搬\] 说：');say('手动备份：没变化也出，说得出在哪',bool(m) and '存档备份好了' in log(),m and Path(m[1]).name)
(V/'别人放的.txt').write_text('留着');good=T/'iPhone 出的.zip';bag(good,save(7),'iPhone 0.1');bad=T/'坏的.zip';bag(bad,save(9),'iPhone 0.1');b=bytearray(bad.read_bytes());b[len(b)//2]^=1;bad.write_bytes(bytes(b));was=files(V)
tell('restore '+bad.as_posix());m=see(r'说：这份存档备份坏了.*');say('坏的备份：说得清，存档没动',bool(m) and files(V)==was,m and m[0])
n=len(runs());t=time.time();tell('restore '+good.as_posix());p.wait(30);end=time.time()+40
while len(runs())==n and time.time()<end:time.sleep(.1)
see(r'\[准备\]');say('恢复：自己重开了',len(runs())==n+1,f'{time.time()-t:.1f} 秒');was=log(-2);say('恢复：装好以后说清要重开、从哪儿接着玩',0<=was.find('恢复：装好了')<was.find('存档装好了。\n要重新打开游戏才会换上。进来以后从“载入存档”接着玩。'),re.findall('要重新打开.*',was));now=files(V);want={k:sha(b) for k,b in save(7).items()};diff=[k for k in want if now.get(k)!=want[k]];say('恢复：每个文件逐字节一样',not diff,(len(want),'个，不同',diff));say('恢复：航程夹里没进备份的文件还在',(V/'别人放的.txt').exists() and not V.with_name('voyage.old').exists());say('恢复：先把手上的留了一份',any('恢复前' in x for x in bags()),bags())
tell('bags');m=see(r'\[搬\] 共 (\d+) 份');L=re.findall(r'有一份：(.*)',log());say('列得出现有备份，写得出是谁的、第几日',bool(m) and int(m[1])==len(bags()) and all(re.search(r'，\S+，第 \d+ 日，',x) for x in L),L)
tell('carry 2');m=see(r'\[搬\] 日志：(.*\.zip)');z=zipfile.ZipFile(m[1]) if m else None;N=z.namelist() if z else [];X=b''.join(z.read(n) for n in N).decode('utf-8','replace') if z else '';say('发日志：装成一个文件',bool(N),N);say('日志里没有存档、没有用户名',bool(N) and not any('存档' in n or 'slot' in n for n in N) and getpass.getuser() not in X,f'{len(X)} 字')
tell('crash 1');q=time.time()+20
while 'CRASH' not in log() and time.time()<q:time.sleep(.2)
time.sleep(3);say('崩了：日志里有崩在哪','崩在' in log() or '[崩]' in log(),re.findall(r'\[崩\].{0,80}',log())[:1])
p=start();see(r'\[准备\]');m=see('问：上回游戏没有正常退出');say('再开：认得出上回没正常退出，问一次','没有正常退出' in log() and bool(m),re.findall('上一回.*',log()));tell('quit')
try:p.wait(15)
except sp.TimeoutExpired:p.kill()
# 拖到程序上：先是没开着，再是开着，再拖两样不相干的
def got(k,t=60):
    want={a:sha(b) for a,b in save(k).items()};end=time.time()+t
    while time.time()<end:
        if all(files(V).get(a)==h for a,h in want.items()) and '[准备]' in log():return True
        time.sleep(.2)
    return False
O=T/'拖 进来';O.mkdir();one=O/'小航海时代存档-20261226-0101.hlsave';two=O/'小航海时代存档-20261226-0202.hlsave';bag(one,save(11),'安卓 0.1');bag(two,save(12),'Mac 0.1');env['ONE_ONLY']='1';exe=str(HERE/'小航海时代.exe')
sp.Popen([exe,str(one)],cwd=HERE,env=env);say('没开着，拖新后缀的备份进来：恢复、重开、逐字节一样',got(11));time.sleep(4)
def drop(f):return sp.Popen([exe,str(f)],cwd=HERE,env={**env,'REMOTE':''}).wait(20)
r=drop(two);say('开着，再拖一份：第二个自己退，这边恢复',r==0 and got(12),r);time.sleep(4);was=files(V);junk=O/'随便.txt';junk.write_text('x'*500);L=len(log());drop(junk);time.sleep(2);a=log()[L:];pk=next(iter(sorted(HERE.parent.glob('*.hailu'))),None);L=len(log());pk and drop(pk);time.sleep(2);b=log()[L:]
say('拖不相干的：说一句，存档不动',files(V)==was and '问：' in a,re.findall('问：.*',a));say('拖资源包：已经在用，不理',bool(pk) and '问：' not in b and files(V)==was);tell('quit');time.sleep(3)
# 双击 .hlsave。先让程序把登记写到假的一处，核对；再照样临时登记一个 .hlsave 真双击，弹的是真框，真点。验完删掉。.hailu 那份是这台电脑主人的，不碰
import atexit,ctypes,winreg as R
C='Software\\Classes\\';X='Software\\uw4-test\\';U=ctypes.windll.user32
def reg(k):
    try:return R.QueryValue(R.HKEY_CURRENT_USER,k)
    except OSError:return None
def drop_(b,*N):
    for n in N:
        for k in(n+'\\shell\\open\\command',n+'\\shell\\open',n+'\\shell',n+'\\DefaultIcon',n):
            try:R.DeleteKey(R.HKEY_CURRENT_USER,b+k)
            except OSError:pass
mine=reg(C+'hailu.res\\shell\\open\\command');env.pop('ONE_ONLY');env['LINK_AT']=X;p=start();see(r'\[准备\]');tell('quit');p.wait(15);del env['LINK_AT']
W={k:reg(X+k) for k in('.hlsave','hailu.save','hailu.save\\DefaultIcon','hailu.save\\shell\\open\\command','.hailu')};drop_(X,'.hlsave','hailu.save','.hailu','hailu.res');drop_('Software\\','uw4-test')
say('登记写得对',W['.hlsave']=='hailu.save' and W['hailu.save']=='小航海时代存档备份' and W['hailu.save\\shell\\open\\command']==f'"{exe}" "%1"' and W['.hailu']=='hailu.res',W)
had=reg(C+'.hlsave')
if had:say('这台电脑上已经登记过 .hlsave，不拿它来试，双击没验',False,had)
else:
    atexit.register(drop_,C,'.hlsave','hailu.save');[R.SetValue(R.HKEY_CURRENT_USER,C+k,R.REG_SZ,W[k]) for k in W if k!='.hailu'];os.environ.update({k:v for k,v in env.items() if k!='REMOTE'});os.environ.pop('REMOTE',None);os.environ.pop('BOX',None)
    U.FindWindowW.restype=U.FindWindowExW.restype=ctypes.c_void_p;U.FindWindowExW.argtypes=[ctypes.c_void_p]*2+[ctypes.c_wchar_p]*2;U.PostMessageW.argtypes=U.SendMessageW.argtypes=[ctypes.c_void_p,ctypes.c_uint,ctypes.c_void_p,ctypes.c_void_p]
    def box(btn,t=40):                                     # 等弹框，念出上面的话，点一下
        end=time.time()+t
        while time.time()<end:
            h=U.FindWindowW('#32770','小航海时代')
            if h:
                time.sleep(.5);s=ctypes.create_unicode_buffer(900);k=None;w=''
                while True:
                    k=U.FindWindowExW(h,k,'Static',None)
                    if not k:break
                    U.SendMessageW(k,0xD,900,ctypes.addressof(s));w+=s.value
                b=next((b for b in(U.FindWindowExW(h,None,'Button',x) for x in btn) if b),None);b and U.PostMessageW(b,0xF5,None,None);time.sleep(.8);return w if b else '没有这颗按钮：'+w
            time.sleep(.2)
        return ''
    def alive():return sp.run(['powershell','-NoProfile','-Command',f"(Get-Process 小航海时代 -EA 0|?{{$_.Path -eq '{exe}'}}).Id"],capture_output=True,text=True).stdout.split()
    def shut_():                                           # 点窗口上的叉，等它自己退，下回才不会问“上回没正常退出”
        h=U.FindWindowW('uw4kit',None);h and alive() and U.PostMessageW(h,0x10,None,None);end=time.time()+15
        while alive() and time.time()<end:time.sleep(.3)
    three=O/'小航海时代存档-20261226-0303.hlsave';four=O/'小航海时代存档-20261226-0404.hlsave';bag(three,save(13),'iPhone 0.1');bag(four,save(14),'安卓 0.1');NO=['取消','Cancel'];OK=['确定','OK'];was=files(V)
    os.startfile(three);a=box(NO);time.sleep(1.5);say('没开着，双击，点取消：游戏开着，存档一个字节不动',a.startswith('恢复这份存档吗？') and files(V)==was and len(alive())==1,a.split('\n')[:3])
    os.startfile(four);a=box(NO);time.sleep(1.5);say('开着，双击，点取消：还是一个游戏，存档不动',a.startswith('恢复这份存档吗？') and files(V)==was and len(alive())==1,a.split('\n')[1:3])
    os.startfile(three);a=box(OK);b=box(OK);say('开着，双击，点确定：说装好了，重开，逐字节一样','存档装好了' in b and got(13),b.split('\n')[:1]);time.sleep(5)
    shut_();time.sleep(1.5);os.startfile(four);a=box(OK);b=box(OK)
    say('没开着，双击，点确定：说装好了，重开，逐字节一样','存档装好了' in b and got(14),b.split('\n')[:1]);time.sleep(5);shut_()
    drop_(C,'.hlsave','hailu.save')
say('.hailu 的登记没动过，.hlsave 的收干净了',reg(C+'hailu.res\\shell\\open\\command')==mine and reg(C+'.hlsave')==had,mine)
say('留的日志不过四回',len(runs())<=4,len(runs()));print('不过的',BAD or '没有')
print('走完',flush=True)
