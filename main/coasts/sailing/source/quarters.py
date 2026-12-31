"""Offline side districts along curved shorelines. Coordinates use the harbour's
local tangent and inland offset. No expansion may change a navigation sample."""
from math import sin,cos,hypot,atan2
from random import Random

# Half-width and inland retreat per unit past either end of the original
# survey. Narrow straits and the Zuiderzee waypoint constrain these widths.
plans={
    0:(219,.28,.38),2:(148,.6,.43),5:(202,.26,1.04),10:(184,.35,1.24),
    18:(235,.23,.31),22:(232,1.04,.23),27:(171,.49,1.32),
    47:(194,.29,.32),50:(204,.23,.43),54:(233,1.03,.21),
    56:(181,.35,1.13),59:(220,.42,.24),61:(196,.55,1.02),95:(216,.55,.24)
}
def outside(x,radius,slope):
    a=abs(x)-radius
    return a*slope+3.65*sin(.069*a)*min(1.,a/22.)

def build(i,span,batch,shore,contour,depth_at,add,dome,keep):
    if i not in plans:return
    width,left,right=plans[i]
    rng=Random(78233+401*i);U=rng.uniform
    stone=0xb49f81;tile=0x975238;lime=0xe0d2b8
    ink=0x454647;umber=0x72503d
    def at(x,z,w,d,h,r,k,col,cap,base=None,angle=0.,levels=1,small=False):
        return add(x,z-shore(x),w,d,h,r,k,col,cap,base,angle,levels,small)
    def quay(u,end):
        step=6.4
        x=u
        while x+step<=end:
            z0=shore(x);z1=shore(x+step)
            yaw=atan2(z1-z0,step)
            length=hypot(step,z1-z0)+.21
            mid=x+step*.5;z=(z0+z1)*.5+1.65
            if depth_at(mid,z,length,3.61,yaw)<8.5:
                # Standard parcels are furnished with cargo and moored boats.
                batch.append((mid,z,length,3.61,1.54,.23,0.,yaw,0x877867,0xb3a18e,rng.getrandbits(24),4))
            x+=step
    def curtain(x,z,X,Z,h,col=stone):
        n=max(1,round(hypot(X-x,Z-z)/8));a=atan2(Z-z,X-x)
        for j in range(n):
            t=(j+.5)/n;u=x+(X-x)*t;b=z+(Z-z)*t
            w=hypot(X-x,Z-z)/n+.25
            y=at(u,b,w,1.98,h,.13,12,col,0x806754,angle=a)
            at(u,b,w+.14,2.22,.42,.1,12,0xd7c3a0,0x866a55,y+.04,a,small=True)
    def campanile(u,v,h):
        keep(u,v,10,11)
        b=add(u,v,4.41,4.51,h,.23,7,0xa36147,0x905b44,levels=3)
        add(u,v,4.96,4.97,3.14,1.58,15,lime,tile,b)
        add(u,v,2.67,2.57,1.1,3.36,5,0xbfa688,0x57746c,b+4.23)
    def salt(u,v,w,d):
        keep(u,v,w+1,d+2)
        add(u,v,w,d,U(3.55,4.95),2.45,1,0xc19974,tile,a=.035)
        add(u,v-d*.5-.06,w*.65,.23,3.12,.23,15,0xd9cbad,0xa59980)
    if i==18:
        # Looking from the basin: state yards and the enclosed water gate
        # east of San Marco; salt stores on the Dorsoduro side.
        quay(-197,-117);quay(107,145);quay(169,209)
        keep(157,49,78,111)
        for u in (145.7,168.3):
            z=shore(u)+13.6
            top=at(u,z,6.75,7.12,10.97,.35,9,0xa26349,0x85573f,levels=2)
            at(u,z,7.39,7.41,1.51,3.63,5,0xce9e74,0x9d5434,top+.03)
            for sign in (-1,1):
                at(u+2.8*sign,z-3.48,.59,.48,11.09,.25,12,0xdab58a,stone)
        for u,X in [(119,143),(171,199)]:
            curtain(u,shore(u)+13,X,shore(X)+13,5.4,0xa6674b)
        for u in (120,195):
            curtain(u,shore(u)+13,u,shore(u)+87,4.9,0x9b6547)
        curtain(120,shore(120)+87,195,shore(195)+87,4.4,0xad7155)
        # Covered slips with the open ends facing the working basin.
        for sign in (-1,1):
            u=157+sign*28.2
            for v in (32,43,54):
                a=sign*1.570796
                z=shore(157)+v
                at(u,z,10.4,14.35,5.66,2.68,1,0xb57351,tile,angle=a)
                at(u-7.16*sign,z,9.99,1.33,5.05,.28,15,0xc99470,stone,angle=a)
        for j in range(6):
            u=127+j*11.07;z=shore(157)+73.4
            at(u,z,10.85,12.2,5.58,2.7,1,0xb37454,tile)
        # Low parallel sheds by the salt quay. Leave open work courts.
        for j,u in enumerate((-183,-173,-162,-152)):
            salt(u,18+.95*j,9.39,17.5-1.19*j)
        campanile(-138,62,14.3)
        keep(-148,71,15,25)
        add(-148,71,13.71,22.86,8.73,4.16,1,0xe0c6a1,0x904732)
        keep(-200,57,16,66)
        # The long wall and open timber cranes identify the yards on approach.
        for u in (123,135,178,193):
            v=8.2
            for dx in (-1.36,0,1.36):
                add(u+dx,v,.44,.55,3.98,.12,12,0x67442c,0x906444,detail=False)
            add(u,v,4.02,.81,.43,.13,12,0x815739,0x6c492b,5.41)
            for j in (-1,1):
                add(u+j*1.4,v+1.61,1.73,2.62,1.44,.08,12,0x967353,0xaa8d64)
        for j in range(5):
            u=122+5.2*j
            add(u,12.2,.84,3.43,5.88,.6,12,0xbe8863,0x934c34)
        for j in range(6):
            u=172+5.08*j
            add(u,12.1,.84,3.45,5.88,.6,12,0xbd8766,0x944939)
    elif i==22:
        # Sarayburnu. Keep the outer garden free of merchant streets.
        # The raised rooms of Sepetciler sit on the old seawall.
        keep(-166,53,72,142)
        for u,X in [(-208,-181),(-181,-156),(-156,-131),(-131,-112)]:
            curtain(u,shore(u)+10,X,shore(X)+10,4.75,0x9d8974)
        for u in (-203,-174,-124):
            add(u,10,6,6,6.61,.38,9,0xaa967a,0xa3917c,a=-.7)
        u=-152;z=shore(u)+12
        y=at(u,z,23,9.12,5.87,.19,15,0xc7ac8b,0xad947b,angle=-.75)
        at(u,z,24.1,9.65,3.54,2.49,0,0xdabe91,0x626766,y+.1,-.75)
        at(u-2.4,z-2.6,9.22,7.5,5.55,.26,15,0xe3c6a3,0x695e4b,y,-.75)
        dome(u-2.4,z-2.6-shore(u-2.4),7.39,y+5.68,3.51,0x6c7271)
        for x,v,w in [(-166,81,19),(-185,70,10.6),(-142,76,13.72)]:
            cap=add(x,v,w,8.5,5.23,2.85,0,0xd0b491,0x736853,a=-.3,levels=2)
            add(x,v,w*.72,6.7,1.61,1.98,0,0xe0c49c,0x646865,cap+1.77,-.3)
        # Eminönü to Tahtakale, domestic wood quarters on the steep sides.
        # The bezesten forecourt and the mosque above shops are public voids.
        keep(-15,54,36,34)
        for j in range(5):
            u=-23.1;v=38.7+4.75*j
            b=add(u,v,7.43,4.57,4.24,.24,15,0xc8a37a,0x787671)
            dome(u,v,4.25,b+.18,1.86)
        u=-4;v=51
        y=add(u,v,16.3,13,4.65,.38,15,0xd7bf94,0x857360)
        top=add(u,v,12.2,10.8,6.31,.33,7,0xd4c5ab,0x6c7371,y+.25,levels=2)
        dome(u,v,10.4,top+.19,5.2,0x767d7d)
        add(u+6.5,v-3.5,1.17,1.17,13.7,3.64,14,0xd8c9ac,0x616663,y+.25)
        add(u+6.5,v-3.5,2.12,2.12,.44,.09,12,lime,stone,y+10.95)
        quay(108,190)
        for j,u in enumerate((121,135,152,165,176)):
            keep(u,13+j%2,12,14)
            add(u,13+j%2,11.1,12.45,4.21+.41*(j%3),2.17,0,0xb5916b,0x7f4535,a=.19)
        # A merchant han: thick lower arcade with four wings around a court.
        u=133;z=shore(u)+47
        keep(u,47,39,33)
        for a,b,w,d in [(0,-11,32,6),(0,11,32,6),(-13,0,6,16),(13,0,6,16)]:
            h=at(u+a,z+b,w,d,3.33,.11,15,0xcdbb95,0xac8467)
            at(u+a,z+b,w,d,3.02,1.96,0,0xc59973,tile,h+.1)
    elif i==54:
        # Wall continuation, warehouses, river steps and vegetable land.
        quay(102,172)
        curtain(94,shore(94)+52,122,shore(122)+59,4.3,0x878178)
        curtain(122,shore(122)+59,157,shore(157)+81,4.37,0x878178)
        keep(125,66,38,33)
        keep(154,78,25,24)
        for u,v,w,d in [(116,15,16,7),(134,18,14,9),(147,21,9.5,11),(161,22,14.7,8.3)]:
            keep(u,v,w+1,d+1)
            add(u,v,w,d,3.65,2.06,3,0xcbbb9f,ink,a=.12)
            add(u,v-d*.48,w*.98,.36,2.97,.48,15,0x976746,ink,a=.12)
        for u,v in [(111,36),(135,42),(-165,37)]:
            keep(u,v,18,16)
            z=shore(u)+v
            at(u,z+4.65,15.36,5.61,3.26,2.25,3,0xe0d3b6,ink)
            for s in (-1,1):at(u+5.8*s,z-2.72,3.95,8.72,2.58,1.44,3,0xd7c4a9,ink,angle=1.57)
        for u in (-151,-136):
            keep(u,59,12,11)
            add(u,59,10.1,7.8,3.16,2.73,3,0xbc885c,ink,a=-.16)
        # Keep the high ground west of the city broken and wooded.
        keep(-117,62,24,71)
    elif i==27:
        # The dense historic town stays inside the curtain walls.
        keep(-105,55,16,90)
    else:
        if i in (0,2,5,10,50,59,61,95):quay(-width+32,-span-3)
        if i not in (5,10,56):quay(span+3,width-21)
