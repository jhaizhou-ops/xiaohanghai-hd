"""Quayside scene. Local trusses, dock gear, sail battens and handcarts."""
from math import sin,cos,pi,hypot,sqrt
from random import Random
import stonework as sw
import details
rand=Random(2941);U=rand.uniform;pick=rand.choice
hemp=(.476,.325,.166);tar=(.138,.087,.043);oak=(.445,.258,.117)
pine=(.577,.352,.171);iron=(.181,.164,.129);red=(.694,.206,.128);blue=(.076,.219,.243)
def beam(a,b,w,c,k=27,solid=False):
    x,y,z=[j-i for i,j in zip(a,b)]
    l=max(.001,hypot(x,y))
    u=(-y*w/l*.5,x*w/l*.5,0) if l>.001 else (w*.5,0,0)
    def plus(p,t):return tuple(i+t*j for i,j in zip(p,u))
    face([plus(a,-1),plus(a,1),plus(b,1),plus(b,-1)],c,k)
    if solid:
        u=(0,0,w*.5) if abs(z)<l else (0,w*.5,0)
        face([plus(a,-1),plus(a,1),plus(b,1),plus(b,-1)],c,k)
def barrel(x,z,b,s):
    # The iron hoops are bands in the material. Keep the bulge, rim and lid.
    details.profile(x,z,b,s,[(.266,0,.64),(.338,.413,1.),(.277,.811,.97)],oak,59,7)
    face([(x+.276*s*cos(j*2*pi/7),b+.811*s,z+.276*s*sin(j*2*pi/7)) for j in reversed(range(7))],pine,27)
def crate(x,z,b,s):
    box(x,z,s*.98,s*.88,b,b+s*.86,oak,27)
    beam((x-.411*s,b+.081*s,z-.451*s),(x+.411*s,b+.79*s,z-.451*s),.111*s,pine,27)
def crane(x,z,b):
    # King post with a scarfed jib and a stayed head. Paired cheeks hold the sheave.
    a=(x,b+4.76,z);t=(x+3.49,b+3.85,z-1.68)
    box(x,z,.293,.354,b,b+5.03,oak,27)
    for v in [-1,1]:
        beam((x+v*1.13,b,z),(x,b+2.67,z),.159,timber,solid=True)
        beam((x,b+.89,z+.126*v),(t[0],t[1],t[2]+.126*v),.191,oak,solid=True)
        beam((x,b+1.92,z),(x+1.49,b+2.11,z-.77),.113,oak)
    beam(a,t,.047,tar)
    for i in [-1,1]:
        beam((t[0]+.059*i,t[1],t[2]),(t[0]+.057*i,b+1.59,t[2]),.038,tar)
        beam((t[0],b+1.63,t[2]),(t[0]+i*.434,b+.991,t[2]),.036,tar)
    for y in [1.,1.3,4.67,4.81]:box(x,z,.36,.412,b+y,b+y+.084,iron)
    crate(t[0],t[2],b+.29,.88)
piers=[];steps=[]
def wharves():
    for i,x in enumerate([-193,-154,-99,-67,-44,-12,16,33,54,91,126,158,203]):
        z=bank(x);d=U(7,14);w=U(2.74,4.12)
        if i%3==2 or x==54:
            steps.append((x,z,w))
            for j in range(12):
                box(x,z+.47-j*.415,w*1.62,.441,-1.53,1.964-j*.189,limestone,23)
                for s in [-1,1]:box(x+s*w*.823,z+.48-j*.414,.361,.424,-1.49,2.36-j*.189,stone,23)
            continue
        piers.append((x,z,w,d))
        box(x,z-d*.5,w,d+.66,1.218,1.493,oak,27)
        for u in [-1,1]:
            h=x+w*.438*u
            box(h,z-d/2,.22,d+.69,.997,1.292,timber,27)
            for j in range(7):
                v=z-d*j/6.
                pole(h,v,-1.41,3.48,.238,timber)
                box(h,v,.271,.269,1.791,1.884,hemp,27)
                if j%2 and j<6:
                    beam((h,.24,v),(h,1.18,v-d/6),.139,oak,solid=True)
                if j==6:beam((x,.19,v),(h,1.18,v),.137,pine,solid=True)
        for j in range(int(d/.58)):
            box(x,z-j*.58,w+.025,.562,1.45,1.516,tint(pine,U(.648,1.08)),27)
        if x in (-154,-44,16,91,158):
            import trades
            trades.landing(x,z,1.52,w,d)
        else:crane(x-.59,z-2.49,1.52)
        for j in range(5):
            barrel(x+U(-.68,.69),z-d+.83+.726*j,1.54,U(.73,1.06))
        if x<-37 or x>45:stall(x-.61,bank(x)+2.26,1.76,3.57,pick([blue,timber,red]))
    # Mooring posts, iron ringbolts, timber rubbing strips.
    for x in range(-216,200,4):
        if -38<x<-19 or abs(x+12)<4 or abs(x-54)<4:continue
        z=bank(x)
        sw.ring(x,z+.19,1.71,.59,.182,.123,iron,27,7)
        sw.ring(x,z+.19,2.24,.116,.221,.198,iron,27,7)
        if x%12==0:
            for v in [x-.25,x+.25]:box(v,z-.251,.234,.24,-.73,1.66,tar,27)
lamps=[];boats=[]
def lantern(x,z,b):
    lamps.append((x,z))
    pole(x,z,b,2.41,.089,tar)
    box(x,z,.326,.31,b+2.27,b+2.39,iron)
    box(x,z,.226,.223,b+2.39,b+2.77,(1.,.694,.242),37)
    box(x,z,.37,.35,b+2.77,b+2.89,iron)
    roof(x,z,.146,.146,b+2.89,.267,iron,spire=True)
import riverboats
beams=[];ranges=[]
def hulk(x,z,l,r,sail):
    # Keep all original berths and the RNG sequence of the shore trade.
    pick([blue,(.566,.199,.092),tar])
    if sail:pick([(.946,.829,.637),(.573,.288,.183),(.856,.796,.684)])
    first=len(verts)
    beams.append(riverboats.craft(len(boats),x,z,l,r))
    ranges.append((first,len(verts)))
    boats.append((x,z,l,r))
def figure(x,z,b):
    import market
    market.person(x,z,b,market.U(-2.77,2.81))
def stall(x,z,b,w,c):
    # Pegged cloth with a low scalloped eave and a pitched ridge.
    for u in [-.46,.46]:
        for v in [-.794,.794]:pole(x+u*w,z+v,b,1.51,.075,timber)
    for i in range(7):
        def p(j,v):return (x+(j/7-.5)*w,b+1.755-.396*abs(v)-.13*sin(j*pi/7),z+v)
        for j in [-1,1]:face([p(i,j),p(i,0),p(i+1,0),p(i+1,j)],c if i%2 else tint(ivory,.84) if c!=timber else tint(timber,1.27),34)
        a=p(i,-1);v=p(i+1,-1)
        face([a,v,(v[0],v[1]-.17,v[2]),((a[0]+v[0])*.5,v[1]-.233,v[2]),(a[0],a[1]-.161,a[2])],c,34)
    box(x,z,w*.873,.96,b,b+.653,timber,27)
    for j in range(4):box(x+w*(j-1.5)*.214,z,.205*w,.862,b+.634,b+U(.695,.878),pick([red,pine,hemp,ivory]),27)
def furnish(env):
    for k in ['verts','box','face','pole','at','timber','tint','ivory','limestone','stone','bank','roof']:globals()[k]=env[k]
    wharves()
    for x in [-177,-147,-122,-104,-86,-73,-55,-41,29,48,66,83,102,122,157,183]:
        z=bank(x)+1.13;lantern(x,z,at(x,z))
    for x in [-19,-8,11,18]:lantern(x,158.42,2.12)
    for z in [150.,156.,167.,179.]:lantern(-20.62,z,2.21)
    for i,x in enumerate([-228,-173,-143,-115,-105,-86,-73,-55,-38,-19,-6,7,24,38,48,61,76,86,99,119,147,167,180,215]):
        hulk(x,bank(x)-U(15.8,21.6),U(4.35,8.22),U(-.75,.663),i%4 in (1,2))
    # Conservative plan-view envelope, including bowsprit and oars.
    clear=min(hypot(x-a,z-b)-.54*(l+d)
              for i,(x,z,l,_) in enumerate(boats)
              for a,b,d,_ in boats[:i])
    assert clear>1.1
    print('river craft',dict(riverboats.types))
    print('moored boats',len(boats),'minimum envelope clearance',round(clear,3))
    for i in range(56):
        x=U(-158,149)
        if -39<x<24 or 30<x<91 or -106<x<-52:continue
        z=bank(x)+U(1.65,3.1)
        if i%3==1:
            for m in range(4):
                a=x+(m%2)*.781;v=z+(m//2)*.846
                pick([barrel,crate])(a,v,at(a,v),U(.61,.96))
        for j in range(3):
            a=x+U(-1.74,1.81);v=z+U(-.61,.69)
            figure(a,v,at(a,v))
    for i in range(11):
        if i in [4,5]:continue
        stall(-13+2.83*i,U(161.24,165.4),2.119,2.86,pick([(.623,.391,.229),(.674,.613,.45),(.348,.371,.31),(.493,.259,.164)]))
    for i in range(39):
        xx=U(-16,17);zz=U(168,188)
        if hypot(xx-.11,zz-173)>3.4:figure(xx,zz,2.106)
    for i in range(15):
        x=U(-15,16);z=U(165,168)
        for m in range(3):pick([barrel,crate])(x+m*.646,z,2.09,U(.62,.955))
    for x,z,h in [(-28,153,22.33),(67,282,34),(.9,160.72,2.13),(-12,164,2.13)]:
        pole(x,z,h,5.34,.103,timber)
        for i in range(16):
            def point(j,y):return (x+.172*j,h+5.22+.071*sin(j*.471)-y,z+.146*sin(.67*j))
            face([point(i,0),point(i+1,0),point(i+1,1.44),point(i,1.44)],(.765,.699,.556),29,[(i/16,1,0),((i+1)/16,1,0),((i+1)/16,0,0),(i/16,0,0)])

def fittings():
    # Stone ramp blocks and braces below the landings.
    for x in [-178,-117,-91,-59,-47,-9,9,37,47,80,106,135]:
        z=bank(x)
        for i in [-1,1]:
            v=x+i*.382
            beam((v,-.37,z-.612),(v,2.23,z-.486),.097,oak,solid=True)
        for j in range(9):
            y=j*.26
            beam((x-.43,y,z-.59),(x+.43,y,z-.59),.073,oak,solid=True)
    for x in [-155,-103,-71,-51,38,73,94,114]:
        z=bank(x)+1.1
        for j in range(3):
            for k in range(2):pick([barrel,crate])(x+j*.69,z+k*.684,1.724,U(.627,.86))
    # A short colonnade of stone posts with sagging hemp between them.
    for x in [-18.2,4.1]:
        for j in range(5):
            pole(x+2.34*j,157.63,2.063,.637,.182,stone)
            if j==4:continue
            def cord(t):return x+2.34*(j+t),2.661-.213*sin(t*pi),157.63
            for m in range(5):beam(cord(m/5),cord((m+1)/5),.038,tar)

def bond():
    # The highest steps sit above the tide mark. A long coping stone over
    # each section lets the adjacent stones weather independently.
    g=Random(251)
    for a,b in [(-199,-158),(-149,-105),(-94,-71),(-62,-49),(-41,-37),
                (19,29),(36,49),(59,87),(96,122),(132,153),(164,193)]:
        x=a
        while x<b-.36:
            length=min(b-x,g.uniform(1.18,2.38))
            z1=bank(x);z2=bank(x+length)
            from math import atan2
            r=atan2(z2-z1,length)
            box(x+length*.5,(z1+z2)*.5-.078,hypot(length,z2-z1)-.019,.682,1.699,g.uniform(1.91,1.974),tint(limestone,g.uniform(.723,1.03)),23,r)
            x+=length
    # Mooring cleats and the tarred tie on the river tower's lower storey.
    for u in [-34.2,-30.8,-26.2,-22.84]:
        for i in range(2):
            v=145.376-i*.126
            beam((u-.277,2.25,v),(u+.277,2.25,v),.128,tar,solid=True)
            beam((u-.161,1.323,v),(u-.161,2.31,v),.126,timber)
            beam((u+.161,1.323,v),(u+.161,2.31,v),.126,timber)
    for u,z in [(-64.,139.),(-53.,145.),(54.,167.),(69.,170.),(84.,172.)]:
        for i in range(2):
            for j in range(3):
                a=u+.853*j;d=max(z+.791*i,bank(a)+1+.791*i)
                (barrel if j==0 else crate)(a,d,at(a,d),g.uniform(.66,1.04))
