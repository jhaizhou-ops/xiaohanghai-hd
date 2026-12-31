"""头一回装的玩家：程序夹子是刚解压的，没有存档、没有备好的画法，资源包在“下载”里。firstwin.py 输出目录 解压出来的夹子。看它自己找到包、核对、备画面、到标题；关掉再开一回，不重核。这台电脑主人的下载、桌面一律不碰（BRING_ROOT）"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path;from PIL import Image
H=Path(__file__).resolve().parent;O=(H/sys.argv[1]).resolve();shutil.rmtree(O,ignore_errors=True);O.mkdir();A=(H/sys.argv[2]).resolve();home=O/'家';root=O/'盘';[(root/n).mkdir(parents=True) for n in('Downloads','Desktop','disk')];home.mkdir();坏=0
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
pack=next(p for d in(H,H.parent,A.parent) for p in d.glob('*.hailu'));os.link(pack,root/'Downloads'/pack.name);rem=home/'remote.txt'
def say(ok,*a,**k):global 坏;坏+=not ok;print('过　' if ok else '不对',*a,**k)
def tell(w):
    q=home/'r.tmp';q.write_text(w+'\n',encoding='utf-8');z=time.time()+10
    while rem.exists() and time.time()<z:time.sleep(.05)
    os.replace(q,rem)
def pic(n):
    m=f'fw{os.getpid()}{n}';tell(f'shot {m}');q=A/'game/main/coasts/sailing'/m;z=time.time()+12
    while time.time()<z and not q.exists():time.sleep(.05)
    time.sleep(.3)
    if q.exists():b=q.read_bytes();w,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');Image.frombytes('RGB',(w,h),b[8:],'raw','BGRX').resize((960,540)).save(O/f'{n}.png');q.unlink()
def go(n,most):
    f=O/f'log{n}.txt';c=O/f'ctl{n}.txt';c.write_text('');e=dict(os.environ,SILENT='1',DM_AUDIO_MUTE='1',BRING='1',REMOTE=str(rem),GAME_HOME=str(home),BRING_ROOT=root.as_posix(),DM_CTL=c.as_posix());e.pop('GPU',0);t=time.time();p=sp.Popen([str(A/'小航海时代.exe')],cwd=A,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);L=lambda:f.read_text(encoding='utf-8',errors='replace');k=0
    while time.time()-t<most and p.poll() is None and '准备页' not in L():
        time.sleep(.5)
        if n==1 and time.time()-t>4+20*k and k<2:pic(f'一{k}');k+=1
    took=time.time()-t;x=L();ok=p.poll() is None and '准备页' in x;time.sleep(3);pic(f'标题{n}');return p,ok,took,x
p,ok,t,x=go(1,420);say(ok,f'头一回：从双击到标题 {t:.0f} 秒',*re.findall(r'\[资源包\].*|\[搬\] .*包.*',x)[:4],*re.findall(r'\[准备\].{0,80}',x)[:2],*re.findall(r'\[崩\].*|\[弹框\].*',x)[:2],sep='\n    ')
tell('quit')
try:p.wait(20);say(True,'退出去了')
except sp.TimeoutExpired:say(False,'20 秒没退掉');p.kill();p.wait()
p,ok,t,x=go(2,180);say(ok,f'第二回：{t:.0f} 秒到标题',*re.findall(r'\[资源包\].*',x)[:2],sep='\n    ');tell('quit')
try:p.wait(20)
except sp.TimeoutExpired:p.kill()
print('不对',坏);print('走完')
