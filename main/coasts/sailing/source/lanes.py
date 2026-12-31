"""Bake plan-view courtyard, lane, plinth and paving masks. No runtime street search."""
from pathlib import Path
from PIL import Image, ImageDraw
import numpy as np
from scipy.ndimage import distance_transform_edt,gaussian_filter
import growth
root=Path(__file__).resolve().parents[1]/'assets'
sites=np.fromfile(root/'districts.idx','<f4').reshape(-1,12)
lots=np.fromfile(root/'districts.bin','<f4').reshape(-1,12)
wings=np.fromfile(root/'district-wings.bin','<f4').reshape(-1,4)
def bake(slot):
    i,stage=growth.entry(slot)                              # 正本以后是会长大的城的各档
    base=int(sites[slot,8]);n=int(sites[slot,9])
    if not n:return np.zeros((128,128,4),'u1')
    core,l,r,tag=wings[slot]
    halfwidth=256 if core else 128
    y,x=np.mgrid[:256,:2*halfwidth];x=x-halfwidth+.5
    houses=Image.new('L',(2*halfwidth,256))
    d=ImageDraw.Draw(houses)
    for b in lots[base:base+n]:
        kind=int(b[-1].view('u4'))%16
        if kind==4 or (b[-1].view("I")&0x340000)==0x340000 or (b[-1].view("I")&0x10000) or (b[2]<.6 and b[3]<.6):continue
        u,v,w,z=b[:4];c,s=np.cos(b[7]),np.sin(b[7])
        d.polygon([(halfwidth+u+c*a*w-s*t*z,v+s*a*w+c*t*z) for a,t in [(-.45,-.43),(.45,-.43),(.45,.43),(-.45,.43)]],fill=255)
    dist=distance_transform_edt(np.array(houses)==0)
    # Follow the waterfront across the fronts, inland in the open passages.
    _,_,f,k,half,depth,_,_,_,_,bend,shift=sites[slot]
    radius=core or half
    a=np.clip(1.-abs(x-shift)/(.51*radius),0,1)
    t=np.maximum(0,abs(x)-radius)
    along=y-(f+k*np.minimum(abs(x),radius)**2+a*a*(3-2*a)*bend+t*np.where(x<0,l,r)+3.65*np.sin(.069*t)*np.minimum(1,t/22))
    # Route the quayside path to actual pier heads. The dark strips
    # below walls use projected yard space and ignore elevated trim.
    rng=np.random.default_rng(191071+71*i)
    def patch(sx,sy):
        m=gaussian_filter(rng.standard_normal(y.shape).astype('f'),(sy,sx),mode='reflect')
        return np.clip(m/max(.001,m.std()),-2.,2.)
    washes=patch(8,5)
    fines=patch(1.5,1.5)
    gradient=patch(16,12)
    landing=np.zeros_like(y,dtype='f')
    for b in lots[base:base+n]:
        if b[-1].view('I')%16!=4 or b[3]<5.8:continue
        # Limit exponentiation to a small local patch around the landing.
        u=int(b[0]+halfwidth)
        region=slice(max(0,u-14),min(2*halfwidth,u+15))
        xx=x[:,region]-b[0]
        zz=along[:,region]
        hub=np.exp(-((xx-.19*zz)/4.8)**2-((zz-7.2)/8.6)**2)
        landing[:,region]=np.maximum(landing[:,region],hub)
    worn=np.exp(-((along-5.2-.58*gradient-.38*washes)/(2.5+.36*gradient))**2)
    cross=np.exp(-((along-27.-4*np.sin(x*.052)) / 2.6)**2)
    interior=gaussian_filter((dist>1.25).astype('f'),1.05)
    streets=np.maximum(landing,np.maximum(worn,.72*cross))
    side=Image.new('L',(2*halfwidth,256));p=ImageDraw.Draw(side)
    for start in np.arange(-.74*half,.83*half,24):
        u=start+halfwidth
        line=[]
        for j in range(int(f+5),min(255,int(f+depth)),2):
            choices=np.arange(max(0,int(u)-3),min(2*halfwidth,int(u)+4))
            score=np.minimum(3.,dist[j,choices])-.16*abs(choices-u)-.067*abs(choices-halfwidth-start)
            u=int(choices[score.argmax()])
            line.append((u,j))
        if len(line)>1:p.line(line,fill=255,width=3)
    inland=gaussian_filter(np.asarray(side,dtype='f')/255,1.04)
    streets=np.maximum(streets,inland)*np.clip(dist*.95,0,1)
    yards=np.clip((dist-1.8+.42*washes)/4.3,0,1)*(1.-streets)*interior
    plinth=.67*np.exp(-.71*dist)+.33*np.exp(-.206*dist)
    wear=.48+.12*gradient+.17*washes+.081*fines+.12*landing
    if stage<2 or i>=97 and i not in (99,101,110,114,117):
        # A beach landing is a footpath, not a paved street across the bay.
        streets=(.26*worn+.47*inland)*np.exp(-dist/9.5)*np.clip(dist,0,1)
    streets*=np.clip(.85+.14*fines+.11*washes,.58,1.)
    masks=np.dstack([plinth,streets,yards,wear])
    return np.uint8(255*np.clip(masks.reshape(128,2,128,halfwidth//64,4).mean((1,3)),0,1))
if __name__=='__main__':
    target=root/'district-lanes.rgba'
    tmp=target.with_suffix('.pending')
    tmp.write_bytes(b''.join(bake(i).tobytes() for i in range(len(sites))))
    tmp.replace(target)
