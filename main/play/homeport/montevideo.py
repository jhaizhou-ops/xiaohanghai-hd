"""大本营·孟特维的亚：牧人的茅草泥屋和牛栏，长成白墙瓦顶的西班牙港城；右边平地立双塔大教堂，左边小丘上筑棱堡石城。排法和坐标见 plan.py。"""
import plan;plan.begin(104,'montevideo',1726)
from plan import *
import plata_houses
WHITE_,CREAM_,PINK_,OCRE_=(0xe6dfce,0xddd4c0,0xeae4d6),(0xdac596,0xe0cfa4),(0xcf9c7c,0xc68d70),(0xb9744f,0xc08a4a)
LIMEW=WHITE_*2+CREAM_*3+PINK_*2+OCRE_[1:];MUD=(0xa98a62,0x9d7f5a,0xb3956c);ROOFT=(0xa3563c,0xb0634a,0x964c36,0xa86a4c,0x8c4a38);FLOOR=(0xa9775a,0xb08a6a,0x9c7258);STRAWT=(0x9c875a,0x8d7a50,0xa8925f)
def put(form,x,v,w,d,H,rise,t0,dur,look=0,n=1,wc=None,rc=None,skin=BARREL,wall=PLASTER,a=None,scaffold=True,kind=HOUSE,skirt=1.3,y=None,gap=.12,poles=None,style=5,gone=1e6):
    """盖一栋：占地、放样、脚手架一并排好。碰上别的房子就不盖"""
    a=along(x)+R.uniform(-.015,.015) if a is None else a
    if clash(x,v,w,d,a,gap):return False
    own(kind,module(form,w,n,look),x,v,w,d,a,H,rise,t0,dur,tint(wc if wc is not None else R.choice(LIMEW),R.uniform(.95,1.03)),tint(rc if rc is not None else R.choice(ROOFT),R.uniform(.88,1.1)),skin,floors=n,wall=wall,style=style,y=y,gone=gone)
    rects.append((x,v,w,d,a,t0,dur,skirt))
    if v>4:marks(x,shore(x)+v,w,d,a,t0)
    if scaffold:frame_out(x,shore(x)+v,w,d,a,homes[-1][4],poles or H+.35*rise,t0,dur)
    return True
def casa(x,v,t0,dur=7.8,n=None,look=None,w=None,d=None,**k):
    n=n or R.choice((1,1,2));look=R.choice((0,2,5,7) if n>1 else (1,3,4,0)) if look is None else look;w=w or R.uniform(8,10.5);d=d or R.uniform(7.4,8.6);t=look&1
    return put('casa',x,v,w,d,4.1 if n==1 else 7.4,d*.25 if t else .9,t0,dur,look,n,rc=None if t else R.choice(FLOOR),skin=BARREL if t else PLAIN,**k)
def patio(x,v,t0,dur=8.,n=2,look=None,**k):
    look=(R.choice((1,2,3)) if n>1 else 0) if look is None else look;t=look&1;return put('patio',x,v,14.,15.,7.3 if n==2 else 4.3,1.5 if t else .8,t0,dur,look,n,rc=None if t else R.choice(FLOOR),skin=BARREL if t else PLAIN,**k)
def look_out(x,v,t0,dur=9.,look=0,**k):return put('mirador',x,v,10.4,8.6,4.2,6.4,t0,dur,look,1,rc=FLOOR[0],skin=PLAIN,**k)
def rancho(x,v,t0,dur=8.,look=None,w=None,**k):return put('rancho',x,v,w or R.uniform(6.2,7.6),R.uniform(4.6,5.2),2.35,2.25,t0,dur,R.randrange(4) if look is None else look,1,R.choice(MUD),R.choice(STRAWT),THATCH,EARTH,**k)
bit=lambda k,x,v,a,t0,**q:yard(k,x,v,a,t0,form='pbits',**q)
lamp=lambda x,v,t0:lampost(x,v,t0,1,'pbits',2.35)
def run(k,pts,t0,step,dt=.2,gone=1e6,skip=None):
    """牛栏、矮墙：沿折线一段段立"""
    n0=0
    for (a,b),(c,d) in zip(pts,pts[1:]):
        n=max(1,round(hypot(c-a,d-b)/step))
        for j in range(n):
            p,q=(a+(c-a)*j/n,b+(d-b)*j/n),(a+(c-a)*(j+1)/n,b+(d-b)*(j+1)/n);mx,mv=(p[0]+q[0])/2,(p[1]+q[1])/2;n0+=1
            if skip and skip(mx,mv):continue
            z=shore(p[0])+p[1],shore(q[0])+q[1];own(YARD,module('pbits',4,1,k),mx,mv,hypot(q[0]-p[0],z[1]-z[0]),1.,atan2(z[1]-z[0],q[0]-p[0]),60.,1.,t0+n0*dt,1.,y=min(soil(*p),soil(*q),soil(mx,mv))+.03,gone=gone)
def grow_(x,v,t0,kinds,h,g=1.,tone=(.13,.18,.07)):trees.append((x,shore(x)+v,soil(x,v),h,*(q*g for q in tone),R.choice(kinds),R.uniform(.85,1.1),R.random(),.5,t0))
def palm(x,v,t0,h=None):grow_(x,v,t0,(16,17,18,19),h or R.uniform(6.5,8.5),R.uniform(.9,1.15),(.15,.19,.08))
# ======== 渔村：牧人的泥屋、牛栏、晾牛皮的架子 ========
s=START[2];PIER=39.;G3=START[3]+.6
lane(-84,6.2,86,6.2,4.6,s+1.);lane(PIER,1.5,PIER,7,4.4,s+8,1.);lane(33,13,47,15,13.,s+3,3.);lane(-26,15,-4,15,12.,s+2.,3.)
deck=pier(PIER,7,-25,4.2,s+.6,9.)
put('pulperia',24,14.2,13.,8.,4.2,.9,s+1.8,11.,0,1,WHITE_[2],FLOOR[0],PLAIN,a=along(24),skirt=3.)              # 酒馆
for k,(x,v,l) in enumerate(((-60,13.5,2),(-48,12.5,1),(52,13.5,0),(63,14.6,3),(-73,15.5,3),(76,17,2),(-86,14,0))):rancho(x,v,s+1.+k*.8,8.6,l,scaffold=k%2==0,gone=START[4]+1.+k*.15)      # 港城动工时拆了盖白屋
old=[r for r in rects if r[0] in(-60,-48,52,63,-73,76,-86)]
run(2,((-26,11.4),(-10,11.4),(-10,22),(-26,22),(-26,11.4)),s+4.5,2.4,.16,G3,lambda x,v:-20<x<-16.5 and v<12)   # 牛栏，集镇动工前拆走
for k in range(9):own(YARD,module('pbits',4,1,6),R.uniform(-24,-12),R.uniform(13,20.5),1.,1.,R.uniform(0,2*pi),60.,1.,s+9+R.uniform(0,2),.5,y=soil(-18,16)+.1,gone=G3-.3+R.uniform(0,.5))
for x,v,g in((-38,12.5,1),(-31.5,16,1),(-3,16.5,1),(14,21.5,1),(46,20.5,0),(82,13,2),(-54,20,1),(-67,21,1)):bit(0,x,v,along(x)+R.uniform(-.2,.2),s+7+R.uniform(0,4),room=2.,gone=(G3 if g==1 else START[4]+.6)+R.uniform(0,.5) if g else 1e6)
for x,v,q in((-55.2,10.2,4),(57.6,11.,4),(-68.5,11.,3),(47,11,3),(33.4,12,9),(-43,11.2,5),(70,11.5,9)):bit(q,x,v,along(x)+R.uniform(-.4,.4),s+8+R.uniform(0,4),room=1.6,gone=START[4]+.4+R.uniform(0,.6))
for x,v in((69.5,20.5),(56,20.5),(-79,20)):yard(0,x,v,along(x)+R.uniform(-.2,.2),s+9+R.uniform(0,3))
for x in(-64,-30,2,31,57):lamp(x,9.6,s+11+R.uniform(0,2))
FX,FV=6.,7.8;own(FLAG,module('pole'),FX,FV,1.,1.,0.,60.,1.,-5.2,4.6,y=soil(FX,FV));rects.append((FX,FV,2.4,2.4,0,-5.2,1.,.6))
for x,v in((-79,25),(-44,23.5),(72,24.5),(86,22)):grow_(x,v,s+13+R.uniform(0,2),(4,5,6,7),R.uniform(5.,6.4))
for u in(-4.6,0,4.6):lamps.append((24+u,soil(24,10)+2.6,shore(24)+8.,1.05,s+10.6,1e6,R.random(),0))                # 酒馆廊下的灯
# ======== 集镇：石码头、拱廊交易所、大广场 ========
s=START[3];quay(-78,33,-1.5,s+.4,10.5);quay(45,82,-1.5,s+2.4,8.)
lane(-92,25.,92,25.,4.6,s+1);lane(-1.,6,-1.,43,5.,s+2);lane(-4,15.5,14,15.5,14.,s+1.4,3.)
put('lonja',-16.5,15.2,17.,11.,7.9,3.4,s+2.2,12.,0,1,WHITE_[2],ROOFT[0],a=along(-16),skirt=2.4)                    # 交易所
casa(-32.2,14.6,s+1.6,10.,2,2,11.,9.,wc=CREAM_[0]);casa(-43.6,14.6,s+2.4,10.,1,1,10.4,9.,wc=WHITE_[0])
x=-92.;k=0
while x<90:
    w=R.uniform(8.4,11.);x+=w/2
    if not(-6.2<x<4.2):casa(x,32.6+R.uniform(-.25,.25),s+2.2+(k%7)*.6+R.uniform(0,.4),8.2,(nn:=(1,2,1,1,2)[k%5]),((1,4,3,0) if nn==1 else (5,0,7,2))[k%4],w=w*.985,scaffold=k%2==0)
    x+=w/2+(.1 if k%4 else R.uniform(1.4,2.6));k+=1
bit(5,8.6,17.5,0.,s+9,must=True)
for x,v in((4.,12.2),(4.,22.),(13.4,12.6),(13.6,22.)):palm(x,v,s+12.5+R.uniform(0,2)) if not clash(x,v,1.4,1.4,0) else None
for x,v,q in((1.,13.,9),(-54,8.,3),(50,8.,9),(-49,8.,9),(66,8.,3)):bit(q,x,v,along(x)+R.uniform(-.4,.4),s+10+R.uniform(0,3),room=1.5)
for x in range(-84,90,13):lamp(x+R.uniform(-1,1),27.6,s+11+R.uniform(0,3))
for x in(-46,-25.5,14,48):lamp(x,8.8,s+12)
for x in(-40,-8,20):own(YARD,module('pbits',4,1,1),x,1.2,1.,1.,0.,60.,1.,s+12,1.,y=2.92);lamps.append((x,5.3,shore(x)+.5,1.1,s+13.2,1e6,R.random(),0))
for k in range(18):
    x,v=R.uniform(-88,88),R.uniform(38.2,40.2)
    if abs(x)>7 and not clash(x,v,2.4,2.4,0):grow_(x,v,s+13+R.uniform(0,3),(4,5,6,7,8,9),R.uniform(3.6,5.4),R.uniform(.8,1.1),R.choice(((.13,.18,.07),(.10,.16,.06),(.17,.19,.08))))
# ======== 港城：带院子的大宅、连排白屋、瞭望塔、船厂 ========
s=START[4]
for r in old:rects.remove(r)
lane(-100,43.5,100,43.5,4.2,s+.8);lane(-100,63.6,100,63.6,4.2,s+1.4);lane(-1.,43,-1.,80,4.8,s+1)
look_out(-56,52.,s+1.6,look=0,wc=WHITE_[2]);look_out(16.4,51.6,s+2.4,look=3,wc=CREAM_[1]);look_out(74,72,s+3.,look=1,wc=WHITE_[1]);look_out(-84,14.8,s+2.2,look=2)
def fill(x0,x1,v,t0,wide,big=0,dur=7.6,sc=.34):
    x=x0
    while x<x1:
        p=big and R.random()<big;w=14. if p else R.uniform(8,10.6);x+=w/2
        if x+w/2<x1 and not(-4.<x+w/2 and x-w/2<2.):
            t=t0+(x+100)/200*3.+R.uniform(0,.8);(patio(x,v+3.6,t,dur+.4,R.choice((1,2,2)),scaffold=R.random()<sc) if p else casa(x,v+R.uniform(-.2,.2),t,dur,w=w*.985,scaffold=R.random()<sc))
        x+=w/2+R.choice((.1,.1,.1,1.4,3.2))
fill(-98,-50,14.8,s+2.,1);fill(46,98,14.8,s+2.2,1);fill(-98,-6,50.,s+1.2,1);fill(2.6,98,50.6,s+1.2,1,.5)
fill(-98,-70,71.,s+2.6,1);fill(-68,-6,70.6,s+2.8,1);fill(48,98,70.8,s+2.8,1,.4)
for v in(46.4,66.4):
    for x in range(-90,92,15):lamp(x+R.uniform(-1.5,1.5),v,s+11+R.uniform(0,3))
for k in range(22):
    x,v=R.uniform(-94,94),R.choice((R.uniform(57.6,61),R.uniform(77,79)))
    if not clash(x,v,2.6,2.6,0) and not(8<x<48 and v>62) and not(-72<x<-14 and v>75) and abs(x+1)>4:grow_(x,v,s+13+R.uniform(0,3),(4,5,6,7,8,9,16,17),R.uniform(4,6.2),R.uniform(.8,1.1))
for k in range(26):
    x,v=R.uniform(-94,94),R.choice((58.6,60.,41.1))
    if not clash(x,v,3,3,0) and abs(x+1)>4:R.choice((lambda *q:yard(0,*q,room=1.4),lambda *q:bit(9,*q,room=1.4),lambda *q:yard(3,*q,room=1.6),lambda *q:bit(4,*q,room=1.4)))(x,v,R.uniform(-.3,.3),s+10+R.uniform(0,4))
YX,YV=-27.5,-8.;SA=.92;y0=2.35
shipyard(s,YX,YV,SA,y0,lambda:own(HOUSE,module('tinglado',9,1,0),-53.,.9,11.6,5.6,along(-53.),4.1,1.5,s+1.6,8.,0x8a745a,ROOFT[1],BARREL,y=2.92,wall=PLANK,style=5));shiplamps(s,YX,YV,SA,y0)
for x,v,k in((-44.5,4.3,1),(-34.5,4.5,0),(-46,3.9,3),(-60.5,4.,1),(-40.5,2.2,3)):thing('person',5,k,x,v,along(x),s+7+R.uniform(0,2),1e6,0. if k==3 else 6.,1.,R.choice(COATS),R.choice(LEGS),2.95,FOLK,.6)
for x in(-45.5,-30.5,-61):own(YARD,module('pbits',4,1,1),x,3.0,1.,1.,0.,60.,1.,s+10,1.,y=2.92);lamps.append((x,5.3,shore(x)+2.3,1.2,s+11.2,1e6,R.random(),0))
# ======== 名城：右边大教堂和广场，左边小丘上的石城 ========
s=START[5];KX,KV=27.,101.;BX,BV=-43.,104.;BY=soil(BX,BV)-.2
rects+=[(KX,KV,33,50,0,s+1,2.,0.),(BX,BV,55,55,0,s+1,2.,0.),(KX,70.5,40,11.,0,s+1,2.,1.)]
lane(-112,84.,-72,84.,4.2,s+.8);lane(-1.,78,-1.,120,4.6,s+.8);lane(-1,70.5,KX,70.5,9.,s+1.);lane(KX,66,KX,80,16.,s+1.);lane(BX,66,BX,79,5.,s+1.2);lane(50,84,112,84,4.2,s+.8)
fill(-112,-72,91.,s+1.,1,0,7.,0);fill(-112,-74,108.,s+2.4,1,0,7.,0);fill(47,112,90.6,s+1.,1,.35,7.,0);fill(47,112,110.,s+2.4,1,0,7.,0);fill(-13,9,91.,s+1.4,1,0,7.,0);fill(-13,9,108.,s+2.2,1,0,7.,0)
own(TOWER,module('catedral'),KX,KV,26.,46.,0.,32.,2.,s+1.,16.,0xeadfc6,0x9c523b,BARREL,wall=PLASTER,style=22,y=soil(KX,KV-20)+.1)
for q in(-1,1):frame_out(KX+q*9.4,shore(KX)+KV-17.2,8,8,0.,homes[-1][4],27.,s+2.4,13.6)
own(TOWER,module('ciudadela'),BX,BV,48.,48.,0.,12.,8.,s+1.2,15.,0xb8a88a,ROOFT[2],BARREL,wall=RUBBLE,style=22,y=BY)
frame_out(BX,shore(BX)+BV+5,16,8,0.,BY,16.,s+4.,11.)
for i,(p,q) in enumerate(((BX-21.,BV-21.),(BX+21,BV-21))):own(YARD,module('pbits',4,1,10),p,q,1.,1.,.0,60.,1.,s+15.5+i*.3,1.,y=BY+6.4)
own(YARD,module('pbits',4,1,10),BX,BV+5.9,1.,1.,0.,60.,1.,s+16.2,1.,y=BY+16.)
for x in(KX-15,KX-7.5,KX+7.5,KX+15):palm(x,67.6,s+12.5+R.uniform(0,2),7.6);palm(x,73.6,s+12.8+R.uniform(0,2),7.6)
own(YARD,module('pbits',4,1,5),KX,70.5,1.,1.,0.,60.,1.,s+10,1.,y=soil(KX,70.5)+.05)
for x in(KX-11,KX+11,KX-3.6,KX+3.6):own(YARD,module('pbits',4,1,1),x,75.4,1.,1.,0.,60.,1.,s+11,1.,y=soil(x,75.4)+.03);lamps.append((x,soil(x,75.4)+2.35,shore(x)+74.7,1.2,s+12,1e6,R.random(),0))
run(7,((KX-17,79),(KX-17,125),(KX+17,125),(KX+17,79)),s+6.,4.6,.3)
for x,v in((BX-5,77.),(BX+5,77.)):own(YARD,module('pbits',4,1,1),x,v,1.,1.,0.,60.,1.,s+11,1.,y=soil(x,v)+.03);lamps.append((x,soil(x,v)+2.35,shore(x)+v-.7,1.2,s+12,1e6,R.random(),0))
for u,v,k in((-3.1,-20.3,0),(3.1,-20.3,1)):lamps.append((BX+u,BY+3.4,shore(BX)+BV-19.3,1.1,s+13,1e6,R.random(),0))
for x in list(range(-106,-72,14))+list(range(52,108,14)):lamp(x,86.6,s+11+R.uniform(0,3))
for k in range(30):
    x,v=R.uniform(-110,112),R.choice((R.uniform(98,101),R.uniform(115,119)))
    if not clash(x,v,3,3,0) and abs(x+1)>4:grow_(x,v,s+13+R.uniform(0,3),(4,5,6,7,8,9),R.uniform(4,6.4),R.uniform(.8,1.1))
# ======== 工地上的人、料、篝火 ========
crew({2:(5.2,6.4,7.4),3:(5.2,6.6,24.,26.),4:(5.2,6.6,25.,42.8,44.6,62.8,64.6),5:(5.4,6.6,25.4,43.4,63.4,64.8,68.)})
for k in range(9):walker(PIER+R.uniform(-1,1),R.uniform(-14,-4),pi/2,R.uniform(9,15),8+R.uniform(0,2),1e6,1,y=deck)
thing('crane',2,2,PIER,-23.6,-pi/2,10.4,y=deck);thing('crane',2,2,-68,1.2,-pi/2,32,y=2.9);thing('crane',2,2,64,1.2,-pi/2,33,y=2.9)
for g,t,vs in((14,(0,27),(5.4,6.8)),(18,(20,1e6),(5.4,6.8,24.4)),(24,(40,1e6),(5.6,24.2,43.2,63.8)),(26,(60,1e6),(6.,43.8,63.2,70.))):
    for k in range(g):x=R.uniform(-78,78) if vs[-1]!=70. else R.uniform(-60,60);v=R.choice(vs);walker(x if v<69 else R.uniform(12,40),v,R.choice((0,pi))+along(x),R.uniform(6,12),t[0]+12+R.uniform(0,5),t[1],R.choice((0,0,1,2)))
for k in range(22):
    x=R.uniform(-74,78)
    if abs(x-39)>6 and not -63<x<-20:thing('cargo' if k%4 else 'stall',2,R.randrange(6) if k%4 else R.randrange(2),x,R.uniform(1.4,2.8),along(x),32+R.uniform(0,4),1e6,1,1,'a88f68','9a5a44',y=2.95)
boats=[sail(2,1.,[(43.6,-17),(47,-30),(41,-44),(30,-52),(24,-47),(33,-38),(41,-27)],{0:.20,3:.16},46,.05,PIER),
 sail(2,1.1,[(48,-14),(58,-24),(84,-32),(120,-36),(134,-28),(102,-20),(64,-12)],{0:.26},56,.4,PIER)]
rects+=old;# ======== 船长自己的家（manor.py）：栈桥头 ========
from manor import *
s3,s4,s5=(START[k] for k in(3,4,5))
print('让出来的',clear(31.2,58.,9.4,28.))
HX,HV,GX_=39.2,19.6,51.6
camp(HX,13.);lodge('rancho',HX,15.,7.4,5.2,2.35,2.25,0xa98a62,0x9c875a,THATCH,EARTH,1,5)
import manses
estate(HX,HV+.6,GX_+.4,31.8,58.2,27.,('casona',14.,11.,7.3,3.2,0),('keep',6.2,6.2,10.6,1.6,2),(1.7,0),(s3,s4,s5))
for x,v in((30.8,20.),(48.2,21.),(59.6,13.6),(59.8,22.)):palm(x,v,s4+13.,8.)
# 门脸：点哪栋进哪间
door(TAVERN,24,14.2,6.,14);door(TRADE,-16.5,15.2,12.,35);door(HOME,HX,HV,9.8,35);door(INN,-32.2,14.6,9.,33);door(YARDS,YX,YV,9.5-soil(YX,YV),s4+13);door(LANDMARK,KX,KV,16.5,s5+12)
finish(boats,FX,FV)
