"""捏船的帧数和显存：craftfps.py 输出目录 [秒]。1080P 窗口，海上、五对五各量：五条旧船、五条最费的。报每秒几张、显卡毫秒、进程占用、显存占用"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
H=Path(__file__).resolve().parent;O=H/sys.argv[1];秒=int(sys.argv[2]) if len(sys.argv)>2 else 20;shutil.rmtree(O,ignore_errors=True);O.mkdir();sys.stdout.reconfigure(encoding='utf-8',line_buffering=True);import runwin_
G=H/'src/main/qa/捏船/图纸';own=lambda s:(s&3)<<16|(s>>2&7)<<28
队={'五条旧船':['旧14','旧15','旧8','旧28','旧5'],'五条最费的':['最费']*5}
def 显存(pid):      # Windows 自己数的：这个进程在显卡上占的、借内存占的
    q=sp.run(['powershell','-NoProfile','-Command',f"$a=(Get-Counter '\\GPU Process Memory(pid_{pid}_*)\\Dedicated Usage','\\GPU Process Memory(pid_{pid}_*)\\Shared Usage' -EA 0).CounterSamples;$a|%{{$_.Path+' '+[long]($_.CookedValue/1MB)}};'内存 '+[long]((Get-Process -Id {pid}).PrivateMemorySize64/1MB)+' 峰 '+[long]((Get-Process -Id {pid}).PeakWorkingSet64/1MB)"],capture_output=True,text=True,errors='replace').stdout
    d=sum(int(x) for x in re.findall(r'dedicated usage (\d+)',q,re.I));s=sum(int(x) for x in re.findall(r'shared usage (\d+)',q,re.I));return d,s,(re.findall(r'内存 (\d+) 峰 (\d+)',q) or [('?','?')])[0]
for 仗 in map(int,sys.argv[3].split(',')) if len(sys.argv)>3 else (0,1):
    for 名,q in 队.items():
        d=O/f'{名}{"海战" if 仗 else "海上"}';d.mkdir();行=[];图=[];壳=[];型=[]
        for i,x in enumerate(q):
            旧=x[0]=='旧';t=int(x[1:]) if 旧 else 14;f=0 if 旧 else own(17+i);图+=[] if 旧 else [f'{17+i}={(G/f"{x}.ship").as_posix()}'];壳.append('0' if 旧 else str(17+i));型.append(str(t));行.append(f'ship {i+2} {t} 80 80 150 114 284 200 200 4 3 1 {f} 13 3 1 1')
        (d/'v').mkdir();(d/'v/voyage').write_text('last 23\nat 141515 9547 3.2297 0\ntime 28\ngold 9\nfatigue 0\n'+'\n'.join(行)+'\nfound '+'1'*128+'\ntowns '+'3'*97+'\n',newline='\n')
        e=dict(os.environ,GAME_HOME=(H/'home').as_posix(),REMOTE=str(d/'r.txt'),SEA_VOYAGE=(d/'v').as_posix(),SILENT='1',DM_AUDIO_MUTE='1',WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',HOUR='13.5',AT97='94560,37920,2.0',FORGE_TEST=','.join(图))
        e.update(dict(SEA_DUEL='1',DUEL_DEMO='1',STEADY='1',ORIGIN='18',DEST='47',SHIP_CODE=型[0],ENEMY_CODE='14',MATES=','.join(型[1:]),ENEMY_MATES='8,28,14,8',FAME34=','.join([壳[0],'0',*壳[1:]]),FRAY_TAP='1.5 mark 1') if 仗 else dict(TEST_STEER='1',RATE='1',ORIGIN='50',SHIP_CODE=型[0],**({} if q[0][0]=='旧' else dict(CRAFT_FILE=(G/f'{q[0]}.ship').as_posix(),HP_TEST=''.join(f'craft 6 {i};' for i in range(5))+'go'))))
        f=d/'log.txt';r=d/'r.txt';p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(r),p);L=lambda:f.read_text(encoding='utf-8',errors='replace');t=time.time()
        def say(w,s=.8):(d/'q').write_text(w+'\n');os.replace(d/'q',r);time.sleep(s)
        while not re.search(r'GPU_BUDGET tick=\d{2}',L()) and time.time()-t<300 and p.poll() is None:time.sleep(.2)
        等=time.time()-t;say('size 1920 1080',4);say('key 13 .08',22);n=lambda:L().count('GPU_BUDGET tick=');a,t,m=n(),time.time(),len(L());峰=(0,0,('?','?'))
        while time.time()-t<秒 and p.poll() is None:v=显存(p.pid);峰=max(峰,v)
        b=n();s=time.time()-t;x=L()[m:];g=sorted(float(v) for v in re.findall(r'gpu_ms=([\d.]+)',x));say('stat',1.5);p.poll() is None and runwin_.snap(p.pid,O/f'{名}{"海战" if 仗 else "海上"}.png');y=L();码=p.poll();p.kill();p.wait()
        print('过　' if 码 is None else '不对','海战' if 仗 else '海上',名,f'每秒 {(b-a)/s:.0f} 张，显卡中位 {g[len(g)//2] if g else 0:.1f}、九成五 {g[int(len(g)*.95)] if g else 0:.1f} 毫秒，显存 {峰[0]}、借内存 {峰[1]}、私有内存 {峰[2][0]}、峰 {峰[2][1]} MB，等 {等:.0f} 秒',*re.findall(r'\[占用\].*',y)[-1:],*re.findall(r'\[上屏\] [显照\d].*',y)[-1:],*re.findall(r'\[先译\] 捏船.*|\[验\] 第.*|\[崩\].*|\[RED\].*|要不到.*',y)[:3],sep='｜')
print('走完')
