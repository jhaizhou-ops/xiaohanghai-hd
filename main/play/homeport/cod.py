"""大本营·鳕角：沙岸上几间灰木瓦小屋、一片矮晒鱼架，长成新英格兰的捕鲸港，最后是白尖塔会堂和木灯塔。排法和坐标见 plan.py。
从船上看：左头灯塔，正中一条大道直对着会堂的白尖塔，右头船厂和风车。"""
import plan;plan.begin(103,'cod',1620)
from plan import *
import england_houses,north_houses
GREYS=(0xb0a797,0x9d9484,0xbdb5a5,0x968a76,0xa89c86);ROOFS=(0x6b635a,0x7a7064,0x5e5850,0x857a69);WHITES=(0xe3dfd2,0xdcd7c8);PALE=(0x9fb0b6,0xb3bdb8,0xc9b98e);REDS=(0x7e3b2f,0x75402f)
CAPTAIN=WHITES*2+PALE+REDS;KX,KV=24.,80.
avenue=lambda x,v,w,k=8.:abs(x-KX*(v+123)/(KV+123))<k+w/2                  # 从船上望会堂的那条缝，两边的房子让开
def put(form,x,v,w,d,H,rise,t0,dur,look=0,n=1,wc=None,rc=None,wall=PLANK,a=None,turn=0.,scaffold=True,kind=HOUSE,skirt=1.3,y=None,gap=.15,style=14,poles=None):
    a=(along(x) if a is None else a)+R.uniform(-.03,.03)+turn
    if clash(x,v,w,d,a,gap):return False
    own(kind,module(form,w,n,look),x,v,w,d,a,H,rise,t0,dur,tint(wc if wc is not None else R.choice(GREYS),R.uniform(.93,1.06)),tint(rc if rc is not None else R.choice(ROOFS),R.uniform(.9,1.1)),PLAIN,floors=n,wall=wall,style=style,y=y)
    rects.append((x,v,w,d,a,t0,dur,skirt))
    if v>4:marks(x,shore(x)+v,w,d,a,t0)
    if scaffold:frame_out(x,shore(x)+v,w,d,a,homes[-1][4],poles or H+.35*rise,t0,dur)
    return True
def salt(x,v,t0,dur=8.,**k):return put('salt',x,v,R.uniform(8.2,9.4),R.uniform(8.8,9.8),5.1,R.uniform(3.2,3.6),t0,dur,R.randrange(4),**k)
def cape(x,v,t0,dur=7.6,**k):return put('cape',x,v,R.uniform(8.6,9.8),R.uniform(7.2,7.8),2.85,R.uniform(3.5,3.9),t0,dur,R.randrange(4),wc=R.choice(GREYS+WHITES+PALE[:1]),**k)
def garrison(x,v,t0,dur=9.,w=None,**k):w=w or R.uniform(8.4,9.6);return put('garrison',x,v,w,7.4,5.3,3.9,t0,dur,R.randrange(4),wc=R.choice((0x6b5a48,0x7a6955,0x857b6e)),**k,style=1)
def captain(x,v,t0,dur=8.8,**k):return put('captain',x,v,R.uniform(10.2,11.4),8.8,6.,R.uniform(3.3,3.7),t0,dur,R.randrange(4),wc=R.choice(CAPTAIN),**k)
bit=lambda k,x,v,a,t0,**q:yard(k,x,v,a,t0,form='ybits',**q)
old=lambda k,x,v,a,t0,**q:yard(k,x,v,a,t0,form='bits',**q)                # 倒扣的划子、鱼桶，和纳尔维克共用
def lamp(x,v,t0):
    if not avenue(x,v,0,2.5):lampost(x,v,t0,1,'bits',2.4)
def bush(x,v,t0,**k):                                                     # 矮橡树多，夹几棵北美油松
    if (avenue(x,v,0,7) and v>26) or (3<x<45 and v>46):return
    pine=R.random()<.30;tree(x,v,t0,h=R.uniform(4.4,7.) if pine else R.uniform(3.2,5.4),pine=pine,room=1.4,**k)
def run(k,x0,v0,x1,v1,t0,gap=None,span=4.):                                # 一段段篱笆、石墙；gap 是留门的地方
    n=max(1,round(hypot(x1-x0,v1-v0)/span))
    for i in range(n):
        p,q=(x0+(x1-x0)*i/n,v0+(v1-v0)*i/n),(x0+(x1-x0)*(i+1)/n,v0+(v1-v0)*(i+1)/n);mx,mv=(p[0]+q[0])/2,(p[1]+q[1])/2
        if gap and hypot(mx-gap[0],mv-gap[1])<gap[2]:continue
        a=atan2(shore(q[0])+q[1]-shore(p[0])-p[1],q[0]-p[0]);own(YARD,module('ybits',4,1,k),mx,(shore(p[0])+p[1]+shore(q[0])+q[1])/2-shore(mx),hypot(q[0]-p[0],shore(q[0])+q[1]-shore(p[0])-p[1]),1.,a,60.,1.,t0+i*.18,.9,y=min(soil(*p),soil(*q))+.03)
def row(v,x0,x1,t,dt,forms,skip=(),dur=7.6,scaf=.34,turn=.25):
    """一条街的房子，从左往右一户户排"""
    x=x0
    while x<x1:
        f=R.choice(forms);w={'salt':9.,'cape':9.4,'garrison':9.,'captain':11.}[f];side=f=='salt' and R.random()<turn;w=9.6 if side else w;x+=w/2;vv=v+R.uniform(-.8,.8)
        if not avenue(x,vv,w) and not any(a-w/2<x<b+w/2 for a,b in skip):globals()[f](x,vv,t+(x-x0)/(x1-x0)*dt+R.uniform(0,.7),dur,scaffold=R.random()<scaf,turn=(R.choice((-1,1))*pi/2 if side else 0.))
        x+=w/2+R.choice((1.2,2.2,3.4,5.5))
# ======== 渔村 ========
s=START[2];PIER=39.
lane(-84,7.4,86,7.4,4.2,s+1.);lane(PIER,1.5,PIER,8,4.4,s+8,1.);lane(-34,15.5,2,15.5,11.,s+3,4.)
deck=pier(PIER,7,-25,4.2,s+.6,9.)
put('garrison',51,15,11.8,7.8,5.4,4.1,s+1.6,11.,0,1,0x7a6955,0x5a5651,style=1)                          # 酒馆：楼上外挑的大木屋
for k,(x,v,t) in enumerate(((-49,14.5,0),(-38.6,16.5,0),(27.5,15.5,0),(73,17,0),(84,15.5,0))):cape(x,v,s+1.2+k*.9,9.,scaffold=k%2==0)
salt(63,17,s+3.,9.5,turn=pi/2,scaffold=True)                                                              # 侧面朝海，看得见拖长的后坡
for k,(x,v) in enumerate(((-28,12.4),(-20.4,12.4),(-4.6,12.8),(-28,18.),(-20.4,18.),(-12.8,18.),(-5.2,18.4))):bit(0,x,v,along(x)+R.uniform(-.05,.05),s+5+k*.5+R.uniform(0,1),room=1.6,gone=START[3]+.6+R.uniform(0,1.))
for k,(x,v) in enumerate(((69,26.5),(77,26.5),(85,26.5),(61.5,28))):bit(0,x,v,along(x)+R.uniform(-.05,.05),s+7+k*.5,room=1.4,gone=START[4]-.2 if x<80 else 1e6)
bit(1,-12.6,12.4,along(-12),s+6.,must=True,gone=START[3]+.8);bit(1,-80,11.,along(-75),s+6.,room=2.6);bit(5,14.5,6.,along(14),s+8.,must=True);bit(6,-71.4,9.2,along(-71)+.1,s+7.,room=2.6)
for k,x,v,q in((3,-55,9.8,.5),(3,58,9.6,-.4),(4,-44,9.4,0),(4,33.6,10.6,.4)):old(k,x,v,along(x)+q,s+8+R.uniform(0,3))
for k,x,v in((7,45.,9.4),(7,-33.5,9.8),(8,-44,23.5),(8,36.5,20.5)):bit(k,x,v,along(x)+R.uniform(-.3,.3),s+8+R.uniform(0,3))
for x,v in((-54.6,18.5),(22.6,21.5),(78.5,21.)):yard(0,x,v,along(x)+R.uniform(-.2,.2),s+9+R.uniform(0,3))
yard(1,42.6,17.5,0.,s+9);yard(3,-43.6,18.6,.1,s+10);yard(2,30,23,along(30),s+10)
for x in(-64,-34,-3,20,46,67):lamp(x,10.2,s+11+R.uniform(0,2))
run(2,-54.5,9.9,-43.8,9.9,s+9.,(-49,9.9,1.6),3.6)
for x,v in((-57,22),(-33,24.5),(9,24),(80,31),(58,25),(-65,20)):bush(x,v,s+13+R.uniform(0,2))
FX,FV=6.,8.4;own(FLAG,module('pole'),FX,FV,1.,1.,0.,60.,1.,-5.2,4.6,y=soil(FX,FV));rects.append((FX,FV,2.4,2.4,0,-5.2,1.,.6))
# ======== 集镇：码头上一排鱼库，镇公所兼交易所，盐盒屋排成第二条街 ========
s=START[3];wharf(-39,33.5,-6.,5.2,s+.3,11.);d2=pier(-25,-5.5,-24,4.,s+3.,7.,y=2.7);d3=pier(-6,-5.5,-20,3.6,s+4.,6.,y=2.7)
lane(-88,25.,90,25.,4.,s+1);lane(17,8,19.5,42,6.,s+2);lane(-8,16,16,16,12.,s+1.)
for k,(x,l,c) in enumerate(((-35.4,0,0),(-28.2,1,1),(-21.,2,0),(-13.8,3,2))):put('fishhouse',x,1.2,6.2,8.4,4.1,3.4,s+3.2+k*.8,9.,l,1,(0xb0a797,0x9d9484,0x7e3b2f)[c],R.choice(ROOFS),y=2.99,scaffold=k%2==0,skirt=0.)
put('townhall',-13.5,15.6,14.4,10.2,7.6,5.,s+2.2,12.,0,1,0xa59b89,0x6a6157,style=14)                      # 镇公所，楼下做买卖
salt(-30,16.4,s+2.8,9.,scaffold=True)
row(34.5,-88,90,s+2.2,3.6,('salt','salt','cape','garrison'),((60,80),),8.2,.5,.3)
for k in range(24):
    x=R.uniform(-84,84);v=R.choice((41.6,42.4,29.0));f=R.choice((lambda *q:yard(0,*q,room=1.5),lambda *q:old(4,*q,room=1.5),lambda *q:yard(1,*q,room=1.5),lambda *q:yard(2,*q,room=2.2),lambda *q:bit(8,*q,room=1.9)))
    if not avenue(x,v,2):f(x,v,along(x)+R.uniform(-.2,.2),s+10+R.uniform(0,4))
for x in range(-82,84,13):lamp(x+R.uniform(-1,1),28.,s+11+R.uniform(0,3))
for x in(-37.5,-17,3,16,30):own(YARD,module('bits',4,1,1),x,-4.8,1.,1.,0.,60.,1.,s+12,1.,y=2.95);lamps.append((x,5.32,shore(x)-5.5,1.1,s+13.2,1e6,R.random(),0))
for k in range(26):bush(R.uniform(-88,88),R.choice((R.uniform(41,45),R.uniform(20.5,22))),s+13+R.uniform(0,3))
# ======== 港城：右头船厂和风车，中间留出一片公地 ========
s=START[4]
lane(-98,45.5,98,45.5,4.,s+.8);lane(-98,65,-2,65,4.,s+1.4);lane(44,65,98,65,4.,s+1.6);lane(19.5,42,22.5,64,5.,s+1.)
YX,YV=61.,-9.;Q=-.82;y0=2.1;shipyard(s,YX,YV,Q,y0,None,0xa98a5c);shiplamps(s,YX,YV,Q,y0)
MX,MV=69.,40.;own(TOWER,module('windmill'),MX,MV,9.,9.,-.16,14.4,3.,s+1.,13.4,0xaaa08e,0x625a50,PLAIN,floors=1,wall=PLANK,style=14);frame_out(MX,shore(MX)+MV,10.4,10.4,-.1,homes[-1][4],10.,s+1.6,10.6);rects.append((MX,MV,20,16,0,s+1,2.,0.))
rects.append((KX,KV-6,36,54,0,s+1,.1,-1.))                                # 公地和会堂先占住
row(54.5,-96,98,s+1.2,3.2,('salt','captain','captain','cape','cape','garrison'),((2,46),),7.6)
row(74.5,-96,98,s+3.,3.,('salt','captain','salt','cape'),((2,46),),7.4)
for x,v in((-84,18.5),(-73,18.5)):bit(4,x,v,along(x),s+8+R.uniform(0,2),must=True)                          # 蔓越莓地
for k in range(34):
    x=R.uniform(-94,94);v=R.choice((49.2,61.6,69.6,81));f=R.choice((lambda *q:yard(0,*q,room=1.5),lambda *q:old(4,*q,room=1.5),lambda *q:yard(1,*q,room=1.5),lambda *q:yard(3,*q,room=1.5),lambda *q:yard(2,*q,room=2.2)))
    if not avenue(x,v,2):f(x,v,along(x)+R.uniform(-.2,.2),s+10+R.uniform(0,4))
for v in(48.5,68):
    for x in range(-90,92,15):lamp(x+R.uniform(-1.5,1.5),v,s+11+R.uniform(0,3))
for k in range(50):bush(R.uniform(-98,98),R.choice((R.uniform(60.4,62.5),R.uniform(80,85),R.uniform(41,43))),s+13+R.uniform(0,3))
run(3,7,49.5,41,49.5,s+7.,(20.3,49.5,3.2));run(3,7,49.5,7,66,s+7.5);run(3,41,49.5,41,66,s+7.5)           # 公地外头的石矮墙
for x,v in((11,54),(37,53),(10.5,62),(38,61.5)):h=R.uniform(6,8);trees.append((x,shore(x)+v,soil(x,v),h,.13,.18,.07,R.choice((4,5,6,7)),1.3,R.random(),.5,s+13+R.uniform(0,2)))
# ======== 名城：白会堂和木灯塔 ========
s=START[5]
own(TOWER,module('meeting'),KX,KV,17.,27.,0.,40.,3.6,s+1.,15.8,0xebe7dc,0x5d5954,PLAIN,floors=1,wall=PLANK,style=22,y=soil(KX,KV)+.1);frame_out(KX,shore(KX)+KV+5,18,22,0.,homes[-1][4]+.5,11.5,s+2.6,13.4);frame_out(KX,shore(KX)+KV-5.6,8.,7.6,0.,homes[-1][4]+.5,27.,s+4.,11.8)
LX,LV=-61.,12.;own(TOWER,module('lighthouse'),LX,LV,8.4,8.4,0.,21.7,2.6,s+1.2,14.6,0xe9e5d9,0x3a3a3a,PLAIN,floors=1,wall=PLANK,style=14);frame_out(LX,shore(LX)+LV,8.6,8.6,0.,homes[-1][4]+.8,20.,s+2.2,12.6)
lamps.append((LX+.75,soil(LX,LV)+20.6,shore(LX)+LV-1.7,3.6,s+14.6,1e6,.3,0))
lane(-98,85,-2,85,4.,s+.8);lane(48,85,98,85,4.,s+.8);lane(22.5,60,23.5,67,6.,s+1.)
row(94,-108,110,s+1.,3.,('captain','salt','cape','captain'),((4,44),),7.,0.)
row(108,-108,110,s+2.2,2.6,('salt','cape','captain'),((6,42),),7.,0.)
run(2,8,66,40,66,s+9.,(23.4,66,2.6));run(2,8,66,8,99,s+10.);run(2,40,66,40,99,s+10.);run(2,LX-7,LV-6.5,LX+7,LV-6.5,s+11,(LX,LV-6.5,1.5))
for k in range(30):
    x,v=KX+R.uniform(-15,15),KV+R.uniform(6,24)
    if abs(x-KX)<9.8:continue
    g=R.uniform(.85,1.1);trees.append((x,shore(x)+v,soil(x,v),R.uniform(4.5,8),.12*g,.17*g,.07*g,R.choice((4,5,6,7,8,9)),1.25,R.random(),.5,s+13+R.uniform(0,2.5)))
for x,v in((KX-5.4,66.6),(KX+4.6,66.6),(14,50.8),(27,50.8)):own(YARD,module('bits',4,1,1),x,v,1.,1.,0.,60.,1.,s+11,1.,y=soil(x,v)+.03);lamps.append((x,soil(x,v)+2.4,shore(x)+v-.7,1.2,s+12,1e6,R.random(),0))
for x in range(-104,104,16):lamp(x,88,s+11+R.uniform(0,3))
for k in range(56):bush(R.uniform(-108,108),R.choice((R.uniform(100,102.6),R.uniform(114,118))),s+13+R.uniform(0,3))
# ======== 工地上的人、料、篝火 ========
crew({2:(6.4,7.4,8.4),3:(7,8.2,24.2,26.),4:(7.,8.2,25,44.8,46.4,64.4,66),5:(7.,8.2,25.4,45.4,64.8,84.4,86)})
for k in range(9):walker(PIER+R.uniform(-1,1),R.uniform(-14,-4),pi/2,R.uniform(9,15),8+R.uniform(0,2),1e6,1,y=deck)
for x,q in((-25,d2),(-6,d3)):
    for k in range(3):walker(x+R.uniform(-1,1),-13,pi/2,R.uniform(7,11),32+R.uniform(0,2),1e6,1,y=q)
    for k in range(5):thing('cargo',2,R.choice((3,4,1,0)),x+R.choice((-1.1,1.1)),R.uniform(-22,-9) if x<-10 else R.uniform(-18.5,-9),pi/2,32+R.uniform(0,3),1e6,1,1,'8f8768','5f7476',y=q)
thing('crane',2,2,PIER,-23.6,-pi/2,10.4,y=deck);thing('crane',2,2,8,-4.,-pi/2,32,y=2.97)
for g,t,vs in((14,(0,27),(6.8,8.2)),(16,(20,1e6),(7.,8.,25.)),(22,(40,1e6),(7.4,25.,45.6,65.)),(24,(60,1e6),(7.6,45.4,65.2,85))):
    for k in range(g):
        x=R.uniform(-78,78);v=R.choice(vs)
        if v>60 and -4<x<48:x=-x-10
        walker(x,v,R.choice((0,pi))+along(x),R.uniform(6,14),t[0]+12+R.uniform(0,5),t[1],R.choice((0,0,1,2)))
for k in range(4):walker(KX+R.uniform(-3,2),58+k*1.6,pi/2+.05,R.uniform(6,10),76+R.uniform(0,2),1e6,0)
for x,v,k in((-6.2,-1.6,0),(2.4,.4,1),(24,-.8,0)):thing('stall',2,k,x,v,along(x),32+R.uniform(0,3),1e6,1,1,'8f8768','5f7476',y=2.97)
for k in range(17):
    x=R.uniform(-8,32)
    if min(abs(x-q) for q in(-6.2,2.4,24,8,17))>2.8:thing('cargo',2,R.randrange(6),x,R.uniform(-4.4,3.6),along(x),32+R.uniform(0,4),1e6,1,1,'8f8768','5f7476',y=2.97)
for k in range(7):x=R.uniform(-4,29);walker(x,R.uniform(-3.4,3.),along(x)+R.choice((0,pi)),R.uniform(5,9),32+R.uniform(0,3),1e6,R.choice((1,2,0)),y=2.97)
boats=[sail(2,1.,[(35.4,-17),(31,-28),(24,-36),(12,-38),(4,-31),(14,-25),(28,-15)],{0:.20,3:.16},48,.05,PIER),
 sail(2,1.1,[(-21,-17),(-14,-28),(-22,-36),(-38,-38),(-46,-30),(-36,-20),(-29,-27)],{0:.26},56,.4,PIER)]
# ======== 船长自己的家（manor.py）：栈桥头 ========
from manor import *
s3,s4,s5=(START[k] for k in(3,4,5))
print('让出来的',clear(22.6,44.6,9.4,24.))
HX,HV,GX_=31.,19.2,40.8;C_=(0xe3dfd2,0x4f4b46,PLAIN,PLANK)
camp(HX,13.);lodge('cape',HX,15.6,8.6,7.2,2.85,3.5,0xb0a797,0x7a7064,PLAIN,PLANK,0,14)
import manses
estate(HX,HV+.4,GX_,23.2,44.4,23.6,('gabled_house',12.6,8.8,6.2,3.7,1),('keep',6.2,6.2,10.6,2.7,0),(1.4,1),(s3,s4,s5),TV=21.4,arch=13.8)
for x,v in((22.2,18.),(45.6,24.4)):trees.append((x,shore(x)+v,soil(x,v),r.uniform(4.4,5.6),.13,.18,.07,4+r.randrange(4),1.2,r.random(),.5,s4+13.))
# 门脸：点哪栋进哪间
door(TAVERN,51,15,10.2,14);door(TRADE,-13.5,15.6,13.4,35);door(HOME,HX,HV,11.4,35);door(INN,49.1,34.2,9.,35);door(YARDS,YX,YV,9.5-soil(YX,YV),s4+13);door(LANDMARK,KX,KV,16.5,s5+12)
finish(boats,FX,FV)
