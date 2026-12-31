"""头一回打开要备多久：coldprep.py 输出目录 [几遍]。空的家目录，COLD 每回换个新数，驱动自己存着的也用不上。报准备页开了几秒、最慢的几条"""
import os,random,re,shutil,subprocess as sp,sys,time;from pathlib import Path
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();sys.stdout.reconfigure(encoding='utf-8',line_buffering=True)
for n in range(int(sys.argv[2]) if len(sys.argv)>2 else 1):
    h=O/f'家{n}';h.mkdir();f=O/f'{n}.txt';p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=dict(os.environ,GAME_HOME=h.as_posix(),COLD=str(random.randrange(1,2**31)),SILENT='1',DM_AUDIO_MUTE='1',STREAM_LOG='1'),stdout=f.open('wb'),stderr=sp.STDOUT);L=lambda:f.read_text(encoding='utf-8',errors='replace');t=time.time()
    while p.poll() is None and time.time()-t<420 and '[准备]' not in L():time.sleep(.5)
    x=L();码=p.poll();p.kill();p.wait();慢=sorted({(float(a),b) for a,b in re.findall(r'\[慢编\] ([\d.]+) 秒 (\S+)',x)},reverse=True);print(n,'程序',码,f'等了 {time.time()-t:.0f} 秒',re.findall(r'\[准备\][^.\n]{0,70}',x)[:1],'最慢',慢[:7],'超过十秒',sum(a>10 for a,_ in 慢),flush=True);shutil.rmtree(h,ignore_errors=True)
print('走完')
