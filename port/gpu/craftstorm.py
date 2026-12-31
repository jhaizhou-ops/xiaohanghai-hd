"""五条捏的船在真暴风里，三档倍速各走一会儿：craftstorm.py 输出目录。档在 prep/暴风档（原版事件 3：暴风雨，正闹着）。每档拍两张、报姿态坏数、船抬多高、签上写什么"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);d=O/'局';d.mkdir(parents=True);shutil.copytree(H/'prep/暴风档/save',d/'voyage/save',ignore=shutil.ignore_patterns('save.lock'))
g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',NAV_LOG='1',HOUR='11',POSE_T='1',STREAM_LOG='1',HIT_LOG='1');t=time.time();坏=0
def say(w,s=.5):
    z=time.time()+12
    while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
    (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
try:
    while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<330 and g.p.poll() is None:'[存档] 载入' in g.log() or g.tap('A',.4);time.sleep(.6)
    time.sleep(6);[(g.tap('A',.5),say('key 13 .08',.3)) for _ in range(6)]
    for k in range(3):
        n=len(g.log());time.sleep(2);runwin_.snap(g.p.pid,O/f'{k}档甲.png');[g.tap('A',.4) for _ in range(3)];time.sleep(9);runwin_.snap(g.p.pid,O/f'{k}档乙.png');x=g.log()[n:]
        P=re.findall(r'^POSE_T (\d+) (\S+) (\S+) (\S+)',x,re.M);q=[p for p in P if 'nan' in p[1]+p[2] or 'inf' in p[1]+p[2]];高=[float(p[1]) for p in P if p not in q];速=re.findall(r'^NAV .* 速 (\S+)',x,re.M);红=re.findall(r'.*\[RED\].*|.*\[崩\].*|.*出错.*',x);ok=bool(P) and not q and not 红 and g.p.poll() is None;坏+=not ok
        print('过　' if ok else '不对',f'第 {k+1} 档',f'姿态 {len(P)} 拍、坏数 {len(q)}，船身高低 {min(高):.1f} 到 {max(高):.1f}，浪 {P[-1][3] if P else None}，船速',速[-1:],红[:2],flush=True)
        say('click .688 .055',1.5)
    船={int(q[0]):int(q[12])>>16 for q in (s.split() for s in re.findall(r'\[账\] \S+ ship ([\d -]+)',g.log())) if len(q)>12};print('     带样子的船',船,flush=True)
except BaseException as e:坏+=1;print('没走完',repr(e)[:300],flush=True);runwin_.snap(g.p.pid,O/'坏.png')
g.p.poll() is None and (g.p.kill(),g.p.wait());print('不对',坏);print('走完',flush=True)
