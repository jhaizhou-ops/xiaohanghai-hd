"""金手指逐样点一遍，看退不退：cheatwin.py 输出目录 [响]。城里、海上各从“功能”进去，真鼠标点：四样开关各点到头再点回来，三样点一下就办，最后翻开改船员、退出来。带“响”就不设静音（那一声“生效”走的是另一条路），先确认系统音量是静的"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);坏=0;响={'SILENT':'','DM_AUDIO_MUTE':''} if '响' in sys.argv else {}
名=['水手不累','水粮不减','经验加倍','瞬间移动','加一百万','修好全队','养好伤病','改船员'];Y=[(180+i*76+(i>3)*22+35)/1080 for i in range(8)]
def 点一遍(哪,g,d,进):
    global 坏
    def say(w,s=.4):
        z=time.time()+12
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
        (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
    活=lambda:g.p.poll() is None
    进(say);runwin_.snap(g.p.pid,O/f'{哪}-功能.png') if 活() else 0;say('click .145 .647',1.5);活() and runwin_.snap(g.p.pid,O/f'{哪}-金手指.png');n0=g.log().count('[金手指]')
    for i,名_ in enumerate(名):
        for k in range(3 if i==2 else 2 if i<4 else 1):
            m=len(g.log());say(f'click .29 {Y[i]:.4f}',1.4);x=g.log()[m:];r=re.findall(r'\[金手指\] (?:开关|办|改)[^\n]*',x);y=活() and (bool(r) or i==7);坏+=not y;print('过　' if y else '不过',哪,名_,r[-1:],'' if 活() else f'退了 {g.p.poll()}',flush=True)
            if not 活():print(g.log()[-900:]);return
    runwin_.snap(g.p.pid,O/f'{哪}-改船员.png');say('key 13 .08',.8);say('key 39 .08',.8);say('key 27 .08',1.2);say('key 27 .08',1.2);say('key 27 .08',1.2);time.sleep(3);runwin_.snap(g.p.pid,O/f'{哪}-退回.png');y=活() and not re.search(r'\[RED\]|\[崩\]',g.log());坏+=not y;print('过　' if y else '不过',哪,'退回来还活着，一共记了',g.log().count('[金手指]')-n0,'行',[l[:140] for l in g.log().splitlines() if re.search(r'\[RED\]|\[崩\]',l)][:3],flush=True)
d=O/'城';d.mkdir();g=T.Game(d,2,HP_TEST='go;gold 900000;crew 90;go',STREAM_LOG='1',**响);T.arrive(g,50,0);time.sleep(2);点一遍('城里',g,d,lambda say:say('key 27 .08',1.8));g.p.kill();g.p.wait()
d=O/'海';d.mkdir();shutil.copytree(H/'csN/档/捏旧',d/'voyage',ignore=shutil.ignore_patterns('save.lock'));g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',STREAM_LOG='1',NAV_LOG='1',QA_SEE='1',**响);t=time.time()
while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<150:'[存档] 载入' in g.log() or g.tap('A',.4);time.sleep(.5)
for _ in range(4):g.tap('A',.5)
time.sleep(5)
def 海进(say):say('key 27 .08',1.5);runwin_.snap(g.p.pid,O/'海上-设置.png');say('key 54 .08',2.2)      # 设置页里 6 是翻开功能
点一遍('海上',g,d,海进);g.p.kill();g.p.wait();print('不过',坏);print('走完')
