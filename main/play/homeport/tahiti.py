"""大本营·塔希提：沙滩上的草屋和独木舟，长成有大敞棚、造船滩、双体大船的港口，最后砌起十级石祭坛和五十米长的大会堂。排法和坐标见 plan.py。"""
import plan;plan.begin(108,'tahiti',1769)
from plan import *
import tahiti_houses
plan.COATS=('d9ccb0','c9a56a','a5553a','e2d8c2','8c6a42','b98b52');plan.LEGS=('7a5338','6d4a32','855c3e')
THATCH_=(0xa98553,0xb58d56,0x957650,0x857056,0x766a5a,0x8c7552,0x9c8058);POST=(0x7d5f3f,0x6f5337,0x8a6b48);CORAL,BASALT,OLD=0xd6c7a4,0x5f594f,0xb5a88c
GOLDEN=0xbd9356
SIZE={5:(9.8,5.6,2.15,3.0),7:(13.6,6.4,2.3,3.5),9:(17.6,7.2,2.45,4.0)}
s2,s3,s4,s5=(START[k] for k in(2,3,4,5))
# 大地标先占住地方：祭坛和石院、大会堂、门前大道
KX,KV=33.,96.;BX,BV=-42.,86.
rects+=[(KX,KV,58,28,0,s5+.6,2.,0.),(KX,KV-24,50,20,0,s5+.6,2.,0.),(BX,BV,62,26,0,s5+.6,2.,0.)]
def put(form,x,v,w,d,H,rise,t0,dur,look=0,rc=None,wc=None,a=None,kind=HOUSE,skirt=1.2,gap=.35,y=None,skin=THATCH,wall=PLANK,mark=True,size=None,must=False):
    a=along(x)+R.uniform(-.05,.05) if a is None else a
    if not must and clash(x,v,w,d,a,gap):return False
    own(kind,module(form,w if size is None else size,1,look),x,v,w,d,a,H,rise,t0,dur,tint(R.choice(POST) if wc is None else wc,R.uniform(.93,1.06)),tint(R.choice(THATCH_) if rc is None else rc,R.uniform(.92,1.08)),skin,wall=wall,style=13,y=y)
    rects.append((x,v,w,d,a,t0,dur,skirt))
    if mark:marks(x,shore(x)+v,w,d,a,t0)
    return True
def fare(x,v,t0,n=None,look=None,dur=7.6,**k):
    n=n or R.choice((5,5,7));w,d,H,rise=SIZE[n];ok=put('oval',x,v,w,d,H,rise,t0,dur,R.randrange(8) if look is None else look,**k)
    if ok:                                                                # 门里头透出火塘的光
        X,Z=spot(x,v,homes[-1][7],0,-d/2-.1);lamps.append((X,homes[-1][4]+1.35,Z,.95,t0+dur+.4,1e6,R.random(),0))
    return ok
def chief(x,v,t0,look=0,dur=8.6):
    a=along(x)
    if clash(x,v,20.6,12.6,a,.2):return False
    y=dais(x,v-.5,21.,12.,t0,0,2.2);own(HOUSE,module('chief',17.6,1,look),x,v,16.,7.,a,2.6,4.3,t0+1.8,dur,tint(R.choice(POST),1.),tint(GOLDEN,R.uniform(.9,1.05)),THATCH,wall=PLANK,style=13,y=y);rects.append((x,v,20.6,12.,a,t0,dur,1.4));marks(x,shore(x)+v,20,11.6,a,t0)
    for q in(-3.6,3.6):X,Z=spot(x,v,a,q,-5.);torch(X,Z-shore(X),t0+dur,y)
    return True
def bit(k,x,v,a,t0,gone=1e6,w=1.,room=1.4,must=False,y=None,wc=0xa79c86):
    if not must and clash(x,v,room*2,room*2,a):return False
    own(YARD,module('tbits',4,1,k),x,v,w,1.,a,60.,1.,t0,1.2,wc,THATCH_[0],THATCH,wall=RUBBLE,style=13,gone=gone,y=ground.soil(*spot(x,v,a,0,0))+.04 if y is None else y);return True
def torch(x,v,t0,y=None):
    g=soil(x,v)+.03 if y is None else y
    if y is None and clash(x,v,.7,.7,0):return
    own(YARD,module('tbits',4,1,1),x,v,1.,1.,R.uniform(-.2,.2),60.,1.,t0,1.,y=g,style=13);lamps.append((x,g+2.72,shore(x)+v,.62,t0+1.2,1e6,R.random(),0))
def hearth(x,v,t0,gone=1e6,size=.62):
    if bit(4,x,v,R.uniform(0,3),t0,gone,room=1.):lamps.append((x,soil(x,v)+.18,shore(x)+v,size,t0+1.,gone,R.random(),1))
def stack(k,x,v,a,t0,gone=1e6,must=False):
    if not must and clash(x,v,4.6,4.6,a,.1):return False
    own(YARD,module('fata',4,1,k),x,v,3.8,3.8,a,60.,1.,t0,3.,0x7d5f3f,R.choice(THATCH_),THATCH,style=13,gone=gone,y=lift(x,v,3.4,3.,a)-.05);rects.append((x,v,4.6,4.6,a,t0,3.,.5));return True
def canoe(k,x,v,a,t0,gone=1e6,y=None):own(YARD,module('vaa',4,1,k),x,v,1.,1.,a,60.,1.,t0,.9,y=max(.12,soil(x,v)-.10) if y is None else y,gone=gone,style=13)
def ship(k,x,v,a,t0,gone=1e6):own(GOODS,module('pahi',4,1,k),x,v,5.,23.,a,60.,1.,t0,1.6,0x7d5f3f,GOLDEN,THATCH,y=0.,gone=gone,style=13)
def low(x0,v0,x1,v1,t0,gap=None):                                         # 石矮墙，一段段砌
    n=max(1,round(hypot(x1-x0,v1-v0)/4.2))
    for k in range(n):
        p,q=(x0+(x1-x0)*k/n,v0+(v1-v0)*k/n),(x0+(x1-x0)*(k+1)/n,v0+(v1-v0)*(k+1)/n);mx,mv=(p[0]+q[0])/2,(p[1]+q[1])/2
        if gap and abs(mx-gap)<3. and v0==v1:continue
        bit(2,mx,mv,atan2(q[1]-p[1],q[0]-p[0]),t0+k*.22,w=hypot(q[0]-p[0],q[1]-p[1])+.1,must=True,y=min(soil(*p),soil(*q))+.02)
def palm(x,v,t0,h=None,gone=None):
    if t0>=s4 and 24<x<42 and v>50 or clash(x,v,1.3,1.3,0) or any(near(L,x,v)<L[4]/2-.2 for L in lanes):return
    g=R.uniform(.85,1.2);trees.append((x,shore(x)+v,soil(x,v),R.uniform(7.,11.5) if h is None else h,.155*g,.205*g,.075*g,R.choice((16,17,18,19)),1.06,R.random(),.5,t0))
def broad(x,v,t0,h=None):
    if 0<x<66 and v>48 or clash(x,v,3.4,3.4,0) or any(near(L,x,v)<L[4]/2+.9 for L in lanes):return
    g=R.uniform(.8,1.1);trees.append((x,shore(x)+v,soil(x,v),R.uniform(4.6,6.6) if h is None else h,.105*g,.185*g,.065*g,R.choice((0,1,2,3,8,9)),R.uniform(1.,1.3),R.random(),.5,t0))
def dais(x,v,w,d,t0,look=0,dur=2.4,tone=0xb8a98a,y=None,a=0.):
    own(YARD,module('dais',4,1,look),x,v,w,d,a,60.,1.,t0,dur,tone,tone,RUBBLE,wall=RUBBLE,style=13,y=ground.soil(*spot(x,v,a,0,-d/2))-.02 if y is None else y);return homes[-1][4]+(1.2,1.8,1.75,.5,1.8)[look]
def mole(x,v0,v1,w,t0,dur):
    """珊瑚石长堤：一段段往外垒，脚下滚着大石头，头上搭木跳板"""
    n=round((v0-v1)/3.2);z=shore(x);L=(v0-v1)/n
    for k in range(n):own(YARD,module('dais',4,1,2),x,v0-(k+.5)*L,w+R.uniform(-.2,.25),L+.04,R.uniform(-.02,.02),60.,1.,t0+dur*.86*k/n,1.5,tint(0xc6b797,R.uniform(.92,1.05)),0xc6b797,RUBBLE,wall=RUBBLE,style=13,y=R.uniform(-.05,.03))
    for k in range(34):
        q=R.choice((-1,1));a=v0-R.uniform(3,v0-v1);b=R.uniform(.5,1.1);stick((x+q*(w/2+R.uniform(.5,1.9))-b,R.uniform(-.5,.25),z+a),(x+q*(w/2+R.uniform(.5,1.9))+b*.4,R.uniform(-.5,.25),z+a+R.uniform(-.8,.8)),R.uniform(.8,1.5),R.uniform(.6,1.),t0+dur*(.1+.86*(v0-a)/(v0-v1)),.4,1e6,3,R.uniform(.6,.98))
    for k in range(6):q=x-w/2+.5+k*(w-1.)/5;stick((q,1.88,z+v1+3.),(q,1.70,z+v1-6.5),.66,.12,t0+dur*.92+k*.08,.4,1e6,4)
    for q in(-1,1):
        for a in(-2.4,-6.2):stick((x+q*w*.45,2.5,z+v1+a),(x+q*w*.45,-4.,z+v1+a),.34,.34,t0+dur*.86,.6,1e6,0)
    return 1.95
# ======== 渔村 ========
s=s2;PIER=39.
lane(-84,8.6,86,8.6,3.8,s+1.);lane(PIER,1.5,PIER,9,4.4,s+7,1.);lane(24,10,24,16,9.,s+3,3.);lane(4,8,4,20,7.,s+4,3.)
deck=mole(PIER,6.,-21.,4.6,s+.5,10.)
fare(24,17.4,s+1.6,9,0,10.5,rc=GOLDEN)                                   # 酒馆：敞着的宴会大屋，席子上摆着卡瓦盆
for k in(-4.6,0,4.6):bit(11,24+k,13.2 if k else 12.6,0,s+12+R.uniform(0,1),must=True)
for k,(x,v,n,l) in enumerate(((-8.4,15.4,7,1),(-23.,16.2,5,3),(-61,16.4,5,1),(-74.5,15.6,5,2),(53,17.8,7,1),(69,16.4,5,2),(9,25.5,5,3),(-36,27.4,7,1),(40.5,27.4,5,1),(-52,27.4,5,0))):fare(x,v,s+.9+k*.36,n,l,7.8,rc=THATCH_[(k*3)%7])
for x,v,g in((-50,4.4,1),(-34,4.6,1),(-14.5,4.8,0),(-19,4.4,0),(10,5.,0),(15,4.6,0),(-66,4.6,0),(57,4.6,0),(62.5,5.,0),(27,4.8,0)):canoe(R.randrange(4),x,v,R.uniform(-.22,.22),s+3+R.uniform(0,7),s4+.8 if g else 1e6)
put('canoehut',-83,11.5,5.4,9.8,1.0,4.3,s+2.6,8.,0,a=.05);put('canoehut',80.5,11.,5.4,9.8,1.0,4.3,s+3.4,8.,1,a=-.05)
for x,v,k in((-17,9.6+3,5),(61,11.6,5),(33.8,23,3),(-17,24.6,3),(17,29.6,3),(-66,24.6,3)):bit(k,x,v,R.uniform(-.2,.2),s+8+R.uniform(0,4),room=2.2)
for x,v,k in((-42,14.4,5),(-48.4,16.4,8),(-37,9.8,13),(-52,11.4,5),(-33,16.8,8)):bit(k,x,v,R.uniform(-.2,.2),s+7+R.uniform(0,4),room=1.8,gone=s4+.4+R.uniform(0,.5))     # 造船滩动工前收走
stack(2,14.5,15.2,.05,s+9.5);stack(0,-18,19.4,0.,s+8.);stack(0,62,24,0.,s+8.6)
for x,v in((-3,21.4),(-14.4,11.6),(-43,9.6),(46,12.6),(-65,21.8)):hearth(x,v,s+9.4+R.uniform(0,1.5),s4+.4 if x==-43 else 1e6)
for x in(-54,-20,-4,16,33,50,72):torch(x,11.1,s+10.8+R.uniform(0,2))
for x,v in((-2.2,11.6),(-15.6,20.6),(-29.4,21.8),(-55,20.5),(-66.4,21.4),(-78,18.6),(12.6,20.6),(35,12.4),(33,29),(46,24),(60,21),(75,21.6),(2,29.5),(-24,23.5),(-68,10.8),(66,10.8),(12.8,11.)):palm(x,v,s+12+R.uniform(0,3))
for x,v in((-13,27),(-27,30),(-42,24.5),(49,29),(21,26),(-58,24)):broad(x,v,s+12.5+R.uniform(0,3))
FX,FV=4.,11.4;own(FLAG,module('pole'),FX,FV,1.,1.,0.,60.,1.,-5.2,4.6,y=soil(FX,FV));rects.append((FX,FV,2.4,2.4,0,-5.2,1.,.6))
# ======== 集镇 ========
s=s3
lane(-88,37,90,37,4.2,s+1);lane(4,18,4,50,4.6,s+2)
MY=dais(-12.,45.5,21.,11.4,s+1.,3);own(HOUSE,module('market',17.6),-12.,45.5,20.8,10.8,0.,3.9,5.2,s+2.6,10.6,0x7d5f3f,GOLDEN,THATCH,wall=PLANK,style=13,y=MY);rects.append((-12.,45.5,23.6,14.,0.,s+1.8,11.,1.6));marks(-12,shore(0)+45.5,22,12,0.,s+1.8)      # 交易大棚
for q in(-7,-2.4,2.4,7):lamps.append((-12+q,soil(-12,45)+2.6,shore(0)+45.5-5.6,1.15,s+13.5,1e6,R.random(),0))
chief(25,46.2,s+2.2,1)
for k,x in enumerate((-86,-71,-56,-38,-36,42.5,57,72,87)):fare(x+R.uniform(-.8,.8),45.+R.uniform(-1,1),s+2.2+k*.5,None,None,7.8)
for x,v,k in((-66,28.6,0),(-75.5,29,0),(72,28,0),(80,24.4,0),(-6,33.0,2),(-19.6,33.2,2),(54,28.4,0)):stack(k,x,v,R.uniform(-.1,.1),s+6+R.uniform(0,4))
for x,v,k in((-82,34,3),(-42,33.,8),(-59,33.4,3),(32.5,33.4,8),(66,33.6,3),(82,33.4,3),(11,33.4,7),(-28,33.4,8),(46,33.6,3)):bit(k,x,v,R.uniform(-.1,.1),s+9+R.uniform(0,5),room=2.)
for x in range(-78,86,13):torch(x+R.uniform(-1,1),39.9,s+11+R.uniform(0,3))
for x in(-10,-1.6,9.6,18):bit(6,x,3.2 if x<-1 or x>12 else 11.4,0.,s+12+R.uniform(0,1),room=.6)
for v in(20.6,27,33.6):
    for q in(-3.5,3.5):bit(12 if v<21 else 9 if v>33 else 0,4+q,v,0.,s+12+R.uniform(0,2),room=.7)
for x,v in((-3.4,22.6+20),(-45,39.8),(-64,41),(-79,41.6),(13,40.8),(38,40.8),(50,41),(65,41),(79,41.4),(-28,40.6),(-90,40),(35,51),(13.4,52)):palm(x,v,s+13+R.uniform(0,3))
for k in range(10):broad(R.uniform(-90,90),R.choice((R.uniform(29,33),R.uniform(50,53))),s+13+R.uniform(0,3))
for x,v,a in((33.6,-13.5,0.),(45.2,-9.,3.05)):ship(1,x,v,a,s+10+R.uniform(0,3))
# ======== 港城：造船滩、两条新街、更多大船 ========
s=s4;YX,YV,YA=-30.,2.4,.30
lane(-98,58.6,98,58.6,4.,s+.8);lane(-98,72,-76,72,4.,s+1.4);lane(66,72,98,72,4.,s+1.4);lane(4,50,4,76,5.,s+1)
own(HOUSE,module('boathouse'),-46.5,10.4,10.6,18.6,-.42,4.4,4.6,s+1.2,8.6,0x7d5f3f,GOLDEN,THATCH,wall=PLANK,style=13,y=soil(-46,8)+.03);rects.append((-46.5,10.4,11.,18.,-.42,s+1.2,8.,1.2))
for k in range(12):                                                       # 滚木：从棚前一直排到水里
    w=11.4-k*2.0;x,z=spot(YX,YV,YA,0,w);v=z-shore(x);y=(soil(x,v) if v>1.5 else max(-.55,soil(x,1.5)+(v-1.5)*.34))+.16;c,e=cos(YA)*3.3,sin(YA)*3.3;stick((x-c,y,z-e),(x+c,y,z+e),.34,.34,s+.9+k*.14,.4,1e6,0)
YY=soil(YX,4)+.42
own(SHIP,module('twin'),YX,YV+.8,1.,1.,YA,60.,1.,s+3.2,12.6,0xc4935a,GOLDEN,THATCH,wall=PLANK,style=13,y=YY)
own(YARD,module('deck'),YX,YV+.8,1.,1.,YA,60.,1.,s+12.6,2.6,0x7d5f3f,GOLDEN,THATCH,style=13,y=YY+1.62)
for q in(-1,1):                                                           # 船两边的架子
    for k in range(6):
        w=-7.5+k*3.;x,z=spot(YX,YV+.8,YA,q*4.3,w);x1,z1=spot(YX,YV+.8,YA,q*4.3,w+3.);g=YY-.4;t=s+3.8+k*.16
        stick((x,g-2.2,z),(x,g+2.5,z),.13,.13,t,.5,1e6,1)
        if k<5:stick((x,g+.9,z),(x1,g+.9,z1),.62,.07,t+.7,.35,1e6,4);stick((x,g+2.3,z),(x1,g+2.3,z1),.08,.08,t+.6,.35,1e6,1)
for u,w in((-4.3,-4.),(4.3,.5),(4.3,-6.),(-4.3,3.5)):x,z=spot(YX,YV+.8,YA,u,w);thing('person',5,3,x,z-shore(x),YA+(pi if u>0 else 0),s+6+R.uniform(0,2),1e6,0.,1.,R.choice(plan.COATS),R.choice(plan.LEGS),YY+.54,FOLK,.6)
for x,v,k in((-40.6,7.4,1),(-17.6,5.4,0),(-38.8,3.4,3),(-15.6,2.6,1),(-20.5,10.6,3),(-37.4,11,1)):thing('person',5,k,x,v,along(x),s+6+R.uniform(0,2),1e6,0. if k==3 else 5.,1.,R.choice(plan.COATS),R.choice(plan.LEGS),None,FOLK,.6)
bit(13,-38.6,3.4,.5,s+1.6,must=True);bit(13,-17.8,5.6,1.3,s+2.,must=True)
for u,w in((-4.3,-7.),(4.3,-1.),(-4.3,7.)):x,z=spot(YX,YV+.8,YA,u,w);lamps.append((x,YY+3.1,z,.95,s+10.4,s+18.2,R.random(),0))
for x,v in((-37.4,8.4),(-20.6,9.2)):lamps.append((x,soil(x,v)+.2,shore(x)+v,.95,s+10.2,s+17.8,R.random(),1));bit(4,x,v,0,s+9,must=True)
torch(-40.6,1.6,s+10.8);torch(-55.2,2.,s+11);torch(-21.,2.2,s+11.2)
for r,v in enumerate((66.2,)):
    x=-96
    while x<100:
        n=R.choice((5,5,7));w=SIZE[n][0];x+=w/2
        if not(-3.<x<11):fare(x,v+R.uniform(-.8,.8),s+1.2+(x+96)/196*3.4+R.uniform(0,.8),n,None,7.4)
        x+=w/2+R.uniform(1.2,4.6)
for k,x in enumerate((-90,-77,77,91)):fare(x,80.+R.uniform(-1,1),s+3+k*.4,None,None,7.4)
for x in(-68,64):chief(x,53.4,s+2.4+R.uniform(0,1),0) or fare(x,52.6,s+2.6,5)
for x,v in((-15.5,61.8),(15,61.8),(-52,62),(-90,53),(90,53)):stack(R.choice((0,0,2)),x,v,0.,s+7+R.uniform(0,3))
for x in range(-91,94,14):torch(x+R.uniform(-1.5,1.5),61.2,s+11+R.uniform(0,3))
for k in range(26):bit(R.choice((3,3,8,5,7)),R.uniform(-94,94),R.choice((55,54.4,71.6)),R.uniform(-.1,.1),s+10+R.uniform(0,4),room=2.4)
for k in range(24):palm(R.uniform(-96,96),R.choice((R.uniform(54,56),R.uniform(61.4,63),R.uniform(70.6,75))),s+13+R.uniform(0,3))
for k in range(12):broad(R.uniform(-98,98),R.choice((R.uniform(54,55.6),R.uniform(71,76))),s+13+R.uniform(0,3))
for x,v,a,k in((60,-17,-.6,2),(-70,-17,.7,0)):ship(k,x,v,a,s+12+R.uniform(0,3))
# ======== 名城：石祭坛、大会堂 ========
s=s5;Y0=soil(KX,KV-10)-.05
lane(4,74,4,78,5.,s+.8);lane(4,70,KX,70,4.,s+.8) if False else None;lane(KX,59,KX,66,6.,s+1.);lane(BX,59,BX,73,6.,s+1.)
N=12;BW,BD,DX,DZ=54.,25.6,2.0,1.0;HS=1.6
for k in range(N):                                                        # 十级石台，一级压一级
    w,d=BW-2*DX*k,BD-2*DZ*k;y=Y0+HS*k;t=s+.8+k*.92
    own(YARD,module('step'),KX,KV,w,d,0.,60.,1.,t,1.5,BASALT if k%3==1 else CORAL,OLD,RUBBLE,wall=COBBLE if k%3==1 else RUBBLE,style=13,y=y)
    for sd in(0,2,3):
        L=w if sd==0 else d;m=round(L/1.6);p=lambda u,o:(KX+u,shore(KX)+KV-d/2-o) if sd==0 else (KX+(w/2+o)*(1 if sd==2 else -1),shore(KX)+KV+u)
        for i in range(m if k%3==1 else 0):
            a0,a1=-L/2+L*i/m,-L/2+L*(i+R.uniform(.88,.98))/m;a,b=p(a0,.10+R.uniform(0,.14)),p(a1,.10+R.uniform(0,.14));[stick((a[0],y+q,a[1]),(b[0],y+q,b[1]),.80,.70+R.uniform(-.06,.06),t+.4+q*.3+.9*i/m,.35,1e6,3,R.uniform(.02,.42)) for q in(.36,1.08)]
        m=round(L/2.5)
        for i in range(m):a,b=p(-L/2+L*i/m,-.30),p(-L/2+L*(i+.97)/m,-.30);stick((a[0],y+HS-.02,a[1]),(b[0],y+HS-.02,b[1]),1.05,.24,t+1.1+.7*i/m,.3,1e6,3,R.uniform(.55,.98))
TOP=Y0+HS*N;own(YARD,module('crown'),KX,KV,1.,1.,0.,60.,1.,s+12.6,2.2,y=TOP+.02,style=13)
for i in range(N):                                                        # 正面中间一道石阶
    own(YARD,module('step'),KX,KV-BD/2+DZ*i-.75,5.4,1.7,0.,60.,1.,s+2.+i*.92,1.,CORAL,CORAL,RUBBLE,wall=RUBBLE,style=13,y=Y0+HS*(i-.5))
X0,X1,V0,V1=KX-25,KX+25,KV-33.5,KV-13                                     # 石院：矮墙、立石、雕板、铺石
low(X0,V0,X1,V0,s+3.,KX);low(X0,V0,X0,V1,s+3.6);low(X1,V0,X1,V1,s+3.6)
for i in range(9):
    if i!=4:bit(10,KX-20+i*5,KV-15.2,R.uniform(-.1,.1),s+10.+.2*i,must=True)
for i in range(8):bit(0,KX-21+i*6,KV-29.5 if i%2 else KV-31.2,0.,s+11.+.2*i,must=True)
for q in(-1,1):
    bit(9,KX+q*3.6,V0-.9,0.,s+11.,must=True);bit(6,KX+q*23.,V0+2.,0.,s+12,must=True);bit(6,KX+q*13.,V0+1.2,0.,s+12.4,must=True)
    for v in(V0+4,V0+10,V0+15.6):bit(12,KX+q*4.2,v,0.,s+11.4,must=True);lamps.append((KX+q*4.2,soil(KX,v)+1.12,shore(KX)+v,.62,s+12.6,1e6,R.random(),1))
    stack(2,KX+q*15.4,KV-20.4,0.,s+10.8,must=True);stack(1,KX+q*20.4,KV-23.2,0.,s+9.8,must=True)
for k in range(46):
    a,v=R.uniform(-3.4,3.4),V0-1+R.uniform(0,1)+k*.42;x=KX+a;stick((x-R.uniform(.5,.9),soil(x,v)+.06,shore(x)+v),(x+R.uniform(.5,.9),soil(x,v)+.06,shore(x)+v),R.uniform(.8,1.3),.18,s+6+k*.1,.3,1e6,3,R.uniform(.4,.98))
GY=dais(BX,BV-.6,55.,21.,s+.7,1,3.4);own(HOUSE,module('great'),BX,BV,48.,14.,0.,4.6,9.2,s+2.6,13.4,0x74563a,0xb0945a,THATCH,wall=PLANK,style=13,y=GY)
for q in(-18,-6,6,18):                                                    # 大会堂的施工架和灯
    x=BX+q*1.2
    for z in(-1,1):stick((x,soil(x,BV)-.5,shore(x)+BV+z*9.6),(x,soil(x,BV)+11.,shore(x)+BV+z*7.6),.15,.15,s+1.8+R.uniform(0,.8),.9,s+15.4,1)
    lamps.append((x,soil(x,BV)+4.2,shore(x)+BV-7.6,1.5,s+11.,1e6,R.random(),0))
for h in(5.,8.2,11.2):stick((BX-24,soil(BX,BV)+h,shore(BX)+BV-9.6+(h-3)*.24),(BX+24,soil(BX,BV)+h,shore(BX)+BV-9.6+(h-3)*.24),.12,.12,s+2.6+h*.12,1.4,s+15.2,1)
for q in(-26,-13,13,26):
    if abs(q)>20 or True:bit(6,BX+q,BV-14.6,0.,s+13,must=True)
for q in(-19,-9.5,-4,4,9.5,19):bit(12,BX+q,BV-13.6,0.,s+11.6,must=True);lamps.append((BX+q,soil(BX,BV-13)+1.12,shore(BX)+BV-13.6,.6,s+12.8,1e6,R.random(),1))
bit(7,BX-6.8,BV-14.4,0.,s+13,must=True);bit(7,BX+6.8,BV-14.4,0.,s+13,must=True)
for k,x in enumerate((-101,-88,-75,69,82,96)):(chief if k in(2,3) else fare)(x,94.+R.uniform(-1,1),s+1.+k*.4)
for r,v in enumerate((109.,)):
    x=-104
    while x<106:
        n=R.choice((5,7));w=SIZE[n][0];x+=w/2
        if not(-1<x<9):fare(x,v+R.uniform(-1,1),s+1.6+(x+104)/210*3+R.uniform(0,.6),n,None,7.)
        x+=w/2+R.uniform(2.,6.)
for x in(-104,-90,-77,66,80,94):torch(x,87.4,s+11.5+R.uniform(0,2))
for k in range(30):palm(R.uniform(-104,104),R.choice((R.uniform(83,89),R.uniform(101,104),R.uniform(114,118))),s+13+R.uniform(0,3))
for x,v in((KX-32,KV+3),(KX+32,KV+5),(KX-27,V1-1),(KX+27,V1),(BX+33,BV-6),(BX-33.4,BV-4),(BX-32,BV-13),(BX+31,BV+8)):trees.append((x,shore(x)+v,soil(x,v),R.uniform(8.,10.5),.09,.165,.06,R.choice((0,1,2,3)),1.3,R.random(),.5,s+13+R.uniform(0,2)))
for k in range(12):broad(R.uniform(-106,106),R.choice((R.uniform(82,88),R.uniform(114,118))),s+13+R.uniform(0,3))
for x,v,a,k in((88,-26,.9,0),(-37,-19,.95,2),(13,-13,1.5,0)):ship(k,x,v,a,s+11+R.uniform(0,3))
# ======== 工地上的人、料、篝火 ========
plan.crew({2:(6.8,8.,9.4),3:(7,8.8,35.8,38),4:(7.6,8.8,36.6,57.4,59.4),5:(7.8,8.8,37,57.6,59.4,71.6)})
for k in range(9):walker(PIER+R.uniform(-1,1),R.uniform(-13,-3),pi/2,R.uniform(8,14),8+R.uniform(0,2),1e6,1,y=deck)
for g,t,vs in((16,(0,27),(6.8,8.8)),(20,(20,1e6),(8.,9.,36.8)),(24,(40,1e6),(8.4,37,58.4)),(24,(60,1e6),(8.4,37.,58.6))):
    for k in range(g):x=R.uniform(-78,78);walker(x,R.choice(vs),R.choice((0,pi))+along(x),R.uniform(6,14),t[0]+12+R.uniform(0,5),t[1],R.choice((0,0,1,2)))
for k in range(12):walker(KX+R.uniform(-2,2),KV-R.uniform(18,30),pi/2,R.uniform(5,9),72+R.uniform(0,3),1e6,R.choice((0,1)))
for k in range(16):walker(BX+R.uniform(-22,22),BV-R.uniform(12.2,16),R.choice((0,pi)),R.uniform(5,11),73+R.uniform(0,3),1e6,0)
for k in range(12):x=R.uniform(-9,4);thing('cargo',2,R.choice((3,4,5)),x-6,R.uniform(35.2,36.4)+4,0,33+R.uniform(0,3)) if False else None
boats=[sail(2,.9,[(44.6,-17),(48,-30),(41,-44),(30,-52),(24,-47),(33,-38),(43,-27)],{0:.20,3:.16},46,.05,PIER)]
# ======== 船长自己的家（manor.py）：栈桥头 ========
from manor import *
s3,s4,s5=(START[k] for k in(3,4,5))
print('让出来的',clear(33.4,70.,11.4,33.))
HX,HV,GX_=43.4,21.4,61.
camp(HX+4.,12.);lodge('oval',HX,17.4,9.8,5.6,2.15,3.,0x7d5f3f,0xa98553,THATCH,PLANK,1,13)
import manses
estate(HX,HV+1.4,GX_+.6,33.6,69.6,31.,('whare',16.6,7.4,3.,5.2,0),('fale',8.8,8.4,9.4,1.,0),(1.35,1),(s3,s4,s5),front=12.,TV=25.4,arch=17.,lift_=2.3)
for x,v in((32.6,22.),(55.4,24.),(71.,16.),(71.2,26.)):trees.append((x,shore(x)+v,soil(x,v),r.uniform(8.,10.),.155,.205,.075,16+r.randrange(4),1.06,r.random(),.5,s4+13.))
# 门脸：点哪栋进哪间
door(TAVERN,24,17.4,7.2,13);door(TRADE,-12,45.5,9.8,34);door(HOME,HX,HV,11.4,35);door(INN,71.6,44.5,6.2,34);door(YARDS,YX,YV,9.5-soil(YX,YV),s4+13);door(LANDMARK,KX,KV,16.5,s5+12)
finish(boats,FX,FV)
