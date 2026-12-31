"""大本营·海南：滩上几间船型屋和水上的疍家棚，长出石码头、天后宫和两条青砖街，再有船厂，最后是城墙、城门楼和八角石塔。排法和坐标见 plan.py。"""
import plan;plan.begin(121,'hainan',1650)                             # 海图上我们自己加的那一处（港城线 d5036f15）
from plan import *
import hainan_houses
from buildkit import skiff
kit.FORMS['skiff']=(skiff,2,(2,),(1,))
plan.BEACH=lambda x:9.2+1.3*sin(x*.13)+.8*sin(x*.31+1)+7.*max(0.,min(1.,(abs(x+8)-46)/26))          # 白沙滩：正中窄，两头宽
plan.COATS=('3f5a78','d8d0bc','5a6b5a','8a4a3a','4a4a50','b09468');plan.LEGS=('3a3f48','6a6254','2f3338')
BRICK_=(0x8b8880,0x7f7d77,0x979185,0x86817a);CORAL_=(0xd3c6a8,0xc9b996,0xddd2b8);WHITE_=(0xe6dfcd,0xded3bb);TILES=(0x5a5650,0x68635b,0x4c4a47,0x736a5e);GRASSY=(0xa98553,0x957650,0x857056,0x8c7552);GLAZE=0xb8782c;REDW=0xb4553c;STONEY=0xa89f8c
s2,s3,s4,s5=(START[k] for k in(2,3,4,5))
AV=2.                                                                    # 正街在哪条 x 上
TX,TV=-43.,100.;GX,GV=AV,79.5;MX,MV=27.,45.
rects+=[(TX,TV,24,24,0,s5+.6,2.,0.),(MX,MV,21,30,0,s3+.6,2.,0.),(GX,GV,24,13,0,s5+.6,2.,0.)]
def cuo(x,v,w,floors,look,t0,dur,d=None,a=None,scaffold=True,coat=None,must=False):
    """青砖厝。look 见 hainan_houses.cuo"""
    d=d or R.uniform(8.,9.2);a=along(x)+R.uniform(-.02,.02) if a is None else a
    if not must and clash(x,v,w,d,a,.12):return False
    kind=R.random() if coat is None else coat;wc,wall=(R.choice(BRICK_),BRICKS) if kind<.55 else (R.choice(CORAL_),RUBBLE) if kind<.78 else (R.choice(WHITE_),PLASTER)
    H=(6.0 if floors>1 else 3.55)*R.uniform(.97,1.05);rise=d/2*R.uniform(.60,.68);n=3 if w<11 else 5
    own(HOUSE,module('cuo',w,floors,look),x,v,w,d,a,H,rise,t0,dur,tint(wc,R.uniform(.93,1.05)),tint(R.choice(TILES),R.uniform(.88,1.12)),TILE,wall=wall,floors=floors)
    rects.append((x,v,w,d,a,t0,dur,1.4));marks(x,shore(x)+v,w,d,a,t0)
    if look&5:
        y=homes[-1][4]+(H*.54-.8 if floors>1 else H-.95)
        for q in(-1.55,1.55):X,Z=spot(x,v,a,q,-d/2-.5);lamps.append((X,y,Z,.62,t0+dur+.2,1e6,R.random(),0))
    if scaffold:frame_out(x,shore(x)+v,w,d,a,homes[-1][4],H+.5*rise,t0,dur)
    return True
def boathut(x,v,t0,dur=8.,a=None,gone=1e6):
    a=along(x)+R.uniform(-.12,.12) if a is None else a
    if clash(x,v,5.4,9.4,a,.5):return False
    own(HOUSE,module('chuan',4,1,R.randrange(3)),x,v,5.,8.6,a,3.5,1.,t0,dur,tint(0x957552,R.uniform(.9,1.1)),tint(R.choice(GRASSY),R.uniform(.92,1.08)),THATCH,wall=PLANK,style=13);rects.append((x,v,5.4,9.4,a,t0,dur,1.2))
    X,Z=spot(x,v,a,0,-4.2);lamps.append((X,homes[-1][4]+1.6,Z,.7,t0+dur+.4,gone,R.random(),0));return True
def tanka(x,v,t0,a=0.,gone=1e6):own(YARD,module('danjia',4,1,R.randrange(3)),x,v,1.,1.,a,60.,1.,t0,4.,0x8a7050,R.choice(GRASSY),THATCH,wall=PLANK,y=2.0,style=13,gone=gone);X,Z=spot(x,v,a,-1.2,-2.2);lamps.append((X,3.7,Z,.7,t0+4.4,gone,R.random(),0))
def bit(k,x,v,a,t0,room=1.4,must=False,gone=1e6,y=None,wc=STONEY):
    if not must and clash(x,v,room*2,room*2,a):return False
    own(YARD,module('hbits',4,1,k),x,v,1.,1.,a,60.,1.,t0,1.2,wc,R.choice(TILES if k==5 else GRASSY),TILE if k==5 else THATCH,wall=PLASTER,style=13,gone=gone,y=soil(x,v)+.04 if y is None else y);return True
def redpole(x,v,t0,y=None):
    if y is None and clash(x,v,.8,.8,0):return
    g=soil(x,v)+.03 if y is None else y;own(YARD,module('hbits',4,1,4),x,v,1.,1.,along(x),60.,1.,t0,1.,y=g,style=13)
    for q in(-.8,.8):lamps.append((x+q,g+3.35,shore(x)+v,.72,t0+1.2,1e6,R.random(),0))
def palm(x,v,t0,h=None,room=1.3):
    if clash(x,v,room,room,0) or any(near(L,x,v)<L[4]/2+.7 for L in lanes):return
    g=R.uniform(.85,1.2);trees.append((x,shore(x)+v,soil(x,v),R.uniform(7.,11.) if h is None else h,.155*g,.205*g,.075*g,R.choice((16,17,18,19)),1.06,R.random(),.5,t0))
def banyan(x,v,t0,h=None,room=3.):
    if clash(x,v,room,room,0) or any(near(L,x,v)<L[4]/2+.9 for L in lanes):return
    g=R.uniform(.8,1.1);trees.append((x,shore(x)+v,soil(x,v),R.uniform(4.6,6.8) if h is None else h,.095*g,.165*g,.060*g,R.choice((0,1,2,3,8,9)),R.uniform(1.05,1.35),R.random(),.5,t0))
def paving(x0,v0,x1,v1,w,t0,dur,rows=3):
    """石板街：一条条横铺"""
    L=hypot(x1-x0,v1-v0);n=round(L/1.15);ux,uv=(x1-x0)/L,(v1-v0)/L
    for k in range(n):
        d=(k+.5)*1.15;edge=-w/2
        for j in range(rows):
            q=w/rows*R.uniform(.9,1.08);e=min(w/2,edge+q)
            p=lambda o:(x0+ux*d-uv*o,v0+uv*d+ux*o)
            (a,b),(c,g)=p(edge+.015),p(e-.015);stick((a,soil(a,b)+.05,shore(a)+b),(c,soil(c,g)+.05,shore(c)+g),1.13,.14,t0+dur*k/n+R.uniform(0,.3),.3,1e6,3,R.uniform(.55,.98));edge=e
# ======== 渔村：黎家寨子、疍家水棚、栈桥 ========
s=s2;PIER=39.
lane(-82,7.4,84,7.4,4.2,s+1.);lane(PIER,1.5,PIER,8,4.4,s+8,1.);lane(24,8,24,13,8.,s+3,2.);lane(AV,8,AV,22,5.,s+4,3.)
deck=pier(PIER,7,-25,4.2,s+.6,9.)
cuo(24,16.4,11.6,1,3,s+1.8,11.,9.,coat=.6)                               # 酒馆：头一间砖石房，门前搭凉棚
for k,(x,v) in enumerate(((-12,14.6),(-20.5,16.),(-31,14.8),(-52,15.2),(-61,16.6),(-70.5,15.),(51.5,15.),(60.,16.8),(69.5,15.2),(9.8,15.4),(-25.6,27.),(-57,28.4),(56,28.6))):boathut(x,v,s+1.+k*.42)
for x,v,a in((56.,-6.5,.05),(65.,-8.,-.06),(-54.,-7.,.04),(-63.5,-8.4,-.05),(-73,-6.6,.03)):tanka(x,v,s+2.+R.uniform(0,3.5),a,s4+.6 if x<0 and x>-60 else 1e6)
for k,x,v in((9,-41,12.),(9,-80,14),(6,-5.4,11.2),(6,46.4,11.4),(2,33.6,12.2),(11,77.5,13.4),(10,17.,13.),(3,-45.6,17.4),(5,8.,24.6),(2,-65.6,11.2)):bit(k,x,v,along(x)+R.uniform(-.15,.15),s+8+R.uniform(0,4),room=1.8)
for x in(-66,-36,-16,14,31,47,64):redpole(x,10.8,s+11+R.uniform(0,2))
for x,v in((-8,20.6),(-16.4,22),(-36.,20),(-47,20.6),(-66.4,22),(-76,19),(15.6,21.4),(32.6,20),(44.6,17.4),(64.8,21),(75,18.6),(-41.,8.9+2),(-3,24.6),(34,13.8),(-86,12),(83,11.4),(45,24),(-30,33)):palm(x,v,s+12+R.uniform(0,3))
for x,v in((-44,28),(-12,31),(40,30),(70,29)):banyan(x,v,s+12.5+R.uniform(0,3))
FX,FV=AV+6.4,11.;own(FLAG,module('pole'),FX,FV,1.,1.,0.,60.,1.,-5.2,4.6,y=soil(FX,FV));rects.append((FX,FV,2.4,2.4,0,-5.2,1.,.6))
def leaning(x,v,t0,h=None):                                              # 滩上的椰子树
    g=R.uniform(.9,1.2)
    if not clash(x,v,1.2,1.2,0):trees.append((x,shore(x)+v,soil(x,v),R.uniform(6.5,10.) if h is None else h,.155*g,.205*g,.075*g,R.choice((16,17,18,19)),1.1,R.random(),.5,t0))
def sampan(x,v,a,t0,k=0,gone=1e6):own(YARD,module('skiff',4,1,k),x,v,1.,1.,a,60.,1.,t0,.9,0x7d5f3f,0x7d5f3f,THATCH,wall=PLANK,y=soil(x,v)-.05,style=13,gone=gone)
for x,v,a in((-83,5.4,1.35),(-78.6,4.8,1.62),(48,5.2,1.5),(72.6,5.,1.7),(77,5.6,1.45),(84,4.8,1.6),(-90,5.,1.5)):sampan(x,v,a,s2+4+R.uniform(0,6),R.randrange(2))
for x,v in((-88,9.4),(-81,10.),(-94,7.6),(-97,12.),(54.6,9.),(57,10.2),(68,9.6),(80.4,9.4),(87,8.4),(92,10.4),(97,7.4),(-75.6,9.8)):leaning(x,v,s2+11+R.uniform(0,3))
# ======== 集镇：石岸、牙行、天后宫、第一条青砖街 ========
s=s3;quay(-74,33,-1.5,s+.4,10.5);quay(45,50,-1.5,s+2.4,6.)
lane(-88,33.6,90,33.6,4.4,s+1);lane(AV,20,AV,52,5.4,s+2);lane(MX,33,MX,37,9.,s+2.,2.)
paving(AV,9.6,AV,31,4.4,s+4.,6.);paving(MX,25.,MX,30.4,5.,s+8.,2.)
own(YARD,module('miao',10,1,0),MX,MV-3.6,17.,9.,0.,5.4,3.5,s+1.6,12.2,REDW,GLAZE,TILE,wall=BRICKS,y=lift(MX,MV-4,17,9,0)-.1);MY=homes[-1][4]
frame_out(MX,shore(MX)+MV-3.6,18.5,10.6,0.,MY,7.6,s+1.6,12.)
own(YARD,module('miao',10,1,1),MX,MV+9.6,14.,8.,0.,9.4,3.6,s+3.,13.,REDW,GLAZE,TILE,wall=BRICKS,y=lift(MX,MV+9.6,14,8,0)-.05)
for q in(-1,1):
    bit(0,MX+q*5.,MV-14.2,0.,s+11.,must=True);redpole(MX+q*9.4,MV-13.6,s+12.);X,Z=MX+q*3.6,shore(MX)+MV-8.9;lamps.append((X,MY+3.9,Z,.95,s+13.6,1e6,R.random(),0))
bit(1,MX,MV-13.8,0.,s+11.6,must=True);lamps.append((MX,soil(MX,MV-13.8)+1.7,shore(MX)+MV-13.8,.6,s+12.8,1e6,R.random(),1))
cuo(-16.6,26.4,12.,2,5,s+2.2,11.5,8.8,coat=.1,must=True)          # 牙行（交易所）：镬耳山墙，两层
for k,x in enumerate((-84,-74.6,-65.4,-55.6,-46,-36.6,-27.2,-17.8,-8.6,12.4,47.4,57,66.4,76)):cuo(x+R.uniform(-.4,.4),41.6+R.uniform(-.5,.5),R.uniform(7.8,8.9),R.choice((1,2,2)),R.choice((4,5,6,0,1,2)),s+2.4+k*.34,8.4,scaffold=k%2==0)
for k,x in enumerate((-80.,-69.,-42.,46.,77.)):cuo(x,24.8,8.2,1,R.choice((0,1,2)),s+3.+k*.5,8.)
for k in range(22):bit(R.choice((2,3,6,10,11,9,5,12)),R.uniform(-84,84),R.choice((30.2,37.2,48.4,20.4)),R.choice((0,0,.1,-.1)),s+10+R.uniform(0,4),room=1.9)
for x in(-31,-12,13.6):bit(7,x,29.4,0.,s+10.+R.uniform(0,2),room=2.3)
for x in range(-80,86,12):redpole(x+R.uniform(-1,1),36.9,s+11+R.uniform(0,3))
for v in(13.6,20,27):
    for q in(-3.6,3.6):redpole(AV+q,v,s+11.6+R.uniform(0,2))
for k in range(26):palm(R.uniform(-88,86),R.choice((R.uniform(18.6,21),R.uniform(28.6,31),R.uniform(47,51),R.uniform(10,12))),s+13+R.uniform(0,3))
for x,v in((AV-8,35.8),(41,26),(-50.,29.6),(62,24.6)):banyan(x,v,s+13+R.uniform(0,2),7.)
# ======== 港城：船厂、两条新街、石牌坊、龙舟 ========
s=s4;lane(-98,55.6,14,55.6,4.2,s+.8);lane(40,55.6,98,55.6,4.2,s+1.);lane(-98,70.4,98,70.4,4.4,s+1.4);lane(AV,50,AV,72,5.4,s+1)
paving(AV,34.6,AV,70,4.4,s+3.,8.);own(YARD,module('pailou',4,1,0),AV,36.8+16.4,1.,1.,0.,60.,1.,s+2.,7.,STONEY,0x5a5650,TILE,wall=PLASTER,y=soil(AV,53.2)+.04);rects.append((AV-4.6,53.2,1.4,2.6,0,s+2,3,.4));rects.append((AV+4.6,53.2,1.4,2.6,0,s+2,3,.4))
for r,v in enumerate((49.8+13.2,49.6,78.4)):
    x=-94
    while x<96:
        w=R.uniform(7.6,9.4);x+=w/2
        if not(-6.4<x<10.4) and not(r==1 and (x<20 or x<42)):cuo(x,v+R.uniform(-.6,.6),w*.98,R.choice((2,2,1)),R.choice((0,1,2,4,5,6,1,2)),s+1.2+r*1.6+(x+94)/190*3.2+R.uniform(0,.8),7.6,scaffold=R.random()<.3)
        x+=w/2+R.choice((.3,.4,.8,2.8))
for x,v in((-84,12.),(82,13.),(88,22.)):boathut(x,v,s+2.+R.uniform(0,2))
YX,YV=-27.5,-8.;A=.92;y0=2.35
shipyard(s,YX,YV,A,y0,lambda:own(HOUSE,module('shed'),-52.5,.7,11.6,5.6,along(-52.5),4.5,2.3,s+1.6,8.,0x8a745a,0x957650,THATCH,y=2.92),0xa8794a)
for x,v,k in((-44.5,4.3,1),(-34.5,4.5,0),(-48,3.9,3),(-58.5,4.4,1),(-41.5,2.2,3)):thing('person',5,k,x,v,along(x),s+7+R.uniform(0,2),1e6,0. if k==3 else 6.,1.,R.choice(plan.COATS),R.choice(plan.LEGS),2.95,FOLK,.6)
for x in(-45,-29.5,-60):redpole(x,3.2,s+10,2.92)
shiplamps(s,YX,YV,A,y0)
bit(8,-8.,4.,.04,s+9.,must=True,y=2.98);bit(8,58.,10.8,.05,s+10.,room=3.)
for k in range(30):bit(R.choice((2,3,6,10,11,5,12,13)),R.uniform(-94,94),R.choice((59.,66.8,74.4,84.6)),R.choice((0,.1,-.1)),s+10+R.uniform(0,4),room=1.9)
for v in(58.6,73.6):
    for x in range(-90,92,14):redpole(x+R.uniform(-1.5,1.5),v,s+11+R.uniform(0,3))
for k in range(40):palm(R.uniform(-98,98),R.choice((R.uniform(57.6,60),R.uniform(66.4,68),R.uniform(84,88))),s+13+R.uniform(0,3))
for k in range(10):banyan(R.uniform(-98,98),R.choice((R.uniform(66,68),R.uniform(85,88))),s+13+R.uniform(0,3))
# ======== 名城：城墙、城门楼、八角石塔 ========
s=s5
own(KEEP,module('chenglou'),GX,GV+8.6,1.,1.,0.,60.,1.,s+1.,14.6,0x9a9184,0x4f5a4a,TILE,wall=BRICKS,y=soil(GX,GV+8.6)-.1);frame_out(GX,shore(GX)+GV+8.6,20,10,0.,homes[-1][4],15.,s+1.4,13.8)
for q in(-1,1):
    for k in range(9):
        x=GX+q*(9.6+5.1*(k+.5)*1.0+.2);v=GV+8.6+shore(GX)-shore(x);rects.append((x,v,5.4,5.,0,s+2,3.,.8))
        own(TOWER,module('chengqiang',8.),x,v,5.2,1.,0.,60.,1.,s+2.4+k*.55,4.,0x9a9184,0x4f5a4a,TILE,wall=BRICKS,y=soil(GX,GV+8.6)-.6)
    redpole(GX+q*6.,GV+1.,s+12.,);bit(0,GX+q*3.8,GV+1.4,0.,s+12.,must=True)
paving(AV,71,AV,82.6,4.4,s+3.,3.)
own(PAGODA,module('ta'),TX,TV+6,1.,1.,0.,38.,5.6,s+1.2,15.4,0xc3b698,0x565049,TILE,wall=RUBBLE,y=soil(TX,TV+6)-.1);frame_out(TX,shore(TX)+TV+6,13.,13.,0.,homes[-1][4],30.,s+1.2,14.4)
for k in range(5):lamps.append((TX,homes[-1][4]+3.+k*5.6,shore(TX)+TV+6-5.6+k*.46,1.1,s+16.4,1e6,R.random(),0))
for r,v in enumerate((97.,109.)):
    x=-104
    while x<106:
        w=R.uniform(8.,10.);x+=w/2
        if not(-7<x<11):cuo(x,v+R.uniform(-.8,.8),w*.98,R.choice((1,2,2)),R.choice((0,1,2,4,5,6)),s+.9+r*1.3+(x+104)/210*2.8+R.uniform(0,.7),7.,scaffold=False)
        x+=w/2+R.choice((.4,1.2,3.))
for x in range(-100,102,15):redpole(x,103.2,s+11+R.uniform(0,3))
for x,v in((TX-9,TV-7),(TX+9,TV-7),(TX-10,TV+10),(TX+10,TV+12)):trees.append((x,shore(x)+v,soil(x,v),R.uniform(7.,9.),.08,.145,.055,R.choice((0,1,2,3)),1.3,R.random(),.5,s+13+R.uniform(0,2)))
for q in(-1,1):redpole(TX+q*5.,TV-6.,s+12.5)
for k in range(44):palm(R.uniform(-106,106),R.choice((R.uniform(89,91.6),R.uniform(102,104),R.uniform(114.6,118))),s+13+R.uniform(0,3))
for k in range(14):banyan(R.uniform(-106,106),R.choice((R.uniform(89,92),R.uniform(114,118))),s+13+R.uniform(0,3))
# ======== 工地上的人、料、篝火 ========
crew({2:(6.4,7.4,8.6),3:(6.4,7.8,32.6,34.6),4:(6.4,7.8,33.6,54.6,56.6,69.6,71.4),5:(6.4,7.8,33.8,55.6,70.4,103)})
for k in range(9):walker(PIER+R.uniform(-1,1),R.uniform(-14,-4),pi/2,R.uniform(9,15),8+R.uniform(0,2),1e6,1,y=deck)
thing('crane',2,2,PIER,-23.6,-pi/2,10.4,y=deck);thing('crane',2,2,-66,1.2,-pi/2,32,y=2.9);thing('crane',2,2,14,1.2,-pi/2,33,y=2.9)
for g,t,vs in((14,(0,27),(6.4,7.8)),(20,(20,1e6),(6.4,8.,33.6)),(26,(40,1e6),(6.6,33.4,55.4,70.4)),(24,(60,1e6),(7.,55.6,70.2,103))):
    for k in range(g):x=R.uniform(-78,78);walker(x,R.choice(vs),R.choice((0,pi))+along(x),R.uniform(6,14),t[0]+12+R.uniform(0,5),t[1],R.choice((0,0,1,2)))
for k in range(12):walker(AV+R.uniform(-1.6,1.6),R.uniform(16,46),pi/2,R.uniform(8,15),33+R.uniform(0,4),1e6,R.choice((0,1)))
for k in range(12):
    x=R.uniform(-70,30)
    if not -60<x<-8 and abs(x-AV)>6:thing('cargo' if k%4 else 'stall',2,R.randrange(6) if k%4 else R.randrange(2),x,R.uniform(1.4,3),along(x),32+R.uniform(0,4),1e6,1,1,'8f8768','5f7476',y=2.95)
# ======== 船：两条福船靠栈桥和外海，舢板来回 ========
boats=[sail(15,1.,[(47.5,-20),(52,-44),(92,-74),(160,-96),(200,-120),(170,-60),(92,-34),(58,-16)],{0:.34},74,.12,PIER),
 sail(15,.86,[(31,-22),(20,-20),(-30,-24),(-96,-36),(-170,-60),(-190,-84),(-110,-46),(-20,-30)],{0:.30},88,.62,PIER),
 sail(16,1.,[(45,-12),(56,-22),(80,-30),(118,-34),(132,-26),(100,-18),(62,-14)],{0:.26},52,.4,PIER),
 sail(16,1.,[(43.6,-17),(47,-30),(41,-44),(30,-52),(24,-47),(33,-38),(41,-27)],{0:.20,3:.16},46,.05,PIER)]
# ======== 船长自己的家（manor.py）：栈桥头 ========
from manor import *
print('让出来的',clear(31.2,60.4,9.4,33.))
HX,HV,GX_=40.4,21.8,53.4;LIMEW,DARK=0xe9e3d3,0x4c4a47                          # GX_ 花园在哪条 x 上
camp(HX,13.);lodge('chuan',HX,15.4,5.4,9.2,3.7,1.,0x957552,0xa98553,THATCH,PLANK,1,13)
import manse
A_=dict(style=1,art=True);SOFT=dict(skin=TILE,wall=PLASTER)
def set_(form,x,v,w,d,H,rise,t0,dur,look=0,kind=YARD,n=1,y=None,a=0.,wc=0xe9e3d3,rc=0x4c4a47,gw=4):own(kind,module(form,gw,n,look),x,v,w,d,along(x)+a,H,rise,t0,dur,wc,rc,y=soil(x,v)+.03 if y is None else y,floors=n,**A_,**SOFT)
def terrace(x0,x1,v0,v1,t0):                                                 # 铺地：两米一块，贴着地势
    nx,nv=max(1,round((x1-x0)/2.)),max(1,round((v1-v0)/2.));sx,sv=(x1-x0)/nx,(v1-v0)/nv
    for i in range(nx):
        for k in range(nv):x,v=x0+(i+.5)*sx,v0+(k+.5)*sv;set_('bloom',x,v,sx,sv,60.,1.,t0+.12*(i+k),1.2,5,y=max(soil(x+q*sx/2,v+p*sv/2) for q in(-1,1) for p in(-1,1))+.13)
HV=22.6;own(HOUSE,module('zhai',15.,2,0),HX,HV,15.,9.6,along(HX),6.9,4.7,22.4,11.6,0xa9adb0,DARK,floors=2,y=soil(HX,HV-4.8)+1.25,**A_,**SOFT);rects.append((HX,HV,15.,9.6,0,22.4,11.6,1.3));marks(HX,shore(HX)+HV,15.,9.6,along(HX),22.4);frame_out(HX,shore(HX)+HV,15.,9.6,along(HX),homes[-1][4],8.8,22.4,11.6)      # 五开间两层，镬耳山墙，灰塑正脊
for q in(-4.5,-1.5,1.5,4.5):lamps.append((HX+q,homes[-1][4]+5.6,shore(HX)+HV-5.4,.8,34.2,1e6,r.random(),0))
terrace(HX-2.,HX+2.,11.2,15.4,33.)
s=s4;LEN=5.6
for x0,v0,x1,v1,t in((32.,10.6,HX-2.4,10.6,3.4),(HX+2.4,10.6,59.6,10.6,3.8),(59.6,10.8,59.6,28.,5.),(32.,10.8,32.,17.6,4.6)):
    k_=max(1,round(hypot(x1-x0,v1-v0)/LEN))
    for i in range(k_):
        p,q=(x0+(x1-x0)*i/k_,v0+(v1-v0)*i/k_),(x0+(x1-x0)*(i+1)/k_,v0+(v1-v0)*(i+1)/k_);mx,mv=(p[0]+q[0])/2,(p[1]+q[1])/2;z0,z1=shore(p[0])+p[1],shore(q[0])+q[1]
        own(YARD,module('qiang',8.,1,0),mx,(z0+z1)/2-shore(mx),hypot(q[0]-p[0],z1-z0)+.02,1.,atan2(z1-z0,q[0]-p[0]),60.,1.,s+t+i*.4,2.4,LIMEW,DARK,y=min(soil(*p),soil(*q),soil(mx,mv))+.03,**A_,**SOFT)
set_('menlou2',HX,10.6,1.,1.,60.,1.,s+2.,6.,wc=0xa9adb0)
for q in(-1.95,1.95):glow(HX+q,9.3,3.,s+9.,.8)
terrace(HX+2.,GX_+4.2,11.6,13.6,s+6.);terrace(GX_-3.,GX_+3.,13.6,17.6,s+6.6)                 # 院子里的路，花拱门前的场子
set_('bloom',GX_,15.8,1.,1.,60.,1.,s+9.,2.,0);glow(GX_-1.1,15.6,2.6,s+11.,.6);glow(GX_+1.1,15.6,2.6,s+11.,.6)
for k,(x,v,a) in enumerate(((49.3,18.2,.3),(57.6,18.2,-.3),(48.6,15.,.5),(58.2,15.,-.5),(34.6,14.4,.1),(35.,12.2,0.),(46.2,12.4,0.),(56.8,12.2,0.),(51.4,18.9,.1),(55.6,18.9,-.1))):set_('bloom',x,v,1.,1.,60.,1.,s+7+k*.35,1.6,1+k%2,a=a)
for k,(x,v) in enumerate(((HX-2.9,14.6),(HX+2.9,14.6),(HX-2.7,12.2),(HX+2.7,12.2),(GX_-2.7,14.),(GX_+2.7,14.))):set_('bloom',x,v,1.,1.,60.,1.,s+8+k*.2,1.4,4 if k<2 else 3)
for x,v in((31.2,19.),(50.,20.6),(60.6,14.),(60.8,22.)):trees.append((x,shore(x)+v,soil(x,v),r.uniform(7.4,9.),.155,.205,.075,16+r.randrange(4),1.06,r.random(),.5,s+13.))
for q in(-1,1):piece('hbits',0,HX+q*3.,9.2,s+12.)
s=s5;own(KEEP,module('lou',8.,1,0),GX_,24.,8.8,8.8,along(GX_),14.4,4.,s+1.4,13.,0xe2cfa8,0x3f6b52,**A_,**SOFT);rects.append((GX_,24.,9.8,9.8,0,s+1.4,8.,1.2));frame_out(GX_,shore(GX_)+24.,10.4,10.4,along(GX_),homes[-1][4],15.,s+1.4,12.6)      # 望海楼
for q in(-3.4,0,3.4):lamps.append((GX_+q,homes[-1][4]+7.,shore(GX_)+19.2,.9,s+14.6,1e6,r.random(),0))
# 门脸：点哪栋进哪间
door(TAVERN,24,16.4,7.4,14);door(TRADE,-16.6,26.4,9.4,34);door(HOME,HX,HV,14.6,34);door(INN,76.1,41.6,9.2,36);door(YARDS,YX,YV,9.5-soil(YX,YV),START[4]+13);door(LANDMARK,GX,GV+8.6,16.5,s5+12)
finish(boats,FX,FV)
