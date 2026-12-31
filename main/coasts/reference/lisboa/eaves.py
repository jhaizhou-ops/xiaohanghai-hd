"""Profiled caps, eaves, gables and attic openings. Local RNG preserves plot layout."""
from random import Random
from math import cos,sin,pi,sqrt
from stonework import Wall
def init(env):
    for k in ['box','rect','face','tint','ivory','stone','timber','limestone']:
        globals()[k]=env[k]
def rod(p,q,r,c,k=39):
    x,y,z=(q[i]-p[i] for i in range(3))
    l=max(.001,sqrt(x*x+z*z))
    # Break the long highlight into three curved facets.
    def at(a,i):
        t=pi*(i/3.-.5)
        return (a[0]+z/l*sin(t)*r,a[1]+r*cos(t),a[2]-x/l*sin(t)*r)
    for i in [0,1]:
        a,b=[(0,1),(1,3)][i]
        face([at(p,a),at(q,a),at(q,b),at(p,b)],tint(c,[.78,1.056][i]),k)
def roof(x,z,w,d,y,h,c,r=0,spire=False,profile=None,coat=None):
    rng=Random(round(741*x+191*z+113*y))
    tiled=not spire and min(w,d)>2.25
    large=w>20
    detail=tiled and abs(x)<212 and z<277
    # Broken roof spans and uneven hips in the narrow blocks.
    if tiled:
        c=tint(c,rng.uniform(.842,1.006))
        h*=rng.uniform(.869,1.22)
    hip=0. if spire else max(w-rng.uniform(.57,1.12)*d,w*.23)
    gabled=tiled and w<12 and rng.random()<.276
    if profile is not None:
        gabled=profile in ('end','row')
    if gabled:hip=w+.34
    p=rect(x,z,w+.34,d+.34,y,r)
    a,b=rect(x,z,hip,0,y+h,r)[:2]
    if profile:
        # Decentre ridges on adjoining roofs with unequal eaves.
        skew=rng.uniform(-.129,.155)*d
        a=(a[0]-skew*sin(r),a[1],a[2]+skew*cos(r))
        b=(b[0]-skew*sin(r),b[1],b[2]+skew*cos(r))
    if tiled:
        offset=rng.uniform(-.126,.147)
        b=(b[0],b[1]+offset,b[2])
        a=(a[0],a[1]-offset,a[2])
    face([p[0],a,b,p[1]] if hip else [p[0],a,p[1]],c,21)
    face([p[2],b,a,p[3]] if hip else [p[2],a,p[3]],c,21)
    if gabled:
        coat=tint(coat if coat is not None else limestone,rng.uniform(.78,.958))
        face([p[1],b,p[2]],coat,24);face([p[3],a,p[0]],coat,24)
    else:
        face([p[1],b,p[2]],c,21);face([p[3],a,p[0]],c,21)
    if profile=='end' and z<242 and abs(x)<200 and h>.681:
        # A recessed vent on the exposed gable, outlined by the end rafters.
        u,v=p[3],p[0]
        centre=((u[0]+v[0])*.5-.022*cos(r),(u[2]+v[2])*.5-.022*sin(r))
        wall=Wall(*centre,r-pi/2)
        f=min(h*.17,.199)
        wall.plane([(-f,y+h*.19),(-f,y+h*.19+f*1.66),(f,y+h*.19+f*1.66),(f,y+h*.19)],.027,(.116,.079,.047))
        # Pale lime fillets on a fraction of exposed party walls. Use a
        # single front strip per rake, keeping the irregular tile above it.
        if rng.random()<.64:
            off=(-.028*cos(r),-.028*sin(r))
            for toe in [u,v]:
                def rim(t,drop):
                    return (t[0]+off[0],t[1]-drop,t[2]+off[1])
                face([rim(toe,.127),rim(toe,0),rim(a,0),rim(a,.127)],limestone,24,[(-cos(r),0,-sin(r))]*4)
    if not detail or (z>227 and not large):return
    # Caps and the fascia meet the top surface along an edge, never a duplicate plane.
    for j in range(4):
        u,v=p[j-1],p[j]
        face([u,v,(v[0],y-.121,v[2]),(u[0],y-.121,u[2])],tint(c,.611),39)
    def lifted(p):return p[0],p[1]+.032,p[2]
    cover=tuple(.63*i+.37*j for i,j in zip(c,(.974,.593,.341)))
    rod(lifted(a),lifted(b),.129 if large else .09,cover)
    for i in range(0 if gabled else 4):
        rod(lifted(p[i]),lifted(a if i in (0,3) else b),.092,cover)
    if large or w>6.2 and rng.random()<.283 and abs(sin(r))<.7:
        # Dormers interrupt broad, otherwise continuous red planes.
        count=max(1,int(hip/5.34))
        for j in range(count):
            s=hip*((j+.5)/count-.5)
            u=x+cos(r)*s+sin(r)*d*.33
            v=z+sin(r)*s-cos(r)*d*.33
            b0=y+.31*h
            span=min(1.48,w*.236)
            h0=b0+span*.735
            box(u,v,span,1.125,b0-.41,h0,tint(stone,1.084),24,r)
            f=Wall(u+.569*sin(r),v-.569*cos(r),r)
            f.block(0,b0+.024,span*.53,span*.517,.032,.046,(.11,.125,.102))
            for i in range(4):f.block(0,b0+span*(.072+i*.115),span*.567,.042,.068,.066,timber)
            f.plane([(-span*.5,h0),(0,h0+.358*span),(span*.5,h0)],.011,limestone)
            for sign in [-1,1]:
                t=sign*span*.641
                face([f.p(0,h0+.391*span,.165),f.p(t,h0,.165),f.p(t,h0,-1.17),f.p(0,h0+.391*span,-1.17)],c,21,[(sign*.52*cos(r),.85,sign*.52*sin(r))]*4)
def chimney(x,z,top,r,h):
    rng=Random(round(17*x-397*z))
    col=tint(limestone,rng.uniform(.748,1.07))
    if rng.random()<.21:return
    crown=top+h*rng.uniform(.83,1.219)
    w=rng.uniform(.23,.507)
    cap=rng.uniform(.097,.216)
    if rng.random()<.39:col=tint(stone,rng.uniform(.58,.96))
    box(x,z,w,.327,top-.23,crown-cap,col,24,r)
    box(x,z,w+.112,.432,crown-cap-.018,crown,rng.choice([(.39,.255,.183),(.464,.338,.21),stone]),39,r)
    if rng.random()<.33:box(x,z,w*.574,.201,crown-.02,crown+.164,(.309,.172,.098),39,r)
