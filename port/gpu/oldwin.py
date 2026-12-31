"""装作一块老英特尔核显（2026-12-27 内测 某位玩家）：读不了没写明格式的图；编某些着色器时驱动自己崩。oldwin.py [挑|崩]：每样各走海上、单挑（挑：只走单挑；崩：只走驱动崩那两回），图留在 老核显/。game.py 专项 ../../oldwin.py"""
import os,re,shutil,subprocess as sp,sys,time
from pathlib import Path
H=Path(__file__).resolve().parent;O=H/'老核显';A=H/'game/main/coasts/sailing';shutil.rmtree(O,ignore_errors=True);O.mkdir()
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
SEA=dict(WORLD_TEST='1',TEST_STEER='1',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14.5',SHOT='3',SEA='1',ORIGIN='50',RATE='1',STREAM_LOG='1')
DUEL=dict(WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',SHIP_CODE='15',ENEMY_CODE='15',MATES='',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1',NAVAL_SKIP='solo',SOLO_RAM='1',RAM_MELEE='0',RAM_ART='1',SOLO_ME='3',SOLO_FOE='33',SOLO_SEED='7')      # 差不多招招奥义：单挑那两个替代版只在奥义里画。走查用的 骰子.exe 才认 RAM_*
def go(name,home,scene,at,**more):
    d=O/name;d.mkdir();rem=d/'remote.txt';(d/'v').mkdir();e={k:v for k,v in os.environ.items() if k!='HP_TEST'};e.update(GAME_HOME=home.as_posix(),REMOTE=str(rem),SEA_VOYAGE=(d/'v').as_posix(),SILENT='1',**scene,**more);duel='RAM_MELEE' in scene;p=sp.Popen([str(H/('骰子.exe' if duel else '小航海时代.exe'))],cwd=H,env=e,stdout=(d/'log.txt').open('wb'),stderr=sp.STDOUT);L=lambda:(d/'log.txt').read_text(encoding='utf-8',errors='replace');t=time.time()
    while not re.search('SOLO105 ready' if duel else 'GPU_BUDGET',L()) and p.poll() is None and time.time()-t<100:time.sleep(.1)
    t=time.time();got=0
    if duel:time.sleep(4);r=d/'r.tmp';r.write_text('key 65\n',encoding='utf-8');os.replace(r,rem)      # 拨成自动打，奥义才放得出来
    for i,s in enumerate(at):
        time.sleep(max(0,t+s-time.time()));r=d/'r.tmp';r.write_text(f'shot OLD_{name}_{i}\n',encoding='utf-8');os.replace(r,rem)
    time.sleep(2);码=p.poll();p.kill();p.wait()
    for f in A.glob(f'OLD_{name}_*'):shutil.move(str(f),str(O/f.name[4:]));got+=1
    x=L();m=[(int(a),float(b)) for a,b in re.findall(r'GPU_BUDGET tick=(\d+) .*?end=([\d.]+)',x)][-240:];n=re.findall(r'驱动编 (\S+) 时自己崩了',x);print('过　' if 码 is None and got==len(at) else '不对',name,f'程序 {码}，图 {got}/{len(at)}',f'末几秒每秒 {(m[-1][0]-m[0][0])/max(.01,m[-1][1]-m[0][1]):.0f} 张' if len(m)>9 else '','｜替代版' if '也用替代版' in x else '',f'｜驱动崩了 {len(n)} 回 {sorted(set(n))[:5]}' if n else '',*re.findall(r'上回有 \d+ 条编不动',x)[:1],*sorted(set(re.findall(r'\[显卡\] (?:驱动不收|出错).*|\[崩\].*|.*\[RED\].*',x)))[:4],flush=True)
def home(n):d=O/('家'+n);d.mkdir();[shutil.copy(f,d) for f in (H/'home').glob('pipes*.bin')];return d
NO=dict(NO_FEAT='shaderStorageImageReadWithoutFormat')
DT=[6+1.6*i for i in range(32)];only=sys.argv[1:];a=home('照常');b=home('缺读图')
if not only or '挑' in only:go('挑照常',a,DUEL,DT);go('挑缺读图',b,DUEL,DT,**NO)
if '挑' in only:print('走完',flush=True);sys.exit()
if '崩' not in only:go('海照常',a,SEA,(8,));go('海缺读图',b,SEA,(8,),**NO)
c=home('驱动崩');BAD=dict(PIPE_CRASH='atmosphere,seen86!,waterF,layerF,shipF!',COLD='4321');go('驱动崩头回',c,SEA,(8,),**BAD);go('驱动崩再开',c,SEA,(8,),**BAD)
print('走完',flush=True)
