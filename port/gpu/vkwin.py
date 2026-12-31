"""Vulkan 官方查错层过一遍整个游戏：vkwin.py 输出目录 甲:环境=值,… 乙:… [只走哪几场]。每组环境各走标题、海上、街上到广场、海战、单挑、群战，末尾列出每条规矩哪组在哪场报了几回，和头一次的原话；只在后一组有的打 ★。
查错层的 dll 和 json 放在 uw4-gpu/（不随包）。例：vkwin.py 查 新: 老:VK11=1"""
import collections,json,os,re,shutil,subprocess as sp,sys,threading,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();A=H/'game/main/coasts/sailing'
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
G=[(x.split(':',1)[0],dict(y.split('=',1) for y in x.split(':',1)[1].split(',') if y)) for x in sys.argv[2:] if ':' in x];only=[x for x in sys.argv[2:] if ':' not in x]
CHECK=dict(VKCHECK='1',VK_LAYER_PATH=str(H.parent),SILENT='1',VK_LAYER_DUPLICATE_MESSAGE_LIMIT='1000000');SEA=dict(WORLD_TEST='1',TEST_STEER='1',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14.5',SHOT='3',SEA='1',ORIGIN='50',RATE='1',STREAM_LOG='1')
WAR=dict(WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',SHIP_CODE='15',ENEMY_CODE='15',MATES='14,8',ENEMY_MATES='14,8',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1');CLOSE=WAR|dict(MATES='',ENEMY_MATES='',NAVAL_SKIP='solo',SOLO_RAM='1',SOLO_ME='3',SOLO_FOE='33',SOLO_SEED='7')
# 名目、哪个程序、环境、日志里等到什么算到了、到了以后看几秒
场=[('标题','小航海时代',dict(TITLE_FIRST='1',OPENING='0'),r'FRAME tick=\d{3}',15),('海上','小航海时代',SEA,r'GPU_BUDGET tick=\d{2}',20),('海战','小航海时代',WAR,r'GPU_BUDGET tick=\d{2}',40),('单挑','骰子',CLOSE|dict(RAM_MELEE='0',RAM_ART='1'),r'SOLO105 ready',30),('群战','骰子',CLOSE|dict(RAM_MELEE='1'),r'FRAY|MELEE|GPU_BUDGET tick=\d{3}',60)]
报=collections.defaultdict(collections.Counter);话={};锁=threading.Lock()
def tally(组,名,x):
    L=x.splitlines()
    for i,l in enumerate(L):
        m=re.search(r'(VUID-[\w-]+|UNASSIGNED[\w-]+|SYNC-[\w-]+|BestPractices[\w-]+)',l)
        if m and re.search('Error|Warn',l,re.I):
            甲=re.search(r'(vk\w+)\(\)',' '.join(L[i:i+2]));键=m[1]+(' '+甲[1] if 甲 else '')      # 同一条规矩，出在哪个命令上分开记
            with 锁:报[键][组+'·'+名]+=1;话.setdefault((键,组),' ／ '.join(L[i:i+4])[:1500])
def shot(d,n):r=d/'r.tmp';r.write_text(f'shot {n}\n',encoding='utf-8');os.replace(r,d/'remote.txt')
def one(组,env,名,exe,e,mark,sec):
    d=O/f'{组}-{名}';d.mkdir();(d/'v').mkdir();home=O/('家'+组);home.mkdir(exist_ok=True);n=f'VK_{组}_{名}';f=d/'log.txt';L=lambda:f.read_text(encoding='utf-8',errors='replace');p=sp.Popen([str(H/(exe+'.exe'))],cwd=H,env=dict(os.environ,GAME_HOME=home.as_posix(),REMOTE=str(d/'remote.txt'),SEA_VOYAGE=(d/'v').as_posix(),**(CHECK|e|env)),stdout=f.open('wb'),stderr=sp.STDOUT);t=time.time()
    while not re.search(mark,L()) and p.poll() is None and time.time()-t<240:time.sleep(.3)
    到=bool(re.search(mark,L()));用=time.time()-t;time.sleep(3)
    if 名=='单挑':(d/'r.tmp').write_text('key 65\n');os.replace(d/'r.tmp',d/'remote.txt');time.sleep(1)
    for k in range(3):
        if p.poll() is None:shot(d,f'{n}{k}')
        time.sleep(sec/3)
    码=p.poll();p.kill();p.wait();[shutil.move(str(q),str(d/q.name)) for q in A.glob(n+'*')];x=L();tally(组,名,x);out(组,名,x,码,f'{"到了" if 到 else "没到"}，{用:.0f} 秒')
def out(组,名,x,码,s):print(组,名,s,f'程序 {码}','｜老式通道' if '走老式画布通道' in x else '',f'｜走了 {max([int(a) for a in re.findall("GPU_BUDGET tick=([0-9]+)",x)] or [0])} 拍',*sorted(set(re.findall(r'\[显卡\] (?:出错|驱动不收|没编成|缺少).*|\[崩\].*',x)))[:3],flush=True)
def town(组,env):
    d=O/f'{组}-街上';d.mkdir();g=T.Game(d,2,ORIGIN='50',STREAM_LOG='1',PIPE_TAG=组,**(CHECK|env));码='';at=lambda x,y:f'T{x/1920:.4f}x{y/1080:.4f}';s=''
    try:
        T.arrive(g,50,0);time.sleep(4);s='到了街上';end=time.time()+90
        while '[square] P' not in g.log() and time.time()<end:g.tap(at(900,90),5)
        s+='、广场' if '[square] P' in g.log() else '、没进广场';time.sleep(8);g.tap('Right',1);g.shot(d/'广场.png')
    except BaseException as e:s+=' 没走完 '+repr(e)[:90]
    码=g.p.poll();x=g.log();g.close();tally(组,'街上',x);out(组,'街上',x,码,s)
def lane(组,env):
    for c in 场:
        if not only or c[0] in only:one(组,env,*c)
    if not only or '街上' in only:town(组,env)
W=[threading.Thread(target=lane,args=g) for g in G];[w.start() for w in W];[w.join() for w in W]
末=G[-1][0]
for v,c in sorted(报.items()):
    新=all(k.startswith(末+'·') for k in c);print(('★ ' if 新 and len(G)>1 else '')+v,dict(c),flush=True)
    if 新 or len(G)==1:print('    ',话.get((v,末),'')[:1100],flush=True)
(O/'报.json').write_text(json.dumps({'报':报,'话':{f'{a}|{b}':w for (a,b),w in 话.items()}},ensure_ascii=False,indent=1),encoding='utf-8');print(f'规矩 {len(报)} 条');print('走完',flush=True)
