"""Infill small dead ends inside established blocks. Work on a plan mask
during chart baking. Keep the river road, stairs and cross-street axes open."""
import numpy as np
from scipy.ndimage import distance_transform_edt,maximum_filter
from scipy.spatial import cKDTree
from PIL import Image,ImageDraw
from math import sin,cos,hypot,atan2
from random import Random

def build(env,district):
    bank,at,reserve,face,box,rect,tint=[env[k] for k in ('bank','at','reserve','face','box','rect','tint')]
    mask=Image.new('L',(1921,865))
    ink=ImageDraw.Draw(mask)
    def xy(a,b):return (round((a+240)*4),round((b-112)*4))
    for x,z,hw,hd in env['blocks']:
        ink.rectangle([xy(x-hw,z-hd),xy(x+hw,z+hd)],fill=1)
    for line,width in district.roads:
        ink.line([xy(a,b) for a,b in line],fill=1,width=max(5,round(6.1*width)),joint='curve')
    for x,z in district.green:
        ink.ellipse([xy(x-1.27,z-1.27),xy(x+1.27,z+1.27)],fill=1)
    # Keep the castle approach, the stepped cathedral axis, the palace
    # precinct and the quayside free of these small satellite buildings.
    ink.rectangle([xy(47,245),xy(102,309)],1)
    ink.rectangle([xy(54,161),xy(68,217)],1)
    ink.rectangle([xy(-42,120),xy(30,208)],1)
    j,i=np.indices(mask.size[::-1],dtype='f')
    X=i*.25-240;Z=j*.25+112
    D=Z-bank(X)
    closed=(np.asarray(mask)>0)|(D<7.3)|(D>128)|(abs(X)>215)|(Z>318)
    radius=distance_transform_edt(~closed)*.25
    peak=(radius>=1.502)&(radius==maximum_filter(radius,11))
    points=np.column_stack((X[peak],Z[peak]))
    tree=cKDTree(np.asarray(district.plots)[:,:2])
    prior=[];g=Random(23567);U=g.uniform;pick=g.choice
    out=[0,0,0];tightest=1e3
    sizes=radius[peak]
    for idx in np.argsort(-sizes,kind='stable'):
        x,z=map(float,points[idx]);r0=sizes[idx]
        ds,ids=tree.query((x,z),k=3)
        if ds[0]>9.1 or ds[2]>14.1:continue
        r=float(district.plots[ids[0]][4])
        r=min(.72,max(-.72,r+U(-.048,.048)))
        d=min(4.8,1.37*r0);w=min(6.65,1.81*r0)
        # Footprint plus roof overhang, tested against both roads and roofs.
        col,row=xy(x,z)
        sl=np.s_[row-21:row+22,col-21:col+22]
        u=(X[sl]-x)*cos(r)+(Z[sl]-z)*sin(r)
        v=(Z[sl]-z)*cos(r)-(X[sl]-x)*sin(r)
        for step in range(6):
            roof=(abs(u)<=w/2+.235)&(abs(v)<=d/2+.235)
            if not np.any(closed[sl]&roof):break
            w*=.92;d*=.934
        else:continue
        if w<2.34 or d<1.86:continue
        rad=hypot(w/2,d/2)+.14
        if any(hypot(x-a,z-b)<rad+t+.46 for a,b,t in prior):continue
        heights=[at(a,b) for a,_,b in rect(x,z,w,d,0,r)]
        if max(heights)-min(heights)>1.83:continue
        n=pick([1,2,2,3]) if w>3.47 else pick([1,1,2])
        if z-bank(x)<15:n=min(2,n)
        if n==1 and min(ds)>6.2:continue
        base=float(np.median(heights))+.124
        top=base+U(1.18,1.51)*n
        wash=pick([(.807,.722,.554),(.734,.588,.413),(.665,.619,.497),(.879,.788,.621),(.738,.526,.353)])
        clay=pick([(.451,.175,.092),(.362,.145,.083),(.624,.268,.144),(.483,.262,.177)])
        prior.append((x,z,rad));out[n-1]+=1
        tightest=min(tightest,radius[sl][roof].min())
        reserve(x,z,w*abs(cos(r))+d*abs(sin(r)),d*abs(cos(r))+w*abs(sin(r)))
        box(x,z,w,d,min(heights)-.53,base,(.406,.332,.234),23,r,cap=False)
        box(x,z,w,d,base,top,wash,20,r,n,cap=False)
        def p(a,b,c):
            return (x+a*cos(r)-c*sin(r),b,z+c*cos(r)+a*sin(r))
        depth=d/2+.119
        left=-w/2-.114;right=w/2+.114
        y=top+min(w,d)*U(.237,.384)
        ridge=U(-.122,.113)*d
        a,b=p(left,y,ridge),p(right,y+.064,ridge)
        nearL,nearR=p(left,top,-depth),p(right,top,-depth)
        backL,backR=p(left,top,depth),p(right,top,depth)
        face([nearL,a,b,nearR],clay,21)
        face([backR,b,a,backL],clay,21)
        face([nearR,b,backR],wash)
        face([backL,a,nearL],wash)
        face([nearL,nearR,p(right,top-.14,-depth),p(left,top-.14,-depth)],(.244,.139,.078),39)
        if len(prior)>=155:break
    assert tightest>0 and len(prior)>0
    print('street infill by floors',out,'roof setback min cells',round(4*tightest,2))
