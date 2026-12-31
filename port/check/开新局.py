"""Mac 上从标题开新局选丽璐，连拍阿姆斯特丹街上那几句旁白，和 Windows 对。在工作区根目录：python3 port/check/开新局.py 输出目录"""
import os,re,sys,time
from pathlib import Path
M=Path(__file__).resolve().parents[2]/'main';src=M/'qa/长跑/城里存.py';O=Path(sys.argv[1]).resolve();sys.argv=[str(src),str(O),'开新局'];ns={'__file__':str(src),'__name__':'new'};exec(compile(src.read_text().split("if what=='杀进程':")[0].replace(",OPENING='0'",''),str(src),'exec'),ns);g=ns['titled']();d=ns['d']
time.sleep(12);g.tap('A',5);g.tap('A',4);g.tap('Right',1.2);g.tap('A',2.5);g.tap('A',3)
for i in range(12):
    g.tap('A',.7)
    try:g.shot(d/f'{i:02}.png')
    except Exception as e:print(i,repr(e)[:80])
print('[RED]' in g.log(),re.findall(r'press.*',g.log())[-2:]);g.close()
