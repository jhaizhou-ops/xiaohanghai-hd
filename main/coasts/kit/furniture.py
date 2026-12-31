"""Shared shoreline assembly. City-specific art stays in cities/<ID>."""
from math import cos,sin,pi,hypot,atan2
from collections import Counter
import numpy as np
from scipy.ndimage import gaussian_filter
class Furnish:
    def __init__(self,ctx):
        self.ctx=ctx
        self.stats=Counter()
        self.paths=[];self.contacts=[];self.walks=[]
    def __getattr__(self,name):return self.ctx[name]
    def path(self,x,z,u,v,width=1.35):
        self.paths.append((x,z,u,v,width))
    def hard_edge(self,x,z,w,d):
        # Add a rectangular projecting solid to the water-distance field.
        X=self.X;Z=self.Z
        j,i=round(z*2),round((x+512)*2)
        reg=np.s_[max(0,j-int(d)-64):j+int(d)+65,max(0,i-int(w)-64):i+int(w)+65]
        r=np.abs(X[reg]-x)-w*.5;s=np.abs(Z[reg]-z)-d*.5
        self.D[reg]=np.minimum(self.D[reg],np.hypot(np.maximum(r,0),np.maximum(s,0))+np.minimum(np.maximum(r,s),0))
    def quay(self):
        for x in range(-660,660,4):
            a,b=self.bank(x),self.bank(x+4);h=self.cfg['quayHeight']
            self.face([(x,-4,a),(x,h,a),(x+4,h,b),(x+4,-4,b)],self.stone,23)
            self.box(x+2,(a+b)*.5,hypot(4,b-a)+.015,.57,h-.18,h+.12,self.limestone,24,atan2(b-a,4))
        for x in self.cfg['stairs']:
            z=self.bank(x);h=self.cfg['quayHeight'];w=4.28
            self.wharf.steps.append((x,z,w))
            for k in range(11):
                top=h+.058-.185*k
                self.box(x,z-k*.393,w,.403,-1.24,top,self.limestone,23)
                for sign in (-1,1):self.box(x+sign*w*.5,z-k*.393,.293,.418,-1.36,top+.316,self.stone,23)
            self.hard_edge(x,z-1.914,w+.2,4.12)
        for x,d,w in self.cfg['piers']:
            z=self.bank(x);h=self.cfg['quayHeight']-.212
            self.wharf.piers.append((x,z,w,d))
            self.box(x,z-d/2,w,d+.38,h-.393,h-.075,self.timber,27)
            for i in range(round(d/.55)):
                step=d/round(d/.55)
                self.box(x,z-(i+.5)*step,w+.071,step-.011,h-.101,h,self.tint(self.wharf.pine,self.U(.67,1.07)),27)
            for s in (-1,1):
                a=x+s*w*.43
                for j in range(5):
                    v=z-d*.25*j
                    self.pole(a,v,-1.26,3.39,.223)
                    self.box(a,v,.254,.263,1.894,1.986,self.wharf.hemp,27)
                    if j:self.wharf.beam((a,.108,v),(a,h-.12,v+d*.25),.129,self.timber,27,True)
        self.stats['piers']=len(self.wharf.piers)
    def tree(self,x,z,h,slim=False):
        g=self.rand;y=self.at(x,z)-.23
        shade=g.choice([(.123,.196,.082),(.156,.251,.117),(.096,.177,.104),(.242,.304,.117)])
        if z<257:self.pole(x,z,y-.5,h*.63,.212)
        for k in range(2 if slim else 4):
            index=g.randrange(12,16) if slim else g.randrange(12)
            u=x+(0 if slim else h*.22*cos(k*2.399));w=h*(.526 if slim else g.uniform(.72,1.04))
            a=y+h*(.06 if slim else g.uniform(.173,.381))
            r=g.uniform(-.586,.62);m=g.uniform(.74,1.08)
            pts=[];uv=[]
            for p,q in [(0,0),(1,0),(1,1),(0,1)]:
                pts.append((u+(p-.5)*w*cos(r)+q*.205,a+h*q*(.969 if slim else .76),z+(p-.5)*w*sin(r)+.35*k))
                uv.append(((index%4+.012+.976*p)*.25,(index//4+.012+.976*(1-q))*.25,m))
            self.face(pts,shade,9,uv)
        self.stats['trees']+=1
    def person(self,x,z,walk=False,load=False,trade=0,heading=0,y=None):
        if y is None:y=self.at(x,z)
        if walk:
            strip=[(x+t,z) for t in np.linspace(-2.48,2.48,40)]
            assert min(v-self.bank(u) for u,v in strip)>.61
            assert max(abs(y-self.at(u,v)) for u,v in strip)<.11
            self.walks.append((x,z))
        g=self.rand
        coat=g.choice([(.107,.196,.267),(.172,.177,.151),(.714,.611,.394),(.499,.133,.082),(.699,.732,.652),(.247,.333,.317)])
        self.ensemble.person(x,y-.006,z,g.uniform(.824,.932),heading,0,walk,load,trade,(.652,.395,.227),coat,(.317,.182,.103),g.random()<.193,(.782,.583,.316))
        self.contacts.append((x,z,.29))
    def finish(self):
        # Surface marks and contact shadows remain a single map.
        z,x=np.mgrid[108:364:.5,-256:256:.5].astype('f');z+=.25;x+=.25
        d=z-self.bank(x);paved=np.clip((14-d)*.5,0,1)
        wheel=np.zeros_like(x);joint=np.exp(-((d-.64)*3.31)**2);ao=np.zeros_like(x)
        for a,b,c,e,r in self.paths:
            reg=np.s_[max(0,int((min(b,e)-108-r-1)*2)):int((max(b,e)-107+r)*2),max(0,int((min(a,c)+255-r)*2)):int((max(a,c)+257+r)*2)]
            u,v=c-a,e-b
            t=np.clip(((x[reg]-a)*u+(z[reg]-b)*v)/(u*u+v*v+1e-6),0,1)
            dist=np.hypot(x[reg]-a-t*u,z[reg]-b-t*v)
            paved[reg]=np.maximum(paved[reg],np.clip((r-dist)*3+.5,0,1))
            wheel[reg]=np.maximum(wheel[reg],np.exp(-((dist-.61)*3.15)**2))
        for a,b,r in self.contacts:
            i,j=round((a+256)*2),round((b-108)*2)
            if 6<i<1018 and 6<j<506:
                box=np.s_[j-6:j+7,i-6:i+7]
                ao[box]=np.maximum(ao[box],np.exp(-((x[box]-a)**2+(z[box]-b)**2)/(r*r)))
        np.clip(255*np.stack([gaussian_filter(paved,.49),wheel,joint,gaussian_filter(ao,.52)],-1),0,255).astype('u1').tofile(self.base/'streets.rgba')
        people=np.array(self.ensemble.actors,'<f4')
        assert people.shape[1]==28 and 0<len(people)<=256 and np.isfinite(people).all()
        people.tofile(self.base/'people.bin')
        self.stats.update(people=len(people),walkers=len(self.walks))
        print('city counts',dict(self.stats))
