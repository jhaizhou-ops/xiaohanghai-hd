"""传闻关掉重开还在、吹牛骰开盅：heardwin.py 输出目录 传闻|骰子。传闻：听三条、存第 3 格、当场杀掉，重开从标题读那一格，旁边该还是三句，和听的时候一字不差。骰子：直接坐到哈瓦那那张桌，一路按，拍图"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];O.mkdir(exist_ok=True);what=sys.argv[2];src=H/'src/main/qa/长跑/城里存.py';o=O/f'局{int(time.time())}';坏=0
def ok(w,want,got,good=None):global 坏;good=want==got if good is None else good;坏+=not good;print('过　' if good else '不对',w,'｜期望',want,'→',str(got)[:300],flush=True)
os.environ['HP_TEST']={'传闻':'gold 90000;crew 20;whisper 30 40;whisper 60 41 1;whisper 100 42 2;rumors;save 2;go','骰子':'gold 900000;bet '+(sys.argv[3] if len(sys.argv)>3 else '0')+';go'}[what];sys.argv=[str(src),str(o),'存'];ns={'__file__':str(src),'__name__':'cun'};exec(compile(src.read_text(encoding='utf-8').split("if what=='杀进程':")[0],str(src),'exec'),ns);d=ns['d']
if what=='传闻':
    g=T.Game(d,2);z=time.time()+120
    while '存在第 3 格' not in g.log() and time.time()<z:g.tap('A',.5) if '[验]' in g.log() else time.sleep(.3)
    time.sleep(2);L=g.log();said=re.findall(r'\[验\] 原话 (\d+\.\d) (排\d+｜.*)',L);[print('    ',a,b[:90]) for a,b in said];g.p.kill();g.p.wait();g.out.close();(d/'log.txt').rename(d/'听.txt');ok('听了三条',3,len(said));w=d/'voyage/save';ok('第 3 格旁边有小账',True,(w/'heard_02').exists())
    for n in('save','save.work'):[p.unlink() for p in (d/'voyage'/n).glob('*') if re.search(r'^tc_|_5[01]$',p.name)]
    os.environ['HP_TEST']='rumors;go';g=ns['titled']();ns['resume'](g);time.sleep(6);L=g.log();ok('重开读回来：旁边记着几句',['3','3'],list((re.findall(r'\[传闻\] 第 (\d+) 格旁边记着 (\d+) 句',L) or [()])[-1]));again=re.findall(r'\[验\] 原话 (\d+\.\d) (排\d+｜.*)',L);ok('原话一字不差',True,again==said and len(said)==3)
else:
    g=T.Game(d,2);z=time.time()+90
    while not re.search(r'\[赌|\[casino|casino|\[骰',g.log()) and time.time()<z:time.sleep(.4)
    time.sleep(5)
    for i,k in enumerate(['','A','A','A','Right','A','A','A','A','A','A','A','A','A','A','A']):
        k and g.tap(k,2.2);g.shot(O/f'骰{i:02}.png')
        if g.p.poll() is not None:break
    x=g.log();print('\n'.join(l[:160] for l in x.split('\n') if re.search('赌|骰|casino|盅',l))[-1500:]);ok('没停','None',str(g.p.poll()))
print('程序',g.p.poll(),*re.findall(r'\[崩\].*|.*RED.*',g.log())[:3],'不对',坏)
try:g.p.kill();g.p.wait(60)
except Exception:pass
print('走完',flush=True)
