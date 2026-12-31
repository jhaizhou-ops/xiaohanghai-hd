"""同一局海战一秒几张：fpswin.py 输出目录 几回。点敌船、不点交替着开，各 25 秒；数的是交上去的张数（GPU_BUDGET 行），不拍图"""
import os,re,subprocess as sp,sys,time;from pathlib import Path
H=Path(__file__).resolve().parent;O=H/sys.argv[1];O.mkdir(exist_ok=True);sys.stdout.reconfigure(encoding='utf-8',line_buffering=True)
for i in range(int(sys.argv[2])):
    for 名,更 in(('不点',{}),('点了',dict(FRAY_TAP='1.5 mark 1'))):
        d=O/f'{名}{i}';d.mkdir(exist_ok=True);(d/'v').mkdir(exist_ok=True);f=d/'log.txt';r=d/'r.txt'
        e=dict(os.environ,GAME_HOME=(H/'home').as_posix(),REMOTE=str(r),SEA_VOYAGE=(d/'v').as_posix(),SILENT='1',WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',SHIP_CODE='15',ENEMY_CODE='14',MATES='14,8',ENEMY_MATES='15,12,8',ORIGIN='18',DEST='47',HOUR='14.5',AT97='100000,30000,0',SEA_DUEL='1',STEADY='1',DUEL_WIND='3.1',**更)
        p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);L=lambda:f.read_text(encoding='utf-8',errors='replace');t=time.time()
        while 'GPU_BUDGET tick=' not in L() and time.time()-t<90:time.sleep(.2)
        time.sleep(4);(d/'q').write_text('key 13\n');os.replace(d/'q',r);time.sleep(3);n=lambda:L().count('GPU_BUDGET tick=');a,t=n(),time.time();time.sleep(18);b=n();s=time.time()-t;x=L();p.kill();p.wait();print(名,i,f'每秒 {(b-a)/s:.0f} 张','盯着' if re.search(r'TAP129 .*做了.*盯着 1',x) else '没盯',flush=True)
print('走完',flush=True)
