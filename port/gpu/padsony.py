"""索尼手柄直接认（内测 某位玩家）：padsony.py 输出目录。手上没有真手柄，照公开的报告格式一个字节一个字节写进去（遥控 sony，sony_win.inc），从认报告起走真路；读设备那一段（找到、打开、等报告）走不到。旁边要有 pad.dll（假的 Xbox 手柄）
过：PS5 插线、PS5 蓝牙、PS4 插线各认得出、Options 翻得开设置、圈合得上、键名是圈；Xbox 那只照旧写 B；两个样子一起报，按一下只算一下，键名不跳；拔掉认得出"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from PIL import Image;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);坏=0
def ok(y,t):
    global 坏;坏+=not y;print('过　' if y else '不过',t,flush=True)
库=H/'xinput1_4.dll';shutil.copy(H/'pad.dll',库);柄=O/'pad.txt'
def xbox(b=0,on=1):
    q=O/'p.tmp';q.write_text(f'{b} 0 0 0 0\n' if on else '')
    for _ in range(200):
        try:os.replace(q,柄);return
        except OSError:time.sleep(.005)
def 报(种,face=0,肩=0,向=8):                                     # face 低四位十字键（8 没按）；肩 是第二个字节
    r=[0]*78;r[0]=1;r[1:5]=[128]*4;k={'ce6插':8,'ce6蓝':5,'9cc插':5}[种];r[k]=face|向;r[k+1]=肩;n=64 if 种.endswith('插') else 78;return f"sony {种[:3]} {int(种.endswith('插'))} "+bytes(r[:n]).hex()
d=O/'海';d.mkdir();shutil.copytree(H/'csN/档/捏旧',d/'voyage',ignore=shutil.ignore_patterns('save.lock'))
try:
    xbox(on=0);g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',STREAM_LOG='1',RATE='1',ROW_LOG='1',PAD_FILE=str(柄),HAND='-1');t=time.time()
    while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<120 and g.p.poll() is None:'[存档] 载入' in g.log() or g.tap('A',.4);time.sleep(.4)
    for _ in range(4):g.tap('A',.5)
    time.sleep(4)
    def 说(*w):
        z=time.time()+8
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.003)
        (d/'q.tmp').write_text('\n'.join(w)+'\n');os.replace(d/'q.tmp',d/'remote.txt')
    def 开着(图='看'):                                       # 看屏幕当中有没有设置那张纸：纸是亮的米黄，海是暗的蓝
        f=O/f'{图}.png';f.unlink(missing_ok=True);runwin_.snap(g.p.pid,f);z=time.time()+10;大=-1      # 先删旧的、等新的写完：不然读到上一张
        while time.time()<z and not(f.exists() and f.stat().st_size>0 and f.stat().st_size==大):大=f.stat().st_size if f.exists() else -1;time.sleep(.15)
        a=Image.open(f).convert('RGB');w,h=a.size;q=[a.getpixel((int(w*(.36+.01*x)),int(h*y))) for x in range(29) for y in(.45,.5,.55,.6,.65,.7)];return sum(c[0]>180 and c[0]>c[2]+20 for c in q)>.5*len(q)      # 量过十一张：有纸的 0.77 以上，没纸的 0.15 以下。不取上头，傍晚的天也是亮的橙红
    def 按(种,face=0,肩=0,歇=.9):说(报(种,face,肩),'wait .1',报(种));time.sleep(歇)
    OPT,圈=0x20,0x40;ok(not 开着('先前'),'起头：设置没翻开')
    for 种,名 in (('ce6插','PS5，插线'),('ce6蓝','PS5，蓝牙'),('9cc插','PS4，插线')):
        按(种,0,OPT);a=开着(种);ok(f'[手柄] 索尼的，{名}' in g.log() and a,f'{名}：认得出，Options 翻开设置');按(种,圈);ok(not 开着(),f'{名}：圈合上');k=g.log().count('索尼的拔了');说('sony 0');time.sleep(.6);ok(g.log().count('索尼的拔了')==k+1,f'{名}：拔了认得出')
    xbox();time.sleep(10.5);xbox(0x10);time.sleep(.12);xbox();time.sleep(1);ok(开着('Xbox'),'Xbox 手柄：菜单键照旧翻开设置');xbox(0x2000);time.sleep(.12);xbox();time.sleep(1);ok(not 开着(),'Xbox 手柄：B 照旧合上')
    好=0                                                     # 两个样子一起报：索尼的先到、Xbox 的先到，隔几毫秒，各按几回；按一下只算一下，翻开就该一直开着，圈一下就合上
    for i,(先,隔) in enumerate((('索',.004),('X',.004),('索',.03),('X',.03),('索',0),('X',.012))):
        def 两(索,X):
            A,B=(lambda b:说(报('ce6插',*(索 if b else (0,0))))),(lambda b:xbox(X if b else 0));P=(A,B) if 先=='索' else (B,A)
            for b in(1,0):P[0](b);time.sleep(隔);P[1](b);time.sleep(.1)
            time.sleep(.9)
        两((0,OPT),0x10);甲=开着('两样一起' if i==3 else '看');两((圈,0),0x2000);乙=开着();好+=甲 and not 乙;print('  ',先,隔,甲,乙,flush=True)
    ok(好==6,f'两个样子一起报，按一下只算一下：翻开就开着、圈一下就合上，六回对 {好} 回')
    红=[l[:130] for l in g.log().splitlines() if re.search(r'\[RED\]|\[崩\]|三秒没做完',l)];ok(g.p.poll() is None and not 红,f'没停、没红字 {红[:2]}');g.p.kill();g.p.wait()
finally:库.unlink(missing_ok=True)
print('不过',坏);print('走完')
