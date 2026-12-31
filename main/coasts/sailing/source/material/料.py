"""料.py 原图目录 [出预览.png]：把实料图做成 assets/skins.rgba。十六层，1024 点铺 6.4 米，左右上下接得上。
通道同原来那份：R 明暗（1.0 存成 255/1.6），G 冷暖，BA 坡度。读它的地方一处不用改。"""
import sys;from pathlib import Path;import numpy as np;from PIL import Image
from scipy.ndimage import gaussian_filter,map_coordinates
SRC=Path(sys.argv[1]);HERE=Path(__file__).resolve().parent;N=1024
#      名字            明暗起伏 冷暖 凹凸 去掉大块深浅的半径
K={'0-pantile':(.25,.9,.85,150),'1-plain':(.23,.9,.6,150),'2-slate':(.22,.7,.6,150),'3-barrel':(.27,.9,.95,150),'4-east':(.25,.6,.85,150),'5-thatch':(.23,.7,.7,120),
   '6-plank':(.21,.8,.55,130),'7-rubble':(.24,.8,.95,170),'8-plaster':(.085,.6,.38,110),'9-cobble':(.25,.8,1.,170),'10-brick':(.20,.9,.7,170),'11-earth':(.17,.9,.6,120),
   '12-timber':(.20,.9,.6,110),'13-ashlar':(.13,.7,.6,110),'14-turf':(.26,1.,.9,120),'15-gravel':(.20,.8,.8,120)}
REP={'2-slate':(1,2),'6-plank':(1,2),'7-rubble':(2,2),'9-cobble':(2,2),'10-brick':(2,2),'14-turf':(2,2),'15-gravel':(2,2)}      # 实料图里的板和石头比真的大，横竖各铺几遍
def cut(e):
    """重叠带里误差最小的一条缝，返回每行左边让给前一块多少（软边 5 点）"""
    h,w=e.shape;c=e.copy()
    for y in range(1,h):p=np.pad(c[y-1],1,constant_values=1e9);c[y]+=np.minimum(np.minimum(p[:-2],p[1:-1]),p[2:])
    x=np.empty(h,int);x[-1]=c[-1].argmin()
    for y in range(h-2,-1,-1):a=max(0,x[y+1]-1);x[y]=a+c[y,a:x[y+1]+2].argmin()
    return np.clip((np.arange(w)[None]-x[:,None])/5+.5,0,1)
def wrap(a):
    """左右接上：在一段范围里找最合拍的重叠宽度，再沿误差最小的缝拼。规整的瓦垄靠这一步对齐"""
    h,w=a.shape[:2];g=gaussian_filter(a.mean(2),1.2);best=min(range(70,240,2),key=lambda o:((g[:,:o]-g[:,w-o:])**2).mean()*(1+.0006*o))
    L,Rr=a[:,:best],a[:,w-best:];m=cut(((L-Rr)**2).sum(2))[...,None]
    return np.concatenate([Rr*(1-m)+L*m,a[:,best:w-best]],1)
def make(k,name):
    amp,hot,bump,flat=K[name];a=np.asarray(Image.open(next(SRC.glob(name+'.*'))).convert('RGB'),np.float32)/255
    a=wrap(a);a=wrap(a.transpose(1,0,2)).transpose(1,0,2);size=a.shape[:2]
    nx,ny=REP.get(name,(1,1));t=np.asarray(Image.fromarray((a*255).astype('u1')).resize((N//nx,N//ny),Image.LANCZOS),np.float32)/255
    a=np.concatenate([np.roll(np.tile(t,(1,nx,1)),0 if nx>1 else 389*j,1) for j in range(ny)])**2.2
    l=a@np.array((.30,.59,.11),'f');wide=gaussian_filter(l,flat,mode='wrap');l=l/wide**.9;l=l/l.mean()
    q=np.log(np.clip(l,.05,4));q=(q-q.mean())/q.std();q=np.where(q<0,-2.6*np.tanh(-q/2.6),2.2*np.tanh(q/2.2));light=np.exp(q*amp);light/=light.mean()
    w=np.log((a[...,0]+.02)/(a[...,2]+.02));w-=gaussian_filter(w,flat*1.6,mode='wrap');w/=w.std()+1e-6;hue=np.clip(w*.42*hot,-1.4,1.4)
    # 缝暗、面亮：细的取明暗，粗的取糊开以后的明暗，合成高低
    h=.55*gaussian_filter(q,1.,mode='wrap')+1.1*gaussian_filter(q,3.5,mode='wrap')+1.3*gaussian_filter(q,9,mode='wrap')
    slope=lambda ax:np.clip(.5+bump*.30*(np.roll(h,1,ax)-np.roll(h,-1,ax)),0,1)
    out=np.rint(255*np.clip(np.dstack([light/1.6,.5+.3*hue,slope(1),slope(0)]),0,1)).astype('u1')
    edge=lambda b:(np.abs(b[:,0]-b[:,-1]).mean()/np.abs(np.diff(b,axis=1)).mean());print(name,'拼后',size,'明暗',light.std().round(3),'接缝比里头',edge(light).round(2),edge(light.T).round(2));return out
if __name__=='__main__':
    A=np.stack([make(i,n) for i,n in enumerate(K)]);(HERE.parents[1]/'assets/skins.rgba').write_bytes(A.tobytes())
    if len(sys.argv)>2:
        tint=np.array([(.60,.30,.21),(.55,.29,.21),(.40,.40,.41),(.66,.34,.24),(.33,.34,.35),(.62,.52,.33),(.52,.40,.28),(.62,.58,.50),(.88,.84,.76),(.50,.46,.40),(.58,.32,.24),(.52,.42,.30),(.50,.40,.29),(.60,.57,.50),(.36,.40,.21),(.54,.47,.37)],'f')
        o=Image.new('RGB',(4*512,4*512))
        for i in range(16):t=np.tile(A[i],(2,2,1))[256:1792,256:1792].astype('f')/255;c=tint[i]*t[...,:1]*1.6*(1+np.array((.30,.03,-.26))*(t[...,1:2]-.5));o.paste(Image.fromarray((np.clip(c,0,1)**(1/1.6)*255).astype('u1')).resize((508,508),Image.LANCZOS),((i%4)*512,(i//4)*512))
        o.save(sys.argv[2])
