"""新船在 Windows 上走一遍，十三条全上：shipswin.py 输出目录 海|图|岸|存|战|接|单|混 [名,名…]。开真窗口、实时跑，每局拍图，数当场现译、报错、停机。
海：三条一队，正经在各自的老家买下、配水手，从雅加达出海，开到马六甲进城，交班两回逐项对账（窗口里原程序醒着，自己写的船队它不认）；存：买下三条，回到街上当场杀掉，从标题接着玩，船和图纸逐条比，再出海打开海图（头一条是旗舰）；图：和存一样，一条条轮着当旗舰；岸：再从海图上瞬间移动，连拍到岸页；战：六条打一仗，一条都不落；接：我方僚舰去贴同型船；单、混：十三副甲板各打一场单挑、群战。船的装配照 main/play/shells 的图纸，和 交接/创新/新船型/工具/看船.py 一样算"""
import os,re,shutil,subprocess as sp,sys,time
from pathlib import Path
HERE=Path(__file__).resolve().parent;R=HERE/'src';O=Path(sys.argv[1]).resolve();O.mkdir(parents=True,exist_ok=True)
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
壳=[(n,int(t)) for n,t in re.findall(r'\{"(\w+)",(\d+),',(R/'main/play/shells/shells.h').read_text(encoding='utf-8'))];号={n:i+1 for i,(n,_) in enumerate(壳)};型=dict(壳)
表={m[0].lower():m for m in re.findall(r'\[KEEL_(\w+)\]=\{"(.*?)",(\d+),\d+,\{(\d+),(\d+),(\d+)\},([\d|]+),(\d+),\d+,\{[^}]*\},\{(.*?)\}\},',(R/'main/play/shells/keel.h').read_text(encoding='utf-8'))};名=list(表)
仓=lambda m,k:[int(x.split(',')[1]) for x in re.findall(r'\d+,\d+',m[8])].count(k)
def 船(id,n):m=表[n];s=号[n];旗=eval(m[6]);return f'ship {id} {型[n]} {m[2]} {m[2]} 230 110 300 200 200 {仓(m,9)} {m[7]} {仓(m,8)} {旗&0xffff|(s&3)<<16|(s>>2&7)<<28} 3 {m[3]} {m[4]} {m[5]}'
def 座(n):m=表[n];return f'{号[n]}:{m[7]}:{仓(m,8)}:110:230:{m[2]}:{eval(m[6])}:{m[3]}:{m[4]}:{m[5]}'
def 局(名字,队,秒,**e):
    d=O/名字;shutil.rmtree(d,ignore_errors=True);d.mkdir();(d/'voyage').write_text('last 23\nat 141515 9547 3.2297 0\ntime 28\ngold 9\nfatigue 0\n'+'\n'.join(船(i+2,n) for i,n in enumerate(队[:3]))+'\nfound '+'1'*128+'\ntowns '+'3'*97+'\n')
    rem=d/'remote.txt';log=d/'log.txt';env={**os.environ,'GAME_HOME':str(HERE/'home').replace('\\','/'),'REMOTE':str(rem),'SEA_VOYAGE':str(d).replace('\\','/'),'WORLD_TEST':'1','SILENT':'1','SEA':'1','HOUR':'13.5','PORT_SCENE':'1','OCEAN_CAPE':'1','INSIGNIA':'1','SHOT':'3','STREAM_LOG':'1','TEST_STEER':'1',**e}
    p=sp.Popen([str(HERE/'小航海时代.exe')],cwd=HERE,env=env,stdout=log.open('wb'),stderr=sp.STDOUT);t=lambda:log.read_text(encoding='utf-8',errors='replace');end=time.time()+90;n=0
    def 说(*L):
        f=d/'r.tmp';f.write_text('\n'.join(L)+'\n');stop=time.time()+12
        while rem.exists() and time.time()<stop:time.sleep(.05)
        for _ in range(40):
            try:os.replace(f,rem);break
            except PermissionError:time.sleep(.05)
    while not re.search(r'FRAME|FLEET97|GPU_BUDGET|SOLO105|BATTLE97|\[上屏\]',t()) and p.poll() is None and time.time()<end:time.sleep(.2)
    began=time.time()
    for s in 秒:
        time.sleep(max(0,began+s-time.time()))
        if p.poll() is not None:break
        说(f'shot s{os.getpid()}_{n}');n+=1
    time.sleep(1.5);码=p.poll()
    if 码 is None:
        说('quit')
        try:p.wait(20)
        except sp.TimeoutExpired:p.kill()
    L=t();G=HERE/'game/main/coasts/sailing';图=0
    for i in range(n):
        q=G/f's{os.getpid()}_{i}'
        if q.exists():
            os.replace(q,d/f'{i}.raw');图+=1
    现=re.findall(r'\[现译\].*',L);坏=re.findall(r'.*(?:\[RED\]|CRASH|\[崩\]|\[显卡\] 出错|没有转好|中止).*',L);格=[float(x) for x in re.findall(r'gpu_ms=([\d.]+)',L)]
    print('过　' if 码 is None and not 现 and not 坏 and 图==n==len(秒) else '不对',名字,','.join(队),f'图 {图}/{len(秒)}','没停过' if 码 is None else f'自己停了 {码}',f'现译 {len(现)}',*现[:4],*[x[:200] for x in 坏[:3]],*sorted(set(re.findall(r'BRAWL114 \S+ \d+ \d+ 对=[1-9]\d*',L)))[:1])
    return L
要=sys.argv[3].split(',') if len(sys.argv)>3 else 名;批=lambda k:[(要[i:i+k]+名)[:k] for i in range(0,len(要),k)];做=sys.argv[2]
仗=lambda 队:dict(SEA_DUEL='1',DUEL_DEMO='1',STEADY='1',SHIP_CODE=str(型[队[0]]),ENEMY_CODE=str(型[队[1]]),MATES=f'{型[队[2]]},{型[队[3]]}',ENEMY_MATES=f'{型[队[4]]},{型[队[5]]}',FAME34=','.join(map(座,队)),**{f'SAILORS{k}':'220' for k in('','_1','_2','_3')})
家=dict(zip(名,(57,94,55,50,65,43,0,43,80,22,61,42,42)))                 # 在哪座港买，和 走船.py 一样
def 出海(i,队):
    import walkwin,townwalk as T;d=O/f'海{i}';shutil.rmtree(d,ignore_errors=True);d.mkdir();步='go;gold 90000000;'+''.join(f'town {家[n]} 8000 6000;' for n in 队)+'keel 4 0;keel 4 1;keel 4 2;'+''.join(f'dock {家[n]};keel 2 {号[n]};' for n in 队)+'dock 50;crew 90;keel 3;go'
    g=T.Game(d,2,HP_TEST=步);sea=lambda:T.books((g.voyage/'voyage').read_text());图=0;错=''
    def 拍(k):
        nonlocal 图;f=d/'remote.txt';t=d/'r.tmp';n=f's{os.getpid()}_{k}';t.write_text(f'shot {n}\n');os.replace(t,f);q=HERE/'game/main/coasts/sailing'/n;end=time.time()+15
        while time.time()<end and (not q.exists() or f.exists()):time.sleep(.1)
        time.sleep(.4)
        if q.exists():os.replace(q,d/f'{k}.raw');图+=1
    try:
        T.arrive(g,50,0);w=T.Walk(g);w.until('street',ask='B',t=60);w.sail('Right','Right','Right','Down');g.wait('TOWN asleep',max(0,g.log().rfind('[出海] 离开')),60);time.sleep(.6);T.same(sea(),{x:T.ashore(g.log(),'出海')[x] for x in('gold','fatigue','ship')},f'海{i} 出海');time.sleep(4);拍(0);T.arrive(g,47,0);T.same(sea(),T.handed(g.log()),f'海{i} 进城');拍(1)
    except BaseException as e:错=repr(e)[:300]
    码=g.p.poll();L=g.log();认=re.findall(r'\[验\] 船 \d+ [^（]*（([^）]*)）.*?认作 (\d+)',L);g.close();现=re.findall(r'\[现译\].*',L);坏=re.findall(r'.*(?:\[RED\]|\[验\] RED|CRASH|\[崩\]|\[显卡\] 出错|没有转好).*',L);对=sorted(int(k) for _,k in 认 if int(k))==sorted(号[n] for n in 队)
    print('过　' if 码 is None and not 错 and not 现 and not 坏 and 对 and 图==2 else '不对',f'海{i}','买到',认,f'图 {图}/2','没停过' if 码 is None else f'自己停了 {码}',f'现译 {len(现)}',*现[:4],错,*[x[:200] for x in 坏[:3]])
if 做=='海':
    for i,q in enumerate(批(3)):出海(i,q)
elif 做 in('存','图','岸'):
    src=HERE/'src/main/qa/长跑/城里存.py'
    for i,q in enumerate(批(3) if 做=='存' else [[n] for n in 要]):
        o=O/f'{做}{i}';shutil.rmtree(o,ignore_errors=True);os.environ['HP_TEST']='go;gold 90000000;'+''.join(f'town {家[n]} 8000 6000;' for n in q)+'keel 4 0;keel 4 1;keel 4 2;'+''.join(f'dock {家[n]};keel 2 {号[n]};' for n in q)+'dock 50;crew 90;keel 3;go'
        sys.argv=[str(src),str(o),'存'];ns={'__file__':str(src),'__name__':'cun'};exec(compile(src.read_text(encoding='utf-8').split("if what=='杀进程':")[0],str(src),'exec'),ns);d=ns['d'];报=lambda L:[x.split('[验] ')[1] for x in L.split('\n') if re.search(r'\[验\] 船 \d',x)]
        g=ns['town']();g.wait('[验] 船',0,60);time.sleep(6);ns['T'].Walk(g).until('street',ask='B',t=40);time.sleep(3);A=g.log();g.p.kill();g.p.wait();g.out.close();(d/'log.txt').rename(d/'头一局.txt')
        os.environ['HP_TEST']='keel 9;keel 3;'+('cheat 3 1;' if 做=='岸' else '')+'go';g=ns['titled']();ns['resume'](g);g.wait('[验] 船',0,40);time.sleep(1);图=0;错=''
        def 拍(k,先):
            global 图;f=d/'remote.txt';t=d/'r.tmp';n=f's{os.getpid()}_{k}';t.write_text(先+f'shot {n}\n');os.replace(t,f);p_=HERE/'game/main/coasts/sailing'/n;end=time.time()+20
            while time.time()<end and (not p_.exists() or f.exists()):time.sleep(.1)
            time.sleep(.4)
            if p_.exists():os.replace(p_,d/f'{k}.raw');图+=1
        try:w=ns['T'].Walk(g);w.until('street',ask='B',t=40);w.sail('Right','Right','Right','Down');g.wait('TOWN asleep',max(0,g.log().rfind('[出海] 离开')),60);time.sleep(5);拍(0,'');拍(1,'key 77 .1\nwait 3\n');[拍(k,'click .917 .28\nwait .6\n' if k==2 else 'wait .3\n') for k in range(2,12)] if 做=='岸' else 拍(2,'key 77 .1\nwait 2\n')
        except BaseException as x_:错=repr(x_)[:200]
        B=g.log();码=g.p.poll();g.close();a,b=报(A),报(B);坏=re.findall(r'.*(?:\[RED\]|CRASH|\[崩\]).*',A+B);现=re.findall(r'\[现译\].*',A+B)
        对=[号[n] for n in q]==[int(re.search(r'认作 (\d+)',x)[1]) for x in a if int(re.search(r'认作 (\d+)',x)[1])]
        print('过　' if a==b and 对 and 图==(12 if 做=='岸' else 3) and not 错 and 码 is None and not 坏 and not 现 else '不对',f'存{i}',f'买了 {len(a)} 条，重开后一样 {sum(x==y for x,y in zip(a,b))} 条',f'图 {图}',错,'' if 码 is None else f'自己停了 {码}',f'现译 {len(现)}',*[x[:200] for x in 坏[:3]],*([] if a==b else [a,b]));print(*['   '+x[:170] for x in b],sep='\n')
elif 做=='战':
    for i,q in enumerate(批(6)):局(f'战{i}',q,(6,25,50),**仗(q))
elif 做=='接':
    for i,q in enumerate(批(2)):局(f'接{i}',[q[0],q[1],q[0],q[1],q[1],q[0]],(20,40),**仗([q[0],q[1],q[0],q[1],q[1],q[0]]),BOARD114='1',DUEL_TRACE='1')
else:
    for n in 要:局(做+n,[n],(5,9),SHIP_CODE=str(型[n]),ENEMY_CODE='15',MATES='',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1',NAVAL_SKIP='solo',SOLO_RAM='1',SOLO_ME='0',SOLO_FOE='39',SOLO_SEED='7',FAME34=座(n)+',0',**({'SOLO_ALL':'1','FULL_DECK':'1'} if 做=='混' else {}))
print('走完',flush=True)
