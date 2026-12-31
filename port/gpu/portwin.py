"""Windows 上从海上开进一座港，一路拍，黑的当场报（内测 某位玩家）：portwin.py 输出目录 存档夹 [环境=值 …]。存档是船停在那座港外头的一份副本（Mac 上 qa/修这批/开进剧情港.py 摆的）。用自己的一份程序和家，不碰那台机器上玩家的存档"""
import os,shutil,subprocess as sp,sys,time;from pathlib import Path;from PIL import Image
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();A=H/'game/main/coasts/sailing'
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
home=O/'jia';home.mkdir();v=O/'voyage';v.mkdir();shutil.copytree(H/sys.argv[2],v/'save',ignore=shutil.ignore_patterns('save.lock'));(O/'ctl.txt').write_text('')
[shutil.copy(p,home) for p in(H.parent/'game/home').glob('pipes-*.bin')]
E={**os.environ,'SILENT':'1','DM_AUDIO_MUTE':'1','SEA_VOYAGE':v.as_posix(),'DM_CTL':(O/'ctl.txt').as_posix(),'REMOTE':str(O/'r.txt'),'GAME_HOME':home.as_posix(),'TITLE_FIRST':'1','OPENING':'0','ORIGIN':'50',**dict(x.split('=',1) for x in sys.argv[3:])}
f=(O/'log.txt').open('wb');p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=E,stdout=f,stderr=sp.STDOUT);log=lambda:(O/'log.txt').read_text(encoding='utf-8',errors='replace')
def say(w):
    q=O/'q';q.write_text(w+'\n')
    for _ in range(80):
        try:
            if not (O/'r.txt').exists():os.replace(q,O/'r.txt');return
        except OSError:pass
        time.sleep(.05)
def tap(k,t):
    with (O/'ctl.txt').open('a') as c:c.write(k+'\n')
    time.sleep(t)
图=[]
def 拍(n):
    m=f'pw{os.getpid()}_{n}';say(f'shot {m}');q=A/m;z=time.time()+10
    while time.time()<z and not q.exists():time.sleep(.05)
    time.sleep(.25)
    if q.exists():
        b=q.read_bytes();w,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');im=Image.frombytes('RGB',(w,h),b[8:],'raw','BGRX');q.unlink();im.resize((960,540)).save(O/f'{n}.jpg');s=im.resize((96,54)).convert('L');d=list(s.tobytes());图.append((n,round(sum(d)/len(d)),round(100*sum(x<14 for x in d)/len(d))))
try:
    z=time.time()+150
    while time.time()<z and '[账本] 起来' not in log() and '[账本] 上街' not in log() and p.poll() is None:
        if '[存档] 载入' not in log():tap('A',.8)
        else:time.sleep(.8)
    n0=max(0,log().rfind('[账本]'));z=time.time()+25;say('key 72 .1')      # 头一回的操作图解用 H 合上，接着连按回车入港；水手有话就用 A 按掉
    while time.time()<z and '到港' not in log()[n0:] and p.poll() is None:say('key 13 .1');tap('A',.35)
    拍('00')
    for i in range(1,int(E.get('MANY','60'))):
        L=log()[n0:]
        if p.poll() is not None:break
        tap('A',.5)
        拍(f'{i:02d}')
    print('黑的',[x for x in 图 if x[2]>60] or '没有');print(图);print('\n'.join(l[:190] for l in log()[n0:].split('\n') if any(k in l for k in('到港','进 9','RED','CRASH','[崩','[街','缺','[箱子','没转好','上岸','出错','error')))[:3500])
finally:say('quit');time.sleep(4);p.poll() is None and p.kill()
w=Image.new('RGB',(1920,(len(图)+5)//6*180));[w.paste(Image.open(O/f'{n}.jpg').resize((320,180)),(i%6*320,i//6*180)) for i,(n,_,_) in enumerate(图)];w.save(O/'all.jpg');print('走完',flush=True)
