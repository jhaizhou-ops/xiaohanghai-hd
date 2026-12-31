"""处理器太老的那张框：gatewin.py 输出目录。CPU_OLD=1 装作太老：弹出来、话对、点了就退、日志夹里什么都没动；再平常开一回，照样进得去"""
import ctypes as C,os,subprocess as sp,sys,time;from ctypes import wintypes as W;from pathlib import Path
H=Path(__file__).resolve().parent;sys.stdout.reconfigure(encoding='utf-8',line_buffering=True);U=C.windll.user32;话='这台电脑的处理器太老，玩不了：要 2013 年以后、支持 AVX2 的。'
def 框(pid):
    out=[]
    def f(h,_):
        k=W.DWORD();U.GetWindowThreadProcessId(h,C.byref(k));c=C.create_unicode_buffer(60);U.GetClassNameW(h,c,60)
        if k.value==pid and U.IsWindowVisible(h):out.append((h,c.value))
        return True
    U.EnumWindows(C.WINFUNCTYPE(C.c_bool,W.HWND,C.c_void_p)(f),0);return out
def 字(h):
    b=C.create_unicode_buffer(400);U.GetWindowTextW(h,b,400);T=[b.value]
    def f(k,_):U.GetWindowTextW(k,b,400);T.append(b.value);return True
    U.EnumChildWindows(h,C.WINFUNCTYPE(C.c_bool,W.HWND,C.c_void_p)(f),0);return T
def say(ok,*a):print('过　' if ok else '不对',*a)
O=H/sys.argv[1];O.mkdir(exist_ok=True);家=O/'家';e=dict(os.environ,SILENT='1',GAME_HOME=str(家));p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=dict(e,CPU_OLD='1'));z=time.time()+10;w=[]
while time.time()<z and not w:w=[x for x in 框(p.pid) if x[1]=='#32770'];time.sleep(.1)
t=字(w[0][0]) if w else [];say(话 in t and t[0]=='小航海时代','弹出来，字是',t)
if w:U.PostMessageW(w[0][0],0x111,2,0)      # 只有一颗“确定”的框，钮的编号是 2
try:码=p.wait(5)
except sp.TimeoutExpired:码='没退';p.kill()
say(码==3,'点了就退，退出码',码);say(not 家.exists(),'没建存档夹、没写日志')
