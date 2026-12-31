"""Compressed landmarks in a single rigid frame per compound.
The shore is queried only at the site origin. The local datum is shared by
front, rear, turrets and every storey even on a bending bank."""
from math import pi
WHITE,CHURCH,LOOKOUT,BATTER,GALLERY=range(1,6)
LEAD=0x545760
GOLD=0xd5a54a

def london(site):
    p,y=site(65,31,36,27,2.32,0x938879)
    lime=0xded4be
    # 白塔和两圈城墙都记成城防（BATTER），monuments.fortify 按石工做，窗、垛子、射孔在那边加
    p(0,0,17.9,15.6,14.1,.1,12,0xb5ab98,LEAD,y,role=BATTER)
    p(0,0,14.4,12.2,.7,2.1,0,LEAD,LEAD,y+14.05)
    for x in (-8.6,8.6):
        for z in (-7.4,7.4):
            circular=x>0 and z>0
            w=4.3 if circular else 3.7
            top=p(x,z,w,w,17.2,.1,14 if circular else 12,0xbdb3a0,LEAD,y,role=BATTER)
            p(x,z,w-.9,w-.9,.9,2.5,13,LEAD,LEAD,top)
            p(x,z,.48,.48,.48,.78,5,0x807462,GOLD,top+3.1)
    # Projecting chapel apse, enceinte, river gate and flanking towers.
    p(8.7,-3.9,5.6,5.4,10.68,1.5,14,0xb5ab98,LEAD,y,levels=2,role=BATTER)
    for side in (-1,1):
        p(16.2*side,0,2.3,24,5.1,.08,12,0xa1967f,0xbeb5a4,y,role=BATTER)
        p(0,12*side,33,2.3,4.9,.09,12,0xa1967f,lime,y,role=BATTER)
        for z in (-11.7,11.7):
            p(15.9*side,z,5.4,5.4,7.1,.1,14,0xa1967f,LEAD,y,role=BATTER)
        p(4.9*side,-12.2,4.4,4.4,7.4,.1,14,0xa1967f,LEAD,y,role=BATTER)
    p(0,-12.9,6.0,1.1,4.6,.72,15,0xbdaF96,LEAD,y,levels=0)
    # The Monument to the west. Keep the contemporary skyline free of
    # the completed lantern of St Paul's, topped out only in 1708.
    p,y=site(-8,48,8,8,1.14,0xb6a386)
    p(0,0,5.8,5.8,3.58,.28,12,0xb09e89,lime,y)
    p(0,0,3.18,3.18,19.35,.16,14,lime,lime,y+3.73)
    p(0,0,4.83,4.83,1.02,.39,14,0xdad0bb,0x8a826c,y+22.93)
    p(0,0,2.39,2.39,1.36,.21,14,0xc8b99b,0x90794a,y+24.16)
    p(0,0,2.13,2.13,0,1.65,13,GOLD,GOLD,y+25.6)
    p(0,0,.48,.48,.43,.9,5,GOLD,0xeab154,y+27.06)

def citadel(site,x,z,w,d,h,stone,cap,skew):
    p,y=site(x,z,w,d,h,stone,role=BATTER)
    for hand in (-1,1):
        p(0,hand*(d/2-.67),w-2,1.56,1.28,.1,12,stone,cap,y-.08)
        p(hand*(w/2-.67),0,1.56,d-2,1.28,.1,12,stone,cap,y-.08)
        for side in (-1,1):
            X=hand*(w/2-1.1)
            Z=side*(d/2-1.16)+hand*skew
            # Both the base and its lip terminate on the same wall walk.
            p(X,Z,8.44,8.44,h+6.5,.1,12,stone,cap,y-h-5.,a=pi/4,role=BATTER)
            p(X,Z,8.87,8.87,.39,.1,12,cap,cap,y+1.41,a=pi/4)
            for t in (-1,0,1):
                p(X+t*2.9,Z+side*(5.18-abs(t)*2.75),1.25,1.22,.63,.07,12,stone,cap,y+1.84,a=pi/4,detail=True)
    for j in range(-3,4):
        # Gap at the entrance, permanent parapet below the embrasures.
        if j:p(3.21*j,-d/2+.63,2.17,1.54,.82,.12,12,stone,cap,y+1.23,detail=True)
    p(0,-d/2-.08,w-3,.31,.32,.07,12,cap,cap,y-.17)
    return p,y

def macau(site):
    p,y=citadel(site,31,68,31,24,5.25,0x847361,0xb3a182,1.27)
    tile=0x944e32
    for side in (-1,1):
        p(side*10,0,4.8,16,3.14,1.45,0,0xc29967,tile,y)
        p(0,side*8,13,4.48,2.93,1.4,0,0xc39968,tile,y)
    for j,w in enumerate((9.25,7.6,6.36)):
        p(0,0,w,w,3.06,1.52 if j==2 else .11,0,0xd6bb92,tile,y+3.24*j,role=LOOKOUT)
        p(0,0,w+.59,w+.59,.39,.05,12,0xb99c70,tile,y+3.24*j+2.91)
    # Whole church before 1835. Two wide storeys, two narrowing orders,
    # triangular pediment, and an intact tiled nave behind the granite front.
    p,y=site(10,47,18.7,23,2.21,0x988e7e)
    granite=0xbab1a0;trim=0xe0d7bf
    p(0,0,16.8,21.5,10.53,4.21,1,0xd3bc94,tile,y)
    h=y
    for j,(w,dy) in enumerate(((18.2,4.71),(18.2,4.29),(13.8,4.03),(9.38,3.24))):
        p(0,-11.23,w,1.28,dy,.09,15,granite,0x908977,h,role=CHURCH,levels=j+1)
        p(0,-11.23,w+.47,1.75,.37,.1,12,trim,0x8a8274,h+dy-.14)
        if j<2:
            for sign in (-1,1):
                for x in (2.03,2.73,3.43,7.44,8.18):
                    p(sign*x,-11.98,.41,.51,dy-.24,.08,12,trim,trim,h+.09,detail=True)
        if j>=2:
            for sign in (-1,1):
                p(sign*(w*.5+1.2),-11.24,.81,.91,.85,dy*.69,5,granite,trim,h+.19)
        h+=dy+.22
    p(0,-11.23,7.02,1.43,.39,2.1,1,granite,0xc4bba3,h)
    p(0,-11.23,.29,.31,1.67,.07,12,0x66564a,0x89715a,h+2.21)
    p(0,-11.23,1.27,.31,.29,.07,12,0x675447,0x89715a,h+3.26)
    for j in range(9):
        p(0,-12.5-j*.72,16.4,.8,6.-.435*j,.06,12,0xa1988b,0xc4b8a2,y-6.)

def havana(site):
    p,y=citadel(site,-52,21,31,24,5.36,0xb6a083,0xd3bd94,0)
    # A compact enclosed court, with the single lookout on a corner.
    for sign in (-1,1):
        p(0,sign*7.8,20,4.3,3.68,.61,0,0xc3a47c,0x935d41,y)
        p(sign*8.4,0,3.35,11,3.58,.51,0,0xbca37b,0x996243,y)
    p(0,-12.41,4.67,1.68,4.17,.2,15,0xd9be8c,0xac8e62,y-4.11,levels=0)
    x,z=-13.35,-9.97
    p(x,z,4.76,4.76,5.16,.12,14,0xd6b789,0xd7bf94,y+1.64)
    p(x,z,5.36,5.36,.57,.08,14,0xdac49e,0xaf9170,y+6.74)
    p(x,z,4.37,4.37,3.82,.11,14,0xdac196,0xc2a684,y+7.22,role=GALLERY)
    p(x,z,4.94,4.94,.49,.15,14,0xd7bc91,0xaa8055,y+10.98)
    p(x,z,4.91,4.91,0,2.73,6,0xceb182,0xb38a58,y+11.57)
    p(x,z,.48,.44,1.44,.98,5,0x476256,0x587162,y+14.11)
    p(x+.64,z,1.16,.22,.61,.11,12,0x456557,0x617c64,y+15.23)
