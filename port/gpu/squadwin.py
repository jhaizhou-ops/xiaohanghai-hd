"""船厂组建地方舰队（内测 某位玩家）：squadwin.py 输出目录。选“攻击城市”再点自己有份额的城，说得清为什么不行；取消第一回提醒，第二回靠港待命、放人走。真窗口，一步一张图"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);d=O/'局';d.mkdir();坏=0;k=0
def ok(y,t):
    global 坏;坏+=not y;print('过　' if y else '不过',t,flush=True)
g=T.Game(d,2,QA_SEE='1',STREAM_LOG='1',ORIGIN='50',HP_TEST='go;gold 9000000;fill 5;crew 60;staff;chief 20 21;own 50;own 7;spare 3;ship 12 7;ship 12 7;squads;keel 23 0;squads;go');t=time.time()
while '走进船厂' not in g.log() and time.time()-t<120 and g.p.poll() is None:time.sleep(1);time.time()-t>8 and '[验]' not in g.log() and g.tap('A',.1)
time.sleep(5);说=lambda:re.findall(r'\[舰队\] 说：(.*)',g.log())
def 按(*K):
    global k
    for x in K:g.tap(x,2.4);runwin_.snap(g.p.pid,O/f'{k:02d}-{x}.png');k+=1
runwin_.snap(g.p.pid,O/'船厂.png');按('Minus','A','A','A','A','X')      # 组建、挑船、挑人，到命令单
按('Down','Down','Down','A')                                             # 第四项：攻击城市
for _ in range(4):
    if any('自己的份额' in s for s in 说()):break
    按('A')
L=说();print('    ',L,flush=True);ok(any('有我们自己的份额，不能攻打' in s for s in L),'点了自己有份额的城，说清了为什么、改选哪项')
for _ in range(9):
    if any('靠港待命' in s and '没有下命令' in s for s in 说()):break
    按('B')
L=说()[len(L):];print('    ',L,flush=True);ok(any('再取消一回' in s for s in L),'取消头一回，提醒');ok(any('没有下命令' in s and '靠港待命' in s for s in L),'取消第二回，靠港待命')
按('A','B','B')
for _ in range(5):
    if '出了船厂' in g.log():break
    按('B')
x=g.log();print('    ',[l[-90:] for l in x.splitlines() if '[验] 地方舰队' in l][-3:]);ok('出了船厂' in x,'放人走出船厂');红=[l[:130] for l in x.splitlines() if re.search(r'\[RED\]|\[崩\]|三秒没做完|\[掉线\]',l)];ok(g.p.poll() is None and not 红,f'没停、没红字 {红[:3]}');g.p.kill();g.p.wait();print('不过',坏);print('走完')
