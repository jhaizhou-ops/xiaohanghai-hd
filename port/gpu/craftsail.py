"""改过样子的船出海：craftsail.py 输出目录 航程夹。从标题读最近那份档，出港，拍海上，三档倍速各走一会儿"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);d=O/'局';d.mkdir(parents=True);shutil.copytree(H/sys.argv[2],d/'voyage',ignore=shutil.ignore_patterns('save.lock'))
g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',NAV_LOG='1',HOUR='11');t=time.time()
def say(w,s=.5):
    z=time.time()+12
    while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
    (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
def shot(n):runwin_.snap(g.p.pid,O/f'{n}.png')
try:
    while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<330 and g.p.poll() is None:'[存档] 载入' in g.log() or g.tap('A',.4);time.sleep(.6)
    time.sleep(4);shot('0读进来');上街='[账本] 上街' in g.log();n=g.log().count('TOWN asleep');z=time.time()+240
    while 上街 and g.log().count('TOWN asleep')<=n and time.time()<z:
        say('key 27 .08',.8);say('key 51 .08',1.2)
        for _ in range(8):
            g.tap('A',.7)
            if g.log().count('TOWN asleep')>n:break
    time.sleep(8)
    for k in range(3):
        [g.tap('A',.6) for _ in range(5)];say('key 13 .08',1);shot(f'{k+1}海上');say('click .70 .055',7)
    x=g.log();船={int(q[0]):int(q[12])>>16 for q in (s.split() for s in re.findall(r'\[账\] \S+ ship ([\d -]+)',x)) if len(q)>12};红=re.findall(r'.*\[RED\].*|.*\[崩\].*|.*出错.*',x)
    print('过　' if g.p.poll() is None and any(船.values()) and not 红 and (not 上街 or x.count('TOWN asleep')>n) else '不对','读进来在','城里' if 上街 else '海上','带样子的船',船,红[:2],*re.findall(r'\[先译\] 捏船.*',x)[:1],flush=True)
except BaseException as e:print('没走完',repr(e)[:300],flush=True);shot('坏')
g.p.poll() is None and (g.p.kill(),g.p.wait());print('走完',flush=True)
