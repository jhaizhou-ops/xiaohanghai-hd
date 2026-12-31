"""照玩家那样开了关、关了再开：twicewin.py [哪几种]。不走遥控，关就是点窗口上的叉；存档、日志在测试夹里。看两样：关了以后进程几秒退干净；第二回开得开不开、到没到标题、有没有弹框挡着"""
import ctypes,os,re,shutil,subprocess as sp,sys,time
from ctypes import wintypes as W
from pathlib import Path
H=Path(__file__).resolve().parent;E=str(H/'小航海时代.exe');U=ctypes.windll.user32
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
U.GetWindowThreadProcessId.argtypes=[W.HWND,ctypes.POINTER(W.DWORD)];U.PostMessageW.argtypes=[W.HWND,W.UINT,ctypes.c_void_p,ctypes.c_void_p];U.GetWindow.argtypes=[W.HWND,W.UINT];U.GetWindow.restype=W.HWND
def wins(pid):                                              # 这个进程看得见的窗口，从上到下：[(句柄, 类, 标题, 有没有卡死)]
    o=[];F=ctypes.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM)
    def f(h,_):
        d=W.DWORD();U.GetWindowThreadProcessId(h,ctypes.byref(d))
        if d.value==pid and U.IsWindowVisible(h):c=ctypes.create_unicode_buffer(99);t=ctypes.create_unicode_buffer(99);U.GetClassNameW(h,c,99);U.GetWindowTextW(h,t,99);o.append((h,c.value,t.value,bool(U.IsHungAppWindow(h))))
        return True
    U.EnumWindows(F(f),0);return o
U.FindWindowExW.argtypes=[W.HWND,W.HWND,W.LPCWSTR,W.LPCWSTR];U.FindWindowExW.restype=W.HWND;U.SendMessageTimeoutW.argtypes=[W.HWND,W.UINT,ctypes.c_void_p,ctypes.c_void_p,W.UINT,W.UINT,ctypes.c_void_p]
def read(h):                                                # 弹框上写着什么
    k=None;o=[]
    while True:
        k=U.FindWindowExW(h,k,'Static',None)
        if not k:return ' '.join(o).replace('\n',' ')[:160]
        b=ctypes.create_unicode_buffer(900);U.SendMessageTimeoutW(k,0xD,900,ctypes.addressof(b),2,900,None);o.append(b.value)
def log(h):R=sorted((h/'logs').glob('*')) if (h/'logs').exists() else [];return ''.join(f.read_text(encoding='utf-8',errors='replace') for f in (sorted(R[-1].glob('*.txt')) if R else []))
def go(h,**e):
    env={k:v for k,v in os.environ.items() if k not in('REMOTE','GPU')};env.update(GAME_HOME=h.as_posix(),SILENT='1',BOX='1',**e);return sp.Popen([E],cwd=H,env=env,stdout=sp.DEVNULL,stderr=sp.DEVNULL)
def upto(p,h,pat,t=60):
    end=time.time()+t
    while time.time()<end and p.poll() is None:
        if re.search(pat,log(h)):return True
        time.sleep(.2)
    return False
def close(p,t=30):                                          # 点叉，几秒退干净
    b=time.time()
    for x in wins(p.pid):
        if x[1]=='uw4kit':U.PostMessageW(x[0],0x10,None,None)
    try:p.wait(t);return round(time.time()-b,1)
    except sp.TimeoutExpired:return None
def key(p,v,s=.1):
    for x in wins(p.pid):
        if x[1]=='uw4kit':U.PostMessageW(x[0],0x100,v,1);time.sleep(s);U.PostMessageW(x[0],0x101,v,0xC0000001)
READY=r'>>> nnMain'
def again(name,h,first):
    n=len(list((h/'logs').glob('*'))) if (h/'logs').exists() else 0;q=go(h);ok=upto(q,h,READY,60);time.sleep(8);w=wins(q.pid);新=len(list((h/'logs').glob('*')))>=min(n+1,4);码=q.poll();L=log(h);崩=re.findall(r'\[管线\].*|崩在.*|\[显卡\] 出错.*',L)
    框=[x for x in w if x[1]=='#32770'];死=[x for x in w if x[3]];字=' / '.join(read(x[0]) for x in 框);t=close(q) if 码 is None and not 框 else None
    if 框:
        上=w.index(框[0])<min([i for i,x in enumerate(w) if x[1]=='uw4kit'] or [99])
        for x in 框:U.PostMessageW(x[0],0x10,None,None)
        time.sleep(1);t=close(q)
    if q.poll() is None:q.kill()
    print('过　' if ok and 码 is None and not 死 and t is not None else '不对',name,f'｜{first}｜第二回：到标题 {ok}，'+('还开着' if 码 is None else f'自己退了 {码}'),f'卡死 {len(死)}',f'弹框 {len(框)}'+(f'（在最上面 {上}）{字}' if 框 else ''),f'关掉用 {t} 秒',*崩[:2],flush=True)
def new(name):h=H/'两回'/name;shutil.rmtree(h,ignore_errors=True);h.mkdir(parents=True);return h
def pipes(h):[shutil.copy(f,h) for f in (H/'home').glob('pipes*')]
def 标题():h=new('标题');pipes(h);p=go(h);upto(p,h,READY);time.sleep(6);t=close(p);p.poll() is None and p.kill();again('到标题就关',h,f'头一回关掉用 {t} 秒')
def 备着():h=new('备着');p=go(h,COLD='77');upto(p,h,r'资源包\] 核对|\[准备\]|找了',40);time.sleep(4);t=close(p);left=p.poll() is None;left and p.kill();again('头一回准备页没走完就关',h,f'头一回关掉用 {t} 秒')
def 马上():h=new('马上');pipes(h);p=go(h);upto(p,h,READY);time.sleep(5);[U.PostMessageW(x[0],0x10,None,None) for x in wins(p.pid) if x[1]=='uw4kit'];time.sleep(.3);again('点了叉马上再双击',h,'头一回还没退完');p.poll() is None and p.kill()
def 全屏():h=new('全屏');pipes(h);p=go(h);upto(p,h,READY);time.sleep(5);key(p,0x7A);time.sleep(3);t=close(p);p.poll() is None and p.kill();again('按 F11 全屏以后关',h,f'头一回关掉用 {t} 秒')
def 开局():
    h=new('开局');pipes(h);p=go(h);upto(p,h,READY);time.sleep(9)
    for v,s in((0x0D,5),(0x0D,4),(0x27,1.2),(0x0D,2.5),(0x0D,3),*[(0x0D,.8)]*16):key(p,v);time.sleep(s)
    t=close(p);p.poll() is None and p.kill();again('开了新局、走到街上再关',h,f'头一回关掉用 {t} 秒，存档 {len(list((h/"voyage").rglob("*")))} 个')
def 硬杀():h=new('硬杀');pipes(h);p=go(h);upto(p,h,READY);time.sleep(6);p.kill();p.wait();again('没正常退出（任务管理器结束）',h,'硬杀')
def 坏缓存():
    h=new('坏缓存');pipes(h)
    for f in h.glob('pipes*'):b=bytearray(f.read_bytes());b[len(b)//2:len(b)//2+4096]=bytes(4096);f.write_bytes(bytes(b[:len(b)*3//4]))
    again('着色器缓存写坏了一半',h,'摆成坏的')
def 卡死():                                                 # 头一个挂起不动（像卡死），第二个该说清楚怎么办
    h=new('卡死');pipes(h);p=go(h);upto(p,h,READY);time.sleep(4);k=ctypes.windll.kernel32.OpenProcess(0x1F0FFF,0,p.pid);ctypes.windll.ntdll.NtSuspendProcess(W.HANDLE(k));time.sleep(1);q=go(h);b=time.time();x=[]
    while time.time()-b<30 and not x and q.poll() is None:x=[w for w in wins(q.pid) if w[1]=='#32770'];time.sleep(.3)
    print('过　' if x and '没有退干净' in read(x[0][0]) else '不对','头一个卡死了再双击',f'｜{time.time()-b:.0f} 秒后弹框：',read(x[0][0]) if x else '没弹',flush=True);q.kill();p.kill()
def 旧缓存():
    h=new('旧缓存');pipes(h)
    for f in h.glob('pipes*'):b=f.read_bytes();b=b[:-24] if b[-24:-16]==b'UW4PIPE1' else b;f.write_bytes(b)
    again('旧版存的缓存（没有校验）',h,'摆成旧写法')
def 显卡起不来():
    h=new('显卡起不来');q=go(h,NO_HALF=' ');b=time.time();x=[]
    while time.time()-b<25 and not x and q.poll() is None:x=[w for w in wins(q.pid) if w[1]=='#32770'];time.sleep(.3)
    L=log(h);print('过　' if x and '用不了' in L else '不对','显卡起不来：弹框，日志也有',read(x[0][0])[:40] if x else '没弹',re.findall(r'\[显卡\].*',L)[:2],flush=True);q.kill()
def 又点():                                                 # 头一个好好开着，再双击：不开第二个，头一个还在
    h=new('又点');pipes(h);p=go(h);upto(p,h,READY);time.sleep(4);q=go(h)
    try:码=q.wait(20)
    except sp.TimeoutExpired:码=None;q.kill()
    print('过　' if 码==0 and p.poll() is None else '不对','好好开着又双击',f'｜第二个退出码 {码}，头一个{"还在" if p.poll() is None else "没了"}',flush=True);close(p);p.poll() is None and p.kill()
def 玩过(name):                                              # 真玩一小会儿、正常关：存档、设置、资源包记号都齐了，再去弄坏
    h=new(name);pipes(h);p=go(h);upto(p,h,READY);time.sleep(9)
    for v,s in((0x0D,5),(0x0D,4),(0x27,1.2),(0x0D,2.5),(0x0D,3),*[(0x0D,.8)]*16):key(p,v);time.sleep(s)
    close(p);p.poll() is None and p.kill();return h
def half(f):b=f.read_bytes();f.write_bytes(b[:len(b)//2])
def 弄坏():
    B=玩过('底子');F=sorted(f.relative_to(B).as_posix() for f in B.rglob('*') if f.is_file() and 'logs' not in f.parts and '文档' not in f.parts);print('　　 玩过一回留下的：',F,flush=True)
    for f in F:
        if f.startswith('pipes') or f.endswith('.lock'):continue
        for how in('截半','清空'):
            h=H/'两回'/('坏_'+f.replace('/','_')+how);shutil.rmtree(h,ignore_errors=True);shutil.copytree(B,h);shutil.rmtree(h/'logs',ignore_errors=True);half(h/f) if how=='截半' else (h/f).write_bytes(b'');again(f'{f} {how}',h,'弄坏')
def 坏档():                                                 # 拿样本夹里那份真备份（uw4-gpu/样本/Windows出的.zip），一样样截半、清空
    import zipfile;V=H/'两回/真存档';shutil.rmtree(V,ignore_errors=True);zipfile.ZipFile(next((H.parent/'样本').glob('Windows出的.zip'))).extractall(V);(V/'save.tsv').unlink();F=sorted({re.sub(r'\d+$','',f.name):f.relative_to(V).as_posix() for f in V.rglob('*') if f.is_file() and f.stat().st_size}.values());print('　　 存档里有',F,flush=True)
    for f in F:
        h=new('档_'+f.replace('/','_'));pipes(h);shutil.copytree(V,h/'voyage');half(h/'voyage'/f);again(f'{f} 截半',h,'弄坏')
def 别家缓存():                                             # 换了显卡、换了驱动：内容完整，可不是这块卡的
    h=new('别家缓存');I=next((H/'home').glob('pipes-intel*'));N=next((H/'home').glob('pipes-nv*'));shutil.copy(I,h/N.name);shutil.copy(N,h/I.name);again('缓存是另一块显卡的',h,'两份对调')
    h=new('旧驱动');[shutil.copy(f,h) for f in(I,N)]
    import struct
    for f in h.glob('pipes*'):                             # 头里那 16 字节是驱动的身份，改掉；末尾的校验照新内容重算
        b=bytearray(f.read_bytes());n=len(b)-24;b[16:32]=bytes(16);x=0xcbf29ce484222325^n;M=(1<<64)-1;q=b[:n]
        for i in range(0,n-n%8,8):x=((x^struct.unpack_from('<Q',q,i)[0])*0x100000001b3)&M;x^=x>>29
        x=((x^int.from_bytes(q[n-n%8:],'little'))*0x100000001b3)&M;b[n+16:n+24]=struct.pack('<Q',x);f.write_bytes(b)
    again('缓存是旧驱动留下的',h,'改了头里的身份')
for n in(sys.argv[1].split(',') if len(sys.argv)>1 else '标题,备着,马上,全屏,开局,硬杀,坏缓存,旧缓存,卡死,又点,显卡起不来'.split(',')):
    try:globals()[n]()
    except Exception as e:print('不对',n,repr(e)[:300],flush=True)
print('走完',flush=True)
