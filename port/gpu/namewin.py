"""在海上改势力名、改主人公名，写好以后不崩：namewin.py 输出目录。真从标题出海，翻开日志的功能页，照按键走，拍图，看日志里 [起名] 后头还有没有话"""
import os,re,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];O.mkdir(exist_ok=True);[p.unlink() for p in O.glob('*.png')]
src=H/'src/main/qa/长跑/城里存.py';o=O/f'局{int(time.time())}';os.environ.update(HP_TEST='go;gold 900000;crew 90;keel 3;go',GPU='NVIDIA');[os.environ.update([x.split("=",1)]) for x in sys.argv[2:] if x[:3]=="GB_"];步=[x for x in sys.argv[2:] if x[:3]!="GB_"];sys.argv=[str(src),str(o),'存'];ns={'__file__':str(src),'__name__':'cun'};exec(compile(src.read_text(encoding='utf-8').split("if what=='杀进程':")[0],str(src),'exec'),ns);d=ns['d'];g=ns['town']();T.Walk(g).until('street',ask='B',t=60);time.sleep(3);g.p.kill();g.p.wait();g.out.close();(d/'log.txt').rename(d/'头一局.txt');os.environ['HP_TEST']='late;go'
g=ns['titled']();ns['resume'](g);w=T.Walk(g);w.until('street',ask='B',t=60);城=步[:1]==['城'];步=步[城:]
if not 城:
    w.sail('Right','Right','Right','Down');g.wait('TOWN asleep',0,60);end=time.time()+14
    while time.time()<end:g.tap('A',.5)
f=d/'remote.txt';q=d/'r.tmp'
def say(*L):
    z=time.time()+20
    while f.exists() and time.time()<z:time.sleep(.05)
    q.write_text('\n'.join(L)+'\n',encoding='utf-8');os.replace(q,f);time.sleep(.8)
# 真敲键盘走输入法：拼:字母 敲字母，拼:空格 拼:退出 拼:回车 拼:中英。五分钟内有人碰过键鼠就不敲；前台不是我们的窗口也不敲
import ctypes as C;from ctypes import wintypes as WT;U=C.windll.user32;U.GetForegroundWindow.restype=WT.HWND;U.PostMessageW.argtypes=[WT.HWND,C.c_uint,C.c_size_t,C.c_ssize_t];旧=None
class LI(C.Structure):_fields_=[('n',C.c_uint),('t',C.c_uint)]
def 闲():
    q=LI(8,0);U.GetLastInputInfo(C.byref(q));return (C.windll.kernel32.GetTickCount()-q.t)/1000
def 窗():
    out=[]
    def f(h,_):
        b=C.create_unicode_buffer(200);U.GetWindowTextW(h,b,200);k=WT.DWORD();U.GetWindowThreadProcessId(h,C.byref(k));c=C.create_unicode_buffer(300);n=WT.DWORD(300);P=C.windll.kernel32.OpenProcess(0x1000,0,k.value);C.windll.kernel32.QueryFullProcessImageNameW(P,0,c,C.byref(n));C.windll.kernel32.CloseHandle(P)
        if U.IsWindowVisible(h) and c.value.lower().startswith(str(H).lower()) and '小航海' in c.value:out.append(h)
        return True
    U.EnumWindows(C.WINFUNCTYPE(C.c_bool,WT.HWND,C.c_void_p)(f),0);return out[0] if out else None
def 敲(s):
    global 旧
    h=窗()
    if 旧 is None:
        z=闲();print('没人碰键鼠',int(z),'秒，窗口',h,flush=True)
        if z<300 or not h:sys.exit('有人在用，不敲')
        旧=U.GetForegroundWindow();U.PostMessageW(h,0x50,0,0x08040804);U.keybd_event(0x12,0,0,0);U.SetForegroundWindow(h);U.keybd_event(0x12,0,2,0);time.sleep(1.2)
    for v in {'空格':[0x20],'退出':[27],'回车':[13],'中英':[0x10],'退格':[8]}.get(s,[ord(c.upper()) for c in s]):
        if U.GetForegroundWindow()!=h:print('前台不是我们，停手',flush=True);return
        U.keybd_event(v,U.MapVirtualKeyW(v,0),0,0);time.sleep(.05);U.keybd_event(v,U.MapVirtualKeyW(v,0),2,0);time.sleep(.09)
    time.sleep(.5)
at=len(g.log())
for i,s in enumerate(步):
    a,_,b=s.partition(':')
    if a=='键':say(f'key {b} .1','wait .8')
    elif a=='点':say('click '+b.replace(',',' '),'wait .8')
    elif a=='字':say('text '+b,'wait .6')
    elif a=='内':g.tap(b,.9)
    elif a=='拼':敲(b)
    time.sleep(.7);runwin_.snap(g.p.pid,O/f'{i:02}.png')
    if g.p.poll() is not None:break
x=g.log()[at:];码=g.p.poll();print('过　' if 码 is None and re.search(r'\[起名\] \S+ 1',x) and '[崩]' not in x else '不对','程序',码,*re.findall(r'\[起名\].*|\[功能\].*|\[崩\].*',x)[:12],sep='  ',flush=True)
if 旧:U.SetForegroundWindow(旧)
try:g.close()
except Exception:pass
print('走完',flush=True)
