"""布阵签记住上一仗、打着仗进甲板换人：orderwin.py 输出目录 存档夹。真从标题读进去、追上一支船队。头一仗：给第一条僚舰改成散开打、先打最弱的，进甲板按编制排人，暂停再进一回撤下一位；驶出战场。第二仗：第一条的签该还是那样。关掉重开、读自动存档，再打一仗，还该记着"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();d=O/'局';(d/'voyage').mkdir(parents=True);shutil.copytree(H/sys.argv[2],d/'voyage/save');坏=0
def ok(what,want,got,good=None):global 坏;good=want==got if good is None else good;坏+=not good;print('过　' if good else '不对',what,'｜期望',want,'→',got,flush=True)
def start():
    for x in('ctl.txt','sea.txt'):(d/x).write_text('')
    g=T.Game.__new__(T.Game);g.dir=d;g.voyage=d/'voyage';g.out=(d/'log.txt').open('w');env=dict({k:v for k,v in os.environ.items() if k not in('TOWN_TEST','HP_TEST')},SILENT='1',DM_AUDIO_MUTE='1',SEA_VOYAGE=str(g.voyage),DM_CTL=str(d/'ctl.txt'),TITLE_FIRST='1',OPENING='0',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14.5',SHOT='3',SEA='1',ORIGIN='18',QA_MONITOR='1',STREAM_LOG='1',NAV_LOG='1',DUEL_TRACE='1',RATE='1')
    g.p=sp.Popen(['bin/world'],cwd=T.here,env=env,stdout=g.out,stderr=g.out);T.atexit.register(lambda p=g.p:p.poll() is None and p.kill());return g
f=d/'remote.txt';q=d/'r.tmp'
def say(w,t=.6):
    z=time.time()+20
    while f.exists() and time.time()<z:time.sleep(.05)
    q.write_text(w+'\n',encoding='utf-8');os.replace(q,f);time.sleep(t)
VK=dict(J=74,U=85,X=88,P=80,回=13,右=39,下=40,左=37,上=38);key=lambda k,t=.8:say(f'key {VK[k]} .08',t);shot=lambda n:runwin_.snap(g.p.pid,O/f'{n}.png')
def until(rx,t,act=None,every=1.2,mark=0):
    end=time.time()+t
    while time.time()<end:
        m=re.search(rx,g.log()[mark:],re.M)
        if m:return m
        assert g.p.poll() is None,'程序停了 '+g.log()[-400:]
        act and act();time.sleep(every)
def fight(keys,deck=False,name=''):
    mark=len(g.log())
    def chase():
        n=re.findall(r'^NAV .* 敌 (\d+) 追 (\d)',g.log(),re.M)
        if n and n[-1][0]!='0' and n[-1][1]=='0':key('J',1.2)
        g.tap('A',.25)
        if ' 页 2 ' in g.log()[-900:]:key('回',.3)
    if not until(r'^ORDER111 布阵 第 1 条',230,chase,2,mark):shot(name+'没碰上');raise RuntimeError('没碰上船队')
    time.sleep(4);show=dict(re.findall(r'^ORDER111 布阵 第 (\d) 条 (\S+)',g.log()[mark:],re.M));[key(k) for k in keys];shot(name+'布阵')
    out={}
    if deck:
        for 名,按 in(('布阵时',['Minus','Down','A']),('暂停时',['Y'])):
            if 名=='暂停时':key('回',3);key('P',1.5)
            m=len(g.log());key('U',3);[g.tap(k,.9) for k in 按];shot(name+名+'甲板');got=until(r'战中开过甲板',25,lambda:g.tap('B',.4),1,m) is not None;time.sleep(2);out[名]=(got,{int(b) for _,_,b in re.findall(r'^POST118 \S+ 舱 (-?\d+) 摊 (-?\d+) 人 (\d+)',g.log()[m:],re.M)});shot(name+名+'回来')
        key('P',1)
    else:key('回',2)
    m=len(g.log());until(r'^ORDER111 收场',150,None,1,mark);end={a[0]:a[1] for a in re.findall(r'^ORDER111 收场 第 (\d) 条 签 (\S+) ',g.log()[mark:],re.M)}
    until(r'WATCH \d+ \d+ \d+ 2 ',60,lambda:(key('回',.3),g.tap('A',.2)),1.2,mark);time.sleep(6);return show,end,out
try:
    g=start();until(r'\[账本\] (起来|上街)',90,lambda:'[存档] 载入' in g.log() or g.tap('A',.3));time.sleep(3);[g.tap('A',.35) for _ in range(12)]
    a,e,D=fight(['右','下','X','X'],True,'一');ok('头一仗布阵，都是老样子',{'-1/2'},set(a.values()));ok('第一条改成散开打、先打最弱的','0/1',e.get('1'));ok('别的没动','-1/2',e.get('2'))
    ok('布阵时进得了甲板、关得掉','在岗不止一位',D['布阵时'],D['布阵时'][0] and len(D['布阵时'][1])>1);ok('打着暂停再进一回，撤下一位',len(D['布阵时'][1])-1,len(D['暂停时'][1]))
    a,e,_=fight([],name='二');ok('第二仗，第一条默认就是','0/1',a.get('1'));ok('第二条照旧','-1/2',a.get('2'));time.sleep(3);g.close()
    g=start();until(r'\[账本\] (起来|上街)',90,lambda:'[存档] 载入' in g.log() or g.tap('A',.3));time.sleep(3);[g.tap('A',.35) for _ in range(12)];a,e,_=fight([],name='三');ok('关掉重开，再打一仗，还记着','0/1',a.get('1'))
except BaseException as x:坏+=1;print('没走完',repr(x)[:300],flush=True)
print('程序',g.p.poll(),*re.findall(r'\[崩\].*',g.log())[:1],'不对',坏)
try:g.close()
except Exception:pass
print('走完',flush=True)
