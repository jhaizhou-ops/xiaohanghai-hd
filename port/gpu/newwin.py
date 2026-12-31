"""从标题开新局选丽璐，连拍阿姆斯特丹街上那几句旁白：newwin.py 输出目录。和 Mac 的 port/check/开新局.py 同一串按键。别的走查都从半路开局，盖得住开头的毛病"""
import re,sys,time
from pathlib import Path
O=Path(sys.argv[1]).resolve();src=Path(__file__).resolve().parent/'src/main/qa/长跑/城里存.py';sys.argv=[str(src),str(O),'开新局'];ns={'__file__':str(src),'__name__':'new'}
exec(compile(src.read_text(encoding='utf-8').split("if what=='杀进程':")[0].replace(",OPENING='0'",''),str(src),'exec'),ns);g=ns['titled']();d=ns['d']
g.wait('地址块',0,300);time.sleep(12);g.tap('A',5);g.tap('A',4);g.tap('Right',1.2);g.tap('A',2.5);g.tap('A',3)      # 按键当中不拍图，拍一张要占一秒多，节拍就乱了
for i in range(14):g.tap('A',.7);i%2 or g.shot(d/f'{i:02}.jpg')
L=g.log();print('红字',re.findall(r'.*\[RED\].*',L),'｜当场现译',len(re.findall(r'\[现译\]',L)),'条');g.close();print('走完',flush=True)
