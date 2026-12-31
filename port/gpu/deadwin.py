"""驱动编某一条必崩、崩完别的也卡死：三回以内都得进得去。deadwin.py 输出目录 场面,… 场面：广场（原来的写法崩，等价的那份顶上） 全崩（两份都崩，替身或换核显） 海上 海战 单挑 群战，后头加 核 是连核显都在（崩的只有英伟达那块）
先开到标题：装作那一条编了就崩、崩过以后别的编着编着不回来；数重开了几回、几秒进标题、有没有弹框。再照记下来的进那个场面，看有没有再撞、画面出没出来"""
import os,re,shutil,subprocess as sp,sys,threading,time;from pathlib import Path;from PIL import Image
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];O.mkdir(exist_ok=True);A=H/'game/main/coasts/sailing'
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
SEA=dict(WORLD_TEST='1',TEST_STEER='1',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14.5',SHOT='3',SEA='1',ORIGIN='50',RATE='1',STREAM_LOG='1')
WAR=dict(WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',SHIP_CODE='15',ENEMY_CODE='15',MATES='14,8',ENEMY_MATES='14,8',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1');CLOSE=WAR|dict(MATES='',ENEMY_MATES='',NAVAL_SKIP='solo',SOLO_RAM='1',SOLO_ME='3',SOLO_FOE='33',SOLO_SEED='7')
場={'广场':(':praca!',None,'小航海时代'),'全崩':(':praca!,:pracaSafe!',None,'小航海时代'),'海上':('waterF!',SEA,'小航海时代'),'海战':('layerF!',WAR,'小航海时代'),'单挑':('seen86!',CLOSE|dict(RAM_MELEE='0'),'骰子'),'群战':('sceneF!',CLOSE|dict(RAM_MELEE='1'),'骰子')}
def pic(d,name):
    q=A/name;(d/'r.tmp').write_text(f'shot {name}\n');os.replace(d/'r.tmp',d/'remote.txt');end=time.time()+8
    while not q.exists() and time.time()<end:time.sleep(.05)
    time.sleep(.4)
    if not q.exists():return 0
    b=q.read_bytes();w,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');im=Image.frombytes('RGB',(w,h),b[8:],'raw','BGRX');im.thumbnail((960,540));im.save(O/(name+'.png'));q.unlink();s=im.resize((32,18)).convert('L').getextrema();return s[1]-s[0]
def ready(g,t=240):                                           # 新目录头一回开，着色器全得现编，拍不出图：等到拍得出来为止
    end=time.time()+t
    while 1:
        try:return g.shot()
        except TimeoutError:
            if time.time()>end:raise
def shut(g):
    try:g.close()
    except Exception:pass                                    # 停得慢，不算它的账
def one(which):
    名,核,_=which.partition('核');crash,scene,exe=場[名];d=O/which;shutil.rmtree(d,ignore_errors=True);d.mkdir();home=d/'家';home.mkdir();(d/'v').mkdir();bad=dict(PIPE_CRASH=crash,PIPE_STUCK='/',PIPE_CARD='NVIDIA',COLD=str(abs(hash(which))%9999+1))
    e={k:v for k,v in os.environ.items() if k!='GPU'};e.update(GAME_HOME=home.as_posix(),REMOTE=str(d/'remote.txt'),BRING='1',BOX='1',SILENT='1',OPENING='0',ORIGIN='50',TITLE_FIRST='1',SEA_VOYAGE=(d/'v').as_posix(),**bad);
    if not 核:e['GPU']='NVIDIA'
    t=time.time();p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=sp.DEVNULL,stderr=sp.DEVNULL);logs=lambda:[(q.parent.name,q.read_text(encoding='utf-8',errors='replace')) for q in sorted((home/'logs').glob('*/head.txt'))]
    while time.time()-t<480:
        L=logs()
        if L and ('[准备]' in L[-1][1] or '[弹框]' in L[-1][1]):break
        time.sleep(.5)
    用=time.time()-t;time.sleep(6);L=logs();x=L[-1][1] if L else '';进='[准备]' in x;框=any('[弹框]' in b for _,b in L);card=re.findall(r'^\[显卡\] (.*?)，驱动 ',x,re.M);崩=[len(re.findall('时自己崩了',b)) for _,b in L];w=pic(d,'DW_'+which+'_标题') if 进 else 0
    (d/'r.tmp').write_text('quit\n');os.replace(d/'r.tmp',d/'remote.txt');time.sleep(6);p.poll() is None and p.kill();time.sleep(1)      # 重开出来的不是 p：叫它自己退。按程序路径停会把隔壁那份也停了
    print('过　' if 进 and not 框 and len(L)<=3 and w>20 else '不对',which,f'第 {len(L)} 回进标题，共 {用:.0f} 秒',f'每回崩了 {崩}','弹了框' if 框 else '没弹框','用的',card[:1],f'画面明暗差 {w}',*re.findall(r'\[显卡\] (?:驱动编不了|没有替身).*',x)[:2],flush=True)
    if scene is None:                                       # 城里：走到街上、进广场
        s='';g=T.Game(d,2,ORIGIN='50',STREAM_LOG='1',GAME_HOME=home.as_posix(),**bad,**({} if 核 else {'GPU':'NVIDIA'}));at=lambda x,y:f'T{x/1920:.4f}x{y/1080:.4f}'
        try:
            ready(g);T.arrive(g,50,0);time.sleep(3);g.shot(O/f'DW_{which}_街上.png');end=time.time()+60
            while '[square] P' not in g.log() and time.time()<end:g.tap(at(900,90),4)
            time.sleep(4);g.shot(O/f'DW_{which}_广场.png');s='进了广场' if '[square] P' in g.log() else '没进广场'
        except BaseException as ex:s='没走完 '+repr(ex)[:80]
        码=g.p.poll();x=g.log();shut(g);ok='进了' in s
    else:
        f=d/'场.txt';e2={k:v for k,v in e.items() if k not in('BRING','BOX','TITLE_FIRST','OPENING')};e2.update(scene);q=sp.Popen([str(H/(exe+'.exe'))],cwd=H,env={k:v for k,v in e2.items() if v!=''},stdout=f.open('wb'),stderr=sp.STDOUT);X=lambda:f.read_text(encoding='utf-8',errors='replace');t=time.time();mark='SOLO105 ready' if 名=='单挑' else r'GPU_BUDGET tick=\d{3}'
        while not re.search(mark,X()) and q.poll() is None and time.time()-t<120:time.sleep(.3)
        time.sleep(8);w=pic(d,'DW_'+which+'_场');码=q.poll();q.kill();q.wait();x=X();ok=bool(re.search(mark,x)) and w>20;s=f'到了，画面明暗差 {w}' if ok else f'没到，明暗差 {w}'
    print('过　' if ok and 码 is None and '时自己崩了' not in x else '不对',which,'进场面：',s,'程序',码,'又撞了' if '时自己崩了' in x else '没再撞',flush=True)
W=[threading.Thread(target=one,args=(w,)) for w in sys.argv[2].split(',')]
for w in W:w.start();time.sleep(2)
[w.join() for w in W];print('走完',flush=True)
