"""0.1.44xx 头一回上 Windows 的几样：nextwin.py 输出目录 拖船,朝外,起锚。拖船：四种残船拖在队尾，白天、夜里各一局；朝外：停在港里摆好的样子，五座港；起锚：真从城里出海，看头几秒船头转没转"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];O.mkdir(exist_ok=True)
BAD=r'.*(?:\[RED\]|CRASH|\[崩\]|\[显卡\] 出错|没有转好|没编成|中止).*'
def scene(名,秒,rx=None,exe='小航海时代',**e):
    d=O/名;d.mkdir(exist_ok=True);(d/'v').mkdir(exist_ok=True);log=d/'log.txt';env={**os.environ,'GAME_HOME':(H/'home').as_posix(),'REMOTE':str(d/'remote.txt'),'SEA_VOYAGE':(d/'v').as_posix(),'WORLD_TEST':'1','TEST_STEER':'1','SILENT':'1','SEA':'1','PORT_SCENE':'1','OCEAN_CAPE':'1','INSIGNIA':'1','SHOT':'3','STREAM_LOG':'1','LINE_LOG':'1','SHIP_CODE':'15','RATE':'1','GPU':os.environ.get('GPU','NVIDIA'),**e}
    p=runwin_.real([str(H/(exe+'.exe'))],cwd=H,env=env,stdout=log.open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(d/'remote.txt'),p);t=lambda:log.read_text(encoding='utf-8',errors='replace');end=time.time()+90
    while not re.search(r'GPU_BUDGET tick=\d{2}',t()) and p.poll() is None and time.time()<end:time.sleep(.2)
    began=time.time()
    for k,s in enumerate(秒):time.sleep(max(0,began+s-time.time()));runwin_.snap(p.pid,O/f'{名}_{k}.png')
    码=p.poll();p.kill();p.wait();L=t();现=re.findall(r'\[现译\].*',L);坏=re.findall(BAD,L);格=sorted(float(x) for x in re.findall(r'gpu_ms=([\d.]+)',L));图=len(list(O.glob(名+'_*.png')));看=re.findall(rx,L)[-6:] if rx else ['']
    print('过　' if 码 is None and not 坏 and not 现 and 图==len(秒) and 看 else '不对',名,f'图 {图}','程序',码,f'现译 {len(现)}',*现[:3],*坏[:3],'显卡中位 %.2f 毫秒'%(格[len(格)//2] if 格 else -1),*[str(x)[:150] for x in 看],flush=True)
def 拖船():
    e=dict(TOW104='15:3:0,14:6:0,33:2:0,8:9:0',MATES='14,8',ORIGIN='50');scene('拖船白天',(6,14,22),r'TUG104 .*',HOUR='13.5',**e);scene('拖船夜里',(6,14),r'TUG104 .*',HOUR='22',**e)
def 缆绳():
    for n,h in(('白天','13.5'),('夜里','22')):scene('缆绳'+n,(5,12,20),r'TUG104 .*',HOUR=h,TOW104='15:3:0,14:6:0',MATES='',ORIGIN='18',DEST='47',AT97='94560,37920,2.0')
def 老场面():
    WAR=dict(MATES='14,8',ENEMY_CODE='15',ENEMY_MATES='14,8',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1',TEST_STEER='');CLOSE={**WAR,'MATES':'','ENEMY_MATES':'','NAVAL_SKIP':'solo','SOLO_RAM':'1','SOLO_ME':'3','SOLO_FOE':'33','SOLO_SEED':'7'}
    for g in('NVIDIA','Intel'):scene('海战'+g,(12,25,40),GPU=g,**WAR);scene('单挑'+g,(8,16),r'SOLO105 .*',GPU=g,**CLOSE);scene('群战'+g,(8,16),r'SOLO105 .*',GPU=g,exe='骰子',RAM_MELEE='1',**CLOSE)
def 核显单挑():
    global scene;was=scene;scene=lambda n,*a,**k:n in('单挑Intel','群战Intel') and was(n,*a,**k);老场面()
def 群战():
    global scene;was=scene;scene=lambda n,*a,**k:'群战' in n and was(n,*a,**k);老场面()
def 朝外():
    for p in(0,25,50,18,67):scene(f'朝外{p}',(4,),r'\[朝外\] .*',FACE97='1',ORIGIN=str(p),HOUR='10',MATES='14,14,14,14',AT_ANCHOR='1')
def 起锚():
    """真从标题接着玩、从街上点出海。用的是 城里存.py 那几个函数，没有替玩家开船的测试档"""
    src=H/'src/main/qa/长跑/城里存.py';o=O/f'起锚{int(time.time())}';os.environ.update(HP_TEST='go;gold 900000;crew 90;keel 3;go',LINE_LOG='1');sys.argv=[str(src),str(o),'存'];ns={'__file__':str(src),'__name__':'cun'};exec(compile(src.read_text(encoding='utf-8').split("if what=='杀进程':")[0],str(src),'exec'),ns);d=ns['d'];g=ns['town']();T.Walk(g).until('street',ask='B',t=60);time.sleep(3);g.p.kill();g.p.wait();g.out.close();(d/'log.txt').rename(d/'头一局.txt');os.environ['HP_TEST']='late;go';错='';at=0;尾=None
    g=ns['titled']();ns['resume'](g)
    try:
        w=T.Walk(g);w.until('street',ask='B',t=60);at=len(g.log());w.sail('Right','Right','Right','Down')
        g.wait('TOWN asleep',at,60);end=time.time()+25              # 船员有话说就一句句点过去，船动了为止
        def last():return [[float(v) for v in m.split()[:3]] for m in re.findall(r'^LINE97 ?([^|\n]*)',g.log()[at:],re.M)]
        at=g.log().rfind('[出海] 离开')
        for _ in range(3):runwin_.snap(g.p.pid,O/f'起锚_先{_}.png');time.sleep(.3)
        while time.time()<end:                                   # 头一回出海有几句教学：按到船真走起来
            g.tap('A',.35);v=[float(m.split()[3]) for m in re.findall(r'^LINE97 ?([^|\n]*)',g.log()[at:],re.M) if len(m.split())>3]
            if g.log()[at:].count('有话等人点')>=1 and v and v[-1]>4.5:break
        for k in range(7):runwin_.snap(g.p.pid,O/f'起锚_{k}.png');time.sleep(.6)
        time.sleep(3);尾=len(g.log())
        f=d/'remote.txt'
        def say(*L):
            q=d/'r.tmp';q.write_text('\n'.join(L)+'\n');z=time.time()+10
            while f.exists() and time.time()<z:time.sleep(.05)
            os.replace(q,f);time.sleep(1.2)
        say('key 77 .1','wait 2');time.sleep(1.5)
        for k in range(6):runwin_.snap(g.p.pid,O/f'货单_{k}.png');say('key 38 .1','wait .6')
    except BaseException as x:错=repr(x)[:200]
    码=g.p.poll();L=g.log();q=[[float(v) for v in m.split()[:3]] for m in re.findall(r'^LINE97 ?([^|\n]*)',L[at:尾],re.M)][1:];(O/'起锚.txt').write_text('\n'.join(l for l in L.splitlines() if re.match(r'LINE97|\[朝外\]|.*\[出海\]',l)),encoding='utf-8')
    try:g.close()
    except Exception:pass
    转=[abs((a[2]-q[0][2]+3.14159)%6.28318-3.14159)*57.3 for a in q if len(a)>2] if q else [];走=((q[-1][0]-q[0][0])**2+(q[-1][1]-q[0][1])**2)**.5 if q else 0
    print('过　' if 码 is None and not 错 and len(转)>3 and max(转)<45 and 走>5 and not re.findall(BAD,L) else '不对','起锚','程序',码,错,f'记了 {len(q)} 拍','船头最多转了 %.0f 度'%max(转,default=-1),'走了 %.0f'%走,*re.findall(r'\[朝外\] .*',L)[-1:],flush=True)
def 货单():
    """海图上点城看它卖什么：翻开海图，一座座往下挑，拍下来对照各城的特产"""
    d=O/'货单';d.mkdir(exist_ok=True);(d/'v').mkdir(exist_ok=True);log=d/'log.txt';env={**os.environ,'GAME_HOME':(H/'home').as_posix(),'REMOTE':str(d/'remote.txt'),'SEA_VOYAGE':(d/'v').as_posix(),'WORLD_TEST':'1','TEST_STEER':'1','SILENT':'1','SEA':'1','PORT_SCENE':'1','OCEAN_CAPE':'1','INSIGNIA':'1','SHOT':'3','STREAM_LOG':'1','SHIP_CODE':'15','RATE':'1','ORIGIN':'50','HOUR':'10'}
    p=runwin_.real([str(H/'小航海时代.exe')],cwd=H,env=env,stdout=log.open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(d/'remote.txt'),p);t=lambda:log.read_text(encoding='utf-8',errors='replace');end=time.time()+90
    while not re.search(r'GPU_BUDGET tick=\d{2}',t()) and time.time()<end:time.sleep(.2)
    def say(*L):
        q=d/'r.tmp';q.write_text('\n'.join(L)+'\n');z=time.time()+10
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.05)
        os.replace(q,d/'remote.txt');time.sleep(.6)
    time.sleep(3);say('key 77 .1','wait 2')
    time.sleep(2);runwin_.snap(p.pid,O/'货单_0.png')
    for k in range(1,6):say('key 40 .1','wait .8');time.sleep(1);runwin_.snap(p.pid,O/f'货单_{k}.png')
    码=p.poll();p.kill();p.wait();坏=re.findall(BAD,t());print('过　' if 码 is None and not 坏 and len(list(O.glob('货单_*.png')))==6 else '不对','货单 图齐不齐，字对不对要看图','程序',码,*坏[:3],flush=True)
for f in sys.argv[2].split(','):globals()[f]()
print('走完',flush=True)
