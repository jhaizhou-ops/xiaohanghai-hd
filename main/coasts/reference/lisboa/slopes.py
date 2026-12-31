"""Terraces on the existing DEM, and street-facing roof profiles for the river chart."""
from math import sin,cos,pi,atan2,hypot
from random import Random
import numpy as np

def house(x,z,w,d,b,n,r,coat,tiles,rise):
    rng=Random(round(x*981+z*257))
    district=sin(x*.048-z*.028)+.57*cos(x*.086+z*.054)
    # Limewash, warm ochre, earth and soot. Pale gables connect neighboring lots.
    pigment=rng.choices([(1.08,1.09,1.06),(.97,.95,.88),(.94,.799,.691),(.807,.873,.864),(.975,.889,.79)],
                        weights=[5,4,2,2,3])[0]
    coat=np.array(coat)*pigment
    patina=rng.uniform(.68,1.076)
    if district<-.36:patina*=.839
    clay=np.array(tiles)*patina
    clay=.84*clay+.16*np.array([.357,.213,.142])
    # Groups of attached narrow tenements share parallel ridges. Taller,
    # deeper houses also present the occasional rendered gable to the river.
    strip=sin(.516*z-.166*x)+.34*cos(.241*x)
    across=strip>-.291 or w>1.4*d
    end=not across and d>w*.87 and rng.random()<.66
    profile='end' if end else 'row' if across and strip>.16 else 'hip'
    slope=(.61 if profile=='row' else .89 if end else .76)+rng.uniform(-.12,.12)
    return tuple(coat),tuple(clay),rise*slope,r if across else r+pi/2,profile

def gardens(env,plots,green):
    at,bank,face,rect=[env[t] for t in ['at','bank','face','rect']]
    g=Random(2251);U=g.uniform
    from scipy.spatial import cKDTree
    city=cKDTree(np.array(plots)[:,:2])
    count=[0,0]
    def shrub(x,z,h,w,tall=False):
        k=g.randrange(12,16) if tall else g.randrange(12)
        y=at(x,z)-min(h*.41,.76)
        tint=g.choice([(.114,.165,.074),(.111,.166,.119),(.188,.215,.108),(.142,.185,.098),(.108,.145,.061)])
        light=U(.75,1.09)
        uv=[];q=[]
        for u,v in [(0,0),(1,0),(1,1),(0,1)]:
            q.append((x+(u-.5)*w+.16*v,y+v*h,z+.23*(u-.5)*w))
            uv.append(((k%4+.012+.976*u)*.25,(k//4+.012+.976*(1-v))*.25,light))
        face(q,tint,9,uv);count[0]+=1
    def terrace(x,z,w,r,y,h,depth):
        # Stone retaining face running into the hillside with a pale cap.
        b=rect(x,z,w,depth,y-h,r)
        t=rect(x,z,w,depth,y,r)
        c=g.choice([(.429,.372,.287),(.515,.431,.332),(.39,.36,.284)])
        for j in (0,1,3):
            k=(j+1)%4
            face([b[j],t[j],t[k],b[k]],c,23)
        face(t[::-1],(.656,.569,.437),24);count[1]+=1
    for x,z in green:
        if abs(x)>250 or z>343 or z<bank(x)+16 or (abs(x+5)<35 and z<206):continue
        if abs(x-61)<5.2 and z<204:continue
        dx=(at(x+3,z)-at(x-3,z))/6
        dz=(at(x,z+3)-at(x,z-3))/6
        angle=atan2(-dx,max(.12,dz))*.68
        if abs(dz)+abs(dx)>.101 or g.random()<.35:
            width=U(4.2,7.9)
            y=at(x,z)+U(.27,1.05)
            terrace(x,z-1.56,width,angle,y,2.8,U(.8,2.21))
            if g.random()<.36:terrace(x-1.13,z+1.2,width*.72,angle+.051,y+1.09,2.74,1.68)
        for j in range(g.randint(3,7)):
            u=x+U(-3.6,3.6);v=z+U(-2.31,2.32)
            if city.query((u,v))[0]<2.27:continue
            slim=(j==0 and g.random()<.47)
            size=U(4.68,8.79) if slim else U(1.44,4.35)
            shrub(u,v,size,size*(.39 if slim else U(1.19,1.95)),slim)
    # Plant pockets in exposed sloping plots. Keep paths and public spaces free.
    for j in range(1040):
        x=U(-217,233);z=U(196,329)
        if z<bank(x)+19 or (abs(x+5)<36 and z<212):continue
        if abs(x-61)<8 and z<216 or (x-74)**2+(z-290)**2<23**2:continue
        if city.query((x,z))[0]<5.46:continue
        gradient=hypot(at(x-3,z)-at(x+3,z),at(x,z+3)-at(x,z-3))
        if gradient<.54:continue
        for k in range(g.randint(2,5)):
            u=x+U(-2.61,2.61);v=z+U(-1.28,1.28)
            h=U(2.2,4.86)
            shrub(u,v,h,h*U(1.12,1.89))
    # Recessed passage walls run between neighboring houses in the same row.
    # Leave long cross streets and the climb to the cathedral open.
    for i,(x,z,w,d,r) in enumerate(plots[:-1]):
        u,v,W,D,R=plots[i+1]
        gap=u-x-(w+W)/2
        if not (0<gap<1.1 and abs(v-z)<2.7 and abs(r-R)<.143 and abs(x)<224 and z<302):continue
        if g.random()>.66:continue
        a=x+w*.5+gap*.5;b=(v+z)*.5-min(d,D)*.255
        floor=at(a,b)
        terrace(a,b,gap+1.7,r+.013,floor+U(1.1,2.48),3.43,.58)
    print('terrace crowns / retaining walls',*count)
