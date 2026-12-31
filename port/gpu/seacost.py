"""弱核显上海上贵在哪几道：seacost.py 输出目录 场面,场面 [环境=值 …]。画面照内测 某位玩家：性能模式缩到最小，1018×608。每个场面先不拆账量整张（GAUGE），再拆开一道道量（GPU_COST=2，各道之间隔开，加起来比整张大）。场面：外海、近岸、港边"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();import ctypes as C;from ctypes import wintypes as WT;U=C.windll.user32;U.PostMessageW.argtypes=[WT.HWND,C.c_uint,C.c_size_t,C.c_ssize_t]
def 关(pid):
    def f(h,_):
        k=WT.DWORD();U.GetWindowThreadProcessId(h,C.byref(k));k.value==pid and U.IsWindowVisible(h) and U.PostMessageW(h,0x10,0,0);return True
    U.EnumWindows(C.WINFUNCTYPE(C.c_bool,WT.HWND,C.c_void_p)(f),0)
加=dict(a.split('=',1) for a in sys.argv[3:] if '=' in a);档={'外海':H/'csN/档/捏旧','近岸':H/'prep/岸6/save','港边':H/'prep/港43旧/save'}
for 名 in sys.argv[2].split(','):
    for 拆 in (0,1):
        d=O/f'{名}{拆}';(d/'voyage').mkdir(parents=True);源=档[名];shutil.rmtree(d/'voyage') if 名=='外海' else None;shutil.copytree(源,d/('voyage' if 名=='外海' else 'voyage/save'),ignore=shutil.ignore_patterns('save.lock'))
        g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',STREAM_LOG='1',STEP='3',FINE='0',RATE='1',VIEW_FREE='99999',**(dict(GPU_COST='2') if 拆 else {}),**加);t=time.time()
        def say(w,s=.5):
            z=time.time()+12
            while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
            (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
        say('size 1920 1148',.5)
        while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<240 and g.p.poll() is None:'[存档] 载入' in g.log() or g.tap('A',.4);time.sleep(.5)
        for _ in range(4):g.tap('A',.5)
        time.sleep(5);m=len(g.log());time.sleep(12);x=g.log()[m:];M=sorted(float(a) for a in re.findall(r'gpu_ms=([\d.]+)',x));拆 or runwin_.snap(g.p.pid,O/f'{名}.png');关(g.p.pid)
        try:g.p.wait(60)
        except Exception:g.p.kill();g.p.wait()
        L=g.log().splitlines();print('==',名,'拆开' if 拆 else '整张','退出码',g.p.poll(),'显卡中位',M[len(M)//2] if M else None,'毫秒，每秒',f'{len(M)/12:.0f} 张',[l[:70] for l in L if l.startswith('RESOLUTION')][-1:],flush=True)
        if 拆:print('\n'.join(l[5:140] for l in [l for l in L if l.startswith('[耗时]')][:40]),flush=True)
print('走完')
