"""Small-scale waterfront trades. Figure meshes use indexed cross-sections.
Moving figures reuse the normal slot to carry the root in world space."""
import numpy as np
from math import cos,sin,pi,hypot
from random import Random
import ensemble,details
import stonework as sw
import wharf as q
from collections import Counter
g=Random(1616)
U=g.uniform;pick=g.choice
wheat=(.728,.514,.275);copper=(.528,.193,.087);felt=(.141,.106,.091)
linen=(.951,.85,.666);indigo=(.122,.215,.311);sage=(.241,.329,.216)
counts=Counter();traffic=[];spots=[];obstacles=[];feet=[]
def level(x,z):
    # Same triangulation as the river strip. Bilinear sampling at arbitrary
    # screen positions would put the soles above sloping cobbles.
    if -21.98<x<18.98 and 157.5<z<193:return 2.08
    i=int((x+660)//2);t=(x+660)*.5-i
    z0=zz[0,i]*(1-t)+zz[0,i+1]*t
    v=max(0,(z-z0)*.5)
    j=int(v);r=v-j
    if r+t<=1:return yy[j,i]*(1-r-t)+yy[j+1,i]*r+yy[j,i+1]*t
    return yy[j+1,i+1]*(t+r-1)+yy[j+1,i]*(1-t)+yy[j,i+1]*(1-r)
def init(env):
    for k in ['verts','idx','box','face','pole','at','bank','roof','tint','stone','ivory','timber','limestone','base','yy','zz']:
        globals()[k]=env[k]
def person(x,z,b,direction=0,walk=False,load=False,trade=0):
    if not walk:
        z=max(z,float(bank(x))+.932)
    b=level(x,z)-.008
    feet.append((x,z,b))
    incline=(level(x+2.48,z)-level(x-2.48,z))/4.96 if walk else 0.
    grade=int(np.rint(1000*incline))
    counts['walker' if walk else ('vendor' if trade==1 else 'buyer') if trade else 'standing']+=1
    skin=pick([(.768,.484,.284),(.58,.355,.207),(.418,.226,.131)])
    coat=pick([linen,indigo,(.523,.156,.081),(.386,.284,.158),sage,(.336,.153,.109),(.654,.477,.305)])
    sash=pick([(.566,.138,.092),felt,indigo])
    skirt=g.random()<.32 and not load
    hat=pick([felt,wheat,(.432,.212,.114),linen]) if not skirt else linen
    h=U(.769,.899)
    # Keep the layout RNG independent of the wardrobe and the movement cycle.
    if trade:h*=1.194 if trade==1 else 1.078
    # Preserve the layout RNG sequence of the old market.
    if not skirt:U(.126,.169)
    ensemble.person(x,b,z,h,direction,grade,walk,load,trade,skin,coat,sash,skirt,hat)
    if walk:traffic.append([x,b,z,grade])
    else:spots.append((x,z,.29))
def basket(x,z,b,s,produce=0):
    counts['basket']+=1
    details.wicker(x,z,b,s)
    if produce:
        col=pick([(.779,.281,.089),(.687,.578,.231),sage,sw.clay])
        # Retain the same random sequence so roles and stand positions match.
        gain=sum(U(.81,1.19) for _ in range(6))/6
        details.profile(x,z,b,s,[(.249,.262,.726),(.073,.378,1.)],tint(col,gain),24,6)
def amphora(x,z,b,s):
    details.profile(x,z,b,s,[(.112,0,.728),(.219,.279,1.),(.084,.567,.956),(.099,.711,1.148)],copper,24,7)
def wheel(x,z,b,r):
    # Exposed spokes and the iron tyre.
    for i in range(14):
        def p(j,rr):return (x+cos(2*pi*j/14)*rr,b+r+sin(2*pi*j/14)*rr,z)
        face([p(i,r),p(i+1,r),p(i+1,r*.809),p(i,r*.809)],q.oak,27,[(0,0,-1)]*4)
        face([p(i,r*1.038),p(i+1,r*1.038),p(i+1,r*.986),p(i,r*.986)],q.iron,27,[(0,0,-1)]*4)
        if i%2==0:q.beam(p(i,0),p(i,r*.88),r*.106,q.pine)
    box(x,z,.115,.126,b+r-.076,b+r+.076,q.iron,27)
def barrow(x,z,b,merchant=False):
    obstacles.append((x+.37,z,1.36,.59))
    counts['cart']+=1
    spots.append((x,z,.86))
    r=.482 if merchant else .348
    for sign in [-1,1]:
        wheel(x-.09,z+sign*.538,b,r)
        q.beam((x+.591,b+r,z+sign*.293),(x+2.15,b+.625,z+sign*.293),.081,q.oak,solid=True)
        for j in range(3):
            box(x,z+sign*.462,1.62,.067,b+r+.128+j*.117,b+r+.216+j*.117,q.pine if j!=1 else q.oak,27)
    box(x,z,1.584,.943,b+r,b+r+.13,timber,27)
    for a in [-.62,-.248,.146,.531]:
        if merchant:amphora(x+a,z,b+r+.15,.964)
        else:basket(x+a,z,b+r+.31,.837,1)
def fish(x,z,y,a,s):
    # Silver flank, dark back, a tapered forked tail.
    def p(u,h,v):return x+s*(cos(a)*u-sin(a)*v),y+s*h,z+s*(sin(a)*u+cos(a)*v)
    for side in [-1,1]:
        pts=[p(-.36,.057,0),p(.086,.042,side*.114),p(.53,.039,0),p(.068,.158,0)]
        face([pts[0],pts[1],pts[3]],(.542,.649,.621),24,[(.0,.771,-.639)]*3)
        face([pts[1],pts[2],pts[3]],(.357,.469,.468),24,[(.0,.771,-.639)]*3)
        face([p(-.318,.066,0),p(-.484,.036,side*.136),p(-.431,.047,0)],indigo)
def canopy(x,z,b,w,shade,deep=1.49):
    # Fitted over a timber frame. The cord pulls up corners, with the
    # greatest loose edge displacement midway between tie points.
    for i in [-1,1]:
        for j in [-1,1]:pole(x+i*w*.476,z+j*deep*.445,b,1.736,.056,timber)
    for j in [-1,1]:
        q.beam((x-.47*w,b+1.476,z+j*deep*.397),(x+.47*w,b+1.476,z+j*deep*.397),.071,q.oak)
    # The canvas is fixed at four pegs. Edge battens and a stitched hem
    # keep the fabric silhouette readable at medium distance.
    rg=Random(round(1481*x))
    accent=rg.choice([q.blue,indigo,copper,sage,(.553,.313,.152)])
    pitch=rg.uniform(.346,.578)
    fall=rg.uniform(.129,.274)
    for i in range(12):
        colour=tint(shade,.82 if i%3==0 else 1.018)
        def pt(k,m):
            t=k/12;v=m/4
            drop=fall*sin(pi*t)+.048*sin(4*pi*t)
            return (x+(t-.5)*w,b+1.756+pitch*sin(pi*v)-drop,z+deep*(v-.5))
        for k in range(4):
            uv=[(u/12,t/4,pitch) for u,t in [(i,k),(i,k+1),(i+1,k+1),(i+1,k)]]
            face([pt(i,k),pt(i,k+1),pt(i+1,k+1),pt(i+1,k)],colour,53,uv)
        left=pt(i,0);right=pt(i+1,0)
        face([left,right,(right[0],right[1]-.164,right[2]),((left[0]+right[0])/2,left[1]-.229,left[2]),(left[0],left[1]-.159,left[2])],tint(accent,.85 if i%3==0 else 1.11),54,[(i/12,0,0),((i+1)/12,0,0),((i+1)/12,0,1),((i+.5)/12,0,1),(i/12,0,1)])
        if i in [1,4,7,10]:
            q.beam(pt(i,0),pt(i,1),.018,wheat)
    for sign in [-1,1]:
        pole(x+w*.44*sign,z,b,1.732+pitch,.061,q.oak)
        q.beam((x+w*.44*sign,b+1.732+pitch,z),(x+w*.475*sign,b+1.704,z-deep*.438),.041,timber)
    # Side lanterns suspended by short cords. Emission follows the shared clock.
    u=x-w*.394
    q.beam((u,b+1.614,z-.71),(u,b+1.23,z-.71),.022,q.tar)
    box(u,z-.71,.161,.149,b+1.025,b+1.252,(.838,.562,.223),37)
    for t in [.99,1.244]:box(u,z-.71,.218,.191,b+t,b+t+.048,q.iron,27)
    for i in [-1,1]:
        q.beam((x+i*w*.477,b+1.696,z-deep*.441),(x+i*w*.599,b+.09,z-deep*.617),.021,timber)
    spots.append((x,z,w*.451))
def market(x,z,b,w,colour,seafood=True):
    obstacles.append((x,z,w*.57,1.078))
    counts['stands']+=1
    canopy(x,z,b,w,colour)
    details.suspended(x,z,b,w,seafood)
    for u in [-.387,.387]:
        for v in [-.38,.22]:pole(x+u*w,z+v,b,.446,.069,timber)
    box(x,z-.087,w*.882,.841,b+.384,b+.468,q.pine,27)
    for u in [-.412,.412]:box(x+u*w,z-.116,.064,.877,b+.462,b+.518,timber,27)
    box(x,z-.51,w*.864,.084,b+.073,b+.398,tint(q.pine,.821),27)
    side=x+w*.311
    pole(side,z-.208,b+.477,.67,.029,q.iron)
    q.beam((side-.219,b+1.091,z-.207),(side+.219,b+1.122,z-.207),.036,wheat)
    for sign in [-1,1]:
        u=side+sign*.2
        q.beam((u,b+1.104,z-.208),(u,b+.759,z-.208),.016,q.iron)
        sw.ring(u,z-.208,b+.722,.071,.061,.148,wheat,24,7)
    for k in range(6):
        a=x+(k-2.5)*w*.131
        if seafood:
            fish(a,z-.241,b+.469,U(1.06,1.39),U(.498,.682))
        elif k%2:basket(a,z-.198,b+.468,.936,1)
    for j in range(3):
        a=x+w*(-.338+.283*j);v=z-.848+U(-.14,.071)
        if not seafood and j==1:amphora(a,v,b,1.114)
        else:basket(a,v,b,.883,not seafood)
    for u in [-1,1]:
        # Slatted end boxes conceal the foot braces. Rack the canopy against a sail pole.
        box(x+u*w*.333,z-.41,.603,.449,b,b+.385,q.oak,27)
        for j in range(2):
            box(x+u*w*.333,z-.649,.632,.059,b+.073+j*.223,b+.124+j*.223,q.pine,27)
        q.beam((x+u*w*.471,b+.241,z+.625),(x+u*w*.467,b+1.684,z-.572),.047,timber)
    person(x+.056,z+.424,b,-pi*.5,trade=1)
    for j in range(2):
        t=U(-.33,.33)
        person(x+(.074 if j==0 else t*.59+(.178 if t>0 else -.178))*w,z-.993-.724*j,b,pi*.5,trade=2 if j==0 else 0)
def racks(x,z,b,w):
    # Nets sag between the pegs. The much finer strands are left out
    # once the lines would be subpixel at the rail camera.
    for i in [0.,.5,1.]:pole(x+w*i,z,b,1.634,.083,q.oak)
    def line(u,v):return x+u*w,b+1.52-.232*abs(sin(2*pi*u))-.944*v,z-.273*v
    for i in range(12):
        u=i/12;v=u+1/12
        q.beam(line(u,0),line(v,0),.048,timber)
        q.beam(line(u,1),line(v,1),.023,q.hemp)
        q.beam(line(u,0),line(min(1,u+.14),1),.021,q.hemp)
        q.beam(line(v,0),line(max(0,v-.14),1),.021,q.hemp)
        if i%2==0:
            a,y,d=line(u,.011);box(a,d,.126,.097,y-.098,y+.067,q.pine,27)
def compose():
    # Ribeira Velha. Keep a corridor to the church, and to the quay steps.
    for x,z,w,c in [(35.2,166.45,3.34,linen),(39.42,167.39,3.81,(.755,.453,.268)),(44.83,168.16,4.28,(.748,.698,.573)),(50.46,170.83,3.79,(.692,.389,.158)),(54.56,171.59,3.23,linen),(70.5,174.52,3.85,(.554,.331,.198)),(74.36,175.42,3.51,linen)]:
        market(x,z,at(x,z)+.014,w,c)
    racks(44.,165.66,at(44.,165.66),3.67);racks(65.24,171.35,at(65.24,171.35),3.186)
    barrow(54.49,169.18,at(54.49,169.18))
    barrow(69.43,176.61,at(69.43,176.61),True)
    for x,z in [(-89,143.41),(-81.21,142.43),(-55.27,151.38),(-48.46,152.96),(79.71,176.81),(88.42,178.77)]:
        market(x,z,at(x,z)+.02,3.44,pick([(.478,.392,.236),linen,(.441,.509,.448)]),False)
    for x in [-86,-75,-58,27,40,62,73,96]:
        z=bank(x)+1.536
        if abs(x-62)>1:
            for j in range(3):
                a=x-.548*j
                amphora(a,z,at(a,z),U(.713,1.08))
    for x,z in [(-85.64,142.98),(-71,141.6),(8,178),(-11,167),(13,166)]:
        barrow(x,z,2.093 if x> -20 else at(x,z),True)
    # Lanes along the quay skirt the ground-level stalls.
    for x in [-12.33,-4.42,4.05,12.81]:
        for z in [170.26,177.64,181.11,184.24]:
            if abs(x)<5 and z<178:continue
            person(x,z,2.087,walk=True,load=g.random()<.39)
    for x,z in [(35.74,162.61),(44.2,164.16),(50.99,166.76),(59.98,174.68),(60.31,177.41),(80.1,174.26),(-79.9,140.04),(-89,141.26),(-57,148.52),(-9.44,159.51),(.09,159.34),(8.41,159.5)]:
        person(x,z,2.096 if -20<x<20 else at(x,z)+.027,walk=True,load=g.random()<.595)
    for x,z in [(39,169.31),(47,171.74),(70,178),(54.3,173.13),(-72,146),(-92,143.75),(63,176.32),(49.67,167.82),(-78,143.22),(-57,152.7)]:
        for j in range(4):
            a=x+U(-.796,.79);t=z+U(-.632,.655)
            person(a,t,at(a,t)+.015,U(-pi,pi),load=j==0)
    print('market',dict(counts))
    def clear(x,z):
        return min(hypot(max(0,abs(x-a)-w),max(0,abs(z-d)-v))for a,d,w,v in obstacles)
    error=0;gap=100;clearance=100
    for x,b,z,slope in traffic:
        for a,d,w,v in obstacles:
            if abs(x-a)<2.78+w and abs(d-z)<.3+v:print("routing conflict",x,z,"with",a,d)
        for t in np.linspace(-2.48,2.48,80):
            error=max(error,abs(b+.008+slope*.001*t-level(x+t,z)))
            gap=min(gap,clear(x+t,z))
            clearance=min(clearance,z-bank(x+t))
    print('walk surface max error',round(error,4),'min quay setback',round(clearance,3),'stall and cart clearance',round(gap,3))
    print('static and moving base setback',min(v-bank(x) for x,v,h in feet))
    assert error<.114 and gap>.245 and clearance>.52
    assert all(v-bank(x)>.48 for x,v,h in feet)
def contacts():
    from scipy.ndimage import gaussian_filter
    path=base/'streets.rgba'
    atlas=np.fromfile(path,'u1').reshape(512,1024,4)
    contact=np.zeros((512,1024),'f')
    for x,z,r in spots:
        i=round((x+256)*2);j=round((z-108)*2)
        if 7<j<505 and 7<i<1017:
            a,b=np.mgrid[-6:7,-6:7]/2.
            v=contact[j-6:j+7,i-6:i+7]
            v[:]=np.maximum(v,np.exp(-((a*1.51)**2+b*b)/r**2))
    atlas[:,:,3]=np.clip(gaussian_filter(contact,.55)*255,0,255)
    atlas.tofile(path)

def landing():
    # Fishing skiffs are held on short painters below the market steps.
    # Use the same heave function for benches, nets, oars and strakes.
    for x,l,angle,trim in [(41.52,6.19,.135,indigo),(66.4,7.28,.184,(.461,.129,.055)),(-84.7,5.34,-.164,sage)]:
        z=bank(x)-3.899
        q.boats.append((x,z,l,angle))
        c,s=cos(angle),sin(angle)
        def pt(u,y,v):
            return x+(c*u-s*v)*l,y,z+(s*u+c*v)*l
        def plank(u,h,m):
            w=.142*max(.007,1-(2*u)**2)**.667
            return pt(u,h+(.26+.115*u)*(u*2)**4,m*w*max(.51,min(1,.751+h*.464)))
        for sign in [-1,1]:
            for j in range(20):
                t=j/20-.5;d=t+.05
                for h,y,color in [(-.66,-.047,q.tar),(-.047,.136,timber),(.136,.254,q.oak),(.254,.374,q.pine),(.374,.459,trim),(.459,.52,sw.sand),(.52,.567,trim),(.567,.606,timber)]:
                    a=[plank(t,h,sign),plank(t,y,sign),plank(d,y,sign),plank(d,h,sign)]
                    face(a if sign==-1 else a[::-1],tint(color,.933+.071*sin(41*t)),28)
                face([plank(t,.572,sign),plank(d,.572,sign),pt(d,.246,0),pt(t,.246,0)],timber,28,[(0,1,0)]*4)
            for u in [-.293,-.067,.22,.343]:
                w=.123*(1-3.5*u*u)
                face([pt(u-.017,.543,-w),pt(u-.017,.543,w),pt(u+.017,.543,w),pt(u+.017,.543,-w)],q.pine,28)
            q.beam(pt(sign*.5,.15,0),pt(sign*.511,.934,0),.092,timber,28,True)
        for j in range(2):
            q.beam(pt(.355,.774,.043+j*.025),pt(-.337,.419,-.138+j*.062),.045,sw.sand,28)
            q.beam(pt(-.275,.456,-.113+j*.051),pt(-.363,.404,-.145+j*.059),.123,q.oak,28)
        # A coiled line and a folded canvas bundle in the stern.
        for i in range(3):
            for j in range(14):
                def cord(k):return pt(.157+(.043-.009*i)*cos(k*pi/7),.613+i*.015,.014+(.045-.009*i)*sin(k*pi/7))
                q.beam(cord(j),cord(j+1),.029,wheat,28)
        for i in range(8):
            a=-.231+i*.019
            def bundle(u,v):return pt(u,.674+.088*cos(18*(u+.162))+.027*sin(u*125)-v*v*12,v)
            for v in [-.083,-.041,0,.041]:
                face([bundle(a,v),bundle(a,v+.041),bundle(a+.019,v+.041),bundle(a+.019,v)],tint(sage if x<50 else wheat,1+.12*sin(i)),28)
        for side in [-1,1]:
            a=pt(.483*side,.816,0);b=(x+side*l*.715,2.047,bank(x+side*l*.715)+.036)
            pole(b[0],b[2],1.73,.472,.127,timber)
            for j in range(9):
                def tether(i):
                    t=i/9
                    return (a[0]+t*(b[0]-a[0]),a[1]+t*(b[1]-a[1])-.422*sin(t*pi),a[2]+t*(b[2]-a[2]))
                aa,bb=tether(j),tether(j+1)
                v=[(aa[0],aa[1]-.016,aa[2]),(aa[0],aa[1]+.016,aa[2]),(bb[0],bb[1]+.016,bb[2]),(bb[0],bb[1]-.016,bb[2])]
                face(v,timber,45,[(1-j/9,0,0)]*2+[(1-(j+1)/9,0,0)]*2)
    clear=min(hypot(x-a,z-b)-.54*(l+d) for i,(x,z,l,_) in enumerate(q.boats) for a,b,d,_ in q.boats[:i])
    print('including skiffs',len(q.boats),'boat clearance',round(clear,3))
    assert clear>1.1
