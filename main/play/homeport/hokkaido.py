"""大本营·北海道：町屋、土藏、天守、五重塔。排法和坐标见 plan.py。"""
import plan;plan.begin(115,'hokkaido',cards=18)
from plan import *
from japan_houses import FORMS
WALLS=(0xe9e2d0,0xe4dbc6,0xded4be,0xd9c9a6,0xe9e2d0);TILES=(0x55524d,0x6c675e,0x45423e,0x5f594f,0x524f55,0x66604f);BOARDS=(0x8a745a,0x7a6450,0x94806a)
def house(x,v,w,d,floors,look,t0,dur,a=None,scaffold=True):
    """look：0–7 是 houses.shop 的花样，'kura' 是土藏"""
    a=along(x)+R.uniform(-.025,.025) if a is None else a
    if clash(x,v,w,d,a,.15):return False
    if look=='kura':
        own(HOUSE,module('kura',4,1,R.randrange(2)),x,v,w,d,a,H:=R.uniform(5.3,5.9),rise:=w/2*.66,t0,dur,tint(0xece6d8,R.uniform(.95,1.02)),tint(R.choice(TILES),R.uniform(.9,1.1)));skirt=.9
    else:
        plank=look&3==3;H=(5.45 if floors>1 else 3.35)*R.uniform(.97,1.05);rise=d/2*(.44 if plank else .56)*R.uniform(.95,1.05);n=FORMS['shop'][2];n=min(n,key=lambda b:abs(b-w/1.95));skirt=1.5
        own(HOUSE,module('shop',w,floors,look),x,v,w,d,a,H,rise,t0,dur,tint(R.choice(WALLS),R.uniform(.92,1.03)),tint(R.choice(BOARDS if plank else TILES),R.uniform(.84,1.16)),PLANK if plank else None,floors=floors)
        door=Random((look&7)*31+n*7+floors).randrange(n);u=(-1+2*(door+.5)/n)*w/2;y=homes[-1][4]+(H*(1.12/2.12)-.55 if floors>1 else H-.75)
        for q in(-.62,.62):lx,lz=spot(x,v,a,u+q,-d/2-(.72 if floors>1 else .55));lamps.append((lx,y,lz,.62,t0+dur+.2,1e6,R.random(),0))
    rects.append((x,v,w,d,a,t0,dur,skirt))
    if scaffold or v<80:marks(x,z:=shore(x)+v,w,d,a,t0)
    if scaffold:frame_out(x,shore(x)+v,w,d,a,homes[-1][4],H+.5*rise,t0,dur)
    return True
# ======== 渔村 ========
s=START[2];PIER=39.
lane(-84,6.2,86,6.2,4.6,s+1.);lane(PIER,1.5,PIER,7,4.4,s+8,1.);lane(33,13,47,15,13.,s+3,3.)
deck=pier(PIER,7,-25,4.2,s+.6,9.)
house(24,13.5,10.6,8.6,2,1,s+1.8,11.)                                    # 酒馆
for k,(x,v,w,q) in enumerate(((-60,13.5,7.6,3),(-48,12.5,7.,7),(51,13.5,7.6,3),(63,15,7.8,7),(-73,16,7.2,3),(75.5,18,7.,3))):house(x,v,w,7.4,1,q,s+1.2+k*.9,8.4)
for x,v,q in((-54,20.5,7),(-66,21.5,11),(57,21.5,7),(45.5,20,0),(-41,12,11),(69,23,7),(33.5,11.5,4),(16,12.5,0),(-52,6.8+3.6,9)):yard(q,x,v,along(x)+R.uniform(-.2,.2),s+8+R.uniform(0,4))
for x,v in((-79,24),(-57,26),(47,27),(66,28),(81,26),(31,22),(-45,22)):tree(x,v,s+13+R.uniform(0,2))
for x in(-64,-30,2,30,56):lampost(x,9.3,s+11+R.uniform(0,2))
# 立旗：买下这片岸的那一刻
FX,FV=6.,7.8;FY=soil(FX,FV);own(FLAG,module('pole'),FX,FV,1.,1.,0.,60.,1.,-5.2,4.6,y=FY);rects.append((FX,FV,2.4,2.4,0,-5.2,1.,.6))
# ======== 集镇 ========
s=START[3];quay(-74,33,-1.5,s+.4,10.5);quay(45,78,-1.5,s+2.4,8.)
lane(-88,24.5,90,24.5,4.,s+1);lane(-2.8,6,-2.8,42,4.4,s+2)
house(-15,14.6,15.,10.4,2,2,s+2.2,11.5,a=along(-15))                      # 交易所
for k,x in enumerate((-29,-36.6,14.6)):house(x,14.2,6.4,9.4,1,'kura',s+1.6+k*.8,10.)
for k,x in enumerate((-80,-70.5,-61,-51,-41,-31,-21,-11,5.5,15.5,25.5,36,46,56,66,76.5)):house(x+R.uniform(-.7,.7),32.4+R.uniform(-.7,.7),R.uniform(7.2,9.4),8.4,R.choice((1,2,2)),R.choice((0,1,2,4,5,6,3,7,3)),s+2.4+k*.34,8.4,scaffold=k%2==0)
for k in range(20):x=R.uniform(-84,82);yard(R.choice((0,0,2,3,3,1,6,4)),x,R.choice((39.5,40.5,19.8)),along(x)+R.choice((0,0,pi/2))+R.uniform(-.1,.1),s+10+R.uniform(0,4),room=1.5)
for x in range(-78,82,13):lampost(x+R.uniform(-1,1),27.2,s+11+R.uniform(0,3))
for x in(-46,-22,-6,20,44):lampost(x,9.3,s+12)
for k in range(26):tree(R.uniform(-88,86),R.choice((R.uniform(37.5,43),R.uniform(19,21.8))),s+13+R.uniform(0,3))
# ======== 港城 ========
s=START[4]
lane(-98,43.5,98,43.5,4.,s+.8);lane(-98,62.5,98,62.5,4.,s+1.4);lane(-2.8,42,-2.8,72,4.4,s+1)
for r,v in enumerate((51.4,57.2+13)):
    x=-94
    while x<96:
        w=R.uniform(7.2,10.2);x+=w/2
        if not(-7.6<x<2):house(x,v+R.uniform(-.9,.9),w*.98,R.uniform(8,9.2),R.choice((2,2,1)),R.choice((0,1,2,4,5,6,3,7,3,'kura') if r else (0,1,2,4,5,6,1,2,3,7)),s+1.2+r*2.+(x+94)/190*3.2+R.uniform(0,.8),7.4,scaffold=R.random()<.34)
        x+=w/2+R.choice((.3,.5,1.2,3.4))
for k in range(34):x=R.uniform(-94,94);yard(R.choice((0,0,2,2,3,3,1,4)),x,R.choice((57.4,58.6,46.0,77)),along(x)+R.choice((0,pi/2))+R.uniform(-.1,.1),s+10+R.uniform(0,4),room=1.5)
for v in(46,65):
    for x in range(-90,92,15):lampost(x+R.uniform(-1.5,1.5),v,s+11+R.uniform(0,3))
for k in range(46):tree(R.uniform(-98,98),R.choice((R.uniform(56.4,60),R.uniform(75.5,80))),s+13+R.uniform(0,3))
for x,t in((-86,s+2.),(86,s+3.2)):                                       # 两头的炮楼
    own(TOWER,module('kura',4,1,1),x,10,7.6,8.,along(x),8.6,3.4,t,10.,0xece6d8,0x4a4844);rects.append((x,10,7.6,8.,along(x),t,10.,1.2));frame_out(x,shore(x)+10,7.6,8.,along(x),homes[-1][4],9.,t,10.)
# 船厂：船台架在石岸外头，船头朝岸
YX,YV=-27.5,-8.;A=.92;y0=2.35                                          # 斜着架，让船侧身对着海
shipyard(s,YX,YV,A,y0,lambda:own(HOUSE,module('shed'),-52.5,.7,11.6,5.6,along(-52.5),4.5,2.3,s+1.6,8.,0x8a745a,0x8a745a,PLANK,y=2.92))
for x,v,k in((-44.5,4.3,1),(-34.5,4.5,0),(-48,3.9,3),(-58.5,4.4,1),(-41.5,2.2,3)):thing('person',5,k,x,v,along(x),s+7+R.uniform(0,2),1e6,0. if k==3 else 6.,1.,R.choice(COATS),R.choice(LEGS),2.95,FOLK,.6)
for x in(-45,-29.5,-60):own(YARD,module('yard',4,1,10),x,3.2,1.,1.,0.,60.,1.,s+10,1.,y=2.92);lamps.append((x,5.27,shore(x)+3.2,1.2,s+11.2,1e6,R.random(),0))
shiplamps(s,YX,YV,A,y0)
# ======== 名城 ========
s=START[5];KX,KV=37.,97.
rects+=[(KX,KV,62,44,along(KX),s+1,2.,0.),(-43,91,27,24,0,s+1,2.,0.)]        # 天守和塔的院子，先占住
lane(-108,81.5,5,81.5,4.,s+.8);lane(69,81.5,108,81.5,4.,s+.8);lane(-2.8,72,-2.8,114,4.4,s+.8);lane(-2.8,75.,KX,75.,4.6,s+1.);lane(KX,75,KX,84,5.,s+1.2)
for r,v in enumerate((88.6,101.5)):
    x=-108
    while x<110:
        w=R.uniform(7.6,10.6);x+=w/2
        if not(-7.6<x<2):house(x,v+R.uniform(-1,1),w*.98,R.uniform(8,9.6),R.choice((1,2,2)),R.choice((0,1,2,4,5,6,3,7,3,'kura')),s+.8+r*1.4+(x+108)/216*2.8+R.uniform(0,.7),7.,scaffold=False)
        x+=w/2+R.choice((.3,1.2,3.))
del rects[-0:0]
own(KEEP,module('keep'),KX,KV+4,18.5,15.5,0.,22.5,5.4,s+1.,15.6,0xf0ebde,0x4c4a47);frame_out(KX,shore(KX)+KV+4,22,19,0.,homes[-1][4]+4.6,17.5,s+4.2,12.2)
A=along(KX);X0,X1,V0,V1=KX-29,KX+29,KV-18,KV+20
def span(x0,v0,x1,v1,t,n):[fence(x0+(x1-x0)*k/n,v0+(v1-v0)*k/n,x0+(x1-x0)*(k+1)/n,v0+(v1-v0)*(k+1)/n,t+k*.35,'wall') for k in range(n)]
span(X0,V0,KX-4.6,V0,s+3.,3);span(KX+4.6,V0,X1,V0,s+3.4,3);span(X0,V0,X0,V1,s+4.,4);span(X1,V0,X1,V1,s+4.2,4);span(X0,V1,X1,V1,s+5.,5)
own(YARD,module('gatehouse'),KX,V0,1.,1.,0.,60.,1.,s+4.,6.,0xece6d8,0x4a4844,y=soil(KX,V0)+.05)
for x in(X0+3.4,X1-3.4):own(TOWER,module('kura',4,1,1),x,V0+4.6,6.6,7.2,0.,6.8,2.8,s+2.6,9.,0xf0ebde,0x4a4844);frame_out(x,shore(x)+V0+4.6,6.6,7.2,0.,homes[-1][4],7.,s+2.6,9.)
own(PAGODA,module('tower5'),-43,91,7.4,7.4,0.,24.5,4.6,s+1.2,14.6,0xe9e2d0,0x4c4e50);frame_out(-43,shore(-43)+91,10.,10.,0.,homes[-1][4],23.,s+1.2,14.6)
def garden(x0,x1,v0,v1,n,t,keep_out):                                      # 院子里的松、石灯笼
    for k in range(n):
        x,v=R.uniform(x0,x1),R.uniform(v0,v1)
        if any(hypot(x-a,v-b)<q for a,b,q in keep_out):continue
        h=R.uniform(5,9.5);g=R.uniform(.8,1.15);trees.append((x,shore(x)+v,soil(x,v),h,.070*g,.115*g,.066*g,R.choice((12,13,14,15,5,6)),R.uniform(.95,1.25),R.random(),.5,t+R.uniform(0,2.5)))
garden(X0+2,X1-2,V0+5,V1-2,40,s+13,[(KX,KV+4,17),(KX,V0,9),(KX,V0+8,7),(X0+3.4,V0+4.6,6),(X1-3.4,V0+4.6,6)]);garden(-55,-31,80.5,102,26,s+13,[(-43,91,8.5),(-43,82,5)])
for x in(-47,-39):
    for v in(82,84.6):own(YARD,module('yard',4,1,5),x,v,1.,1.,0.,60.,1.,s+12,1.,y=soil(x,v)+.03);lamps.append((x,soil(x,v)+1.58,shore(x)+v,.7,s+13,1e6,R.random(),0))
for x in(KX-6.4,KX+6.4):own(YARD,module('yard',4,1,10),x,V0-2.4,1.,1.,0.,60.,1.,s+11,1.,y=soil(x,V0-2.4)+.03);lamps.append((x,soil(x,V0-2.4)+2.35,shore(x)+V0-2.4,1.2,s+12,1e6,R.random(),0))
for k in range(34):x=R.uniform(-104,104);yard(R.choice((0,2,2,3,1,4)),x,R.choice((94.8,95.8,84,107.6)),along(x)+R.choice((0,pi/2)),s+10+R.uniform(0,4),room=1.5)
for x in range(-104,-4,15):lampost(x,84.2,s+11+R.uniform(0,3))
for k in range(56):tree(R.uniform(-108,108),R.choice((R.uniform(93.6,97),R.uniform(106,112))),s+13+R.uniform(0,3))
# ======== 工地上的人、料、篝火 ========
crew({2:(5.2,6.4,7.4),3:(5.2,6.6,23.6,25.4),4:(5.2,6.6,24.4,42.8,44.6,61.6,63.6),5:(5.4,6.6,25,43.4,62.4,80.8,82.4)})
for k in range(9):walker(PIER+R.uniform(-1,1),R.uniform(-14,-4),pi/2,R.uniform(9,15),8+R.uniform(0,2),1e6,1,y=deck)       # 栈桥上扛货的
thing('crane',2,2,PIER,-23.6,-pi/2,10.4,y=deck);thing('crane',2,2,-66,1.2,-pi/2,32,y=2.9);thing('crane',2,2,64,1.2,-pi/2,33,y=2.9)
for g,t,vs in((14,(0,27),(5.4,6.8)),(18,(20,1e6),(5.4,6.8,24.4)),(24,(40,1e6),(5.6,24.2,43.2,62.8)),(26,(60,1e6),(6.,43.8,62.2,81.2))):
    for k in range(g):x=R.uniform(-78,78);walker(x,R.choice(vs),R.choice((0,pi))+along(x),R.uniform(6,14),t[0]+12+R.uniform(0,5),t[1],R.choice((0,0,1,2)))
for k in range(18):
    x=R.uniform(-70,74);
    if abs(x-39)>6 and not -60<x<-22:thing('cargo' if k%4 else 'stall',2,R.randrange(6) if k%4 else R.randrange(2),x,R.uniform(1.4,3),along(x),32+R.uniform(0,4),1e6,1,1,'8f8768','5f7476',y=2.95)
# ======== 船：运料的弁才船、茶船靠栈桥头，双桨小艇在大船和栈桥间来回 ========
boats=[sail(17,1.,[(47.5,-20),(52,-44),(92,-74),(160,-96),(200,-120),(170,-60),(92,-34),(58,-16)],{0:.34},74,.12,PIER),       # 弁才船
 sail(17,.92,[(31,-22),(20,-20),(-30,-22),(-96,-34),(-170,-60),(-190,-84),(-110,-46),(-20,-28)],{0:.30},88,.62,PIER),
 sail(18,1.,[(45,-12),(56,-22),(80,-30),(118,-34),(132,-26),(100,-18),(62,-10)],{0:.26},52,.4,PIER),
 sail(2,1.,[(43.6,-17),(47,-30),(41,-44),(30,-52),(24,-47),(33,-38),(41,-27)],{0:.20,3:.16},46,.05,PIER)]
finish(boats,FX,FV)
