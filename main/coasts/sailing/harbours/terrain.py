"""Offline alignment of the project's 10 km Terrarium samples to the game bank.
See ../../reference/atlas/data/attribution.md. Do not derive channel depth here.
"""
from pathlib import Path
import numpy as np
from scipy.ndimage import gaussian_filter,map_coordinates
reference=Path(__file__).resolve().parents[2]/'reference/atlas'
class Foothills:
    def __init__(self):
        self.dem=np.load(reference/'elevation.npz')
        self.blends={}
        self.audit=[]
    def project(self,row,cos,sin,front):
        key,name,_,_,_,xs,ys,_,status=row
        if status!='参考港址':return None
        h=np.maximum(0,self.dem[name].astype('f'))
        assert h.shape==(121,121) and np.isfinite(h).all()
        # Resolve the inland half-plane from a fan rather than one summit.
        # The game's own shoreline tangent always wins at the berth.
        a=np.arange(72)*np.pi/36
        r=np.arange(6,57)[None,:]
        def sample(x,y):return map_coordinates(smooth,[60+y,60+x],order=1,mode='nearest')
        smooth=gaussian_filter(h,2.6)
        rays=sample(np.sin(a[:,None])*r,-np.cos(a[:,None])*r)
        weight=(np.log1p(rays)+1.7*(rays>3)).mean(axis=1)
        direction=a[np.argmax(sum(np.roll(weight,i) for i in range(-12,13)))]
        c,s=np.cos(direction),np.sin(direction)
        near=sample(np.arange(-10,11)[:,None]*c+s*np.arange(2,16),
                    np.arange(-10,11)[:,None]*s-c*np.arange(2,16))
        high=float(np.percentile(smooth,95))
        grade=float(np.clip(.011+.00119*np.percentile(near,72)+.00023*high,.011,.185))
        # Average adjacent samples into an existing land texel. A smooth
        # radial blend, accumulated before normalization, avoids port seams.
        y,x=np.mgrid[-7:8,-7:8]
        u=x*cos+y*sin;v=x*sin-y*cos-front/96.
        d=np.hypot(u,v)
        t=np.clip((6.6-d)/2.9,0.,1.)
        mix=t*t*(3-2*t)*.95
        smooth=gaussian_filter(h,4.1)
        envelope=sample((u*c+v*s)*9.,(u*s-v*c)*9.)
        target=3.+123.*(1.-np.exp(-envelope/245.))
        for j,k in zip(*np.where(mix>0)):
            pos=(int(ys)+y[j,k],(int(xs)+x[j,k])%2500)
            total,value=self.blends.get(pos,(0.,0.))
            self.blends[pos]=(total+mix[j,k],value+target[j,k]*mix[j,k])
        self.audit.append([key,name,round(high,1),round(np.degrees(direction)),round(grade,4)])
        return grade
