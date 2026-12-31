"""真窗口打一局：点敌船，自己追着打。huntwin.py 输出目录 [FRAY_TAP 的单子，默认点她、推舵、再点] [环境=值 …]。每一秒半拍一张，日志里盯着谁、打响几轮、每秒几张都报"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path;from PIL import Image
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();(O/'v').mkdir();A=H/'game/main/coasts/sailing';rem=O/'remote.txt';f=O/'log.txt';more=dict(x.split('=',1) for x in sys.argv[2:])
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
e=dict(os.environ,GAME_HOME=(H/'home').as_posix(),REMOTE=str(rem),SEA_VOYAGE=(O/'v').as_posix(),SILENT='1',WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',SHIP_CODE='15',ENEMY_CODE='14',MATES='14,8',ENEMY_MATES='15,12,8',ORIGIN='18',DEST='47',HOUR='14.5',AT97='100000,30000,0',SEA_DUEL='1',STEADY='1',DUEL_WIND='1.45',DUEL_TRACE='1',POINT129='1',FRAY_TAP='1.5_mark_1;22_key_0;25_next_0'.replace('_',' '));e.update(more)
p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);L=lambda:f.read_text(encoding='utf-8',errors='replace');t=time.time()
while not re.search(r'^DUEL |^ARMED97 ',L(),re.M) and p.poll() is None and time.time()-t<120:time.sleep(.1)
def tell(w):(O/'r.tmp').write_text(w+'\n');os.replace(O/'r.tmp',rem)
time.sleep(3);got=[]
for n in range(26):
    if p.poll() is not None:break
    if n==2:tell('key 13');time.sleep(.5)      # 布阵那一屏按“开战”
    name=f'HW_{os.getpid()}_{n:02}';tell(f'shot {name}');got.append(name);time.sleep(1.4)
time.sleep(.5);x=L();码=p.poll();p.kill();p.wait()
for n,name in enumerate(got):
    q=A/name
    if q.exists():b=q.read_bytes();W,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');Image.frombytes('RGB',(W,h),b[8:],'raw','BGRX').save(O/f'{n:02}.png');q.unlink()
m=[(int(a),float(b)) for a,b in re.findall(r'GPU_BUDGET tick=(\d+) .*?end=([\d.]+)',x)];print('过　' if 码 is None and 'CRASH' not in x and '[崩]' not in x else '不对','程序',码,'我方旗舰打响',len(re.findall(r'^SHOT101 \S+ 0 ',x,re.M)),'轮，全场',len(re.findall(r'^SHOT101 ',x,re.M)),f'每秒 {(m[-1][0]-m[0][0])/max(.01,m[-1][1]-m[0][1]):.0f} 张' if len(m)>9 else '',*re.findall(r'^(?:TAP129.*|END .*|HUNT129.*|HELM129.*|SAID119.*)',x,re.M)[:30],sep='\n  ',flush=True);print('走完',flush=True)
