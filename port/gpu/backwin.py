"""海图平常和放大的样子；窗口退到别的窗口后头降到 30 张、回到前头 60 张：backwin.py 输出目录 0 LAZY=1。退到后头发的是系统那条 WM_ACTIVATE，不真去抢前台"""
import os,re,subprocess as sp,sys,time;from pathlib import Path
分=int(sys.argv[2]);H=Path(__file__).resolve().parent;s=(H/'seizewin.py').read_text(encoding='utf-8');i=s.index("say('key 77 .1'");sys.argv=[sys.argv[0],sys.argv[1],'0',*sys.argv[3:]];exec(compile(s[:i],'seizewin.py','exec'))
def 电():
    v=[]
    for _ in range(8):v.append([float(x) for x in sp.run(['nvidia-smi','--query-gpu=power.draw,utilization.gpu','--format=csv,noheader,nounits'],capture_output=True,text=True).stdout.split(',')]);time.sleep(.7)
    return '显卡 %.0f 瓦、忙 %.0f%%'%tuple(sum(c)/len(v) for c in zip(*v))
def 量(名):
    at=len(g.log());say('stat');z=time.time()+10
    while time.time()<z and '[账] 显存' not in g.log()[at:]:time.sleep(.2)
    x=g.log()[at:];a=re.search(r'上屏 ([\d.]+) 张/秒.*?要了 (\d+) MB 内存、真占 (\d+)',x);b=re.search(r'显存在用 (\d+) 兆.*?收着的画布 \d+ 张 (\d+) 兆',x);print(名,'每秒 %s 张，内存要了 %s 真占 %s'%a.groups() if a else '没量到','｜显存在用 %s 备用 %s'%b.groups() if b else '','｜',电(),flush=True)
import ctypes as C;from ctypes import wintypes as WT;U=C.windll.user32;U.PostMessageW.argtypes=[WT.HWND,C.c_uint,C.c_size_t,C.c_ssize_t]
def 窗():
    out=[]
    def f(h,_):
        k=WT.DWORD();U.GetWindowThreadProcessId(h,C.byref(k));r=WT.RECT();U.GetClientRect(h,C.byref(r))
        if k.value==g.p.pid and U.IsWindowVisible(h) and r.right>600:out.append(h)
        return True
    U.EnumWindows(C.WINFUNCTYPE(C.c_bool,WT.HWND,C.c_void_p)(f),0);return out[0]
[g.tap('A',.35) for _ in range(26)];say('key 77 .1','wait 2');runwin_.snap(g.p.pid,O/'图1平常.png');[say('wheel 1 .5 .5') for _ in range(5)];time.sleep(1.5);runwin_.snap(g.p.pid,O/'图2放大.png');say('key 27 .1');time.sleep(1.5);[g.tap('A',.3) for _ in range(4)]
h=窗();U.PostMessageW(h,6,1,0);time.sleep(1);say('key 40 .1');量('在前头');U.PostMessageW(h,6,0,0);time.sleep(2);量('退到后头');runwin_.snap(g.p.pid,O/'后头.png');U.PostMessageW(h,6,1,0);time.sleep(2);量('回到前头');print('程序',g.p.poll(),*re.findall(r'\[歇着\].*',g.log())[:6],flush=True)
try:g.close()
except Exception:pass
print('走完',flush=True)
