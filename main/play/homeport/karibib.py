"""大本营·卡里比布：牛栏和席棚起头，长成彩绘的夯土圆屋围成的一座座院子，最后是罗兹维石城那样的层台王宫和大围墙。排法和坐标见 plan.py。"""
import plan;plan.begin(106,'karibib',1693,dry=1.)
from plan import *
import stone_houses
plan.COATS=COATS=('9a4a2e','c08a3c','d8c8a0','6a3a2a','b86a3a','3d3a44');plan.LEGS=LEGS=('6a4630','8a5a3a','4a3628')
CLAYS=(0xb8653a,0xa24e30,0xdcc498,0xc9853f,0x8f4230,0xe4d4ae);HAY=(0xa88a4c,0x94784a,0x86704c,0xb0934f);WALLSTONE=(0xa39178,0xb0a086)
def round_(x,v,D,t0,dur,a=0.,look=None,n=2,wc=None,rc=None,y=None,scaffold=False,gap=.1,force=False):
    """一座圆屋。门朝 a 转过去的那一面"""
    look=R.choice((0,2,4,6,0,2,4,6,1,5)) if look is None else look
    if not force and clash(x,v,D+.9,D+.9,a,gap):return False
    own(HOUSE,module('rondavel',3.9 if n==2 else 6.,1,look),x,v,D,D,a,(3.3 if n==2 else 4.5)*R.uniform(.97,1.05),D*(.56 if n==2 else .47),t0,dur,tint(wc or R.choice(CLAYS),R.uniform(.93,1.05)),tint(rc or R.choice(HAY),R.uniform(.88,1.1)),THATCH,wall=EARTH,y=y)
    rects.append((x,v,D+1.,D+1.,a,t0,dur,1.6))
    if y is None and v>4:marks(x,shore(x)+v,D,D,a,t0)
    if scaffold:frame_out(x,shore(x)+v,D,D,a,homes[-1][4],4.2,t0,dur)
    return True
bit=lambda k,x,v,a,t0,**q:yard(k,x,v,a,t0,form='bits',**q)
def torch(x,v,t0,y=None):
    y=soil(x,v)+.03 if y is None else y;own(YARD,module('bits',4,1,1),x,v,1.,1.,R.uniform(0,6),60.,1.,t0,1.,y=y);lamps.append((x,y+1.95,shore(x)+v,.62,t0+1.,1e6,R.random(),1))
def hearth(x,v,t0,y=None):lamps.append((x,(soil(x,v) if y is None else y)+.12,shore(x)+v,.55,t0,1e6,R.random(),1))
def compound(x,v,rad,k,t0,dur=8.2,first=None,wide=(5.4,7.),walls=True):
    """一户人家：几座圆屋围一圈，矮泥墙连起来，当中一个火塘"""
    if any(near(L,x,v)<L[4]/2+rad+.9 for L in lanes) or clash(x,v,2*rad+6,2*rad+6,0,0.):return False
    th=R.uniform(-.25,.25)-pi/2 if first is None else first;c=R.choice(CLAYS);A_=[];gate=0.
    for i in range(k):
        t=th+TAU_*(i+.5)/k;D=R.uniform(*wide);px,pv=x+cos(t)*rad,v+sin(t)*rad;a=atan2(-cos(t),sin(t)) if sin(t)>-.35 else R.uniform(-.3,.3)
        if round_(px,pv,D,t0+R.uniform(0,1.6)+i*.3,dur,a,None,2,c if R.random()<.6 else None,scaffold=R.random()<.4):A_.append((t,asin(min(.9,(D/2+.2)/rad))))
    rects.append((x,v,rad*1.3,rad*1.3,0,t0,2.,1.));look=R.randrange(3)
    if walls:
        for (p,dp),(q,dq) in zip(A_,A_[1:]+A_[:1]):
            q0=p+dp;q1=(q if q>p else q+TAU_)-dq;n=max(1,round((q1-q0)*rad/2.4))
            if q1-q0<.12:continue
            for j in range(n):
                b0,b1=q0+(q1-q0)*j/n,q0+(q1-q0)*(j+1)/n;m_=(b0+b1)/2
                if n>1 and abs((m_-th+pi)%TAU_-pi)<1.25/rad and (q1-q0)*rad>3:continue
                X0,V0,X1,V1=x+cos(b0)*rad,v+sin(b0)*rad,x+cos(b1)*rad,v+sin(b1)*rad;mx,mv=(X0+X1)/2,(V0+V1)/2
                own(YARD,module('court',4,1,look),mx,mv,hypot(X1-X0,V1-V0),1.,atan2(V1-V0,X1-X0),60.,1.,t0+dur*.8+R.uniform(0,1),1.,y=soil(mx,mv)+.02)
    hearth(x,v,t0+dur+1.5);bit(R.choice((0,3,5)),x+rad*.34,v+rad*.30,R.uniform(0,6),t0+dur,must=True);return True
from math import asin
TAU_=2*pi
def kraal(x,v,rad,t0,cows,gone=1e6):
    """牛栏：一圈埋进土里的树桩，牛在里头"""
    n=round(TAU_*rad/.42);rects.append((x,v,rad*1.7,rad*1.7,0,t0,2.,3.))
    for k in range(n):
        t=TAU_*k/n
        if abs((t+pi/2+pi)%TAU_-pi)<1.3/rad:continue
        X,V=x+cos(t)*rad,v+sin(t)*rad;z=shore(X)+V;y=soil(X,V);stick((X,y-.5,z),(X+R.uniform(-.12,.12),y+R.uniform(1.5,2.3),z+R.uniform(-.12,.12)),R.uniform(.16,.26),R.uniform(.16,.26),t0+3.*k/n,.35,gone,1)
    for k in range(cows):
        t=TAU_*k/cows+R.uniform(-.2,.2);q=rad*R.uniform(.25,.68);X,V=x+cos(t)*q,v+sin(t)*q;own(YARD,module('bits',4,1,8 if k%3==0 else 2),X,V,1.,1.,R.uniform(0,6.2),60.,1.,t0+5+R.uniform(0,3),.9,y=soil(X,V)+.02,gone=gone)
def acacia(x,v,t0,h=None,**k):tree(x,v,t0,h=h or R.uniform(5.,8.5),kinds=(4,5,6,7),**k)
# ======== 渔村 ========
s=START[2];PIER=39.
lane(-88,6.6,88,6.6,4.2,s+1.);lane(PIER,1.5,PIER,8,4.4,s+8,1.);lane(-8,16,14,16,12.,s+2,3.)
deck=pier(PIER,7,-25,4.2,s+.6,9.)
round_(23.5,16.5,9.6,s+1.6,10.8,0,2,3,0xb8703f,scaffold=True)              # 酒馆：带一圈檐柱的大圆屋
for k,(x,v,D,q) in enumerate(((-64,13,5.4,0),(-56.5,17.5,4.8,1),(-71,18.5,5.,2),(-49,12.4,4.6,0),(52,13.5,5.2,1),(59.5,18,4.8,2),(67,13,5.4,0),(76,17,4.8,1),(-80,13,4.8,1))):
    own(HOUSE,module('dome',4,1,q),x,v,D,D*.95,R.uniform(-.4,.4),2.7,.2,s+1.+k*.75,8.,(0xcdb98c,0xc2ad82,0xb07a4c)[q],0xa88a4c,THATCH,wall=EARTH if q==2 else THATCH);rects.append((x,v,D,D,0,s+1+k*.75,8.,1.6));marks(x,shore(x)+v,D,D,0,s+1.+k*.75);hearth(x+1.2,v-D*.5-1.6,s+10.2+R.uniform(0,1))
kraal(-33,20.5,8.2,s+2.,9)
for x,v,q in((-63,20,6),(46,20.5,6),(72,20.5,3),(12.5,13,3),(-43.5,11,0),(14.5,19,0),(33.5,13,0),(-20,11.5,5),(-75,10.4,3)):bit(q,x,v,R.uniform(-.25,.25),s+8+R.uniform(0,4),room=1.6)
for x,a in((-58,.3),(-54,.1),(-22,-.2),(-18,.15),(57,.25),(61,-.1),(66,.2),(26,-.3)):own(YARD,module('bits',4,1,7),x,1.8,1.,1.,a,60.,1.,s+4+R.uniform(0,5),1.,y=soil(x,1.8)-.05)
for x in(-67,-41,-14,16,47,70):torch(x,9.6,s+10.4+R.uniform(0,1.5))
for x,v in((-87,20),(-50,27),(31,24),(82,24),(-15,25),(63,26)):acacia(x,v,s+12+R.uniform(0,2))
FX,FV=6.,8.2;own(FLAG,module('pole'),FX,FV,1.,1.,0.,60.,1.,-5.2,4.6,y=soil(FX,FV));rects.append((FX,FV,2.4,2.4,0,-5.2,1.,.6))
# ======== 集镇 ========
s=START[3];quay(-24,33,-1.5,s+.4,10.5);quay(45,72,-1.5,s+2.4,8.)
lane(-92,29,92,29,4.4,s+1);lane(-1.5,6,-1.5,54,5.,s+2)
round_(-13.5,17.,12.4,s+1.8,12.,0,0,3,0xd2b483,scaffold=True)              # 交易所：全城最大的圆屋
for x,v,D,q in((-23.5,13.2,5.6,2),(7,19.5,5.8,4)):round_(x,v,D,s+3.4,9.,0,q)
for x in(-86,-70,-54,-38,-22,12,28,44,60,76,91):compound(x+R.uniform(-1,1),41.8+R.uniform(-1,1),R.uniform(5.4,6.2),R.choice((3,4,4)),s+1.8+R.uniform(0,2.6))
for k in range(16):x=R.uniform(-88,86);bit(R.choice((0,3,5,6)),x,R.choice((24.4,33.4)),R.uniform(-.2,.2),s+10+R.uniform(0,4),room=1.7)
for x in range(-84,88,14):torch(x+R.uniform(-1,1),32.2,s+10.6+R.uniform(0,2))
for x in(-20,-4,16,28,52,66):torch(x,.4,s+12,2.95)
for k in range(20):acacia(R.uniform(-90,88),R.choice((R.uniform(23.6,25.2),R.uniform(50,54))),s+12.5+R.uniform(0,3))
# ======== 港城 ========
s=START[4]
lane(-100,55.5,100,55.5,4.6,s+.8);lane(-100,79,100,79,4.6,s+1.4);lane(-1.5,54,-1.5,86,5.,s+1)
for r,v in enumerate((67.3,)):
    for k,x in enumerate((-94,-77.5,-61,-44.5,-28,-12,13,29.5,46,62.5,79,95)):compound(x+R.uniform(-1,1),v+R.uniform(-1.,1.),R.uniform(6.,6.6),4,s+1.+R.uniform(0,4.),7.4)
kraal(-66,89.5,8.,s+3.,8);kraal(74,89.5,8.6,s+4.,9)
for k in range(24):x=R.uniform(-94,94);bit(R.choice((0,3,5,6)),x,R.choice((51.4,59.6,75,83)),R.uniform(-.2,.2),s+10+R.uniform(0,4),room=1.7)
for v in(58.4,82.4):
    for x in range(-90,92,16):torch(x+R.uniform(-1.5,1.5),v,s+10.8+R.uniform(0,3))
for k in range(34):acacia(R.uniform(-98,98),R.choice((R.uniform(49,52.6),R.uniform(59,60),R.uniform(83,88))),s+13+R.uniform(0,3))
YX,YV=-42.,-9.;A=.86;y0=2.2;shipyard(s,YX,YV,A,y0,None,0xb07a48);shiplamps(s,YX,YV,A,y0)
for x,q in((-60,3),(-52,6),(-33,6)):bit(q,x,4.4,0,s+7,must=True)
# ======== 名城：三层石台，王住在最上头；左边大围墙 ========
s=START[5];KX,KV=25.,114.;BX,BV=-36.,106.
rects+=[(KX,KV,58,54,0,s+.6,2.,0.),(BX,BV,42,34,0,s+.6,2.,0.)]
lane(-108,95 if 0 else 84.5,-60,84.5,3.6,s+.8);lane(KX,79,KX,92,6.,s+1.);lane(BX,79,BX,94,5.,s+1.)
Y0=min(soil(KX+u,KV+w) for u in(-26,0,26) for w in(-22,0,22))-.1
for k in range(3):own(YARD,module('tier',4,1,k),KX,KV+1.6*k,(54,41,28)[k],(46,35,24)[k],0.,60.,1.,s+.8+k*2.5,4.6,R.choice(WALLSTONE),0xb08a55,EARTH,wall=RUBBLE,y=Y0+4.4*k)
for k,(u,w,D,q,n) in enumerate(((0,6.2,9.,1,3),(-7.6,3.4,5.6,4,2),(7.6,3.4,5.6,4,2),(-4.6,-4.2,4.4,6,2),(4.8,-4.2,4.4,6,2))):round_(KX+u,KV+2.8+w,D,s+8.+k*.7,8.,0 if k<3 else (pi/2.6 if u<0 else -pi/2.6)*.0,q,n,0xdac69c if k==0 else None,HAY[0],Y0+13.2,force=True)
for j,(rad,n,y,tt) in enumerate(((23.6,13,4.4,6.6),(17.1,9,8.8,7.6))):
    for i in range(n):
        t=-pi/2+TAU_*(i+.5)/n
        if j==0 and sin(t)>.75 and i%2:continue
        round_(KX+cos(t)*(rad-0.),KV+1.6*j+sin(t)*rad*.86,R.uniform(4.2,5.),s+tt+R.uniform(0,1.4),7.,atan2(cos(t),-sin(t))*.6,None,2,None,None,Y0+y,force=True)
for u in(-3,3):
    for k,(y,w) in enumerate(((0,-28.),(4.4,-21.6),(8.8,-15.),(13.2,-8.6))):torch(KX+u,KV+w+1.4*(k>0)*k,s+12+k*.3,(soil(KX+u,KV+w) if k==0 else Y0+y+.02))
Y1=min(soil(BX+u,BV+w) for u in(-18,0,18) for w in(-14,0,14))-.1
for k in range(8):own(YARD,module('enclosure',4,1,k),BX,BV,38,30,0.,60.,1.,s+1.+.8*(k if k<4 else 7-k),5.4,WALLSTONE[0],0xb08a55,EARTH,wall=RUBBLE,y=Y1)
own(YARD,module('ctower'),BX+8.5,BV+4.,5.6,5.6,0.,60.,1.,s+4.5,8.,WALLSTONE[1],0xb08a55,EARTH,wall=RUBBLE,y=Y1)
for u,w,D,q,n in((-6.5,4.2,8.2,5,3),(-1.,-6.6,5.,2,2),(7.6,-5.4,5.2,0,2),(1.6,7.4,5.,6,2)):round_(BX+u,BV+w,D,s+5.+R.uniform(0,2),8.,0,q,n,force=True)
hearth(BX,BV,s+12.);[torch(BX+u,BV-16.4,s+12) for u in(-2.4,2.4)]
for x,v in((-92,95),(-75,99),(-104,110),(-84,113),(-68,116),(63,99),(63,116),(79,102),(95,99),(80,118),(97,115),(-6,96),(-9,118)):compound(x,v,R.uniform(5.8,6.8),4,s+1.+R.uniform(0,3.),7.4)
for k in range(44):acacia(R.uniform(-110,110),R.choice((R.uniform(92,126),R.uniform(83,88))),s+13+R.uniform(0,3))
for x,v,t in((-46.5,23,START[2]+12),(-1.8+12,49.8,START[3]+12.5),(-52,51.8,START[4]+13),(54,52,START[4]+13.4),(-8,88.5,START[5]+13),(58,87.5,START[5]+13.3),(-61,88,START[5]+13)):bit(9,x,v,R.uniform(0,6),-60.,room=1.4,must=True)     # 老树，本来就在
for k in range(22):                                                       # 坡上空着的地方再补几户单屋
    x=R.uniform(-104,104);v=R.choice((24.6,33.6,51.,59.9,75.,84.));t=START[3] if v<34 else START[4] if v<84 else START[5]
    if not any(near(L,x,v)<L[4]/2+2.4 for L in lanes):round_(x,v,R.uniform(4.6,5.6),t+R.uniform(2,5),8.)
# ======== 人、料、船 ========
crew({2:(5.6,6.8,7.8),3:(5.4,6.8,27.8,30),4:(5.4,6.8,28,54.4,56.6,78,80),5:(5.6,6.8,29,55.4,78.2,80,84)})
for k in range(9):walker(PIER+R.uniform(-1,1),R.uniform(-14,-4),pi/2,R.uniform(9,15),8+R.uniform(0,2),1e6,1,y=deck)
thing('crane',2,2,PIER,-23.6,-pi/2,10.4,y=deck);thing('crane',2,2,-12,1.2,-pi/2,32,y=2.9);thing('crane',2,2,60,1.2,-pi/2,33,y=2.9)
for g,t,vs in((14,(0,27),(5.6,7.2)),(18,(20,1e6),(5.6,7.,29)),(24,(40,1e6),(5.8,29.4,55.4,79)),(26,(60,1e6),(6.2,55.8,79.4,84.6))):
    for k in range(g):x=R.uniform(-80,80);walker(x,R.choice(vs),R.choice((0,pi)),R.uniform(6,14),t[0]+12+R.uniform(0,5),t[1],R.choice((0,0,1,2)))
for k in range(20):
    x=R.uniform(-22,70)
    if not 32<x<46:thing('cargo' if k%4 else 'stall',2,R.randrange(6) if k%4 else R.randrange(2),x,R.uniform(1.2,3),0,32+R.uniform(0,4),1e6,1,1,'8f8768','5f7476',y=2.95)
boats=[sail(2,1.,[(43.6,-17),(47,-30),(41,-44),(30,-52),(24,-47),(33,-38),(41,-27)],{0:.20,3:.16},46,.05,PIER),
 sail(2,1.1,[(48,-14),(58,-24),(84,-32),(120,-36),(134,-28),(102,-20),(64,-12)],{0:.26},56,.4,PIER)]
# ======== 船长自己的家（manor.py）：栈桥头 ========
from manor import *
s3,s4,s5=(START[k] for k in(3,4,5))
print('让出来的',clear(30.4,60.,9.4,26.6))
HX,HV,GX_=39.2,19.8,53.6
camp(HX,13.);own(HOUSE,module('dome',4,1,1),HX,15.6,6.4,6.,0.,2.9,.2,2.,7.6,0xc2ad82,0xa88a4c,THATCH,wall=THATCH,gone=21.4);rects.append((HX,15.6,6.4,6.,0,2.,7.,1.4))
import manses
estate(HX,HV+.6,GX_+.8,31.,60.4,27.,('boma',13.6,13.6,3.5,6.8,0),('drum',6.,6.,13.4,1.,0),(1.5,0),(s3,s4,s5),lift_=.7)
for x,v in((30.,24.),(61.6,14.),(61.4,25.)):tree(x,v,s4+13.,h=6.4,pine=False,room=.1,kinds=(4,5,6,7))
# 门脸：点哪栋进哪间
door(TAVERN,23.5,16.5,9.6,13);door(TRADE,-13.5,17.,11.,35);door(HOME,HX,HV,11.8,35);door(INN,70.9,37.7,6.7,34);door(YARDS,YX,YV,9.5-soil(YX,YV),s4+13);door(LANDMARK,KX,KV,16.5,s5+12)
finish(boats,FX,FV)
