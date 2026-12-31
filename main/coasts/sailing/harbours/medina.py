"""Sailing-scale compositions. Local landmarks are stylised, not surveyed footprints."""
import math

def build(i,span,depth,front,k,rise,rng,place,inlet,slope,ground,cx,cy,c,s):
    from math import sin,cos,hypot
    import numpy as np
    U=rng.uniform;pick=rng.choice
    hill=i==27
    D=min(232-front,157 if hill else depth*1.32)
    # Keep the outer parts of a low port open; hill towns gather on the
    # slope in an asymmetric wedge. Reserve several connected voids.
    cream='f0e4cd d8c9b7 e8d9bd e2d3be c3b398 f1e7d7 d9c5aa' if hill else 'dbbf97 e4cea8 f1dfc2 cdb18a c1aa89 ead6bb'
    lime=cream.split()
    cap='d8bd96 bca587 d9c6ac a98b68 b8a58b d5c1a1'.split()
    footprints=[]
    def reserve(x,y,w,d):footprints.append((x,y,.5*w,.5*d))
    def square(x,y,size,H):
        w=size
        place(x,y,w,w,H,.38,.07,7,'e5d3ae','b49568',3)
        place(x,y,w*1.24,w*1.24,.86,.22,.07,9,'ceb48a','a18962',0,H-.34)
        place(x,y,w*.58,w*.58,w*.82,w*.46,.07,7,'ecdcc5','8c7455',1,H+.71)
        reserve(x,y,w+3,w+3)
    def prayer(x,y,W,H):
        place(x,y,W,W*.8,H,.27,.12,8,'eee2c9','c7af8a',2)
        place(x,y,W*.66,W*.66,0,W*.31,.12,6,'e5d4b3','d8c5a6',0,H+.12)
        for hand in (-1,1):
            place(x+hand*.34*W,y-.24*W,.25*W,.25*W,0,W*.098,0,6,'dec8ac','dac8aa',0,H+.16)
        reserve(x,y,W+2,W*.88+3)
    if hill:
        # Waterfront prayer hall, separate ridge stronghold and staggered
        # vertical accents. Leave an open approach through the lower market.
        prayer(31,26,17,7.3);square(20,25,3.5,16.4)
        square(-50,45,3.7,16.8)
        prayer(-17,81,13.4,6.6);square(-8,78,2.8,13.6)
        for x,y,w,h in [(-27,131,26,8.7),(-40,125,8,11.6),(-13,129,8,10.),(-31,139,11,10.)]:
            place(x,y,w,10,h,.52,-.13,9,'bfa380','a68a61',1)
            reserve(x,y,w+1,12)
        for x,y,w in [(-74,9,14),(-61,11,11),(69,12,18),(80,11,7)]:
            place(x,y,w,9,5.2+U(-.6,.6),.27,slope(x),9,'c4aa83','ae906c',1)
            reserve(x,y,w,10)
    else:
        x=span*U(-.45,.45);y=min(D*.48,44.)
        prayer(x,y,13.,5.9);square(x-9.,y+3,2.85,U(13.,18.))
        if i in (25,28):
            square(.54*span,D*.53,3.0,16.7)
            prayer(-span*.49,D*.64,10.6,5.3)
    phase=U(-3,3)
    def possible(x,y,w,d):
        if any(abs(x-X)<w*.48+W+.15 and abs(y-Y)<d*.48+B+.15 for X,Y,W,B in footprints):return False
        z=front+k*x*x+y+inlet(x)
        if z+d*.5>249:return False
        r=hypot(w,d)*.5
        X=x+np.array([-r,-r,r,r,0]);Z=z+np.array([-r,r,-r,r,0])
        return ground(cx+c*X+s*Z,cy+s*X-c*Z).max()<-2
    target={25:144,26:68,27:191,28:93,92:54}[i]
    n=0
    # Irregular lots have a shared neighbourhood axis. Fit large masses
    # first, then inset small terraces and upper rooms into the gaps.
    for j in range(3200):
        if n>=target:break
        y=U(8.,D-6)
        t=y/D
        half=span*(.958-(.53 if hill else .31)*t**1.67)
        x=U(-half,half)+(-.27*span*t if hill else sin(phase+4*t)*.65*(span-half))
        if abs(x)>span-7:continue
        if abs(x-(8*sin(.047*y+phase)-.09*y))<3 or abs(x-49+16*t+5*sin(.09*y))<2.3:continue
        if t>.67 and abs(x)>.46*span and rng.random()<.47:continue
        size=1. if j<350 else .8 if j<1200 else .64
        w=U(5.7,12.6)*size;d=U(6.1,10.6)*size
        if not possible(x,y,w,d):continue
        cluster=.5+.5*math.sin(.056*x+.043*y+phase)
        floors=1+int(rng.random()<.33+.47*cluster)+int(hill and rng.random()<.16)
        H=U(2.15,2.93)*floors
        angle=.53*slope(x)+U(-.19,.19)+.29*sin(.064*x-.028*y+phase)
        wall=pick(lime)
        place(x,y,w,d,H,U(.11,.47),angle,8,wall,pick(cap),floors)
        reserve(x,y,w,d)
        if rng.random()<.31 and w>6:
            # A set-back upper chamber rather than a full extra storey.
            place(x+U(-.15,.15)*w,y+.09*d,w*U(.38,.68),d*.56,U(1.4,2.85),.17,
                  angle,8,pick(lime),pick(cap),1,H+.07)
        n+=1
    return n,max(depth,D)
