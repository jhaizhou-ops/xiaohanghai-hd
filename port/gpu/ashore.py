"""从海上真登岸，挖出一件霸者之证，接着放上海图桌（内测 某位玩家 的走法）：ashore.py 输出目录 档 几遍"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();档=sys.argv[2].split(',');找='找' in sys.argv;停=成=0
for n in range(int(sys.argv[3])):
    d=O/str(n);(d/'voyage').mkdir(parents=True);shutil.copytree(H/'prep'/档[n%len(档)]/'save',d/'voyage/save',ignore=shutil.ignore_patterns('save.lock'))
    g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='14.5',STREAM_LOG='1',NAV_LOG='1',VIEW_FREE='99999',RATE='1',FINE='2',CRUMB='1');L=g.log;活=lambda:g.p.poll() is None
    def say(w,s=.3):
        z=time.time()+12
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
        (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
    z=time.time()+(40 if 找 else 100)
    while 活() and time.time()<z and '[寻宝] 登岸' not in L():
        if '[存档] 载入' not in L():g.tap('A',.8)
        elif 'HAIL' not in L():
            g.tap('B',.5)
            if 找 and time.time()>z-14:break
        else:say('key 13 .08',.8)
    if 找:x=L();print(档[n%len(档)],'喊了','HAIL' in x,'登岸','[寻宝] 登岸' in x,re.findall(r'HAIL[^\n]*',x)[:1],[l[:120] for l in x.splitlines()][-2:],flush=True);g.p.kill();g.p.wait();continue
    陆='[寻宝] 登岸' in L();z=time.time()+90
    while 活() and time.time()<z and '[证] 开场 1' not in L():g.tap('A',.6)
    time.sleep(1.4)
    if 活() and '[证] 开场 1' in L():
        for k in range(8):g.tap(f'drag .35 {.3+.05*k:.2f} .65 {.35+.05*k:.2f} .5',.55)
    z=time.time()+50
    while 活() and time.time()<z and '[证] 开场 2' not in L():g.tap('X',.35);g.tap('A',.35)
    time.sleep(4);n==0 and 活() and runwin_.snap(g.p.pid,O/'桌上.png');活() and g.tap('A',3)
    x=L();码=g.p.poll();g.p.kill();g.p.wait();坏=[l[:200] for l in x.splitlines() if re.search(r'三秒没做完|出错 -|半路停|\[掉线\]|\[崩\]',l)];停+=码 not in(None,0) or bool(坏);成+='[证] 开场 2' in x
    print(n,'喊了','HAIL' in x,'登岸',陆,re.findall(r'\[证\] 开场[^\n]*',x),'程序',码,坏[:3],flush=True)
print('演到桌上',成,'遍，停了',停);print('走完',flush=True)
