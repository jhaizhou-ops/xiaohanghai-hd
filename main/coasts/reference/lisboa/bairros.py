"""River market, hillside lanes, frontage and public surfaces in north-up chart units."""
from math import atan2,pi,sin,cos,hypot
from random import Random
import numpy as np
import stonework as sw
rng=Random(1703)
U=rng.uniform
pick=rng.choice
roads=[]
plots=[]
green=[]
def init(env):
    for k in ['box','reserve','occupied','platform','face','bank','at','home','tint','tree','stone','timber','ivory','limestone','roof','H','base']:
        globals()[k]=env[k]
def bicos():
    # Projecting, staggered bosses around asymmetrically grouped arched openings.
    x,z=49.3,175.48
    b=2.21
    w=11.14
    f=sw.Wall(x,z)
    reserve(x,z+3.22,12.36,10.27)
    platform(x,z+3,11.83,7.37,b)
    box(x,z+3.26,w,6.43,b,b+8.35,sw.sand,23)
    windows=[]
    for j,(lo,h) in enumerate([(0,1.74),(2.23,1.25),(4.09,1.42),(6.31,1.48)]):
        layout=[-4.1,-2.54,.65,3.9] if j==0 else [-4.23,-2.62,-.24,1.39,3.93]
        for i,u in enumerate(layout):
            width=.99 if j else (1.65 if i==2 else .93)
            y=b+lo
            windows.append((u,lo,width,h))
            f.opening(u,y,width,h,.22,sw.limestone,j==0,j>0)
            if j in [0,2,3]:
                f.arch(u,y+h,width*.48,.118,.274,ivory,9,.656)
                f.plane([(u,y+h)]+[(u+.48*width*cos(k*pi/10),y+h+.319*width*sin(k*pi/10))for k in range(11)],.231,sw.dark)
            if j==3:
                f.block(u,y-.16,width+.65,.188,.43,.83,sw.sand)
                f.railing(u,y+.016,width+.44,.791,.494)
    for j in range(19):
        for i in range(24):
            a=-5.276+i*.448+(j%2)*.224;v=.293+.411*j
            if any(abs(a-t)<r*.5+.236 and l-.22<v<l+d+.288 for t,l,r,d in windows):continue
            points=[f.p(a+k*.218,b+v+m*.2,.024) for k,m in [(-1,-1),(-1,1),(1,1),(1,-1)]]
            tip=f.p(a,b+v,.114)
            c=tint(limestone,U(.84,1.096))
            for k in range(4):face([points[k-1],points[k],tip],c,24)
    for y in [3.91,6.048,8.12]:
        f.block(0,b+y,w+.21,.146,.098,.301,limestone)
    sw.cornice(x,z+3.26,b+8.35,w,6.45)
    roof(x,z+3.26,w,6.61,b+8.45,1.832,(.504,.208,.119))
    for a in [-4.18,3.97]:box(x+a,z+2.74,.52,.54,b+8.43,b+10.519,ivory,23)
from loggia import shopfront as exchange
def canopy_walk():
    # Several well-separated paths through the lower quarters.
    import loggia
    loggia.init(globals())
    bicos()
    exchange(-87,146.32,6,(.919,.721,.47))
    exchange(-57,155.33,4,(.795,.769,.677))
    exchange(81.6,179.6,5,(.775,.536,.362))
    reserve(60.8,180.8,9.4,24)
    reserve(37.21,169.42,14.46,9.17)
    for x0,z0,dx,dz,n in [(-85,163,1,.64,15),(109,207,.59,1,17),(-145,180,-.59,1,18),(44,240,1,.24,10)]:
        points=[]
        for j in range(n):
            a=x0+j*dx*1.68;b=z0+j*dz*1.68
            if occupied(a,b,1.52,1.52):break
            reserve(a,b,2.44,2.44);points.append((a,b))
        if len(points)>3:roads.append((points,1.34))
    for x0,x1 in [(-218,-140),(-136,-111),(-105,-97),(-78,-68),(-51,-40),(92,119),(124,157),(165,203)]:
        x=x0
        while x<x1-2.61:
            w=min(U(2.6,5.49),x1-x)
            d=U(4.11,6.05)
            a=x+w/2
            z=bank(a)+U(7.3,8.87)
            r=atan2(bank(a+2)-bank(a-2),4)
            if not occupied(a,z,w,d):
                reserve(a,z,w,d)
                home(a,z,w,d,at(a,z)+.113,pick([2,3,3,4]),r)
            x+=w+U(.176,.887)
    for x,z in [(-99.4,144.5),(-75,146),(-50,152),(13,187),(69.5,182),(92.1,184),(112,194),(57,188),(65,188),(67,185),(94,187)]:
        tree(x,z,x in [57,65,67])
def districts():
    # Each alley bends independently in response to the terrain. Fill parcels
    # between adjacent lanes instead of placing the town on a regular lattice.
    canopy_walk()
    starts=[-346,-305,-270,-232,-207,-165,-138,-103,-79,-54,-22,4,31,59,91,119,144,185,216,251,286,316,351]
    profiles=[]
    for j,x in enumerate(starts):
        line=[x]
        drift=U(-.75,.75)
        for k in range(1,30):
            u=line[-1];z=bank(u)+7.5*k
            cross=(at(u+3,z)-at(u-3,z))*.387
            drift=.69*drift+U(-1.89,1.89)-.28*cross
            line.append(max(x-7.4,min(x+7.4,u+drift)))
        profiles.append(line)
        if -236<x<245:roads.append(([(a,bank(a)+k*7.5)for k,a in enumerate(line)],1.37))
    for i,(left,right) in enumerate(zip(profiles,profiles[1:])):
        west=starts[i]<0
        y=U(11.8,16.52)
        while y<222:
            k=min(28,int(y/7.5))
            L,R=left[k]+1.34,right[k]-1.34
            centre=.5*(L+R)
            roofline=pick([2,3,3,4,4]) if y<127 else 2
            tilt=U(-.28,.28)
            a=bank(L)+y;b=bank(R)+y
            bend=np.clip((at(R,b)-at(L,a))*.52,-3.5,3.5)
            r=atan2(b-a-bend,R-L)+tilt
            c=bank(centre)+y
            x=L
            courtyard=U(L,R) if U(0,1)<.64 else -1000
            if abs(centre)<212 and y<114:
                roads.append(([(L,c+(L-centre)*r-3.89),(R,c+(R-centre)*r-3.89)],.856))
            while x<R-2.75:
                w=min(U(2.85,6.05) if not west else U(3.27,7.4),R-x)
                d=U(4.03,6.77)
                u=x+w/2
                v=c+(u-centre)*r+U(-.591,.651)
                x+=w+U(.179,.623)
                if v<bank(u)+5.35:continue
                angle=r+U(-.061,.071)
                spanX=w*abs(cos(angle))+d*abs(sin(angle))
                spanZ=w*abs(sin(angle))+d*abs(cos(angle))
                if occupied(u,v,w+.167,d+.269):continue
                chance=.982 if abs(u)<196 and y<136 else .697 if y<162 else .263
                gradient=(at(u,v+2.8)-at(u,v-2.8))
                if abs(courtyard-u)<w*.671 or U(0,1)>chance or abs(gradient)>2.83:
                    green.append((u,v))
                    if U(0,1)<.84:
                        tree(u,v,U(0,1)<.28)
                        if U(0,1)<.44:tree(u+1.81,v+1.23,True)
                    continue
                n=roofline+pick([-1,0,0,0,1])
                if y<21:n=min(n,3)
                if y>152:n=min(n,3)
                if 21<u<48 and v<201:n=min(n,2)
                b=at(u,v)+.173+min(.58,abs(gradient)*.34)
                reserve(u,v,spanX,spanZ)
                home(u,v,w,d,b,max(1,n),angle)
                plots.append((u,v,w,d,angle))
                if 1.12<abs(gradient)<2.64 and abs(u)<205 and v<293:
                    box(u,v,w+.37,d+.22,b-2.61,b-.097,stone,23,angle)
            y+=U(7.14,9.173)
    # The castle crest has a descending outer enclosure, keyed to the actual slope.
    for s in [-1,1]:
        for j in range(8):
            x=74+s*(17.49+j*2.26);z=281-j*1.72
            y=at(x,z)
            box(x,z,3.17,1.11,y-2.7,y+3.11,stone,23,-s*.64)
            for k in [-1,0,1]:box(x+.778*k,z-.577*s*k,.507,.68,y+3.03,y+3.68,limestone,23,-s*.64)
            if j==6:tree(x,z-2,True)
    print('hillside plots',len(plots),'garden sites',len(green),'lanes',len(roads))
def pave():
    # Local ground chart. RGBA encodes public ways, cart tracks, dark drainage
    # joints, and soft contact below cargo. No extra pass or per-frame simulation.
    from scipy.ndimage import gaussian_filter
    Z,X=np.mgrid[108:364:.5,-256:256:.5].astype('f')
    Z+=.25;X+=.25
    d=Z-bank(X)
    paved=np.maximum(np.clip((13.4-d)*.381,0,1),np.clip((5.95-abs(X-61))*.6,0,1)*np.clip((197-Z)*.7,0,1))
    worn=np.zeros_like(X);seam=np.zeros_like(X)
    def path(a,b,w,cart):
        u,v=a;dx=b[0]-u;dz=b[1]-v
        i,j=max(0,int((min(a[0],b[0])+256-w-2)*2)),min(1024,int((max(a[0],b[0])+256+w+2)*2))
        k,l=max(0,int((min(a[1],b[1])-108-w-2)*2)),min(512,int((max(a[1],b[1])-108+w+2)*2))
        if i>=j or k>=l:return
        zone=np.s_[k:l,i:j];x=X[zone]-u;z=Z[zone]-v
        t=np.clip((x*dx+z*dz)/(dx*dx+dz*dz+.00001),0,1)
        ds=np.hypot(x-dx*t,z-dz*t)
        paved[zone]=np.maximum(paved[zone],np.clip((w-ds)*2.34+.45,0,1))
        if cart:
            worn[zone]=np.maximum(worn[zone],np.exp(-((ds-.609)*3.4)**2))
            seam[zone]=np.maximum(seam[zone],np.exp(-((ds-w)*3.6)**2))
    for line,w in roads:
        for a,b in zip(line,line[1:]):path(a,b,w,False)
    coast=[(x,bank(x)+3.1+.249*sin(x*.413))for x in range(-250,250,3)]
    for line in [coast,[(58,168),(60.3,182),(61,194)],[(34,164),(32.5,187)],[(1,157),(2,166),(11,176),(11,191)]]:
        for a,b in zip(line,line[1:]):path(a,b,1.69,True)
    edge=np.exp(-((d-.54)*3.12)**2)
    seam=np.maximum(edge,seam)
    for u,v in green:
        i,j=round((u+256)*2),round((v-108)*2)
        if 4<i<1020 and 4<j<508:paved[j-4:j+4,i-4:i+4]*=.167
    v=np.asarray(plots)
    print('market & paving atlas',len(v),'lots')
    np.clip(np.stack([gaussian_filter(paved,.629),worn,seam,np.zeros_like(X)],-1)*255,0,255).astype('u1').tofile(base/'streets.rgba')
