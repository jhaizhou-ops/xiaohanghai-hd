"""捏过的船再改一笔回船厂，船在不在；底下那条纸拖着划，会不会误按：craftfix.py 输出目录。
进船厂 → 捏成别的样子 → 回；再进台子改一笔 → 回，连着两回；每回返回后隔 3 秒、12 秒各拍一张，船台那块和“一直没动过”的那张比暗点多少；再进台子用真鼠标从钮上起手拖那条纸，船不许变、纸要动，点一下要灵；最后出海拍"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
from PIL import Image,ImageChops,ImageStat
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);d=O/'局';d.mkdir(parents=True);坏=0;n=0
def ok(w,good,got=''):global 坏;坏+=not good;print('过　' if good else '不对',w,'→',str(got)[:260],flush=True)
def shot(s):
    global n;n+=1;p=O/f'{n:02d}_{s}.png';runwin_.snap(g.p.pid,p);return Image.open(p).convert('RGB')
船区=lambda im:im.resize((640,360)).crop((0,40,250,285));纸区=lambda im:im.resize((640,360)).crop((8,305,630,355));台区=lambda im:im.resize((640,360)).crop((120,50,560,285))
差=lambda a,b:round(sum(ImageStat.Stat(ImageChops.difference(a,b)).mean)/3,1)
暗=lambda im:round(100*sum(x<110 for x in 船区(im).convert('L').tobytes())/(250*245),1)      # 船身是暗木头，天和沙地都亮
def hits():return [tuple(map(float,q.split(':'))) for q in re.findall(r'(\d+:-?\d+:-?[\d.]+:-?[\d.]+)',[l for l in g.log().splitlines() if l.startswith('HITS')][-1])]
def find(w,a):return next(((h[2],h[3]) for h in hits() if h[0]==w and h[1]==a),None)
def say(w,t=.5):
    z=time.time()+12
    while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
    (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(t)
def click(q,t=1.):assert q,'没这个钮';say(f'click {q[0]:.4f} {q[1]:.4f}',t+.2)
def 件():return [h for h in hits() if h[0]==2]
def 进():
    m=g.log().count('HITS logbook_pinch')
    click(find(0,16),0);z=time.time()+60
    while g.log().count('HITS logbook_pinch')<=m and time.time()<z:time.sleep(.2)
    time.sleep(3)
g=T.Game(d,4,ORIGIN='1',HP_TEST='go;gold 900000;town 1 8000 6000;dock 1;keel 8;go',HIT_LOG='1')
try:
    g.wait('照常进船厂',t=240);time.sleep(4);底=shot('船厂底船')
    进();click(find(4,2),1.6);q=件();click(q[-1][2:4],3);click(find(0,2),4);先=shot('头一回捏完');time.sleep(8);先=shot('头一回捏完12秒');ok('头一回捏完，船台上有船',暗(先)>暗(底)*.3,(暗(底),暗(先)))
    for k,(步,第) in enumerate(((3,2),(1,3),(5,1))):
        进();click(find(1,步),1.8);a=shot(f'改{k+1}前');L=件();click(L[min(第,len(L)-1)][2:4],1.8);b=shot(f'改{k+1}后');变=差(台区(a),台区(b));click(find(0,2),3)
        近=shot(f'改{k+1}回船厂3秒');time.sleep(9);远=shot(f'改{k+1}回船厂12秒');ok(f'第 {k+1} 回改，台上真变了',变>.6,变);ok(f'第 {k+1} 回改完回船厂，船在',暗(近)>暗(先)*.4 and 暗(远)>暗(先)*.4,f'暗点 原先 {暗(先)}%，3 秒 {暗(近)}%，12 秒 {暗(远)}%');先2=远
    记=re.findall(r'\[捏船\] \d+ 号船换了样子，图纸 (\d+) 字',g.log());ok('图纸换了四回',len(记)>=4,记)
    进();click(find(1,0),2);a=shot('拖前');L=件();露=L[8];say(f'drag {露[2]:.4f} {露[3]:.4f} {露[2]-.3:.4f} {露[3]:.4f} .5',2);b=shot('拖后');ok('从“露骨架”上起手往左拖，没按下去',len(件())>=len(L),(len(L),len(件())));print('     拖纸时船跟着转了，变',差(台区(a),台区(b)),'（纸没登记进“船别理”的格子，图纸不变）');ok('纸划动了',差(纸区(a),纸区(b))>3,差(纸区(a),纸区(b)))
    say(f'drag {露[2]-.3:.4f} {露[3]:.4f} {露[2]+.1:.4f} {露[3]:.4f} .5',2);c=shot('拖回');ok('拖回来，还是没按下去',len(件())>=len(L),(len(L),len(件())));露=next(h for h in 件() if h[1]==露[1]);click(露[2:4],2);e=shot('点一下');ok('点一下照样灵',len(件())!=len(L),(len(L),len(件())));click(next(h for h in 件() if h[1]==露[1])[2:4],1.5)
    click(find(0,2),6);z=shot('拖完回船厂');ok('回船厂，船在',暗(z)>暗(先)*.4,暗(z))
    [g.tap('B',1.2) for _ in range(2)];w=T.Walk(g);t=time.time()
    while g.log().count('[出海] 离开')<1 and time.time()-t<150:
        try:w.sail('Right','Right','Right','Down','Left','Left')
        except Exception as x:print('     出港再试',repr(x)[:100],flush=True);g.tap('B',1)
    time.sleep(6);[(g.tap('A',.5),say('key 13 .08',.5)) for _ in range(22)];shot('海上');time.sleep(3);shot('海上2');红=re.findall(r'.*\[RED\].*|.*\[崩\].*|.*出错.*',g.log());ok('出海，程序活着、没红字',g.p.poll() is None and not 红,红[:3]);print('    ',*re.findall(r'\[先译\] 捏船.*',g.log())[:1])
except BaseException as x:坏+=1;print('没走完',repr(x)[:300],[l[:150] for l in g.log().splitlines()][-4:],flush=True);g.p.poll() is None and shot('坏')
finally:
    if g.p.poll() is None:g.p.kill();g.p.wait()
print('不对',坏);print('走完',flush=True)
