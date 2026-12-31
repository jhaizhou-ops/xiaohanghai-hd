"""古拉布炮船（1670 年代，马拉塔海军）：又低又尖的长船头从船身里收出去，后头一道厚木横墙，两门重炮穿墙朝正前方；船尾圆而翘，绕一圈雕花木廊；柚木，橙黄和暗红两道彩带，橙红高三角帆。
骨架是 25 型（桑布克）：船身、炮、双桅三角帆照旧；船头那一段在底船外头另罩一层船壳，船尾、舷墙全换。"""
船=dict(底='sambuk',舵='Caravel 04',
 去=('Caravel 02','Caravel 03','Caravel 04','Caravel Flank','Caravel Quarter','Caravel Stem','Armor','Caravel Clad','Ports 2'),
 色={'Caravel 01 •':[(.05,0x2a1610),(20,0x8a5730)],'Caravel Shutter':0x8c2a1e,'Caravel Cargo':0x9a5a2a,'Caravel Course':dict(底=0xe07a2c),'Caravel Upper':dict(底=0xe07a2c)},
 灯=(-18.95,10.36,1.30),
 像座=(27.5,6.72),
)
柚,柚亮,柚深,橙,橙深,暗红,红深,米=0x8a5730,0xb27a42,0x4c2c1a,0xe08a26,0xb8611c,0x861f1a,0x5a1512,0xf0dfb4
def smooth(T):                                                       # 过各点的顺滑曲线（单调三次），给船形的尺寸表用
 X=[a for a,_ in T];V=[b for _,b in T];n=len(X);d=[(V[i+1]-V[i])/(X[i+1]-X[i]) for i in range(n-1)];m=[d[0]]+[0. if d[i-1]*d[i]<=0 else 2*d[i-1]*d[i]/(d[i-1]+d[i]) for i in range(1,n-1)]+[d[-1]]
 def f(x):
  x=min(X[-1],max(X[0],x));k=0
  while k<n-2 and x>X[k+1]:k+=1
  h=X[k+1]-X[k];t=(x-X[k])/h;return V[k]*(1+2*t)*(1-t)**2+m[k]*h*t*(1-t)**2+V[k+1]*t*t*(3-2*t)+m[k+1]*h*t*t*(t-1)
 return f
def hullz(x,y):                                                      # 底船在 (x,y) 处半宽多少
 if x>17.7:return 0.
 s,h=x,y
 for _ in range(14):p=side(s,h,1,0);s+=x-p[0];h+=y-p[1]
 return max(0.,side(s,h,1,0)[2])
def Q(p,L,H):return lambda a,b,o=0.:p(a/L,b/H,o)
def ribbon(q,P,w,c,o):
 for (a,b),(d,e) in zip(P,P[1:]):
  l=sqrt((d-a)**2+(e-b)**2) or 1;x,y=-(e-b)/l*w/2,(d-a)/l*w/2;quad([q(a+x,b+y,o),q(a-x,b-y,o),q(d-x,e-y,o),q(d+x,e+y,o)],c,13)
def rect(q,a,b,c,d,col,o,mat=13):quad([q(a,c,o),q(b,c,o),q(b,d,o),q(a,d,o)],col,mat)
def leaf(q,a,b,t,l,c,o,w=.30):
 x,y=cos(t),sin(t);quad([q(a,b,o),q(a+l*.5*x-l*w*y,b+l*.5*y+l*w*x,o),q(a+l*x,b+l*y,o),q(a+l*.5*x+l*w*y,b+l*.5*y-l*w*x,o)],c,13)
def lotus(q,a,b,r,c,eye,o,n=8):
 for k in range(n):leaf(q,a,b,2*pi*k/n+pi/2,r,c if k%2 else tint(c,.84),o+.007*(k%2),.24)
 k=r*.24;o+=.008;quad([q(a-k,b,o+.008),q(a,b-k,o+.008),q(a+k,b,o+.008),q(a,b+k,o+.008)],eye,13)
def vines(q,L,H,o,c,n=None,eye=None):                                 # 缠枝莲
 if far:return
 n=n or max(2,round(L/(H*1.3)));w=L/n;m=H/2;A=H*.25;ribbon(q,[(w*i/7,m+A*sin(pi*i/7)) for i in range(n*7+1)],H*.06,c,o)
 for i in range(n):
  s=1 if i%2==0 else -1;x=w*(i+.5);y=m-s*A*.40;r=H*.24;lotus(q,x,y,r,c,eye or 米,o+.006)
  for t in(.8,2.34):leaf(q,x+cos(t)*r,y+s*sin(t)*r,s*t,H*.24,c,o+.003)
  leaf(q,w*(i+.04),m+s*A*.1,s*1.9,H*.26,c,o+.003)
# —— 船头：在底船外头另罩一层，从舷侧顺着收成一根长尖 ——
顶高=smooth([(9.2,3.44),(11,3.62),(13.4,4.02),(16,4.48),(19,5.02),(22,5.60),(25,6.20),(27.7,6.78)])
顶宽=smooth([(9.2,3.16),(11,2.96),(13.4,2.56),(16,1.98),(19,1.34),(22,.84),(25,.46),(27.7,.20)])
底高=smooth([(9.2,2.86),(11,2.30),(13,1.25),(14.6,.55),(15.5,.62),(16.4,1.45),(17.5,2.55),(19,3.55),(21.5,4.65),(24.5,5.55),(27.7,6.38)])
_宽={}
def 根宽(x):
 k=round(x,3)
 if k not in _宽:_宽[k]=max(hullz(x,底高(x)),.10)+.03
 return _宽[k]
头尾,头尖=9.2,27.7
def prowface(s):
 def p(u,v,o=0.):
  x=头尾+(头尖-头尾)*u;a,b,z,w=底高(x),顶高(x),根宽(x),顶宽(x);return x,a+(b-a)*v,s*(z+(w-z)*max(0.,v)**.62+o)
 return p
U=lambda x:(x-头尾)/(头尖-头尾)
def prow():
 start('Legend prow shell');n=36 if not far else 12;K=8 if not far else 3
 for s in(-1,1):
  p=prowface(s);S=shades(柚)
  for j in range(K):
   a,b=j/K,(j+1)/K;lap=.018*(j%2) if not far else 0.
   surf(p,n,1,lambda i,_:S[(j*3+i//4)%4],1,lap,0,1,a,b)
   if not far and j:surf(p,n//2,1,柚深,1,.034,0,1,a-.010,a+.010)
  surf(p,n,1,橙,13,.05,0,1,.80,.99);surf(p,n,1,暗红,13,.05,U(13.0),.86,.40,.74)
  path([p(i/n,0,.03) for i in range(n+1)],.10,柚深,0,5);path([p(i/n,.045,.07) for i in range(n+1)],.03,金,13,3)
  for v,r in((.79,.045),(1.0,.075)):path([p(i/n,v,.05) for i in range(n+1)],r,金,13,4)
  for v in(.40,.74):path([p(U(13.0)+(.86-U(13.0))*i/n,v,.055) for i in range(n+1)],.035,金,13,4)
  if not far:
   def band(u0,u1,v0,v1,o):                                          # 船头越来越细，花纹跟着一起收小
    L=[u0]
    while L[-1]<u1:x=L[-1];h=(顶高(头尾+(头尖-头尾)*x)-底高(头尾+(头尖-头尾)*x))*(v1-v0);L.append(x+max(.012,h*1.15/(头尖-头尾)))
    return L,lambda a,b,q=0.:p(a,v0+(v1-v0)*b,o+q)
   L,q=band(U(13.2),.74,.42,.72,.062)
   for i,(a,b) in enumerate(zip(L,L[1:])):                            # 暗红底上的金莲
    if b>.76:break
    s_=1 if i%2 else -1;m=(a+b)/2;w=b-a;C=[(a+w*t/7,.5+.30*s_*sin(pi*t/7)) for t in range(8)]
    for (x,y),(X_,Y_) in zip(C,C[1:]):quad([q(x,y-.05),q(X_,Y_-.05),q(X_,Y_+.05),q(x,y+.05)],金,13)
    for k in range(8):
     t=2*pi*k/8;r=.40;f=lambda t,r:q(m+w*r*.86*cos(t),.5-.12*s_+r*sin(t),.008);tri([f(0,0),f(t-.30,r*.6),f(t,r)],金 if k%2 else 橙,13);tri([f(0,0),f(t,r),f(t+.30,r*.6)],金 if k%2 else 橙,13)
    quad([q(m-w*.09,.5-.12*s_,.016),q(m,.38-.12*s_,.016),q(m+w*.09,.5-.12*s_,.016),q(m,.62-.12*s_,.016)],米,13)
   L,q=band(0.,1.,.81,.98,.062)
   for i,(a,b) in enumerate(zip(L,L[1:])):                            # 橙黄带上一排暗红三角
    if b>1:break
    m=(a+b)/2;tri([q(a,.10),q(b,.10),q(m,.90)],暗红,13);tri([q(m-(b-a)*.16,.22,.01),q(m+(b-a)*.16,.22,.01),q(m,.62,.01)],金,13)
 D=[13.7+(27.5-13.7)*i/(16 if not far else 7) for i in range((16 if not far else 7)+1)]      # 船头甲板，两边矮栏
 deckline([(x,顶高(x)-.03,顶宽(x)) for x in D],柚亮,4)
 for s in(-1,1):
  path([(x,顶高(x)+.30,s*(顶宽(x)+.02)) for x in D[:-2]],.055,暗红,13,4)
  for i,x in enumerate(D[:-2]):
   if not far or i%2==0:rod((x,顶高(x)-.05,s*(顶宽(x)+.0)),(x,顶高(x)+.36,s*(顶宽(x)+.02)),.06,柚深,0,4,cap=True)
 # 艏材：沿着船头的脊一直通到尖上，尖上一截是实心木头，托座咬在这儿
 beam([(x,底高(x)-.02,0) for x in(14.8,15.6,16.4,17.5,19,21.5,24.5,26.4)]+[(27.75,6.55,0)],[.11,.12,.13,.14,.15,.16,.17,.18,.20],[.12,.14,.16,.17,.17,.17,.18,.22,.26],柚深,0,柚深)
 for x in(21.6,23.6,25.4,26.8):                                       # 几道金箍，越往尖越密
  w,a,b=顶宽(x)+.09,底高(x)-.20,顶高(x)+.05
  for P in([(x,b,-w),(x,b,w)],[(x,b,-w),(x,(a+b)/2,-w*.86),(x,a,0),(x,(a+b)/2,w*.86),(x,b,w)]):path(P,.06,金,13,4)
 for s in(-1,1):                                                      # 船头根部两舷的锚，横在锚架上
  A=(13.0,顶高(13.)+.55,s*2.85);beam([(12.9,顶高(13.)+.35,s*2.3),(13.0,顶高(13.)+.60,s*3.35)],.13,.13,柚深);c=(13.0,顶高(13.)+.45,s*3.2);e=(13.35,1.75,s*3.02);rod(c,e,.085,铁,2,6);rod((13.0,3.95,s*2.55),(13.05,3.95,s*3.75),.09,柚深,0,5,cap=True)
  for t in(-1,1):arc([e,(13.35+t*.45,1.95,s*3.05),(13.35+t*.80,2.45,s*3.08)],.075,铁,6,5);tri([(13.35+t*.98,2.28,s*3.08),(13.35+t*.52,2.42,s*3.08),(13.35+t*.86,2.88,s*3.08)],铁,2)
# —— 横墙和两门重炮 ——
墙,炮高,炮距=13.40,5.45,1.02
def wall():
 start('Legend bulkhead');w=2.72;lo=3.35;hi=lambda z:6.75-.42*(abs(z)/w)**2;h=.46
 cols=[-w,-炮距-h,-炮距+h,炮距-h,炮距+h,w]
 for g,x in((1,墙+.28),(-1,墙-.28)):
  for i,(a,b) in enumerate(zip(cols,cols[1:])):
   k=max(1,round((b-a)/.46)) if not far else 1
   for j in range(k):
    z0,z1=a+(b-a)*j/k,a+(b-a)*(j+1)/k;c=tint(柚,(1,.88,1.07,.94)[(i*2+j)%4]);t=.03*((i+j)%2) if not far else 0.;P=lambda y0,y1,Y0=None,Y1=None:quad([(x+g*t,y0,z0),(x+g*t,y0,z1),(x+g*t,Y1 or y1,z1),(x+g*t,Y0 or y1,z0)],c,1)
    if i in(1,3):P(lo,炮高-h);P(炮高+h,0,hi(z0),hi(z1))
    else:P(lo,0,hi(z0),hi(z1))
 for s in(-1,1):                                                      # 炮口：四边框、里壁
  z=s*炮距;C=[(炮高-h,z-h),(炮高-h,z+h),(炮高+h,z+h),(炮高+h,z-h)]
  for (y0,z0),(y1,z1) in zip(C,C[1:]+C[:1]):
   quad([(墙+.28,y0,z0),(墙+.28,y1,z1),(墙-.28,y1,z1),(墙-.28,y0,z0)],柚深,0)
   for x in(墙+.33,墙-.33):rod((x,y0,z0),(x,y1,z1),.085,暗红,13,4,cap=True)
   rod((墙+.40,y0*1.0+(.13 if y0>炮高 else -.13),z0+(.13 if z0>z else -.13)),(墙+.40,y1+(.13 if y1>炮高 else -.13),z1+(.13 if z1>z else -.13)),.03,金,13,4)
  quad([(墙-.28,lo,s*w),(墙+.28,lo,s*w),(墙+.28,hi(w),s*w),(墙-.28,hi(w),s*w)],柚,1)
 N=12 if not far else 6;Z_=[-w-.12+(2*w+.24)*i/N for i in range(N+1)]
 beam([(墙,hi(min(w,abs(z)))+.08,z) for z in Z_],.44,.13,暗红,13);path([(墙+.45,hi(min(w,abs(z)))+.08,z) for z in Z_],.05,金,13,4)
 for y in(4.55,6.18):                                                  # 铁箍，一排金钉
  for a,b in((-w,-炮距-h-.12),(-炮距+h+.12,炮距-h-.12),(炮距+h+.12,w)) :
   quad([(墙+.335,y-.09,a),(墙+.335,y-.09,b),(墙+.335,y+.09,b),(墙+.335,y+.09,a)],铁,2)
   if not far:
    k=max(2,round((b-a)/.34))
    for j in range(k):z=a+(b-a)*(j+.5)/k;rod((墙+.32,y,z),(墙+.41,y,z),.055,金,13,6,.03,cap=True)
 if not far:                                                          # 正中一轮金太阳
  c=(墙+.36,炮高,0.);q=lambda r,t,o=0.:(c[0]+o,c[1]+r*sin(t),c[2]+r*cos(t))
  for k in range(16):
   t=2*pi*k/16;d=pi/16;r=.50 if k%2==0 else .40;tri([q(.24,t-d),q(.24,t+d),q(r,t,.03)],金 if k%2==0 else 橙,13);tri([q(0,0,.07),q(.25,t-d,.03),q(.25,t+d,.03)],金,13)
 for s in(-1,1):                                                      # 墙后的斜撑
  for z in(s*.28,s*2.2):beam([(墙-.2,5.9,z),(墙-1.5,3.62,z)],.09,.11,柚深)
炮身=[(-1.62,.02),(-1.60,.13),(-1.46,.16),(-1.38,.10),(-1.30,.20),(-1.22,.40),(-.95,.415),(-.93,.45),(-.80,.45),(-.78,.40),(.35,.365),(.37,.41),(.52,.41),(.54,.345),(1.6,.31),(1.62,.35),(1.74,.35),(1.76,.30),(3.45,.255),(3.47,.29),(3.57,.29),(3.60,.25),(3.86,.26),(4.02,.35),(4.12,.37),(4.20,.33),(4.21,.17)]
def guns():
 start('Legend bow guns');铜,铜亮=0x9a6b34,0xc99548;n=16 if not far else 7
 T=炮身 if not far else [炮身[k] for k in(0,4,5,9,13,17,21,24,25,26)]
 for s in(-1,1):
  z=s*炮距;P=lambda i,k:(墙+T[i][0],炮高+T[i][0]*.035+T[i][1]*cos(2*pi*k/n),z+T[i][1]*sin(2*pi*k/n))
  for i in range(len(T)-1):
   箍=T[i][1]==T[i+1][1] or T[i+1][0]-T[i][0]<.04;c=铜亮 if 箍 else 铜
   for k in range(n):quad([P(i,k),P(i,k+1),P(i+1,k+1),P(i+1,k)],c,2)
  m=len(T)-1;o=(墙+4.10,炮高+.14,z);[tri([o,P(m,k),P(m,k+1)],0x0c0a09,2) for k in range(n)]
  y=炮高-.02;rod((墙+.02,y,z-.62),(墙+.02,y,z+.62),.12,铜,2,8,cap=True)      # 炮耳
  for e in(-1,1):                                                     # 炮架两块阶梯墙板，四个实心木轮
   Zc=z+e*.46;pts=[(墙-1.75,4.12),(墙+.55,4.12),(墙+.55,5.02),(墙+.30,5.40),(墙-.25,5.40),(墙-.42,5.05),(墙-.95,5.05),(墙-1.05,4.75),(墙-1.55,4.75),(墙-1.75,4.45)]
   for d in(-.08,.08):
    for j in range(1,len(pts)-1):tri([(pts[0][0],pts[0][1],Zc+d),(pts[j][0],pts[j][1],Zc+d),(pts[j+1][0],pts[j+1][1],Zc+d)],暗红,13)
   for a,b in zip(pts,pts[1:]+pts[:1]):quad([(a[0],a[1],Zc-.08),(b[0],b[1],Zc-.08),(b[0],b[1],Zc+.08),(a[0],a[1],Zc+.08)],红深,13)
   for x in(墙-1.35,墙-.55):rod((x,4.0,Zc-.0),(x,4.0,Zc+e*.20),.30,柚深,0,10,cap=True);rod((x,4.0,Zc+e*.18),(x,4.0,Zc+e*.25),.08,铁,2,6,cap=True)
  for x in(墙-1.35,墙-.55):rod((x,4.0,z-.5),(x,4.0,z+.5),.08,柚深,0,5)
def forefoot():                                                      # 水下：底船前后脚太瘦，贴一层把它养圆
 start('Legend forefoot');n=12 if not far else 5;K=6 if not far else 3;bell=lambda t:max(0.,sin(pi*min(1.,max(0.,t))))**1.4
 for a,b,amp in((8.2,15.,.72),(-16.2,-11.2,.26))[:1 if far else 2]:
  def p(i,j,s):                                                       # 前后两头跟着艏柱、艉柱的斜线走
   y=-2.3+2.54*j/K;A_,E_=(a,12.75+1.17*(y+2)) if a>0 else (-14.95-.36*(y+2),b);t=i/n;x=A_+(E_-A_)*t;return x,y,s*(max(.05,hullz(x,y))+.025+amp*bell(t**(1.25 if a>0 else .8))*bell((j/K)**.85))
  for s in(-1,1):
   for i in range(n):
    for j in range(K):quad([p(i,j,s),p(i+1,j,s),p(i+1,j+1,s),p(i,j+1,s)],0x2a1610,1)
 for s in(-1,1):                                                      # 水线一道深色，盖住底船换色的锯齿边
  for i in range(33 if not far else 16):w=33./(33 if not far else 16);a,b=-16.9+w*i,min(16.1,-16.9+w*(i+1));quad([on(a,-.32,s,.045),on(b,-.32,s,.045),on(b,.24,s,.045),on(a,.24,s,.045)],0x2a1610,1)
# —— 腰舷 ——
def topside():
 start('Legend topsides');a,b=-9.4,9.35
 strip(-16.9,17.0,.62,1.30,暗红,.06,.55)
 bead(-16.9,17.4,.27,.05,米,.05,step=.6)
 for h in(.62,1.30):bead(-16.9,17.2,h,.05,金,.065,step=.6)
 bead(-16.9,15.5,1.62,.09,柚深,.05,0)
 strip(a,b,2.90,3.36,橙,.05,1.)
 for h,r in((2.88,.045),(3.38,.075)):bead(a,b,h,r,金,.05)
 for p in hullface(a,b,2.90,3.36):
  if not far:
   n=34;q=lambda u,v,o=0.:p(u,v,.035+o)
   for i in range(n):x,y=i/n,(i+1)/n;m=(x+y)/2;w=y-x;tri([q(x,.10),q(y,.10),q(m,.90)],暗红,13);tri([q(m-w*.16,.22,.01),q(m+w*.16,.22,.01),q(m,.62,.01)],金,13)
 for p in hullface(a,b,3.36,4.18):
  planked(p,18,3,柚,o=.02);edge(p,1.,.10,暗红,-.02,n=18);edge(p,1.02,.035,金,.09,n=18,k=4)
  quads=[quad([p(i/18,1.,.05),p((i+1)/18,1.,.05),p((i+1)/18,1.,-.14),p(i/18,1.,-.14)],暗红,13) for i in range(18 if not far else 0)]
  if not far:
   for i in range(19):u=i/18;rod(p(u,-.05,.05),p(u,1.0,.05),.055,柚深,0,4)
 for p in hullface(a,b,3.02,4.18):surf(p,12,1,柚深,1,-.13)
 for s in(-1,1):                                                      # 舷墙上的小转炮
  for x in(-8.2,-4.6,-.9,2.9,6.6):
   A=on(x,4.15,s,-.02);rod(add(A,(0,-.05,0)),add(A,(0,.34,0)),.06,铁,2,5);c=add(A,(0,.44,0));rod(add(c,(0,.02,-s*.55)),add(c,(0,-.02,s*.62)),.10,brass,2,8,.075,cap=True)
   if not far:rod(add(c,(0,-.018,s*.55)),add(c,(0,-.022,s*.66)),.11,金,2,8,cap=True);rod(add(c,(0,.02,-s*.55)),add(c,(0,-.10,-s*.95)),.03,铁,2,4);rod(add(c,(0,.02,-s*.1)),add(c,(0,.02,s*.02)),.12,金,2,8)
 # 船头炮台两侧：舷墙一路抬高，接到横墙
 高=smooth([(9.2,4.42),(10.6,4.72),(12,5.55),(13.5,6.30)])
 for s in(-1,1):
  box((9.28,3.95,s*3.17),(.26,1.10,.40),柚深,0);box((9.28,4.53,s*3.17),(.34,.10,.48),暗红,13)      # 两段舷墙接头的柱子
  p=lambda u,v,o=0.:(lambda x:(x,顶高(x)+(高(x)-顶高(x))*v,s*(顶宽(x)+.10*v+.02+o)))(9.2+4.2*u);planked(p,8,5,柚,o=0.);surf(p,6,1,柚深,1,-.14)
  path([p(i/10,1.,-.04) for i in range(11)],.12,暗红,13,6);path([p(i/10,1.,.09) for i in range(11)],.035,金,13,4)
  if not far:
   for i in range(5):rod(p(i/4*.92+.02,.0,.03),p(i/4*.92+.02,1.,.03),.065,柚深,0,4)
   for i in range(4):
    c=p((i+.5)/4*.92+.02,.50,.03);q=lambda a,b,o=0.:add(c,(a,b,s*o));H=(高(c[0])-顶高(c[0]))*.30;lotus(q,0,0,H,金,暗红,.01)
# —— 船尾：一圈圆廊 ——
廊=[(-9.3,4.22),(-11,4.05),(-13,3.84),(-15,3.55),(-16.8,3.08),(-18.2,2.32),(-19.15,1.25),(-19.5,0.)]
def plan(N=160):                                                      # 右舷走到船尾正中再走到左舷，等距取点
 P=[廊[0]]+廊+[(-19.15,-1.25)];o=[]
 for i in range(1,len(P)-2):
  a,b,d,e=P[i-1:i+3]
  for j in range(12):t=j/12;o.append(tuple(.5*(2*b[q]+(d[q]-a[q])*t+(2*a[q]-5*b[q]+4*d[q]-e[q])*t*t+(3*b[q]-a[q]-3*d[q]+e[q])*t**3) for q in range(2)))
 o.append(廊[-1]);o+= [(x,-z) for x,z in o[-2::-1]];S=[0.]
 for a,b in zip(o,o[1:]):S.append(S[-1]+sqrt((a[0]-b[0])**2+(a[1]-b[1])**2))
 def f(u):
  t=min(.999999,max(0.,u))*S[-1];lo_,hi_=0,len(S)-1
  while hi_-lo_>1:
   m=(lo_+hi_)//2
   if S[m]<=t:lo_=m
   else:hi_=m
  k=(t-S[lo_])/(S[lo_+1]-S[lo_]);a,b=o[lo_],o[lo_+1];return a[0]+(b[0]-a[0])*k,a[1]+(b[1]-a[1])*k
 return f,S[-1]
圈,圈长=plan()
甲=smooth([(-19.6,8.55),(-17,7.96),(-15,7.12),(-13,6.33),(-12,5.95),(-9.3,5.70)])
沿=smooth([(-19.6,5.95),(-17.5,5.45),(-15,4.72),(-12,4.02),(-9.3,3.62)])
檐=lambda x:甲(x)+.16
def gallery(u,v,o=0.):
 x,z=圈(u);a,b=圈(u-.004),圈(u+.004);l=sqrt((b[0]-a[0])**2+(b[1]-a[1])**2);n=((b[1]-a[1])/l,-(b[0]-a[0])/l)
 if n[0]*(x+12)+n[1]*z<0:n=(-n[0],-n[1])
 y0,y1=沿(x),檐(x);return x+n[0]*o,y0+(y1-y0)*v,z+n[1]*o
def cusp(k,m):                                                       # 花瓣尖拱
 o=[]
 for i in range(k):
  for j in range(m+(i==k-1)):t=pi*(i+j/m)/k;x=-cos(t);o.append((x,max(0.,(1-abs(x)**1.8)*.84+.16*max(0.,1-abs(x)/.32)+.10*sin(pi*j/m)-.01)))
 o[0]=(-1.,0.);o[-1]=(1.,0.);return o
拱=cusp(5,2)
def stern():
 start('Legend stern gallery');n=22;p=gallery;w=圈长/n
 if far:
  surf(p,16,1,柚,1,0.,0,1,0,.24);surf(p,16,1,柚亮,1,0.,0,1,.80,1.);surf(p,16,1,柚,1,0.,0,1,.24,.80)
  for i in range(n):a,b=(i+.16)/n,(i+.84)/n;quad([p(a,.26,.02),p(b,.26,.02),p(b,.62,.02),p(a,.62,.02)],窗,13);tri([p(a,.62,.02),p(b,.62,.02),p((a+b)/2,.78,.02)],窗,13)
 else:
  for i in range(n):
   a,b=i/n,(i+1)/n;k=.13/n;x0,x1=a+k,b-k;m=(a+b)/2;r=(x1-x0)/2;c,d,s=.24,.80,.52
   C=[(m+r*x,s+(.755-s)*y) for x,y in 拱];E=[(x0,c)]+C+[(x1,c)];q=lambda x,y,o=0.:p(x,y,o)
   for A,B_ in((a,x0),(x1,b)):quad([p(A,c),p(B_,c),p(B_,d),p(A,d)],柚亮,1)
   for (x,y),(X_,Y_) in zip(C,C[1:]):quad([p(x,y),p(X_,Y_),p(X_,d),p(x,d)],柚亮,1)
   for (x,y),(X_,Y_) in zip(E,E[1:]+E[:1]):quad([p(x,y),p(X_,Y_),p(X_,Y_,-.20),p(x,y,-.20)],柚深,1);
   for (x,y),(X_,Y_) in zip(E,E[1:]):rod(p(x,y,.02),p(X_,Y_,.02),.026,金,13,3)
   quad([p(x0,c,-.20),p(x1,c,-.20),p(x1,.77,-.20),p(x0,.77,-.20)],窗,13)
   H=檐(圈(m)[0])-沿(圈(m)[0]);g=Q(p,圈长,H);X0,X1=x0*圈长,x1*圈长;L=X1-X0;h=(s-c)*H*.55;y0=c*H       # 下半截木花格
   for t in range(5):
    for e in(0,1):
     z0,z1=t/4-.5,t/4+.0;P=[(max(0.,min(1.,z)),(z-(t/4-.5))/.5) for z in(max(0.,z0),min(1.,z1+.0))]
     if P[1][0]-P[0][0]<.05:continue
     P=[((1-x) if e else x,y) for x,y in P];ribbon(g,[(X0+L*x,y0+h*y) for x,y in P],.035,柚亮,-.15+.004*e)
   ribbon(g,[(X0,y0+h),(X1,y0+h)],.05,柚亮,-.145);ribbon(g,[((X0+X1)/2,y0+h),((X0+X1)/2,.75*H)],.035,柚亮,-.15);ribbon(g,[(X0,s*H),(X1,s*H)],.035,柚亮,-.146)
   for e in(-1,1):lotus(g,m*圈长+e*L*.40,.735*H,.10,金,暗红,.012,6)      # 拱肩
   quad([p(a,0),p(b,0),p(b,c),p(a,c)],柚,1);A=a+.10/n;B_=b-.10/n;quad([p(A,.04,.03),p(B_,.04,.03),p(B_,.205,.03),p(A,.205,.03)],橙 if i%2 else 暗红,13)
   lotus(g,m*圈长,.122*H,.17,金,米 if i%2==0 else 暗红,.045,8);[leaf(g,m*圈长+e*.19,.122*H,0. if e>0 else pi,.20,金,.045,.24) for e in(-1,1)]
  for i in range(n+1):                                                # 廊柱：瓶形，柱头挑出一对托
   u=min(.9995,max(.0005,i/n));q=lambda v,o=.09:p(u,v,o)
   for v0,v1,r0,r1,c in((.20,.27,.12,.10,金),(.27,.40,.07,.10,柚),(.40,.70,.10,.06,柚),(.70,.76,.10,.13,金),(.76,.82,.13,.15,柚深)):rod(q(v0),q(v1),r0,c,13,5,r1)
  H=2.3;g=Q(p,圈长,H)
  surf(p,44,1,暗红,13,.05,0,1,.83,.985);vines(lambda a,b,o=0.:p(a/圈长,.84+.135*b/.31,.06+o),圈长,.31,0.,金,n=40)
 for v,r,c,o in((.0,.09,柚深,.05),(.02,.035,金,.14),(.225,.055,金,.07),(.815,.05,金,.07),(1.0,.085,暗红,.10)):path([p(i/(44 if not far else 14),v,o) for i in range((44 if not far else 14)+1)],r,c,13,4)
 # 托在底下的曲面，收回船身；一根根弯肋
 def B(u):
  x,z=圈(u);X_=max(-16.95,-9.3+(x+9.3)*.78);y=沿(x)-1.55-.25*(abs(z)<2);t=hullz(X_,y);return X_,y,(1 if z>0 else -1)*min(t+.01,abs(z)*.80)
 def under(u,v,o=0.):
  a,b=B(u),p(u,0.);t=v;c=lerp(a,b,t);k=.34*sin(pi*t);return c[0]-k*.4*(abs(b[2])<2.6),c[1]-k-o,c[2]
 surf(under,30,4,lambda i,j:tint(柚,(1,.92,1.05,.88)[(i//3+j)%4]),1)
 for i in range(n+1 if not far else 0):
  u=min(.9995,max(.0005,i/n));P=[under(u,t,.05) for t in(.35,.62,.86)]+[add(p(u,0.,.12),(0,-.04,0))];tube(P,[.05,.09,.12,.14],柚深,0,5);ball(p(u,-.03,.20),.10,金,5)
 # 甲板补到廊边，四周花栏
 X_=[-9.7,-11,-12,-13,-14,-15,-16,-17,-18,-18.8,-19.3]
 def zz(x):
  lo_,hi_=0.,.5
  for _ in range(24):
   m=(lo_+hi_)/2
   if 圈(m)[0]>x:lo_=m
   else:hi_=m
  return 圈(lo_)[1]
 deckline([(x,甲(x)+.05,zz(x)-.03) for x in X_[1:]],柚亮,8)
 for i in range(24):                                                   # 船尾最后一弯
  a,b=.5+(i-12)/24*.12,.5+(i-11)/24*.12;A,C=圈(a),圈(b);tri([(-19.2,甲(-19.2)+.06,0),(A[0],甲(A[0])+.06,A[1]),(C[0],甲(C[0])+.06,C[1])],柚亮,1)
 rail(lambda u,v,o=0.:p(u,1.,o-.02),88 if not far else 28,.66,暗红,橙,0.,'瓶')
 path([add(p(i/40,1.,.0),(0,.745,0)) for i in range(41)],.03,金,13,3)
 # 后甲板前沿的横墙
 g=lambda u,v,o=0.:(-9.32+o,3.55+2.14*v,(2*u-1)*4.05);planked(g,6,4,柚);windows(g,8,.22,.84,金,gap=.36,kind='尖');edge(g,1.,.10,暗红,.03);edge(g,.12,.04,金,.03)
 beam([(-15.05,-2.95,0),(-15.8,.0,0),(-16.35,1.7,0),(-17.0,3.6,0)],.15,.16,柚深)      # 艉柱
def shelter():                                                       # 船尾凉棚、两盏灯
 start('Legend stern awning');awning(-16.9,-12.4,10.45,2.35,(橙,暗红),.42,15,False,柚深,2.,金)
 for u,x in((0.,-16.9),(.34,-15.37),(.67,-13.885),(1.,-12.4)):
  for s in(-1,1):y=10.45-.42-.06*sin(pi*u*3)**2;rod((x,甲(x),s*2.35),(x,y+.02,s*2.35),.065,柚深,0,5);ball((x,y+.08,s*2.35),.09,金,6)
 start('Legend lanterns')
 for s in(-1,1):rod((-18.95,甲(-18.95),s*1.30),(-18.95,9.46,s*1.30),.085,暗红,13,6);lantern((-18.95,9.41,s*1.30),1.0)
def build():prow();forefoot();wall();guns();topside();stern();shelter()
def deck():
 o=[(0,0,0)]*6
 for y,w,t in((593,306,691),(582,306,674),(572,340,670),(358,381,420),(350,394,425),(342,394,425),(336,406,422),(330,406,422),(325,406,421),(321,406,420),(318,294,420),(315,381,419),(314,381,419),(313,394,419),(313,394,420),(314,394,420),(328,89,421),(341,94,422),(322,331,423),(327,331,424),(332,319,426),(338,294,445),(345,256,470),(353,206,500),(362,60,555),(0,0,0),(0,0,0),(0,0,0),(0,0,0),(0,0,0),(0,0,0)):o.append((y,w,t))
 return o
