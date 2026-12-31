"""一趟里连打不重开（内测 某位玩家 的节奏）：chain.py 输出目录 局名 连打几仗 每仗几秒 [显卡,显卡]。真从海上遇敌、后台造海战、零秒直冲接舷、混战收了接着打，到点回海上再来一队。两块卡各一份同时跑。报打成几仗、混战收露几回、显存涨不涨、停没停"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
import runwin_
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();sys.stdout.reconfigure(encoding='utf-8',line_buffering=True)
局={'某位玩家':('29,15,15,15,5','','1,0,0,0,0,2'),'某位玩家':('28,28','8,8,8,8,8','0,0,0,0,0,0,0'),'平':('15,15,15,15,15','22,15,14','0,0,0,0,0,0,0,0')}
名,仗,秒=sys.argv[2],int(sys.argv[3]),float(sys.argv[4]);卡=(sys.argv[5] if len(sys.argv)>5 else 'NVIDIA').split(',');我,敌,壳=局[名];我,敌=我.split(','),敌.split(',')
旗=lambda s:(s&3)<<16|(s>>2&7)<<28;壳我=[int(x) for x in ([壳.split(',')[0]]+壳.split(',')[2:]+['0']*5)[:5]]      # 船壳号写在航程里每条船的标志上；对面由游戏自己凑一队
def 一份(c):
    d=O/c;(d/'家').mkdir(parents=True);(d/'v').mkdir();(d/'ctl.txt').write_text('')
    if (H/'home').is_dir():[shutil.copy(p,d/'家') for p in (H/'home').iterdir() if p.is_file() and p.name.startswith(('pipes-','shapes')) and not p.name.endswith('.no')]
    (d/'v/voyage').write_text('last 43\nat 28248 8424 1.92 1\ntime 28\ngold 9000\nfatigue 0\n'+''.join(f'ship {i} {k} 90 90 130 126 176 200 200 4 4 4 {244|旗(壳我[n])} {2 if n==0 else 13} 11 11 1\n' for n,(i,k) in enumerate(zip((11,12,8,10,9),我)))+'found '+'1'*128+'\ntowns '+'3'*97+'\n')
    e=dict(os.environ,GPU=c,GAME_HOME=(d/'家').as_posix(),REMOTE=str(d/'r.txt'),DM_CTL=(d/'ctl.txt').as_posix(),SEA_VOYAGE=(d/'v').as_posix(),SILENT='1',DM_AUDIO_MUTE='1',HOUR='14',STREAM_LOG='1',NAV_LOG='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',SHOT='3',SEA='1',RATE='1',WORLD_TEST='1',ORIGIN='43',DEST='47',AT_ANCHOR='0',DUEL_DEMO='1',TEST_ENCOUNTER='1',BATTLES=str(仗),BATTLE_SECONDS=str(秒),SOLO_RAM='1',BOARD114='1',HUNT_LORD='1',FULL_DECK='1',SHIP_CODE=我[0],MATES=','.join(我[1:]),FAME34=','.join([str(壳我[0]),'0']+[str(k) for k in 壳我[1:len(我)]]+['0']),SAILORS='220',SAILORS_2='220',SAILORS_3='220')
    f=d/'log.txt';p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(d/'r.txt'),p);t0=time.time();L=lambda:f.read_text(encoding='utf-8',errors='replace');拍=False
    while p.poll() is None and time.time()-t0<仗*(秒+45)+120:
        time.sleep(1)
        x=L()
        if x.rfind('BATTLE97 opened')<=x.rfind('TOLD 结果'):          # 战场里不按：那一下是给僚舰下令，会把仗打散
            with (d/'ctl.txt').open('a') as q:q.write('A\n')                       # 有话就点掉
        if not 拍 and 'BATTLE97 opened' in x and time.time()-t0>40 and '海战露' in x:runwin_.snap(p.pid,O/f'{c}.png');拍=True
        if 'HUD PASS' in x:break
    x=L();码=p.poll();p.kill();p.wait();坏=[l[:200] for l in x.splitlines() if re.search(r'出错 -|\[崩\]|三秒没做完|半路停|\[掉线\]|卡在|接战了还在等|还没编完',l)];停=(码 not in(None,0)) or any(re.search('出错|半路|三秒|掉线',b) for b in 坏)
    print('停了　' if 停 else '没停　',名,c[:6],f'{time.time()-t0:.0f} 秒，造海战',len(re.findall('BATTLE97 built',x)),'开打',len(re.findall('BATTLE97 opened',x)),'混战收、露',(len(re.findall('海战收',x)),len(re.findall('海战露',x))),'单挑、群战',(len(re.findall('called mode=0',x)),len(re.findall('called mode=1',x))),'排不出来',len(re.findall('排不出来',x)),'程序',码,'到头' if 'HUD PASS' in x else '没到头','显存',re.findall(r'显存在用 (\d+) 兆',x)[-6:],坏[:5],flush=True)
with runwin_.pool_(min(2,len(卡))) as X:list(X.map(一份,卡[:2]))
[shutil.rmtree(O/c/'家',ignore_errors=True) for c in 卡];print('走完')
