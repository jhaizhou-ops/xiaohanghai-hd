"""把 bringwin.py 拍的几张取回来拼一张"""
import sys,subprocess as sp,shutil;from pathlib import Path
sys.path[:0]=[str(Path(__file__).resolve().parent)];import game;from PIL import Image
D=game.O/'shots/导入';shutil.rmtree(D,ignore_errors=True);sp.run(['scp','-q','-r','-C',*game.win.SSH,f'{game.win.HOST}:{game.win.FAR}/walkbox/daoru/图',str(D)],check=True);L=sorted(D.iterdir());I=[]
for f in L:b=f.read_bytes();w,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');I.append(Image.frombytes('RGB',(w,h),b[8:],'raw','BGRX'))
c=2;w=960;h=540;o=Image.new('RGB',(w*c,h*-(-len(I)//c)))
for i,m in enumerate(I):o.paste(m.resize((w,h)),(i%c*w,i//c*h))
o.save(D/'拼.png');print(D/'拼.png',[f.name for f in L])
