"""城里 M、U、L、Esc 四个键，出海后自己掌舵贴一回岸：keyswin.py 输出目录 [环境=值 …]。真从标题读档上街，真窗口真按键；每样开出来右键退回街上"""
import math,os,re,sys,time;from pathlib import Path;from PIL import ImageChops,ImageStat
os.environ.setdefault('NAV_LOG','1');只='岸' if 'ONLY=岸' in sys.argv else '';H=Path(__file__).resolve().parent;s=(H/'seizewin.py').read_text(encoding='utf-8');i=s.index("w.sail(");sys.argv=[sys.argv[0],sys.argv[1],'0',*sys.argv[2:]];exec(compile(s[:i],'seizewin.py','exec'));坏=0
def ok(what,good,got=''):global 坏;坏+=not good;print('过　' if good else '不对',what,'→',str(got)[:220],flush=True)
f=d/'remote.txt';q=d/'r.tmp'
def say(*L,t=.8):
    z=time.time()+20
    while f.exists() and time.time()<z:time.sleep(.05)
    q.write_text('\n'.join(L)+'\n');os.replace(q,f);time.sleep(t)
far=lambda a,b:sum(ImageStat.Stat(ImageChops.difference(a.resize((480,270)).convert('RGB'),b.resize((480,270)).convert('RGB'))).mean)/3
time.sleep(1.5);街=g.shot(O/'街上.png')
for 名,码,格 in () if 只=='岸' else (('M航线图',77,1),('U甲板',85,2),('L情报',76,3),('Esc功能',27,5)):
    for 退,句 in (('右键','right .5 .5'),('Esc','key 27 .08')):
        m=len(g.log());say(f'key {码} .08',t=2.2);a=g.shot(O/f'{名}-{退}-开.png');n=0
        while n<5:
            say(句,t=1.6);n+=1;b=g.shot(O/f'{名}-{退}-退.png')
            if far(街,b)<12:break
        ok(f'{名} 开得出、{退}退得回',f'[street] rack {格}' in g.log()[m:] and far(街,a)>12 and far(街,b)<12,f'开差 {far(街,a):.0f}，{退} {n} 下，退后差 {far(街,b):.0f}')
w.sail('Right','Right','Right','Down');g.wait('TOWN asleep',0,60);z=time.time()+12
while time.time()<z:g.tap('A',.5)
N=lambda:[tuple(map(float,x)) for x in re.findall(r'^NAV (\S+) (\S+) 朝 (\S+) 速 (\S+) 帆 \S+ 离岸 (\S+) 泊 \S+ 近 \S+ 锚地 (\S+) (\S+)',g.log(),re.M)]
堵=lambda:re.findall(r' 堵 (\d+) ',g.log())[-1:]
页=lambda:(re.findall(r'^NAV .* 页 (\d+) ',g.log(),re.M) or ['0'])[-1]!='0'
def 点话():                                                  # 出海后有人说话，船一直停着等
    for _ in range(40):
        if not 页():return
        g.tap('A',.6)
z=time.time()+8
while time.time()<z:点话();time.sleep(.5)
say('key 87 .08');n=N()
if n:
    c0=n[-1][2];say('key 65 1',t=2.5);左=1 if math.remainder(N()[-1][2]-c0,2*math.pi)>0 else -1;n=N()      # 先试一下 A 往哪边转
    x,y,c,_,_,rx,ry=n[-1];起=len(n);最近=9e9;t=time.time();k=0      # 船头打回城那一侧，一路开过去
    while time.time()-t<75 and g.p.poll() is None:
        点话()
        x,y,c,v,gap,rx,ry=N()[-1];最近=min(最近,gap);want=math.atan2(ry-y,rx-x)+.35;e=math.remainder(want-c,2*math.pi)
        if gap>12 and abs(e)>.15:say(f'key {65 if e*左>0 else 68} .25',t=.15)
        elif gap<=12 and k<3:runwin_.snap(g.p.pid,O/f'贴岸{k}.png');k+=1
        else:time.sleep(.3)
        if '[出海] 到港' in g.log()[-3000:]:break
    runwin_.snap(g.p.pid,O/'贴岸末.png');m=N();走=math.hypot(m[-1][0]-m[起-1][0],m[-1][1]-m[起-1][1]);a=len(m);say('key 65 1\nkey 65 1\nkey 65 1\nkey 65 1',t=9);b=N();ok('自己掌舵贴岸',g.p.poll() is None and 最近<30,f'离岸最近 {min(z[4] for z in b[起:]):.1f}，走了 {走:.0f}，末了还动 {math.hypot(b[-1][0]-m[-1][0],b[-1][1]-m[-1][1]):.0f}，堵 {堵()}')
else:ok('自己掌舵贴岸',False,'没有 NAV')
print('程序',g.p.poll(),re.findall(r'\[崩\].*|\[显卡\] 出错.*|.*\[RED\].*',g.log())[:3],'不对',坏,flush=True)
try:g.close()
except Exception:pass
print('走完',flush=True)
