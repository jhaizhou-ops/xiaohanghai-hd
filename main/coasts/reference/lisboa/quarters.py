"""Street elevations, narrow merchant fronts, roof ridges, local gardens."""
from math import sin,cos,pi
from random import Random
import stonework as sw
rand=Random(2240);U=rand.uniform;pick=rand.choice
def init(env):
    for k in ['face','box','roof','pole','at','bank','tint','ivory','stone','timber','limestone','reserve','occupied','home','platform']:
        globals()[k]=env[k]
def tree(x,z,slim=False):
    y=at(x,z)
    h=U(4.26,9.69)
    col=pick([(.164,.259,.082),(.212,.282,.098),(.189,.308,.149),(.262,.356,.123)])
    def crown(a,b,c,w,h,r,lit):
        k=rand.randrange(12,16) if slim else rand.randrange(12)
        pos=[];uv=[]
        for u,v in [(0,0),(1,0),(1,1),(0,1)]:
            pos.append((a+(u-.5)*w*cos(r)+.062*w*v,b+h*v,c+(u-.5)*w*sin(r)+.16*h*v))
            uv.append(((k%4+.012+.976*u)*.25,(k//4+.012+.976*(1-v))*.25,lit))
        face(pos,col,9,uv)
    pole(x,z,y-.57,h*.62,.187)
    if slim:
        for j in [0,1]:crown(x,y+.029,z+j*.13,h*.536,h*(1-.195*j),U(-.73,.73),.741+j*.147)
    else:
        for a in range(5):
            t=a*2.398
            q=U(.164,.303)*h
            u,v=x+q*cos(t),z+q*sin(t)
            face([(x-.103,y+.196*h,z),(u,y+.626*h,v),(x+.115,y+.259*h,z)],timber)
            crown(u,y+h*U(.277,.465),v,h*U(.53,.793),h*U(.39,.631),U(-1,1),U(.7,1.04))
        crown(x,y+.54*h,z,h*.64,h*.56,U(-.83,.89),1.04)
def detail(x,z,w,d,b,top,n,r,c):
    f=sw.Wall(x+sin(r)*d*.5,z-cos(r)*d*.5,r)
    if z-bank(x)>62 or abs(x)>258:return
    # Timber gallery, eave line, ceramic frieze or plaster moulding.
    floor=(top-b)/n
    f.block(0,top-.31,w+.086,.097,.118,.221,stone)
    if n>1 and rand.random()<.61:
        f.block(0,b+floor-.136,w-.088,.138,.034,.106,limestone,33)
    if n>1 and rand.random()<.48:
        a=pick([-.18,0,.18])*w
        l=U(.46,.609)*w
        y=b+floor+.039
        f.block(a,y-.132,l+.2,.154,.307,.748,stone if rand.random()<.51 else timber)
        f.block(a,y+.45,l,.069,.628,.088,timber)
        m=max(3,round(l/.231))
        for i in range(m+1):
            f.block(a+l*(i/m-.5),y,.042 if i%3 else .067,.47,.624,.06,timber)
        for i in [-1,1]:
            s=a+i*l*.368
            f.plane([(s-.09,y-.14),(s+.09,y-.14),(s,y-.507)],.1,stone)
    if z-bank(x)<18 and abs(x)<197:
        for j in [-1,1]:f.block(j*(w/2-.143),b,.246,top-b,.043,.118,limestone,23)
        if rand.random()<.49:
            col=pick([(.683,.583,.389),(.418,.263,.154),(.234,.393,.37),(.527,.226,.129)])
            h=floor*.85+b
            depth=U(.73,1.21)
            for j in range(6):
                a=(j/6-.5)*.94*w;u=a+.94*w/6
                face([f.p(a,h-.355,depth),f.p(a,h,.04),f.p(u,h,.04),f.p(u,h-.355,depth)],col if j%2 else tint(ivory,.741),34)
                f.block((a+u)/2,h-.525,u-a,.17,depth,.023,col if j%2 else tint(ivory,.741),34)
            for a in [-.445*w,.445*w]:f.block(a,b,.073,h-b-.36,depth,.071,timber)
def terrace():
    # Vary block depth across the shore. Shared angles establish short streets.
    for start,end in [(-225,-137),(-130,-71),(-66,-40),(44,56),(69,105),(111,158),(167,231)]:
        x=start
        while x<end-2.7:
            w=min(U(3.17,6.27),end-x)
            d=U(4.15,6.67)
            a=x+w/2;b=bank(a);z=b+U(6.48,7.68)
            r=.25*(bank(a+2)-bank(a-2))
            if not occupied(a,z,w,d):
                h=at(a,z)
                home(a,z,w,d,h+.081,pick([2,2,3,3,3,4]),r)
                reserve(a,z,w,d)
            x+=w+(.141 if rand.random()<.78 else U(1.12,3.2))
    # Retaining walls and cypresses under the fort.
    for i in range(4):
        a=50+i*12;z=269+i*.63
        b=at(a,z)
        box(a,z,11.82,.739,b-2.5,b+1.06,stone,23)
        box(a,z,12,.93,b+1.04,b+1.25,limestone)
        for j in [-1,1]:tree(a+j*3,z+.93,True)

def frontage(x,z,w,d,b,top,n,r,c):
    if abs(x)>201 or n<2 or z-bank(x)>35:return
    # Independent RNG so façade work leaves the street pattern unchanged.
    g=Random(round(x*45456+z*898))
    f=sw.Wall(x+sin(r)*d*.5,z-cos(r)*d*.5,r)
    dy=(top-b)/n
    depth=.146
    if g.random()<.293:
        # Venetian shutters, broad cornice returns, two forward-projecting gallery types.
        rail=g.choice([(.244,.111,.048),(.141,.232,.211),(.292,.181,.098)])
        span=w*g.uniform(.47,.91)
        side=g.choice([-1,1])*(w-span)*.287
        y=top-dy
        f.block(side,y,span+.127,.109,.296,.644,rail)
        length=max(3,int(span/.449))
        for j in range(length+1):f.block(side+span*(j/length-.5),y+.1,.071,dy-.097,.519,.117,rail)
        for off,h in [(.175,.13),(.439,.088),(.78,.065),(.954,.077)]:
            f.block(side,y+off*dy,span+.1,h,.537,.138,rail)
        f.block(side,top-.053,span+.229,.127,.464,.801,sw.clay)
        for u in [-.45,0,.45]:
            t=side+span*u
            face([f.p(t-.076,y,.52),f.p(t+.076,y,.52),f.p(t+.051,y-.29,.052),f.p(t-.051,y-.29,.052)],rail)
    if z-bank(x)<11:
        # Shop piers, half-open warehouse doors, projecting trade signs.
        if g.random()<.72:
            count=max(2,round(w/1.43))
            for j in range(1,count):
                a=w*(j/count-.5)
                f.block(a,b,.14,dy,.09,.202,stone,23)
                f.block(a,b,.191,.199,.126,.241,limestone)
            u=w*.403
            f.block(u,b+dy+.16,.081,.1,.76,1.55,timber)
            f.block(u,b+dy-.34,.135,.493,1.23,.6,timber)
            f.block(u,b+dy-.28,.138,.365,1.23,.439,sw.gilt)
        if g.random()<.52:
            # Painted cloth and drying linens pinned between opposite shutters.
            u=g.uniform(-.31,.19)*w
            for i in range(3):
                col=g.choice([ivory,(.511,.218,.147),(.673,.628,.526),(.224,.375,.374)])
                a=u+i*.413
                v=b+dy+.494+.077*((i-1)**2)
                face([f.p(a,v,.633),f.p(a+.376,v-.03,.642),f.p(a+.391,v-.622,.809),f.p(a+.043,v-.596,.77)],col,34,[(sin(r),0,-cos(r))]*4)
