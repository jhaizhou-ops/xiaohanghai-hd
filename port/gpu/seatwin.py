"""进雅加达酒馆，坐上赌桌，玩一小会儿。seatwin.py 输出目录 按键…：柜台前按哪几下坐下，默认往上一行（赌桌那行加在末尾）。用来数坐下那一刻有没有当场现译"""
import re,sys,time
from pathlib import Path
O=Path(sys.argv[1]).resolve();src=Path(__file__).resolve().parent/'src/main/qa/长跑/城里存.py';keys=sys.argv[2:] or ['Up','A'];sys.argv=[str(src),str(O),'街上'];ns={'__file__':str(src),'__name__':'seat'}
exec(compile(src.read_text(encoding='utf-8').split("if what=='杀进程':")[0],str(src),'exec'),ns);T,town,d=(ns[k] for k in 'T town d'.split());g=town();w=T.Walk(g)
w.to(T.INN,'Left');g.tap('A',2.5);g.shot(d/'柜台.jpg');m=len(g.log());[g.tap(k,1.2) for k in keys];g.shot(d/'坐下.jpg');[g.tap(k,.8) for k in('A','A','Right','A','A','A')];time.sleep(3);g.shot(d/'玩着.jpg')
L=g.log();print('坐下以后现译',len(re.findall(r'\[现译\]',L[m:])),'条；从头到这儿',re.findall(r'\[现译\].*',L)[:40]);g.close();print('走完',flush=True)
