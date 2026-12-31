"""圣何塞宝船（1698，西班牙白银船队旗舰）：深桃花心木船身，两道皇家蓝、金线脚，整面船尾镀金像祭坛，三盏金灯，船头举银贝壳的海仙女。
骨架是 15 型（战列舰）：船身、炮、桅、帆照旧，往上换船舷彩画、栏杆、船尾、船头。"""
船=dict(底='line',
 去=('Caravel 02','Caravel 03','Caravel 04','Caravel Removable','Caravel Fixed','Caravel Taffrail','Caravel Aft ensign','Caravel Figure','Caravel Beakhead','Caravel Barge','Armor','Caravel Clad','Ports 1','Ports 2','Caravel Quarterdeck','Caravel 07'),
 雕=[('25',(20.35,3.15,0),5.2,14,0,1.45,0)],
 色={'Caravel Gun deck':[(20,0x3a0c0a)],'Caravel Shutter':[(20,0x3a0c0a)],'Caravel 01 •':[(.2,0x241a15),(1.1,0x3a2016),(20,0x5e3220)],'Caravel Cap':[(20,0xc89a40)]},
 灯=(-19.2,14.45,1.62),后桅横帆=1,像座=(20.9,5.05),
)
木,蓝,蓝深,红地=0x5e3220,0x1b2f63,0x142449,0x7a1f1a
金盾=((0xb01a22,金),(蓝,金))
def topside():                                                      # 上层船舷：两道蓝、金线脚、红炮窗框由底船留着
 start('Legend topsides')
 for lo,hi,c in((4.62,5.55,蓝),(5.55,6.35,木)):strip(-14.2,15.2,lo,hi,c,.10,1.1)
 for h,r in((4.62,.10),(5.55,.075),(6.35,.12)):bead(-14.2,15.2,h,r,金,.13,step=1.6,n=4)
 wale(-16.6,17.9,2.62,.42,.15,蓝,13);wale(-16.6,17.7,.66,.34,.13,蓝,13)      # 两道通长的蓝护木，从艏材一直到船尾；底船那几截断头的不要
 for h in(2.36,2.88,.87):bead(-16.6,17.8,h,.05,金,.13,step=1.6,n=3)
 F=hullface(-13.6,14.4,4.72,5.45)
 for p in F:
  panels(p,15,.10,.90,(蓝深,),深,gap=.22,o=.12,flower=金)
 G=hullface(-13.6,14.6,5.62,6.28)
 for p in G:gunrow(p,11,.5,.24,金,o=.10,l=.70,g=.10)
def rails():
 start('Legend rails')
 for p in hullface(-6.6,9.4,5.0,6.35):rail(p,20,.72,金,深,.06)
 # 后甲板、艉楼两级加高的船舷
 for x0,x1,h0,h1 in((-15.4,-6.6,6.35,7.55),(-16.2,-11.2,7.55,8.75)):
  for p in hullface(x0,x1,h0,h1):
   planked(p,8,3,木,o=.02);panels(p,int((x1-x0)/1.1),.18,.82,(蓝,),金,gap=.24,o=.05,flower=金);edge(p,1.,.10,金,.05);edge(p,.04,.06,深,.05);rail(p,int((x1-x0)*1.5),.70,金,深,.03)
   rod(p(1,0,.06),p(1,1.25,.06),.12,金,13,5,cap=True)
 for p in hullface(9.4,15.4,6.35,7.25):
  planked(p,6,2,木,o=.02);edge(p,1.,.10,金,.05);rail(p,16,.62,金,深,.03);rod(p(0,0,.03),p(0,1.3,.03),.12,金,13,5,cap=True)
 # 三层甲板：后甲板、艉楼、艏楼
 W=lambda x,h:side(x,h,1,-.08)
 deckline([(W(x,6.5)[0],W(x,6.5)[1],W(x,6.5)[2]) for x in(-15.6,-13,-10,-6.7)]);deckline([(W(x,7.9)[0],W(x,7.9)[1],W(x,7.9)[2]) for x in(-16.6,-14,-11.3)]);deckline([(W(x,6.5)[0],W(x,6.5)[1],W(x,6.5)[2]) for x in(9.5,12,14.4)])
 for x,lo,hi in((-6.7,4.75,6.5),(-11.3,6.5,7.9),(9.5,4.75,6.5)):    # 三道横墙，开门窗
  a,b=side(x,lo,1,-.06),side(x,hi,1,-.06);g=1 if x<0 else -1;p=lambda u,v,o=0.:(a[0]+g*o,a[1]+(b[1]-a[1])*v,(2*u-1)*(a[2]+(b[2]-a[2])*v))
  planked(p,4,4,木);windows(p,7,.18,.86,金,gap=.35);edge(p,1.,.09,金);edge(p,.02,.05,深)
层高=1.52;底高=3.2
def back(u,v,o=0.):
 t=2*u-1;b=1.12 if v>4 else 1.;return(-18.3-.26*v+.45*t*t-o,底高+层高*v+.24*t*t,t*(3.55+.10*min(v,2)-.16*max(0,v-2)))
def wing(s):
 def f(u,v,o=0.):
  c=back(1. if s>0 else 0.,v);e=-14.6-.10*v;return(c[0]+(e-c[0])*u,c[1]-.22*u*(1-v/5),s*(abs(c[2])+.42*sin(pi*u)*(1-.12*v)+.20*u*(1-v/5)+o))
 return f
def stern():                                                        # 祭坛式船尾：五层，麻花柱、拱龛、贝壳
 start('Legend stern altar');n=7
 for v in range(5):
  V=lambda p:(lambda u,w,o=0.:p(u,v+w,o))
  b=V(back);surf(b,14,1,黑 if v%2 else 蓝深,13)
  if v in(1,3):windows(b,n,.14,.88,金,gap=.30,o=.05,kind='圆')
  elif v==0:panels(b,n,.16,.84,(红地,蓝),金,gap=.22,o=.03,flower=金)
  else:                                                             # 圣像龛：金拱里一尊人像
   for i in range(n):
    a,q=(i+.14)/n,(i+.86)/n;window(b,a,q,.10,.92,金,glass=红地,kind='圆',o=.04,mullion=False);m=(a+q)/2;saint(b(m,.12,.16),1.05,norm(sub(b(m,.9,.16),b(m,.12,.16))))
  for i in range(n+1):twist(b(i/n,.02,.10),b(i/n,.98,.10))
  for s in(-1,1):
   w=V(wing(s));surf(w,6,1,黑 if v%2 else 蓝深,13)
   if v in(1,2,3):windows(w,4,.14,.88,金,gap=.28,o=.05)
   else:panels(w,4,.16,.84,(蓝,红地),金,gap=.22,o=.03,flower=金)
   for i in range(5):twist(w(i/4,.02,.08),w(i/4,.98,.08))
 for v in range(6):
  for p in(back,wing(1),wing(-1)):
   edge(p,v,.13,金,.10,n=12);edge(lambda u,w,o:add(p(u,w,o),(0,-.16,0)),v,.055,深,.12,n=12)
  if v in(1,3):                                                     # 两道凸出来的走廊
   for p,k in((back,24),(wing(1),12),(wing(-1),12)):
    O=.55;m=k//2
    for i in range(m):a,q=i/m,(i+1)/m;quad([p(a,v,0),p(q,v,0),p(q,v,O),p(a,v,O)],红地,13);quad([add(p(a,v,0),(0,-.10,0)),add(p(q,v,0),(0,-.10,0)),add(p(q,v,O),(0,-.10,0)),add(p(a,v,O),(0,-.10,0))],深,13)
    rail(lambda u,w,o=0.:p(u,v,O+o),k//2,.56,金,金)
    for i in range(m+1):a=p(i/m,v,.03);q=p(i/m,v,O-.04);arc([add(a,(0,-.55,0)),add(lerp(a,q,.4),(0,-.32,0)),add(q,(0,-.10,0))],.06,金,5)
 k=8
 for i in range(k):                                                 # 底托和顶盖
  a,b=i/k,(i+1)/k;quad([back(a,0),back(b,0),(-16.6,2.0,(b*2-1)*2.3),(-16.6,2.0,(a*2-1)*2.3)],木,1);quad([back(a,5),back(b,5),(-15.1,底高+层高*5,(b*2-1)*3.1),(-15.1,底高+层高*5,(a*2-1)*3.1)],木,1)
  if not far:p=back((i+.5)/k,0,.05);arc([p,add(p,(.15,-.6,0)),add(p,(1.2,-1.1,-p[2]*.2))],.11,金,7)
 for s in(-1,1):
  f=wing(s)
  for i in range(4):a,b=i/4,(i+1)/4;quad([f(a,0),f(b,0),side(-17+b*2.6,2.2,s),side(-17+a*2.6,2.2,s)],木,1)
  quad([f(1,0),f(1,5),(f(1,5)[0],f(1,5)[1],0),(f(1,0)[0],f(1,0)[1],0)],木,1)
 # 顶上一道圆弧山花，中间一枚大银贝壳，两边卷草，三盏灯
 T=底高+层高*5;P=lambda a,r:(-19.55,T+.1+1.9*r*sin(a),3.0*r*cos(a));m=16 if not far else 7
 for i in range(m):a,b=pi*i/m,pi*(i+1)/m;quad([P(a,0),P(b,0),P(b,1),P(a,1)],蓝深,13);quad([add(P(a,0),(.5,0,0)),add(P(b,0),(.5,0,0)),add(P(b,1),(.5,0,0)),add(P(a,1),(.5,0,0))],木,13);quad([P(a,1),P(b,1),add(P(b,1),(.5,0,0)),add(P(a,1),(.5,0,0))],深,13)
 path([add(P(pi*i/m,1),(-.05,0,0)) for i in range(m+1)],.15,金,13,6);path([add(P(pi*i/m,.80),(-.04,0,0)) for i in range(m+1)],.05,金,13,4)
 shell((-19.62,T+.28,0),1.30,(-1,0,0),0xdfe3e6)
 for s in(-1,1):
  arc([(-19.6,T+.2,s*3.0),(-19.62,T+.9,s*3.45),(-19.62,T+1.5,s*3.15),(-19.62,T+1.25,s*2.75),(-19.62,T+.95,s*2.95)],.12,金,8);saint((-19.5,T+.12,s*3.55),1.35,full=True)
  lantern((-19.2,T+1.75*.0+2.05,s*1.62),1.25)
 lantern((-19.35,T+2.05,0),1.6)
def twist(a,b):                                                     # 柱：金础、中间鼓起的柱身、金头
 if far:rod(a,b,.08,金,13,3);return
 d=sub(b,a);K=((0,.13),(.09,.12),(.13,.065),(.48,.088),(.87,.06),(.91,.12),(1.,.14));R=[[add(add(a,mul(d,t)),(r*cos(2*pi*(q+.5)/5),0,r*sin(2*pi*(q+.5)/5))) for q in range(5)] for t,r in K]
 for A,B in zip(R,R[1:]):
  for q in range(5):quad([A[q-1],A[q],B[q],B[q-1]],金,13)
def saint(p,k,d=(0,1,0),full=False):                                # 一尊圣像：垂褶长袍、宽肩、合十的手、头后一圈光轮。龛里的只做前半边
 q=lambda h,z=0.,o=0.:add(add(p,mul(d,h*k)),(-o*k,0,z*k))
 if far:rod(p,q(.62),.17*k,金,13,4,.12*k,cap=True);ball(q(.80),.10*k,金,5);return
 K=((0,.21,.17),(.30,.145,.13),(.48,.155,.12),(.60,.195,.115),(.665,.13,.08),(.72,.05,.05));n=8 if full else 5;A=[2*pi*i/n for i in range(n+1)] if full else [pi*i/n for i in range(n+1)]
 R=[[q(h,a*cos(t),b*sin(t)) for t in A] for h,a,b in K]
 for r,(a,b) in enumerate(zip(R,R[1:])):
  for i in range(n):quad([a[i],a[i+1],b[i+1],b[i]],tint(金,(1.,.72)[i%2] if r<2 else 1.),13)
 ball(q(.80,0,.03),.088*k,金,6,1.15)
 for i in range(8):tri([q(.81,0,-.05),q(.81+.17*sin(pi*i/4),.17*cos(pi*i/4),-.05),q(.81+.17*sin(pi*(i+1)/4),.17*cos(pi*(i+1)/4),-.05)],0xffd97a,13)
 for s in(-1,1):rod(q(.60,s*.17,.04),q(.50,s*.02,.17),.045*k,金,13,3)
def shell(c,r,n,col):                                               # 扇贝：一道道圆棱，外缘一瓣一瓣
 k=9 if not far else 6;u=(0,0,1) if abs(n[2])<.9 else (1,0,0);P=lambda t,q,o:add(c,add(add(mul(u,r*q*cos(t)),(0,r*q*sin(t),0)),mul(n,o)))
 for i in range(k):
  a,b=pi*(.03+.94*i/k),pi*(.03+.94*(i+1)/k);w=b-a;e=[(a,.90,.10),(a+w*.22,.99,.20),(a+w*.5,1.03,.25),(a+w*.78,.99,.20),(b,.90,.10)]
  for (s,q,o),(s1,q1,o1),g in zip(e,e[1:],(1.06,1.,.90,.72)):tri([P((a+b)/2,.10,.12),P(s,q,o),P(s1,q1,o1)],tint(col,g),13)
 rod(add(c,mul(n,.02)),add(c,mul(n,.24)),r*.20,金,13,8,cap=True)
def prow():                                                         # 船头：三道弧栏收到海仙女身后，锚架，斜桅
 start('Legend prow');R=[(6.1,6.4,.66),(4.9,5.3,.82),(3.7,4.2,.72)]
 for s in(-1,1):
  for h,y,z in R:
   P=[on(13.4,h,s,.10),on(15.6,h+.02,s,.12),on(17.3,h+.10,s,.10),(19.4,y+.05,s*z*1.1),(21.2,y+.62,s*z*.72)];arc(P,.12,金,10,6);arc([add(p,(0,-.17,.02*s)) for p in P],.05,深,10,4)
  for k in range(8 if not far else 3):
   t=k/(7 if not far else 2);x=13.7+t*3.5;arc([on(x,6.0,s,.10),on(x+.05,4.85,s,.16),on(x,3.7,s,.10)],.06,金,5)
 for s in(-1,1):anchor(lambda x,h,o=0.,s=s:side(12.6+x,6.2+h,s,o+.14),s,L=2.2,wood=0x4a2a18)
 beam([(16.6,2.2,0),(18.6,3.35,0),(20.3,4.55,0),(21.3,5.5,0)],[.34,.30,.26,.20],[.75,.62,.48,.30],木,1,深)
 a,b,c=(13.6,7.6,0),(23.4,10.5,0),(28.9,11.75,0);tube([a,lerp(a,b,.5),b],[.37,.33,.25],0x3a2418,0,12);tube([lerp(a,b,.72),c],[.17,.09],0x4a3020,0,8)
 for t in(.12,.34,.58,.80,.985):p,q=lerp(a,b,t-.012),lerp(a,b,t+.012);rod(p,q,.385-.10*t,金,13,10,cap=True)
def deck():                                                          # 后甲板、艉楼、艏楼是新铺的，腰部照底船
 腰=[482,479,476,474,472,470,469,468,468,468,468,469,470,472,474];o=[]
 for k in range(37):
  x=k-18;h=7.9 if -16<x<-11.3 else 6.5 if -11.3<x<-6.7 or 9.6<x<14.2 else None
  if h:y=side(x,h,1)[1];w=side(x,h,1)[2];o.append((round(y*100),round((w-.7)*100),round(y*100)+90))
  elif -7.5<x<8.5:o.append((腰[min(14,x+7)],310,560))
  else:o.append((0,0,0))
 return o
def build():topside();rails();stern();prow()
