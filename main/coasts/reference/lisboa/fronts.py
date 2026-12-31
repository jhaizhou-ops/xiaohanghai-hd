"""Plan each elevation as one house. Limit projecting joinery to river-facing rows."""
from math import sin,cos,pi,remainder
from random import Random
def layout(x,z,w,d,b,h,floors,r,k,j,upper=False):
    rng=Random(round(421*x+391*z))
    royal=k==22 or max(w,d)>19
    family=4 if royal else rng.choice([0,0,1,1,1,2,3,3])
    if j%2 and not royal:family=rng.choice([0,5,5,6,6,7])
    span=w if j%2==0 else d
    pitch=rng.uniform(1.49,2.02) if family!=4 else 1.978
    if family>=5:pitch*=1.18
    count=max(1,round(span/pitch))
    door=min(7,rng.randrange(count))
    key=family+8*door+64*rng.randrange(11)
    a=remainder(r+j*pi/2,2*pi)
    if a>=pi-.01:a-=.011
    return count, family, [(u*count,(v+8)*floors+64*upper,a+2*pi*key) for u,v in [(0,0),(0,1),(1,1),(1,0)]]

def joinery(env,x,z,w,d,b,h,n,r,count,family):
    if z-env['bank'](x)>37 or abs(x)>211 or family==4 or w<2.46 or n<2:return
    face=env['face']
    rng=Random(round(x*717+z*53))
    pitch=w/count
    dy=(h-b)/n
    def p(t,y,v):
        return x+t*cos(r)+(v+d/2)*sin(r),y,z+t*sin(r)-(v+d/2)*cos(r)
    offset=[.516,.494,.497,.451][family]
    tall=[.193,.253,.22,.31][family]
    half=[.142,.184,.161,.183][family]*pitch
    timber=rng.choice([(.21,.119,.068),(.112,.206,.196),(.293,.235,.155),(.231,.108,.054)])
    for floor in range(1,n):
        y=b+(floor+offset)*dy
        lo=y-tall*dy
        for j in range(count):
            t=pitch*(j+.5)-w/2
            if z-env['bank'](x)>22 and rng.random()<.49:continue
            # Two actual planes form the stone sill's leading edge and top.
            x0=t-half-.081;x1=t+half+.081
            face([p(x0,lo-.106,.117),p(x0,lo-.039,.117),p(x1,lo-.039,.117),p(x1,lo-.106,.117)],(.561,.473,.365))
            face([p(x0,lo-.039,.117),p(x1,lo-.039,.117),p(x1,lo-.029,.004),p(x0,lo-.029,.004)],(.908,.839,.692))
            if family in (2,3) or rng.random()>.55:continue
            for s in (-1,1):
                hinge=t+s*(half+.028)
                swing=rng.uniform(.26,1.15)
                tip=hinge+s*half*cos(swing)
                a=half*sin(swing)+.046
                hi=y+tall*dy
                pts=[p(hinge,lo,.032),p(hinge,hi,.032),p(tip,hi,a),p(tip,lo,a)]
                face(pts if s==1 else pts[::-1],timber,27)

def storeys(env,x,z,w,d,b,top,n,r,c,palace,clay):
    """Set upper additions back from the street, leaving a low tiled wing."""
    box,face,rect,bank=[env[k] for k in ['box','face','rect','bank']]
    rng=Random(round(z*1731+x*5771))
    if palace or w<4.08 or n<3 or z-bank(x)>116 or rng.random()>.353:
        box(x,z,w,d,b,top,c,22 if palace else 20,r,n,cap=False)
        return (x,z,w,d)
    drop=1 if n<=3 or rng.random()<.69 else 2
    level=top-(top-b)*drop/n
    s=rng.choice([-1,1])
    gap=w*rng.uniform(.226,.399)
    recess=rng.uniform(.11,.46)
    shift=s*(gap*.5-.043)
    dx,dz=cos(r),sin(r)
    nx=x+shift*dx-recess*.36*dz
    nz=z+shift*dz+recess*.36*dx
    box(x,z,w,d,b,level,c,20,r,n-drop)
    box(nx,nz,w-gap,d-recess,level,top,tuple(t*rng.uniform(.897,1.058) for t in c),20,r,drop,upper=True,cap=False)
    # The lean-to drains away from the party wall into a narrow eave.
    def p(t,v,h):return (x-s*t*dx-v*dz,level+h,z-s*t*dz+v*dx)
    l=w*.5-gap-.048;u=w*.5+.123;a=d*.5+.076
    h=gap*rng.uniform(.302,.487)
    pts=[p(l,-a,h),p(l,a,h),p(u,a,.04),p(u,-a,.04)]
    face(pts if s==-1 else pts[::-1],clay,21)
    for side in (-a,a):
        end=[p(l,side,.002),p(l,side,h),p(u,side,.04)]
        face(end if side*s>0 else end[::-1],c,24)
    return nx,nz,w-gap,d-recess
