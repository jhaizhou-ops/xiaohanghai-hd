"""捏的船断桅、断成两截，暴风里开：craftwreck.py 输出目录。真窗口，每隔几秒拍一张"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();import runwin_
sys.stdout.reconfigure(encoding='utf-8',line_buffering=True);G=H/'src/main/qa/捏船/图纸';own=lambda s:(s&3)<<16|(s>>2&7)<<28
战=dict(SEA_DUEL='1',DUEL_DEMO='1',STEADY='1',PACE85='60',DUEL_CLEAN='1',HOUR='13.5',SHIP_CODE='15',ENEMY_CODE='14',MATES='15,15',ENEMY_MATES='14,14',FAME34='0,18,0,0,19,20',SAILORS='220',SAILORS_2='220',SAILORS_3='220')
局=[('断桅三体',战|dict(FORGE_SNAP='1,0,6',LOOK114='1,40,.5'),'三体',(5,7,9,12)),('断桅盖伦',战|dict(FORGE_SNAP='1,1,6',LOOK114='1,40,.5'),'起手2',(5,7,9,12)),('断成两截',战|dict(FORGE_SPLIT='1,6',LOOK114='1,46,.5'),'三体',(5,8,11,16))]+[(f'暴风{海}',dict(SEA=海,HOUR='10',RATE='1',POSE_T='1',TITLE_FIRST='1',OPENING='0',ORIGIN='18',SHIP_CODE='15'),'最费',(4,9,14,20)) for 海 in('5','6')]
for 名,更,图,刻 in 局:
    d=O/名;战局='SEA_DUEL' in 更;d.mkdir();(d/'v').mkdir() if 战局 else shutil.copytree(H/'csN/档/捏新',d/'v',ignore=shutil.ignore_patterns('save.lock'));(d/'ctl.txt').write_text('');行='\n'.join(f'ship {i+2} {15 if 战局 else 14} 80 80 220 114 284 200 200 4 3 3 {66 if 战局 else own(17+i)} 13 15 15 5' for i in range(3));战局 and (d/'v/voyage').write_text('last 23\nat 141515 9547 3.2297 0\ntime 28\ngold 9000\nfatigue 0\n'+行+'\nfound '+'1'*128+'\ntowns '+'3'*97+'\n',newline='\n')
    e=dict(os.environ,STREAM_LOG='1',NAV_LOG='1',GAME_HOME=(H/'home').as_posix(),REMOTE=str(d/'r.txt'),SEA_VOYAGE=(d/'v').as_posix(),SILENT='1',DM_AUDIO_MUTE='1',WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',DM_CTL=(d/'ctl.txt').as_posix(),FORGE_TEST=','.join(f'{k}={(G/f"{图}.ship").as_posix()}' for k in range(17,21)))|更
    if not 战局:e.pop('FORGE_TEST');e.pop('WORLD_TEST')
    f=d/'log.txt';p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(d/'r.txt'),p);L=lambda:f.read_text(encoding='utf-8',errors='replace');t=time.time()
    def say(w):(d/'q').write_text(w+'\n');os.replace(d/'q',d/'r.txt');time.sleep(.3)
    if 战局:
        while 'GPU_BUDGET' not in L() and time.time()-t<200 and p.poll() is None:time.sleep(.2)
        time.sleep(2);say('key 13 .08');钟=lambda:float((re.findall(r'BATTLE_MS clock=([\d.]+)',L()) or ['0'])[-1]);t=time.time()
        for s in 刻:
            while 钟()<s and time.time()-t<60 and p.poll() is None:time.sleep(.05)
            p.poll() is None and runwin_.snap(p.pid,O/f'{名}_{s:02}.png')
    else:
        while not re.search(r'\[账本\] (起来|上街)',L()) and time.time()-t<240 and p.poll() is None:
            if '[存档] 载入' not in L():(d/'ctl.txt').open('a').write('A\n')
            time.sleep(1)
        time.sleep(4);t=time.time()
        for s in 刻:
            (d/'ctl.txt').open('a').write('A\nA\nA\n');time.sleep(max(0,t+s-time.time()));p.poll() is None and runwin_.snap(p.pid,O/f'{名}_{s:02}.png')
    y=L();码=p.poll();p.kill();p.wait();姿=re.findall(r'^POSE_T (\d+) (\S+) (\S+)',y,re.M);坏数=sum('nan' in b+c or 'inf' in b+c for _,b,c in 姿);红=re.findall(r'.*\[RED\].*|.*\[崩\].*|.*出错.*',y);print('过　' if 码 is None and not 红 and not 坏数 else '不对',名,图,'程序',码,f'姿态 {len(姿)} 拍，坏数 {坏数}' if 姿 else '',红[:2])
print('走完')
