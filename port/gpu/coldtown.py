"""照玩家那样头一回开：小船那页走完，从标题读一份停在城里的档，上街，翻四页，进几家店，出海走一会儿。coldtown.py 输出目录 档。清不清账本由外头管（COLD、删 pipes-*.bin），报红字；现编了哪几条看日志里“[准备]”以后的“[现译]”"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);(O/'voyage').mkdir(parents=True);shutil.copytree(H/'prep'/sys.argv[2]/'save',O/'voyage/save',ignore=shutil.ignore_patterns('save.lock'))
g=T.Game(O,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',STREAM_LOG='1',NAV_LOG='1',QA_SEE='1');L=g.log;t=time.time()
def say(w,s=.4):
    z=time.time()+12
    while (O/'remote.txt').exists() and time.time()<z:time.sleep(.03)
    (O/'q.tmp').write_text(w+'\n');os.replace(O/'q.tmp',O/'remote.txt');time.sleep(s)
while not re.search(r'\[账本\] (起来|上街)',L()) and time.time()-t<240 and g.p.poll() is None:'[存档] 载入' in L() or g.tap('A',.4);time.sleep(.6)
print(re.findall(r'\[账本\] (?:起来|上街)[^\n]{0,40}',L())[:1],f'{time.time()-t:.0f} 秒',flush=True);t0=time.time()
while '[street] sign' not in L() and time.time()-t0<40:g.tap('B',.1);time.sleep(1)
time.sleep(2);runwin_.snap(g.p.pid,O/'街上.png')
for k in(77,85,76,27):say(f'key {k} .08',2.5);say('key 27 .08',1.5)
for k in range(49,57):                                       # 街上八块牌子挨个进，进去停两秒，退出来
    say(f'key {k} .08',3.5);k==52 and runwin_.snap(g.p.pid,O/'店里.png')
    for _ in range(5):g.tap('B',.12);time.sleep(.5)
runwin_.snap(g.p.pid,O/'末了.png');x=L();print('程序',g.p.poll(),'进过',sorted(set(re.findall(r'\[street\] key (\d)',x))),'红字',[l[:140] for l in x.splitlines() if re.search(r'\[RED\]|\[崩\]|三秒没做完',l)][:5]);g.p.kill();g.p.wait();print('走完')
