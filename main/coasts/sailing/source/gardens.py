"""Choose planting pockets behind inhabited fronts, retaining sight lines to the quay."""
from pathlib import Path
import csv
import numpy as np
import growth

base=Path(__file__).parent
defs=list(csv.DictReader((base/'ports1700.tsv').open(),delimiter='\t'))
assets=base.parent/'assets'
plans=np.fromfile(assets/'districts.idx','<f').reshape(-1,12)
wings=np.fromfile(assets/'district-wings.bin','<f').reshape(-1,4)
lanes=np.fromfile(assets/'district-lanes.rgba','u1').reshape(len(plans),128,128,4)
lots=np.fromfile(assets/'districts.bin','<f').reshape(-1,12)
out=np.zeros((len(plans),128,4),dtype='<f')
def plant(v_):
    i,stage=growth.entry(v_)
    _,_,front,k,span,depth,_,_,start,count,bend,shift=plans[v_]
    if not count:return
    core,l,r,_=wings[v_]
    m=256 if core else 128
    radius=core or span
    rng=np.random.default_rng(i*12373+1701)
    fabric={99:12,101:5,110:5,114:19,117:13}.get(i) if i>=97 else int(defs[i]['main'])
    if not fabric:return
    dry=fabric in [8,9,10] or i in [31,32,77]
    tropical=fabric in [11,13,14,20] or i in [43,49,56,60,61,62,63,64,68,69,71,72,75,89,96]
    # Preserve the open basins, processional approaches and seaward sight lines.
    target=9 if i==18 else 14 if dry else 84 if tropical else 110 if fabric==7 else 96 if fabric in [15,16,17] else 60
    if i in (66,72,74,77,87,114):target=min(target,9 if i!=77 else 3)
    blocks=lots[int(start):int(start+count)]
    blocks=blocks[(blocks[:,11].view('<u4')&0x340000)!=0x340000]                       # 码头上的货和人不算房子
    a,b,w,d=blocks[:,:4].T
    c=np.cos(blocks[:,7]);s=np.sin(blocks[:,7])
    iy,ix=np.nonzero((lanes[v_,:,:,1]<84)&(lanes[v_,:,:,0]<130))
    u=(ix+.5)*m/64-m
    v=iy*2+1
    t=np.maximum(0,abs(u)-radius)
    z=np.clip(1-abs(u-shift)/(.51*radius),0,1)
    inland=v-front-k*np.minimum(abs(u),radius)**2-z*z*(3-2*z)*bend-t*np.where(u<0,l,r)-3.65*np.sin(.069*t)*np.minimum(1,t/22)
    eligible=(abs(u)<min(m,span)-4)&(inland>12)&(inland<min(depth+5,178))
    if i==18:eligible&=(abs(u)>85)&(inland>55)
    if i==27:eligible&=(abs(u)>36)|(inland>66)
    if i==48:eligible&=(abs(u)>31)|(inland>38)
    if i in [54,58,59,95]:eligible&=(abs(u)>23)|(inland>51)
    # Each grove follows a shared moisture pattern rather than a regular grid.
    score=rng.random(len(u))+.23*np.sin(.117*u+.18*v)+.24*np.cos(.073*u-.15*v)+.36*lanes[v_,iy,ix,2]/255
    chosen=0
    for j in np.argsort(-score):
        if not eligible[j]:continue
        x,y=u[j],v[j]
        dx=x-a;dz=y-b
        dist=np.hypot(np.maximum(0,abs(dx*c+dz*s)-w*.5),np.maximum(0,abs(dz*c-dx*s)-d*.5)).min()
        if dist<1.3 or dist>10.5:continue
        h=min(dist*2.23,(4.1+6.4*rng.random())*(.74 if dry else 1. if tropical else .88))
        out[v_,chosen]=x,y,h,rng.random()
        chosen+=1
        if chosen==target:break
        eligible&=(u-x)**2+(v-y)**2>(3.5+.34*h)**2
    print(i,chosen)
for i in range(len(plans)):plant(i)
dest=assets/'district-gardens.bin'
tmp=dest.with_suffix('.pending')
tmp.write_bytes(out.tobytes())
tmp.replace(dest)
