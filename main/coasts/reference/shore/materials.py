"""Canopy atlas. Rock materials are built in lithology.py."""
import numpy as np
import random
from pathlib import Path
root=Path(__file__).resolve().parent
sz=1024
def ramp(t):return np.clip(t,0,1)
# 16 variations of illuminated foliage clusters. Pack coverage, needle
# highlights, self-shading and branch cores. Store premultiplied values.
random.seed(1191)
U=random.uniform
atlas=np.zeros((sz,sz,4),'f')
for variation in range(16):
    m=256
    buf=np.zeros((m,m,4),'f')
    Z=np.full((m,m),-1e4,'f')
    def tuft(x,y,z,w,h,gain,twig=0):
        x0,x1=max(int(x-w),0),min(256,int(x+w+1))
        y0,y1=max(int(y-h),0),min(256,int(y+h+1))
        if x1<=x0 or y1<=y0:return
        j,i=np.ogrid[y0:y1,x0:x1]
        a,b=(i-x)/w,(j-y)/h
        r=a*a+b*b
        depth=z+np.sqrt(np.maximum(0,1-r))*w
        dz=Z[y0:y1,x0:x1];pixels=buf[y0:y1,x0:x1]
        take=(r<1)&(depth>dz)
        dz[take]=depth[take]
        light=gain*(.88-.21*b+.18*a)
        pixels[take,0]=light[take];pixels[take,1]=np.broadcast_to(.5+a*.42,r.shape)[take]
        pixels[take,2]=twig;pixels[take,3]=1.
    # Radiating boughs and short sprays leave gaps between tiers.
    spire=variation>=12
    from math import sin,cos,pi
    def limb(A,B,w):
        x,y=A;u,v=B
        n=max(2,int(np.hypot(x-u,y-v)/max(w,1)))
        for t in np.linspace(0,1,n):
            tuft(x+t*(u-x),y+t*(v-y),-69,w,w,.1,1)
    if spire:
        limb((128,248),(134,14),3.3)
    else:
        limb((124,232),(132,126),3.2)
    for k in range(34 if spire else 18):
        if spire:
            t=k/34
            base=(128+t*6,218-t*194)
            end=(base[0]+(-1 if k%2 else 1)*(1.-t*.92)*U(49,98),base[1]+U(-18,17))
        else:
            angle=(k+.6)*pi/17.9
            span=U(.71,1.06)
            base=(127+U(-6,6),U(138,183))
            end=(126+cos(angle)*92*span,151-sin(angle)*94*span+U(-18,18))
        limb(base,end,1.92)
        for q in range(6):
            t=U(.43,1.09)
            X=base[0]+t*(end[0]-base[0])+U(-13,13)
            Y=base[1]+t*(end[1]-base[1])+U(-20,8)
            z=U(0,61)
            gain=U(.44,1.1)*(.76-.0029*(Y-110))
            for j in range(6):
                A,B=U(-14,14),U(-10,10)
                L=gain*U(.6,1.26)
                tuft(X+A,Y+B,z,7.8,6.6,L*.78)
                for q in range(9):
                    tuft(X+A+U(-9,9),Y+B+U(-7,7),z+8,U(1.3,4.1),U(1.32,3.47),L*U(.64,1.29))
    buf*=ramp((np.minimum.reduce([np.arange(m),np.arange(m)[::-1]])[:,None]-2)/8)[:,:,None]
    buf*=ramp((np.minimum.reduce([np.arange(m),np.arange(m)[::-1]])[None,:]-2)/8)[:,:,None]
    r,c=divmod(variation,4)
    atlas[r*m:(r+1)*m,c*m:(c+1)*m]=buf
(ramp(atlas)*255).astype('u1').tofile(root/'needles.rgba')
