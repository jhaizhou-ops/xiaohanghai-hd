"""更新以后头一次打开，准备页要多久：prepwin.py 输出目录 [清]。照玩家双击那样的优先级开到标题，等准备页走完，正常退出。清：先把存着的画法挪开，从零编（驱动自己另存的那份动不了）"""
import ctypes as C,os,re,subprocess as sp,sys,time;from ctypes import wintypes as W;from pathlib import Path
H=Path(__file__).resolve().parent;O=H/sys.argv[1];O.mkdir(exist_ok=True);sys.stdout.reconfigure(encoding='utf-8',line_buffering=True);home=H/'home';f=O/'log.txt';rem=O/'remote.txt';rem.unlink(missing_ok=True)
if '清' in sys.argv:[p.rename(p.with_suffix('.old')) for p in home.glob('pipes-*.bin') if not p.with_suffix('.old').exists()]
e=dict(os.environ,GAME_HOME=home.as_posix(),REMOTE=str(rem),SILENT='1',DM_AUDIO_MUTE='1',BRING='1',BRING_ROOT=O.as_posix());t=time.time();p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);k=C.WinDLL('kernel32');k.SetPriorityClass.argtypes=[W.HANDLE,W.DWORD];k.SetPriorityClass(int(p._handle),0x20);L=lambda:f.read_text(encoding='utf-8',errors='replace')
while time.time()-t<520 and p.poll() is None and '准备页' not in L():time.sleep(.3)
x=L();print('到标题',round(time.time()-t),'秒',*re.findall(r'\[准备\].*|\[崩\].*|\[弹框\].*',x)[:3],'慢编',len(re.findall(r'\[慢编\]',x)),'条，最长',max([float(a) for a in re.findall(r'\[慢编\] ([\d.]+) 秒',x)] or [0]),sep='  ')
time.sleep(6);q=O/'r.tmp';q.write_text('quit\n');os.replace(q,rem)
try:print('退出码',p.wait(30))
except sp.TimeoutExpired:print('30 秒没退');p.kill()
print(*[l[:200] for l in L().splitlines() if '[先译]' in l][:2],sep='\n');print('走完')
