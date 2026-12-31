"""Shore studies from the western Mediterranean to the Levant and back."""
from math import pi,cos,sin
from forts import BATTER,LOOKOUT,GALLERY,LEAD,GOLD
LIME=0xe7d4ad
STONE=0xb9a180
TILE=0x99442b
SAND=0xd2b78a
BRICK=0xb47455

def rampart(t,x,d,w,l,h,stone,rounds=True):
    p,y=t.site(x,d,w,l,h,stone,role=BATTER)
    for s in (-1,1):
        p(0,s*(l/2-1),w-3,2.19,2.39,.27,12,stone,SAND,y)
        p(s*(w/2-1),0,2.26,l-3,2.39,.27,12,stone,SAND,y)
        for j in (-1,1):
            u=s*(w/2-1.8);v=j*(l/2-1.8)
            size=6.21 if rounds else 7.36
            height=h+(4.35 if rounds else 2.97)
            top=p(u,v,size,size,height+5,.24,14 if rounds else 12,stone,SAND,
                  y-h-5,a=0 if rounds else pi/4,role=BATTER)
            p(u,v,size+.54,size+.54,.64,.13,14 if rounds else 12,SAND,stone,top,
              a=0 if rounds else pi/4)
    p(0,-l/2-.48,6.13,1.12,4.47,.22,15,LIME,STONE,y-4.45,levels=0)
    return p,y

def minaret(t,x,z,h,stone,rounds=False):
    p,y=t.site(x,z,6.6,6.61,1.38,stone)
    w=3.32 if rounds else 4.25
    k=14 if rounds else 7
    p(0,0,w,w,h,.12,k,stone,STONE,y,levels=4)
    p(0,0,w+1.05,w+1.05,.66,.19,k,SAND,0x5e7974,y+h-.38)
    p(0,0,w*.66,w*.66,3.16,4.25 if rounds else .21,14,stone,LEAD,y+h+.41,role=GALLERY)
    if not rounds:p(0,0,w*.69,w*.69,0,1.62,6,stone,0x827653,y+h+3.68)
    p(0,0,.28,.28,.71,.76,5,GOLD,GOLD,y+h+(7.67 if rounds else 5.07))

def court(t,x,d,w,l,stone,cap=STONE,fabric=8):
    p,y=t.site(x,d,w,l,1.15,stone)
    for sign in (-1,1):
        p(0,sign*(l/2-2.36),w,4.72,5.25,.21,8,stone,cap,y,fabric=fabric,levels=2)
        p(sign*(w/2-2.42),0,4.75,l-9.38,4.66,.16,8,stone,cap,y,fabric=fabric,levels=2)
    p(0,-l/2,5.63,1.91,5.16,.29,15,stone,cap,y,levels=0)

def valencia(t):
    # The city was set back from the Grau landing. Preserve a low strip
    # of sheds in front of the towers, with the belfry before its espadaña.
    for j in range(5):t.house(-45+9.65*j,12+.8*sin(j),9.18,8.5,3.16+.55*sin(j*1.5),2.66,1,LIME,TILE,5,a=.12)
    p,y=t.site(-21,67,24,32,1.26,STONE)
    p(0,0,16,29,10.66,5.64,1,LIME,TILE,y,levels=3)
    p(-9,-10,8.72,8.72,19.43,.23,14,STONE,SAND,y,levels=4)
    for j in range(3):p(-9,-10,9.15,9.15,.33,.14,14,LIME,STONE,y+6.38*(j+1))
    p(-9,-10,8.95,8.95,5.24,.14,14,SAND,STONE,y+19.48,role=GALLERY)
    p(-9,-10,9.34,9.34,.86,.19,14,LIME,STONE,y+24.57)
    p,y=t.site(29,50,25,15,1.13,SAND)
    p(0,0,24,13,9.84,.36,8,SAND,LIME,y,levels=2)
    p(-8,0,6.72,9,14.19,.31,7,STONE,LIME,y,levels=3)
    for j in range(-5,6):p(j*2.16,-6.13,1.21,1.12,.91,.13,12,STONE,LIME,y+10.09,detail=True)

def genoa(t):
    # Layered square lighthouse west of the enclosed port and the arcades
    # under the palazzi along the old waterfront.
    p,y=t.site(-62,20,15,15,3.98,0x8b8170,role=BATTER)
    for k,(w,h) in enumerate(((7.4,12.68),(5.26,10.43))):
        y=p(0,0,w,w,h,.21,7,0xab9b84,LEAD,y,levels=3)
        p(0,0,w+1.8,w+1.8,.61,.14,12,0xc8b69d,STONE,y-.24)
        y+=.46
    p(0,0,3.81,3.81,2.76,1.28,14,STONE,LEAD,y,role=GALLERY)
    for j in range(6):
        x=-25+j*10.1;d=13+sin(j*.93);w=9.85
        z=t.bank(x)+d
        a=.06+(-.03*j)
        t.keep(x,d,10,11)
        top=t.add(x,d,w,10.9,3.84,.18,15,STONE,SAND,a=a)
        t.add(x,d,w-.24,10.57,7.58+1.63*sin(x),2.37,0,LIME,TILE,top+.12,a,3,fabric=5)
    p,y=t.site(39,57,21,23,2.84,STONE)
    p(0,0,14.63,21,11.26,4.22,1,LIME,TILE,y,levels=3)
    p(0,0,10.3,10.3,4.75,.14,14,LIME,LEAD,y+13.5,role=GALLERY)
    p(0,0,11.8,11.8,0,6.12,6,STONE,LEAD,y+18.28)
    p(0,0,2.17,2.17,1.74,1.82,14,LIME,LEAD,y+24.12,role=GALLERY)

def marseille(t):
    p,y=rampart(t,-53,23,29,18,4.42,0xbe9471,False)
    p(-6,1,9.54,8.22,10.53,.25,7,STONE,SAND,y,levels=3)
    p(-6,1,10.35,9.02,.67,.14,12,LIME,SAND,y+10.51)
    p(8,-4,5.38,5.38,13.23,.47,14,LIME,STONE,y,levels=4)
    p(8,-4,6.13,6.13,1.29,.25,14,STONE,LIME,y+13.48)
    p,y=rampart(t,56,31,35,23,4.66,0xb27e61,False)
    p(0,2,22,11,4.34,.17,12,0xc39370,STONE,y,role=BATTER)
    p(0,2,15,8.7,3.4,2.09,0,SAND,TILE,y+4.41,levels=1)
    for j in range(4):
        t.house(-23+j*10.9,16,10.31,15.4,4.22+.43*sin(j),2.75,1,LIME,TILE,5,a=.025*j)

def syracuse(t):
    # Low fortress on the tip of Ortigia. Omit the later Baroque front
    # of the cathedral in the rebuilding years following 1693.
    p,y=rampart(t,45,21,29.2,26.3,5.17,0xc7ad83)
    p(0,0,21,18,3.46,.24,8,SAND,LIME,y,levels=1)
    for j in range(-4,5):p(j*2.47,-12,1.38,1.77,.78,.19,12,LIME,STONE,y+2.54,detail=True)
    t.wall(-62,12,23,11,2.7,0xc9b18b)
    p,y=t.site(-20,44,22,29,1.06,STONE)
    p(0,0,14,26,8.43,3.4,1,SAND,TILE,y,levels=2)
    for sign in (-1,1):p(sign*7,0,3.86,23,6.46,1.94,1,LIME,TILE,y)
    p(0,-12,17,3.67,5.6,.14,12,SAND,STONE,y)

def piraeus(t):
    # Sparse landing, masonry court and the much more distant ruined
    # acropolis. The port lion had already been removed in 1687.
    p,y=t.site(-34,34,24,19,1.41,STONE)
    p(0,0,9,15,5.62,2.62,1,LIME,TILE,y,levels=1)
    p(0,2,5.31,5.31,2.16,.15,14,LIME,TILE,y+6.79)
    p(0,2,5.66,5.66,0,2.53,6,SAND,TILE,y+9.03)
    for side in (-1,1):p(side*9.33,0,4.31,18,3.31,1.99,1,SAND,TILE,y)
    p(0,-8.26,20,1.87,3.32,.21,15,STONE,TILE,y,levels=0)
    for j in range(3):t.house(-76+8*j,13+1.89*j,6.8,6.42,2.83,1.54,0,SAND,TILE,5)
    p,y=t.site(45,121,43,21,2.61,0x907d64,role=BATTER)
    for j in (-1,1):
        p(17*j,2.6*j,7.82,8.41,3.12,.16,12,STONE,SAND,y-2.34,a=.26*j)
    p(-3,0,32,13,1.21,.12,12,STONE,STONE,y)
    for side in (-1,1):
        for j in range(12):
            if 4<=j<=7 and side==-1:continue
            p(-17+2.57*j,side*5.41,1.26,1.26,6.12,.24,14,LIME,STONE,y+1.26)
        for x in (-12,6):p(x,side*5.41,11.48,1.66,1.24,.16,12,LIME,SAND,y+7.48)

def candia(t):
    p,y=rampart(t,-39,19,23,15,4.86,STONE,False)
    p(-3,1,12,8,3.31,.14,12,SAND,STONE,y)
    p(5,-4,2.67,2.67,6.13,.19,14,LIME,STONE,y)
    # The fronts of the covered Venetian slipways face the sea.
    for j in range(5):
        x=2.3+6.88*j
        t.keep(x,18,6.87,17.2)
        base=t.add(x,18,6.75,16.83,5.03,2.46,1,STONE,0x89634d)
        t.add(x,9.46,6.67,.58,5.59,.54,15,SAND,TILE,base-5.2,levels=0)
    t.wall(-21,38,45,34,3.63,STONE,2.21)
    minaret(t,17,53,12.24,SAND,True)

def larnaca(t):
    # Scala by the customs landing, with the main settlement behind the gap.
    # Keep the castle low and imperfect. The harbour is an open roadstead.
    p,y=t.site(23,20,24,17,2.17,0xb09a7a,role=BATTER)
    for x in (-11,11):p(x,0,2.1,16.24,3.06,.18,12,STONE,SAND,y)
    p(0,-7.5,20,2.26,2.87,.1,12,STONE,SAND,y)
    p(-1,4,20,7.43,4.88,1.16,0,STONE,TILE,y,fabric=7)
    p(8,-5,6.56,5.9,5.1,.41,7,SAND,STONE,y,levels=2)
    p(-4,-8.56,4.25,.58,4.14,.15,15,STONE,STONE,y-1.43,levels=0)
    court(t,-24,21,20,15,LIME,STONE,7)
    t.house(-6,14,12,7,3.63,1.55,0,STONE,TILE,5,a=-.06)
    minaret(t,35,44,9.63,LIME,True)
    t.house(24,44,13,12,6.1,2.43,0,SAND,TILE,7)
    t.keep(1,44,24,25)
    for j in range(3):t.house(-56+6.51*j,14-j,5.97,9.81,3.21,1.91,1,STONE,TILE,5)

def ragusa(t):
    # Fort St John at the harbour entrance; lower arsenal arches and
    # the high landward wall rise towards the rear, following the slope.
    p,y=t.site(-43,16,21,15,5.11,STONE,role=BATTER)
    p(-5,-1,14.73,14.43,6.16,.41,14,SAND,STONE,y,levels=2,role=BATTER)
    p(4,0,11.82,12,5.97,.23,12,STONE,SAND,y)
    t.wall(-36,14,-17,16,5.11,SAND,2.64)
    t.wall(9,14,47,19,4.85,SAND,2.77)
    t.wall(47,19,59,54,5.81,STONE,2.72)
    t.wall(-45,20,-60,58,5.67,STONE,2.87)
    t.wall(-60,58,-28,89,6.42,STONE,3.4)
    t.wall(-28,89,59,54,5.08,SAND,2.93)
    p,y=t.site(-4,17,21,11,.86,STONE)
    p(0,0,20,10,6.32,2.4,15,SAND,TILE,y)
    p,h=t.tower(19,35,1.41,15.73,4.52,LEAD,SAND)
    p(0,0,4.3,4.3,2.51,2.45,11,LIME,LEAD,h)
    p,y=t.site(-28,87,12,11,4.56,STONE)
    p(0,0,11.4,11.4,7.87,.32,14,SAND,STONE,y,levels=2,role=BATTER)
    p(0,0,12.09,12.09,.8,.2,14,STONE,SAND,y+7.97)

def beirut(t):
    t.wall(-59,14,-24,12,3.55,STONE)
    t.wall(1,13,48,12,3.48,SAND)
    for x in (-29,43):
        t.keep(x,13,8,8)
        t.add(x,13,7.54,7.23,7.38,.24,7,STONE,SAND,levels=2)
    court(t,17,30,23,17,SAND,STONE,9)
    p,y=t.site(-20,46,14,24,1.61,STONE)
    p(0,0,12.63,21,8.69,3.51,1,STONE,0x93624c,y,levels=2)
    p(0,-9,8.83,4,4.37,.4,15,LIME,STONE,y)
    minaret(t,-31,41,13.53,LIME,True)

def alexandria(t):
    p,y=rampart(t,-55,18,32,23,3.07,STONE,False)
    p(0,0,17.63,15.71,12.31,.35,7,LIME,STONE,y,levels=3)
    p(0,0,18.31,16.28,.63,.22,12,SAND,LIME,y+12.32)
    for side in (-1,1):
        for j in (-1,1):
            p(side*8.16,j*7.11,4.41,4.41,14.58,.34,14,SAND,STONE,y,levels=3,role=BATTER)
            p(side*8.16,j*7.11,5.17,5.17,1.24,.14,14,LIME,STONE,y+14.33)
    court(t,16,26,24,17,LIME,SAND)
    t.wall(-42,18,-19,23,3.71,STONE,2.73)

def tripoli(t):
    p,y=rampart(t,27,20,34,20,5.42,0xb58860,False)
    p(6,1,13,11,6.22,.32,8,SAND,STONE,y,levels=2)
    p(-7,1,9.73,10,4.71,.29,8,0xc79562,STONE,y,levels=2)
    p(-7,0,6.43,6.43,0,3.22,6,LIME,0x9f937c,y+4.96)
    p,y=t.site(-16,26,21,14,1.37,STONE)
    p(0,0,18,12,5.21,.18,15,LIME,STONE,y)
    for j in range(5):
        for row in (-1,1):p((j-2)*3.48,2.97*row,3.42,3.42,0,1.73,6,LIME,0xbcb5a1,y+5.37)
    minaret(t,-29,29,14.54,SAND,True)

def tunis(t):
    # Keep the religious core inland of the lake port. A flat horizon
    # of terraced houses, square and Ottoman polygonal shafts.
    court(t,19,57,32,24,LIME,SAND)
    p,y=t.site(19,73,24,8,1.11,STONE)
    p(0,0,23,7,7.53,.27,7,SAND,STONE,y,levels=2)
    p(0,-2,7.11,7.11,0,3.64,6,LIME,0x9d9076,y+7.63)
    minaret(t,-31,43,14.77,LIME,True)
    court(t,-47,40,21,16,0xe0c79f,0xa38f74)
    t.wall(-63,19,-13,21,3.28,SAND)
    t.wall(-2,21,58,18,3.14,SAND)
    for j in range(4):t.house(-31+j*10.25,10+sin(j),9.8,6.68,3.04,.24,8,LIME,STONE,8)

PLANS={14:valencia,15:genoa,16:marseille,17:syracuse,19:piraeus,20:candia,
       21:larnaca,23:ragusa,24:beirut,25:alexandria,26:tripoli,28:tunis}
