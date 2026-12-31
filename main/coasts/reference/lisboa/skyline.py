"""Read the north-bank skyline as a succession of quarters at ship scale.
Use the existing chart elevations and the same crown atlas as the foreground."""
from random import Random
from math import sin,cos,pi
import numpy as np
def palette(x,z,wall,roof):
    belt=sin(.053*x+.022*z)+.65*cos(.075*z-.017*x)
    salt=sin(x*.039-z*.053)+cos(z*.087+x*.06)
    wash=np.array([1.049,.987,.86]) if belt>.45 else np.array([.887,.986,1.086]) if belt<-.43 else [1.035,1.012,.99]
    base=np.array([.697,.289,.131]) if salt>-.1 else np.array([.526,.191,.095]) if belt<.21 else np.array([.453,.234,.163])
    # Different tiles age together on contiguous runs of houses.
    return tuple(wall*np.array(wash)),tuple(np.array(roof)*.563+base*.487)
def ridge(env,plots):
    at,bank,tree,face,box,stone=[env[t] for t in ['at','bank','tree','face','box','stone']]
    g=Random(1919);U=g.uniform
    from scipy.spatial import cKDTree
    city=cKDTree(np.array(plots)[:,:2])
    total=0
    # Keep existing hills; add groups of dark canopies following the skyline.
    for centre,z0,length,depth in [(-246,331,84,72),(-127,323,63,63),(-22,364,51,48),
                                   (74,338,66,37),(183,356,74,58),(289,365,84,66),
                                   (-307,429,104,47),(-121,427,123,42),(89,435,128,36),(335,387,95,58),
                                   (-195,243,31,26),(-83,246,28,31),(106,249,23,26),
                                   (147,279,30,17),(-32,238,24,27),(211,293,38,30)]:
        for j in range(round(length*depth*(.016 if z0>=380 else .061))):
            a=U(0,pi*2);t=U(.02,1)**.61
            x=centre+t*cos(a)*length; z=z0+t*sin(a)*depth
            if z<bank(x)+21 or at(x,z)<4.1:continue
            if (x-74)**2+(z-290)**2<24**2:continue
            if city.query((x,z))[0]<3.55:continue
            for i in range(2 if z<303 else 3):
                cx=x+U(-3.2,3.2);cz=z+U(-2.4,2.4)
                y=at(cx,cz)-.341
                size=U(3.25,7.43) if z>300 else U(2.53,5.415)
                k=g.randrange(12) if i else g.randrange(12,16)
                r=size*(.389 if k>=12 else U(.763,1.175))
                c=g.choice([(.127,.204,.087),(.162,.244,.142),(.23,.29,.083),(.121,.198,.126)])
                if k<12: y-=.53
                pos=[];uv=[]
                light=U(.73,1.161)
                for u,v in [(0,0),(1,0),(1,1),(0,1)]:
                    pos.append((cx+(2*u-1)*r+.29*v,y+size*1.31*v,cz+(u-.5)*.42*r))
                    uv.append(((k%4+.012+.976*u)*.25,(k//4+.012+.976*(1-v))*.25,light))
                face(pos,c,9,uv)
                total+=1
    # Terraced stone wings flank the summit and descend with the terrain.
    for sign in (-1,1):
        for j in range(8):
            x=74+sign*(26.5+j*3.21)
            z=267.2+j*2.35+1.411*cos(j*.8)
            b=at(x,z)
            box(x,z,4.39,.78,b-2.71,b+2.88,stone,23,sign*.61)
            box(x,z,4.41,.932,b+2.86,b+3.17,(.856,.763,.592),24,sign*.61)
            if j in (2,7):
                box(x,z,3.57,3.4,b-2.41,b+5.36,(.761,.679,.516),23)
                box(x,z,3.87,3.64,b+5.28,b+5.64,stone)
                for u in [-1.3,0,1.3]:box(x+u,z-1.41,.734,.697,b+5.62,b+6.34,stone)
    print('ridge crowns',total)
