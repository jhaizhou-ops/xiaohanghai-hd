"""黑屏自查：darkwin.py 输出目录 情形,…。平常：两个数对得上，不动手；屏黑：装作画好了屏上不显示，该改成自己贴、重开、进得了标题，下回直接自己贴；画黑：装作画出来就是黑的，该换另一块显卡；送不出：窗口表面怎么都造不出来，也该改成自己贴，不弹框；贴：一上来就自己贴，看画面对不对、一秒几张。照：把窗口顶到最前，真照屏，两块显卡、显卡上屏和自己贴各一回，后半段切全屏，两个亮度该差不多"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path;from PIL import Image
H=Path(__file__).resolve().parent;O=H/sys.argv[1];O.mkdir(exist_ok=True);A=H/'game/main/coasts/sailing'
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
E0={'平常':{},'屏黑':dict(SCREEN_BLACK='1'),'画黑':dict(FRAME_BLACK='1'),'贴':dict(SOFT_SCREEN='1'),'送不出':dict(SURF_BAD='99999',GPU_SKIP='NVIDIA')}
def one(名):
    d=O/名;shutil.rmtree(d,ignore_errors=True);d.mkdir();home=d/'家';home.mkdir();[shutil.copy(p,home) for p in(H/'home').glob('pipes-*.bin')];(home/'v').mkdir()
    e={**os.environ,'GAME_HOME':home.as_posix(),'REMOTE':str(d/'r.txt'),'BRING':'1','BOX':'1','SILENT':'1','OPENING':'0','ORIGIN':'50','TITLE_FIRST':'1','SEA_VOYAGE':(home/'v').as_posix(),'GLANCE_ANY':os.environ.get('GLANCE_ANY',''),**E0[名]};e={k:v for k,v in e.items() if v!=''}
    L=lambda:[p.read_text(encoding='utf-8',errors='replace') for p in sorted((home/'logs').glob('*/head.txt'))]
    def go(w):sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=sp.DEVNULL,stderr=sp.DEVNULL);time.sleep(w)
    def quit_():(d/'q').write_text('quit\n');os.replace(d/'q',d/'r.txt');time.sleep(5)
    go({'平常':26,'屏黑':32,'画黑':60,'贴':22,'送不出':40}[名]);n=f'dk{os.getpid()}';(d/'q').write_text(f'shot {n}\n');os.replace(d/'q',d/'r.txt');time.sleep(3);q=A/n;w=0
    if q.exists():b=q.read_bytes();W,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');im=Image.frombytes('RGB',(W,h),b[8:],'raw','BGRX');im.save(O/f'{名}.png');q.unlink();s=im.resize((32,18)).convert('L').getextrema();w=s[1]-s[0]
    X=L();quit_();再=''
    if 名=='屏黑':go(14);Y=L();再='下回直接自己贴' if len(Y)==len(X)+1 and '这回自己贴' in Y[-1] else '下回没记住';quit_()
    看=[re.findall(r'\[自看\].*',x) for x in X];贴='不经显卡上屏' in X[-1] if X else False;卡=re.findall(r'^\[显卡\] (.*?)，驱动 ',X[-1],re.M)[:1] if X else ''
    ok={'平常':len(X)==1 and ('看得见' in X[0] or '窗口不在最前头' in X[0]),'屏黑':len(X)==2 and 贴 and 再=='下回直接自己贴','画黑':len(X)==2 and '换另一块' in X[0],'贴':len(X)==1 and 贴,'送不出':len(X)==2 and 贴 and '改成自己贴' in X[0] and not any('[弹框]' in x for x in X)}[名] and w>20
    print('过　' if ok else '不对',名,f'开了 {len(X)} 回','自己贴' if 贴 else '显卡上屏',再,'最后用',卡,f'画面明暗差 {w}',flush=True);[print('   ',i+1,l[:190]) for i,k in enumerate(看) for l in(k[:5]+k[-1:] if len(k)>6 else k)]
def look(名,e0):
    d=O/名;shutil.rmtree(d,ignore_errors=True);d.mkdir();home=d/'家';home.mkdir();[shutil.copy(p,home) for p in(H/'home').glob('pipes-*.bin')];(home/'v').mkdir();e={**os.environ,'GAME_HOME':home.as_posix(),'REMOTE':str(d/'r.txt'),'BRING':'1','BOX':'1','SILENT':'1','OPENING':'0','ORIGIN':'50','TITLE_FIRST':'1','SEA_VOYAGE':(home/'v').as_posix(),'GLANCE_ANY':'1','GLANCE_ALL':'1',**e0};e={k:v for k,v in e.items() if v!=''}
    sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=sp.DEVNULL,stderr=sp.DEVNULL);L=lambda:''.join(p.read_text(encoding='utf-8',errors='replace') for p in (home/'logs').glob('*/head.txt'));t=time.time()
    def say(w):(d/'q').write_text(w+'\n');os.replace(d/'q',d/'r.txt')
    while '[自看]' not in L() and time.time()-t<150:time.sleep(.2)
    time.sleep(1);say('top 1');time.sleep(12);a=len(L());say('key 122 .1');time.sleep(14);b=len(L());say('key 122 .1');time.sleep(2);say('top 0');time.sleep(1);say('quit');time.sleep(5);x=L();rx=r'第 (\d+) 秒，交了 (\d+) 张：画的亮度 (\d+)（最亮 \d+），屏上 (-?\d+)（'
    for 段,y in(('窗口',x[:a]),('全屏',x[a:b])):
        m=[tuple(map(int,q)) for q in re.findall(rx,y)][3:];差=[abs(q[2]-q[3]) for q in m if q[3]>=0];fps=(m[-1][1]-m[0][1])/max(1,m[-1][0]-m[0][0]) if len(m)>1 else 0
        print('过　' if 差 and sorted(差)[len(差)//2]<=12 else '不对',名,段,f'量了 {len(差)} 回，画的和屏上差：中位 {sorted(差)[len(差)//2] if 差 else None}，最多 {max(差,default=None)}',f'每秒 {fps:.0f} 张',re.findall(r'\[上屏\].*?(\d+x\d+)',y)[-1:],flush=True)
for n in sys.argv[2].split(','):
    if n!='照':one(n);continue
    for g in('NVIDIA','Intel'):look('照'+g,dict(GPU=g));look('照贴'+g,dict(GPU=g,SOFT_SCREEN='1'))
print('走完',flush=True)
