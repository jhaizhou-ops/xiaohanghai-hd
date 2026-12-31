"""Settlement types at the edge of the chart from Brunei to the Atlantic."""
from math import pi,sin,cos,atan2,hypot
from forts import BATTER,LOOKOUT,GALLERY,LEAD,GOLD
from mediterranean import court,minaret,rampart,STONE,LIME,SAND,TILE,BRICK
from trade_coasts import landing,chapel,battery,hall,WOOD,THATCH,ROCK

# The landing and the existing player approach are outside these short reaches.
PILES={48:(-33,27),51:(-22,31),82:(-31,5)}
def jetty(t,x,z,w,l,angle,top):
    c,s=cos(angle),sin(angle)
    def at(u,v,*args,**kwargs):
        X=x+c*u-s*v
        return t.add(X,t.bank(x)+z+s*u+c*v-t.bank(X),*args,a=angle,**kwargs)
    for side in (-1,1):
        for hand in (-1,1):
            at(w*.406*side,l*.414*hand,.38,.38,top+1.12,.07,12,WOOD,WOOD,-1.25)
    at(0,0,w+.66,l+.73,.39,.055,12,WOOD,0x997854,top-.34)
    at(0,l*.5+1.92,1.33,4.33,.32,.08,12,WOOD,0x93704d,top-.35)
    return at

def pilings(t,i):
    start,end=PILES[i]
    t.keep((start+end)*.5,4.26,end-start+2,16)
    n=round((end-start)/7.38)
    for j in range(n):
        if j==n//2:continue
        x=start+(j+.5)*(end-start)/n
        a=atan2(t.bank(x+1)-t.bank(x-1),2)
        w=5.48+.42*sin(j);l=6.18+.75*cos(j)
        v=-3.61-.71*sin(j*1.75)
        top=1.85+.27*sin(j)
        at=jetty(t,x,v,w,l,a,top)
        at(0,0,w,l,2.69+.37*cos(j),2.43+.37*sin(x),1,WOOD,THATCH if j%3 else 0x6c4938,top,fabric=13)
    for j in range(n):
        x=start+(j+.5)*(end-start)/n
        a=atan2(t.bank(x+1)-t.bank(x-1),2)
        t.add(x,1.87,(end-start)/n+.54,1.74,.44,.09,12,WOOD,0x926947,1.43,a)

def brunei(t):
    pilings(t,48)
    hall(t,26,42,18,14.42,3,0x704326)
    t.house(-26,26,15,8.31,5.16,4.35,0,WOOD,0x824827,13,2)
    for j in (0,1):landing(t,-11,15+11*j,4,7.21,-.13)

def manila(t):
    p,y=rampart(t,-51,24,26,19,4.28,0x96866c,False)
    p(0,3,16.39,7.26,4.16,2.47,0,LIME,TILE,y)
    t.wall(-40,15,11,12,4.37,STONE,2.96)
    t.wall(21,13,64,25,4.37,STONE,2.96)
    t.wall(64,25,58,71,4.26,STONE,2.82)
    t.house(16,13,9,3.76,6.31,.34,15,LIME,STONE,0,0)
    chapel(t,-12,44,14.43,24.31,LIME,TILE,1,3)
    chapel(t,41,63,12.8,23,SAND,TILE,2,2)
    t.keep(10,35,16,27)
    t.house(21,33,8.76,20.47,6.21,2.66,0,LIME,TILE,19,2)

def batavia(t):
    p,y=rampart(t,-24,24,35,23,4.1,0xad7857,False)
    p(-5,3,17.81,7.32,5.38,3.21,0,LIME,TILE,y,levels=2,fabric=2)
    p(10,0,7.11,16,4.61,3.11,1,LIME,TILE,y,fabric=2)
    t.wall(-6,12,4,18,4.01,STONE,2.34)
    for j in range(5):
        t.house(29+j*7,16+.66*sin(j),6.57,14.1,6.13+sin(j),3.89,1,BRICK,0x8b4834,2,2)
    for x in (-2,34):
        for j in range(3):t.house(x,69+8.66*j,7.5,13.36,6.17+.49*cos(x+j),3.71,1,LIME,TILE,14,2,a=pi/2)
    t.bridge(12,17,17.7,3.7,.03,.18)

def palembang(t):
    pilings(t,51)
    hall(t,-27,43,20,14,2,0x7c4827)
    t.wall(-45,32,-12,31,2.53,WOOD)
    t.wall(-44,32,-49,57,2.6,WOOD)
    landing(t,19,17,5,8.2,.08,0xa77049,0x6d432a,13)
    t.house(28,39,17,9.13,4.54,4.17,0,WOOD,THATCH,13)

def ternate(t):
    p,y=rampart(t,-18,24,29,21,3.46,0x736450,False)
    p(-4,1,16.6,7.21,4.51,2.98,0,LIME,TILE,y,fabric=4)
    p(9,3,5.13,6.19,5.17,3.21,1,LIME,TILE,y)
    landing(t,7,14,5,7.38,-.12)
    hall(t,32,42,13.7,10.68,2,THATCH)

def ambon(t):
    p,y=t.site(29,21,29,19,4.63,0x927962,role=BATTER)
    p(0,-7.53,26.51,3.6,3.68,.43,12,STONE,LIME,y)
    p(0,-8.5,7.11,2.42,4.78,1.77,15,LIME,TILE,y,levels=0)
    for side in (-1,1):
        p(12*side,-7,6.81,6.61,8.65,.28,12,STONE,LIME,y-4.66,a=.56,role=BATTER)
    p(0,2,22.1,8.56,5.74,3.16,0,LIME,TILE,y,levels=2,fabric=4)
    t.wall(15,16,-8,17,2.77,STONE)
    for j in range(4):t.house(-42+j*8.45,16+.21*j,7.94,11.19,4.26,3.3,1,LIME,TILE,14)
    landing(t,-41,34,4,8.24,.24)

def mapo(t):
    # Adjacent Han ferries: separate the grain enclosure from the landing.
    for x,v,w,a in [(-54,15,14,.13),(-36,16,17,.06),(-17,14,14,-.09),(-46,30,16,.14),(-24,28,19,-.023)]:
        t.house(x,v,w,8.4,3.74,2.87,3,LIME,0x494844,17,a=a)
    t.wall(-65,38,-11,34,2.04,0x927c60)
    t.wall(-8,31,-8,19,1.97,0x857356)
    t.keep(4,28,14,36)
    p,y=t.site(23,46,22,14,1.92,STONE)
    p(0,0,16.83,9.85,4.48,3.56,3,0x894d30,0x3f4944,y)
    for side in (-1,1):p(side*8.61,-4,3.76,5.12,2.53,2.68,3,LIME,LEAD,y)
    landing(t,22,15,6,8.49,-.07,LIME,THATCH,22)

def naha(t):
    # Low paired harbour defences and an inland ridge court.
    for hand in (-1,1):
        p,y=t.site(hand*42,13,17,12,3.48,0x998c70,role=BATTER)
        p(hand*3,-3.2,11.13,3.32,1.54,.14,12,STONE,SAND,y)
        p(0,1.45,6.74,5.52,3.68,2.57,3,WOOD,TILE,y)
        t.wall(hand*35,14,hand*19,28,2.09,STONE,2.32)
    p,y=t.site(-11,66,34,18,3.91,STONE,role=BATTER)
    p(0,0,18,11,4.55,2.5,3,0xa5442b,TILE,y)
    p(0,0,13.81,8,3.16,3.04,3,0x9a4026,0xb5603e,y+5.98)
    for s in (-1,1):p(s*13,0,5.4,13.8,3.69,2.44,3,LIME,TILE,y)
    landing(t,-21,13,5,7.7,.13,LIME,THATCH,17)

def santo_domingo(t):
    t.wall(-68,18,-21,15,4.16,STONE,2.81)
    p,y=t.site(-43,25,26,16,3.53,0xbba077,role=BATTER)
    p(-2,0,10.57,9.12,10.53,.18,7,STONE,SAND,y,levels=3)
    p(-2,0,11.22,9.72,.53,.14,12,SAND,STONE,y+10.52)
    for j in range(5):p(-6+j*2,-4,1.16,1.27,.86,.12,12,STONE,LIME,y+11.14)
    p,y=t.site(31,19,23,13,1.79,STONE)
    p(0,0,19,10,7.62,1.79,15,SAND,TILE,y,levels=2)
    chapel(t,3,52,14,25,SAND,TILE,0)
    t.keep(3,28,19,21)

def san_juan(t):
    # El Morro occupies a projecting rocky point. The later lighthouse
    # and nineteenth-century masonry are deliberately absent.
    p,y=t.site(-45,23,34,22,5.51,0x998568,role=BATTER)
    p(-4,1,23,16,4.38,.27,12,SAND,STONE,y,role=BATTER)
    p(0,-7,29,3.62,2.13,.12,12,STONE,SAND,y)
    p(0,5,17,4.85,6.42,1.86,0,LIME,TILE,y)
    for x in (-14,13):
        p(x,-8,6.14,6.31,8.11,.27,12,ROCK,STONE,y-5.74,a=.72,role=BATTER)
        p(x,-9,2.36,2.36,2.55,1.78,14,STONE,STONE,y+2.54)
    t.wall(-30,16,9,14,4.22,STONE,2.5)
    t.wall(16,14,60,28,4.39,STONE,2.51)
    chapel(t,26,49,11.16,23,LIME,TILE,1)
    t.house(12,14,7.6,5.23,5.11,.53,15,LIME,STONE,0,0)

def port_royal(t):
    # After the 1692 earthquake, open shore separates the surviving
    # Fort Charles from low timber buildings rebuilt before the 1703 fire.
    p,y=battery(t,-33,19,29,15,2.73,0xb07149)
    p(-10,-3,5.42,7.51,2.06,.26,12,0x995b41,STONE,y,a=.18)
    landing(t,15,13,4,8.73,.04,WOOD,0x744432,1)
    landing(t,21,27,3,8.41,-.18,WOOD,0x674832,19)
    t.keep(-5,25,29,37)

def veracruz(t):
    p,y=t.site(52,17,36,15,3.72,0xb99e78,role=BATTER)
    p(0,-4.95,34,3.47,2.74,.13,12,STONE,SAND,y)
    for side in (-1,1):
        p(side*15,0,6.2,10,3.54,.34,12,SAND,STONE,y)
        p(side*14,-4,3.15,3.15,5.68,1.88,14,STONE,STONE,y)
    p(0,2.7,23,6.43,4.26,1.52,15,SAND,TILE,y)
    t.wall(-62,19,-27,12,3.5,STONE)
    court(t,-17,31,26,21,LIME,SAND,19)
    chapel(t,5,54,11.7,23,LIME,TILE)

def sisal(t):
    # Sisal was a storage landing. The lighthouse and Mérida's cathedral
    # belong to another date / place.
    p,y=battery(t,-29,19,19,14,3.1,0xbda88c)
    p(6,-4,5.34,5.39,3.4,.21,12,0xd4b88a,STONE,y,a=.21)
    landing(t,9,13,5,8.64,.01,LIME,THATCH,22)
    t.house(-4,32,18.3,9.6,4.09,2.43,0,SAND,TILE,19)
    t.house(22,32,15.26,8.8,3.71,2.83,0,LIME,THATCH,22,a=.23)
    t.keep(-7,15,15,20)
    landing(t,-53,42,4,8.32,-.11,LIME,THATCH,22)

def portobelo(t):
    battery(t,-54,21,21,13,3.68,ROCK)
    battery(t,47,32,19,12,3.31,STONE)
    p,y=t.site(-10,16,30,11,1.32,0x957e6b)
    p(0,0,28,9.64,4.31,.25,15,SAND,STONE,y)
    p(0,0,27.47,9.32,3.65,2.84,0,LIME,TILE,y+4.32,levels=1,fabric=19)
    t.keep(14,25,13,33)
    landing(t,-41,34,4,8.82,-.25,WOOD,TILE,13)

def maracaibo(t):
    p,y=rampart(t,34,21,23,16,3.8,0xbf9e73,False)
    p(-4,2,11.64,5.62,3.27,2.07,0,SAND,TILE,y)
    landing(t,-36,16,5,8.76,.12,WOOD,THATCH,13)
    t.house(-17,31,16,8,4.67,2.69,0,SAND,TILE,19)

def recife(t):
    battery(t,54,17,21,14,3.44,STONE)
    t.bridge(-6,33,19.35,3.76,0,.31)
    for sign in (-1,1):
        for j in range(4):
            x=-6+sign*(14+6.41*j)
            t.house(x,13+.85*sin(j),6.07,11.31,6.89+sin(x),3.67,1,LIME,TILE,12,3,a=.06*sign)
    chapel(t,24,55,11,20,0xf2dcac,TILE)
    court(t,-36,51,21,15,LIME,SAND,19)

def trujillo(t):
    t.wall(-31,15,-16,18,1.5,STONE,2.11)
    t.wall(-30,15,-33,25,2.46,ROCK,2.11)
    t.keep(-26,24,23,17)
    t.add(-28,18,5.62,6.13,3.34,.24,12,ROCK,STONE)
    landing(t,10,14,3,8.32,-.19)
    t.house(21,38,8.62,7.45,3.21,2.51,0,STONE,THATCH,13)

def cayenne(t):
    p,y=battery(t,-28,47,21.54,16.35,3.6,0x936e55)
    p(-5,0,4.45,4.68,5.73,2.73,5,WOOD,THATCH,y)
    t.wall(-40,37,-51,17,1.89,WOOD,1.06)
    for j in range(3):t.house(-8+j*10,16,9.31,9.17,4.14,2.64,0,LIME,TILE,4,1)
    landing(t,23,23,3)

def sierra(t):
    # Estuary landing, small early trading compound. Do not backdate
    # the later Bunce Island stone complex to the river mouth.
    p,y=t.site(-29,24,23,17,1.19,ROCK)
    for sign in (-1,1):p(sign*10.4,0,1.12,16,2.57,.13,12,WOOD,WOOD,y)
    p(-2,2,14.2,7.43,3.74,3.79,0,WOOD,THATCH,y,fabric=22)
    p(0,-7.4,19.4,1.18,1.69,.16,12,WOOD,WOOD,y)
    p(7,-4,4.38,4.66,3.84,2.32,0,WOOD,THATCH,y,fabric=22)
    landing(t,22,14,4,8.9,.19);landing(t,-20,46,3,8.11,-.22)
    t.keep(-3,23,22,26)

def tome(t):
    p,y=rampart(t,31,18,22,16,3.85,0xb9a183,False)
    p(0,2,13.04,6.17,4.41,2.61,0,LIME,TILE,y)
    chapel(t,-24,33,11,19,LIME,TILE,1)
    landing(t,-13,13,4)

def boeny(t):
    # Antalaotra waterside courtyards and small separate thatched compounds.
    landing(t,-53,17,4,8.19,.16)
    landing(t,14,14,4,7.84,-.12)
    t.keep(-1,25,16,34)
    for x,v,w,l,a in [(21,34,15.1,8.7,.18),(38,37,10,8.25,.24),(-31,40,10,7.2,-.13),(-16,30,9,8,-.20)]:
        t.house(x,v,w,l,3.18,3.58,0,0x96765a,THATCH,22,a=a)
    t.wall(11,40,35,47,1.36,0xa8896b,1.28)
    t.wall(44,44,48,29,1.48,0xa8896b,1.27)
    landing(t,-17,57,4,8,.19)

PLANS={48:brunei,49:manila,50:batavia,51:palembang,52:ternate,53:ambon,57:mapo,
       60:naha,62:santo_domingo,63:san_juan,64:port_royal,65:veracruz,66:sisal,
       67:portobelo,68:maracaibo,69:recife,70:trujillo,71:cayenne,72:sierra,73:tome,74:boeny}
