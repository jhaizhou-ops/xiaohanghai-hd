"""Shore-local studies. The lateral coordinate increases to screen right from
the roadstead. Positive depth follows the bank inland. Use fixed local axes
for joined masonry; follow the actual slope for adjacent street parcels."""
from math import sin,cos,pi,atan2,hypot
import mediterranean,trade_coasts,island_ports,eastern_ports
from forts import BATTER,LOOKOUT,GALLERY,LEAD,GOLD

LIME=0xe1d6bd
BRICK=0x9b5039
TILE=0x994831
STONE=0xb5a184
WOOD=0x76503b
INK=0x44474a
COPPER=0x497569

class Study:
    def __init__(self,add,site,bank,level,keep,wall):
        self.add,self.site,self.bank,self.level,self.keep,self.wall=add,site,bank,level,keep,wall
    def house(self,x,d,w,l,h,r,form,wall,roof,fabric,levels=1,a=0,margin=.6):
        self.keep(x,d,abs(w*cos(a))+abs(l*sin(a))+margin,abs(w*sin(a))+abs(l*cos(a))+margin)
        return self.add(x,d,w,l,h,r,form,wall,roof,levels=levels,a=a,fabric=fabric)
    def bridge(self,x,d,w,l,a=0,offset=0):
        # Fixed deck datum and rails with masonry abutments; never a
        # kind-4 quay, which would attract a crane or a tender.
        self.keep(x,d,abs(w*cos(a))+abs(l*sin(a))+1,abs(w*sin(a))+abs(l*cos(a))+1)
        z=self.bank(x)+d
        def place(u,v,b,depth,h,y,col):
            X=x+u*cos(a)-v*sin(a)
            self.add(X,z+u*sin(a)+v*cos(a)-self.bank(X),b,depth,h,.06,12,col,col,y,a)
        h=2.94+offset
        place(0,0,w,l,.69,h-.69,WOOD)
        for sign in (-1,1):
            place(0,sign*(l/2-.15),w,.29,.61,h,0x936744)
            place(sign*(w/2-1),0,2.13,l+.36,h+1.3,-1.9,STONE)
            place(sign*w*.254,0,.86,l*.83,h+.86,-1.49,0x624332)
    def tower(self,x,d,base,height,w,roof=LEAD,brick=STONE):
        p,y=self.site(x,d,w+1.3,w+1.3,base,brick)
        p(0,0,w,w,height,.14,7,brick,roof,y,levels=3)
        p(0,0,w+.45,w+.45,.53,.12,12,LIME,STONE,y+height-.21)
        return p,y+height+.35

def melaka(t):
    # Dutch civic bank and trading streets on opposite sides of the river.
    # No 1753 Christ Church or Victorian clock tower.
    t.bridge(-10.7,32,24,4.22,.13,.32)
    p,y=t.site(19,27,29,15,1.26,0xb29e7d)
    p(0,-1,27.7,10.6,7.14,3.57,0,LIME,TILE,y,levels=2,fabric=4,role=6)
    p(0,-6.4,26.9,2.8,3.53,.89,15,0xe3d9ba,0x9c4930,y)
    p(-10.9,4,6.53,8.6,6.61,2.94,1,LIME,TILE,y,levels=2,fabric=4)
    for j in range(4):
        p(-4,-8.31-j*.79,5.4,.85,2.25-j*.39,.08,12,0xbfad95,0xcabca9,y-1.78)
    t.keep(15,16,25,9)
    # The ramparts turn with the contours. Retain the sightline to the hill.
    for seg in [(-1,15,7,11),(22,11,44,13),(44,13,64,30),(64,30,64,63)]:
        t.wall(*seg,3.27,0x967862,2.16)
    for x,d in [(0,15),(44,13),(64,30)]:
        t.keep(x,d,10,10)
        top=t.add(x,d,8.7,8.7,4.18,.14,12,0x967661,STONE,a=.67,role=BATTER)
        t.add(x,d,8.98,8.98,.41,.11,12,0xbaa380,STONE,top,a=.67)
    p,y=t.site(14.7,11,8.4,4.6,1.2,STONE)
    p(0,0,8.2,3.8,4.38,.39,15,0xd1b28f,0x937563,y,levels=0)
    p(0,0,5.81,2.45,1.4,1.45,1,0xcfb290,0xad825f,y+4.39)
    p,y=t.site(40,65,16.3,26,1.76,STONE)
    p(0,0,12,22,8.65,4.4,1,0xede0c5,0x9c4e35,y,levels=2)
    p(0,-11,3.95,.8,4.42,.4,15,0xe8d6b1,STONE,y,levels=0)
    for sign in (-1,1):
        for dz in (-7,0,7):p(sign*5.96,dz,1.12,1.34,6.65,.59,12,0xcaba9e,STONE,y)
    p(0,-10.4,.34,.36,2.4,.14,12,WOOD,WOOD,y+12.81)
    p(0,-10.4,1.53,.34,.32,.12,12,WOOD,WOOD,y+14.18)
    t.keep(37,45,12,15)
    # Timber godowns and long gable lots face the stream, not the ocean.
    for j,(x,d) in enumerate([(-34,11),(-31.8,20),(-30.4,29),(-30.9,39),(-33,48),(-36,57)]):
        t.house(x,d,6.86,11.7,4.07+.82*(j%3),2.44,1,0xceb494 if j%2 else WOOD,
                0x774530 if j%3 else 0x885c42,13 if j%3 else 15,2 if j%3 else 1,pi/2+.09*sin(j))
    for j in range(4):
        t.house(-50-j*6.77,12+1.35*sin(j),6.16,9.64,3.31+.43*(j%2),2.75,1,
                0xb39064,0x745135,13,a=.19+.07*j)

def nagasaki(t):
    # Shore apron of the fan is bounded by a rear moat and two lateral
    # cuts. The fan angles follow the surveyed shore, not the hill above it.
    t.keep(0,20,66,51)
    for j in range(-3,4):
        x=j*5.8
        d=6.18+.195*j*j
        a=atan2(t.bank(x+1)-t.bank(x-1)+.135*j,2)
        clay=0xd8ceb8 if j%2 else 0xb49c79
        t.add(x,d,5.49,5.71,4.36 if j in (-2,1,2) else 3.03,1.75,1,clay,INK,
              a=a,levels=2 if j in (-2,1,2) else 1,fabric=16)
        if j:
            t.add(x*.92,d+8.11,5.18,5.4,3.26,1.47,0,LIME,0x4b4d48,a=a,fabric=16)
    # Dejima Omotemon, bridge and a pair of gatehouses.
    t.add(0,16.8,5.42,3.34,3.26,1.58,15,WOOD,INK,levels=0)
    t.bridge(0,24,13.25,3.55,pi/2,1.14)
    for side in (-1,1):
        t.wall(20.73*side,4,18.43*side,18.45,1.32,0x9b835e,.68)
        t.wall(18.43*side,18.45,3.1*side,18.46,1.31,0x9b835e,.68)
        t.add(4.8*side,33,4.87,5.21,3.22,1.91,3,LIME,INK,fabric=16)
    # Raise the far side of the moat with a low revetment. Leave the
    # landing open at the bridge. Merchant streets turn with the hill.
    for side in (-1,1):
        t.wall(side*2.3,29.68,side*24,29.68,1.33,0x837967,1.17)
        for j in range(3):
            x=side*(10.9+7.2*j)
            d=35.27+j*1.4
            t.house(x,d,6.53,6.78,4.18-.44*(j%2),2.06,3,LIME,INK,16,2,a=-.18)
        t.house(32.7*side,8.1,6.33,7.8,3.1,1.81,0,LIME,INK,16,a=-.22)
    # Hillside Tang temple. No nineteenth-century gate pavilion.
    p,y=t.site(42,63,24,18,1.28,0x8b8475)
    p(0,0,15.4,9.47,5.12,3.51,3,0xa1422c,INK,y)
    for side in (-1,1):
        p(side*9.2,0,3.91,13.83,3.16,1.98,3,0xba5a3d,INK,y)
    for j in range(6):
        p(0,-9-j,8,.99,4.14-.52*j,.12,12,STONE,0xc7bea9,y-4.1)
    t.keep(42,50,12,10)
    p,y=t.site(40,44,12,7.1,1.49,0x9a907b)
    p(0,0,9.84,5.84,3.56,2.61,3,0xad4930,INK,y)
    # Enclosed dwellings of the Chinese trade quarter.
    for j in range(3):
        x=41+j*7.7
        t.house(x,21+sin(j),6.9,9,3.62,2.2,3,0xe0cda7,0x474947,15,a=-.16)
    t.wall(36,14,61,17,1.83,0xa99272,1.06)
    t.wall(61,17,61,33,1.77,0xa99272,1.06)

def riga(t):
    # From the Daugava, the north end of town and its castle are on
    # the left. Keep all four wings on the same convent courtyard.
    p,y=t.site(-56,26,27,22,2.26,STONE)
    for side in (-1,1):
        p(0,side*7.65,23,4.91,7.46,3.28,0,0xdccfb1,TILE,y,levels=2)
        p(side*9.21,0,4.6,11,7.45,2.68,0,0xd9c6a7,TILE,y,levels=2)
        for hand in (-1,1):
            large=hand==side
            w=6.62 if large else 4.12
            p(side*10.63,hand*8.69,w,w,12.64 if large else 9.2,5.44 if large else 3.32,
              14 if large else 5,0xd9c7a9,0x964832,y,levels=3)
    # Riga Cathedral before the current shorter 18th-century cupola.
    p,y=t.site(-21,52,21,32,1.17,0xa37c5b)
    p(0,1,14.8,27,10.41,6.81,1,0xa55337,0x883e31,y,levels=3)
    p(0,-11,8.33,9.63,17.64,.36,7,BRICK,INK,y,levels=4)
    for j in range(2):
        w=8.67-1.21*j
        p(0,-11,w,w,.56,.1,12,STONE,COPPER,y+17.65+j*3.1)
        p(0,-11,w-.38,w-.38,2.28,.51,11,0x9c795a,COPPER,y+18.23+j*3.1)
    p(0,-11,6.85,6.85,.76,10.91,5,0x755742,0x466e65,y+23.87)
    # St Peter's and its Baroque timber crown use the shared tower rig.
    t.keep(31,47,22,34)
    t.add(31,48,14.2,27.8,11.74,6.93,1,0xa25137,0x944334,levels=3)
    t.add(31,32,6.76,6.76,18,6,5,0xad6146,COPPER,levels=4)
    t.keep(9,23,22,21)
    for j in (-1,1):
        x=9+4.02*j
        top=t.add(x,25,7.76,11,8.97,4.2,1,0xb65f45,0x944231,levels=3,fabric=3)
        for k in range(4):
            t.add(x,19.38,7.59-1.72*k,.63,1.24,.08,12,0xaa5337,0xe6cfaa,top+k*1.11)
        t.add(x,19.32,.53,.72,1.36,.61,5,LIME,GOLD,top+4.49)
    for x,z,X,Z in [(-85,14,-71,13),(-40,12,-10,11),(21,12,45,13),(50,14,83,14)]:
        t.wall(x,z,X,Z,3.08,0xab8162)
    for x in (-36,39,72):
        t.keep(x,13,6.8,6.6)
        t.add(x,13,5.63,5.63,6.12,3.55,14,BRICK,TILE,levels=2)

PLANS={47:melaka,58:nagasaki,10:riga}

def nave(t,x,z,w,d,height,tower,spire,brick=BRICK,cap=COPPER,pair=False,steps=0):
    """A grounded church shell, aisles, buttresses and an optional west pair."""
    p,y=t.site(x,z,w+6,d+4,1.22,0x9e8e77)
    p(0,1,w,d-3,height,.42*w,1,brick,0x834431 if brick==BRICK else LEAD,y,levels=3)
    for sign in (-1,1):
        p(w*.5*sign,.6,4.8,d-4,height*.56,2.83,1,brick,LEAD if brick==LIME else TILE,y,levels=2)
        for j in (-.28,0,.28):
            p((w*.5+2.29)*sign,d*j,1.09,1.4,height*.58,.84,12,brick,STONE,y,detail=True)
    b=min(w*.62,7.1) if not pair else w*.429
    for u in ([-w*.284,w*.284] if pair else [0]):
        tran=-.42*d
        h=p(u,tran,b,b,tower,.21,7,brick,cap,y,levels=4,role=7)
        for sign in (-1,1):
            p(u+sign*b*.458,tran-.48*b,b*.134,b*.16,.82*tower,.77,12,brick,STONE,y,detail=True)
        for t1 in (.5,.73):
            p(u,tran,b*1.048,b*1.048,.24,.065,12,STONE,0x96684c,y+t1*tower,detail=True)
        p(u,tran,b*1.09,b*1.09,.48,.08,12,STONE,cap,h-.21)
        for n in range(steps):
            r=b*(1-.24*n)
            p(u,tran,r,r,3.26,.22,14,0xa08361,cap,h+.2,role=GALLERY)
            p(u,tran,r*1.09,r*1.09,0,2.42,13,cap,cap,h+3.54)
            h+=5.52
        if spire:
            w1=b*(.57 if steps else 1)
            p(u,tran,w1,w1,.71,spire,5,0x695740,cap,h+.25)
            p(u,tran,.35,.35,.45,.72,5,GOLD,GOLD,h+.81+spire)
        else:
            for hand in (-1,1):
                for side in (-1,1):
                    p(u+hand*b*.438,tran+side*b*.438,.83,.83,1.98,1.82,5,brick,LEAD,h+.15)
            p(u,tran,b*.73,b*.73,.94,.23,12,brick,cap,h+.25)
    return p,y

def warehouses(t,start,d,widths,fabric,roof,skew=0.,levels=2):
    # Individual roof timbers span the lane; keep contiguous blocks on a
    # common bearing but vary the ridge height, doors and front setback.
    x=start
    for i,w in enumerate(widths):
        u=x+w*.5
        height=(2.51*levels+.79*sin(i*2.17+start))*(1.09 if i==0 else 1.)
        z=d+.67*cos(i*1.86)+skew*(u-start)
        t.house(u,z,w,9.8+.87*cos(i),height,min(w*.61,4.19),1,BRICK,roof,fabric,levels,skew)
        x+=w+.42

def bristol(t):
    # Redcliffe's old tower stood without its later tall spire.
    nave(t,29,39,12,25,10.52,17.85,0,LIME,LEAD)
    t.wall(12,21,42,21,2.36,0x9c6246,2.17)
    p,y=t.site(-27,44,23,27,1.14,0x928775)
    p(0,0,13.5,24,9.07,4.23,1,0xc5af8d,LEAD,y,levels=3)
    p(0,-1,8.76,8.76,14.62,.31,7,0xcdb894,LEAD,y,levels=4)
    p(0,-1,9.31,9.31,.92,.12,12,0xd5bb95,STONE,y+14.49)
    for sign in (-1,1):
        p(sign*7.16,0,6.2,17,5.8,2.64,1,0xbda48a,LEAD,y,levels=2)
    warehouses(t,-39,12,[6.51,5.8,5.7,7.3,5.86],1,0x684c3a,-.012)
    t.keep(6,21,8,37)
    t.house(14,12,6.63,10,5.95,3.26,1,LIME,TILE,4,2,a=-.1)

def bruges(t):
    # Cloth hall, belfry with its pre-1741 timber termination, open market.
    t.keep(-19,20,31,23)
    p,y=t.site(-19,39,32,18,1.09,STONE)
    for sign in (-1,1):
        p(sign*9,-3,12.03,8,7.41,3.81,0,BRICK,LEAD,y,levels=2,fabric=2)
        p(sign*12.2,4,5.69,9,7.21,2.78,1,BRICK,LEAD,y,levels=2)
    p(0,-6,8.72,8.6,13.62,.18,7,BRICK,LEAD,y,levels=3,role=7)
    p(0,-10.44,4.5,.66,4.93,.27,15,0xc19063,STONE,y,levels=0)
    for j,(w,ht) in enumerate([(9.2,13.2),(8.52,21.3)]):
        p(0,-6,w,w,.55,.09,12,STONE,LEAD,y+ht)
    p(0,-6,7.88,8.1,7.73,.12,9,0xac6544,LEAD,y+13.72,levels=2)
    p(0,-6,7.52,7.52,6.21,.32,14,0xa55534,LEAD,y+21.86,role=GALLERY)
    p(0,-6,7.92,7.92,.64,6.54,14,0x9e785a,LEAD,y+27.96)
    p(0,-6,2.65,2.65,2.55,3.94,14,0x987455,COPPER,y+34.86)
    nave(t,36,59,11.43,25,10,21.7,14.82,BRICK,0x755244)
    warehouses(t,9,14,[5.8,6.12,5.21,5.72,6.8],2,TILE,-.035,3)

def nantes(t):
    # Loire front of the ducal castle. White residential court behind
    # the granite curtain and its seven circular flanking towers.
    p,y=t.site(33,25,38,25,2.26,0x938878)
    stone=0xa8a08d
    for hand in (-1,1):
        p(0,hand*10.6,32,2.71,5.63,.18,12,stone,0xc8b89b,y,role=BATTER)
        p(16.1*hand,0,2.41,21,5.61,.24,12,stone,STONE,y,role=BATTER)
    for j,(x,z) in enumerate([(-16,-10),(-5,-11),(5,-11),(16,-10),(16,9),(0,10),(-16,9)]):
        w=6.28 if j in (1,2) else 7.83
        h=p(x,z,w,w,6.98+.85*sin(j),.27,14,stone,STONE,y,levels=2,role=BATTER)
        p(x,z,w+.67,w+.67,.81,4.25 if j in (1,2,4) else .24,14,LIME,LEAD,h-.32)
    p(0,-11.93,5.92,1.18,4.49,.61,15,LIME,LEAD,y,levels=0)
    p(-5,4,19.35,8.14,9.5,4.71,0,LIME,0x47505a,y,levels=3,fabric=4)
    p(8,0,7.72,15.87,8.4,3.87,1,LIME,LEAD,y,levels=3,fabric=4)
    for x in (-10,-4,2):p(x,3,1.27,1.34,3.66,.23,12,LIME,STONE,y+11.5,detail=True)
    nave(t,-14,58,15,29,12.76,19.61,0,LIME,LEAD,True)
    warehouses(t,-63,14,[7.11,6.47,6.51,5.8,7.2],4,0x485161,.1)

def hamburg(t):
    # Along the fleet, preserve the open fairway. Vary the steeple crowns.
    nave(t,5,38,12.6,24,10.66,19.1,7.78,BRICK,COPPER,steps=2)
    nave(t,-52,68,11.31,25,10.1,21.48,14.1,BRICK,0x36574e)
    nave(t,63,79,10.7,22,9.55,18.83,8.91,BRICK,0x445d53,steps=1)
    warehouses(t,-83,15,[6.84,7.4,6.55,6.71,6.19,6.84],2,0x744539,.04,3)
    warehouses(t,35,14,[6.17,5.89,6.83,7.25,6.12],3,0x844a3d,-.06,3)
    # Warehouse alley parallel to the oldest canal, away from the entrance.
    for j in range(4):
        t.house(13,72+j*8.37,7.31,13.91,7.32+.67*j,3.38,1,BRICK,TILE,2,3,pi/2+.04*j)

def lubeck(t):
    nave(t,16,56,14.31,31,13.31,24.12,14.31,BRICK,0x436457,True)
    t.keep(-37,10,18,16)
    p,y=t.site(-37,21,24,12,1.5,STONE)
    for side in (-1,1):
        p(7.67*side,0,8.32,8.32,11.84,7.36,14,BRICK,COPPER,y,levels=3)
        for level in (4.15,8.93,11.35):
            p(7.67*side,0,8.63,8.63,.48,.19,14,0xd3a477,0xad7555,y+level)
    p(0,0,10.5,7.94,11.77,4.15,1,BRICK,TILE,y,levels=3,fabric=3)
    p(0,-4.19,6.9,1.22,6.33,.3,15,0xa5603b,TILE,y,levels=0)
    # Only the older salt houses. Avoid reproducing the later complete row.
    warehouses(t,-21,15,[6.52,7.13,6.53,7.21],2,TILE,.017,3)
    nave(t,-53,74,10.44,23,9.58,16.31,10.14,BRICK,0x4c635c)

def stockholm(t):
    # Tre Kronor burned in 1697. The north range survives above a low
    # rebuilding site, leaving the rest of the skyline to the churches.
    p,y=t.site(34,32,43,26,3.16,0xa99177)
    p(0,8,39,7.5,10.75,2.83,0,0xcca77d,LEAD,y,levels=3,fabric=4)
    p(0,3.91,9.13,.99,10.9,1.91,1,LIME,STONE,y,levels=3)
    for hand in (-1,1):
        p(18*hand,-2,4.86,18.34,3.16+hand,.17,12,0xb28764,STONE,y)
        p(9*hand,-10,13.6,2.8,2.09,.16,12,0xa58a6a,STONE,y)
    nave(t,-39,44,10.98,23,10.36,17.04,13.2,BRICK,LEAD)
    warehouses(t,-11,13,[6.61,6.21,5.4,6.42],3,0x665446,.012,3)
    for j in range(4):
        t.house(-66+7*j,13,6.51,9.1,7.41+.45*j,3.53,1,0xd19361,TILE,3,3,.18)

def christiania(t):
    # Akershus occupies the shoulder above the quays; civic lots below
    # follow the rectangular streets of the rebuilt city.
    p,y=t.site(-31,33,39,28,5.61,0x8c8777)
    for hand in (-1,1):
        p(hand*16.4,0,3.06,25,4.56,.17,12,STONE,STONE,y,role=BATTER)
        p(0,hand*11.57,32,2.74,3.45,.16,12,STONE,STONE,y,role=BATTER)
        p(hand*15,-11,7.7,7.7,4.21,.24,12,STONE,STONE,y,a=pi/4,role=BATTER)
    p(-4,-3,22,8,8.23,4.41,0,0xc49a72,0x84402b,y,levels=3,fabric=3)
    p(9,0,6.5,18,8.43,3.91,1,0xbaa17e,TILE,y,levels=3,fabric=3)
    p(2,-7,5.71,5.71,12.36,.34,7,0xa58662,LEAD,y,levels=4)
    p(2,-7,5.9,5.9,0,2.58,13,COPPER,COPPER,y+12.46)
    p(2,-7,2.84,2.84,2.73,4.3,14,0x846749,COPPER,y+14.68,role=GALLERY)
    for j in range(3):
        warehouses(t,12,12+14*j,[7.1,6.52,6.15,7.43],1 if j==0 else 3,0x704933,.012)
    nave(t,44,65,11.8,23,9.32,14.43,3.45,BRICK,LEAD)

def copenhagen(t):
    # Long exchange hall with paired steps and a narrow copper crown,
    # set back on the opposite bank from the older city.
    p,y=t.site(13,25,42,12,1.23,0x867563)
    p(0,0,39.5,10.1,7.22,4.16,0,BRICK,COPPER,y,levels=2,fabric=2)
    for x in (-16,-8,0,8,16):
        p(x,-4.56,5.1,2.65,8.02,2.54,1,BRICK,0x42695d,y,levels=2,fabric=2)
    p(0,0,6.4,6.4,4.16,.4,11,0xbca281,COPPER,y+9.17)
    p(0,0,6.68,6.68,0,2.31,13,COPPER,COPPER,y+13.32)
    p(0,0,3.69,3.69,.38,12.14,14,COPPER,COPPER,y+15.24)
    p(0,0,.47,.47,.8,.97,5,GOLD,GOLD,y+27.53)
    p,y=t.site(-4,71,17,25,1.27,STONE)
    p(0,0,12,21,9.45,5.51,1,BRICK,TILE,y,levels=3)
    p(0,-10,8.41,8.41,17.8,.2,14,0xd9bd8e,0x837555,y,levels=4)
    p(0,-10,8.87,8.87,.71,.2,14,STONE,LEAD,y+17.65)
    p(0,-10,4.18,4.18,1.32,2.63,14,0xb8976c,COPPER,y+18.53)
    warehouses(t,42,13,[5.91,6.13,5.81,6.9,5.55,6.32],3,TILE,-.18,3)
    warehouses(t,-68,13,[7.12,6.46,5.92,6.31],3,LEAD,.19)

PLANS.update({1:bristol,3:bruges,4:nantes,5:hamburg,6:lubeck,7:stockholm,8:christiania,9:copenhagen})

PLANS.update(mediterranean.PLANS)
PLANS.update(trade_coasts.PLANS)
PLANS.update(island_ports.PLANS)
PLANS.update(eastern_ports.PLANS)
