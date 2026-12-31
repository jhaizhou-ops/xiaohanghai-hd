"""捏的船画不动的退路（内测 某位玩家）：craftlost.py 输出目录 [甲,乙,丙,丁,戊]。要有 csN/档/捏新（五条都捏了，停在海上）、fx74N/局/voyage（一条捏了，人在城里）。OWN_STOP=1：一画捏的船就装作掉线
甲：海上读档，当场停，盘上记一笔；开着同样的开关重开，该照底船画、说一声、走得动，图纸一个字节不变；打一仗也不停。乙：城里读档，街上说一声；进船厂摆的是底船，捏船台照进，先问一句，接着捏，改一笔，回船厂说存好了，出海不停
丙：台子上点再试一回，记号没了，出海画的是捏的船。丁：驱动号对不上，不作数。戊：停在捏船台上，下回台子不出"""
import hashlib,os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
from PIL import Image,ImageChops,ImageStat
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();走=(sys.argv[2] if len(sys.argv)>2 else '甲,乙,丙,丁,戊').split(',');记=H/'home/gpu-own';坏=0;g=d=None
def ok(w,good,got=''):global 坏;坏+=not good;print('过　' if good else '不对',w,'→',str(got)[:300],flush=True)
书=lambda v:{f.name:hashlib.md5(f.read_bytes()).hexdigest()[:8] for f in sorted((v/'save').glob('craft_*'))}
def 开(名,档=None,停='1'):
    global g,d;d=O/名;d.mkdir();shutil.copytree(档,d/'voyage',ignore=shutil.ignore_patterns('save.lock'))
    if 停:os.environ['OWN_STOP']=停
    else:os.environ.pop('OWN_STOP',0)
    g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',NAV_LOG='1',HOUR='11',HIT_LOG='1',STREAM_LOG='1');t=time.time()
    while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<300 and g.p.poll() is None:
        if '[存档] 载入' not in g.log():g.tap('A',.4)
        time.sleep(.5)
def say(w,s=.5):
    z=time.time()+12
    while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
    (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
def shot(n):
    p=O/f'{n}.png';runwin_.snap(g.p.pid,p);return Image.open(p).convert('RGB') if p.exists() else None
def 关():
    if g.p.poll() is None:g.p.kill();g.p.wait(60)
def hits():return [tuple(map(float,q.split(':'))) for q in re.findall(r'(\d+:-?\d+:-?[\d.]+:-?[\d.]+)',[l for l in g.log().splitlines() if l.startswith('HITS')][-1])]
def find(w,a):return next(((h[2],h[3]) for h in hits() if h[0]==w and h[1]==a),None)
def click(q,t=1.):assert q,'没这个钮';say(f'click {q[0]:.4f} {q[1]:.4f}',t+.2)
船=lambda:{int(q[0]):int(q[12])>>16 for q in (s.split() for s in re.findall(r'\[账\] \S+ ship ([\d -]+)',g.log())) if len(q)>12}
活=lambda:g.p.poll() is None
def 进船厂():
    for _ in range(3):g.tap('B',.8)
    say('key 50 .08',3)                                      # 街上按 2：造船厂
    z=time.time()+20
    while time.time()<z and not (any(l.startswith('HITS') for l in g.log().splitlines()[-400:]) and hits() and any(h[0]==0 for h in hits())):time.sleep(.5)
    time.sleep(3)
def 出海():
    n=g.log().count('TOWN asleep');z=time.time()+150
    while g.log().count('TOWN asleep')<=n and time.time()<z and 活():
        say('key 27 .08',.8);say('key 51 .08',1.2)
        for _ in range(8):
            if not 活() or g.log().count('TOWN asleep')>n:break
            g.tap('A',.7)
    time.sleep(8)
捏=H/'csN/档/捏新';城=H/'fx74N/局/voyage';原=记.read_bytes() if 记.exists() else None
try:
    if '甲' in 走:
        记.unlink(missing_ok=True);v0=书(捏);开('甲1',捏);z=time.time()+60
        while 活() and time.time()<z:time.sleep(.3)
        码=g.p.poll();ok('甲：海上一画捏的船就停',码 not in(None,0),(码,re.findall(r'\[捏船\] 停的.*|\[显卡\] 出错.*',g.log())[:2]));关();ok('甲：盘上记了一笔',记.exists(),记.read_text().strip() if 记.exists() else None);v1=书(d/'voyage')
        开('甲2',d/'voyage');time.sleep(5);a=shot('甲2海上');time.sleep(15);[(g.tap('A',.4),say('key 13 .08',.3)) for _ in range(3)];b=shot('甲2走着');ok('甲：重开，海上不停',活(),(g.p.poll(),re.findall(r'\[捏船\] 上回.*',g.log())[:1]));ok('甲：照底船画',船() and not any(船().values()),船());ok('甲：图纸一个字节没变',v0==v1==书(d/'voyage') or set(v0.values())<=set(书(d/'voyage').values()),(v0,书(d/'voyage')));关()
        q=sp.run([sys.executable,'-B',str(H/'craftfps.py'),sys.argv[1]+'/战','12','1'],capture_output=True,text=True,encoding='utf-8',errors='replace',env=dict(os.environ,OWN_STOP='1'),timeout=300).stdout;ok('甲：海战打得起来，不停',q.count('过　')==2,[l[:90] for l in q.splitlines()][:3])
    if ('乙' in 走 or '丙' in 走) and '甲' not in 走:                 # 自己造一笔：照这块卡这版驱动
        记.unlink(missing_ok=True);开('先停一回',捏);z=time.time()+90
        while 活() and time.time()<z:time.sleep(.3)
        关();print('     先停一回，记的是',记.read_text().strip() if 记.exists() else '没有',flush=True)
    if '乙' in 走:
        开('乙',城);w0=书(d/'voyage');time.sleep(3);shot('乙街上');ok('乙：街上说了一声','[捏船] 告诉玩家' in g.log(),re.findall(r'\[捏船\].*',g.log())[:3]);g.tap('A',1);进船厂();shot('乙船厂');m=g.log().count('HITS logbook_pinch');click(find(0,16),0);z=time.time()+60
        while g.log().count('HITS logbook_pinch')<=m and time.time()<z:time.sleep(.2)
        time.sleep(4);shot('乙台子问');ok('乙：台子照进，先问一句',活() and find(4,6) is not None,hits()[:4]);click(find(4,4),1.5);click(find(1,1),1.8);L=[h for h in hits() if h[0]==2];click(L[3][2:4],2);shot('乙接着捏');click(find(0,2),2);shot('乙回船厂');time.sleep(3);ok('乙：改过，图纸存了',书(d/'voyage')!=w0 or '换了样子' in g.log(),re.findall(r'\[捏船\] \d+ 号.*',g.log())[-1:])
        出海();shot('乙海上');ok('乙：出海不停，照底船',活() and not any(船().values()),(g.p.poll(),船()));关()
    if '丙' in 走:
        开('丙',城,None);time.sleep(3);g.tap('A',1);进船厂();m=g.log().count('HITS logbook_pinch');click(find(0,16),0);z=time.time()+60
        while g.log().count('HITS logbook_pinch')<=m and time.time()<z:time.sleep(.2)
        time.sleep(4);click(find(4,6),2);ok('丙：点再试一回，记号没了',not 记.exists(),re.findall(r'\[捏船\] 玩家.*',g.log()));click(find(0,2),6);shot('丙回船厂');出海();shot('丙海上');ok('丙：海上又是捏的船',活() and any(船().values()),船());关()
    if '丁' in 走:
        记.write_text('1234 2 0\n');开('丁',捏,None);time.sleep(6);shot('丁海上');ok('丁：驱动号对不上，照画捏的船',活() and any(船().values()) and '[捏船] 上回' not in g.log(),船());关();记.unlink(missing_ok=True)
    if '戊' in 走:
        记.unlink(missing_ok=True);开('戊1',城,'bench');time.sleep(3);进船厂();click(find(0,16),0);z=time.time()+60
        while 活() and time.time()<z:time.sleep(.3)
        ok('戊：停在台子上，记的是 1',not 活() and 记.exists() and 记.read_text().split()[1]=='1',(g.p.poll(),记.read_text().strip() if 记.exists() else None));关()
        开('戊2',城,'bench');time.sleep(3);g.tap('A',1);进船厂();shot('戊2船厂');ok('戊：下回台子不出，船厂照走',活() and find(0,16) is None,[h[:2] for h in hits()][:8]);关()
except BaseException as x:
    坏+=1;print('没走完',repr(x)[:300],flush=True)
    if g:活() and shot('坏');print([l[:140] for l in g.log().splitlines()][-4:],flush=True);关()
finally:
    记.unlink(missing_ok=True)
    if 原:记.write_bytes(原)
print('不对',坏);print('走完',flush=True)
