"""单挑真打一场：手动照牌上点着打（SOLO_FOUGHT=9，会出假动作），另一场按 N 换自动打完。solowin.py 输出目录。照 main/qa/海战84/单挑真窗.py；键名、假动作、自动各拍一张，打到分胜负"""
import os,random,re,shutil,subprocess as sp,sys,time;from pathlib import Path
import runwin_
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);random.seed(5);坏=0;名='对峙 轮到我攻 他攻来 他举刀 打 斩杀 奥义 末了 完 假动作'.split()
E=dict(WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',SHIP_CODE='15',ENEMY_CODE='15',MATES='',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1',NAVAL_SKIP='solo',SOLO_RAM='1',RAM_MELEE='0',SOLO_ME='3',SOLO_FOE='33',DUEL_TRACE='1',STICK_LOG='1',QA_SEE='1',SOLO_FOUGHT='9',SILENT='1',DM_AUDIO_MUTE='1',HAND='2')
def ok(y,t):
    global 坏;坏+=not y;print('过　' if y else '不过',t,flush=True)
def 打(样,自动,种):
    d=O/样;(d/'v').mkdir(parents=True);e={k:v for k,v in os.environ.items() if k!='HP_TEST'};e.update(E,SOLO_SEED=str(种),GAME_HOME=(H/'home').as_posix(),REMOTE=str(d/'remote.txt'),SEA_VOYAGE=(d/'v').as_posix());p=sp.Popen([str(H/'骰子.exe')],cwd=H,env=e,stdout=(d/'log.txt').open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(d/'remote.txt'),p);L=lambda:(d/'log.txt').read_text(encoding='utf-8',errors='replace')
    def say(w,s=0):
        z=time.time()+8
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.01)
        (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
    t=time.time()
    while 'SOLO105 ready' not in L() and p.poll() is None and time.time()-t<120:time.sleep(.2)
    time.sleep(1.5);按=False;end=time.time()+200;at=0;last=None;见={}
    while time.time()<end and p.poll() is None:
        x=L();M=list(re.finditer(r'^DUEL (\S+) (\d+) 招 (\d+) 血 (-?\d+) (-?\d+) 刀 (\S+) (\S+) 头 (\S+) (\S+) 腰 (\S+) (\S+) 腿 (\S+) (\S+)',x,re.M))
        if len(M)>at:
            m=M[-1];at=len(M);mode=int(m[2])
            if 自动 and not 按 and mode in(1,3):按=True;runwin_.snap(p.pid,O/f'{样}-按之前.png');say('key 78 .08',.6);runwin_.snap(p.pid,O/f'{样}-自动.png')      # 打起来了才认这个键
            if not 自动 and not 按 and mode==5 and '轮到我攻' not in 见 and '他举刀' not in 见:按=True;say('key 78 .08',.3)      # 上一回换成了自动，游戏记着；先换回手动
            if mode!=last:见[名[mode]]=见.get(名[mode],0)+1
            if mode!=last and mode in(1,3,5,9) and 见[名[mode]]==1:not 自动 and runwin_.snap(p.pid,O/f'{样}-{名[mode]}.png')
            if not 自动:
                if mode==1:time.sleep(.3);b=random.choice([8,10,12]);say(f'click {m[b]} {m[b+1]}')
                elif mode==3:time.sleep(.35);say(f'click {m[6]} {m[7]}')
                elif mode==5:time.sleep(.4);say('click .5 .6')
            last=mode
        if re.search(r'^DUEL \S+ 8 招|\[单挑\] ',x,re.M):break
        time.sleep(.03)
    time.sleep(1);runwin_.snap(p.pid,O/f'{样}-收场.png');x=L();r=re.findall(r'\[单挑\] .*',x)[-1:];红=[l[:140] for l in x.splitlines() if re.search(r'\[RED\]|\[崩\]|三秒没做完',l)];ok(p.poll() is None and not 红 and bool(r or '完' in 见),f'{样} 打到分胜负 {r}，见过 {见}，红字 {红[:3]}');p.kill();p.wait();return 见
a=打('手动',0,3);b={}
for 种 in (5,9,21,33):
    if '假动作' in {**a,**b}:break
    b=打(f'手动{种}',0,种)
ok('假动作' in {**a,**b},'出过假动作');打('自动',1,7);print('不过',坏);print('走完')
