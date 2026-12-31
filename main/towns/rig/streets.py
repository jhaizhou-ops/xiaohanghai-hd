from pathlib import Path
import sys,os,math,json
import numpy as np
from PIL import Image,ImageFilter,ImageDraw,ImageFont
from scipy.interpolate import CubicSpline
from scipy.ndimage import gaussian_filter1d
R=Path(__file__).resolve().parent
L=R/'lisbon'
sys.path.insert(0,str(R.parent/'tools'))
fps=60
V=1.285
F=1400.;H=1.7/.157
def project(a):
    x,y,z=np.moveaxis(np.asarray(a),-1,0)
    return np.stack([960-F*x/y,480-F*(H-z)/y],-1)
def toground(x,y):
    return [(x-960)*H/(y-480),-F*H/(y-480),0]
def unit(d):
    return d/(np.linalg.norm(d,axis=-1,keepdims=True)+1e-12)
def right(f):return np.array([-f[1],f[0],0])
class Road:
    def __init__(self,p):
        pts=np.array([toground(*a) for a in p])
        lens=lambda pts:np.r_[0,np.cumsum(np.linalg.norm(np.diff(pts,axis=0),axis=1))]
        u=lens(pts)
        pts=CubicSpline(u,pts,bc_type='natural')(np.linspace(0,u[-1],600))
        s=lens(pts)
        self.p=CubicSpline(s,pts)
        self.length=s[-1]
        self.n=int(np.ceil(self.length*fps/V))
    def forward(self,s):return unit(self.p(s+.20)-self.p(s-.20))
roads=[Road([(1381,918),(1280,916),(1204,916),(1153,922),(1121,940),(1108,974),(1112,1035),(1115,1064)]),
       Road([(1129,990),(1098,922),(1057,880),(1002,845),(935,821),(849,800)])]
N=sum(r.n for r in roads)
def which(i):
    r,j=(roads[0],i) if i<roads[0].n else (roads[1],i-roads[0].n)
    return r,j*V/fps
def scene():
    plate=Image.open(L/'t012_empty.png').convert('RGBA')
    st=json.load(open(L/'statics012.json'))
    for j in [8,16,9,0,1]:
        ss=st[j];im=Image.open(L/ss['sprite']).convert('RGBA')
        x,y=ss['x'],ss['y']
        sha=Image.new('RGBA',(82,30))
        ImageDraw.Draw(sha).ellipse((18,10,63,20),fill=(63,65,69,82))
        plate.alpha_composite(sha.filter(ImageFilter.GaussianBlur(4)),(round(x-36),round(y-16)))
        plate.alpha_composite(im,(round(x-im.width/2),round(y-im.height)))
    return plate
if __name__=='__main__':
 for r in roads:
    print(r.length,r.n)
    for i in range(0,r.n,60):
        s=i*V/fps; print(i,project(r.p(s)).round(1),r.forward(s).round(2))
