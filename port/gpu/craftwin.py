"""收图纸、晒船图在 Windows 上：craftwin.py 输出目录。真点那两个钮，走外壳自己的存图、挑图（BRING_PICK 当成在框里选了那张）。进捏船台 → 晒一张 → 换一条别的 → 把刚才那张压小压糊收回来，该是同一条 → 收一张没有码的，该说认不出 → 没挑，什么也不变"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
from PIL import Image
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);d=O/'局';d.mkdir(parents=True);图=H/'home/图片/小航海时代';图=图 if (H/'home').exists() else 图;shutil.rmtree(H/'home/图片',ignore_errors=True);挑=O/'收.jpg';坏=0
def ok(w,good,got=''):global 坏;坏+=not good;print('过　' if good else '不对',w,'→',str(got)[:330],flush=True)
g=T.Game(d,4,ORIGIN='1',HP_TEST='go;gold 900000;town 1 8000 6000;dock 1;keel 8',HIT_LOG='1',BRING_PICK=str(挑));n=0
def shot(s):
    global n;n+=1;runwin_.snap(g.p.pid,O/f'{n:02d}_{s}.png')
def hits():return [tuple(map(float,q.split(':'))) for q in re.findall(r'(\d+:-?\d+:[\d.]+:[\d.]+)',[l for l in g.log().splitlines() if l.startswith('HITS')][-1])]
def find(w,a):return next(((h[2],h[3]) for h in hits() if h[0]==w and h[1]==a),None)
def press(q,t=.8):assert q,'没这个钮';g.tap(f'T{q[0]:.4f}x{q[1]:.4f}',.2+t)
家图=lambda:sorted((H/'home').rglob('*.jpg'),key=lambda p:p.stat().st_mtime)
图纸=lambda:re.findall(r'\[捏船\][^\n]*图纸[^\n]*',g.log())
try:
    g.wait('照常进船厂',t=120);time.sleep(4);press(find(0,16),6);shot('捏船');ok('台上有“晒船图”这个钮',find(4,5) is not None);press(find(4,5),5);shot('晒过');L=家图();ok('存进图片夹子',bool(L),(L and str(L[-1])[-60:],re.findall(r'\[晒船图\].*|\[搬\] 选中.*',g.log())[-2:]))
    a=Image.open(L[-1]).convert('L');W_,H_=a.size;块=[a.crop((int(W_*(.03+k*.222)),int(H_*.685),int(W_*(.03+k*.222+.2)),int(H_*.89))) for k in range(4)];黑=[sum(x<90 for x in b.tobytes())/(b.width*b.height) for b in 块];ok('四块码都有东西，没有白的',min(黑)>.25,[round(x,2) for x in 黑])
    a=Image.open(L[-1]).convert('RGB');a.save(O/'晒出来.jpg');press(find(4,5),5);ok('再晒一张，不盖掉前一张',len(家图())==len(L)+1,[p.name for p in 家图()]);b=a.resize((1080,a.height*1080//a.width),Image.LANCZOS);b.save(挑,quality=60)
    press(find(4,2),1.4);shot('换一条');ok('换一条里有“收图纸”',find(2,0) is not None);press(find(2,3),3);shot('换成别的')
    press(find(4,2),1.4);press(find(2,0),6);shot('收回来');import numpy as np
    像=lambda x,y:float(np.abs(np.asarray(Image.open(sorted(O.glob(x))[0]).convert('L').resize((320,180)).crop((40,10,320,140)),'f4')-np.asarray(Image.open(sorted(O.glob(y))[0]).convert('L').resize((320,180)).crop((40,10,320,140)),'f4')).mean());ok('收回来的就是晒的那条（和晒的时候比，不和换成的那条比）',像('*_收回来.png','*_晒过.png')<像('*_收回来.png','*_换成别的.png')/3,(round(像('*_收回来.png','*_晒过.png'),1),round(像('*_收回来.png','*_换成别的.png'),1)))
    ok('收：抄来了，原图还在',挑.exists() and '抄来了' in g.log(),re.findall(r'\[晒船图\] 收.*',g.log())[-1:])
    shutil.copy(H/'src/main/ui/logbook/art/paper.jpg',挑);press(find(4,2),1.4);press(find(2,0),.6);[(shot(f'没有码{k}'),time.sleep(.6)) for k in range(4)]
    ok('程序没停',g.p.poll() is None);press(find(0,2),4);shot('回船厂');print('    ',图纸()[-2:],flush=True)
except BaseException as e:
    坏+=1;print('没走完',repr(e)[:300]);g.p.poll() is None and shot('坏')
print(*[l[:200] for l in g.log().splitlines() if 'RED' in l and '欠料' not in l][:4],sep='\n')
try:g.close()
except Exception:g.p.kill()
print('不对',坏);print('走完',flush=True)
