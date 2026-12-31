"""Build the secondary streets within the reserved footprints. All distribution
uses address-local state so it cannot reshuffle moorings, actors or landmarks."""
from math import sin,cos,pi
from random import Random
from collections import Counter
counts=Counter()

def infill(env,x,z,w,d,b,top,n,r,c,clay):
    bank,box,face,rect,tint,at=[env[k] for k in ('bank','box','face','rect','tint','at')]
    inland=z-bank(x)
    if inland<13 or inland>155 or abs(x)>252 or w<3.12 or d<3.11:return False
    g=Random(round(x*4987+z*8331))
    belt=sin(.052*x+.036*z)+.7*cos(.096*z-.041*x)
    t=g.random()
    if t>.72:return False
    # Long plots break into deep narrow shops, walled hillside courts, or
    # houses with a sheltered upper gallery. These use the same bay material.
    if w>4.79 and t<.345:kind='pair'
    elif t<.43 and inland>22 and n>=2:kind='yard'
    elif w>4.17 and n>=2 and t<.627:kind='gallery'
    elif inland>35 and belt<.35:kind='garden'
    else:return False
    counts[kind]+=1
    co,si=cos(r),sin(r)
    def p(u,y,v):return (x+co*u-si*v,y,z+si*u+co*v)
    def course(u,v,l,h,deep,col):
        # Keep the three exposed bands. The backs are inside the facade.
        a=p(u-l/2,h,v);d0=p(u+l/2,h,v)
        a1=p(u-l/2,h-.107,v);d1=p(u+l/2,h-.107,v)
        face([a1,a,d0,d1],tint(col,.76))
        face([a,p(u-l/2,h,v+deep),p(u+l/2,h,v+deep),d0],col)
    def cover(u,v,W,D,y,h,color,hip):
        a,Y,e=p(u,y,v)
        pts=rect(a,e,W+.177,D+.196,y,r)
        ridge=W*.5-hip
        shift=D*g.uniform(-.113,.138)
        A=p(u-ridge,y+h,v+shift)
        B=p(u+ridge,y+h+g.uniform(-.087,.087),v+shift)
        face([pts[0],A,B,pts[1]],color,21)
        face([pts[2],B,A,pts[3]],color,21)
        face([pts[1],B,pts[2]],color,21)
        face([pts[3],A,pts[0]],color,21)
    def block(u,v,W,D,y,Y,n0,color,upper=False):
        a,_,e=p(u,y,v)
        box(a,e,W,D,y,Y,color,20,r,n0,upper=upper,cap=False)
    h=top-b
    stone=env['limestone'];wood=g.choice([(.189,.119,.067),(.134,.214,.165),(.292,.163,.082)])
    if kind=='pair':
        split=w*g.uniform(-.104,.104)
        for side,left,right in [(-1,-w*.5,split-.012),(1,split+.012,w*.5)]:
            width=right-left
            u=.5*(left+right)
            cut=g.uniform(.03,.916)
            shade=g.choice([(.75,.563,.389),(.846,.829,.685),(.88,.677,.471),(.673,.737,.687)]) if side==1 else c
            N=max(1,n+g.choice([-1,-1,0,0,1])) if side==1 else n
            Y=b+h*(N/n)*g.uniform(.91,1.071)
            block(u,.5*cut,width,d-cut,b,Y,N,shade)
            # Stepped party wall. Eaves fall to the outer side of each plot.
            pitch=width*g.uniform(.238,.464)
            u0=u-width*.5;u1=u+width*.5
            j=u+g.uniform(-.2,.14)*width
            near=cut-d*.5-.13;far=d*.5+.105
            A=p(j,Y+pitch,near);B=p(j,Y+pitch-.05,far)
            a=p(u0,Y,near);b1=p(u1,Y,near);e=p(u0,Y,far);f=p(u1,Y,far)
            roof=tint(clay,g.uniform(.69,1.21))
            face([a,e,B,A],roof,21)
            face([b1,A,B,f],roof,21)
            face([a,A,b1],tint(shade,.84))
            face([e,f,B],shade)
            if inland<82:course(u,near-.037,width,Y,.204,stone)
    elif kind=='gallery':
        y=top-min(1.57,h/n)
        block(0,0,w,d,b,y,max(n-1,1),c)
        block(0,.379,w-.027,d-.81,y,top,1,tint(c,.678),True)
        front=-.5*d-.053
        course(0,front-.081,w+.146,y+.058,1.012,stone)
        m=max(3,round(w/1.46))
        for k in range(m+1):
            u=(k/m-.5)*(w-.172)
            a=.076 if k in (0,m) else .051
            face([p(u-a,y,front),p(u-a,top,front),p(u+a,top,front),p(u+a,y,front)],wood,27)
        face([p(-w*.5,y,front),p(-w*.5,y+.417,front),p(w*.5,y+.417,front),p(w*.5,y,front)],tint(c,.74))
        course(0,front-.063,w+.058,y+.493,.162,wood)
        course(0,front-.083,w+.123,top,.177,wood)
        cover(0,0,w,d,top,min(d,w)*.246,clay,w*.187)
    else:
        # A tall rear wing, stone garden enclosure and projecting wash house.
        cut=d*g.uniform(.253,.427)
        side=g.choice([-1,1])
        block(0,cut*.5,w,d-cut,b,top,n,c)
        cover(0,cut*.5,w,d-cut,top,(d-cut)*g.uniform(.217,.397),clay,w*.12)
        W=w*g.uniform(.336,.545)
        u=side*(w-W)*.5
        v=(cut-d)*.5-.074
        y=b+min(1.96,h*.59)
        a,_,e=p(u,b,v)
        box(a,e,W,cut+.03,b,y,tint(c,.77),23,r,cap=False)
        y0=min(top-.08,y+cut*.31)
        u0=u-W*.5-.052;u1=u+W*.5+.052
        v0=-d*.5-.174;v1=v0+cut+.135
        face([p(u0,y,v0),p(u0,y0,v1),p(u1,y0,v1),p(u1,y,v0)],tint(clay,.759),21)
        for j in [u0,u1]:
            q=[p(j,y,v0),p(j,y,v1),p(j,y0,v1)]
            face(q if j==u0 else q[::-1],c)
        L=w-W;U=-side*W*.5
        a,_,e=p(U,b,-d*.5+.076)
        box(a,e,L,.176,b-.07,b+.734,env['stone'],23,r)
        if kind=='garden' or inland<63:
            a,_,e=p(U,b,-d*.5+.69*cut)
            h0=g.uniform(1.63,3.47)
            i=g.randrange(12)
            R=min(L*.65,h0*.79)
            face([(a+(u-.5)*R*2,b+.245+h0*t,e+.27*u) for u,t in [(0,0),(1,0),(1,1),(0,1)]],
                (.143,.226,.096),9,[((i%4+.016+.968*u)*.25,(i//4+.016+.968*(1-t))*.25,.92) for u,t in [(0,0),(1,0),(1,1),(0,1)]])
    return True
