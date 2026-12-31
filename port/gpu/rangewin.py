"""五对五，四条僚舰都定侧舷对射，旗舰点着敌船追着打，看她们冲不冲出去：rangewin.py 输出目录 [风向 …]。每局真按键布阵；统计离自己盯的敌船过 150 格的时候占多少。起了逃意的（way=5）不听令，不算。main/qa/海战84 在 Mac 上 24 局量的：旧 15%，新 1%"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
import runwin_
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();坏=0
for 风 in sys.argv[2:] or ['0','3.1']:
    d=O/风;(d/'v').mkdir(parents=True);f=d/'log.txt';r=d/'r.txt';p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=dict(os.environ,GAME_HOME=(H/'home').as_posix(),REMOTE=str(r),SEA_VOYAGE=(d/'v').as_posix(),SILENT='1',WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',SHIP_CODE='15',ENEMY_CODE='15',MATES='14,8,14,8',ENEMY_MATES='14,8,14,8',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_TRACE='1',DUEL_WIND=风,FRAY_TAP='3 mark 1;25 next 0;50 next 0;75 next 0'),stdout=f.open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(r),p);L=lambda:f.read_text(encoding='utf-8',errors='replace');t=time.time()
    def say(w,s=.8):
        z=time.time()+10
        while r.exists() and time.time()<z:time.sleep(.05)
        (d/'q').write_text(w+'\n');os.replace(d/'q',r);time.sleep(s)
    while not re.search(r'GPU_BUDGET tick=\d{2}',L()) and time.time()-t<150 and p.poll() is None:time.sleep(.2)
    time.sleep(3)
    for k in range(4):say('key 39 .08');say('key 40 .08')
    runwin_.snap(p.pid,O/f'{风}-布阵.png');say('key 13 .08',2);t=time.time();i=0
    while time.time()-t<120 and p.poll() is None and not re.search(r'^END |\[海战\] .* 收场',L(),re.M):
        time.sleep(1)
        if time.time()-t>18*(i+1) and i<5:i+=1;runwin_.snap(p.pid,O/f'{风}-打{i}.png')
    x=L();位={(a,k):(float(u),float(v)) for a,k,u,v in re.findall(r'^FLEET97 (\S+) (\d+) side=\d .*? at=(\S+?),(\S+) ',x,re.M)};远=[((位[a,k][0]-位[a,e][0])**2+(位[a,k][1]-位[a,e][1])**2)**.5 for a,k,e,w in re.findall(r'^FLEET97 (\S+) (\d+) side=0 foe=(\d+) .*? way=(\S+) ',x,re.M) if k!='0' and w!='5' and (a,e) in 位];钟=max([float(a) for a in re.findall(r'^FLEET97 (\S+) ',x,re.M)] or [0]);照=re.findall(r'\[海战\] 0 秒 第 \d 条 (\S+?)，',x);过=100*sum(v>150 for v in 远)/max(1,len(远));炮=len(re.findall(r'^SPOT111 ',x,re.M));good=p.poll() is None and 照.count('侧舷对射')>=3 and 钟>30 and 炮>10 and 过<8;坏+=not good
    print('过　' if good else '不对','风',风,'照',照,f'打了 {钟:.0f} 秒，开炮 {炮} 轮，僚舰离盯着的敌船过 150 格占 {过:.0f}%、最远 {max(远 or [0]):.0f}，共 {len(远)} 笔','程序',p.poll(),*re.findall(r'^END .*',x,re.M)[:1],*[l[:110] for l in x.splitlines() if '收场' in l][:5],sep='｜',flush=True);p.kill();p.wait()
print('不对',坏);print('走完',flush=True)
