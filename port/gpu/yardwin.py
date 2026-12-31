"""全屏翻船：yardwin.py 输出目录 [窗]。真按 F11 进全屏（给“窗”就不进），进船厂慢翻六下记每下停多久，再手快连翻、边翻边拍，停稳了再拍一张。Windows 上跑；新旧要交替着量"""
import ctypes,re,shutil,sys,time;from pathlib import Path;from ctypes import wintypes as W
import runwin_;from runwin_ import townwalk as T
O=Path(sys.argv[1]).resolve();full='窗' not in sys.argv;shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);U=ctypes.windll.user32;g=T.Game(O,2,ORIGIN='50',STALL='17',SLIP_LOG='1')
def hwnd():
    r=[]
    @ctypes.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM)
    def f(h,_):
        p=W.DWORD();U.GetWindowThreadProcessId(h,ctypes.byref(p));c=ctypes.create_unicode_buffer(40);U.GetClassNameW(h,c,40)
        if p.value==g.p.pid and c.value=='uw4kit':r.append(h)
        return True
    U.EnumWindows(f,0);return r[0]
def pic(n):
    end=time.time()+20
    while True:
        try:return g.shot(O/f'{n}.png')
        except TimeoutError:
            if time.time()>end:return None
at=lambda x,y:f'T{x/1920:.4f}x{y/1080:.4f}';顿=lambda n:[int(x) for x in re.findall(r'\[顿\] 停了 (\d+) 毫秒，yLoop',g.log()[n:])]
try:
    T.arrive(g,50,0);time.sleep(3)
    if full:U.PostMessageW(hwnd(),0x100,0x7A,1);time.sleep(.05);U.PostMessageW(hwnd(),0x101,0x7A,0xC0000001);time.sleep(4)
    r=W.RECT();U.GetClientRect(hwnd(),ctypes.byref(r))
    for _ in range(8):
        if '[船台]' in g.log():break
        g.tap(at(1308,286) if T.state(g.shot())=='street' else 'A',2.5)
    time.sleep(3);pic('进来');L=[]
    for i in range(5):n=len(g.log());g.tap('Right',1.4);L.append(max(顿(n) or [0]))
    for i in range(5):n=len(g.log());g.tap('Left',1.4);L.append(max(顿(n) or [0]))
    print(f'{"全屏" if full else "窗口"} {r.right}×{r.bottom}，慢翻十下，每下最长停（毫秒，不到 17 记 0）：',L,flush=True);n=len(g.log())
    for i in range(4):g.tap('Right',.06);pic(f'快{i}')
    for k in 'Left Right Left Right Left Left'.split():g.tap(k,.05)
    pic('快末');time.sleep(2);pic('停稳');print('手快连翻，停过：',顿(n),'程序',g.p.poll(),[l[:100] for l in g.log().splitlines() if '[崩]' in l or '出错' in l][:3],flush=True)
except BaseException as e:print('没走完',repr(e)[:200],flush=True)
finally:g.close()
print('走完',flush=True)
