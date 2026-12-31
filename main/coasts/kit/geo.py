"""Transform chart units to a local, georeferenced terrain sample.
Use cached Terrarium tiles only. Fail explicitly on unmapped terrain."""
import math
import numpy as np
from scipy.ndimage import map_coordinates,gaussian_filter,median_filter
from PIL import Image
from base import REF
class Ground:
    def __init__(self,cfg):
        p=cfg['geo'];self.p=p
        self.control=np.array(cfg['shore'],float)
        assert np.all(np.diff(self.control[:,0])>0) and self.control[0,0]<=-660 and self.control[-1,0]>=660
        self.q=cfg['quayHeight']
        lat=math.radians(p['lat']);size=256*2**(11 if abs(p['lat'])<55 else 10)
        z=11 if abs(p['lat'])<55 else 10
        self.mx=40075016.686*math.cos(lat)/size
        self.u=(p['lon']+180)*size/360-.5
        self.v=(1-math.asinh(math.tan(lat))/math.pi)*size/2-.5
        theta=math.radians(p['heading']);self.c=math.cos(theta);self.s=math.sin(theta)
        xx,zz=np.meshgrid([-672,672],[0,737])
        u,v=self.uv(xx,zz)
        x0,y0=math.floor((u.min()-3)/256),math.floor((v.min()-3)/256)
        x1,y1=math.floor((u.max()+3)/256),math.floor((v.max()+3)/256)
        self.tiles=[]; self.dem=np.empty(((y1-y0+1)*256,(x1-x0+1)*256),dtype='f')
        for j in range(y0,y1+1):
            for i in range(x0,x1+1):
                f=REF/'atlas/data/tiles'/f'{z}-{i}-{j}.png'
                if not f.exists():
                    raise ValueError('缺高程瓦片 '+f.name+'，须补充数据或调整覆盖范围')
                self.tiles.append(f.name)
                a=np.asarray(Image.open(f),dtype='f')
                h=a[:,:,0]*256+a[:,:,1]+a[:,:,2]/256-32768
                self.dem[(j-y0)*256:(j-y0+1)*256,(i-x0)*256:(i-x0+1)*256]=h
        self.dem=gaussian_filter(median_filter(self.dem,size=3),.82)
        self.u-=x0*256;self.v-=y0*256
        print('Terrarium',self.tiles,'metres per sample',round(self.mx,2))
    def bank(self,x):return np.interp(x,*self.control.T)
    def uv(self,x,z):
        p=self.p
        a=(z-p['anchorZ'])*p['metresZ']
        a=a+np.maximum(0,z-287)*p['metresZ']*(p['distanceStretch']-1.)
        b=x*p['metresX']
        return self.u+(b*self.c+a*self.s)/self.mx,self.v-(a*self.c-b*self.s)/self.mx
    def height(self,x,z):
        u,v=self.uv(x,z)
        h=map_coordinates(self.dem,[v,u],order=1,mode='nearest')
        d=np.maximum(0,z-self.bank(x))
        ramp=np.clip((d-9)/42,0,1)
        return self.q+np.maximum(0,h-4)*self.p['vertical']*ramp*ramp*(3-2*ramp)+.012*np.maximum(d-10,0)
