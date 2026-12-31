"""解开的压缩包从零走一遍：zerowin.py。自己就摆在解开的夹子里，旁边放着资源包，家是空的。
头一回打开（找到包、核对、备着色器、到标题）→ 从标题开新局 → 买新船、出海、进港，对账 → 回街上杀掉、从标题接着玩，再对。选显卡不指定，照玩家的来"""
import os,re,subprocess as sp,sys,time
from pathlib import Path
H=Path(__file__).resolve().parent;h=H/'home';h.mkdir(exist_ok=True);O=H/'out';O.mkdir(exist_ok=True);rem=h/'remote.txt';log=O/'头一回.txt'
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
e={**os.environ,'GAME_HOME':h.as_posix(),'REMOTE':str(rem),'SILENT':'1','BRING':'1'};t=time.time();p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=log.open('wb'),stderr=sp.STDOUT);L=lambda:log.read_text(encoding='utf-8',errors='replace')
while time.time()-t<200 and p.poll() is None and '>>> nnMain' not in L():time.sleep(.3)
time.sleep(6);r=h/'r.tmp';r.write_text(f'shot z{os.getpid()}\n');os.replace(r,rem);time.sleep(3);q=H/f'game/main/coasts/sailing/z{os.getpid()}';q.exists() and os.replace(q,O/'标题.raw');x=L();ok=p.poll() is None and '好了' in x
print('过　' if ok else '不对','头一回打开：找到包、导入、到标题',f'{time.time()-t:.0f} 秒',*re.findall(r'\[(?:资源包\] 核对|准备\]).*',x)[:3],*re.findall(r'.*(?:\[RED\]|\[崩\]|CRASH).*',x)[:3])
r.write_text('quit\n');os.replace(r,rem)
try:p.wait(20)
except sp.TimeoutExpired:p.kill()
if '只头' in sys.argv:print('全走完',flush=True);sys.exit()
for a in(['../../newwin.py','out'],['../../shipswin.py','out','海','jose,mughal,tudor'],['../../shipswin.py','out','存','turtle,panok,guang']):print(*[l for l in sp.run([sys.executable,'-B',str(H/'runwin.py'),*a],cwd=H,capture_output=True,text=True,encoding='utf-8',env={**os.environ,'PYTHONIOENCODING':'utf-8'}).stdout.split('\n') if re.match(r'过|不对|红字|Trace|\w*Error',l)],sep='\n')
print('全走完',flush=True)
