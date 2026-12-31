"""游戏里钻进一个反外挂那样的库，还开得住吗；我们自己真崩了，日志还写得全吗。drillwin.py：摆在程序夹子里跑，旁边要有 xinput1_4.dll（port/win/drill 编的）
drillwin.py 钻｜早｜崩｜取整。早：改名 avrt.dll，程序还没跑到自己的第一句就装上了，和真的反外挂一样；再试它自己真崩了没人接"""
import os,re,subprocess as sp,sys,time,shutil
from pathlib import Path
H=Path(__file__).resolve().parent
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
def go(name,秒,话=(),钻=False):
    h=H/'drill'/name;shutil.rmtree(h,ignore_errors=True);h.mkdir(parents=True);[shutil.copy(f,h) for f in (H/'home').glob('pipes*')];rem=h/'remote.txt';d=H/'xinput1_4.dll';off=H/'xinput1_4.off'
    if 钻:off.exists() and off.replace(d)
    else:d.exists() and d.replace(off)
    p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env={**os.environ,'GAME_HOME':h.as_posix(),'REMOTE':str(rem),'SILENT':'1','GPU':'Intel','BOX':'1'},stdout=(h/'log.txt').open('wb'),stderr=sp.STDOUT);t=time.time()
    while time.time()-t<秒 and p.poll() is None:time.sleep(.2)
    活=p.poll() is None
    if 话 and 活:
        r=h/'r.tmp';r.write_text(话+'\n');os.replace(r,rem);t2=time.time()
        while p.poll() is None and time.time()-t2<12:time.sleep(.1)
    码=p.poll();码 is None and p.kill();p.wait();return 活,码,time.time()-t,''.join(f.read_text(encoding='utf-8',errors='replace') for f in [h/'log.txt',*sorted((h/'logs').rglob('*.txt'))])
if sys.argv[1]=='早':
    e=H/'avrt.dll';off=H/'xinput1_4.dll';shutil.copy(off if off.exists() else H/'xinput1_4.off',e);t=H/'avrt.dll.txt'
    try:
        t.unlink(missing_ok=True);活,码,秒,L=go('早',25,'quit');n=t.read_text(encoding='utf-8',errors='replace') if t.exists() else '没装上';print('过　' if 活 and 码==0 and '崩在' not in L and '接住' in n else '不对','一启动就钻着，开 25 秒再正常退',f'活着 {活}，退出码 {码}，{秒:.0f} 秒｜{n}｜{"到了标题" if ">>> nnMain" in L else "没到标题"}',*re.findall(r'.*崩在.*',L)[:1])
        for ms in('300','1500','9000'):
            os.environ['DRILL_DIE']=ms;活,码,秒,L=go('它崩'+ms,20);崩=re.findall(r'\[dm\] 崩在.*|\[崩\] [0-9a-f]{8} 在.*',L);print('过　' if not 活 and 码 not in(None,0) and 崩 and 'avrt.dll' in 崩[0].lower() else '不对',f'钻进来的自己真崩，第 {ms} 毫秒，没人接',f'退出码 {码}，{秒:.0f} 秒',*崩[:1])
    finally:os.environ.pop('DRILL_DIE',None);e.unlink(missing_ok=True)
elif sys.argv[1]=='取整':                                    # 别的程序不停地把我们各条线程的浮点取整改成往下取（2026-12-27 内测 某位玩家：贴图解码器起不来，一开就停）。再装作解码器头几回、一直要不到内存
    e=H/'avrt.dll';off=H/'xinput1_4.dll';shutil.copy(off if off.exists() else H/'xinput1_4.off',e)
    try:
        for name,x,want in(('取整被改',{'DRILL_ROUND':'1'},True),('要不到三回',{'ASTC_POOR':'3'},True),('一直要不到',{'ASTC_POOR':'999999'},True)):
            if name!='取整被改':e.unlink(missing_ok=True)
            os.environ.update(x);活,码,秒,L=go(name,45,'shot DR_'+str(len(x['DRILL_ROUND'] if 'DRILL_ROUND' in x else x['ASTC_POOR'])));[os.environ.pop(k) for k in x];print('过　' if 活==want else '不对',name,f'活着 {活}，退出码 {码}，{秒:.0f} 秒','到了标题' if '>>> nnMain' in L else '没到标题',(H/'avrt.dll.txt').read_text(encoding='utf-8',errors='replace') if name=='取整被改' and (H/'avrt.dll.txt').exists() else '',*re.findall(r'\[显卡\] (?:贴图解码|第 \d+ 回贴图解|有别的程序).*',L)[:4],flush=True)
    finally:e.unlink(missing_ok=True)
elif sys.argv[1]=='钻':
    txt=H/'xinput1_4.dll.txt';txt.unlink(missing_ok=True);活,码,秒,L=go('钻',25,'quit',True);n=txt.read_text(encoding='utf-8',errors='replace') if txt.exists() else '没装上';print('过　' if 活 and 码==0 and '崩在' not in L else '不对','钻进来，开 25 秒再正常退',f'活着 {活}，退出码 {码}，{秒:.0f} 秒｜钻进来的：{n}',*re.findall(r'.*崩在.*',L)[:2])
else:
    for k,what in((0,'别的线程，自己的代码'),(1,'主线程，自己的代码'),(2,'别的线程，系统的库里'),(3,'主线程，系统的库里')):
        for 钻 in(False,True):
            活,码,秒,L=go(f'崩{k}{钻}',9,f'crash {k}',钻);崩=re.findall(r'\[dm\] 崩在.*',L);栈=L.split('[dm] bt:')[1].count('小航海时代') if '[dm] bt:' in L else 0;print('过　' if 活 and 码 not in(None,0) and 崩 else '不对',what,'｜钻着' if 钻 else '｜平常',f'退出码 {码}',*崩[:1],f'｜栈里自己的 {栈} 层')
print('走完',flush=True)
