"""候选新添的几样在 Windows 上各走一趟：headwin.py 输出目录 [残片,登岸,雾,换档]。
残片：进一回港，离下一块的回数减一。登岸：古迹在身后时提示停在画边，鼠标点得到、手柄确定也按得着。雾：太平洋那张图没去过的地方盖着雾（拍图自己看）。换档：停着换倍速，船不动，按继续才照新的一档走"""
import math,os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);坏=0
def ok(y,t):
    global 坏;坏+=not y;print('过　' if y else '不过',t,flush=True)
库=H/'xinput1_4.dll';柄=O/'pad.txt'
def xb(b=0):
    q=O/'p.tmp';q.write_text(f'{b} 0 0 0 0\n')
    for _ in range(200):
        try:os.replace(q,柄);return
        except OSError:time.sleep(.005)
def 开(名,档=None,**e):
    d=O/名;d.mkdir(parents=True)
    if 档:shutil.copytree(H/档,d/('voyage' if 档.startswith('csN') else 'voyage/save'),ignore=shutil.ignore_patterns('save.lock'))
    g=T.Game(d,2,STREAM_LOG='1',NAV_LOG='1',LOFT_LOG='1',**e)
    def 说(*w,s=.9):
        z=time.time()+8
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.01)
        (d/'q.tmp').write_text('\\n'.join(w)+'\\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
    return g,说
def 读档(g):
    t=time.time()
    while not re.search(r'\\[账本\\] (起来|上街)',g.log()) and time.time()-t<120 and g.p.poll() is None:'[存档] 载入' in g.log() or g.tap('A',.4);time.sleep(.3)
    time.sleep(3)
def 收(g,名):
    runwin_.snap(g.p.pid,O/f'{名}末.png');红=[l[:130] for l in g.log().splitlines() if re.search(r'\\[RED\\]|\\[崩\\]|三秒没做完|\\[掉线\\]',l)];ok(g.p.poll() is None and not 红,f'{名}：没停、没红字 {红[:2]}');g.p.kill();g.p.wait()
海=dict(ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',RATE='1')
做=(sys.argv[2] if len(sys.argv)>2 else '残片,登岸,雾,换档').split(',')
try:
    shutil.copy(H/'pad.dll',库);xb()
    if '残片' in 做:
        g,说=开('残片',GEAR='0',RATE='0')      # 雅加达、马六甲来回四趟，账也一并对
        try:T.trips(g,2)
        except BaseException as e:print(repr(e)[:200],flush=True)
        R=[tuple(map(int,x)) for x in re.findall(r'\\[古地图\\] 进城：倒数 (-?\\d+)→(-?\\d+)，得过 (\\d+) 块',g.log())];print('   ',R);ok(len(R)>=3 and all(b[0]==a[1]-1 for a,b in zip(R[-3:],R[-2:])),'残片：进一回港，倒数减一');收(g,'残片')
    if '登岸' in 做:
        for 用 in ('鼠标','手柄'):
            g,说=开('登岸-'+用,'prep/岸6/save',**海,PAD_FILE=str(柄),HAND='-1',VIEW_FREE='1');读档(g);说('key 8 .08');z=time.time()      # C 换成自由视角，镜头不自己转回去
            while time.time()-z<12:g.tap('B',.5) if 0 else time.sleep(.5)
            说('turn .2 .6 .95 .6 .8',s=1.6);说('turn .2 .6 .95 .6 .8',s=1.6);runwin_.snap(g.p.pid,O/f'登岸-{用}-转过去.png');m=len(g.log())
            if 用=='鼠标':
                for x in (.086,.914):说(f'click {x} .46',s=2)
            else:xb(0x1000);time.sleep(.15);xb();time.sleep(2)
            time.sleep(3);runwin_.snap(g.p.pid,O/f'登岸-{用}-以后.png');y=g.log()[m:];print('   ',[l[:140] for l in y.splitlines() if re.search('登|艇|宝|TROVE|LAND|DIG|页 [1-9]',l) and not l.startswith(('LOFT','NAV'))][:5]);ok(bool(re.search(r'\\[寻宝\\]|登岸|TROVE|LANDING|小艇',y)),f'登岸 {用}：在身后也放得下小艇');收(g,'登岸-'+用)
    if '雾' in 做:
        g,说=开('雾','csN/档/捏旧',**海);读档(g);说('key 77 .08',s=2.5)
        for i in range(9):runwin_.snap(g.p.pid,O/f'图{i}.png');说('key 69 .08',s=1.6)
        收(g,'雾')
    if '换档' in 做:
        g,说=开('换档',ORIGIN='11',DEST='50',AT97='36700,40000,3.6',GEAR='0',RATE='0',AT_ANCHOR='0',HOUR='10',MATES='14',TOWN_TEST='',HP_TEST='',OPENING='0',TITLE_FIRST='0');t=time.time()
        while g.log().count('LOFT ')<60 and time.time()-t<120:time.sleep(.3)
        for _ in range(4):g.tap('A',.3)
        time.sleep(6)
        def 走(秒=1.):
            m=len(g.log());time.sleep(秒);L=[l.split() for l in re.findall(r'^LOFT .*',g.log()[m:],re.M)];L=[a for a in L if len(a)>14];return (float(L[-1][5])-float(L[0][5]),float(L[-1][3])) if len(L)>5 else (0,-1)
        甲=走();说('key 32 .08');乙=走();说('key 86 .08');丙=走();runwin_.snap(g.p.pid,O/'停着换档.png');说('key 32 .08',s=3.5);丁=走();ok(甲[0]>.01 and 乙[0]==0 and 丙[0]==0 and 丁[1]>甲[1]*2,f'换档：走着 {甲}，停住 {乙}，停着换档 {丙}，按继续 {丁}');收(g,'换档')
finally:库.unlink(missing_ok=True)
print('不过',坏);print('走完')
