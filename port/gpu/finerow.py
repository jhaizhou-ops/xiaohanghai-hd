"""设置里“画质”那一行在四处怎么写的，各拍一张：finerow.py 输出目录 [画质 0-3=3]。海上设置、海战设置、城里功能页、主菜单的画质设置。只拍图，字排没排得下自己看"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);画=sys.argv[2] if len(sys.argv)>2 else '3'
战=dict(WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',SHIP_CODE='29',ENEMY_CODE='14',MATES='15,28,14,5',FOES='14,8,25,14',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1',TITLE_FIRST='',AT_ANCHOR='',TOWN_TEST='',HP_TEST='')
设=H/'home/设置.json';原=设.read_bytes() if 设.exists() else None;import atexit;atexit.register(lambda:原 is not None and 设.write_bytes(原))      # 主菜单里按来按去会换成全屏，走完放回
def 开(名,**e):
    d=O/名;d.mkdir();return d,T.Game(d,2,FINE=画,ROW_LOG='1',**e)
def 说(d,w,s=1.2):(d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
大=os.environ.get('SIZE','')      # SIZE=1024x600：先把窗口拉成这么大再拍，看排不排得下
def 收(名,g):
    if 大:(O/名/'q.tmp').write_text('size '+大.replace('x',' ')+'\n');os.replace(O/名/'q.tmp',O/名/'remote.txt');time.sleep(2.5)
    runwin_.snap(g.p.pid,O/f'{名}.png');print('过　' if g.p.poll() is None else '不过',名,flush=True);g.p.kill();g.p.wait()
海=dict(ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',STREAM_LOG='1',RATE='1')
d=O/'海上';d.mkdir();shutil.copytree(H/'csN/档/捏旧',d/'voyage',ignore=shutil.ignore_patterns('save.lock'));g=T.Game(d,2,FINE=画,ROW_LOG='1',**海);t=time.time()
while 'ROWS 标题' not in g.log() and time.time()-t<60 and g.p.poll() is None:time.sleep(.3)
time.sleep(3)
def 指着():
    L=re.findall(r'ROWS 标题\t(-?\d+)\t(.*)',g.log());return L and next((x.split(':',4)[4] for x in L[-1][1].split('\t') if x.split(':')[1]==L[-1][0]),'') or ''
for k in ['Down']*7+['Right']*4+['Up']*4:
    if '画质' in 指着():break
    g.tap(k,.5)
print('光标在',指着(),flush=True);'画质' in 指着() and g.tap('A',.8)
time.sleep(1);runwin_.snap(g.p.pid,O/'主菜单.png');g.tap('B',.8)
for k in ['Up']*7+['Left']*4+['Down']*4:      # 光标还停在“画质设置”，走回“载入存档”再按
    if '载入' in 指着():break
    g.tap(k,.5)
while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<120 and g.p.poll() is None:'[存档] 载入' in g.log() or g.tap('A',.4);time.sleep(.4)
for _ in range(4):g.tap('A',.5)
time.sleep(4);说(d,'key 27 .08',2);收('海上',g)
if len(sys.argv)>3:print('走完');sys.exit()      # 多给一个字：只拍主菜单和海上
d,g=开('海战',**战);t=time.time()
while g.log().count('BATTLE_MS clock')<2 and time.time()-t<90 and g.p.poll() is None:time.sleep(.3)
说(d,'key 27 .08',2);收('海战',g)
d,g=开('城里',GEAR='0',RATE='0',STREAM_LOG='1')
try:T.arrive(g,50,0)
except BaseException as e:print(repr(e)[:100])
time.sleep(3);说(d,'key 27 .08',3);收('城里',g);print('走完')
