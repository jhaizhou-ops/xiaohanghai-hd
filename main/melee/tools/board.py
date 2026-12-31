"""单挑血条、血字的图装箱：护手、亮剑、破剑、数字、刀口、中间的章、开场的“单挑”，劈扫挑和奥义的字、牌、瞄准环；再把每张立绘的头裁成圆的，嵌护手用。在 main/ 里跑，改了立绘重跑一遍；只改了图，后面加一个“图”字。
头像要先裁好：开打时当场解立绘，一张 15 MB，用完系统也不还，占用多 30 MB。
原图在 qa/boarding/solo/fray/board/（raw_ 开头的是出图原稿，gen.py 是出图的底稿和说法）。乘过透明度再压，和界面画法一致。"""
import sys;from pathlib import Path;import numpy as np;from PIL import Image
M=Path(__file__).resolve().parents[2];sys.path.insert(0,str(M/'pack'));import box,mesh
for n in('hilt','blade','worn','digits','cut','badge','title','zone','disc','aim','kill','wrath','fire'):
    a=np.asarray(Image.open(M/f'qa/boarding/solo/fray/board/{n}.png').convert('RGBA')).astype(np.float32);a[...,:3]*=a[...,3:]/255;a=np.rint(a).astype('u1');h,w=a.shape[:2];size=box.write(M/f'melee/board/{n}.pack',box.ASTC4,w,h,mesh.skin(a.tobytes(),w,h));print(n,w,h,f'{size/1e3:.0f} KB')
if '图' in sys.argv:sys.exit()                             # 只重做界面的图，不动头像和立绘
# 头像：立绘 2160 宽时，头在 (1080,610) 左右 640 见方；压在暗底上，切成圆
N=192;yy,xx=np.mgrid[0:N,0:N]+.5;out=M/'melee/board/face';out.mkdir(exist_ok=True)
ax,ay,bx,by,R=.42*N,.38*N,.5*N,.5*N,.62*N;dx,dy=bx-ax,by-ay;px,py=xx-ax,yy-ay;A=dx*dx+dy*dy-R*R;B=px*dx+py*dy;t=np.clip((B-np.sqrt(B*B-A*(px*px+py*py)))/A,0,1)[...,None]      # 亮处偏左上，到边上暗下去
back=np.array([.33,.24,.17])*255*(1-t)+np.array([.10,.07,.05])*255*t;disc=np.clip(N/2-1.3+.5-np.hypot(xx-N/2,yy-N/2),0,1)[...,None]
def head(f):
    a=Image.open(f).convert('RGBA');k=a.width/2160;x,y,r=1080*k,610*k,320*k;a=np.asarray(a.crop(tuple(round(v) for v in(x-r,y-r,x+r,y+r)))).astype(np.float32);a[...,:3]*=a[...,3:]/255      # 先乘透明度再缩，边上不发黑
    a=np.stack([np.asarray(Image.fromarray(a[...,c]).resize((N,N),Image.LANCZOS)) for c in range(4)],-1).clip(0,255);rgb=a[...,:3]+back*(1-a[...,3:]/255);z=np.rint(np.concatenate([rgb*disc,255*disc],-1).clip(0,255)).astype('u1')
    return box.write(out/f'{f.stem}.pack',box.ASTC4,N,N,mesh.skin(z.tobytes(),N,N))
from concurrent.futures import ThreadPoolExecutor as T
with T(6) as pool:size=list(pool.map(head,sorted((M/'ui/logbook/art/stand').glob('*.webp'))))
print('头像',len(size),f'{sum(size)/1e6:.1f} MB')
# 亮相的立绘：缩到 1440 宽，只留上头 960 行，最下面 90 行化开。乘过透明度，8×8 一块；画出来比原图大一点，不用逐级小图
half=M/'melee/board/stand';half.mkdir(exist_ok=True);W,H=1440,960;soft=np.clip((H-np.arange(H)-.5)/90,0,1)[:,None,None]
def stand(f):
    a=np.asarray(Image.open(f).convert('RGBA')).astype(np.float32);a=np.dstack([a[...,:3]*a[...,3:]/255,a[...,3]]);h=round(W*a.shape[0]/a.shape[1]);a=np.stack([np.asarray(Image.fromarray(a[...,c]).resize((W,h),Image.LANCZOS)) for c in range(4)],-1)[:H].clip(0,255)
    return box.write(half/f'{f.stem}.pack',box.ASTC8,W,H,[(0,0,0,W,H,box.astc(np.rint(a*soft).astype('u1'),8))])
with T(6) as pool:size=list(pool.map(stand,sorted((M/'ui/logbook/art/stand').glob('*.webp'))))
print('立绘',len(size),f'{sum(size)/1e6:.1f} MB')
