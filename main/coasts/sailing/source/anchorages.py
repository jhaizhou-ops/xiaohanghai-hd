"""The 24 game supply points and the ones we added (24 = Hainan), with separate shoreline scales and historic silhouettes.
Coordinates in the surveyed local frame. Never move the pilot anchor or add a trade route.
The tiny camps are representative of the region, not assertions of settlement dates.
"""
from math import cos,sin
from trade_coasts import battery,chapel,landing
from forts import BATTER

# S number -> coast half width, inland extent, shore slope, shoulder height and lateral centre.
profiles=[
 (54,57,.012,0,0),(65,72,.073,3,38),(119,136,.045,11,-65),(49,54,.014,0,0),
 (82,98,.108,7,-39),(48,54,.022,0,0),(67,62,.022,0,0),(68,85,.037,6,-43),
 (51,57,.077,0,0),(49,49,.011,0,0),(37,42,.146,0,0),(65,60,.076,2,28),
 (39,44,.039,0,0),(113,131,.113,7,67),(60,66,.031,0,0),(55,63,.125,1,36),
 (50,49,.018,0,0),(78,103,.014,0,0),(57,57,.049,0,0),(50,52,.021,0,0),
 (77,91,.055,1,-28),(39,51,.033,0,0),(56,62,.04,0,0),(59,72,.056,2,19),(57,57,.049,0,0)]
WOOD=0x79513a
BARK=0x5c412f
WICKER=0xaa8153
GRASS=0x988052
TURF=0x6c6946
ROCK=0x837765
LIME=0xe0d2b8
TILE=0x98482f
SLATE=0x47474a

def build(t,i,rng):
    def level(x,v):return t.level(x,t.bank(x)+v)
    def shed(x,v,w,d,h,r,cap=GRASS,angle=0,wall=WICKER):
        # Crossed roof fibres and a shaded doorway. Ridge follows the long side.
        return t.house(x,v,w,d,h,r,0,wall,cap,22,1,angle)
    def lodge(x,v,size,cap=TURF,angle=0,tall=False):
        y=level(x,v)
        # Sunken winter shelter / round tule house. Bury the spring line and
        # carry the arch down to the sill with a short entrance passage.
        h=size*(.59 if tall else .36)
        t.add(x,v,size,size*.89,0,h,6,cap,cap,y-.14,angle,fabric=23)
        u=x+sin(angle)*size*.395;z=t.bank(x)+v-cos(angle)*size*.395
        t.add(u,z-t.bank(u),size*.32,size*.34,h*.45,h*.27,0,BARK,cap,a=angle,fabric=21)
        return y+h
    def rack(x,v,length=5.6,angle=0):
        # Driftwood racks. Crossbeam and both uprights share a datum.
        y=level(x,v)+2.68
        for side in (-1,1):
            u=x+side*length*.44*cos(angle);z=t.bank(x)+v+side*length*.44*sin(angle)
            t.add(u,z-t.bank(u),.23,.26,3.99,.08,12,WOOD,WOOD,y-3.94,angle,levels=0,detail=True)
        t.add(x,v,length,.47,.31,.08,12,BARK,WOOD,y,angle,levels=0,detail=True)
        t.add(x,v,length*.67,.27,1.08,.05,12,0xb39470,WOOD,y-1.07,angle,levels=0,detail=True)
    def canoe(x,v,size,angle):
        # Raised ends and two gunwales of a hauled-up canoe.
        y=level(x,v)
        for k in (-1,0,1):
            u=x+size*.31*k*cos(angle);z=t.bank(x)+v+size*.31*k*sin(angle)
            t.add(u,z-t.bank(u),size*.32,1.31-.51*abs(k),.54+.27*abs(k),.11,11,WOOD,BARK,y-.23,angle,levels=0,detail=True)
    def store(x,v,w,d,colour,angle=0):
        t.house(x,v,w,d,3.7,2.8,0,WOOD,colour,21,1,angle)
    def marker(x,v,stone=ROCK):
        for k in range(4):
            t.add(x+.12*sin(17*k),v,2.15-.43*k,1.88-.35*k,.58,.1,12,stone,stone,
                  None if not k else level(x,v)+.60*k,.28*k,levels=0)
    def jetty(x,length,width=3.2):
        v=4.-length*.5
        t.add(x,v,width,length,.46,.09,4,WOOD,0x997959,1.,levels=0)
        for j in range(3):
            for side in [-1,1]:
                t.add(x+side*.5*width,3.-j*(length-2)/2,.36,.44,3.48,.12,12,BARK,ROCK,-1.6,levels=0,detail=True)
    def pavilion(x,v,w,d,h,r,angle):
        # Open canoe shed. High thatch, ridge cap, light poles, no solid walls.
        y=level(x,v)
        t.add(x,v,w,d,.16,r,0,BARK,GRASS,y+h,angle,fabric=22)
        t.add(x,v,w*.56,.42,.23,.12,12,BARK,WICKER,y+h+r+.02,angle,levels=0,detail=True)
        for a in (-.39,0,.39):
            for b in (-.34,.34):
                u=x+a*w*cos(angle)-b*d*sin(angle)
                z=t.bank(x)+v+a*w*sin(angle)+b*d*cos(angle)
                t.add(u,z-t.bank(u),.27,.29,h+1.65,.06,12,BARK,WOOD,y-1.58,angle,levels=0)
    def streets(zones,fabric):
        # Disjoint blocks, broken into unequal parcels with alley gaps.
        for left,right,v,angle in zones:
            u=left
            while u+6.2<right:
                w=min(right-u,rng.uniform(6.3,12.7))
                depth=rng.uniform(6.4,9.1)
                levels=2 if rng.random()<.34 else 1
                tile=rng.choice((TILE,0xaa5237,0x96513b,0xba6b4a))
                x=u+w*.5
                z=v+(u-left)*angle+rng.uniform(-.88,.88)
                t.house(x,z,w,depth,
                   rng.uniform(2.94,3.58)*levels,rng.uniform(1.33,2.82),0,LIME,tile,fabric,
                   levels,angle+rng.uniform(-.064,.064))
                # Inset eaves and timber shades over only selected ground floors.
                if w>8 and v<40 and int(abs(x)*2.41)%4==1:
                    y=level(x,z)+2.57
                    t.add(x,z-depth*.492,w*.76,2.1,.18,.53,0,BARK,tile,y,angle,levels=0,detail=True)
                u+=w+rng.uniform(.55,3.4)
    if i==0:
        for x,v,w in [(-30,17,8.6),(-17,23,9),(11,13,7.5),(20,19,8.1),(32,29,7.4)]:
            lodge(x,v,w,TURF,x*.009)
        rack(-20,11);rack(25,10,7,.27);canoe(-5,7,8.6,-.22)
    elif i==1:
        pavilion(-23,15,16,8,2.4,5.03,.12)
        for x,v,w,a in [(10,14,11,-.14),(25,21,9,.23),(-35,29,11,.12),(-12,35,15,-.2),(7,41,11,.16),(41,33,9,-.35)]:
            shed(x,v,w,7.8,2.14,4.34,0x966139,a)
        t.wall(-42,23,-36,14,1.14,0x625747,1.13)
        canoe(-18,7,12,.06);canoe(6,8.6,8.7,-.29)
    elif i==2:
        # Rio, narrow town on the bay between two raised shoulders.
        jetty(12,15,4.8);jetty(-49,12)
        for x,w in [(-50,15),(10,19),(27,12)]:
            t.add(x,3.3,w,5.8,1.68,.08,4,ROCK,0xbca888,levels=0)
        for x,v,h in [(-62,46,2.4),(-59,42,1.24),(-55,39,.65)]:
            t.add(x,v,12.7,3.7,h,.12,12,ROCK,0xb69b78,levels=0)
        t.house(-81,47,11,7.7,4.8,2.2,0,LIME,TILE,5,a=-.21)
        t.house(78,47,12,8.7,5.3,1.83,0,LIME,TILE,12,a=.13)
        chapel(t,-63,62,14,23,LIME,TILE,1)
        chapel(t,60,47,13,19,0xdaba8a,TILE,2)
        battery(t,-80,20,23,15,3.81)
        t.wall(32,9,72,10,1.54,ROCK,1.7)
        streets([(-60,5,14,.03),(22,89,17,-.035),(-91,-6,34,-.04),(5,95,29,.03),
                 (-43,41,46,.03),(-40,37,60,-.04),(78,106,51,.04),(-95,-78,60,.04),
                 (-84,17,85,.025),(22,87,73,.07),(-38,60,104,.03)],12)
    elif i==3:
        # Before the 1717 post. Seasonal shelters on the river side.
        shed(-17,17,7,5,1.11,3.75,0xa58864,.23)
        shed(-27,25,6.1,5,.94,3.34,0x83765c,-.19)
        rack(-6,12,5.3,-.3);canoe(7,7.2,8.54,.14)
    elif i==4:
        battery(t,-33,26,27,17,4.43,0x937c60)
        t.wall(-19,21,4,13,3.36,0x927554,2.3)
        t.wall(4,13,21,17,3.26,0x927554,2.3)
        store(33,24,15,9,0x7c5640,.23);store(13,32,13,8,0x7c6248,-.09)
        store(-26,49,16,8,0x754938,-.13)
        marker(-50,22);jetty(27,13)
    elif i==5:
        for x,v,w in [(-29,15,7.4),(-21,24,8.2),(-10,16,7.1),(16,21,8.1)]:
            lodge(x,v,w,0x786543,-.19)
        rack(6,12,6.4);rack(19,10,5.8,-.31);canoe(-21,7,10.8,.14)
    elif i==6:
        store(-23,19,12.6,8.2,0x715548,-.14);store(-6,14,8.6,7.4,0x665142,.16)
        store(19,24,11.2,8.2,0x735949,-.21)
        for x,v in [(9,11),(18,12),(-32,10),(-16,30)]:rack(x,v,7,.12*sin(x))
        canoe(1,7,8.6,-.17)
    elif i==7:
        # Open anchorage before the foundation of Montevideo.
        shed(-27,18,7.3,5,.97,2.28,0x947351,.27)
        shed(-16,15,6,4,.74,2.34,0x77563c,-.14)
        canoe(14,7.4,9,.17);rack(-4,16,4,-.12)
    elif i==8:
        for x,v,w in [(-25,23,9),(-16,23,7.8),(-6,22,9.4),(15,14,7),(24,15,8)]:
            t.house(x,v,w,11.4,1.92,3.06,1,0x71523b,TURF,21,a=.04*sin(x))
        t.wall(-32,15,-14,12,1.05,0x645b51,1.1);rack(1,10);marker(31,27)
    elif i==9:
        lodge(21,23,6.8,0xb49b6d,.2,True);lodge(31,16,5.9,0x9b7f56,-.21,True)
        rack(12,13,5);shed(-12,20,6.5,5,1.18,1.96,WICKER,.31)
    elif i==10:
        marker(-16,12);marker(19,17,0x665d53)
        lodge(9,12,6.8,0x615d44,.13);canoe(-1,6.9,6,-.12)
    elif i==11:
        pavilion(24,13,18.7,8.2,2.85,4.2,-.07)
        for x,v,w,a in [(-39,22,12,.24),(-23,13,10,.09),(-12,29,16,-.2),(7,26,8,.18),(29,38,13,.17),(43,22,8,.31)]:
            shed(x,v,w,7,2.52,3.58,0x96704a,a)
        canoe(18,6.67,12.18,-.01);canoe(-7,7,9,-.13)
    elif i==12:
        # Rock marks only. No later polar port, permanent buildings or pier.
        for x,v in [(-19,12),(-12,24),(17,13)]:marker(x,v,0x79736e)
    elif i==13:
        # Angra roadstead: steep streets, paired belfries and the side battery.
        chapel(t,-19,48,16,22,LIME,TILE,2)
        chapel(t,40,66,12,17,LIME,TILE,1)
        battery(t,75,20,29,17,4.27,0x655952)
        t.wall(44,10,62,14,2.76,0x776b60,1.8);jetty(2,14,4)
        t.add(1,3,24,6.1,1.62,.09,4,0x716356,0xc6b28a,levels=0)
        t.wall(-46,9,-13,9,1.5,0x655952,1.36)
        streets([(-84,-8,16,.04),(12,51,15,.01),(-92,-7,32,-.04),(6,66,31,.02),
                 (-77,-36,48,.05),(2,68,47,.03),(-81,18,68,.06),(-45,22,88,-.05),
                 (57,82,67,-.07),(-38,67,108,.03)],5)
    elif i==14:
        for x,v,d in [(-34,18,9.1),(-22,23,10.3),(-8,16,8.8),(11,13,7.94),(23,22,11.35),
                      (34,14,8.3),(29,37,8.7),(10,34,10),(-7,41,8.84),(-36,34,9)]:
            lodge(x,v,d,0xa07a4a if x<0 else 0x8b603e,.014*x,True)
        canoe(-21,7,8.2,.23);rack(3,19,5.3);rack(30,8,4)
    elif i==15:
        for x,v,w in [(-25,15,12),(-13,27,11),(19,20,13),(31,33,8.74)]:
            store(x,v,w,7,TURF,x*.009)
        jetty(14,11,2.4);rack(-8,11,6);canoe(-26,7.8,9.4,.21)
    elif i==16:
        pavilion(-18,19,9,6,1.46,1.86,.24)
        lodge(12,25,5.16,0x96704a,-.3,True);lodge(22,18,4.79,GRASS,.32,True)
        canoe(-4,9,5.5,.38)
    elif i==17:
        # Callao before the 1746 earthquake. Low enclosing curtains, no Real Felipe.
        for a,b in [(-49,-19),(-10,21),(27,50)]:
            t.wall(a,9.3,b,9.3,3.15,0xb39d7a,2.05)
        for x in (-50,-17,26,51):t.add(x,10,6.9,6.9,4.3,.19,12,0xb79c76,ROCK,a=.66,role=BATTER)
        jetty(-13,16,3.7);jetty(16,11,3.1)
        chapel(t,16,52,10.71,17,0xd9bd96,TILE,1)
        streets([(-56,-20,20,.03),(-8,55,20,.0),(-58,46,33,.01),(-46,-1,49,-.02),
                 (32,63,48,.09),(-37,39,68,.05)],19)
    elif i==18:
        for x,v,w in [(-27,15,11),(-10,22,11),(8,15,9.41),(24,28,13),(36,18,7.3),(-20,37,12)]:
            shed(x,v,w,7.93,2.42,3.67,0x88734e,x*.006,0x957552)
        for x in (-16,19):
            pavilion(x,11,5,3.9,2.1,1.55,-.21)
        rack(1,10);canoe(-9,6.8,8.5,.10)
    elif i==24:                                                  # 海南：黎家的船型屋、晾网架、拖上滩的小船
        for x,v,w,g in [(-26,16,8.2,.05),(-14,23,8.8,-.08),(9,17,8.,.06),(22,25,8.6,-.05),(33,16,7.2,.1)]:
            shed(x,v,6.2,w,2.1,2.6,0x88734e,g,0x957552)
        rack(1,11,6.4);rack(-36,12,5.6,.1);canoe(-8,6.6,7.6,.10);canoe(16,6.8,7.,-.12)
    elif i==19:
        for x,v,a in [(-17,14,.32),(-28,23,-.17),(18,22,-.28)]:
            shed(x,v,5.6,4.41,.83,2.39,0x846443,a,0x947658)
        canoe(-3,7.1,5.7,.16)
    elif i==20:
        chapel(t,-16,36,12,18,LIME,TILE,1)
        t.house(4,36,19,9,4.7,2.5,0,LIME,TILE,19)
        t.wall(-28,24,13,24,1.34,ROCK,1.18)
        landing(t,15,15,4,9.07,.19);landing(t,-48,18,3,8.44,-.12)
        pavilion(35,37,16,9,2.4,4.2,-.08);canoe(-12,7,13,-.04)
    elif i==21:
        marker(16,16);marker(-22,21)
        shed(-9,15,5.8,4.6,.84,3.38,0xa28f76,.05)
        rack(3,9,4.5);canoe(-11,7.6,6.3,-.19)
    elif i==22:
        for x,v,w in [(-31,23,10),(-17,16,9),(4,23,11),(18,15,9.2),(31,29,9.8)]:
            top=lodge(x,v,w,TURF,.14)
            t.add(x,v,2.72,2.72,1.48,.24,12,BARK,WOOD,top-.55,.27,levels=0)
        rack(-4,12);rack(32,11,6.6);canoe(-21,7,8.7,-.05)
    elif i==23:
        for x,v,w in [(-32,17,9),(-17,27,10),(19,22,9),(27,31,9),(7,44,13),(-6,51,8)]:
            t.house(x,v,w,10,2.2,3.53,1,BARK,0x866440,22,a=x*.007)
        for x in (-40,-33,-27,-20):rack(x,37,6,.03)
        canoe(8,7,15,.07);canoe(-14,9,11,-.08);rack(31,12)
