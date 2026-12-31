"""后台正落盘时强关：bgkill.py 输出目录 几回。装成硬盘慢（SLOW_DISK=600），酒馆花钱惹出自动存，游戏那头刚说“存一份用了”、后台还在写，随机歇一下当场杀掉；再从标题读，要读得出、钱是存过的某一份、每格都整"""
import os,random,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();R=random.Random(7);坏=中=0
for k in range(int(sys.argv[2])):
    d=O/str(k);d.mkdir();g=T.Game(d,2,SLOW_DISK='600',STREAM_LOG='1',HP_TEST='gold 900000;go');w=T.Walk(g);h=None
    try:
        T.arrive(g,50,0);time.sleep(4);数=lambda x:len(re.findall(x,g.log()));n=数('停着时存一份用了')
        import threading;停=[False]
        def 花():
            try:
                while not 停[0]:w.crew()
            except BaseException:pass
        t=threading.Thread(target=花,daemon=True);t.start();z=time.time()+60;要=n+R.randint(1,4)
        while 数('停着时存一份用了')<要 and time.time()<z:time.sleep(.004)
        成=数('save commit #');time.sleep(R.random()*.5);落=数('save commit #');g.p.kill();停[0]=True;g.p.wait();t.join(8);在写=落==成 and 成<数(r'\[账本\] 存');中+=在写
        L=g.log();钱=re.findall(r'\[账本\] 存 .* 钱 (\d+)',L);v=d/'voyage';坏档=[p.name for p in (v/'save').iterdir() if re.match(r'(sc|tc)_slot',p.name) and p.stat().st_size!=107520]
        e=O/f'{k}再开';e.mkdir();h=T.Game(e,2,SEA_VOYAGE=v.as_posix(),TOWN_TEST='',HP_TEST='',TITLE_FIRST='1',OPENING='0',ORIGIN='50',STREAM_LOG='1');z=time.time()+100
        while time.time()<z and h.p.poll() is None and not re.search(r'\[账本\] (起来|上街)',h.log()):'[存档] 载入' in h.log() or h.tap('A',.3);time.sleep(.2)
        读=re.findall(r'\[账本\] (?:起来|上街).* 钱 (\d+)',h.log());好=bool(读) and 读[0] in 钱[-3:] and not 坏档 and h.p.poll() is None;坏+=not 好;print('过　' if 好 else '不对',k,'杀的时候后台在写' if 在写 else '杀的时候刚写完','存过的钱',钱[-3:],'读回来',读[:1],坏档,'旁边',sorted(p.name for p in v.iterdir() if p.name.startswith('save.')),[l[:90] for l in h.log().splitlines() if 'RED' in l and '欠料' not in l][:2],flush=True)
    except BaseException as x:坏+=1;print('没走完',k,repr(x)[:240],flush=True)
    finally:
        for q in(g,h):q and q.p.poll() is None and q.p.kill()
print('不对',坏,'；杀在后台写着的',中,'回');print('走完')
