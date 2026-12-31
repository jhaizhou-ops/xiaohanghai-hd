"""城里点“还没办完的事”那张小签，出海按 B 再翻一回；海上设置页里“少晃”开一回关一回：duewin.py 输出目录。真窗口，照 main/qa/修这批/手上的事.py、qa/航行/少晃页.py 的样子"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);坏=0
def ok(y,t):
    global 坏;坏+=not y;print('过　' if y else '不过',t,flush=True)
def 局(名,**e):
    d=O/名;d.mkdir();名=='海' and shutil.copytree(H/'csN/档/捏旧',d/'voyage',ignore=shutil.ignore_patterns('save.lock'));g=T.Game(d,2,QA_SEE='1',RISEN_WHY='1',STREAM_LOG='1',NAV_LOG='1',**e)
    def say(w,s=.4):
        z=time.time()+12
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
        (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
    return g,say
红=lambda x:[l[:130] for l in x.splitlines() if re.search(r'\[RED\]|\[崩\]|CRASH|三秒没做完|\[掉线\]',l)]
g,say=局('城',ORIGIN='50',HP_TEST='job 2 4 3 22 9;wonder 5 1;wish 3 1;go')
for k in range(70):
    if re.search(r'\[签\] 街上：手上 \d+，空着 1，底条 1',g.log()):break
    time.sleep(1.5);k>5 and g.tap('B',.1)      # 只按 B：按 A 会自己走进广场
time.sleep(3);L=re.findall(r'\[签\] 城里挂出来 (\S+) (\S+?)：',g.log());ok(L,f'城里挂出小签 {L[-1:]}')
if L:
    n=len(g.log());say(f'click {L[-1][0]} {L[-1][1]}',3);runwin_.snap(g.p.pid,O/'城里翻开.png');q=re.findall(r'还没办完\] 共.*',g.log()[n:]);ok(q,f'城里点签翻开 {q[:1]}');g.tap('B',.15);time.sleep(2)
runwin_.snap(g.p.pid,O/'城里.png');ok(g.p.poll() is None and not 红(g.log()),f'城里没停、没红字 {红(g.log())[:3]}');g.p.kill();g.p.wait()
g,say=局('海',ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='0',HOUR='11',TOWN_TEST='',HP_TEST='')
t=time.time()
while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<150:'[存档] 载入' in g.log() or g.tap('A',.4);time.sleep(.5)
for _ in range(4):g.tap('A',.5)
time.sleep(5)
for 说 in('开了','关了'):
    n=g.log().count('[少晃] ');say('key 27 .08',1.5);说=='开了' and runwin_.snap(g.p.pid,O/'设置.png');say('key 48 .08',1);r=re.findall(r'\[少晃\] (开了|关了)',g.log());ok(len(r)==n+1 and r[-1]==说,f'少晃按一下：{r[-1:]}');say('key 27 .08',2)
m=g.log().count('gpu_ms=');time.sleep(5);ok(g.log().count('gpu_ms=')-m>100,'合上设置，船接着走');runwin_.snap(g.p.pid,O/'海上.png');ok(g.p.poll() is None and not 红(g.log()),f'海上没停、没红字 {红(g.log())[:3]}');g.p.kill();g.p.wait()
print('不过',坏);print('走完')
