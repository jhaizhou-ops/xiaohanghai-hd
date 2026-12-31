"""平常开、海上走一阵、平常关，连着几回：openquit.py 输出目录 夹子 要的版号 几回 走几秒 [环境=值 …]。每回先从日志认真跑的是哪个夹子、程序夹里的版号对不对，对不上当场停。
过：画出海，走满时间画面一直在走，发窗口关闭自己退、退出码 0，日志里没有崩、没有“三秒没做完”、没有红字。一回一行，当场出数"""
import ctypes as C,os,re,shutil,sys,time;from ctypes import wintypes as WT;from pathlib import Path
import runwin_,walkwin;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);夹=H.parent/sys.argv[2];要=sys.argv[3];runwin_.HERE=walkwin.HERE=夹;(夹/'home').mkdir(exist_ok=True)
章=(夹/'game/stamp.txt').read_text(encoding='utf-8').strip();assert 章.split('（')[0]==要,f'要 {要}，夹子里是 {章}';加=dict(a.split('=',1) for a in sys.argv[6:]);秒=float(sys.argv[5]);U=C.windll.user32;U.PostMessageW.argtypes=[WT.HWND,C.c_uint,C.c_size_t,C.c_ssize_t];不过=[]
def 关(pid):
    def f(h,_):
        k=WT.DWORD();U.GetWindowThreadProcessId(h,C.byref(k));k.value==pid and U.IsWindowVisible(h) and U.PostMessageW(h,0x10,0,0);return True
    U.EnumWindows(C.WINFUNCTYPE(C.c_bool,WT.HWND,C.c_void_p)(f),0)
print('版号',章,'程序',(夹/'小航海时代.exe').stat().st_size,'字节',flush=True)
for i in range(int(sys.argv[4])):
    d=O/str(i);d.mkdir();shutil.copytree(H/'csN/档/捏旧',d/'voyage',ignore=shutil.ignore_patterns('save.lock'));g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',STREAM_LOG='1',RATE='1',**加);t=time.time()
    while time.time()-t<90 and not re.search('gpu_ms=|三秒没做完',g.log()) and g.p.poll() is None:time.sleep(.2)
    起=time.time()-t;m=t1=time.time();n0=g.log().count('gpu_ms=');断=0
    while time.time()-t1<秒 and g.p.poll() is None:
        time.sleep(5);n=g.log().count('gpu_ms=');断+=n<=n0;n0=n
    活=g.p.poll() is None;关(g.p.pid)
    try:码=g.p.wait(40)
    except Exception:码='四十秒没退';g.p.kill();g.p.wait()
    x=g.log();真=re.search(r'启航\] 素材 .*?uw4-gpu[\\/]([^\\/]+)',x);assert 真 and 真[1]==夹.name,('跑错了夹子',真 and 真[1])
    红=[l[:140] for l in x.splitlines() if re.search(r'\[崩\]|CRASH|三秒没做完|没把画布让出来|\[掉线\]|\[RED\]|出错',l)];好=活 and 码==0 and not 断 and not 红 and n0>秒*20
    print('过　' if 好 else '不过',i,f'起来 {起:.1f} 秒，画了 {n0} 张，停住 {断} 回，退出码 {码}',红[:4],flush=True);shutil.rmtree(d,ignore_errors=True) if 好 else 不过.append(i)
print('== 一共',sys.argv[4],'回，不过',len(不过),不过,'；',章);print('走完')
