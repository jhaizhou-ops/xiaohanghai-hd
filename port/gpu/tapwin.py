"""点着城开过去，船到跟前自己进城，看那一刻闪不闪退：tapwin.py 输出目录 [剧情]。剧情：29 号港那条换成一到港就说话的，话要在进城以前露面、点得完。和 main/qa/长跑/近港入城.py 点城 同一条路，那支要塞 Mac 的库，搬不过来"""
import re,sys,time;import runwin_
from pathlib import Path
M=Path(__file__).resolve().parent/'src/main';d=Path(sys.argv[1]).resolve();sys.path.insert(0,str(M/'play/cheat/qa'));ARG=sys.argv[2:];sys.argv=[sys.argv[0],str(d)];import importlib;瞬移=importlib.import_module('瞬移');d.mkdir(parents=True,exist_ok=True)
听=[0]
def 点话(g):                                              # 头一回望见港、出港的指点：有话等人点就点掉，不然船一直停着
    n=g.log().count('[醒着]')
    if n>听[0]:听[0]=n;[g.tap('A',.3) for _ in range(2)]
if '剧情' in ARG:
    g=瞬移.Game('剧情',LEAP_GO='p29',LEAP_STAY='6000',LEAP_SAIL='1',kernel='gold 300000;crew 20;cheat 3 1;greets 29 1;go');t=time.time();on=lambda:g.p.poll() is None
    while 'DOCK ' not in g.log() and on() and time.time()-t<100:time.sleep(.1);点话(g)
    a=time.time()
    while '[街] 摆上来' not in g.log() and on() and time.time()-a<12:time.sleep(.05)
    b=time.time()-a;early='[街] 摆上来' in g.log() and '[出海] 到港 29' not in g.log();n=0
    while '[出海] 到港 29' not in g.log() and n<80 and on():g.tap('A',.5);n+=1
    time.sleep(6);码=g.p.poll();print('过　' if early and 0<n<80 and 码 is None and '[RED]' not in g.log() else '不对',f'到港剧情：靠上 {b:.1f} 秒，进城以前就露面 {early}，点了 {n} 下进城','没停' if 码 is None else f'停了 {码}',flush=True);码 is None and g.close();print('走完',flush=True);sys.exit()
for port in('18','50','0'):
    听[0]=0
    g=瞬移.Game('点城'+port,LEAP_GO='p'+port,LEAP_STAY='6000',LEAP_SAIL='1');t=time.time();ok=lambda:f'[出海] 到港 {port}' in g.log()
    while not ok() and g.p.poll() is None and time.time()-t<80:time.sleep(.3);点话(g)
    time.sleep(6);码=g.p.poll();L=g.log();print('过　' if ok() and 码 is None and 'LEAP taps city' in L else '不对',f'点着 {port} 号港开过去',f'到港 {ok()}，{time.time()-t:.0f} 秒',('没停' if 码 is None else f'停了 {码}'),*re.findall(r'LEAP taps.*',L)[:1],*re.findall(r'崩在.*',L)[:1],flush=True);码 is None and g.close()
print('走完',flush=True)
