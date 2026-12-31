"""海上叠在海面上的那层画布（日志、对话、月报）：sheetwin.py 输出目录 [秒=75]。一局读海上的档，翻两页日志，再接着飞快地走到月底；一局停在岸边按探索，有人开口。谁说话、报什么就拍下来点过去。
新旧两份程序各走一遍，图并排看颜色和透明边"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];秒=float((sys.argv[2:]+[75])[0]);shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);坏=0
def ok(y,t):
    global 坏;坏+=not y;print('过　' if y else '不过',t,flush=True)
def 局(名,档,**e):
    d=O/名;d.mkdir();shutil.copytree(H/档,d/('voyage' if 档.startswith('csN') else 'voyage/save'),ignore=shutil.ignore_patterns('save.lock'))
    g=T.Game(d,2,QA_SEE='1',STREAM_LOG='1',NAV_LOG='1',ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',HOUR='11',TOWN_TEST='',HP_TEST='',**e)
    def say(w,s=.4):
        z=time.time()+12
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
        (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
    def 看(k,g=g):
        q=re.findall(rf'^NAV .*? {k} (\d+)',g.log()[-6000:],re.M);return int(q[-1]) if q else 0
    t=time.time()
    while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<120:'[存档] 载入' in g.log() or g.tap('A',.4);time.sleep(.5)
    time.sleep(3)
    for _ in range(12):
        if not 看('页'):break
        g.tap('A',.8)
    return g,say,看
位=lambda g:(re.findall(r'^VOY \d+ \S+ (\S+ \S+)',g.log()[-4000:],re.M) or [0])[-1]
def 听(g,看,名,秒,多=40):                                   # 有人开口船就停住：隔半秒船位没动就是
    t=time.time();n=0;at=lambda:位(g)
    while time.time()-t<秒 and n<多 and g.p.poll() is None:
        a=at();time.sleep(.6)
        if at()==a:time.sleep(.6);runwin_.snap(g.p.pid,O/f'{名}{n:02d}.png');n+=1;q=g.dir/'q.tmp';q.write_text('key 13 .08\n');os.replace(q,g.dir/'remote.txt');time.sleep(.9)
    return n
def 收(g,名):
    x=g.log();红=[l[:130] for l in x.splitlines() if re.search(r'\[RED\]|\[崩\]|三秒没做完|\[掉线\]',l)];ok(g.p.poll() is None and not 红,f'{名}：没停、没红字 {红[:3]}');g.p.kill();g.p.wait()
g,say,看=局('海','csN/档/捏旧',RATE='60',GEAR='2')
say('key 76 .08',3);ok(看('页')>0,f'海上翻开日志，页 {看("页")}');runwin_.snap(g.p.pid,O/'日志1.png');say('key 69 .08',2.5);runwin_.snap(g.p.pid,O/'日志2.png');say('key 27 .08',2);看('页') and say('key 27 .08',2);ok(not 看('页'),'日志合上')
看('停') and say('key 32 .08',1);t=time.time()
while time.time()-t<45:                                      # 一直走到顶着岸停下，那儿按得动“探索”
    a=位(g);time.sleep(.6)
    if time.time()-t>4 and 位(g)==a:break
say('key 75 .08',2.2);runwin_.snap(g.p.pid,O/'探索0.png')
for k in range(1,5):g.tap('A',1.2);runwin_.snap(g.p.pid,O/f'探索{k}.png')
收(g,'日志、探索')
d=O/'月';d.mkdir();g=T.Game(d,2,ORIGIN='11',DEST='50',RATE='60',GEAR='2',HOUR='10',MATES='14',NAV_LOG='1',STREAM_LOG='1',QA_SEE='1',TOWN_TEST='',HP_TEST='',OPENING='0',TITLE_FIRST='0',AT_ANCHOR='1');t=time.time()
while g.log().count('gpu_ms=')<60 and time.time()-t<90:time.sleep(.3)
g.tap('A',.3);n=听(g,看,'路上',秒);D=re.findall(r'日期 (\d+)',g.log());ok(n>0,f'自动航行一路有人开口，拍了 {n} 张，日期 {D[:1]}→{D[-1:]}（一天 48 格）');收(g,'路上')
g,say,看=局('月底','prep/月底/save',RATE='60',GEAR='2');看('停') and say('key 32 .08',1);n=听(g,看,'月报',30,9);ok(n>0,f'跨过月底，拍了 {n} 张');收(g,'月底')      # main/qa/月报/备档.py 造的：九十七座城都有份额、六支地方舰队，离月底一天半
print('不过',坏);print('走完')
