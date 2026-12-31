"""“老电脑”和性能模式的对照图：leanshot.py 输出目录。外海、近岸各两局，同一份档，读进来四秒各拍一张；海战两局同一套船，打到同一拍各拍一张"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True)
战=dict(WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',SHIP_CODE='29',ENEMY_CODE='14',MATES='15,28,14,5',FOES='14,8,25,14',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1',TITLE_FIRST='',AT_ANCHOR='',TOWN_TEST='',HP_TEST='')
def 说(d,w,s):(d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
for 名,源 in (('外海',H/'csN/档/捏旧'),('近岸',H/'prep/岸6/save')):
    for 画,字 in (('0','性能'),('3','老电脑')):
        d=O/(名+画);(d/'voyage').mkdir(parents=True);外=名=='外海';外 and shutil.rmtree(d/'voyage');shutil.copytree(源,d/('voyage' if 外 else 'voyage/save'),ignore=shutil.ignore_patterns('save.lock'))
        g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',STREAM_LOG='1',RATE='1',FINE=画,VIEW_FREE='99999');t=time.time()
        while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<100 and g.p.poll() is None:'[存档] 载入' in g.log() or g.tap('A',.4);time.sleep(.05)
        time.sleep(4);runwin_.snap(g.p.pid,O/f'{名}-{字}.png');print('过　' if g.p.poll() is None else '不过',名,字,flush=True);g.p.kill();g.p.wait()
for 画,字 in (('0','性能'),('3','老电脑')):
    d=O/('战'+画);d.mkdir();g=T.Game(d,2,**战,FINE=画);t=time.time()
    while not any(float(c)>=14 for c in re.findall(r'BATTLE_MS clock=([\d.]+)',g.log())) and time.time()-t<150 and g.p.poll() is None:time.sleep(.05)
    runwin_.snap(g.p.pid,O/f'海战-{字}.png');print('过　海战',字,flush=True);g.p.kill();g.p.wait()
print('走完')
