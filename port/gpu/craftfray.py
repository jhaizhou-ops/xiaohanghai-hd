"""捏的船贴船混战：craftfray.py 输出目录 [图纸…]。我方三条是捏的，叫它贴上（BOARD114），真窗口；看 MEN_LOG 里甲板上拼刀的人，出现了就盯着那条拍，量脚底离甲板、出没出船舷"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();import runwin_
G=H/'src/main/qa/捏船/图纸';own=lambda s:(s&3)<<16|(s>>2&7)<<28;坏=0
for 图 in sys.argv[2:] or ['三体','最费']:
    d=O/图;(d/'v').mkdir(parents=True);行='\n'.join(f'ship {i} 14 80 80 220 114 284 200 200 4 3 1 {own(15+i)} 13 15 15 5' for i in(2,3,4));(d/'v/voyage').write_text('last 23\nat 141515 9547 3.2297 0\ntime 28\ngold 9\nfatigue 0\n'+行+'\nfound '+'1'*128+'\ntowns '+'3'*97+'\n',newline='\n')
    e=dict(os.environ,STREAM_LOG='1',GAME_HOME=(H/'home').as_posix(),REMOTE=str(d/'r.txt'),SEA_VOYAGE=(d/'v').as_posix(),SILENT='1',DM_AUDIO_MUTE='1',WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',HOUR='13.5',SEA_DUEL='1',DUEL_DEMO='1',STEADY='1',PACE85='60',DUEL_CLEAN='1',BOARD114='1',SHIP_CODE='14',ENEMY_CODE='14',MATES='14,14',ENEMY_MATES='14,14',FAME34='17,0,18,19,0,0',FORGE_TEST=','.join(f'{k}={(G/f"{图}.ship").as_posix()}' for k in(17,18,19)),MEN_LOG='1',LOOK114='0,46,.8')
    f=d/'log.txt';p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(d/'r.txt'),p);L=lambda:f.read_text(encoding='utf-8',errors='replace');t=time.time()
    while 'GPU_BUDGET' not in L() and time.time()-t<200 and p.poll() is None:time.sleep(.2)
    time.sleep(2);(d/'q').write_text('key 13 .08\n');os.replace(d/'q',d/'r.txt');t=time.time();k=0;人=lambda s:re.findall(r'^MAN114 \S+ (\d+) on=(\d+) st=(\d) x=\S+ y=(\S+) z=(\S+) deck=(\S+) out=(\S+)',s,re.M);上次=0
    while time.time()-t<170 and p.poll() is None and k<8:
        q=[m for m in 人(L()[-60000:]) if m[1] in '023' and m[2]=='3']
        if q and time.time()-上次>3:runwin_.snap(p.pid,O/f'{图}_{k}.png');k+=1;上次=time.time()
        time.sleep(.7)
    k or runwin_.snap(p.pid,O/f'{图}_没拼上.png');x=L();码=p.poll();p.kill();p.wait();M=[m for m in 人(x) if m[1] in '023'];拼=sum(m[2]=='3' for m in M);悬=max([abs(float(m[3])-float(m[5])) for m in M] or [0]);外=max([abs(float(m[4]))-float(m[6]) for m in M] or [0]);红=re.findall(r'.*\[RED\].*|.*\[崩\].*|.*出错.*',x);ok=码 is None and 拼 and not 红 and 悬<.5 and 外<.3;坏+=not ok
    print('过　' if ok else '不对',图,'程序',码,f'站位 {len(M)} 个，拼刀 {拼} 个，脚底离甲板最多 {悬:.2f}，出船舷最多 {外:.2f}，拍 {k}',红[:2],flush=True)
print('不对',坏);print('走完',flush=True)
