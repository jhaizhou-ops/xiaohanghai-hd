"""Offline town design in local shore axes. All public waterways are scenery only.
Original chart, approach direction and surveyed shoreline stay immutable."""
from pathlib import Path
from math import sin,cos,hypot,exp,atan2,ceil
import random, struct, csv
import anchorages,quarters,forts,port_studies,streets,monuments,growth
from sites import SITES
from island_ports import PILES
import numpy as np
from scipy.ndimage import map_coordinates
root=Path(__file__).resolve().parents[1];assets=root/'assets'
table=np.fromfile(assets/'waterfront.idx','<f4').reshape(-1,12)
# 原版以外加的站，岸线自己量：朝向余弦、正弦、离岸、弯度，后面几格照补给站填，第 8 格 1 是补给站
ADDED=[(1,0,48,-.0015,24,26,.0507,1,0,3,0,-10.698)]          # 121 海南：岛南端的湾里，朝正南
table=np.vstack([table,np.array(ADDED,'<f4')]);assert len(table)==SITES
raw=(assets/'waterfront.bin').read_bytes()
# 泊位挪过的城：城照原来那份布局，只换朝向（catalog.py 的 MOVED）
MOVED={84:(0,-1)}                                            # 泗水：从朝北改成朝东，湾口在东
for i_,turn in MOVED.items():table[i_,:2]=turn
ports=list(csv.reader(open(assets/'ports.tsv'),delimiter='\t'))
import sys;sys.path.insert(0,str(root));import straits
water=straits.opened().astype('f')                          # 开过峡的海图，和领航、岸线看的是同一份
layout=struct.Struct('<8f4I')
# Cross-slope shoulder height and position; mouth half width and centre.
# A dock-side cut leaves the seaward side of the harbour untouched.
special={
 0:(2,-51,0,0),2:(0,0,3.9,9),5:(0,0,5,31),9:(0,0,6,-35),
 10:(0,0,0,0),18:(0,512,13.7,-34),19:(14.85,45,0,0),22:(8.2,45,0,0),27:(10,-27,0,0),
 38:(0,0,5,26),45:(0,0,7,-29),47:(9.25,40,7,-17),50:(0,0,6,13),
 54:(11,-76,5.6,33),56:(13,28,0,0),58:(7,48,0,0),59:(0,0,6,22),
 61:(2,-49,0,0),69:(0,0,5,-8),81:(0,0,6,-18),82:(0,0,6,17),95:(0,0,6,-23)}
# These coastal districts have different relief from the inland cities
# they serve. (Grade, local shoulder amplitude/centre, creek width/centre.)
surveys={
 21:(.017,0,0,0,0), 29:(.056,10,34,3.4,-12), 32:(.096,8,-31,0,0),
 34:(.012,0,0,5.6,3), 46:(.026,3.5,32,4.9,-7), 57:(.042,3,69,0,0),
 66:(.009,0,0,0,0), 72:(.022,1,-29,3.7,7), 74:(.041,2,38,0,0),
 77:(.019,0,0,0,0), 85:(.013,4,63,3.55,3), 87:(.083,4,-59,0,0),
 96:(.146,11,-36,0,0)}
# Dense merchant frontage, terraced hillside, court streets, open trading
# stations, river villages, colonial grid, East Asian town, lowland port.
groups={
 'merchant':{0,1,2,3,4,5,6,9,10,18,88,90},
 'slope':{7,8,15,16,19,20,22,23,24,27,30,31,40,56,58,69,87,91,96},
 'court':{21,25,26,28,37,38,39,41,75,76,92},
 'station':{29,32,33,34,35,36,45,52,53,64,71,72,73,74,77,86,93},
 'river':{46,47,48,51,80,81,82,83,84,89},
 'plaza':{43,49,50,61,62,63,65,66,67,68,70},
 'east':{54,57,59,60,85,94,95},
 'harbour':{14,17,42,44,78,79}}
forms={i:g for g,ids in groups.items() for i in ids}
assert set(forms)==set(range(97))-{11,12,13,55}
def smooth(t):
    t=min(1,max(0,t));return t*t*(3-2*t)
def shore(x):
    if i in quarters.plans and abs(x)>span:
        slope=quarters.plans[i][1 if x<0 else 2]
        return front+k*span*span+quarters.outside(x,span,slope)
    return front+k*x*x+bend*smooth(1-abs(x-shift)/(.51*span))
def contour(x,z):
    v=z-shore(x)
    # Match terrace() exactly, including the original linear undulation ramp.
    undulation=min(1,max(0,(v-5)/23))*min(1,rise*11)*(.94*sin(x*.059+v*.07)+.51*cos(v*.184-x*.029))
    y=1.54+max(v,0)*rise+undulation+amp*smooth((v-6)/67)*smooth(1-abs(x-centre)/60)
    if i==58:
        # Same low shelf as terrace() behind the trading island.
        f=(1-smooth((abs(x)-24)/16))*(1-smooth((v-29)/31))
        y+=(1.65+.047*max(0,v-23)-y)*f
    return y
def channel(v):return mouth+min(1,v/22)*sin(v*.047)*min(span*.063,7)
def depth_at(x,z,w,d,a):
    t=np.array([0,-.5,-.5,.5,.5]);u=np.array([0,-.5,.5,-.5,.5])
    X=x+t*w*cos(a)-u*d*sin(a);Z=z+t*w*sin(a)+u*d*cos(a)
    return map_coordinates(water,[ay+(X*S-Z*C)/96,ax+(X*C+Z*S)/96],order=1,mode='grid-wrap').max()*96
def cuts(v):
    '''这一深度上的水道：(中线, 半宽)'''
    if i==18:return lagoon_channels(v)
    return ((channel(v),width),) if width>0 else ()
def reserve(x,v,w,d):
    voids.append((x,shore(x)+v,w/2,d/2))
def add(x,v,w,d,h,roof,style,wall,cap,base=None,a=0,levels=1,detail=False,fabric=0,role=0):
    z=shore(x)+v
    foot=contour(x,z) if base is None else base
    tag=0x40000|style|levels*16|(fabric<<8)|(role<<25)
    if base is not None:tag|=0x10000
    if not detail:tag|=0x20000
    batch.append((x,z,w,d,foot,h,roof,a,wall,cap,rng.getrandbits(24),tag))
    return foot+h
def wall(x,v,X,V,height,colour=0xa79171,thick=1.5):
    z=shore(x)+v;Z=shore(X)+V
    a=atan2(Z-z,X-x);length=hypot(X-x,Z-z);m=max(1,round(length/7))
    for j in range(m):
        f=(j+.5)/m;u=x+(X-x)*f;t=z+(Z-z)*f;vv=t-shore(u)
        cap=add(u,vv,length/m+.22,thick,height,.09,12,colour,0x91816b,a=a,role=4 if height>=2.5 else 0)
        add(u,vv,length/m+.24,thick+.36,.31,.08,12,0xcab18e,0xb59b76,cap+.02,a,detail=True)
        if height>=3.:
            for t1 in (-.32,0,.32):
                dx=t1*(X-x)/m;dz=t1*(Z-z)/m
                add(u+dx,t+dz-shore(u+dx),length/m*.2,thick*.71,.56,.11,12,colour,0xa7977e,cap+.34,a,detail=True)
        reserve(u,vv,abs(X-x)/m+1.7,abs(Z-z)/m+1.7)
def platform(x,v,w,d,h=1.25,stone=0xa99983):
    reserve(x,v,w+2,d+2)
    top=add(x,v,w,d,h,.09,12,stone,stone)
    return top+.055
def dome(x,v,r,y,h,col=0x788080):
    add(x,v,r,r,0,h,6,0xd8cdb4,col,y)
    add(x,v,.32,.32,.82,.69,5,0xba924c,0xbc974d,y+h-.25)
def fortress(x,v,w,d,brick,roof,rounds=False):
    y=platform(x,v,w+3,d+3,2.35)
    for sign in (-1,1):
        b=add(x,v+sign*(d/2-2),w,4.2,6.6,2.8,0,brick,roof,y,levels=2)
        add(x+sign*(w/2-2),v,4.1,d-6,6.1,2.7,0,brick,roof,y,levels=2)
        for t in (-1,1):
            large=sign==t
            dia=6.7 if large else 4.15
            add(x+sign*w*.46,v+t*d*.47,dia,dia,11.6 if large else 9,4.6 if large else 3.4,14 if large and rounds else 5,brick,roof,y,levels=3)
def rigid(start,x):
    # Shore curvature belongs to the street, never the footprint of a
    # single monument. Undo the shift only for parts sharing its datum.
    z=shore(x)
    for j in range(start,len(batch)):
        u,t,*props=batch[j]
        batch[j]=(u,t+(z-shore(u)),*props)

def complex_mosque(x,v,r,towers):
    start=len(batch)
    y=platform(x,v,2.1*r,1.73*r,2.08)
    stone=0xd8c7a9;lead=0x687374
    top=add(x,v,1.34*r,1.18*r,.65*r,.31,7,stone,lead,y,levels=3)
    drum=add(x,v,.985*r,.985*r,.225*r,.12,14,0xd2c1a3,lead,top)
    dome(x,v,r,drum,.49*r,lead)
    for side in (-1,1):
        for t in (-1,1):
            dome(x+side*r*.50,v+t*r*.425,r*.39,top-.05,.198*r,lead)
        # The hill mosque cascades along one axis. Yeni Camii has four
        # half-domes. Only the exposed part projects from the central drum.
        dome(x,v+side*.427*r,.68*r,top+.12,.343*r,lead)
    for j in range(towers):
        u=x+(-1 if j%2 else 1)*r*(.745 if j<2 else .96)
        z=v+(-.27 if j<2 else -.734)*r
        h=(1.93 if j<2 else 1.53)*r
        add(u,z,1.54,1.54,h,5.6,14,0xe0d4b8,lead,y,levels=3)
        for step,t in enumerate((.65,.88) if j>=2 else (.52,.72,.9)):
            dia=2.68-.19*step
            add(u,z,dia,dia,.58,.16,14,0xe7d5b6,lead,y+t*h)
    for side in (-1,1):
        for t in range(4):
            u=x+side*.787*r;z=v+(.31*t-.458)*r
            h=add(u,z,.258*r,.31*r,3.96,.12,15,stone,lead,y)
            dome(u,z,.247*r,h,.14*r,lead)
        add(x+side*.48*r,v-.48*r,.43*r,.59*r,5.9,.45,15,stone,lead,y)
    for j in range(-3,4):
        q=add(x+j*.245*r,v-.68*r,.24*r,.24*r,3.6,.17,15,stone,lead,y)
        dome(x+j*.245*r,v-.68*r,r*.24,q,.13*r,lead)
    # Keep the random stream for subsequent neighbourhoods unchanged.
    state=rng.getstate()
    for side in (-1,1):
        if towers==2:
            dome(x+side*.463*r,v,.68*r,top+.12,.343*r,lead)
        else:
            for j in range(-2,3):
                dome(x+side*.61*r,v+j*r*.229,.235*r,top-.04,.123*r,lead)
        for t in (-1,1):
            add(x+side*.342*r,v+t*.342*r,.145*r,.145*r,.27*r,.085*r,14,0xc7b899,lead,top-.15)
        add(x+side*.745*r,v-.27*r,2.8,2.95,.51*r,.44,14,stone,lead,y)
    add(x,v-.757*r,.244*r,.18*r,.412*r,.21,15,0xe3d7bd,lead,y,levels=0)
    rng.setstate(state)
    rigid(start,x)
def gate(x,v):
    y=platform(x,v,15.6,8.8,4.9,0x827e74)
    add(x,v-4.45,5.2,.36,4.82,.17,15,0xaba598,0x646057,y-4.91,levels=0)
    size=1 if x==12 else .83
    add(x,v,13.2*size,7.6,3.88*size,2.26,3,0x984c30,0x404447,y)
    upper=y+3.88*size+1.33
    add(x,v,9.5*size,5.85,2.72*size,2.53,3,0x9d5737,0x3d4245,upper)
    state=rng.getstate()
    for floor,w,d,base in [(3.88,13.2,7.6,y),(2.72,9.5,5.85,upper)]:
        add(x,v,(w+.6)*size,d+.36,.32,.08,12,0x563d30,0x3c3530,base+floor*size-.23)
    add(x,v,6.41*size,.41,.32,.09,12,0x77766b,0x9d9788,upper+2.72*size+2.39)
    rng.setstate(state)
def lagoon_channels(v):
    # Keep this signed cut identical to inletDistance on the GPU.
    return ((-34+10*sin(.045*v),13.7-4.6*smooth(v/64)),
            (62+6*sin(.06*v),5.45),(-92-5*sin(.051*v),6.1))
def canal_clear(x,v,w,d):
    return all(abs(x-mid)>radius+.5*w+.95 for t in (-d/2,0,d/2)
               for mid,radius in lagoon_channels(v+t))
def bacino():
    # The lagoon is seen from the basin. Salute and the old customs point
    # are across the entrance from the Piazzetta, not behind the palace.
    plaster=0xe2d4b9;lead=0x78817f;tile=0x9b5039
    x,v=-61,31
    reserve(x,v,29,33)
    y=platform(x,v,23,24,1.)
    start=len(batch)
    a=add(x,v,19.7,19.7,8.8,.26,14,plaster,lead,y,levels=2)
    for j in range(8):
        angle=j*.785398
        dx,dz=10.4*cos(angle),10.4*sin(angle)
        cap=add(x+dx,v+dz,6.56,5.32,5.5,1.37,15,0xdac9ae,lead,y,angle+1.5708)
        add(x+dx*.86,v+dz*.86,2.27,3.81,3.5,1.,11,0xdccdb4,0x979891,cap+.55,angle+1.5708)
    drum=add(x,v,15.8,15.8,5.35,.22,14,0xe5d8bf,0xaba797,a)
    dome(x,v,16.9,drum,9.7,0x87928f)
    add(x,v,2.28,2.28,2.74,1.28,11,plaster,lead,drum+9.34)
    add(x,v,.42,.42,1.18,.23,5,0xaf8542,0xcab064,drum+13.23)
    rigid(start,x)
    state=rng.getstate()
    add(-73,39,9.47,9.47,a+1.31-y,.1,14,plaster,lead,y,levels=2)
    add(-73,39,1.52,1.52,1.55,.81,11,plaster,lead,a+6.74)
    rng.setstate(state)
    dome(-73,39,9.7,a+1.31,5.7,lead)
    for tx,tv in [(-77,32),(-72,46)]:
        reserve(tx,tv,4,4)
        b=add(tx,tv,3.32,3.32,13.2,.14,7,0xb88a68,lead,levels=3)
        add(tx,tv,3.53,3.53,2.95,3.7,11,plaster,lead,b)
    # Dogana salt warehouses and gilded globe under the weathervane.
    reserve(-64,9,28,10)
    for t in range(4):add(-77+t*6.25,9,6.16,9.1,4.15,1.82,15,0xb59c7a,tile,a=.05)
    h=add(-52,8,5.8,6.6,6.38,.37,15,plaster,0xa3957c)
    add(-52,8,2.82,2.82,.89,.68,13,0xcfab6e,0xba8c3d,h+.43)
    dome(-52,8,2.77,h+1.72,1.49,0xe4aa45)
    # Upper windows over two distinct arcades. The extra style flag is
    # reserved for the Doge's Palace, not generic merchant facades.
    reserve(22,25,71,47)
    y=platform(41,16,28,18,.46)
    for level in range(2):
        add(41,16,27.86,17.7,3.47,.16,15,0xeadbbc,0xbea98e,y+level*3.64,levels=level+1)
        batch[-1]=(*batch[-1][:-1],batch[-1][-1]|0x80000)
        add(41,16,28.43,18.08,.28,.08,12,plaster,0xb2977d,y+level*3.64+3.38)
    add(41,16,27.89,17.62,6.7,1.95,0,0xcf9a7e,tile,y+7.29)
    batch[-1]=(*batch[-1][:-1],batch[-1][-1]|0x80000)
    start=len(batch)
    for t in range(16):add(28+t*1.73,7.14,.74,.41,.62,.26,5,plaster,plaster,y+13.91,detail=True)
    for u in (27.3,54.7):add(u,7.15,1.02,.86,7.65,.58,5,plaster,plaster,y+7.2)
    add(41,6.77,3.51,.76,1.24,.24,12,plaster,plaster,y+7.88)
    state=rng.getstate()
    add(41,7.05,28.18,.51,.38,.07,12,plaster,plaster,y+13.68)
    add(41,6.81,2.43,.84,4.07,.83,15,plaster,0xcdba9e,y+9.12,levels=0)
    for sign in (-1,1):
        add(41+1.49*sign,6.71,.46,.76,4.65,.91,5,plaster,plaster,y+9.04)
    rng.setstate(state)
    rigid(start,41)
    for xx in (14,22):
        a=add(xx,9,1.04,1.04,7.1,.32,14,0xd4c4ac,0x6e645a)
        add(xx,9,1.3,1.3,.81,.34,12,0x565546,0x524b45,a+.16)
    add(1,25,6.92,6.92,22,.27,5,0xa04932,0x3e6154,levels=4)
    for v in (8.,14.,20.):
        add(-3,v,14.2,5.88,6.59,1.71,15,0xdfcfb1,tile,levels=2)
    a=add(23,37,22,16,9,1,15,0xd2b193,0x998065,levels=2)
    start=len(batch)
    for dx,dz in [(0,0),(-8,0),(8,0),(0,-6),(0,6)]:
        h=a+(4 if not dx and not dz else .3)
        add(23+dx,37+dz,7.2,7.2,h-a+1,.12,14,0xbdb196,0x767470,a)
        dome(23+dx,37+dz,8,h+1,4.96,0x89928d)
    rigid(start,23)
    # Further back, brick parish towers emerge at unequal heights.
    for u,t,h in [(-71,78,14.84),(84,56,15.11),(36,119,18.24)]:
        reserve(u,t,9,10)
        a=add(u,t,4.43,4.4,h,.42,7,0xb57955,0x86543c,levels=4)
        add(u,t,4.61,4.68,3.,1.57,15,plaster,tile,a+.16)
        add(u,t,2.39,2.41,.57,3.15,5,plaster,lead,a+4.1)
    # Single stone crossing upstream. Offset the steps with the curvature
    # of the bank so their world alignment is continuous across the arch.
    v=98.;x=lagoon_channels(v)[0][0];z=shore(x)+v
    reserve(x,v,32,9)
    for j in range(-5,6):
        u=x+2.41*j;t=z-shore(u)
        h=6.42-.159*j*j
        add(u,t,2.49,6.11,.89,.11,12,plaster,0xd3c2a3,h)
        for side in (-1,1):
            add(u,t+side*2.35,2.43,1.43,2.36,1.,15,0xe1cfac,tile,h+.91)
    for u in (x-11.7,x+11.7):add(u,z-shore(u),4.15,6.25,3.92,.16,12,0xb9aa95,plaster)
    # Parallel timber mooring poles, on the landward side of the pilot line.
    for u in (-74,-70,-62,-58,-51,-49,-9,-4,6,11,17,26,32,44,51,74,79):
        v=-1.85+.52*sin(u)
        if depth_at(u,shore(u)+v,.42,.42,0)<11.:
            add(u,v,.38,.38,3.9+sin(u*.27)*.56,.18,14,0x63442c,0x806853,-.7,detail=True)
    # Retaining walls and frontages track the three water cuts independently.
    for v in range(5,128,5):
        for j,(mid,r) in enumerate(lagoon_channels(v)):
            for sign in (-1,1):
                u=mid+sign*(r+.49)
                if j==0 and 88<v<107:continue
                a1,b1=lagoon_channels(v-2.5)[j];a2,b2=lagoon_channels(v+2.5)[j]
                dx=(a2-a1)+sign*(b2-b1)
                dz=5+shore(a2+sign*b2)-shore(a1+sign*b1)
                if depth_at(u,shore(u)+v,1.27,hypot(dx,dz),-atan2(dx,dz))<10.:
                    add(u,v,1.34,hypot(dx,dz)+.22,.19,.05,12,0x9b8973,0xbeb39f,a=-atan2(dx,dz),levels=0)

def compound(x,v,w,d,h,stone,role=0):
    """Anchor a whole building in the same plane. Only its pedestal
    follows the surveyed bank. Returns a local builder and deck height."""
    origin=shore(x)+v
    def place(dx,dz,*args,role=0,**kw):
        return add(x+dx,origin+dz-shore(x+dx),*args,role=role,**kw)
    reserve(x,v,w+2,d+2)
    top=place(0,0,w,d,h,.09,12,stone,stone,role=role)
    return place,top+.055

def civic(i):
    if i in port_studies.PLANS:
        port_studies.PLANS[i](port_studies.Study(add,compound,shore,contour,reserve,wall))
    elif i==27:
        # The upper citadel, staggered enclosing walls, and the lower mosque.
        for a in [(-84,17,-63,76),(-63,76,-38,127),(80,18,46,87),(46,87,-6,131)]:
            wall(*a,3.16,0xb89a76,2)
        for x,v in [(-63,76),(-76,41),(46,87),(63,53)]:
            reserve(x,v,6,6);add(x,v,5.4,5.4,5.8,.27,9,0xb49b7c,0xbb9d78)
        wall(-45,119,-10,123,4,0xb49670)
        for x,v in [(-38,120),(-15,122)]:
            add(x,v,6.3,7.5,7,.43,9,0xbc9e79,0xad8e6c)
        reserve(31,26,24,23)
        y=platform(31,26,19,18,1.46)
        a=add(31,26,17,15,7.3,.27,7,0xeee2c9,0xc7af8a,y,levels=2)
        dome(31,26,11.1,a+.11,6.21,0xd3bf9f)
        for dx in (-6,6):
            for dv in (-5.2,5.2):dome(31+dx,26+dv,4.55,a+.22,2.55,0xdfcaa8)
        for dx in (-5,0,5):add(31+dx,17.45,4.96,2.4,4.25,.64,15,0xedddbc,0xa49378,y)
    elif i==54:
        # River-facing wall with an inhabited foreland, west hillside tower.
        for a in [(-49,40,-28,34),(-28,34,6,32),(19,32,28,32),(48,32,68,34),(68,34,95,52)]:
            wall(*a,4.55,0x8a8780,2.7)
        gate(12,32);gate(76,39)
        y=platform(-75,63,13,13,2.25)
        for layer in range(7):
            w=9.1-.64*layer
            add(-75,63,w,w,2.94,1.51,10,0xa17c59,0x434344,y)
            y+=3.72
        add(-75,63,1.23,1.23,.93,4.3,5,0xa08453,0x64523c,y)
        for x,v in [(-64,48),(-80,38),(-57,64)]:
            y=platform(x,v,12,8,1.65)
            add(x,v,11.7,7,3.42,2.53,3,0xad6842,0x484544,y)
        # Wall-side workshops and storehouses outside the gate.
        for x,v,w in [(-42,23,8),(-34,23,7),(-22,20,10),(-8,22,8),(23,21,6),(57,22,9),(66,23,7)]:
            reserve(x,v,w,6)
            add(x,v,w,5.4,2.85,1.61,3,0xd4bea0,0x555250,a=.045*sin(x))
        reserve(12,20,7,22)
    elif i==18:
        bacino()
    elif i==22:
        complex_mosque(-42,29,12.5,2);reserve(-42,11,25,16);reserve(42,64,22,10)       # 寺前留空场，看得见大门
        complex_mosque(42,85,16.7,4)
        reserve(-12,36,29,17)
        for j in range(6):
            x=-23+j*4.4
            a=add(x,33,4.33,8.4,4.15,.33,15,0xd3b385,0x756e5e)
            dome(x,33,4.1,a+.16,1.97)
    elif i==56:
        forts.macau(compound)
        reserve(10,32,18,10)
    elif i==0:
        forts.london(compound)
        reserve(65,11,15,18)
    elif i==61:
        forts.havana(compound)
        # Keep the approach through the square free of infill.
        reserve(8,33,27,42)
        reserve(8,53,27,11)
        y=add(8,53,24,9,4.1,.16,15,0xe0be95,0xb28656)
        add(8,53,24.5,9.53,.37,.11,12,0xead8b8,0x997052,y)
        add(8,53,23.68,8.97,4.32,2.71,0,0xd6b184,0xa04428,y+.32,levels=1)
        batch[-1]=(*batch[-1][:-1],batch[-1][-1]|(19<<8))
        for u in (-7.6,23.6):
            reserve(u,38,7.7,21)
            z=add(u,38,7.4,20,3.8,.16,15,0xd6af78,0xbb9265)
            add(u,38,7.1,20,3.34,2.,0,0xc69f70,0xa35036,z+.13)
            batch[-1]=(*batch[-1][:-1],batch[-1][-1]|(19<<8))
def update(i,blocks,group):
    # Street and public-quay spacing must not depend on how many ornament
    # seeds the silhouette consumes. Preserve the original street phase in
    # ports which already had an authored group.
    phaseState=rng.getstate()
    civic(i)
    if i in port_studies.PLANS:
        rng.setstate(phaseState)
        for _ in range({47:54,58:26,10:61}.get(i,0)):rng.getrandbits(24)
    # The original Venetian and Riga belfry profiles remain in the far batch.
    for j,b in enumerate(batch):
        if (b[-1]&15)==5 and ((i==10 and b[5]==18) or (i==18 and b[5]==22)):batch[j]=(*b[:-1],b[-1]&255)
    if width>0 and depth>75 and i in (2,5,9,50,54,59,95):
        v=52.;x=channel(v)
        reserve(x,v,width*2+8,5)
        y=1.54+v*rise
        add(x,v,2*width+5,3.75,.58,.08,12,0x876f52,0x987e5a,y+.24)
        for edge in (-1,1):
            add(x,v+edge*1.74,2*width+5,.29,.61,.07,12,0x785739,0x7a634a,y+.89)
    phase=rng.uniform(-3,3)
    core=span*.35*sin(phase)
    # Preserve every original public quay except at a water opening.
    for b in blocks:
        x,z,w,d,f,h,r,a,wallcol,tile,seed,tag=b
        v=z-shore(x)
        kind=tag&15
        if kind==4:
            if i in PILES and PILES[i][0]-3.<x<PILES[i][1]+3.:continue
            if i==19 and abs(x+69)>15:continue
            if i==70 and abs(x-34)>17:continue
            if i in (76,77,87) and abs(x-{76:36,77:45,87:-45}[i])>14:continue
            if i==58 and abs(abs(x)-25)<5.7:continue
            if i==18 and not canal_clear(x,v,w*.55,d):continue
            if width and abs(x-mouth)<width+w*.38:continue
            if group in ('station','river') and d<5.8 and abs(x-core)>.41*span and sin(x*.068+phase)<.38:continue
            batch.append(b);continue
        # Anchored small volumes and upper storeys retain the same foot offset.
        original=1.54+max(v,0)*float(table[i,6])+min(1,max(0,(v-5)/23))*min(1,float(table[i,6])*11)*(.94*sin(x*.059+v*.07)+.51*cos(v*.184-x*.029))
        offset=f-original
        hall=kind==3 and (abs(w-13)<.001 or abs(w-8.1)<.001) and i not in monuments.plans
        if kind<5 and not hall or kind==8:continue          # 民居由 streets.py 排
        if i==27:
            if abs(x-31)<10 and abs(v-26)<9 and kind in (6,8):continue
            batch.append((x,z,w,d,contour(x,z)+offset,h,r,a,wallcol,tile,seed,tag));continue
        if ((i in port_studies.PLANS or i in (18,22,61)) and kind==5) or (i in (47,54,56,58) and hall):continue
        if i==18 and not canal_clear(x,v,w,d):continue
        if kind==5 and group in ('station','court') and i not in (37,38,39,40,75,76):continue
        if i in (25,26,28,92) and kind in (6,7,9):
            batch.append(b);continue
        if (not width or abs(x-channel(v))>width+w*.5) and not any(abs(x-X)<W+w*.45 and abs(z-Z)<D+d*.45 for X,Z,W,D in voids):
            batch.append((x,z,w,d,contour(x,z)+offset,h,r,a,wallcol,tile,seed,tag))
def mend_quay():
    """码头中间断开的小段补齐，岸线连成一条；大的缺口是滩，留着"""
    line=sorted((b for b in batch if b[-1]&15==4),key=lambda b:b[0])
    for a,b in zip(line,line[1:]):
        l=a[0]+a[2]/2;gap=b[0]-b[2]/2-l
        if not .5<gap<14:continue
        n=max(1,round(gap/6.4))
        for j in range(n):
            u,w=l+gap*j/n,l+gap*(j+1)/n;t=atan2(shore(w)-shore(u),w-u);x=(u+w)/2;z=shore(x)+1.65
            if depth_at(x,z,hypot(w-u,shore(w)-shore(u)),3.6,t)<8.5 and all(abs(x-m)>r+2.4 for m,r in cuts(2)):
                batch.append((x,z,hypot(w-u,shore(w)-shore(u))+.2,3.61,1.54,.23,0.,t,0x877867,0xb3a18e,rng.getrandbits(24),4))
def support(lot):
    # Only true ground floors. Additional storeys and spires may have
    # ancient tags but their base is not the local terrain datum.
    x,z,w,d,foot,_,_,a,*_=lot
    tag=lot[-1]
    if tag&streets.HOUSE==streets.HOUSE or tag&0x10000 or tag%16==4 or abs(foot-contour(x,z))>.12:return lot
    u,v=w*.5*cos(a),w*.5*sin(a)
    l,h=-d*.5*sin(a),d*.5*cos(a)
    low=min(contour(x+u*j+l*k,z+v*j+h*k) for j in (-1,0,1) for k in (-1,0,1))
    gap=foot-1.76-low
    if gap<=0:return lot
    # Spare top nibble in the existing parcel, in half-unit increments.
    # Preserve the floor datum for sills, roofs, shadows and storeys.
    extra=min(15,ceil((gap+.24)*2))
    return (*lot[:-1],tag|(extra<<28))

def write(name,data):
    p=assets/name;tmp=p.with_suffix(p.suffix+'.pending')
    tmp.write_bytes(data);tmp.replace(p)
def one(n_):
    """一座港：返回 (目录行, 地形参数, 占地图, 侧翼, 房子, 街面, 原有件数, 一行说明, 各档的条目)"""
    global i,C,S,front,k,span,depth,rise,bend,shift,ax,ay,rng,amp,centre,width,mouth,batch,voids
    i=n_;row=table[i];idx=row.copy();params=np.zeros(4,'<f4');wing=np.zeros(4,'<f4')
    mask=np.pad(np.unpackbits(np.append(np.fromfile(assets/'lots.bin','u1'),np.zeros(2048*len(ADDED),'u1'))[i*2048:i*2048+2048],bitorder='little').reshape(128,128),((0,0),(64,64)))
    packed=bytearray();paving=bytearray()
    C,S,front,k,span,depth,rise,post,start,n,bend,shift=map(float,row)
    if n==0:return idx,params,mask,wing,packed,paving,0,None,[]
    old=raw[int(start)*48:int(start+n)*48];blocks=list(layout.iter_unpack(old))
    if not post and i not in forms:return idx,params,mask,wing,old,paving,len(blocks),None,[]
    ax,ay=map(float,ports[i][5:7]);rng=random.Random(170000+i*401)
    group='supply' if post else forms[i]
    amp,centre,width,mouth=special.get(i,((3.2+rise*12) if group=='slope' else 0,span*.48*sin(i*2.43),0,0))
    if i in surveys:rise,amp,centre,width,mouth=surveys[i]
    if post:
        span,depth,rise,amp,centre=anchorages.profiles[i-97]
        idx[4]=span
        # Preserve the surveyed centre and soften extreme curvature on larger quays.
        k=max(k,-.00096) if span>=60 else k
        idx[3]=k
        wing[3]=-(i-96)
    elif i in surveys:wing[3]=-40
    if i==2:depth=143.
    if i==88:span,depth=72.,96.;idx[4]=span                # 原来的测绘只当它是须德海里的一个路标，岸段很短；剧情里它要建成城
    if i==54:rise=.041
    if i in (2,5,9,10,18,38,45,50,59,81,82,95):rise=min(.017,rise)
    if i==27:rise=.195
    idx[6]=rise;params[:]=amp,centre,(-1 if i==58 else width),mouth
    batch=[];voids=[];castles=[];quads=[];cut=0
    if post:anchorages.build(port_studies.Study(add,compound,shore,contour,reserve,wall),i-97,rng)
    else:update(i,blocks,group)
    if i in quarters.plans:
        wide,left,right=quarters.plans[i];wing[:]=span,left,right,i
        quarters.build(i,span,batch,shore,contour,depth_at,add,dome,reserve)
        idx[4]=wide
        depth=max(depth,max(b[1]-shore(b[0])+hypot(b[2],b[3])*.5+3 for b in batch))
    if i==88:                                          # 码头只有原来的一小段，照岸线往两头接
        for u in [s*q for s in (-1,1) for q in (42,48,54,60,66)]:
            t=atan2(shore(u+3)-shore(u-3),6);z=shore(u)+1.65
            if depth_at(u,z,6.4,3.6,t)<8.5:batch.append((u,z,hypot(6,shore(u+3)-shore(u-3))+.2,3.61,1.54,.23,0.,t,0x877867,0xb3a18e,rng.getrandbits(24),4))
    if group in ('merchant','slope','plaza','east','harbour') and i not in (19,58,70,87):mend_quay()
    if not post:
        monuments.release(i,batch,voids)
        facts=next(r for r in csv.DictReader(open(Path(__file__).with_name('ports1700.tsv')),delimiter='\t') if int(r['id'])==i)
        town=streets.Town(i,facts,group,quarters.plans[i][0] if i in quarters.plans else span,max(depth,span*1.2),
            shore,contour,lambda x,z,w,d,a:depth_at(x,z,w,d,a)<-4,cuts,
            [(b[0],b[1],b[2],b[3],b[7]) for b in batch if b[-1]&15!=4]+[(x,z,2*w,2*d,0) for x,z,w,d in voids])
        monuments.raise_all(town,batch);monuments.adopt(town,batch)
        castles,cut=monuments.fortify(i,batch,contour)
        homes=town.build();batch+=homes
        depth=max([depth]+[b[1]-shore(b[0])+hypot(b[2],b[3])*.5+3 for b in homes])
        batch+=castles
        batch+=town.quayside([(b[0],b[1],b[2],b[3],b[4]+b[5]+.02,b[7],b[3]>5.8) for b in batch if b[-1]&15==4 and not b[-1]&0x40000],i in quarters.plans)
        quads=town.ground()
    if post:castles,cut=monuments.fortify(i,batch,contour);batch+=castles
    size=len(batch)-len(castles)+cut;made=[]
    for s in [3]+([0,1,2,3] if i in growth.CITIES else []):          # 正本，再接这座城的四档
        rows,road,bare=growth.grow(i,s,batch,quads,span,shore,contour,lambda x,v:any(abs(x-m)<r+4.5 for m,r in cuts(v)));made.append(pack(rows,road,bare,idx,depth,mask,s))
    lead=made[0];more=[(a,params,b,wing,c,d,len(c)//48,None) for a,b,c,d in made[1:]]
    return lead[0],params,lead[1],wing,lead[2],lead[3],size,f'{i} {ports[i][1]} {group} {len(batch)}',more
def pack(batch,quads,bare,idx,depth,like,stage):
    """条目和街面写成文件里的样子，顺带画占地图"""
    idx=idx.copy();mask=np.zeros_like(like);packed=bytearray();paving=bytearray()
    for face,*quad in quads:
        for corner in quad:paving.extend(struct.pack('<4h',*(round(t*64) for t in corner),face))
    if stage<3:depth=max([26.]+[b[1]-shore(b[0])+hypot(b[2],b[3])*.5+5 for b in batch if b[-1]&0x340000!=0x340000])
    idx[5]=depth
    def claim(x,z,w,d,a):
        pad=hypot(w,d)*.5+4
        y0=max(0,int((z-pad)/2));y1=min(128,int((z+pad)/2)+1)
        x0=max(0,int((x+256-pad)/2));x1=min(256,int((x+256+pad)/2)+1)
        yv,xv=np.mgrid[y0:y1,x0:x1];X=xv*2-255-x;Z=yv*2+1-z
        mask[y0:y1,x0:x1]|=(abs(X*cos(a)+Z*sin(a))<w*.5+2.8)&(abs(-X*sin(a)+Z*cos(a))<d*.5+2.8)
    for b in bare:claim(*b)
    for b in batch:
        x,z,w,d,f,h,r,a,*_=b
        if b[-1]&streets.GOODS==streets.GOODS:packed.extend(layout.pack(*b));continue
        if b[-1]&0x40000:assert depth_at(x,z,w,d,a)<12,(i,x,z,w,d)
        claim(x,z,w,d,a);packed.extend(layout.pack(*support(b)))
    return idx,mask,packed,paving
if __name__=='__main__':
    from multiprocessing import Pool
    with Pool(6) as pool:done=pool.map(one,range(SITES),chunksize=1)
    more=[m for d in done for m in d[8]];assert len(more)==len(growth.STAGES);done=[d[:8] for d in done]+more      # 正本之后接各档的条目
    base=road=0;ways=np.zeros((len(done),2),'<u4')
    for j,(idx,_,_,_,packed,paving,_,note) in enumerate(done):
        if idx[9]:idx[8]=base;idx[9]=len(packed)//48;base+=len(packed)//48
        ways[j]=road,len(paving)//8;road+=len(paving)//8
        if note:print(note)
    join=lambda k:b''.join(bytes(d[k]) for d in done);stack=lambda k:np.stack([d[k] for d in done])
    write('districts.idx',stack(0).tobytes());write('districts.bin',join(4))
    write('district-lots.bin',np.packbits(stack(2),bitorder='little').tobytes())
    write('district-ground.bin',stack(1).tobytes());write('district-wings.bin',stack(3).tobytes())
    # 一座城原有多少件，roadstead.py 拿它定港里停多少船；城防拆成好几件，不算进去
    write('district-grown.bin',np.array([c*4+s for c,s in growth.STAGES],'<u4').tobytes())
    write('district-size.bin',np.array([d[6] for d in done],'<u4').tobytes())
    streets.buildkit.store('streets.pack',ways.tobytes()+join(5))
