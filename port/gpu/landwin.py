"""近岸拍一串，看陆地在不在、闪不闪：landwin.py 输出目录 张数"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
H=Path(__file__).resolve().parent;d=H/sys.argv[1];N=int(sys.argv[2]);shutil.rmtree(d,ignore_errors=True);(d/'v').mkdir(parents=True);rem=d/'remote.txt'
p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=dict(os.environ,GAME_HOME=(H/'home').as_posix(),REMOTE=str(rem),SEA_VOYAGE=(d/'v').as_posix(),SILENT='1',WORLD_TEST='1',TEST_STEER='1',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='11',SHOT='3',SEA='1',ORIGIN='50',RATE='1',STREAM_LOG='1'),stdout=(d/'log.txt').open('wb'),stderr=sp.STDOUT);L=lambda:(d/'log.txt').read_text(encoding='utf-8',errors='replace');t=time.time()
while 'GPU_BUDGET' not in L() and time.time()-t<80:time.sleep(.2)
time.sleep(6);f=d/'r.tmp';f.write_text('\n'.join(f'shot LD_{i:02}\nwait .3' for i in range(N))+'\n');os.replace(f,rem);t=time.time();A=H/'game/main/coasts/sailing'
while len(list(A.glob('LD_*')))<N and time.time()-t<90 and p.poll() is None:time.sleep(.5)
time.sleep(1.5);码=p.poll();p.kill();p.wait();m=0
from PIL import Image
for q in sorted(A.glob('LD_*')):
    b=q.read_bytes();w,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');Image.frombytes('RGB',(w,h),b[8:],'raw','BGRX').save(d/(q.name[3:]+'.png'));q.unlink();m+=1
print('过　' if 码 is None and m==N else '不对','程序',码,'图',m,*re.findall(r'\[显卡\] [^\n]{0,60}',L())[:1],*re.findall(r'\[崩\].*|\[显卡\] 出错.*',L())[:3]);print('走完',flush=True)
