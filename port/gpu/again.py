"""一趟里反复上甲板混战再回海战，不重开：again.py 输出目录 局名 几分钟 [显卡,显卡]。零秒直冲接舷，单挑、混战演完收场重搭海，打完按“再战”（R）。报单挑群战各几场、回来几回、显存、停没停"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
import runwin_
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();sys.stdout.reconfigure(encoding='utf-8',line_buffering=True)
局={'某位玩家':('29','15,15,15,5','22','15,14','1,13,0,0,0,2,0,0'),'某位玩家':('28','28','8','8,8,8,8','0,0,0,0,0,0,0'),'平':('15','15,15,15,15','22','15,14','0,0,0,0,0,0,0,0')}
我,僚,敌,从,壳=局[sys.argv[2]];分=float(sys.argv[3]);卡=(sys.argv[4] if len(sys.argv)>4 else 'NVIDIA').split(',')
def 一份(c):
    d=O/c;(d/'家').mkdir(parents=True);(d/'ctl.txt').write_text('')
    if (H/'home').is_dir():[shutil.copy(p,d/'家') for p in (H/'home').iterdir() if p.is_file() and p.name.startswith(('pipes-','shapes')) and not p.name.endswith('.no')]
    e=dict(os.environ,GPU=c,GAME_HOME=(d/'家').as_posix(),REMOTE=str(d/'r.txt'),DM_CTL=(d/'ctl.txt').as_posix(),SEA_VOYAGE=d.as_posix(),SILENT='1',DM_AUDIO_MUTE='1',HOUR='14',STREAM_LOG='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',SHOT='3',SEA='1',RATE='1',WORLD_TEST='1',ORIGIN='43',DEST='47',AT_ANCHOR='0',DUEL_DEMO='1',SEA_DUEL='1',STEADY='1',SOLO_RAM='1',FULL_DECK='1',SHIP_CODE=我,MATES=僚,ENEMY_CODE=敌,ENEMY_MATES=从,FAME34=壳,SAILORS='220',SAILORS_2='220',SAILORS_3='220',FINE='2')
    e.update(x.split('=',1) for x in sys.argv[5:])
    f=d/'log.txt';p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(d/'r.txt'),p);L=lambda:f.read_text(encoding='utf-8',errors='replace');z=time.time()+150
    while p.poll() is None and 'GPU_BUDGET' not in L() and time.time()<z:time.sleep(.5)
    def 键(k):(d/'q').write_text(f'key {k} .08\n');os.replace(d/'q',d/'r.txt')
    time.sleep(2);键(13);t0=time.time();下=t0+30
    while p.poll() is None and time.time()-t0<分*60:
        time.sleep(1)
        if time.time()>下:键(82);下=time.time()+30
    x=L();码=p.poll();码 is None and runwin_.snap(p.pid,O/f'{c}.png');p.kill();p.wait();坏=[l[:220] for l in x.splitlines() if re.search(r'出错 -|\[崩\]|三秒没做完|半路停|\[掉线\]|还没编完',l)];停=码 is not None or any(re.search('出错|半路|三秒|掉线',b) for b in 坏);钟=[float(a) for a in re.findall(r'BATTLE_MS clock=([\d.]+)',x)]
    print('停了　' if 停 else '没停　',sys.argv[2],c[:6],f'{time.time()-t0:.0f} 秒，单挑',len(re.findall('called mode=0',x)),'群战',len(re.findall('called mode=1',x)),'回来',len(re.findall(r'SOLO105 mode=\d opened',x)),'重开的仗',sum(b<a for a,b in zip(钟,钟[1:])),'排不出来',len(re.findall('排不出来',x)),'程序',码,'显存',[int(a) for a in re.findall(r'(\d+) MB on the card',x)][::max(1,len(re.findall(r'MB on the card',x))//8)],坏[:6],flush=True)
with runwin_.pool_(min(2,len(卡))) as X:list(X.map(一份,卡[:2]))
[shutil.rmtree(O/c/'家',ignore_errors=True) for c in 卡];print('走完')
