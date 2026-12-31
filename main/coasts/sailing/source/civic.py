"""Model near relief on the seaward fronts of surveyed landmarks.
No substitute tower or street plan. The original parcel is the far silhouette.
All projections join the existing signed shore mesh and its shadow pass.
"""
from math import sin,cos,pi,hypot
from random import Random

WOOD,STONE=2,3
LIME=0xe4d2ae
GOLD=0xbf884b
LEAD=0x675f55

def ring(t,n,w,d,y,depth,color,mat,tier,az=0,radius=.5):
    # Keep the same angles as the masonry drum, including octagonal caps.
    def xy(j):
        a=j*2*pi/n+az
        return radius*w*cos(a),y,radius*d*sin(a)
    for j in range(n):
        t.pole(xy(j),xy(j+1),depth,color,tier,depth*.78,mat)

def dome(t,w,d,r,white):
    n=12 if w>=9 else 8
    rim=0xc6b79e if white else 0x827969
    ring(t,n,w,d,.077,.36,rim,STONE,1)
    ring(t,n,w,d,.43,.15,0x625946,STONE,2)
    # From the springing to the crown along the six/twelve actual gores.
    count=12 if (t.site in (18,22) and w>=9.) or w>6.3 else 6
    nodes=[0.,pi/6,pi/3,pi/2] if t.site in (18,22) and w>=9 else [0.,.69,pi/2]
    for j in range(count):
        a=2*pi*j/count
        for l,h in zip(nodes,nodes[1:]):
            def at(u):
                return .501*w*cos(u)*cos(a),r*sin(u)-.046,.501*d*cos(u)*sin(a)
            t.pole(at(l),at(h),.134 if w<10 else .186,0xb3a792 if white else 0x526064,1)
    ring(t,8,w,d,r-.015,.136,GOLD,WOOD,2,radius=.063)

def arcade(t,w,d,h,levels,upper,venice,portal):
    # Match the actual bay repeat and springing in skylineF. Recesses carry
    # deep unlit surfaces while archive mouldings take the directional light.
    tall=levels==2 and venice
    count=round(w*(.56 if tall else .28)) if venice else 1 if portal else round(w*.306)
    count=max(1,min(count,18))
    levels=1 if venice else max(1,levels)
    if h/levels<1.63 or w/count<1.29:return
    v=-d*.5
    floor=-.084 if upper else -1.76
    step=(h-floor)/levels
    pitch=w/count
    for row in range(levels):
        bottom=max(.025,floor+step*row)
        y0=floor+step*row
        spring=y0+step*(.56 if not venice else .46 if tall else .62)
        if bottom>spring-.1:continue
        rise=step*(.271 if not venice else .31 if tall else .32)
        reach=.34 if portal else .22
        cut=min(.32,pitch*.114)
        for j in range(count+1):
            x=pitch*(j-count*.5)
            if not j:x+=cut*.32
            if j==count:x-=cut*.32
            t.pole((x,bottom,v-.074),(x,spring,v-.074),cut*1.41,LIME,1,reach*1.39,STONE)
            t.block(x,v-.084,cut*1.99,reach*1.94,spring-.153,spring+.082,LIME,STONE,1)
            if j%2==0:t.block(x,v-.081,cut*1.84,reach*1.75,bottom-.17,bottom+.23,0xb7a88e,STONE,2)
            if j==count:continue
            x=(j+.5-count*.5)*pitch
            r=pitch*(.39 if venice else .35)
            # A short outer lip and radial voussoirs follow the actual opening.
            def arch(k,out,z):
                a=pi*k/8
                t0=sin(a)
                y=t0 if not venice else t0*(.71+.29*(1-abs(cos(a))))
                return x+(r+out)*cos(a),spring+(rise+out)*y,z
            for k in range(8):
                col=0xb9a588 if k%3==0 else 0xdccbaf
                thick=min(.185,.113*pitch)
                z=v-reach-.038*(k in (3,4))
                t.face([arch(k,0,z),arch(k,thick,z),arch(k+1,thick,z),arch(k+1,0,z)],col,STONE,.98,1,hint=(0,0,-1))
                t.face([arch(k,0,z),arch(k+1,0,z),arch(k+1,0,v+.042),arch(k,0,v+.042)],0x866f58,STONE,.64,1,hint=(0,-1,0))
            if portal:
                for s in (-1,1):
                    t.pole((x+s*r,bottom,v-.17),(x+s*r,spring,v-.17),cut*.83,0xc5aa84,1,cut,STONE)
        t.pole((-w*.509,y0+step-.09,v-.104),(w*.509,y0+step-.09,v-.104),.36,LIME,1,.19,STONE)

def gallery(t,w,d,h,roof):
    # Raised balcony and carved surround centred on the maritime façade.
    z=-.5*d
    u=min(2.48,.159*w);sill=.246*h
    t.block(0,z-.49,u*2.1,1.27,sill-.29,sill,LIME,STONE,1)
    for sign in (-1,1):
        x=u*sign
        t.pole((x*.73,sill-.97,z),(x*.73,sill-.21,z-1.03),.28,0xc8ab83,1,.27,STONE)
        t.pole((x*.85,sill,z-.13),(x*.85,h*.705,z-.13),.32,LIME,1,.44,STONE)
        t.pole((x*.97,h*.704,z-.12),(0,h*.883,z-.12),.32,LIME,1,.34,STONE)
        t.pole((x,sill+.91,z-.99),(x,sill+.91,z),.17,LIME,2,.18,STONE)
        t.block(x*.85,z-.16,.54,.55,h*.672,h*.723,LIME,STONE,1)
    for k in range(-5,6):
        x=u*k/5
        t.pole((x,sill,z-1.01),(x,sill+.88,z-1.01),.16,LIME,2)
    t.pole((-u-.1,sill+.89,z-1.),(u+.1,sill+.89,z-1.),.24,LIME,1,.17,STONE)

def pavilion(t,w,d,h,r,octagon):
    if octagon:
        # On a tiered pagoda the lean-out begins at the eave, not the wall.
        ring(t,8,w,d,h+.1,.19,0x353b3e,WOOD,1,pi/8,.676)
        ring(t,8,w,d,h-.21,.19,0x813928,WOOD,1,pi/8,.54)
        for j in range(8):
            x=cos(j*pi/4+pi/8)*w;z=sin(j*pi/4+pi/8)*d
            t.pole((x*.51,.01,z*.51),(x*.51,h,z*.51),.21,0x8b3827,1)
            t.pole((x*.49,h-.61,z*.49),(x*.66,h+.05,z*.66),.19,0x79422a,1)
            t.pole((x*.676,h+.18,z*.676),(x*.354,h+r+.08,z*.354),.21,0x60605b,1)
            t.pole((x*.638,h+.17,z*.638),(x*.705,h+.42,z*.705),.145,0x726e62,2)
        return
    y=h+.31
    z=-.5*d
    for sign in (-1,1):
        t.pole((-w*.615,y,sign*d*.616),(w*.615,y,sign*d*.616),.23,0x323536,1,.22)
        for side in (-1,1):
            t.pole((side*w*.306,h+r+.07,0),(side*w*.613,y+.137,sign*d*.613),.2,0x626563,1)
            t.pole((side*w*.585,y+.134,sign*d*.585),(side*w*.67,y+.52,sign*d*.669),.145,0x5d5d56,2)
    t.pole((-w*.33,h+r+.076,0),(w*.33,h+r+.076,0),.23,0x494d4b,1)
    bays=max(3,round(w/2.71))
    for k in range(bays+1):
        x=(k/bays-.5)*w*.954
        t.pole((x,.04,z-.062),(x,h+.15,z-.062),.197,0x803728,1)
        t.pole((x,h-.39,z),(x,h+.26,z*1.192),.214,0x994930,2)
        t.pole((x-.36,h-.16,z-.11),(x+.36,h-.16,z-.11),.21,0x976034,2)

def fortress(t,w,d,h,roundwork):
    if roundwork:
        for y in (h*.15,h-.46,h-.14):
            ring(t,6,w,d,y,.264,0x998a72 if y<h-.2 else LIME,STONE,1)
        for k in range(6):
            ang=k*pi/3
            for j in range(3):
                a=ang+pi/3*j/3
                u=(j+.5)/3
                x=w*.472*((1-u)*cos(ang)+u*cos(ang+pi/3))
                z=d*.472*((1-u)*sin(ang)+u*sin(ang+pi/3))
                t.pole((x,h-.98,z),(x*1.08,h-.29,z*1.08),.311,0x8b7860,2,.36,STONE)
        return
    z=-d*.5
    t.pole((-w*.511,h-.24,z-.12),(w*.511,h-.24,z-.12),.44,0xb2a089,1,.32,STONE)
    t.pole((-w*.49,h-.61,z-.07),(w*.49,h-.61,z-.07),.25,0x77644e,1,.13,STONE)
    if w>5:
        for j in range(max(1,int(w/2.2))):
            x=-w*.5+(j+.5)*w/max(1,int(w/2.2))
            t.pole((x,h-.89,z),(x,h-.37,z-.28),.18,0x958165,2,.18,STONE)

def build(t,lots):
    if t.site>=97:return
    # Shared budget. Reserve the densest ornament for civic silhouettes.
    key=t.site
    budget=7200 if key in (18,22,54,27,91,0,95,56,58,2,48) else 1900
    candidates=[]
    for p in lots:
        x,z,w,d,f,h,r,a,wall,tile,seed,tag=p
        if not tag&0x40000 or abs(x)>142 or z>205:continue
        kind=tag&15;fabric=(tag>>8)&255;role=(tag>>25)&7
        if fabric>=21:continue
        if kind==15 and w>3.1 and h>=2.63 and not fabric and not role:
            action=0 if tag&0x80000 else 3
        elif kind==6 and w>=5.8 and r>1.8:action=1
        elif key==54 and kind==10:action=1
        elif kind==3 and w>=7.55 and h>2. and r>.5 and not(key==54 and abs(d-5.4)<.01):action=4
        elif kind==0 and tag&0x80000:action=0
        elif kind==14 and w>4.7 and h>5 and (role==4 or key in (91,0)):action=2
        elif kind in (9,12) and w>5 and h>2.8 and (role==4 or kind==9):action=5
        else:continue
        candidates.append((action,z+.35*abs(x)-.85*h,p))
    start=sum(map(len,t.bands))
    for _,_,p in sorted(candidates):
        if sum(map(len,t.bands))-start>=6*budget:break
        x,z,w,d,f,h,r,a,wall,tile,seed,tag=p
        kind=tag&15;levels=(tag>>4)&15
        t.origin(x,f,z,a)
        if kind==6:
            t.origin(x,f+h,z,a)
            dome(t,w,d,r,key in (25,26,27,28))
        elif kind==15:arcade(t,w,d,h,levels,bool(tag&0x10000),bool(tag&0x80000),not levels)
        elif kind==0:gallery(t,w,d,h,r)
        elif kind in (3,10):pavilion(t,w,d,h,r,kind==10)
        else:fortress(t,w,d,h,kind==14)

def riverhouse(t,p,index):
    # Replace the cabin only. The pile feet, deck, approach and the channel
    # are the original static harbour survey, shared with the boat planner.
    x,z,w,d,y,h,r,angle,wall,tile,seed,tag=p
    t.origin(x,y,z,angle)
    rng=Random(79041+seed)
    bark=rng.choice((0x6c4029,0x643b25,0x70452b,0x573520))
    panel=rng.choice((0x987152,0x87674b,0xb4996a,0xa07c4c))
    ridge=rng.uniform(-.065,.065)*w
    rise=r*rng.uniform(.81,1.14)
    h*=rng.uniform(.86,1.06)
    face=-d*.5+rng.uniform(.68,1.45)
    high=bool(seed&8)
    for s in (-1,1):
        e=w*.546*s
        depth=d*.5+.41
        peak=h+rise+.15*high
        # Split the slope into four hand-laid courses with an uneven drip edge.
        for j in range(4):
            def slope(k,v):
                u=k*.25
                return ridge+(e-ridge)*u,peak-rise*u-.18*sin(u*pi)+.17*high*v*v/(depth*depth),v
            t.face([slope(j,-depth),slope(j,depth),slope(j+1,depth),slope(j+1,-depth)],
                   tile,0,.97-.023*j,0,hint=(s,1,0))
        t.pole((e,h,-depth),(e,h,depth),.23,bark,0)
        t.pole((e,h,-depth),(ridge,peak,-depth),.19,0x9f7850,0)
        for v in (face,d*.5) if s==1 else ():
            t.face([(-w*.5,h-.03,v),(w*.5,h-.03,v),(ridge,peak,v)],panel,1,.66,0,hint=(0,0,-1 if v<0 else 1))
            t.pole((-w*.51,h-.056,v-.06),(w*.51,h-.056,v-.06),.21,bark,0)
        t.face([(s*w*.48,0,face),(s*w*.48,0,d*.5),(s*w*.48,h,d*.5),(s*w*.48,h,face)],
               panel,1,(.7,.8,.42,.51),0,hint=(s,0,0))
        t.pole((s*w*.46,-.03,-d*.51),(s*w*.46,h+.05,-d*.51),.186,bark,0)
        t.pole((s*w*.46,h-.64,-d*.51),(s*w*.26,h,-d*.51),.145,bark)
        t.pole((s*w*.45,-1.91,-d*.406),(0,-.27,-d*.406),.17,bark,1)
    t.pole((ridge,peak,-d*.5-.76),(ridge,peak,d*.5+.53),.25,0x795136,1)
    t.face([(-w*.5,0,d*.5),(w*.5,0,d*.5),(w*.5,h,d*.5),(-w*.5,h,d*.5)],bark,1,.47,0,hint=(0,0,1))
    door=seed%3
    for j in range(4):
        u=w*(j/3-.5)
        t.pole((u,0,face-.06),(u,h,face-.06),.16,bark,0)
        if j==3 or j==door:continue
        other=u+w/3
        height=rng.choice((.44,.48,.91))*h
        t.face([(u,.05,face),(other,.05,face),(other,height,face),(u,height,face)],panel,1,(.86,.85,.56,.51),0,hint=(0,0,-1))
        t.pole((u,height,face-.08),(other,height,face-.08),.15,0x774f33,1)
        if height<h*.6:
            t.face([(u,h,face),(other,h,face),(other,h-.66,face-.54),(u,h-.66,face-.54)],0xc9a977,1,.81,1,hint=(0,1,-1))
        u*=.92
        t.pole((u,.8,-d*.51),(u+.92*w/3,.8,-d*.51),.115,0xb18a5e,1)
        for step in range(3):
            X=u+step*w/9
            t.pole((X,0,-d*.51),(X,.86,-d*.51),.105,bark,1)
