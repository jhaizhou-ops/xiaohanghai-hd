"""白刃战的背景 → melee/vista/*.pack。用法：vista.py [--root main目录] [day0 … night2 sail shade]，不写名字就是全部。样子和规矩见 交接/白刃战.md“背景”一节。
sail：烧破的大帆，透明度是帆还在不在，洞是 0。shade：投在帆上的人影，现成动作的轮廓缩小，一段一行。
day、night 各三张：晨雾、日头转红、血红合拢；月夜一样。三张的日轮先对到同一处、同一样大，过渡才不出重影。
原画在 qa/boarding/solo/fray/keys/vista/，是请 gpt-image 画的，提示词在同目录的 scenes.py。"""
import argparse,json,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
from PIL import Image,ImageFilter
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'pack'));import box
W,H=2046,684;SUN=(.5,.5,.0595);LINE=.58                     # 成品多大；日轮摆在哪（横、竖按高、半径按宽）；水平线在第几成
FINE=4.25;PAD=4                                             # 影子几个素材像素合一格；格与格之间留多宽
HOLES=((.177,.17,.05,.16),(.82,.13,.053,.14),(.872,.46,.038,.13),(.047,.41,.021,.08),(.953,.67,.024,.075))      # 帆上五个洞在哪、多大（圈松一点，圈里再按颜色抠）
# 帆上对打的四个人，和 vista.h 的 FOLK 对着：前景排得到的动作全都要，连同各自获胜的那一段。再加两段跑步，给巨影掠过用。挑的是侧身看得清、不披大氅的
FOLK={'.ra':'raphael','.cl':'clifford','.ca':'carib','.hu':'huamei'};RUN=('run.lo','run.kl')
def fill(k,a):
    h,w=a.shape[:2];z=box.astc(a,k);return [(0,0,0,w,h,z)]
def disc(p):
    """日轮的圆心和半径（按宽算）：先在正中找最亮的一团，再拿上半圈的边拟合"""
    a=np.asarray(Image.open(p).convert('RGB').resize((1024,int(1024*Image.open(p).height/Image.open(p).width)))).astype(float);g=a[...,0]*.6+a[...,1]*.4;h,w=g.shape;g=np.asarray(Image.fromarray(g.astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.5))).astype(float)
    best=None
    for r in np.arange(52,74,1.):
        for y in range(int(h*.42),int(h*.6),2):
            for x in range(w//2-24,w//2+25,2):
                t=np.linspace(np.pi*1.08,np.pi*1.92,48);s=lambda q:g[(y+q*np.sin(t)).astype(int),(x+q*np.cos(t)).astype(int)];d=s(r-3)-s(r+3);v=np.minimum(d,np.median(d)*1.5).mean()+.5*np.quantile(d,.15)
                if best is None or v>best[0]:best=(v,x/w,y/w,r/w)
    return best[1:]
def sky(p):
    im=Image.open(p).convert('RGB');w,h=im.size;x,y,r=disc(p);k=SUN[2]*W/(r*w)                                # 一个原画像素合几个成品像素
    cx,cy=SUN[0]*W,SUN[1]*H;m=(1/k,0,x*w-cx/k,0,1/k,y*w-cy/k);big=im.transform((W,H),Image.AFFINE,m,Image.BICUBIC)
    a=np.asarray(big).astype(np.uint8).copy();q=lambda X,Y:((X-cx)/k+x*w,(Y-cy)/k+y*w);x0=max(0,int(np.ceil((2-x*w)*k+cx)));x1=min(W,int((w-3-x*w)*k+cx));y0=max(0,int(np.ceil((2-y*w)*k+cy)));y1=min(H,int((h-3-y*w)*k+cy))
    x0+=3;x1-=3;y0+=2;y1-=2;a=np.pad(a[y0:y1,x0:x1],((y0,H-y1),(x0,W-x1),(0,0)),'reflect');print(p.stem,'日轮',[round(v,4) for v in (x,y,r)],'放',round(k,3),'补边',x0,W-x1,y0,H-y1,flush=True)
    return np.dstack([a,np.full((H,W),255,np.uint8)])
def sail(p):
    a=np.asarray(Image.open(p).convert('RGB').resize((W,H),Image.LANCZOS)).astype(np.float32)/255;Y,X=np.mgrid[0:H,0:W]      # 洞里是没颜色的夜，帆再暗也是棕的
    d=(a[...,0]-a[...,2]<.075)&(a.max(2)<.3)&np.logical_or.reduce([((X/W-x)/a_)**2+((Y/H-y)/b_)**2<1 for x,y,a_,b_ in HOLES]);im=Image.fromarray((d*255).astype(np.uint8)).filter(ImageFilter.MedianFilter(9)).filter(ImageFilter.MaxFilter(7)).filter(ImageFilter.MinFilter(3)).filter(ImageFilter.GaussianBlur(1.6))
    m=np.asarray(im).astype(np.float32)/255;print('帆 洞占',round(float((m>.5).mean()),4));return np.dstack([(a*255+.5).astype(np.uint8),((1-m)*255+.5).astype(np.uint8)])
def shade(fray):
    """每个姿势按自己的大小裁紧，一排排摆开。回：图、表（动作 → 每格的格号、图上的左上角和宽高、在素材里的左上角）"""
    cells=json.loads((fray/'plan/cells.json').read_text());win=json.loads((fray.parents[3]/'melee/moves/win.json').read_text());want={k:set(v) for k,v in cells.items() if Path(k).suffix in FOLK and not k.startswith('og')}
    for t,w in FOLK.items():want.setdefault(win[w]['clip'],set()).update([*win[w]['run'],*cells.get(win[w]['clip'],[])])
    for k in RUN:want[k]={int(p.stem) for p in (fray/'cast/assets'/k/'clean').glob('*.png')}
    want['ogsalute.cl']=set(range(56));L=[]
    def one(a):
        k,n=a;c=Image.open(fray/'cast/assets'/k/'clean'/f'{n:03}.png').convert('RGBA').split()[3];x0,y0,x1,y1=c.point(lambda v:255*(v>30)).getbbox();x0-=6;y0-=6;w=int(np.ceil((x1+6-x0)/FINE));h=int(np.ceil((y1+6-y0)/FINE));im=Image.new('L',(round(w*FINE),round(h*FINE)));im.paste(c,(-x0,-y0));return k,n,x0,y0,im.resize((w,h),Image.BOX).filter(ImageFilter.GaussianBlur(.6))
    with ThreadPoolExecutor(8) as e:L=list(e.map(one,[(k,n) for k in sorted(want) for n in sorted(want[k])]))
    L.sort(key=lambda q:-q[4].height);W_=2048;x=y=PAD;row=0;spot=[]
    for q in L:
        w,h=q[4].size
        if x+w+PAD>W_:x=PAD;y+=row+2*PAD;row=0
        spot.append((x,y));x+=w+2*PAD;row=max(row,h)
    H_=(y+row+PAD+7)//8*8;out=Image.new('L',(W_,H_));T={}
    for (k,n,sx,sy,im),(u,v) in zip(L,spot):out.paste(im,(u,v));T.setdefault(k,[]).append([n,u,v,*im.size,sx,sy])
    print(f'影子 {len(T)} 段 {len(L)} 格');return np.asarray(out),{k:sorted(v) for k,v in T.items()}
def main():
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[2]);p.add_argument('名',nargs='*');o=p.parse_args();fray=o.root/'qa/boarding/solo/fray';key=fray/'keys/vista';out=o.root/'melee/vista';out.mkdir(exist_ok=True)
    make={**{n:lambda n=n:sky(key/f'{n}.png') for n in ('day0','day1','day2','night0','night1','night2')},'sail':lambda:sail(key/'sail.png'),'shade':None}
    for n in o.名 or make:
        if n=='shade':
            a,t=shade(fray);a=np.dstack([a,a,a,np.full_like(a,255)]);t=json.dumps(t,separators=(',',':')).encode();print(f'shade.tab {box.write(out/"shade.tab.pack",box.BYTES,0,0,[(0,0,0,0,0,t)])/1e6:.2f} MB')
        else:a=make[n]()
        h,w=a.shape[:2];k=8 if n=='shade' else 6;print(f'{n} {w}×{h} {box.write(out/f"{n}.pack",box.ASTC8 if k==8 else box.ASTC6,w,h,fill(k,a))/1e6:.2f} MB',flush=True)
if __name__=='__main__':main()
