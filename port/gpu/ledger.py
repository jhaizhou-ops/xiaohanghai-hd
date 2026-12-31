"""驱动编画法时崩，记账记得对不对、慢多少（内测 某位玩家）：ledger.py 输出目录。装作编二十三道各崩一回（PIPE_CRASH），看盘上记了几条；再不装，照那本账开一局，量海战每张显卡多少毫秒；最后账清空再量"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
import runwin_
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();sys.stdout.reconfigure(encoding='utf-8',line_buffering=True);家=O/'家';家.mkdir()
名='escortPose atmosphere launch clothStep floatHarbour drainDeck noise3 fourier deposits carry74 waveColumn86 breakers oarTrail floatBuoy occlusion shoalMap waveBack86 gradient noise2 lanes87At print87At mistLight oarMeasure'.split()
[shutil.copy(p,家) for p in (H/'home').iterdir() if p.is_file() and p.name=='shapes.txt']      # 画法缓存不带：现成的不会真编，也就崩不着
账=lambda:{p.name:len(p.read_text(encoding='utf-8',errors='replace').splitlines())-1 for p in 家.glob('*.no')}
冷=int(time.time())%100000000
def 局(n,**更):
    d=O/n;d.mkdir();e=dict(os.environ,GAME_HOME=家.as_posix(),REMOTE=str(d/'r.txt'),SEA_VOYAGE=d.as_posix(),SILENT='1',DM_AUDIO_MUTE='1',HOUR='14',STREAM_LOG='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',SHOT='3',SEA='1',RATE='1',WORLD_TEST='1',ORIGIN='43',DEST='47',AT_ANCHOR='0',DUEL_DEMO='1',SEA_DUEL='1',STEADY='1',SHIP_CODE='15',ENEMY_CODE='14',MATES='15,15,14,14',ENEMY_MATES='14,14,15,15',FINE='0',COLD=str(冷),**更)
    f=d/'log.txt';p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(d/'r.txt'),p);L=lambda:f.read_text(encoding='utf-8',errors='replace');z=time.time()+420;t0=0
    while p.poll() is None and time.time()<z:
        time.sleep(.5);x=L()
        if not t0 and 'GPU_BUDGET' in x:t0=time.time();(d/'q').write_text('key 13 .08\n');os.replace(d/'q',d/'r.txt')
        if t0 and time.time()-t0>45:break
    x=L();码=p.poll();码 is None and runwin_.snap(p.pid,O/f'{n}.png');p.kill();p.wait();M=[float(a) for a in re.findall(r'BATTLE_MS clock=[\d.]+ gpu=([\d.]+)',x)][3:];M.sort()
    print(n,'程序',码,'崩过',len(re.findall('时自己崩了',x)),'道，没优化的',len(re.findall('关掉驱动的优化再编',x)),'道，跳过',len(re.findall('编不动，跳过',x)),'，盘上记着',账(),'；显卡每张中位',M[len(M)//2] if M else None,'毫秒',len(M),'个，画到',re.findall(r'RESOLUTION.*',x)[-1:],re.findall(r'\[显卡\] 上回[^\n]*',x)[:2],flush=True)
局('装作崩',PIPE_CRASH=','.join(名));局('照账开');[p.unlink() for p in 家.glob('*.no')];局('账清了')
if len(sys.argv)>2:                                             # 拿老版本记的那本账来：该整本作废
    [shutil.copy(p,家) for p in Path(sys.argv[2]).glob('*.no')];局('老账')
shutil.rmtree(家,ignore_errors=True) if '留' not in sys.argv else None;print('走完')
