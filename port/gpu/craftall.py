"""捏船从头走：craftall.py 输出目录 [底船图纸，默认自己点着捏]。船厂 → 点台子 → 八步每步换一样 → 离开 → 正常退出 → 从标题读回来 → 出海拍、三档倍速 → 再进船厂看台上那条。每步拍图"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
from PIL import Image,ImageChops,ImageStat
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);d=O/'局';d.mkdir(parents=True);坏=0;n=0
def ok(w,good,got=''):global 坏;坏+=not good;print('过　' if good else '不对',w,'→',str(got)[:300],flush=True)
def shot(s):
    global n;n+=1;p=O/f'{n:02d}_{s}.png';runwin_.snap(g.p.pid,p);return Image.open(p).convert('RGB') if p.exists() else None
def 差(a,b):return round(sum(ImageStat.Stat(ImageChops.difference(a.resize((480,270)),b.resize((480,270)))).mean)/3,1) if a and b else -1
def hits():return [tuple(map(float,q.split(':'))) for q in re.findall(r'(\d+:-?\d+:[\d.]+:[\d.]+)',[l for l in g.log().splitlines() if l.startswith('HITS')][-1])]
def find(w,a):return next(((h[2],h[3]) for h in hits() if h[0]==w and h[1]==a),None)
def press(q,t=.8):assert q,'没这个钮';g.tap(f'T{q[0]:.4f}x{q[1]:.4f}',.2+t)
def say(w,t=.5):
    z=time.time()+12
    while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
    (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(t)
g=T.Game(d,4,ORIGIN='1',HP_TEST='go;gold 900000;town 1 8000 6000;dock 1;keel 8',HIT_LOG='1')
try:
    t=time.time();g.wait('照常进船厂',t=240);time.sleep(4);a=shot('船厂');b=time.time();press(find(0,16),0)
    while 'HITS logbook_pinch' not in g.log() and time.time()-b<60:time.sleep(.2)
    print('     点台子到捏船页',round(time.time()-b,1),'秒',flush=True);time.sleep(4);原=shot('捏船原样');ok('台子开了，不发黑',差(原,Image.new('RGB',原.size))>25,差(原,Image.new('RGB',原.size)));上=原
    for i in range(8):
        p=find(1,i);ok(f'有第 {i+1} 步',bool(p))
        if not p:continue
        press(p,1.6);L=[h for h in hits() if h[0]==2]
        if L:press(L[min(len(L)-1,[8,3,2,2,3,2,2,2][i])][2:4],1.6)
        x=shot(f'第{i+1}步');上=x
    说=re.findall(r'\[捏船\][^\n]*',g.log());ok('捏过，图纸换了几回',sum('换了样子' in x for x in 说)>0,说[-1:]);press(find(0,2),4);shot('回船厂');time.sleep(3)
    记=re.findall(r'\[捏船\] (\d+) 号船换了样子，图纸 (\d+) 字',g.log())[-1];print('     ',*re.findall(r'\[先译\] 捏船.*',g.log())[:2],'现编',len(re.findall(r'\[慢编\]',g.log())),flush=True);ok('头一局没红字',not re.findall(r'.*\[RED\].*|.*\[崩\].*',g.log()),re.findall(r'.*\[RED\].*|.*\[崩\].*',g.log())[:2])
    say('quit',0);
    try:码=g.p.wait(40)
    except Exception:码='没退';g.p.kill();g.p.wait()
    g.out.close();(d/'log.txt').rename(d/'头一局.txt');ok('关掉',码==0,码);f=[(p.name,re.findall(rb'^@(\d+) \d+ (\d+)$',p.read_bytes(),re.M)) for p in (d/'voyage/save').glob('craft_*')];ok('盘上有图纸，字数一样',any((记[0].encode(),记[1].encode()) in x for _,x in f),(记,f))
    (d/'ctl.txt').write_text('');env={k:v for k,v in os.environ.items() if k not in('TOWN_TEST','HP_TEST')}|dict(SILENT='1',DM_AUDIO_MUTE='1',SEA_VOYAGE=str(d/'voyage'),DM_CTL=str(d/'ctl.txt'),TITLE_FIRST='1',OPENING='0',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14.5',SHOT='3',SEA='1',ORIGIN='18',HIT_LOG='1',NAV_LOG='1')
    g.out=(d/'log.txt').open('w');g.p=runwin_.sp.Popen(['bin/world'],cwd=T.here,env=env,stdout=g.out,stderr=g.out);t=time.time()
    while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<240 and g.p.poll() is None:'[存档] 载入' in g.log() or g.tap('A',.6);time.sleep(.4)
    time.sleep(3);船={int(x[0]):int(x[12])>>16 for x in (s.split() for s in re.findall(r'\[账\] \S+ ship ([\d -]+)',g.log())) if len(x)>12};ok('重开读回来，那条船带着样子',bool(船.get(int(记[0]))),船);shot('重开')
    if '[账本] 上街' in g.log():
        w=T.Walk(g)
        for _ in range(3):
            if '[出海] 离开' in g.log():break
            try:w.sail('Right','Right','Right','Down','Left','Left')
            except Exception as e:print('     出港再试',repr(e)[:120],flush=True);g.tap('B',1);time.sleep(2)
    t=time.time()
    while 'TOWN asleep' not in g.log() and '[账本] 起来' not in g.log() and time.time()-t<60:time.sleep(.5)
    time.sleep(8);shot('海上');[ (say('key 82 .08',6),shot(f'海上{i}')) for i in (1,2)];ok('海上，程序活着',g.p.poll() is None,re.findall(r'.*\[RED\].*|.*\[崩\].*|.*出错.*',g.log())[:3])
except BaseException as e:
    坏+=1;print('没走完',repr(e)[:300],[l[:150] for l in g.log().splitlines()][-5:],flush=True)
    g.p.poll() is None and shot('坏')
finally:
    if g.p.poll() is None:g.p.kill();g.p.wait()
print('不对',坏);print('走完',flush=True)
