"""最慢的那几张：leanslow.py 输出目录 [战,港,岸,城]。性能模式、老电脑各走一遍，照平常锁拍子。战：五条对五条开炮四十秒。港：43 号港外。岸：贴着海岸。城：上岸站在街上。报相邻两张隔多久：中位、第 95、第 99、最长，过半拍的占几成（六十张看 25 毫秒，三十张看 50 毫秒）"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);坏=0;档={'港':H/'prep/港43旧/save','岸':H/'prep/岸6/save'}
战=dict(WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',SHIP_CODE='29',ENEMY_CODE='14',MATES='15,28,14,5',FOES='14,8,25,14',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1',TITLE_FIRST='',AT_ANCHOR='',TOWN_TEST='',HP_TEST='')
def 报(名,画,x):
    global 坏
    E=sorted(float(a) for a in re.findall(r'(?:gpu_ms|TOWN_MS)[^\n]*?end=([\d.]+)',x));G=sorted(1000*(b-a) for a,b in zip(E,E[1:]) if b-a<3);坏+=len(G)<100
    if len(G)<100:print('没量成',名,画,len(G),flush=True);return
    q=lambda k:G[min(len(G)-1,int(len(G)*k))];限=50 if 画=='3' else 25;红=[l[:120] for l in x.splitlines() if re.search(r'\[RED\]|\[崩\]|三秒没做完|\[掉线\]',l)];坏+=bool(红)
    print('==',名,'老电脑' if 画=='3' else '性能模式',f'{len(G)} 张，隔 中位 {q(.5):.1f}　95% {q(.95):.1f}　99% {q(.99):.1f}　最长 {G[-1]:.0f} 毫秒；过 {限} 毫秒的 {100*sum(g>限 for g in G)/len(G):.1f}%；画到第几步',re.findall(r'RESOLUTION.*step=(\d)',x)[-3:],红[:2],flush=True)
for 场 in (sys.argv[2] if len(sys.argv)>2 else '战,港,岸,城').split(','):
    for 画 in '03':
        d=O/f'{场}{画}';d.mkdir();t=time.time()
        if 场=='战':
            g=T.Game(d,2,**战,FINE=画)
            while g.log().count('BATTLE_MS clock')<2 and time.time()-t<150 and g.p.poll() is None:time.sleep(.3)
            m=len(g.log());time.sleep(40);报('海战',画,g.log()[m:])
        elif 场 in 档:
            (d/'voyage').mkdir();shutil.copytree(档[场],d/'voyage/save',ignore=shutil.ignore_patterns('save.lock'));g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',STREAM_LOG='1',RATE='1',VIEW_FREE='99999',FINE=画)
            while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<150 and g.p.poll() is None:'[存档] 载入' in g.log() or g.tap('A',.4);time.sleep(.5)
            for _ in range(4):g.tap('A',.5)
            time.sleep(2);m=len(g.log());time.sleep(30);报({'港':'港外','岸':'近岸'}[场],画,g.log()[m:])
        else:                                                  # 城：放进 50 号港，上岸，站在街上问十二回每秒几张、显卡忙几成
            g=T.Game(d,2,GEAR='0',RATE='0',STREAM_LOG='1',NAV_LOG='1',FINE=画)
            try:T.arrive(g,50,0)
            except BaseException as e:print(repr(e)[:120])
            time.sleep(4)
            for _ in range(12):
                (d/'q.tmp').write_text('stat\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(2.2)
            L=[(float(a),float(b),float(c)) for a,b,c in re.findall(r'\[量\] 上屏 ([\d.]+) 张/秒，处理器 ([\d.]+) 核.*?每张 ([\d.]+) 毫秒',g.log())];坏+=len(L)<8;print('== 城里','老电脑' if 画=='3' else '性能模式','每秒几张、处理器几核、显卡每张几毫秒',L[-12:],flush=True)
        runwin_.snap(g.p.pid,O/f'{场}{画}.png');g.p.kill();g.p.wait()
print('不对',坏);print('走完')
