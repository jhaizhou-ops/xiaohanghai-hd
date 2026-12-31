"""Static wharf trades. Use the existing shadow, paving, and reflection passes."""
from math import sin,cos,pi,hypot
from random import Random
import numpy as np
from scipy.spatial import cKDTree
import wharf as wh
import market
g=Random(431)
U=g.uniform
sails=[(.472,.274,.141),(.521,.476,.329),(.242,.278,.212),(.206,.241,.271),(.636,.47,.281)]
def shelter(x,z,y,w,d,index):
    """Uneven canvas roof, short end posts and two visible tension ropes."""
    col=sails[index%len(sails)]
    h=U(1.67,2.19)
    def top(t,s):
        return x+(t-.5)*w,y+h-.124*sin(pi*t)-abs(s)*(.367+.129*t)+.107*t,z+d*.5*s
    for s in [-1,1]:
        for i in range(5):
            a=i/5;b=(i+1)/5
            A=top(a,s);B=top(b,s)
            pts=[A,top(a,0),top(b,0),B]
            wh.face(pts if s<0 else pts[::-1],wh.tint(col,U(.95,1.1)),34)
            if s<0:
                wh.face([A,B,(B[0],B[1]-.178,B[2]),(A[0],A[1]-.151,A[2])],wh.tint(col,.76),34)
        for t in [0,1]:
            a,b,c=top(t,s)
            wh.beam((a,y,c),(a,b,c),.098,wh.oak,27,True)
            wh.beam((a,y+.771,c),top(t,0),.052,wh.hemp)
    wh.beam(top(0,0),top(1,0),.087,wh.oak,27,True)
def pack(x,z,y,w,d,h,col):
    # Rounded shoulders read as a wrapped bale at the locked viewing distance.
    sets=[wh.rect(x,z,w*a,d*b,y+h*j,0) for a,b,j in [(.97,.94,0),(1.,1.,.74),(.83,.796,1.)]]
    for a,b in zip(sets,sets[1:]):
        for k in [0,1,3]:
            i=(k+1)%4
            wh.face([a[k],b[k],b[i],a[i]],col,34)
    wh.face(sets[-1][::-1],wh.tint(col,1.08),34)
    for t in [-.237,.237]:
        X=x+w*t
        line=[(X,y,z-d*.484),(X,y+h*.746,z-d*.514),(X,y+h+.018,z-d*.406),(X,y+h+.018,z+d*.401)]
        for a,b in zip(line,line[1:]):wh.beam(a,b,.045,wh.tar)
def landing(x,z,y,w,d):
    # A fishing stage in place of every second heavy crane.
    shelter(x,z-d*.445,y,w*.813,2.64,g.randrange(5))
    for s in (-1,1):
        a=x+.365*w*s
        wh.beam((a,y,z-1.2),(a,y+2.67,z-1.2),.117,wh.oak,27,True)
    wh.beam((x-.36*w,y+2.36,z-1.2),(x+.36*w,y+2.36,z-1.2),.076,wh.tar)
def load(env):
    wh.rect=env['rect']
    # Measure clearances against stalls, doorways, the animated walking
    # envelopes and already furnished ground before adding any cargo.
    v=np.asarray(env['verts'],dtype='f')
    u,h,z=v[:,:3].T
    strip=(h>1.893)&(h<4.6)&(abs(u)<179)&(z-env['bank'](u)<10)
    close=cKDTree(v[strip][:,[0,2]])
    walls=env['blocks']
    zones=list(market.obstacles)
    zones.extend((a,b,2.48,.21) for a,_,b,_ in market.traffic)
    zones.extend((a,b,.21,.21) for a,b,_ in market.feet)
    zones.extend((a,b,.48*w,1.49) for a,b,w,d in wh.piers)
    zones.extend((a,b,.96*w,1.58) for a,b,w in wh.steps)
    placed=[]
    minimum=999.
    for centre in [-137,-115,-98,-86,-75,-61,-48,26,38,52,73,86,107,132,150]:
        added=0
        for trial in range(80):
            if added>=3:break
            x=centre+U(-7.66,7.66)
            if -39<x<24 or 56.3<x<65:continue
            z=wh.bank(x)+U(1.27,4.46)
            a=U(.768,1.46);b=U(.41,.728)
            if z-b<max(wh.bank(x-a),wh.bank(x+a))+.472:continue
            if any(abs(x-u)<a+w+.286 and abs(z-t)<b+d+.298 for u,t,w,d in walls):continue
            if any(abs(x-u)<a+w+.29 and abs(z-t)<b+d+.29 for u,t,w,d in zones):continue
            if close.query((x,z))[0]<hypot(a,b)+.111:continue
            y=market.level(x,z)
            r=min(hypot(max(0,abs(x-u)-a-2.48),max(0,abs(z-t)-b)) for u,_,t,_ in market.traffic)
            minimum=min(minimum,r)
            placed.append((x,z,a,b))
            zones.append((x,z,a,b))
            market.spots.append((x,z,a*.836))
            if len(placed)%3==1:
                for j in range(g.randint(3,5)):
                    wh.box(x+U(-.076,.063),z,1.78*a,b*1.67,y+.177*j-.046,y+.177*(j+1)-.052,wh.tint(wh.pine,U(.563,1.06)),27,U(-.049,.049))
                for q in [-.541,.541]:
                    wh.beam((x+a*q,y,z-b*.85),(x+a*q,y+.177*(j+1),z-b*.85),.067,wh.tar)
            else:
                t=U(.42,.692)
                for s in [-1,1]:pack(x+.487*a*s,z,y-.047,a*.928,b*1.73,t,g.choice(sails))
                if g.random()<.8:pack(x+U(-.16,.16),z,y+t-.044,a*.857,b*1.46,t*.891,g.choice(sails))
            if a>1.1 and added==0 and g.random()<.76:shelter(x,z,y,1.98*a,1.94*b,len(placed))
            added+=1
    print('wharf loads',len(placed),'closest moving centre',round(minimum,3))
    assert minimum>.44
    # Fenders, loops and reinforced masonry on exposed portions of the edge.
    for x in [-159,-139,-125,-114,-106,-86,-79,-73,-55,-52,-41,29,39,46,49,68,77,85,96,101,109,117,142]:
        if any(abs(x-u)<w*.95+1 for u,_,w in wh.steps):continue
        z=wh.bank(x)
        w=U(.71,1.23)
        wh.box(x,z-.248,w,.681,-.82,1.629,wh.tint(wh.stone,U(.64,.89)),23)
        wh.box(x,z-.29,w+.201,.764,1.611,1.86,wh.limestone,24)
        for j in [-1,1]:
            a=x+j*.362*w
            wh.box(a,z-.653,.151,.158,-.62,U(1.673,2.064),wh.tar,27)
        for k in range(5):
            def line(t):return x+w*.753*(t-.5),1.53-.44*sin(pi*t),z-.768-.047*sin(pi*t)
            wh.beam(line(k/5),line((k+1)/5),.061,wh.hemp)
