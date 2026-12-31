"""单挑收场那一页的立绘：能上场单挑的人各一张，从 立绘/母版 裁出来。
所有人的脸一样大、在同一个位置：胸像那一框（320×416）落在 (200,100)，立绘比胸像多出来的肩、臂、帽子照留；画布 720×570，每单位 3 像素。
母版画到边被切断的地方和最下面淡出去，不留齐边。用法：../../.venv/bin/python stand.py（在 ui/logbook 里跑，母版在项目根目录 立绘/）"""
import json,re,sys
from pathlib import Path
from multiprocessing import Pool
import numpy as np
from PIL import Image
HERE=Path(__file__).resolve().parent;ROOT=next(p for p in HERE.parents if (p/'立绘/母版/Portrait').is_dir());BOOK=ROOT/'立绘';OUT=HERE/'art/stand'
K,W,H,X,Y=3,720,570,200,100
CUT={t[1]:t[2:] for t in json.load(open(BOOK/'裁切表.json')) if t[0]=='bustup'}
for b in (6,61):CUT.pop(b)                                                                    # 6 号立绘抬手遮着脸，61 号和 60 号同脸不同衣，立绘只画了 60 号那一身
def ease(t):t=np.clip(t,0,1);return t*t*(3-2*t)
def one(b):
    if b in CUT:p,_,s,x,y=CUT[b];m=Image.open(BOOK/f'母版/Portrait/{p:03d}.png').convert('RGBA');q=m.width/576;low=(340,455)
    else:s,x,y=1,0,0;m=Image.open(BOOK/f'母版/bustup/{b:03d}.png').convert('RGBA');q=m.width/320;low=(312,410)
    a=np.asarray(m).astype(np.float32);u=q*s;h,w=a.shape[:2]                                  # u：母版上一个胸像单位有几个像素
    cut=lambda line:(line>40).mean()>.04
    fade=np.ones((h,w),np.float32);gx=np.arange(w)/u;gy=np.arange(h)[:,None]/u
    if cut(a[:,2,3]):fade*=ease(gx/46)
    if cut(a[:,-3,3]):fade*=ease(((w-1)/u-gx)/46)
    end=min(low[1],(h-1)/u-y/s);fade*=1-ease((gy-y/s-end+(low[1]-low[0]))/(low[1]-low[0]))
    a[...,3]*=fade;a[...,:3]*=a[...,3:]/255
    z=u/K;box=((x*q)-X*u,(y*q)-Y*u);im=Image.fromarray(a.clip(0,255).astype(np.uint8),'RGBa')
    im=im.transform((W*K,H*K),Image.AFFINE,(z,0,box[0],0,z,box[1]),Image.BICUBIC) if z<=1.2 else im.transform((W*K*2,H*K*2),Image.AFFINE,(z/2,0,box[0],0,z/2,box[1]),Image.BICUBIC).reduce(2)
    a=np.asarray(im).astype(np.float32);g=np.arange(W*K)/K;a*=(ease(g/40)*ease((W-g)/40))[None,:,None];a*=ease((np.arange(H*K)/K-1)/14)[:,None,None];im=Image.fromarray(a.astype(np.uint8),'RGBa')      # 伸出画布的披风、手臂也淡出去
    im.convert('RGBA').save(OUT/f'{b:03d}.webp',quality=86,method=5);return b
def boxes():
    # 每张真有画的那一块。四周空的收场页不存，见 verdict.inc
    q={int(f.stem):Image.open(f).convert('RGBA').getchannel('A').point(lambda v:255 if v else 0).getbbox() for f in OUT.glob('*.webp')};n=max(q)+1
    (HERE/'../../coasts/sailing/source/standbox.inc').resolve().write_text(f'// 每张立绘（ui/logbook/art/stand，{W*K}×{H*K}）里真有画的那一块：左、上、右、下，按编号排，没有的全是 0。stand.py 出图时一并重写\nstatic const short standBox[][4]={{\n'+''.join('{%d,%d,%d,%d},%s'%(*q.get(i,(0,0,0,0)),'\n' if i%8==7 else '') for i in range(n))+'};\n')
if __name__=='__main__':
    if sys.argv[1:]==['boxes']:boxes();sys.exit()
    s=(HERE/'../../roster105.h').read_text();i=s.index('face105[People105]')
    can={int(r[0]) for r in re.findall(r'\{(\d+),(\d+),(\d+),(\d+),(\d+),\{',s[:i]) if any(map(int,r[1:]))}
    face=[int(x) for x in re.findall(r'\{(-?\d+),"',s[i:])];want=sorted({face[k] for k in can if face[k]>=0})
    if len(sys.argv)>1:want=[int(x) for x in sys.argv[1:]]
    OUT.mkdir(exist_ok=True)
    with Pool(8) as p:done=p.map(one,want)
    boxes()
    print(len(done),'张',round(sum(f.stat().st_size for f in OUT.glob('*.webp'))/1e6,1),'MB')
