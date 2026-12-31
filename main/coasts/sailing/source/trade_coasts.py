"""Atlantic and Indian Ocean port studies. Forms use approximate game
coordinates. The selected historical port at several map pins is uncertain."""
from math import pi,sin,cos,atan2,hypot
from forts import BATTER,LOOKOUT,GALLERY,LEAD,GOLD
from mediterranean import court,minaret,rampart,STONE,LIME,SAND,TILE,BRICK
WOOD=0x754831
THATCH=0x997249
ROCK=0x947864

def landing(t,x,z,n,step=7.7,angle=.08,wood=WOOD,roof=THATCH,fabric=20):
    for j in range(n):
        u=x+step*j;v=z+1.25*sin(j*2.18)+angle*(u-x)
        t.house(u,v,step*.83,6.62+.7*cos(j),2.78+.44*sin(u),2.87+.31*cos(v),
                0,wood,roof,fabric,1,angle+.139*sin(j+z))

def chapel(t,x,z,w,length,wall=LIME,tile=TILE,bells=1,levels=2):
    p,y=t.site(x,z,w+4,length+2,1.09,ROCK)
    p(0,0,w,length,4.22*levels,w*.34,1,wall,tile,y,levels=levels)
    p(0,-.5*length,w+.26,1.33,3.88,.29,15,wall,STONE,y,levels=0 if w<9 else 1)
    for j in range(bells):
        dx=(1-2*j)*w*.47
        h=p(dx,-length*.41,4.22,4.48,levels*4.66+.86,.23,7,wall,STONE,y,levels=levels)
        p(dx,-length*.41,4.58,4.69,.43,.11,12,STONE,LIME,h-.13)
        p(dx,-length*.41,4.09,4.17,3.48,2.88,11,wall,tile,h+.34)
    top=y+levels*4.22+w*.34
    p(0,-length*.49,.29,.34,1.89,.18,12,WOOD,GOLD,top-.24)
    p(0,-length*.49,1.35,.29,.23,.11,12,WOOD,GOLD,top+1.02)

def battery(t,x,z,w,d,rise,stone=ROCK):
    # Single detached battery with a short, recessed magazine.
    p,y=t.site(x,z,w,d,rise,stone,role=BATTER)
    for side in (-1,1):
        p(side*(w*.5-1),0,2.18,d,1.53,.19,12,stone,STONE,y)
        p(0,side*(d*.5-1),w,2.03,1.38,.13,12,stone,STONE,y)
    for j in (-2,-1,0,1,2):
        p(j*w*.18,-d*.5+1,w*.091,1.72,.82,.15,12,stone,SAND,y+1.48,detail=True)
    p(-.08*w,d*.19,.54*w,.35*d,2.79,1.51,0,LIME,TILE,y)
    return p,y

def elmina(t):
    # Two detached works on opposite elevations, divided by lagoon drainage.
    p,y=rampart(t,-38,22,37,24,4.33,0xded6bf,False)
    p(-5,3,14.83,11,7.51,3.05,0,LIME,0x87533b,y,levels=2,fabric=4)
    p(8,0,6.41,16,6.53,2.02,1,LIME,TILE,y,levels=2)
    p(-12,-6,6,6,9.51,.27,7,LIME,STONE,y,levels=3)
    p(0,-6,16,4.34,4.05,.53,15,LIME,STONE,y)
    for j in range(5):p(-7+j*3.4,-11.52,.92,1.06,.84,.11,12,LIME,STONE,y+2.46,detail=True)
    p,y=battery(t,34,69,23,17,4.51,0xcab08b)
    for x in (-9,9):p(x,-7,5.9,5.9,7.65,.29,12,LIME,STONE,y-4.79,a=.74,role=BATTER)
    p(-5,1,6.25,5,5.14,.43,7,LIME,STONE,y,levels=2)
    t.keep(34,46,25,29)
    landing(t,11,13,7)
    landing(t,12,29,5,angle=.19)

def funchal(t):
    p,y=battery(t,41,17,24,15,4.74,0xaf7645)
    p(9,-5,4.21,4.21,5.08,1.71,14,0xcca05c,TILE,y)
    chapel(t,-16,42,12,25,LIME,0x76402d)
    for j in range(3):
        t.house(-45+j*11.4,12,10.91,9.15,5.39+.58*cos(j),2.79,0,LIME,TILE,5,2,.055)
    t.wall(26,17,7,13,2.32,0x9c784e)

def canaria(t):
    p,y=t.site(-51,16,17,16,5.08,0x987a55,role=BATTER)
    for side in (-1,1):
        p(side*7.1,-6.67,5.17,5.17,8.59,.21,14,STONE,ROCK,y-5.51)
        p(side*7.1,-6.67,5.51,5.51,.52,.08,14,SAND,ROCK,y+3.13)
    p(0,-7,14,2.1,2.66,.33,12,STONE,ROCK,y)
    p(0,3,10.2,6.4,4.16,.19,7,SAND,STONE,y)
    # Unfinished church at the old settlement. No later classical frontage.
    p,y=t.site(31,59,25,29,1.12,STONE)
    p(0,0,14,25,10.71,3.62,1,0xc7aa82,TILE,y,levels=3)
    for s in (-1,1):p(7*s,0,6,23,7.73,2.11,1,SAND,TILE,y,levels=2)
    p(0,-11,20,3,5.41,.23,15,STONE,ROCK,y)
    for j in range(4):t.house(-5+8*j,24,7.19,9.76,5.71+.65*sin(j),2.15,0,SAND,TILE,19,2)

def goree(t):
    # Two separate 1677 fort sites. No 19th century northern masonry ring.
    p,y=battery(t,-31,49,23,16,3.48,0x99775d)
    p(-7,-3,5.23,6.51,4.01,.44,12,0xbc9372,STONE,y)
    t.wall(-51,23,-26,16,2.1,ROCK)
    t.wall(-26,16,-15,19,1.76,ROCK)
    p,y=battery(t,32,18,20,14,2.85,0xb18b69)
    p(6,-4,4.5,4.5,4.5,.58,7,0xc6a486,ROCK,y)
    t.house(8,16,13.72,9.31,4.16,2.83,0,SAND,0x78503b,20,a=-.12)
    landing(t,-16,24,3,7.5,-.21)
    landing(t,17,35,4,7.2,.13)
    t.keep(-20,38,33,12)

def luanda(t):
    p,y=rampart(t,-32,47,31,19,5.11,0xc19e75,False)
    p(-3,3,17,7.43,4.84,2.47,0,LIME,TILE,y)
    p(10,-4,4.74,4.77,6.41,1.44,14,LIME,ROCK,y)
    chapel(t,26,53,9.43,17.3)
    landing(t,-47,13,5,8.3,.08,LIME,TILE,5)
    landing(t,16,15,5,7.63,-.1)
    t.wall(-50,38,-15,31,2.61,STONE)

def sofala(t):
    # Compact quadrangular fort with a projecting keep and inhabited court.
    p,y=t.site(31,21,24,23,2.86,0xb29f84,role=BATTER)
    for s in [-1,1]:
        p(s*11,0,2.06,23,3.06,.17,12,STONE,SAND,y)
        p(0,s*10.5,20,2,3.16,.21,12,STONE,SAND,y)
    p(-9,-9,6.69,6.6,10.21,.55,7,0xcebb9c,ROCK,y-1.2,levels=3)
    p(2,6,14,6.3,4.65,2.14,0,LIME,TILE,y,fabric=12)
    p(6,-10.8,3.63,3.77,3.84,.33,14,STONE,STONE,y)
    landing(t,-42,14,4,7.81,.12)
    landing(t,-64,31,4,7.6,-.18)
    t.house(-13,35,12.6,9.16,3.51,2.16,0,SAND,0x846747,9)
    t.keep(5,27,12,45)

def cape(t):
    # Five separate bastions and connecting curtains follow a horizontal
    # walk. Keep the early Company settlement well below the ridge.
    p,y=t.site(20,29,22,18,1.79,0x887e65,role=BATTER)
    t.keep(20,29,44,41)
    tips=[(18.2*cos(angle),16.34*sin(angle)) for angle in (pi*(.1+.4*j) for j in range(5))]
    for (x,z),(X,Z) in zip(tips,tips[1:]+tips[:1]):
        a=atan2(Z-z,X-x);w=hypot(Z-z);b=atan2(z,x)
        p((x+X)/2,(z+Z)/2,w,3.06,10.21,.25,12,0x8f7c63,STONE,y-6.12,a=a,role=BATTER)
        p(x,z,8.48,8.48,10.92,.21,12,0xafa078,SAND,y-6.12,a=b+pi/4,role=BATTER)
        p(x,z,8.77,8.77,.58,.08,12,SAND,STONE,y+4.67,a=b+pi/4)
    p(0,-13,7.43,3.91,5.38,.98,15,LIME,0x5a4b38,y-.94,levels=0)
    p(0,-13,3.94,3.36,3.78,2.18,11,0xd1bea2,LEAD,y+4.61)
    p(0,4,18,7.62,5.18,2.75,0,LIME,0x675a42,y)
    for j,x in enumerate((-54,-42,-29,-17)):
        t.house(x,16+1.4*j,10.32,8.77,3.94,3.24,1,LIME,0x72503a,4,a=.1)

def mozambique(t):
    p,y=rampart(t,-36,19,30,18,4.94,0xb1a58b,False)
    p(0,3,20,6.25,4.16,1.99,0,LIME,TILE,y)
    p(-10,-6,4.01,4.01,5.19,.24,14,STONE,STONE,y)
    chapel(t,-60,16,6.25,9,LIME,0x976447,0,1)
    court(t,11,28,21,17,LIME,SAND,9)
    landing(t,26,12,5)

def mogadishu(t):
    for j in (-1,1):court(t,32*j,24+5*j,21,16,0xdbcba9,STONE,9)
    p,y=t.site(-14,47,19,15,1.72,STONE)
    p(0,0,16,11.4,5.76,.32,15,LIME,STONE,y)
    p(0,0,7.83,7.83,0,3.73,6,STONE,0xb5a995,y+6.)
    p(-7,-5,3.77,3.77,12.7,.27,14,LIME,STONE,y,levels=3)
    p(-7,-5,4.12,4.12,2.5,1.9,14,LIME,0xa39070,y+12.64,role=GALLERY)
    t.wall(-60,14,-44,14,2.35,STONE)

def basra(t):
    t.bridge(31,42,18,3.76,-.21,.78)
    court(t,4,29,26,18,0xbf9266,0xac8159,10)
    for x in (16,42):
        for j in range(3):t.house(x+sin(j)*2,57+j*11,9.77,8.24,6.19+.71*j,.3,8,SAND,0xb78659,10,2,a=.09*j)
    t.wall(-66,14,-73,47,3.76,0xb5885b)
    t.wall(-73,47,-51,80,3.64,0xbe9366)
    t.keep(-63,34,13,12)
    t.add(-63,34,7.4,6.83,7.21,.25,7,SAND,0x875535,levels=2)

def aden(t):
    p,y=battery(t,55,37,16.41,12,4.11,0x8f7858)
    p(5,0,4.75,5.08,4.06,.21,14,STONE,STONE,y)
    t.wall(48,35,34,63,2.57,0x997b57)
    t.wall(34,63,15,82,2.49,0x997b57)
    for j,(x,z) in enumerate([(-38,19),(-22,21),(-6,24)]):
        court(t,x,z,15,13,0xcfa579,0xb7976b,10)
    t.house(-49,69,7.42,6.63,5.58,.27,8,SAND,ROCK,10,2)

def muscat(t):
    for side in (-1,1):
        x=side*51;z=36+side*7
        p,y=t.site(x,z,19.8,14,6.69,0x796554,role=BATTER)
        for j in (-1,1):
            h=p(j*8.33,j*3.8,6.41,6.4,8.44+1.05*j*side,.21,14,0xba9670,STONE,y)
            p(j*8.33,j*3.8,6.91,6.9,.67,.17,14,SAND,STONE,h)
        p(0,0,16,3,5.71,.31,12,0xc19e78,STONE,y,a=.39)
        p(-3*side,2,7.91,6.49,5.31,.21,8,SAND,STONE,y)
        t.wall(x-8*side,z-3,side*24,18,3.21,STONE)
    court(t,-9,24,23,15,LIME,SAND)
    minaret(t,14,34,9.6,LIME)

def hormuz(t):
    p,y=t.site(-33,24,31,17,3.23,0x996247,role=BATTER)
    for u,w,h in [(-11,7.62,4.63),(-3,8,2.46),(8,10.7,3.54)]:
        p(u,-6,w,2.97,h,.21,12,0xa56342,0xbd936c,y)
    for side in (-1,1):
        p(side*13.2,0,3.82,13,3.83,.11,12,0x985d3f,STONE,y)
        p(side*14.2,6,6.17,6.38,6.31+side,.14,14,0xb16e49,ROCK,y)
    p(1,2,17,4.51,3.86,.22,15,0x9b6444,STONE,y)
    landing(t,16,13,3,8.34,.21,0xc19b72,0x977456,10)

def hall(t,x,d,w,l,tiers,roof,frame=WOOD,fabric=11):
    p,y=t.site(x,d,w+2,l+2,1.33,STONE)
    for j in range(tiers):
        r=1.-.179*j
        p(0,0,w*r,l*r,3.7 if not j else 2.85,3.34 if j==tiers-1 else 2.18,
          0,frame,roof,y,fabric=fabric)
        y+=5.04 if not j else 4.25
    return p,y

def calicut(t):
    hall(t,31,56,21,18,4,0x974329)
    hall(t,-33,36,15,12,2,0x854633)
    landing(t,-65,14,5,8.3,.11,WOOD,0x874429,11)
    landing(t,12,14,6,7.13,-.05)
    t.keep(-11,18,11,31)

def goa(t):
    # The cathedral still had both towers in this period.
    chapel(t,28,49,17,28,0xf0dec0,TILE,2,3)
    p,y=t.site(-19,33,20,24,1.55,0x94543e)
    p(0,0,17.91,22.1,10.47,4.43,1,0x985039,0x893c2a,y,levels=3)
    for j,w in enumerate((18.7,18.7,13.56,8.01)):
        h=4.28 if j<2 else 3.26
        p(0,-11.29,w,1.37,h,.19,15,0xa16646,0x884633,y,levels=j+1,role=2)
        p(0,-11.29,w+.42,1.78,.32,.16,12,0xb89070,0x92624a,y+h)
        y+=h+.31
    t.keep(6,32,14,47)
    for j in range(4):t.house(17+j*8.2,14,7.95,10,4.18+sin(j),2.84,0,LIME,TILE,12,2)

def colombo(t):
    p,y=rampart(t,-26,32,36,24,3.68,0x9c8973,False)
    p(1,0,22,8.95,5.74,3.18,0,LIME,TILE,y,levels=2,fabric=4)
    p(-12,0,5,14,4.21,2.91,1,LIME,TILE,y)
    t.wall(-44,21,-57,38,3.14,ROCK)
    for j in range(4):
        t.house(8+8.8*j,18,8.35,15.25,5.33+.74*cos(j),3.99,1,LIME,TILE,2,2)
    landing(t,9,36,6,7.72,.01,WOOD,0x904938,11)

def calcutta(t):
    p,y=t.site(17,25,31,20,1.51,0xa88761)
    for side in (-1,1):
        p(0,side*9,29,1.94,3.36,.19,12,0xae774e,SAND,y)
        p(side*14,0,1.89,18,3.21,.18,12,0xae774e,SAND,y)
        p(side*13,-8,5.42,5.42,4.15,.37,12,STONE,SAND,y,a=.69)
    p(0,2,19.67,8.52,5.47,2.49,0,LIME,TILE,y,fabric=1,levels=2)
    landing(t,-74,13,5,7.46,.05)
    landing(t,48,25,4)

def pagoda(t,x,d,w,h):
    p,y=t.site(x,d,w+7,w+6,2.7,0xc6a675)
    for j in range(4):
        r=w*(1-j*.127)
        p(0,0,r,r,1.12,.43,14,0xd0a255,GOLD,y)
        y+=1.37
    p(0,0,w*.66,w*.66,0,h*.32,6,GOLD,0xe2b558,y+.09)
    y+=h*.275
    for j in range(4):
        r=w*(.35-.045*j)
        p(0,0,r,r,.61,.26,14,0xbe8737,GOLD,y+.76*j)
    p(0,0,w*.23,w*.23,.6,h*.45,14,0xe1b344,0xc08a36,y+3.)
    p(0,0,.37,.37,.88,1.44,5,GOLD,GOLD,y+3.42+h*.45)
    for side in (-1,1):
        for j in (-1,1):
            p(side*w*.47,j*w*.42,2.44,2.44,1.12,4.51,14,0xb18543,GOLD,y-h*.275-4.41)

def dagon(t):
    # The Ava pin is on the lower river. Place the landing at Syriam,
    # retaining a distant shrine rather than a full inland royal skyline.
    pagoda(t,32,69,11,13.67)
    hall(t,19,48,12.5,9.31,2,0x74412c)
    for x,v,w,a in [(-47,16,15,.11),(-29,17,17,.06),(-41,32,19,-.19),(13,14,14,.05),(29,20,11,.24)]:
        t.house(x,v,w,8.12,3.64,3.22,0,0x8e5a36,0x885837,13,a=a)
    t.wall(-54,39,-31,41,1.65,ROCK,1.31)
    t.keep(-7,28,22,49)
    landing(t,36,34,4,8.03,.08)

PLANS={29:elmina,30:funchal,31:canaria,32:goree,33:luanda,34:sofala,35:cape,
       36:mozambique,37:mogadishu,38:basra,39:aden,40:muscat,41:hormuz,42:calicut,
       43:goa,44:colombo,45:calcutta,46:dagon}
