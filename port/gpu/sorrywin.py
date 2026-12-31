"""游戏打不开时弹哪一句：sorrywin.py 输出目录 [真弹]。装作各种显卡，看日志里 [弹框] 那句对不对；叫人更新驱动的只许是“驱动旧、显卡够格”和“看不出”两样。
真弹：头尾两种真把框弹出来，按“确定”，看日志装没装好（会响一声系统提示音，先看静没静音）"""
import ctypes,os,re,shutil,subprocess as sp,sys,time;from ctypes import wintypes as W;from pathlib import Path
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();坏=0;U=ctypes.windll.user32
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
老='显卡太老，跑不了';旧='显卡驱动太旧，画不出来：请更新显卡驱动再开';全='或者没有装全';够='毛病出在哪还不知道'
C=[('两块都是旧驱动，缺 64 位整数','要更新的是 NVIDIA',dict(OLD_DRIVER='R')),('独显太老、核显驱动旧：要点名核显','能跑游戏的是 Intel',dict(NO_HALF='NVIDIA',OLD_DRIVER='Intel')),('版本够，没有半精度',老,dict(NO_HALF='R',FAKE_CARD='1.3,0')),('驱动旧，明说没有半精度',老,dict(NO_HALF='R',FAKE_CARD='1.2,0')),('驱动旧，有半精度',旧,dict(NO_HALF='R',FAKE_CARD='1.2,1')),('驱动旧，没说有没有',全,dict(NO_HALF='R',FAKE_CARD='1.1,?')),
 ('别家的显卡，没有 1.3','没有游戏要用的 Vulkan 1.3',dict(NO_HALF='R',FAKE_CARD='1.2,1,0')),('没有 Vulkan',全,dict(NO_VULKAN='1')),('显卡够格，还是起不来',够,dict(NO_FEAT='dynamicRendering')),('两块显卡都送不出画面，自己贴也试过了','送不到屏幕上',dict(SURF_BAD='99999',GPU_SKIP='NVIDIA',SOFT_SCREEN='0')),('驱动一再出错','一再出错',dict(CARD_AGAIN='4',PIPE_CRASH='shipF!',PIPE_STUCK='shipF',COLD='777'))]
def boxes(pid):
    r=[]
    @ctypes.WINFUNCTYPE(W.BOOL,W.HWND,W.LPARAM)
    def f(h,_):
        p=W.DWORD();U.GetWindowThreadProcessId(h,ctypes.byref(p));c=ctypes.create_unicode_buffer(20);U.GetClassNameW(h,c,20);p.value==pid and c.value=='#32770' and U.IsWindowVisible(h) and r.append(h);return True
    U.EnumWindows(f,0);return r
真='真弹' in sys.argv
for i,(名,话,e) in enumerate(C):
    if 真 and 话 not in(旧,够):continue
    h=O/str(i);h.mkdir();f=h/'log.txt';env=dict(os.environ,GAME_HOME=h.as_posix(),REMOTE=str(h/'r.txt'),SILENT='1',OPENING='0',ORIGIN='50',TITLE_FIRST='1',PIPE_TAG=f's{i}',**e,**(dict(BRING='1',BOX='1') if 真 else {}));p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=env,stdout=f.open('wb'),stderr=sp.STDOUT);end=time.time()+(200 if 'CARD_AGAIN' in e else 40);点=0
    L=lambda:''.join(q.read_text(encoding='utf-8',errors='replace') for q in[f,*h.glob('logs/*/head.txt'),*h.glob('logs/*/log*')] if q.is_file())
    while time.time()<end and p.poll() is None and (真 or '[弹框]' not in L()):
        for b in boxes(p.pid) if 真 else():
            t=ctypes.create_unicode_buffer(900);U.GetDlgItemTextW(b,0xffff,t,900);print('  框上：',t.value.replace('\n','／'));U.PostMessageW(b,0x111,7 if '点“否”' in t.value else 1+点%2,0);点+=1;time.sleep(1)
        time.sleep(.2)
    time.sleep(.5);p.poll() is None and p.kill();p.wait();x=L();m=re.search(r'\[弹框\] (.*(?:\n(?!\[).*)*)',x);说=m[1].strip() if m else '（没弹）';ok=话 in 说 and ('请更新显卡驱动' in 说 or '最新的显卡驱动' in 说)==(话 in(旧,全) or '的是 ' in 话 or '能跑' in 话);坏+=not ok;print('过　' if ok else '不对',名,'→',re.sub(r'\n+','／',说)[:330],*[l[:110] for l in x.splitlines() if '自检' in l][:2],*(['点了',点,'次；日志包',[q.name for q in h.rglob('*.zip')]+[q.name for q in h.rglob('*日志*') if q.is_file()]] if 真 else []),flush=True)
if not 真:                                                    # 只有一块是旧驱动：不弹，换另一块开
    h=O/'换';h.mkdir();f=h/'log.txt';p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=dict(os.environ,GAME_HOME=h.as_posix(),REMOTE=str(h/'r.txt'),SILENT='1',OPENING='0',ORIGIN='50',TITLE_FIRST='1',OLD_DRIVER='NVIDIA'),stdout=f.open('wb'),stderr=sp.STDOUT);end=time.time()+90;L=lambda:f.read_text(encoding='utf-8',errors='replace')
    while time.time()<end and p.poll() is None and '[上屏]' not in L() and '[弹框]' not in L():time.sleep(.3)
    time.sleep(3);x=L();ok='[弹框]' not in x and '[上屏]' in x and p.poll() is None and re.search(r'\[显卡\] Intel.*，驱动 ',x);坏+=not ok;print('过　' if ok else '不对','只有独显驱动旧：换到核显开',*re.findall(r'\[显卡\] .*(?:缺画法|，驱动 ).*',x)[:3],sep='\n    ');p.kill();p.wait()
print('不对',坏);print('走完',flush=True)
