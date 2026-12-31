"""广场点快了出不出得来，Windows 版（main/qa/输入/广场.py 的“慢”和“快”，那支要塞 Mac 的库）：plazawin.py 慢|快 [港号，默认 7] [几轮]。
慢：点一家店，趁页还没出来按住另一家，过一秒多才松开，退出来，点“离开广场”。快：两家店和“离开广场”连着乱点，再退出来离开。每轮都要回得到街上"""
import os,random,re,shutil,sys,time;from pathlib import Path
from runwin_ import townwalk as T,HERE
from PIL import Image,ImageChops,ImageStat
how=sys.argv[1];port=int(sys.argv[2]) if len(sys.argv)>2 else 7;laps=int(sys.argv[3]) if len(sys.argv)>3 else 6;O=HERE/'广场'/how;shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True)
SHOP=((.19,.62),(.49,.62));LEAVE=(.07,.94);GATE=(900/1920,90/1080);R=random.Random(1)
def tell(l,t=.1):
    f=O/'remote.txt';end=time.time()+12
    while f.exists() and time.time()<end:time.sleep(.02)
    (O/'r.tmp').write_text(l+'\n');os.replace(O/'r.tmp',f);time.sleep(t)
def pic(n=''):
    q=HERE/f'game/main/coasts/sailing/PZ{os.getpid()}';q.unlink(missing_ok=True);tell(f'shot PZ{os.getpid()}',.3);end=time.time()+15
    while time.time()<end and not(q.exists() and q.stat().st_size>8):time.sleep(.1)
    time.sleep(.3);b=q.read_bytes();W,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');im=Image.frombytes('RGB',(W,h),b[8:],'raw','BGRX').resize((480,270));q.unlink();n and im.save(O/f'{n}.png');return im
far=lambda a,b:sum(ImageStat.Stat(ImageChops.difference(a,b)).mean)/3
def enter():
    for _ in range(4):
        tell('click %.3f %.3f'%GATE,1.8)
        for _ in range(8):
            if far(pic(),street)>25:return True
            g.tap('A',.6)
    return False
def gone(n):                                                # 看清在哪：街上就算走掉了；广场上点“离开广场”；别的页按返回。二十五秒没回到街上算卡住
    end=time.time()+25
    while time.time()<end:
        im=pic(n)
        if far(im,street)<20:return True
        tell('click %.3f %.3f'%LEAVE if far(im,plaza)<14 else 'key 27 0.06',1.2)
    return False
g=T.Game(O,2,ORIGIN=str(port),**({'PAINT_SLOW':'1000'} if how=='慢' else {'STALL':'30'} if how=='顿' else {}))
try:
    end=time.time()+200
    while f'[出海] 到港 {port}' not in g.log() and time.time()<end:g.tap('A',.3)
    while '[street] sign' not in g.log() and time.time()<end:g.tap('A',.4)
    time.sleep(2);[g.tap('B',1.6 if how=='慢' else .9) for _ in range(7)];time.sleep(2);street=pic('街上');at=len(g.log());ok=enter();time.sleep(1.5);plaza=pic('广场');print('进了广场',ok,flush=True);过=0
    if how=='顿':                                            # 头一回进、往后再进，原程序那条线最长停多久；4146 及以前没有“[顿]”，看不出
        for k in range(4):
            if k:enter();time.sleep(1.5)
            gone(f'第{k+1}轮');time.sleep(1.5)
        print('停过',re.findall(r'\[顿\] 停了 (\d+) 毫秒，(\S*)',g.log()[at:]),flush=True);raise SystemExit
    for k in range(laps):
        if how=='慢':a,b=SHOP if k%2 else SHOP[::-1];tell('click %.3f %.3f'%a,.5);tell('drag %.3f %.3f %.3f %.3f 1.1'%(*b,*b),3.2)
        else:
            for _ in range(R.randint(4,12)):tell('click %.3f %.3f'%R.choice((*SHOP,*SHOP,LEAVE)),R.choice((.03,.06,.1,.2,.35)))
            time.sleep(1.5)
        if not gone(f'第{k+1}轮'):print('不对',how,f'第 {k+1} 轮卡在广场，程序 {g.p.poll()}',flush=True);tell('threads',2);break
        过+=1;time.sleep(.8)
        if not enter():print('进不回广场，停在第',k+1,'轮',flush=True);break
    print('过　' if 过==laps else '不对',how,f'{过}/{laps} 轮走得掉，程序 {g.p.poll()}',*[l[:140] for l in g.log().splitlines() if '[RED]' in l and '欠料' not in l or '[崩]' in l][:3],flush=True)
except SystemExit:pass
except BaseException as e:print('没走完',how,repr(e)[:200],flush=True)
finally:g.p.poll() is None and (g.p.kill(),g.p.wait())
print('走完',flush=True)
