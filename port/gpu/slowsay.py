"""跑得很慢时提一句“老电脑”：slowsay.py 输出目录。SLOW_SAY=1 装作很慢。过：外海露面、点了换上、画质真换成老电脑、纸条收掉、没红字"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);坏=0
def ok(y,t):
    global 坏;坏+=not y;print('过　' if y else '不过',t,flush=True)
家=O/'home';家.mkdir()
for 说,点 in(('点了',1),('不点',0)):
    d=O/说;d.mkdir();shutil.copytree(H/'csN/档/捏旧',d/'voyage',ignore=shutil.ignore_patterns('save.lock'))
    g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',STREAM_LOG='1',RATE='1',FINE='0',SLOW_SAY='1');t=time.time()
    def say(w,s=.4):
        z=time.time()+12
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
        (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
    while '提一句老电脑' not in g.log() and time.time()-t<150 and g.p.poll() is None:g.tap('A',.4);time.sleep(.5)
    ok('提一句老电脑' in g.log(),f'{说}：露面');time.sleep(1.5);runwin_.snap(g.p.pid,O/f'{说}.png');钮=re.findall(r'NOTE.* 31:([\d.]+):([\d.]+)',g.log());ok(钮,f'{说}：纸条上有“换上” {钮[-1:]}')
    if 点 and 钮:
        time.sleep(1);say(f'click {钮[-1][0]} {钮[-1][1]}',3);ok('玩家点了换上老电脑' in g.log(),'点了：换上了');n=len(re.findall('gpu_ms=',g.log()));time.sleep(5);m=len(re.findall('gpu_ms=',g.log()))-n;ok(100<m<180,f'点了：锁三十张，五秒 {m} 张')
    else:time.sleep(21)
    runwin_.snap(g.p.pid,O/f'{说}后.png');红=[l[:130] for l in g.log().splitlines() if re.search(r'\[RED\]|\[崩\]|三秒没做完|\[掉线\]',l)];ok(g.log().count('提一句老电脑')==1 and g.p.poll() is None and not 红,f'{说}：只说一回，没红字 {红[:2]}');g.p.kill();g.p.wait()
print('不过',坏);print('走完')
