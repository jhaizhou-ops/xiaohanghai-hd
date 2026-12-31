"""开局一路到出海：从标题开新局选丽璐，连拍阿姆斯特丹街上那几句旁白：newwin.py 输出目录。和 Mac 的 port/check/开新局.py 同一串按键。别的走查都从半路开局，盖得住开头的毛病"""
import os,re,sys,time
import runwin_;from runwin_ import townwalk as T_
from pathlib import Path
O=Path(sys.argv[1]).resolve();src=Path(__file__).resolve().parent/'src/main/qa/长跑/城里存.py';sys.argv=[str(src),str(O),'开新局'];ns={'__file__':str(src),'__name__':'new'}
exec(compile(src.read_text(encoding='utf-8').split("if what=='杀进程':")[0].replace(",OPENING='0'",''),str(src),'exec'),ns);g=ns['titled']();d=ns['d']
g.wait('地址块',0,300);time.sleep(12);g.tap('A',5);g.tap('A',4);g.tap('Right',1.2);g.tap('A',2.5);g.tap('A',3)      # 按键当中不拍图，拍一张要占一秒多，节拍就乱了
for i in range(14):g.tap('A',.7);i%2 or g.shot(d/f'{i:02}.jpg')
w=T_.Walk(g);出=False
try:
    f=d/'remote.txt'
    def say(x,s=.9):
        z=time.time()+20
        while f.exists() and time.time()<z:time.sleep(.05)
        (d/'r.tmp').write_text(x+'\n');os.replace(d/'r.tmp',f);time.sleep(s)
    n=g.log().count('TOWN asleep');z=time.time()+300
    while '[street] key 3' not in g.log() and time.time()<z:      # 开场有几十句话：先试着按 3（码头），街上才认；不认就是还在说话，点一句
        say('key 51 .08')
        if '[street] key 3' not in g.log():g.tap('A',.8)
    g.shot(d/'码头.jpg')
    z=time.time()+60
    while time.time()<z and g.log().count('TOWN asleep')<=n:g.tap('A',.6)
    出=g.log().count('TOWN asleep')>n;time.sleep(6);[g.tap('A',.5) for _ in range(6)];runwin_.snap(g.p.pid,d/'海上.png')
except BaseException as e:print('没走完',repr(e)[:200],flush=True);g.shot(d/'卡.jpg')
x=g.log();print('过　' if 出 and g.p.poll() is None else '不对','开局到出海',re.findall(r'\[出海\].*',x)[-2:],'红字',re.findall(r'.*\[RED\].*',x)[:3],re.findall(r'\[崩\].*',x)[:1],flush=True)
try:g.close()
except Exception:pass
print('走完',flush=True)
