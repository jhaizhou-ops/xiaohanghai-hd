"""Port-specific late seventeenth-century silhouettes, from Mombasa to La Guaira."""
from math import pi,sin,cos
from forts import BATTER,LOOKOUT,GALLERY,LEAD,GOLD
from mediterranean import court,minaret,rampart,LIME,SAND,STONE,BRICK,TILE
from trade_coasts import WOOD,ROCK,THATCH,landing,hall,chapel,battery
from island_ports import pilings
INK=0x424646

def mombasa(t):
    # Fort Jesus, with an extra seaward salient and a recessed court.
    p,y=rampart(t,37,23,35,24,5.47,0xb2825d,False)
    p(-2,-13,9.41,8.83,8.53,.27,12,0xb3895d,SAND,y-5.34,a=.76,role=BATTER)
    p(-1,5,21,6.5,4.46,1.73,0,SAND,TILE,y)
    p(-12,0,5.9,17.1,4.04,.37,8,LIME,STONE,y)
    court(t,-26,18,24,15,LIME,SAND,9)
    minaret(t,-38,37,11.85,LIME)
    landing(t,-58,13,3)

def socotra(t):
    t.keep(-8,21,21,31)
    for j,(x,d) in enumerate([(-35,12),(-29,21),(-22,16),(13,22),(19,13),(33,24)]):
        t.house(x,d,6.1,6.37,2.34+.43*sin(j),.27,8,0xb69e80,0x92836c,9,a=.33*sin(x))
    t.wall(-46,16,-29,31,1.28,0x9b8666,1.17)
    t.wall(14,27,36,31,1.31,0x9d8668,1.12)
    landing(t,-6,12,2,6.54,.12,0xb99e73,THATCH,20)

def kolachi(t):
    # Low brush / mud shelters at a fishing creek. No gates or municipal fort.
    for x,v,w,h,a in [(-36,13,8,2.09,.17),(-25,18,8,1.83,.38),(-12,14,10,2.15,-.26),
                       (9,22,9,1.98,-.24),(20,19,8,2.08,.16),(32,13,8,1.91,-.13)]:
        t.house(x,v,w,5.78,h,2.38,0,0xb08d69,0x85613e,22,a=a)
    t.house(-20,33,11,8,2.97,.21,8,SAND,ROCK,10)
    t.wall(6,29,24,31,1.19,STONE,1.03)
    t.keep(-2,10,10,22)

def madras(t):
    # Early Fort St George, before the large later outer defences.
    p,y=t.site(23,29,34,26,1.37,SAND)
    for i in (-1,1):
        p(0,i*11,32,2.1,3.75,.22,12,LIME,STONE,y,role=BATTER)
        p(i*15,0,2.17,20,3.77,.23,12,LIME,STONE,y,role=BATTER)
        for j in (-1,1):p(i*15,j*10,5.96,5.6,4.56,.31,12,STONE,SAND,y,a=.66,role=BATTER)
    p(-6,3,13.1,9,6.36,2.13,0,LIME,TILE,y,levels=2,fabric=1)
    p(7,1,7.51,15.76,7.24,3.25,1,0xebe1ca,TILE,y,levels=2)
    p(7,-6.87,7.03,1.14,3.32,.23,15,LIME,SAND,y,levels=0)
    p(0,-11.37,5.92,2.25,5.25,1.63,15,SAND,TILE,y,levels=0)
    landing(t,-53,13,4,7.87,.08,WOOD,0x86482a,11)
    landing(t,-44,26,5,7.81,-.13,WOOD,THATCH,11)
    t.house(-39,45,14.35,8.76,5.03,3.44,0,LIME,TILE,11,2,.17)
    t.house(-12,38,10.23,11.61,3.27,2.73,1,WOOD,THATCH,11,a=-.16)

def masulipatnam(t):
    court(t,-31,22,24,17,SAND,STONE,11)
    minaret(t,-48,37,12.43,LIME,True)
    p,y=t.site(22,21,23,15,1.34,STONE)
    p(0,1,19.68,9.23,5.25,3.28,0,LIME,TILE,y,fabric=14,levels=2)
    p(0,-4,18,2.47,3.51,1.09,15,LIME,TILE,y)
    landing(t,-17,41,6,7.75,.02,WOOD,THATCH,11)

def aceh(t):
    # The early timber mosque roof predates the modern domed complex.
    hall(t,-16,41,24,21,4,0x654329,WOOD,13)
    t.wall(-38,27,1,28,1.41,WOOD,1.32)
    hall(t,32,63,19,16,2,0x994631,WOOD,13)
    landing(t,9,16,6)
    landing(t,-58,14,5)
    t.keep(-4,15,11,18)

def gia_dinh(t):
    for j in range(4):
        t.house(1.1+8.16*j,15-.66*j,7.57,12.7,3.78,2.51,1,0xd2b68b,0x664b39,15,a=-.061)
    t.bridge(-12,28,18.6,3.7,.05,.09)
    p,y=t.site(26,48,20.52,17,1.63,STONE)
    p(0,1,15.67,10.74,4.18,3.17,3,0xc48c56,0x824229,y)
    for j in (-1,1):p(j*8.36,-4,4.57,7.48,3.42,1.93,3,WOOD,0x824832,y)
    landing(t,-62,14,4,7.58,.18,WOOD,THATCH,13)

def banjarmasin(t):
    pilings(t,82)
    t.bridge(21,27,18.2,3.13,.16,.37)
    hall(t,-24,43,15.86,13.81,3,0x795137,WOOD,13)
    landing(t,33,15,4,7.5,-.06)
    landing(t,-39,19,5,7.78,.09)

def makassar(t):
    p,y=rampart(t,29,24,34,22,3.92,ROCK,False)
    p(-5,-11,8.6,8.17,6.87,.28,12,STONE,SAND,y-3.83,a=.69,role=BATTER)
    for j in (-1,1):p(0,5*j,23.44,5.07,5.06,2.19,0,LIME,TILE,y,levels=2,fabric=4)
    p(12,-1,5.78,6.11,6.72,2.48,1,LIME,TILE,y,levels=2)
    hall(t,-35,38,16.2,13.5,2,0x754031,WOOD,13)
    landing(t,-47,13,6)

def surabaya(t):
    court(t,-19,18,21,14,LIME,ROCK,14)
    hall(t,21,32,17,14,3,0x744830,WOOD,13)
    landing(t,-9,10,4,7.91,.08,WOOD,0x844527,13)
    landing(t,-43,37,4,7.71,-.16)

def haizhou(t):
    # Yizhou is inland. A low salt-shipping channel with a raised shore
    # behind it replaces the fictitious walled city at today's coast.
    for x,v,w,a in [(-51,19,14,.23),(-30,16,18,.04),(-37,32,17,.11),(-20,34,10,-.1),(21,18,12,-.11),(36,16,13,.08)]:
        t.house(x,v,w,8.6,3.71,2.31,3,LIME,INK,15,a=a)
    t.wall(-48,42,-14,40,2.22,0x97866d,1.75)
    p,y=t.site(30,43,22,12,1.53,0x91866f)
    p(0,0,16,8.13,3.67,2.93,3,0xc2ab86,INK,y)
    t.keep(3,27,22,49)
    landing(t,42,29,3,8.17,.086,LIME,THATCH,22)

def pensacola(t):
    # A stockade in the first years of Presidio Santa Maria de Galve.
    p,y=t.site(-17,26,32,24,1.1,ROCK)
    for s in (-1,1):
        p(s*15,0,1.01,22,3.76,.19,12,WOOD,THATCH,y)
        p(0,s*11,29,1.12,3.62,.16,12,WOOD,THATCH,y)
        for j in (-1,1):
            p(s*14,j*10,5.01,4.98,4.14,2.22,5,WOOD,THATCH,y,a=.72)
    p(0,3,15.71,6.92,3.67,2.22,0,WOOD,THATCH,y)
    p(0,-11,5.71,1.82,4.17,1.29,15,WOOD,0x71492a,y,levels=0)
    landing(t,18,16,4,7.58,.05,WOOD,THATCH,20)

def sukhum(t):
    # Fragmentary work, not the completed Ottoman castle of the 1720s.
    t.wall(-47,20,-34,22,1.85,ROCK)
    t.wall(-34,22,-28,28,1.22,ROCK)
    t.keep(-37,22,13,12)
    t.add(-42,22,4.8,4.4,2.73,.17,12,ROCK,STONE)
    for x,v,w,a in [(-17,14,10,.23),(-3,18,11,.31),(16,14,12,-.14),(33,25,15,-.05),(40,41,11,.28),(-16,39,12,.22)]:
        t.house(x,v,w,8,3.39,3.1,0,WOOD,0x714532,21,a=a)
    t.house(9,44,14,9,4.38,3.18,0,LIME,0x674636,7,1,.21)

def tamsui(t):
    # 红毛城：荷兰人 1644 年起的石砌方堡，没有后来的领事馆，也没刷成红的。按城防做（monuments.fortify）
    p,y=t.site(-28,42,20.61,16.89,2.91,STONE,role=4)
    p(0,0,13,12.78,8.41,.24,7,0xb59a78,STONE,y,levels=2)
    for j in range(3):
        t.house(6+9.17*j,14,8.87,7.64,3.1,2.09,3,0xb78a62,0x8a432e,15,1,-.11)
    landing(t,31,27,3)

def saint_malo(t):
    t.wall(-68,13,-18,17,5.16,0x847c70,2.52)
    t.wall(-10,17,52,13,5.19,0x8b8378,2.43)
    t.wall(52,13,67,49,5.23,0x8d8371,2.52)
    t.wall(-68,13,-56,47,5.04,STONE)
    p,y=rampart(t,49,28,22,19,4.11,0x978e7e)
    p(0,1,9.42,9.57,8.51,4.13,0,STONE,LEAD,y,levels=3)
    p,y=t.site(-20,53,18,24,1.31,STONE)
    p(0,1,14,21,9.31,5.27,1,LIME,LEAD,y,levels=3)
    p(-1,-6,5.69,6.2,16.36,3.71,5,STONE,LEAD,y,levels=4)
    for j in range(5):t.house(-48+8.51*j,26,7.82,9.63,9.11+.81*sin(j),3.6,1,STONE,LEAD,4,3)

def naples(t):
    p,y=t.site(-38,21,31,23,3.55,0x76634e,role=BATTER)
    for x,z in [(-13,-9),(-4,-10),(6,-10),(13,0),(-12,9)]:
        p(x,z,7.71,7.71,12.37,.27,14,0x88725c,STONE,y,levels=3,role=BATTER)
        p(x,z,8.39,8.39,1.23,.26,14,0x9d8664,STONE,y+12.11)
    p(0,0,25,18,10.63,.17,7,0x887258,STONE,y,levels=3)
    p(1,-10.46,5.74,2.11,10.98,.28,15,0xeae0c8,LIME,y,levels=2)
    p(0,5,18,7.3,12.01,3.16,0,SAND,TILE,y,levels=3,fabric=5)
    for x,z,w in [(24,49,13.7),(54,83,10.41)]:
        p,y=t.site(x,z,w+6,25,1.64,SAND)
        p(0,0,w+2,22,9.44,3.7,0,LIME,TILE,y,levels=3)
        p(0,0,w,w,5.5,.21,14,LIME,LEAD,y+11.4,role=GALLERY)
        p(0,0,w+.81,w+.81,0,w*.54,6,LIME,0x798374,y+16.99)
        p(0,0,2.07,2.07,1.76,1.42,14,LIME,LEAD,y+16.73+w*.54)
    for j in range(5):t.house(3+j*9.51,13,8.83,10.2,8.47+1.41*sin(j),2.75,0,LIME,TILE,5,3,a=-.08)

def benghazi(t):
    court(t,19,23,16,14,0xd3bd91,STONE)
    t.wall(-41,18,-28,14,2.23,0xbda278)
    t.keep(-33,23,9,10)
    t.add(-33,22,7.34,6.53,5.31,.32,7,SAND,STONE,levels=2)
    for j in range(4):
        t.house(-16+j*6.52,11+sin(j*2),6,6.8,2.62,.27,8,LIME,STONE,8,a=.11*j)

def manado(t):
    p,y=battery(t,14,24,21,16,2.75,ROCK)
    p(-8,-5,5.42,5.26,4.35,1.79,5,WOOD,THATCH,y)
    landing(t,-42,14,4)
    landing(t,32,28,4,7.41,-.31)
    t.house(-17,41,12.65,9.45,3.79,3.65,0,WOOD,THATCH,13)

def busan(t):
    # Choryang Waegwan. Trading compounds below the ridge and a
    # separate gate; keep high roof ridges out of the coastal sheds.
    t.wall(-50,18,-23,14,2.19,0x938a76)
    t.wall(-14,14,17,19,2.06,0x92846c)
    t.wall(17,19,13,53,2.15,0x9f8f71)
    p,y=t.site(-18,15,9.14,6,1.32,STONE)
    p(0,0,8.12,5.63,3.47,2.79,3,0x985330,INK,y)
    for row in range(2):
        for j in range(4):
            t.house(-41+12*j,26+row*13,10.9,7.2,3.82,2.44,3,LIME,INK,16,1,a=.055*row)
    hall(t,38,61,16,11,2,INK,0xb4512c,17)
    landing(t,29,17,5,7.67,.14,LIME,THATCH,17)

def edo(t):
    # The main keep was not rebuilt after 1657. Walls, corner turrets and
    # the roofscape of merchants form the approach from the river.
    for u,z in [(24,82),(72,62),(-61,74)]:
        p,y=t.site(u,z,14,13,6.11,0x817d71,role=BATTER)
        tiers=3 if u==24 else 2
        for j in range(tiers):
            w=12.52-j*2.61
            p(0,0,w,w*.81,3.19,2.91,3,0xefe3c9,INK,y)
            y+=4.82
    t.wall(30,82,66,63,6.02,0x746e66,3.71)
    t.wall(-67,74,-83,51,5.69,0x756f65,3.43)
    t.wall(29,89,69,95,5.72,0x857f70,3.28)
    t.bridge(-17,24,21,4.01,.1,.24)
    for x in (-54,8):
        for j in range(4):
            u=x+7.59*j
            t.house(u,13+.82*sin(j),7.06,10.37,4.57+.32*cos(j),2.52,1,LIME,
                    0x545252 if j%2 else 0x584a3c,16,2,a=-.09)

def la_guaira(t):
    # The customs landing and arsenal sit under the coast range, not an inland skyline.
    t.house(-51,30,17.4,10.64,4.43,2.99,0,SAND,TILE,19,a=.19)
    t.house(32,42,19.4,9.23,4.51,2.79,0,LIME,TILE,19,a=-.16)
    t.wall(-61,15,-50,14,2.64,0xab896a,1.73)
    t.keep(-8,42,8,39)
    t.wall(-49,14,-19,17,3.94,0xaf9473)
    t.wall(-10,17,27,13,3.71,0xc1a07b)
    p,y=battery(t,39,22,21,14,4.17,ROCK)
    p(7,-5,3.3,3.3,4.21,2.35,14,SAND,STONE,y)
    chapel(t,-29,51,10.82,17,0xe2c28e,TILE,1)
    p,y=t.site(5,29,23,11,1.79,STONE)
    p(0,-1,22,8.91,4.12,.22,15,LIME,STONE,y)
    p(0,-1,21.61,8.45,3.44,2.63,0,LIME,TILE,y+4.24,fabric=19)
    t.house(-14,17,7.86,4.28,5.3,.29,15,LIME,STONE,0,0)

PLANS={75:mombasa,76:socotra,77:kolachi,78:madras,79:masulipatnam,80:aceh,81:gia_dinh,
       82:banjarmasin,83:makassar,84:surabaya,85:haizhou,86:pensacola,87:sukhum,
       89:tamsui,90:saint_malo,91:naples,92:benghazi,93:manado,94:busan,95:edo,96:la_guaira}
