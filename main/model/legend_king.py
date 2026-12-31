"""海上君王号，照设计图“君王乙”用代码造：15 型的船身、两层炮原样，往上加第三层炮、五层金廊船尾、压顶的王冠、狮头钉、船头跃狮。
由 legend.py 执行，工具函数（quad、box、rod、curve、side、start……）来自 caravel.py。坐标是船身单位，x 朝船头。"""
# —— 第三层炮甲板 ——
船底=4.72;顶=7.18;前,后=12.7,-13.7
def topside():
 start('Legend upper gun deck')
 n=5
 for i in range(n):
  a=船底+(顶-船底)*i/n;strip(后,前,a+.018,船底+(顶-船底)*(i+1)/n-.018,(黑,0x211d1a)[i%2],.17)
  if i:strip(后,前,a-.018,a+.018,0x0b0a09,.155)
 for s in(-1,1):                                                    # 两头收进船身
  for x in(后,前):quad([on(x,船底,s,.17),on(x,顶,s,.17),on(x,顶,s,-.25),on(x,船底,s,-.25)],黑,13)
 strip(后,前,顶,顶+.02,黑,.02)
 bead(后,前,船底+.02,.115,金,.17);bead(后,前,船底+.19,.045,深,.21)
 bead(后,前,顶,.12,金,.17);bead(后,前,顶-.17,.04,深,.21)
 X=[-12.45+1.93*i for i in range(13)]
 for i,x in enumerate(X):
  for s in(-1,1):
   h=5.92;plate(x,h,.52,.47,s,金,.185);plate(x,h,.44,.39,s,深,.197);plate(x,h,.39,.34,s,红,.209);plate(x,h,.30,.26,s,0x120c0b,.216)
   nrm=norm(sub(on(x,h,s,1.),on(x,h,s,0.)));c=on(x,h-.02,s,.12)
   rod(c,add(c,mul(nrm,.95)),.150,铁,2,10,.112,cap=True)
   for t,r in((.30,.168),(.62,.146),(.90,.142)):rod(add(c,mul(nrm,t)),add(c,mul(nrm,t+.07)),r,铁,2,10,cap=True)
   e=add(c,mul(nrm,.955));rod(e,add(e,mul(nrm,.01)),.068,0x050505,13,8,cap=True)
   # 掀起的炮门：里红外黑，金边，中间一枚狮头
   a,b=on(x-.42,h+.42,s,.22),on(x+.42,h+.42,s,.22);o=add(mul(nrm,.62),(0,.42,0));q=[a,b,add(b,o),add(a,o)];g=mul(norm(cross(sub(b,a),o)),.05*(1 if s>0 else -1))
   quad(q,红,13);quad([add(v,g) for v in q],黑,13)
   for u,v in zip(q,q[1:]+q[:1]):rod(u,v,.032,金,13,4)
   if i<12:
    z=x+.965;boss(on(z,h-.02,s,.18),norm(sub(on(z,h,s,1.),on(z,h,s,0.))),.27)
    if not far:
     scroll(z,h+.60,s,.42);scroll(z,h-.62,s,.42,-1)
 # 狮头钉：两层原有炮窗之间的金线上，隔一格一枚
 for i in range(14):
  x=-12.6+1.93*i
  if x<12.4 and not(far and i%2):
   for s in(-1,1):boss(on(x,.62,s,.12),norm(sub(on(x,.62,s,1.),on(x,.62,s,0.))),.30)
 bead(-15.2,13.5,.62,.07,金,.09)
 # 栏杆：方柱、横档、金瓶
 start('Legend rails')
 bead(后,前,顶+.78,.075,金,.10);bead(后,前,顶+.42,.032,深,.10)
 k=54 if not far else 18
 for i in range(k+1):
  x=后+(前-后)*i/k
  for s in(-1,1):
   a=on(x,顶+.05,s,.10);b=on(x,顶+.76,s,.10)
   if i%6==0:rod(a,b,.10,黑,13,4);urn(on(x,顶+.80,s,.10),.95)
   else:rod(a,lerp(a,b,.5),.035,金,13,4,.066);rod(lerp(a,b,.5),b,.066,金,13,4,.035)
# —— 船尾：五层金廊 ——
层=5;高=1.46;底=3.95
def back(u,v,o=0.):
 t=2*u-1;return(-18.75-.20*v+.62*t*t-o,底+高*v+.30*t*t,t*(3.72-.10*v))
def flank(s):
 def f(u,v,o=0.):
  c=back(1. if s>0 else 0.,v);e=-13.55-.42*max(0,v-2.2);return(c[0]+(e-c[0])*u,c[1]-.30*u*(1-v/层),s*(abs(c[2])+.40*sin(pi*u)*(1-.12*v)+.26*u*(1-v/层)+o))
 return f
def face(u,v,o=0.):                                                  # 朝船头的一面，左右两舷的前沿之间
 a,b=flank(1)(1.,v),flank(-1)(1.,v);return(a[0]+o,a[1],a[2]+(b[2]-a[2])*u)
def bay(p,a,b,v):                                                    # 一扇窗：黑底、金框、窗、棂、拱、两边人像柱
 at=lambda f,g,d:p(a+(b-a)*f,v+g,d)
 def pane(f,g,h,k,d,c):quad([at(f,g,d),at(h,g,d),at(h,k,d),at(f,k,d)],c,13)
 pane(0,0,1,1,0,黑);pane(.13,.13,.87,.80,.035,金);pane(.18,.17,.82,.77,.052,乌);pane(.21,.195,.79,.745,.066,窗)
 rod(at(0,0,.05),at(0,1,.05),.075,金,13,6,.055)
 if far:return
 for g in(.33,.47,.61):pane(.21,g-.011,.79,g+.011,.078,金)
 for f,w in((.355,.018),(.50,.030),(.645,.018)):pane(f-w,.195,f+w,.745,.084,金)
 path([at(.5-.40*cos(pi*i/7),.80+.115*sin(pi*i/7),.075) for i in range(8)],.036,金,13,4);q=at(.5,.925,.06);ball(q,.055,金,4)
 for f,g,h,r,k in((.0,.06,.14,.105,.105),(.0,.14,.46,.075,.10),(.0,.46,.64,.10,.07),(.0,.64,.70,.045,.045),(.0,.84,.92,.10,.12)):rod(at(f,g,.13),at(f,h,.13),r,金,13,6,k)
 ball(at(0,.76,.13),.085,金,6,1.2)                                   # 柱子雕成人像：头
def moulding(p,n,v,o,big=1.):
 k=n if not far else max(3,n//2);P=lambda d,e:[add(p(i/k,v,d),(0,e,0)) for i in range(k+1)]
 path(P(.05+o,0),.125*big,黑,13,4);path(P(.15+o,.03),.062*big,金,13,5)
 if not far:path(P(.13+o,-.085),.032,深,13,3)
def balcony(p,n,v,o):
 k=n*(2 if far else 6);
 for i in range(k):
  q=p(i/k,v,o-.04);m=add(q,(0,.27,0));t=add(q,(0,.53,0));rod(q,m,.030,金,13,4,.058);rod(m,t,.058,金,13,4,.030)
 for i in range(n):
  a,b=i/n,(i+1)/n;quad([p(a,v,0),p(b,v,0),p(b,v,o),p(a,v,o)],黑,13);quad([add(p(a,v,0),(0,-.10,0)),add(p(b,v,0),(0,-.10,0)),add(p(b,v,o),(0,-.05,0)),add(p(a,v,o),(0,-.05,0))],深,13)
 for e,r in((.0,.075),(.55,.060)):path([add(p(i/n,v,o-.03),(0,e,0)) for i in range(n+1)],r,金,13,5)
 for i in range(n+1):
  a=p(i/n,v,.02);b=p(i/n,v,o-.06);arc([add(a,(0,-.62,0)),add(lerp(a,b,.35),(0,-.36,0)),add(b,(0,-.08,0))],.07,金,6)
def stern():
 start('Legend stern galleries')
 for v in range(层):
  n=9 if v<3 else 7
  for i in range(n):bay(back,i/n,(i+1)/n,v)
  rod(back(1,v,.05),back(1,v+1,.05),.075,金,13,6)
  for s in(-1,1):
   f=flank(s);m=5 if v<2 else 4
   for i in range(m):bay(f,i/m,(i+1)/m,v)
   rod(f(1,v,.05),f(1,v+1,.05),.10,金,13,6)
 for v in range(层+1):
  moulding(back,9,v,.0,1.15 if v in(0,层) else 1.)
  for s in(-1,1):moulding(flank(s),5,v,.0,1.15 if v in(0,层) else 1.)
 for v,o in((1,.62),(3,.55)):
  balcony(back,9,v,o)
  for s in(-1,1):balcony(flank(s),5,v,o*.8)
 k=12
 for i in range(k):                                                 # 底托、顶板、朝前的一面
  a,b=i/k,(i+1)/k;quad([back(a,0),back(b,0),(-16.9,2.75,(b*2-1)*2.5),(-16.9,2.75,(a*2-1)*2.5)],黑,13);quad([back(a,层),back(b,层),(-13.55-.42*(层-2.2),底+高*层,(b*2-1)*3.2),(-13.55-.42*(层-2.2),底+高*层,(a*2-1)*3.2)],乌,13)
 for s in(-1,1):
  f=flank(s)
  for i in range(5):
   a,b=i/5,(i+1)/5;quad([f(a,0),f(b,0),side(-16.95+b*3.3,2.6,s),side(-16.95+a*3.3,2.6,s)],黑,13)
   p=f(a+.1,0,.05);q=side(-16.8+a*3.3,2.3,s,.05);arc([p,add(lerp(p,q,.4),(0,-.25,s*.08)),q],.085,金,8)
 for i in range(9):
  p=back((i+.5)/9,0,.04);arc([p,add(p,(.10,-.62,0)),add(p,(1.0,-1.25,-p[2]*.18))],.10,金,8)
  if i<8 and not far:boss(add(back((i+1)/9,0,.10),(0,-.05,0)),(-1,0,0),.20)
 for v in range(层):                                                # 朝前的一面：露在甲板上头的几层也开窗，下头平木板
  if v<1:quad([face(0,v),face(1,v),face(1,v+1),face(0,v+1)],黑,13);continue
  for i in range(5):bay(face,i/5,(i+1)/5,v)
  rod(face(1,v,.05),face(1,v+1,.05),.075,金,13,6);moulding(face,5,v,.0)
 moulding(face,5,层,.0,1.15)
 for s in(-1,1):                                                    # 三盏冠灯中的两盏在角上
  lamp(add(back((s+1)/2,层,.1),(.1,.1,0)),1.)
 for x,z in((-13.62-.42*(层-2.2),2.9),(-13.62-.42*(层-2.2),-2.9)):urn((x,底+高*层,z),1.6)
def lamp(p,k):
 rod(p,add(p,(0,.55*k,0)),.07*k,金,13,8,.05*k);c=add(p,(0,.55*k,0));N=6
 ring=lambda h,r:[add(c,(r*k*cos(2*pi*i/N),h*k,r*k*sin(2*pi*i/N))) for i in range(N)]
 a,b,d=ring(.05,.22),ring(.72,.34),ring(.95,.12)
 for i in range(N):
  quad([a[i-1],a[i],b[i],b[i-1]],窗,13);quad([b[i-1],b[i],d[i],d[i-1]],金,13);rod(a[i],b[i],.028*k,金,13,5);rod(b[i-1],b[i],.04*k,金,13,5);rod(a[i-1],a[i],.04*k,金,13,5)
  e=b[i];rod(e,add(e,(0,.20*k,0)),.045*k,金,13,5,.012*k)
 rod(add(c,(0,-.02,0)),add(c,(0,.06*k,0)),.24*k,金,13,N,cap=True);ball(add(c,(0,1.05*k,0)),.09*k,金,6)
def crown():
 start('Legend crown')
 C=(-17.05,底+高*层+.06,0);A,B=2.05,3.05;Q=lambda a,r,h:(C[0]+A*r*cos(a),C[1]+h,C[2]+B*r*sin(a));N=16 if far else 48
 for i in range(N):                                                 # 冠箍：下沿、箍身、上沿
  a,b=2*pi*i/N,2*pi*(i+1)/N
  for r,q,h,k,c in((1.02,1.02,.10,.72,金),(1.,.86,.72,.72,深),(.9,.0,.06,.06,黑)):quad([Q(a,r,h),Q(b,r,h),Q(b,q,k),Q(a,q,k)],c,13)
  for h,r,w in((.07,1.05,.10),(.24,1.045,.035),(.58,1.045,.035),(.75,1.05,.085)):rod(Q(a,r,h),Q(b,r,h),w,金 if w>.05 else 深,13,6)
 for i in range(16):                                                # 宝石：红、蓝、绿轮换，方托圆托相间
  a=2*pi*i/16;p=Q(a,1.02,.41);n=norm((cos(a)/A,0,sin(a)/B));c=(0xb01a22,0x1d3f8a,0x1b6b45,0x1d3f8a)[i%4];r=.19 if i%2==0 else .13
  rod(p,add(p,mul(n,.05)),r+.05,金,13,8 if i%2 else 4,cap=True);rod(add(p,mul(n,.05)),add(p,mul(n,.13)),r,c,13,8 if i%2 else 4,r*.6,cap=True)
 for i in range(8):                                                 # 百合花饰八朵，中间夹珠
  a=2*pi*i/8;u=norm((-A*sin(a),0,B*cos(a)));n=norm((cos(a)/A,0,sin(a)/B));p=Q(a,1.02,.78);g=lambda x,y,z=0.:add(add(p,mul(u,x)),add((0,y,0),mul(n,z)))
  rod(g(0,0),g(0,.16),.20,金,13,8,.12,cap=True);rod(g(0,.16),g(0,.55),.10,金,13,8,.23,cap=True);rod(g(0,.55),g(0,1.12),.23,金,13,8,.02,cap=True)
  for s in() if far else(-1,1):arc([g(s*.06,.18),g(s*.26,.55,.04),g(s*.50,.74,.05),g(s*.62,.52,.05),g(s*.48,.40,.05)],.075,金,8);
  rod(g(-.24,.30,.02),g(.24,.30,.02),.075,金,13,6,cap=True)
  if far:continue
  b=a+pi/8;p=Q(b,1.02,.80);rod(p,add(p,(0,.26,0)),.05,金,13,6,.04);ball(add(p,(0,.36,0)),.13,0xe9e2cf,8)
 G=3.05
 for i in range(8):                                                 # 八道拱，外鼓再收到顶心，脊上一串珠
  a=2*pi*i/8+pi/8*0;o=[(1.0,.95),(1.10,1.55),(1.06,2.25),(.78,2.85),(.40,3.02),(.10,2.86)];P=[Q(a,r,h) for r,h in o]
  arc(P,.15,金,7,6);arc([add(q,(0,.0,0)) for q in P],.17,深,3,4) if far else None
  if not far:
   for j in range(1,17):
    t=j/17*(len(P)-1);k=min(len(P)-2,int(t));q=lerp(P[k],P[k+1],t-k);n=norm((q[0]-C[0],max(.2,q[1]-C[1]-1.7),q[2]-C[2]));ball(add(q,mul(n,.17)),.066,0xe9e2cf,4)
 M_=10 if far else 24;K=4 if far else 9                             # 红绒帽
 dome=lambda a,t:Q(a,.93*cos(t*pi/2)**.62*(1+.018*sin(8*a)),.70+1.95*sin(t*pi/2))
 for i in range(M_):
  for j in range(K):
   a,b=2*pi*i/M_,2*pi*(i+1)/M_;quad([dome(a,j/K),dome(b,j/K),dome(b,(j+1)/K),dome(a,(j+1)/K)],0x7d1220,13)
 q=(C[0],C[1]+2.86,0);rod(add(q,(0,-.14,0)),add(q,(0,.12,0)),.30,金,13,10,.22,cap=True);ball(add(q,(0,.50,0)),.42,金,14)
 path([add(q,(.43*cos(2*pi*i/20),.50,.43*sin(2*pi*i/20))) for i in range(21)],.05,深,13,5);path([add(q,(0,.50+.43*sin(pi*i/12),-.43*cos(pi*i/12))) for i in range(13)],.05,深,13,5)
 r=add(q,(0,.92,0));rod(r,add(r,(0,.80,0)),.075,金,13,6,cap=True);rod(add(r,(0,.46,-.30)),add(r,(0,.46,.30)),.075,金,13,6,cap=True)
 for d in((0,.84,0),(0,.46,.34),(0,.46,-.34)):ball(add(r,d),.11,金,7)
def prow():
 start('Legend prow')                                               # 船头：三道金栏从锚架收到狮子肩后，肋板一根根连着
 R=[(5.9,6.55,.62),(4.75,5.55,.80),(3.6,4.55,.74)]
 for s in(-1,1):
  L=[]
  for h,y,z in R:
   P=[on(12.9,h,s,.14),on(15.2,h+.05,s,.16),on(17.2,h+.18,s,.16),(19.3,y+.10,s*z*1.25),(20.9,y+.75,s*z)];L.append(P);arc(P,.115,金,12,8);arc([add(p,(0,-.17,.02*s)) for p in P],.045,深,12,5)
  for k in range(9 if not far else 4):                              # 肋板
   t=k/(8 if not far else 3);x=13.2+t*4.;a,b=on(x,5.9,s,.13),on(x,3.6,s,.13);arc([a,on(x+.05,4.75,s,.20),b],.06,金,6)
   if not far and k<8:boss(on(x+.25,5.32,s,.10),norm(sub(on(x,5.,s,1.),on(x,5.,s,0.))),.20)
def sprit():                                                       # 斜桅：下粗上细两节，五道金箍
 start('Legend bowsprit')
 a,b,c=(13.9,7.55,0),(23.7,10.35,0),(29.4,11.42,0);rod(a,b,.36,0x241c17,0,12 if not far else 6,.25,cap=True);rod(lerp(a,b,.72),c,.17,0x3a2a1d,0,8 if not far else 5,.09,cap=True)
 for t in(.10,.30,.50,.72,.985):p,q=lerp(a,b,t-.012),lerp(a,b,t+.012);rod(p,q,.385-.11*t,金,13,12 if not far else 6,cap=True)
 ball(c,.17,金,8)
def build():sprit();topside();stern();crown();prow()
