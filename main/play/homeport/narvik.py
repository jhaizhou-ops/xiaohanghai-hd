"""大本营·纳尔维克：渔民小屋和晒鳕鱼的架子，长成一排红的、赭黄的码头仓屋，最后立起木板教堂和石堡。排法和坐标见 plan.py。"""
import plan;plan.begin(112,'narvik',1701)
from plan import *
import north_houses
RED_,OCHRE,CHALK,TAR,GREEN_,BLUE_=(0x8e3627,0x9b4230),(0xc08a3c,0xb67e36),(0xd8cfb8,0xcfc6b0),(0x5b4332,0x6a4e38),(0x5d7052,0x66785a),(0x5c7485,0x687e8c)
PAINT=RED_*3+OCHRE*2+CHALK*2+TAR+GREEN_+BLUE_;LOG=(0x7a5b3d,0x6b4f36,0x866646,0x5f4631);SOD=14;TURF=(0x5f6b38,0x6b7040,0x566236,0x757347);CLAY=(0x9b4a35,0xa95a41,0x7f4233,0x8c5140,0x5b4a44)
def put(form,x,v,w,d,H,rise,t0,dur,look=0,n=1,wc=None,rc=None,skin=PANTILE,wall=PLANK,a=None,scaffold=True,kind=HOUSE,skirt=1.3,y=None,gap=.15,poles=None):
    """盖一栋：占地、放样、脚手架一并排好。碰上别的房子就不盖"""
    a=along(x)+R.uniform(-.03,.03) if a is None else a
    if clash(x,v,w,d,a,gap):return False
    own(kind,module(form,w,n,look),x,v,w,d,a,H,rise,t0,dur,tint(wc if wc is not None else R.choice(PAINT),R.uniform(.92,1.06)),tint(rc if rc is not None else R.choice(CLAY),R.uniform(.86,1.12)),skin,floors=n,wall=wall,style=1,y=y)
    rects.append((x,v,w,d,a,t0,dur,skirt))
    if v>4:marks(x,shore(x)+v,w,d,a,t0)
    if scaffold:frame_out(x,shore(x)+v,w,d,a,homes[-1][4],poles or H+.35*rise,t0,dur)
    return True
def hut(x,v,t0,dur=8.4,n=1,look=None,w=None,d=None,**k):
    w=w or R.uniform(6.6,8.6);d=d or R.uniform(6.,7.);return put('stue',x,v,w,d,2.95 if n==1 else 5.3,d*.36,t0,dur,R.randrange(8) if look is None else look,n,R.choice(LOG),R.choice(TURF),SOD,PLANK,**k)
def board(x,v,t0,dur=7.6,n=None,look=None,w=None,**k):
    w=w or R.uniform(7.2,9.8);d=R.uniform(7.2,8.4);n=n or R.choice((1,2,2));return put('panel',x,v,w,d,3.3 if n==1 else 5.7,d*.47,t0,dur,R.randrange(4) if look is None else look,n,**k)
def store(x,v,t0,dur=10.,look=None,w=None,d=None,n=3,wc=None,**k):
    w=w or R.uniform(6.2,7.4);d=d or R.uniform(10.4,12.);return put('brygge',x,v,w,d,2.62*n+.3,w*.62,t0,dur,R.randrange(8) if look is None else look,n,wc,**k)
bit=lambda k,x,v,a,t0,**q:yard(k,x,v,a,t0,form='bits',**q)
lamp=lambda x,v,t0:lampost(x,v,t0,1,'bits',2.4)
def spruce(x,v,t0,**k):tree(x,v,t0,h=R.uniform(4.5,9.),pine=True,**k)
# ======== 渔村 ========
s=START[2];PIER=39.
lane(-84,7.4,86,7.4,4.2,s+1.);lane(PIER,1.5,PIER,8,4.4,s+8,1.);lane(33,14,47,16,12.,s+3,3.)
deck=pier(PIER,7,-25,4.2,s+.6,9.)
hut(24,14.5,s+1.8,11.,2,1,11.,8.2)                                        # 酒馆：两层的大木屋
for k,(x,l) in enumerate(((-83,0),(-73,1),(52,2),(62.5,3),(73,0),(83.5,1))):put('rorbu',x,1.6,7.6,6.,2.9,2.4,s+.9+k*.8,8.6,l,1,RED_[k%2],R.choice(TURF) if l&1 else 0x77706a,SOD if l&1 else SLATE,PLANK,y=2.95,scaffold=k%2==0,skirt=.4)
for k,(x,v) in enumerate(((-66,15.5),(-54,17),(56,16.5),(68,17.5),(-78,17))):hut(x,v,s+1.6+k*.8,scaffold=k%2==1)
for x,v,g in((-38,13.5,1),(-30,17.4,1),(-20,13.4,1),(-10,17,1),(-29,12.6,1),(80,17,0),(-88,18,0),(42,20,0)):bit(0,x,v,along(x)+R.uniform(-.12,.12),s+7+R.uniform(0,4),room=2.2,gone=START[3]+1.2+R.uniform(0,.8) if g else 1e6)     # 码头仓屋动工前拆走
for x,v,q in((-57,10.8,3),(-48,11,4),(47,12,3),(33,18.5,4),(13,12.,5),(64,11.4,4),(-61,10.4,5)):bit(q,x,v,along(x)+R.uniform(-.3,.3),s+8+R.uniform(0,4))
for x,v in((-59,20),(49.5,20.5),(16,20.),(-46,21)):yard(0,x,v,along(x)+R.uniform(-.2,.2),s+9+R.uniform(0,3))
for x in(-66,-34,-6,14,57):lamp(x,10.2,s+11+R.uniform(0,2))
FX,FV=6.,8.4;own(FLAG,module('pole'),FX,FV,1.,1.,0.,60.,1.,-5.2,4.6,y=soil(FX,FV));rects.append((FX,FV,2.4,2.4,0,-5.2,1.,.6))
# ======== 集镇：木码头伸出去，码头仓屋一栋挨一栋 ========
s=START[3];wharf(-43,33.5,-3.6,5.4,s+.3,11.)
lane(-88,27.5,90,27.5,4.,s+1);lane(-1.5,8,-1.5,46,4.4,s+2);lane(-8,17,12,17,15.,s+1)
del rects[-0:0]
x=-43.
for k,(w,l,c) in enumerate(((6.6,0,RED_[0]),(6.2,1,CHALK[0]),(7.2,2,OCHRE[0]),(6.4,4,RED_[1]),(6.8,3,TAR[1]),(6.3,5,CHALK[1]))):
    store(x+w/2,14.6,s+1.8+k*.75,11.,l,w-.12,11.6,3,c,a=along(x+w/2),gap=-.3,scaffold=k%2==0);x+=w+.25
store(12.6,13.2,s+3.,11.5,6,9.,11.6,3,OCHRE[0],a=along(12.6))             # 交易所
for k,x in enumerate((-82,-72,-62,-52,-42,-32,-22,-12,8,18,28,38,48,58,68,78)):
    (board if k%3 else hut)(x+R.uniform(-.8,.8),35.5+R.uniform(-.7,.7),s+2.4+k*.34,8.2,scaffold=k%2==0)
for x,v in((-58,22.6),(36,23),(63,23.4),(-73,23)):put('stabbur',x,v,5.4,6.2,4.9,2.1,s+3+R.uniform(0,3),8.,R.randrange(2),1,R.choice(LOG),R.choice(TURF),SOD)
for k in range(20):x=R.uniform(-84,82);R.choice((lambda *q:yard(0,*q,room=1.5),lambda *q:bit(4,*q,room=1.5),lambda *q:yard(1,*q,room=1.5),lambda *q:yard(6,*q,room=1.5)))(x,R.choice((43.5,44.,23.)),along(x)+R.uniform(-.2,.2),s+10+R.uniform(0,4))
for x in range(-78,82,13):lamp(x+R.uniform(-1,1),30.4,s+11+R.uniform(0,3))
for x in(-40,-24,-9,20):own(YARD,module('bits',4,1,1),x,-2.6,1.,1.,0.,60.,1.,s+12,1.,y=2.95);lamps.append((x,5.32,shore(x)-3.3,1.1,s+13.2,1e6,R.random(),0))
for k in range(30):spruce(R.uniform(-88,86),R.choice((R.uniform(41,46),R.uniform(21,24))),s+13+R.uniform(0,3))
# ======== 港城 ========
s=START[4]
lane(-98,48,98,48,4.,s+.8);lane(-98,68,98,68,4.,s+1.4);lane(-1.5,46,-1.5,80,4.4,s+1)
for r,v in enumerate((56.6,76.4)):
    x=-94
    while x<96:
        w=R.uniform(7.2,10.);x+=w/2
        if not(-7.<x<4):(board if R.random()<.74 else hut)(x,v+R.uniform(-.9,.9),s+1.2+r*2.+(x+94)/190*3.2+R.uniform(0,.8),7.4,w=w*.96,scaffold=R.random()<.34)
        x+=w/2+R.choice((.4,.8,1.6,3.8))
for k in range(34):x=R.uniform(-94,94);R.choice((lambda *q:yard(0,*q,room=1.5),lambda *q:bit(4,*q,room=1.5),lambda *q:yard(1,*q,room=1.5),lambda *q:yard(3,*q,room=1.5)))(x,R.choice((63.,64.,50.9,83)),along(x)+R.uniform(-.2,.2),s+10+R.uniform(0,4))
for v in(51.2,71):
    for x in range(-90,92,15):lamp(x+R.uniform(-1.5,1.5),v,s+11+R.uniform(0,3))
for k in range(56):spruce(R.uniform(-98,98),R.choice((R.uniform(61.6,65),R.uniform(82,87))),s+13+R.uniform(0,3))
# 船厂：在码头左头，两座大船屋挨着
YX,YV=-55.,-9.;A=.86;y0=2.2
shipyard(s,YX,YV,A,y0,None,0xa67c4e);shiplamps(s,YX,YV,A,y0)
# ======== 名城 ========
s=START[5];KX,KV=30.,101.;BX,BV=-42.,101.
rects+=[(KX,KV,36,42,0,s+1,2.,0.),(BX,BV,40,24,0,s+1,2.,0.)]
lane(-108,87.5,108,87.5,4.,s+.8);lane(-1.5,80,-1.5,118,4.4,s+.8);lane(KX,86,KX,92,4.6,s+1.2);lane(BX,86,BX,96,4.6,s+1.2)
for r,v in enumerate((95.6,110.)):
    x=-108
    while x<110:
        w=R.uniform(7.6,10.4);x+=w/2
        if not(-7.<x<4):(board if R.random()<.7 else hut)(x,v+R.uniform(-1,1),s+.8+r*1.4+(x+108)/216*2.8+R.uniform(0,.7),7.,w=w*.96,scaffold=False)
        x+=w/2+R.choice((.4,1.4,3.4))
own(PAGODA,module('stave'),KX,KV,17.,24.,0.,32.,5.4,s+1.,15.8,0x9a6a3c,0x54483f,SLATE,floors=1,wall=PLANK,style=1);frame_out(KX,shore(KX)+KV,23,29,0.,homes[-1][4]+1.,25.,s+2.6,13.8)
own(TOWER,module('borg'),BX,BV,30.,11.,0.,24.,3.,s+1.2,15.4,0xb3a994,0x4d6b5f,SLATE,floors=1,wall=RUBBLE,style=1);frame_out(BX,shore(BX)+BV,32,13,0.,homes[-1][4],15.,s+1.6,14.6)
def ring(x0,x1,v0,v1,t):                                                  # 教堂院子外一圈斜木条篱
    pts=[(x0,v0),(x1,v0),(x1,v1),(x0,v1),(x0,v0)]
    for (a,b),(c,d) in zip(pts,pts[1:]):
        n=max(1,round(hypot(c-a,d-b)/4.))
        for k in range(n):
            p,q=(a+(c-a)*k/n,b+(d-b)*k/n),(a+(c-a)*(k+1)/n,b+(d-b)*(k+1)/n)
            if b==d==v0 and abs((p[0]+q[0])/2-(x0+x1)/2)<2.6:continue
            z=shore(p[0])+p[1],shore(q[0])+q[1];mx,mz=(p[0]+q[0])/2,(z[0]+z[1])/2;own(YARD,module('bits',4,1,2),mx,mz-shore(mx),hypot(q[0]-p[0],z[1]-z[0]),1.,atan2(z[1]-z[0],q[0]-p[0]),60.,1.,t+k*.25,1.,y=min(ground.soil(p[0],z[0]),ground.soil(q[0],z[1]))+.03)
ring(KX-18,KX+18,KV-20,KV+21,s+6.)
for k in range(40):
    x,v=KX+R.uniform(-17,17),KV+R.uniform(-17,20)
    if abs(x-KX)<12.5 and -16<v-KV<18 or abs(x-KX)<3.5:continue
    h=R.uniform(5,10);g=R.uniform(.8,1.1);trees.append((x,shore(x)+v,soil(x,v),h,.060*g,.105*g,.070*g,R.choice((12,13,14,15)),R.uniform(.9,1.2),R.random(),.5,s+13+R.uniform(0,2.5)))
for x in(KX-3.4,KX+3.4,BX-4,BX+6):lamp(x,89.8,s+12)
for x,v in((KX-6.8,KV-17),(KX+6.8,KV-17)):own(YARD,module('bits',4,1,1),x,v,1.,1.,0.,60.,1.,s+11,1.,y=soil(x,v)+.03);lamps.append((x,soil(x,v)+2.4,shore(x)+v-.7,1.2,s+12,1e6,R.random(),0))
for x in range(-104,104,16):lamp(x,90.2,s+11+R.uniform(0,3))
for k in range(60):spruce(R.uniform(-108,108),R.choice((R.uniform(101,104),R.uniform(115,119))),s+13+R.uniform(0,3))
# ======== 工地上的人、料、篝火 ========
crew({2:(6.4,7.4,8.4),3:(7,8.4,26.4,28.4),4:(7.,8.4,27.2,47.2,49,67.2,69),5:(7.,8.4,27.8,47.8,67.8,86.8,88.4)})
for k in range(9):walker(PIER+R.uniform(-1,1),R.uniform(-14,-4),pi/2,R.uniform(9,15),8+R.uniform(0,2),1e6,1,y=deck)
thing('crane',2,2,PIER,-23.6,-pi/2,10.4,y=deck);thing('crane',2,2,-20,-1.6,-pi/2,32,y=2.97);thing('crane',2,2,26,-1.6,-pi/2,33,y=2.97)
for g,t,vs in((14,(0,27),(6.8,8.2)),(18,(20,1e6),(7.,8.,27.4)),(24,(40,1e6),(7.4,27.4,47.8,67.8)),(26,(60,1e6),(7.6,48.2,67.6,87.4))):
    for k in range(g):x=R.uniform(-78,78);walker(x,R.choice(vs),R.choice((0,pi))+along(x),R.uniform(6,14),t[0]+12+R.uniform(0,5),t[1],R.choice((0,0,1,2)))
for k in range(26):x=R.uniform(-43,31);thing('cargo' if k%5 else 'stall',2,R.randrange(6) if k%5 else R.randrange(2),x,R.uniform(-1.8,4.4),along(x),32+R.uniform(0,4),1e6,1,1,'8f8768','5f7476',y=2.97)
for k in range(8):x=R.uniform(-40,28);walker(x,R.uniform(-2.4,3.4),along(x)+R.choice((0,pi)),R.uniform(6,12),32+R.uniform(0,3),1e6,R.choice((1,2,0)),y=2.97)
boats=[sail(2,1.,[(43.6,-17),(47,-30),(41,-44),(30,-52),(24,-47),(33,-38),(41,-27)],{0:.20,3:.16},46,.05,PIER),
 sail(2,1.1,[(48,-14),(58,-24),(84,-32),(120,-36),(134,-28),(102,-20),(64,-12)],{0:.26},56,.4,PIER)]
# ======== 船长自己的家（manor.py）：栈桥头 ========
from manor import *
s3,s4,s5=(START[k] for k in(3,4,5))
print('让出来的',clear(31.,58.6,9.4,26.6))
HX,HV,GX_=39.2,20.6,52.4;C_=(0xd8cfb8,0x4c4a47,SLATE,PLANK);G_=(0x6b4f36,0x6b7040,SOD,PLANK)
camp(HX,13.);lodge('stue',HX,16.4,7.6,6.4,2.95,2.3,0x7a5b3d,0x5f6b38,SOD,PLANK,1,1)
import manses
estate(HX,HV+.6,GX_,32.,58.2,27.,('gabled_house',14.4,9.2,5.9,5.4,0),('keep',6.4,6.4,10.6,4.4,1),(1.45,0),(s3,s4,s5))
for x,v in((31.,20.),(47.6,22.6),(59.4,13.),(59.6,24.)):trees.append((x,shore(x)+v,soil(x,v),r.uniform(6.,8.4),.07,.115,.066,12+r.randrange(4),1.1,r.random(),.5,s4+13.))
# 门脸：点哪栋进哪间
door(TAVERN,24,14.5,9.,14);door(TRADE,12.6,13.2,14.4,35);door(HOME,HX,HV,11.4,35);door(INN,58.4,35.2,8.,36);door(YARDS,YX,YV,9.5-soil(YX,YV),s4+13);door(LANDMARK,KX,KV,16.5,s5+12)
finish(boats,FX,FV)
