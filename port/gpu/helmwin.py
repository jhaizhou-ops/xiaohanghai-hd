"""Windows 真窗口、真按键（窗口消息那条路）按右方向键：海战里点一下、按半秒、按一秒，船头转几度。helmwin.py 输出目录。该和 main/qa/输入/打舵真.py 对得上：5、7、12 度"""
import os,re,subprocess as sp,sys,time;from pathlib import Path
H=Path(__file__).resolve().parent;O=H/sys.argv[1];O.mkdir(exist_ok=True);sys.stdout.reconfigure(encoding='utf-8',line_buffering=True)
for 名,秒,期 in(('点一下',.08,5),('按半秒',.5,7),('按一秒',1.,12)):
    d=O/名;d.mkdir(exist_ok=True);(d/'v').mkdir(exist_ok=True);f=d/'log.txt';r=d/'r.txt'
    e=dict(os.environ,GAME_HOME=(H/'home').as_posix(),REMOTE=str(r),SEA_VOYAGE=(d/'v').as_posix(),SILENT='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',WORLD_TEST='1',VIEW_FREE='9999',STICK_LOG='1',SHIP_CODE='15',ENEMY_CODE='4',ORIGIN='18',DEST='47',HOUR='14.5',AT97='100000,30000,0',SEA_DUEL='1',STEADY='1',DUEL_WIND='1.45')
    p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);L=lambda:f.read_text(encoding='utf-8',errors='replace');t=time.time()
    while 'STICK ' not in L() and time.time()-t<90:time.sleep(.2)
    def say(w):(d/'q').write_text(w+'\n');os.replace(d/'q',r)
    Y=lambda:[float(x) for x in re.findall(r'^STICK \S+ (\S+)',L(),re.M)]
    time.sleep(3);say('key 13');time.sleep(2);a=Y()[-1];say(f'key 39 {秒}');time.sleep(秒+3);b=Y()[-1];码=p.poll();p.kill();p.wait();转=-(((b-a+3.14159265)%6.2831853)-3.14159265)*57.29578
    print('过　' if 码 is None and abs(转-期)<=2.5 else '不对',名,f'转了 {转:.0f} 度，该 {期} 上下','程序',码,flush=True)
print('走完',flush=True)
