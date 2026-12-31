"""港口跟前打一仗，手不碰舵不自己转；停船钮、图解照新船型线要看的三样拍下来：shorewin.py 输出目录 摆好的局的夹子。局由 qa/岸/港口掉头.mm 造（港号-0 打船、-1 打炮台）。真窗口，头 14 秒不碰，往后按着 A 九秒（遥控一回最多按一秒，九回接着按），该转得动"""
import math,os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
import runwin_
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();坏=0
def ok(w,g,got=''):global 坏;坏+=not g;print('过　' if g else '不对',w,'→',str(got)[:260],flush=True)
局=sorted((H/sys.argv[2]).glob('*.m'))
for n,m in enumerate(局):
    d=O/m.stem;(d/'v').mkdir(parents=True);f=d/'log.txt';rem=d/'remote.txt';e=dict(os.environ,GAME_HOME=(H/'home').as_posix(),REMOTE=str(rem),SEA_VOYAGE=(d/'v').as_posix(),SILENT='1',DM_AUDIO_MUTE='1',SEA_DUEL='1',STEADY='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',SHOT='3',SEA='1',SHIP_CODE='15',WORLD_TEST='1',TRIM='0',VIEW_FREE='999',MEET97=m.as_posix(),ORIGIN=m.stem.split('-')[0],MOOR_LOG='1',DUEL_TRACE='1',HAND='2')
    p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(rem),p);L=lambda:f.read_text(encoding='utf-8',errors='replace');S=lambda:[(float(a),float(b),float(c)) for a,b,c in re.findall(r'^MOOR112 (\S+) 0 .*? lie=(\S+?),\S+ beach=(\S+)',L(),re.M)]
    def say(w,t=.8):
        z=time.time()+10
        while rem.exists() and time.time()<z:time.sleep(.03)
        q=d/'r.tmp';q.write_text(w+'\n',encoding='utf-8');os.replace(q,rem);time.sleep(t)
    pic=lambda x:runwin_.snap(p.pid,O/f'{m.stem}{x}.png');z=time.time()+90
    while time.time()<z and p.poll() is None and 'GPU_BUDGET' not in L():time.sleep(.2)
    time.sleep(3)
    for _ in range(8):                                       # 停在“开战”前，等人按
        if S():break
        say('key 13 .08',1.5)
    while time.time()<z and p.poll() is None and not(S() and S()[-1][0]>5):time.sleep(.2)
    pic('1打着')
    while time.time()<z+40 and p.poll() is None and not(S() and S()[-1][0]>=14):time.sleep(.1)
    s=S();a=[x for x in s if x[0]<14];turn=max((abs(math.remainder(x[1]-a[0][1],2*math.pi))*57.3 for x in a),default=999);ok(f'{m.stem}：头 14 秒没碰舵，转过几度',len(a)>60 and turn<20,(round(turn,1),f'{len(a)} 拍',f'最近离岸 {min(x[2] for x in a):.0f}' if a else ''))
    over=lambda:bool(re.search(r'^END ',L(),re.M))
    if not over():
        t0=S()[-1];say('\n'.join(['key 65 1']*9),9.8);t1=S()[-1];动=abs(math.remainder(t1[1]-t0[1],2*math.pi))*57.3;ok(f'{m.stem}：按住 A 九秒，转得动',动>30 or max(abs(math.remainder(x[1]-t0[1],2*math.pi))*57.3 for x in S() if x[0]>=t0[0])>30 or over(),(round(动,1),'最多',round(max(abs(math.remainder(x[1]-t0[1],2*math.pi))*57.3 for x in S() if x[0]>=t0[0]),1)))
    if n==0 and not over():
        say('click .052 .519',.15);[pic(f'2刚点{k}') for k in range(3)];time.sleep(1.5);pic('2点了锚');time.sleep(3);pic('2停住');say('click .052 .519',2);pic('3再点');say('key 90 .08',2.5);pic('3按Z');say('key 90 .08',1);say('key 27 .08',1.2);pic('4设置');say('key 53 .08',1.5);pic('5图解');say('key 27 .08',1)
    x=L();ok(f'{m.stem}：程序没停',p.poll() is None,re.findall(r'\[崩\].*',x)[:1]);p.kill();p.wait(200)
print('走了',len(局),'局，不对',坏);print('走完',flush=True)
