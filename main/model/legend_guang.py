"""广船：广东铁力木大战船。船身黑褐，下窄上宽；两舷像翅膀一样各挑出一条钉铁盾板的战廊；船头一面直立的宽横板，满满画着一张咆哮虎面；船尾两层黑瓦楼、一对战鼓；三面赭红、暗血红的扇形大硬帆，张开像蝠翼。
骨架是 29 型：炮位、三根桅的桅位、三段甲板的高低照旧。船身、战廊、虎面、楼、帆全是这里新造的。"""
船=dict(底='trader',雕=[('26',(16.85,2.75,0),5.2,23,0,1.28,0)],留雕=1,舵='Caravel 03',断桅=1,      # 底船上只留炮、舵和换得上的那几面帆
 去=('Caravel 0','Caravel Pilot','Caravel Standing','Caravel Bamboo','Caravel Battened','Caravel Sheet','Caravel Screen','Caravel Shutter','Caravel Rebates','Caravel Clad','Armor','Ports'),
 灯=(-17.62,9.72,3.36),
 像座=(19.0,8.72),
)
铁木,铁木深,梁,朱,血,赭,金漆,墨,白,瓦,脊,铁色=0x4c3226,0x2e1e18,0x3a261c,0x9e2a1c,0x6d1a14,0xb8722f,0xd2a04a,0x120d0b,0xeadfc6,0x282b2f,0x5a5c5a,0x34373a
绿,靛,铜钉=0x1f4a44,0x23406a,0x6b5638                                          # 檐底椽子、鼓面用的两样
import bisect
from loft import smooth
from math import exp,radians
宽=[(-17.8,4.35),(-15,5.1),(-12,5.7),(-8.96,5.98),(-5.9,6.16),(-2,6.22),(2,6.10),(5.9,5.78),(8.96,5.24),(11,4.78),(13.5,4.22),(16,3.72),(18.2,3.36)]      # 上排炮窗那一高的半宽：中段照底船，船头船尾放宽
def ip(t,x):
 if x<=t[0][0]:return t[0][1]
 if x>=t[-1][0]:return t[-1][1]
 k=bisect.bisect([a for a,_ in t],x)-1;(a,p),(b,q)=t[k],t[k+1];u=(x-a)/(b-a);return p+(q-p)*u
def W(x):return .5*ip(宽,x)+.25*(ip(宽,x-.8)+ip(宽,x+.8))
up=form.sheer                                                       # 两头翘多少，照底船：水手、炮、桅脚都认这条线
中板,后板,前板=4.60,6.66,6.06                                        # 腰部甲板、船尾高台、船头高台（离基准的高，实际再加 up）
后沿,前沿=-8.15,9.70                                                # 船尾高台到哪里、船头高台从哪里起
def hy(x,h):return h+up(x)*smooth(h/4.6)
def full(x,h):                                                      # 船身这一高放多宽：底下尖，往上越来越宽
 r=ip([(-16,.955),(-5.9,.970),(5.9,.943),(8.96,.905),(16,.86)],x);return ip([(-3.9,.05),(-3.3,.27),(-2.4,.50),(-1.2,.70),(0,.83),(1.65,r),(3.65,1.),(4.6,1.035),(6.9,1.09),(8.,1.10)],h)
def prowx(h):return 12.7+5.15*(h+2.9)/9.6                              # 船头横板：这一高上到哪里
def sternx(h):return -15.1-2.45*(h+2.9)/9.6
def keel(x):return -3.9+1.15*max(0.,(x-7.)/6.)**2+1.2*max(0.,(-x-9.)/6.5)**2
def shell(x,h,s=1,d=0.):return (x,hy(x,h),s*(W(x)*full(x,h)+d))
def skin(u,k,hi=中板):                                               # 船身的皮：u 船尾到船头，k 龙骨到腰部甲板
 h=-3.9+(hi+3.9)*k
 for _ in range(8):a,b=sternx(max(h,-2.9)),prowx(max(h,-2.9));x=a+(b-a)*u;f=keel(x);h=f+(hi-f)*k      # 龙骨往两头翘，高度要和两头横板对齐，不然角上裂一道缝
 return shell(x,h)
def poly(P,L,o,c,m=13):                                              # 面上一块多边形，从当中撒开
 n=len(L);C=P(sum(a for a,_ in L)/n,sum(b for _,b in L)/n,o);Q=[P(a,b,o) for a,b in L]
 for i in range(n):tri([C,Q[i-1],Q[i]],c,m)
def disc(P,a,b,r,q,o,c,n=8):poly(P,[(a+r*cos(2*pi*i/n),b+q*sin(2*pi*i/n)) for i in range(n)],o,c)
def dark(k):return (1,.84,1.10,.92,1.03)[k%5]
def nail(p,n,r,c=铁色,h=.06):                                        # 一颗帽钉：矮六角锥，n 朝外
 u=norm(cross((0,1,0),n)) if abs(n[1])<.9 else (1,0,0);v=cross(n,u);q=add(p,mul(n,h));N=6 if not far else 4;R=[add(p,add(mul(u,r*cos(2*pi*i/N)),mul(v,r*sin(2*pi*i/N)))) for i in range(N)];[tri([q,R[i-1],R[i]],tint(c,1.5 if i<N/2 else 1.1),2) for i in range(N)]
def hull():                                                         # 船身：铁力木厚板，一层压一层
 start('Legend shell');N=12 if far else 36;K=5 if far else 12
 for s in(-1,1):
  for j in range(K):
   lap=0. if far else .07
   for i in range(N):
    P=[skin(i/N,j/K),skin((i+1)/N,j/K),skin((i+1)/N,(j+1)/K),skin(i/N,(j+1)/K)];q=[(x,y,s*(z+(lap if k<2 else 0.))) for k,(x,y,z) in enumerate(P)];quad(q,tint(铁木深 if P[2][1]<.0 else 铁木,dark(j*3+(i+j*2)//5)),1)
    if lap:quad([(P[0][0],P[0][1],s*P[0][2]),(P[1][0],P[1][1],s*P[1][2]),q[1],q[0]],tint(铁木深,.6),1)
 # 舷侧三道大护木、铁箍
 for k,r in((.735,.13),(.965,.15)):
  for s in(-1,1):path([(x,y,s*(z+.07)) for x,y,z in (skin(i/N,k) for i in range(N+1))],r,梁,1,6)
 for i in range(N):A,B=skin(i/N,0),skin((i+1)/N,0);quad([(A[0],A[1],-A[2]),(B[0],B[1],-B[2]),(B[0],B[1],B[2]),(A[0],A[1],A[2])],铁木深,1)      # 两头底下放宽了，封上
 L=[(lambda q:(q[0],q[1]-.05,0))(skin(i/N,0)) for i in range(N+1)];beam([(L[0][0]-.1,L[0][1],0)]+L[1:-1]+[(L[-1][0]+.1,L[-1][1],0)],.34,.24,梁,1)      # 龙骨，把底下收口
 if not far:                                                          # 护木上一颗颗铁钉，两组炮之间几道竖肋
  for s in(-1,1):
   for k,r,m in((.735,.13,44),(.965,.15,22)):
    for i in range(1,m):x,y,z=skin(i/m,k);nail((x,y,s*(z+.05+r)),(0,0,s),.075,铜钉,.05)
   for x in(-13.4,-11.2,-4.1,-2.05,0.,2.05,4.1,10.9):path([shell(x,h,s,.07) for h in(-.6,.6,1.8,3.,4.3)],.10,梁,1,4)
 for g,u,f in((1,1.,prowx),(-1,0.,sternx)):                              # 船头船尾的平板：横厚板、两边大角柱
  hi=7.05 if g>0 else 6.66;R=4 if far else 11
  def E(t,h,o=0.):h=max(h,-2.8);x=f(h);return (x+g*o,hy(x,h)-.35*o*g,t*W(x)*full(x,h))
  for j in range(R):
   a,b=-2.9+(hi+2.9)*j/R,-2.9+(hi+2.9)*(j+1)/R
   for i in range(4):t,v=-1+i/2,-.5+i/2;d=0. if far else .05*(j%2);quad([E(t,a,d),E(v,a,d),E(v,b,d),E(t,b,d)],tint(铁木,dark(j*2+i//2)),1)
  for t in(-1,1):path([E(t*.985,-2.9+(hi+2.9)*k/7,.05) for k in range(8)],.27,梁,1,6)
  for h in((-1.6,-.2,1.2) if g>0 else (-1.4,.4,2.2)):
   rod(E(-1,h,.06),E(1,h,.06),.13,铁色,2,5)
   if not far:
    for t in(-.98,-.6,-.2,.2,.6,.98):nail(E(t,h,.24 if abs(t)>.9 else .17),(g,0,0),.13)
 for t in(-.45,.45):path([(lambda x,h:(x+.08,hy(x,h),t*W(x)*full(x,h)))(prowx(h),h) for h in(-2.8,-1.2,.4,1.6)],.17,梁,1,5)
 # 船尾高台、船头高台的侧墙
 for x0,x1,h0,h1,n in((None,后沿,中板,后板+.02,9),(前沿,None,中板,前板+.75,7)):
  for s in(-1,1):
   R=2 if far else 4
   for j in range(R):
    a,b=h0+(h1-h0)*j/R,h0+(h1-h0)*(j+1)/R
    for i in range(n if not far else 4):
     m=n if not far else 4;X=lambda q,h:(x0 if x0 is not None else sternx(h))+((x1 if x1 is not None else prowx(h))-(x0 if x0 is not None else sternx(h)))*q
     quad([shell(X(i/m,a),a,s),shell(X((i+1)/m,a),a,s),shell(X((i+1)/m,b),b,s),shell(X(i/m,b),b,s)],tint(铁木,dark(j*2+i//2)),1)
     if x0 is not None:quad([shell(X(i/m,a),a,s,-.14),shell(X((i+1)/m,a),a,s,-.14),shell(X((i+1)/m,b),b,s,-.14),shell(X(i/m,b),b,s,-.14)],tint(铁木,.8),1)
 for s in(-1,1):                                                      # 船头高台的舷顶：一道朱漆扶手
  X=[前沿+(prowx(前板+.75)-前沿)*i/6 for i in range(7)];path([shell(x,前板+.80,s,-.06) for x in X],.13,朱,13,5)
  if not far:
   for x in X[1:-1:2]:p=shell(x,前板+.80,s,-.06);rod(p,add(p,(0,.34,0)),.10,朱,13,6,.07);ball(add(p,(0,.40,0)),.11,金漆,6)
def eyes():                                                          # 船眼：两舷船头各一只，看水路
 start('Legend painted eyes')
 for s in(-1,1):
  P=lambda a,b,o:shell(13.75+a*.95,3.36+b*.56-.06*a,s,.12+o)
  for r,q,o,c in((1.,1.,.0,墨),(.86,.82,.03,白),(.50,.66,.06,墨),(.22,.28,.09,白)):disc(P,.12 if r<.6 else 0,0 if r!=.22 else .22,r,q,o,c,14 if not far else 7)
def guns():                                                          # 炮口：上下两排，铁包木框
 start('Legend gun ports');h=.235;v=.31
 for g in 组:
  X=[x for x,_ in g];y0=g[0][1]
  for s in(-1,1):
   H=lambda x,y:y-up(x)*smooth(y/4.6)
   P=lambda x,y,o=0.:shell(x,H(x,y),s,.09+o)
   for k,x in enumerate(X):
    quad([P(x-h,y0-v),P(x+h,y0-v),P(x+h,y0+v),P(x-h,y0+v)],墨,0)
    if far:continue
    e=(X[k+1]-x)/2 if k<5 else .31;f=(x-X[k-1])/2 if k else .31
    for t in(y0-v-.07,y0+v+.07):quad([P(x-f,t-.07,.05),P(x+e,t-.07,.05),P(x+e,t+.07,.05),P(x-f,t+.07,.05)],0x7d5237,1)
    for a,b in((x-f,x-h),(x+h,x+e)):quad([P(a,y0-v,.04),P(b,y0-v,.04),P(b,y0+v,.04),P(a,y0+v,.04)],0x6b4530,1)
   L=[P(X[0]-.34+(X[-1]-X[0]+.68)*i/4,y0-v-.18,.04) for i in range(5)];path(L,.075,铁色,2,5);L=[P(X[0]-.34+(X[-1]-X[0]+.68)*i/4,y0+v+.18,.04) for i in range(5)];path(L,.075,铁色,2,5)
   for x in(X[0]-.36,X[-1]+.36):rod(P(x,y0-v-.2,.04),P(x,y0+v+.2,.04),.085,铁色,2,5)
翼=[(-17.6,6.9),(-14,7.45),(-10,7.76),(-5,7.94),(1,8.02),(7,8.04),(11,8.00),(14.3,7.92)]
def span(x):return .5*ip(翼,x)+.25*(ip(翼,x-1)+ip(翼,x+1))               # 战廊外沿离中线多远：船头越收越窄，它不收，就像张开的翅膀
段=((-17.35,-8.95,后板,11),(-7.55,14.25,中板,28))                    # 两段战廊：船尾高台一段，腰到船头一段（从哪到哪、脚下多高、几块盾板）
def wing():
 for no,(a,b,fl,n) in enumerate(段):
  start('Legend war gallery %d'%no);lo,hi=fl-.42,fl+1.32;m=n//2 if far else n;X=[a+(b-a)*i/m for i in range(m+1)];w=(b-a)/m
  for s in(-1,1):
   F=lambda x,h,o=0.:(x,h+up(x),s*(span(x)+(h-fl)*.17+o));In=lambda x,h=fl:(x,h+up(x),s*(W(x)*full(x,h)-.05))
   for i,(x,y) in enumerate(zip(X,X[1:])):
    c=tint(铁木,dark(i*2))
    J=lambda x:(x,fl-.03+up(x),s*(W(x)*full(x,fl)-(.4 if no==0 or x<前沿 else .05)));K=lambda x:(lambda p:(p[0],p[1]-.03,p[2]))(F(x,fl,-.08));quad([J(x),J(y),K(y),K(x)],tint(0x8a6240,dark(i)),1)                                          # 廊板
    quad([In(x,fl-.18),In(y,fl-.18),F(y,lo,0),F(x,lo,0)],铁木深,1)                                                  # 廊底
    if far:quad([F(x,lo),F(y,lo),F(y,hi),F(x,hi)],c,1);[quad([F(x+w*q-.09,(lo+hi)/2-.5,.03),F(x+w*q+.09,(lo+hi)/2-.5,.03),F(x+w*q+.09,(lo+hi)/2+.5,.03),F(x+w*q-.09,(lo+hi)/2+.5,.03)],铜钉,2) for q in(.25,.75)];d=w*.21;cx=(x+y)/2;i%2 or quad([F(cx-d,(lo+hi)/2,.045),F(cx,(lo+hi)/2-d,.045),F(cx+d,(lo+hi)/2,.045),F(cx,(lo+hi)/2+d,.045)],朱,13)
    else:
     for j in range(3):h0,h1=lo+(hi-lo)*j/3,lo+(hi-lo)*(j+1)/3;quad([F(x,h0,.02*(j%2)),F(y,h0,.02*(j%2)),F(y,h1,.02*(j%2)),F(x,h1,.02*(j%2))],tint(铁木,dark(i*2+j)),1)
     e=.055
     for q in(x+e+.01,y-e-.01):quad([F(q-e,lo+.06,.045),F(q+e,lo+.06,.045),F(q+e,hi-.06,.045),F(q-e,hi-.06,.045)],铁色,2)
     for h in(lo+.12,hi-.12):quad([F(x+.02,h-.07,.055),F(y-.02,h-.07,.055),F(y-.02,h+.07,.055),F(x+.02,h+.07,.055)],铁色,2)
     N=(0,-.17,s);mid=(lo+hi)/2;cx=(x+y)/2
     if i%4==2:                                                      # 隔几块一面朱漆圆牌
      P=lambda u,v,o:F(cx+u*w*.40,mid+v*w*.40,.04+o);disc(P,0,0,1.,1.,.0,金漆,14);disc(P,0,0,.87,.87,.025,朱,14);disc(P,0,0,.42,.42,.045,金漆,8);nail(P(0,0,.05),(0,0,s),.10,朱,.09)
     else:
      for u in(-.23,.23):
       for v in(-.34,.34):nail(F(cx+u*w,mid+v,.02+.02),(0,0,s),.115,铜钉,.09)
    quad([F(x,fl,-.10),F(y,fl,-.10),F(y,hi,-.10),F(x,hi,-.10)],tint(铁木,.85),1)                                      # 盾板里头
   path([F(x,hi+.04,-.03) for x in X],.105,朱,13,5);path([F(x,lo-.02,-.02) for x in X],.15,梁,1,5)                      # 顶上朱漆扶手，底下大梁
   for i in range(0,m+1,2 if not far else 4):                         # 斜撑：从船身撑到廊边，让开炮口
    x=X[i];hit=any(abs(x-gx)<.42 for gx,_ in 炮窗) or x>12.3;t=In(x,fl-1.75 if not hit else fl-.40);t=(t[0],t[1],t[2]+s*.02);rod(t,F(x,lo+.05,-.25),.12 if not far else .14,梁,1,5);box((x,fl-.28+up(x),s*(W(x)*full(x,fl)+span(x))/2),(.22,.24,span(x)-W(x)*full(x,fl)+.1),梁,1)
   if not far:
    for i in range(0,m+1,2):p=F(X[i],hi+.05,-.03);rod(p,add(p,(0,.30,0)),.10,朱,13,6,.07);ball(add(p,(0,.36,0)),.115,金漆,6)
   for x,g in((a,-1),(b,1)):                                          # 两头封板
    q=[In(x,fl-.18),F(x,lo),F(x,hi),In(x,fl+1.32)];quad(q,tint(铁木,.95),1);quad([add(p,(-g*.12,0,0)) for p in q],tint(铁木,.75),1);rod(F(x,lo-.05,-.02),F(x,hi+.10,-.02),.15,梁,1,5,cap=True);rod(add(In(x,fl+1.32),(0,.03,0)),F(x,hi+.04,-.03),.10,朱,13,5)
    if not far:
     B=lambda u,v,o=0.:add(lerp(lerp(q[0],q[1],u),lerp(q[3],q[2],u),v),(g*o,0,0));l=sqrt(sum(t*t for t in sub(B(1,.5),B(0,.5))));e=.09/l
     for u in(.04,.33,.67,.95):quad([B(u-e,.03,.03),B(u+e,.03,.03),B(u+e,.97,.03),B(u-e,.97,.03)],铁色,2)
     for v in(.10,.90):quad([B(.02,v-.05,.045),B(.98,v-.05,.045),B(.98,v+.05,.045),B(.02,v+.05,.045)],铁色,2)
     for r,o,c in((.62,.03,金漆),(.54,.05,朱),(.26,.07,金漆)):disc(lambda a,b,_:B(.5+a*r/l,.5+b*r/1.75,o),0,0,1,1,0,c,14)
     nail(B(.5,.5,.07),(g,0,0),.11,朱,.09);[nail(B(u,v,.03),(g,0,0),.12,铜钉,.09) for u in(.185,.81) for v in(.3,.7)]
def decks():
 start('Legend decks')
 def lay(a,b,h,f,k,c):                                                # 从 a 到 b 一段甲板，f(x) 半宽
  n=max(2,int((b-a)/(1.1 if not far else 3)));K=k if not far else max(2,k//4)
  for i in range(n):
   x,y=a+(b-a)*i/n,a+(b-a)*(i+1)/n
   for j in range(K):t,u=-1+2*j/K,-1+2*(j+1)/K;quad([(x,h+up(x),t*f(x)),(y,h+up(y),t*f(y)),(y,h+up(y),u*f(y)),(x,h+up(x),u*f(x))],tint(c,(1,.88,1.07,.95)[(j*3+(i+j)//4)%4]),1)
  if not far:
   for j in range(1,K):
    t=-1+2*j/K
    for i in range(0,n,2):x,y=a+(b-a)*i/n,a+(b-a)*min(n,i+2)/n;quad([(x,h+up(x)+.03,t*f(x)-.014),(y,h+up(y)+.03,t*f(y)-.014),(y,h+up(y)+.03,t*f(y)+.014),(x,h+up(x)+.03,t*f(x)+.014)],0x3e2a1c,1)
 hw=lambda h:lambda x:W(x)*full(x,h)-.06
 lay(后沿-.1,前沿+.1,中板,hw(中板),14,0x8f6844);lay(sternx(后板)+.15,后沿,后板,hw(后板),12,0x8f6844);lay(前沿,prowx(前板)-.1,前板,hw(前板),10,0x8f6844)
 for x,g,h0,h1 in((后沿,1,中板,后板),(前沿,-1,中板,前板)):               # 高台的正墙：朱柱、格子门
  z=W(x)*full(x,h0)-.05;y0,y1=h0+up(x),h1+up(x);n=7
  for i in range(n):
   a,b=-z+2*z*i/n,-z+2*z*(i+1)/n;quad([(x,y0,a),(x,y0,b),(x,y1,b),(x,y1,a)],tint(铁木,.9),1)
   if i in(1,3,5) and not far:
    quad([(x+g*.03,y0+.08,a+.14),(x+g*.03,y0+.08,b-.14),(x+g*.03,y1-.22,b-.14),(x+g*.03,y1-.22,a+.14)],血,13);quad([(x+g*.05,y0+.70,a+.24),(x+g*.05,y0+.70,b-.24),(x+g*.05,y1-.32,b-.24),(x+g*.05,y1-.32,a+.24)],窗,13)
    for q in range(1,5):c=a+.24+(b-a-.48)*q/5;rod((x+g*.06,y0+.70,c),(x+g*.06,y1-.32,c),.022,金漆,13,4)
    for q in range(1,4):h=y0+.70+(y1-y0-1.02)*q/4;rod((x+g*.06,h,a+.24),(x+g*.06,h,b-.24),.022,金漆,13,4)
   rod((x+g*.05,y0,a),(x+g*.05,y1,a),.10,朱,13,6)
  rod((x+g*.05,y0,z),(x+g*.05,y1,z),.10,朱,13,6);rod((x+g*.08,y1-.08,-z),(x+g*.08,y1-.08,z),.14,梁,1,5)
  n=4 if far else 14                                                  # 高台沿上的栏杆，当中留出上下的口
  for e in(-1,1):
   for h in(.40,.78):rod((x,y1+h,e*1.15),(x,y1+h,e*(z+.1)),.055,朱,13,5)
   for i in range(n//2+1):q=1.15+(z-1.05)*i/(n//2);rod((x,y1-.05,e*q),(x,y1+.84,e*q),.055 if i else .085,朱,13,5,cap=True)
   for i in range(6 if not far else 2):                               # 梯子
    k=(i+.5)/(6 if not far else 2);box((x+g*(.95*(1-k)+.05),y0+(y1-y0)*k,e*.62),(.24,.06,.80),0x8f6844,1)
   for d in(.2,1.04):rod((x+g*1.0,y0,e*d),(x+g*.03,y1,e*d),.055,梁,1,4)
 if far:return
 for x in(-4.6,-2.4,3.6,6.6):                                          # 舱口
  y=中板+up(x);box((x,y+.07,0),(1.35,.30,1.9),梁,1)
  for q in range(3):box((x-.42+.42*q,y+.25,0),(.38,.08,1.7),tint(0x8f6844,(1,.9)[q%2]),1)
  for e in(-1,1):rod((x-.6,y+.31,e*.5),(x+.6,y+.31,e*.5),.035,铁色,2,4)
def tiger():                                                         # 虎面：彩绘的浮雕板，贴在船头横板上。像座的托木在它头顶上头，装船首像时它不用卸
 start('Legend tiger');yc,hh,hw=5.36,2.58,2.95
 import functools
 @functools.lru_cache(None)
 def at(y):                                                          # 船头横板在实际高 y 处的 x
  lo,hi=-2.9,7.2
  for _ in range(30):
   m=(lo+hi)/2
   if hy(prowx(m),m)<y:lo=m
   else:hi=m
  return prowx(lo)
 def H(a,b):m=abs(a);r=a*a+b*b;return .10+.22*max(0,1-r)+.50*exp(-(m/.40)**2-((b+.10)/(.26 if b>-.1 else .30))**2)+.26*exp(-((m-.36)/.20)**2-((b-.44)/.14)**2)+.24*exp(-(a/.4)**2-((b+.88)/.14)**2)
 def P(a,b,o=0.):y=yc+b*hh;x=at(y)+.06;return (x+o*.90,y-o*.42,a*hw)
 def R(a,b,o=0.):return P(a,b,o+H(a,b))
 def blob(L,o,c,rings=3,center=None):                                 # 一块多边形，从当中一圈圈铺开，跟着浮雕起伏
  n=len(L);C=center or (sum(a for a,_ in L)/n,sum(b for _,b in L)/n);rings=1 if far else rings;V=[[(C[0]+(a-C[0])*k/rings,C[1]+(b-C[1])*k/rings) for a,b in L] for k in range(1,rings+1)];m=R(*C,o)
  for i in range(n):tri([m,R(*V[0][i-1],o),R(*V[0][i],o)],c(0) if callable(c) else c,13)
  for k in range(rings-1):
   for i in range(n):quad([R(*V[k][i-1],o),R(*V[k][i],o),R(*V[k+1][i],o),R(*V[k+1][i-1],o)],c(k+1) if callable(c) else c,13)
 def ell(x,y,r,q,n=12):n=n if not far else 6;return [(x+r*cos(2*pi*i/n),y+q*sin(2*pi*i/n)) for i in range(n)]
 # 地子：朱红，金边、铁钉
 zt=lambda b:min(1.3,(W(at(yc+b*hh))*full(at(yc+b*hh),4.))/hw-.13)
 n=1 if far else 4;e=.97
 for i in range(n):
  a,b=-e+2*e*i/n,-e+2*e*(i+1)/n;quad([P(-zt(a),a,.03),P(zt(a),a,.03),P(zt(b),b,.03),P(-zt(b),b,.03)],血,13)
 for b in(-e,e):rod(P(-zt(b),b,.05),P(zt(b),b,.05),.10,金漆,13,5)
 for s in(-1,1):path([P(s*zt(-e+.5*e*i),-e+.5*e*i,.05) for i in range(5)],.10,金漆,13,5)
 橙,橙深,乳,黑=0xd98328,0xb3601c,0xf0e2c0,0x17100d
 N=22 if not far else 9                                               # 一圈鬃毛：乳白一层、橙深一层
 for r0,r1,f,o,c in((1.,.84,.07,-.06,乳),(.92,.78,.02,-.02,橙深)):
  V=[[(q*cos(pi*i/N+f),q*.98*sin(pi*i/N+f)) for i in range(2*N) for q in((r0 if i%2 else r1) if k else .55,)] for k in(0,1)]
  for i in range(2*N):quad([R(*V[0][i-1],o),R(*V[0][i],o),R(*V[1][i],o),R(*V[1][i-1],o)],c,13)
 for s in(-1,1):blob([(s*.36,.70),(s*.46,.90),(s*.62,.95),(s*.76,.86),(s*.80,.66),(s*.72,.48)],.0,橙深,1);blob([(s*.47,.70),(s*.53,.84),(s*.63,.87),(s*.71,.79),(s*.73,.64),(s*.66,.56)],.06,黑,1);blob([(s*.54,.70),(s*.60,.79),(s*.67,.75),(s*.67,.63)],.10,0x8c3a2a,1)      # 耳
 blob(ell(0,.02,.77,.80,24),.03,橙,5)
 for s in(-1,1):                                                      # 脸颊的白毛和黑道
  blob([(s*.44,-.02),(s*.72,.10),(s*.80,-.14),(s*.70,-.42),(s*.52,-.60),(s*.44,-.34)],.06,乳,2)
  for a0,a1,r0,w in((62,58,.42,.10),(40,34,.40,.10),(20,15,.40,.09),(-2,-4,.42,.09),(-24,-20,.42,.09),(-44,-38,.46,.08)):
   A,B=radians(a0),radians(a1);d=w;blob([(s*.80*cos(A-d),.80*sin(A-d)+.02),(s*.62*cos((A+B)/2-d*.7),.62*sin((A+B)/2-d*.7)+.02),(s*r0*cos(B),r0*sin(B)+.02),(s*.62*cos((A+B)/2+d*.7),.62*sin((A+B)/2+d*.7)+.02),(s*.80*cos(A+d),.80*sin(A+d)+.02)],.09,黑,1)
 for b,w in((.70,.20),(.59,.15),(.47,.21)):blob([(-w,b+.035),(0,b+.02),(w,b+.035),(w*.94,b-.035),(0,b-.045),(-w*.94,b-.035)],.10,黑,1)       # 额上一个王字
 blob([(-.035,.70),(.035,.70),(.035,.47),(-.035,.47)],.11,黑,1)
 blob([(-.11,.40),(.11,.40),(.15,.05),(.0,.0),(-.15,.05)],.08,0xe8a040,2)
 for s in(-1,1):
  blob([(s*.13,.27),(s*.20,.44),(s*.42,.56),(s*.64,.50),(s*.52,.40),(s*.30,.35)],.12,乳,3)                                                    # 白眉
  blob([(s*.10,.22),(s*.17,.36),(s*.40,.47),(s*.70,.47),(s*.50,.36),(s*.28,.29)],.17,黑,2)                                                  # 黑眉一挑
  blob([(s*.10,.20),(s*.24,.30),(s*.46,.35),(s*.58,.28),(s*.48,.13),(s*.26,.09)],.12,黑,1);blob([(s*.16,.19),(s*.27,.27),(s*.45,.31),(s*.52,.26),(s*.45,.16),(s*.28,.12)],.17,0xf4c63a,1)
  blob(ell(s*.35,.21,.085,.085,10),.21,0x2f6b3a,1);blob(ell(s*.35,.21,.045,.065,8),.25,黑,1);blob(ell(s*.325,.235,.018,.02,5),.29,白,1)
 # 嘴：血盆大口，四颗大獠牙
 blob([(-.50,-.20),(-.2,-.30),(0,-.32),(.2,-.30),(.50,-.20),(.56,-.38),(.46,-.62),(.24,-.80),(-.24,-.80),(-.46,-.62),(-.56,-.38)],.13,0x4a0d0c,4)
 blob([(-.26,-.62),(-.14,-.48),(0,-.52),(.14,-.48),(.26,-.62),(.17,-.76),(-.17,-.76)],.19,0xc2362a,3)
 if not far:
  path([R(a,b,.15) for a,b in((-.50,-.20),(-.56,-.38),(-.46,-.62),(-.24,-.80),(0,-.83),(.24,-.80),(.46,-.62),(.56,-.38),(.50,-.20))],.055,0x9c2a20,13,5)
  for i in range(6):a=-.125+.05*i;tri([R(a-.024,-.31,.20),R(a+.024,-.31,.20),R(a,-.40,.26)],乳,13);tri([R(a-.024,-.79,.22),R(a+.024,-.79,.22),R(a,-.71,.26)],乳,13)
 for s in(-1,1):
  rod(R(s*.24,-.27,.16),R(s*.27,-.42,.34),.17,乳,13,8,.13);rod(R(s*.27,-.42,.34),R(s*.24,-.60,.36),.13,乳,13,8,.015)
  rod(R(s*.29,-.80,.12),R(s*.32,-.66,.26),.13,乳,13,7,.09);rod(R(s*.32,-.66,.26),R(s*.30,-.52,.30),.09,乳,13,7,.012)
  tri([R(s*.36,-.25,.15),R(s*.47,-.22,.15),R(s*.42,-.40,.22)],乳,13)
  blob(ell(s*.20,-.15,.24,.165,14),.16,乳,3)                                                                                               # 两团上唇
  if not far:
   for a,b in((.14,-.12),(.24,-.10),(.33,-.13),(.18,-.20),(.29,-.21)):blob(ell(s*a,b,.018,.018,5),.21,黑,1)
   for k in range(3):path([R(s*.36,-.12-.05*k,.18),R(s*.60,-.06-.09*k,.27),R(s*.93,.04-.15*k,.19)],.028,白,13,4)              # 须
 blob([(-.17,.05),(0,.09),(.17,.05),(.15,-.05),(0,-.13),(-.15,-.05)],.20,0x7a1d1a,2);
 for s in(-1,1):blob(ell(s*.08,-.03,.035,.03,6),.25,黑,1)
 blob([(-.26,-.84),(0,-.80),(.26,-.84),(.16,-.98),(0,-1.0),(-.16,-.98)],.08,乳,2)                                                             # 下巴
def prow():                                                          # 船首像的座：一根铁力木大方木压着横板顶挑出去。像座写在开头的 船 里，两边一起改
 start('Legend prow beam');X,T=船座;b=前板+up(15.4)
 beam([(14.8,T-.32,0),(17.6,T-.30,0),(18.5,T-.28,0),(X-.10,T-.24,0),(X,T-.20,0)],[.36,.36,.36,.33,.29],[.28,.28,.27,.22,.17],梁,1,tint(铁木,1.15))
 for x in(17.95,18.55):box((x,T-.29,0),(.13,.62,.80),铁色,2)
 box((X+.012,T-.20,0),(.03,.24,.42),朱,13);h=T-.55-b;box((15.2,b+h/2-.02,0),(.5,h+.1,.9),梁,1)
 z=W(17.8)*full(17.8,7.);y=hy(17.8,7.05)                                # 横板顶上一道大梁，两头翘出去
 path([(17.92,y+.02+.45*abs(t)**3,t*(z+.75)) for t in(-1,-.75,-.4,0,.4,.75,1)],.24,梁,1,6)
 for s in(-1,1):p=(17.92,y+.47,s*(z+.75));rod(p,add(p,(0,.10,s*.16)),.27,金漆,13,6,.20,cap=True)
船座=(19.0,8.72)
def tower():                                                         # 船尾两层楼
 start('Legend stern tower');cx=-15.0;y0=后板+up(-15.);x=cx
 box((cx,y0+.10,0),(4.3,.34,5.9),0x4a3024,1);box((cx,y0+.29,0),(4.1,.05,5.7),0x8f6844,1)
 def side4(hx,hz):return [(lambda u,y,o=0.:(cx+(2*u-1)*hx,y,hz+o),hx,3),(lambda u,y,o=0.:(cx-(2*u-1)*hx,y,-hz-o),hx,3),(lambda u,y,o=0.:(cx+hx+o,y,-(2*u-1)*hz),hz,4),(lambda u,y,o=0.:(cx-hx-o,y,(2*u-1)*hz),hz,4)]
 def storey(hx,hz,b0,b1,sill):                                       # 一层：朱柱、槛墙、格扇窗（窗色夜里会亮）、额枋
  for F,w,n in side4(hx,hz):
   Q=lambda a,b,l,t,c,o=0.:quad([F(a,l,o),F(b,l,o),F(b,t,o),F(a,t,o)],c,13);n=n if not far else 2
   for i in range(n):
    a,b=i/n,(i+1)/n;d=.11/w/2*1.6;Q(a,b,b0,b1,血);Q(a+d,b-d,b0+.08,b0+sill,0x7c2a1c,.03);Q(a+d,b-d,b0+sill+.08,b1-.40,窗,.03)
    if far:Q(a+d*2.6,b-d*2.6,b0+sill+.20,b1-.52,朱,.05);continue
    Q(a+d*1.8,b-d*1.8,b0+.16,b0+sill-.08,金漆,.045);Q(a+d*2.3,b-d*2.3,b0+.20,b0+sill-.12,血,.06)
    for k in range(1,6):u=a+d+(b-a-2*d)*k/6;rod(F(u,b0+sill+.08,.05),F(u,b1-.40,.05),.02,朱,13,4)
    for k in range(5):h=b0+sill+.08+(b1-b0-sill-.48)*k/4;rod(F(a+d,h,.05),F(b-d,h,.05),.024 if 0<k<4 else .04,朱 if 0<k<4 else 金漆,13,4)
    P=lambda p,q,o:F((a+b)/2+p*.30/w/2,(b0+sill+b1-.32)/2+q*.30,.05+o);disc(P,0,0,1,1,.02,金漆,8);disc(P,0,0,.7,.7,.035,朱,8)
   for i in range(n+1):
    u=i/n;rod(F(u,b0-.05),F(u,b1+.12),.12,朱,13,8 if not far else 4)
    if not far:rod(F(u,b0),F(u,b0+.12),.16,0x77736a,13,8,.14,cap=True);rod(F(u,b1-.44),F(u,b1-.36),.15,金漆,13,8,cap=True)
   Q(0,1,b1-.32,b1,0x1f4a44,.05)
   if not far:
    Q(0,1,b1-.32,b1-.26,金漆,.07);Q(0,1,b1-.06,b1,金漆,.07);m=n*3
    for k in range(m):u=(k+.5)/m;P=lambda p,q,o:F(u+p*.10/w/2,b1-.16+q*.075,.05+o);poly(P,[(-1.6,0),(0,1),(1.6,0),(0,-1)],.02,朱 if k%2 else 金漆)
    for k in range(n*2+1):                                            # 斗拱
     u=k/(n*2)
     for dd,h,ww,c in((.10,.03,.20,朱),(.26,.14,.28,金漆),(.42,.25,.34,朱)):p=F(u,b1+h,dd/2);box(p,(ww,.09,dd+.10) if F(0,0)[2]==F(1,0)[2] else (dd+.10,.09,ww),c,13)
 b0=y0+.30;b1=b0+1.72;storey(1.72,2.42,b0,b1,.55)
 e0=b1+.30;tiles4(cx,e0,2.62,3.34,1.55,2.2,.56,.55)                    # 腰檐，角翘得高
 f1=e0+.52;box((cx,f1+.04,0),(3.7,.22,5.0),梁,1);box((cx,f1+.16,0),(3.6,.05,4.9),0x8f6844,1);t0=f1+.18;t1=t0+1.42
 for F,w,n in side4(1.80,2.45):                                      # 回廊栏杆
  k=n*3 if not far else 3
  for h,r in((.08,.045),(.34,.035),(.60,.06)):rod(F(0,t0+h),F(1,t0+h),r,朱,13,5)
  for i in range(k+1):
   u=i/k;rod(F(u,t0),F(u,t0+.62),.035 if i%3 else .06,朱,13,4)
   if not far and i%3==0:ball(F(u,t0+.76),.075,金漆,6)
 storey(1.25,1.78,t0,t1,.42)
 bigroof(cx,t1+.32,2.45,2.95,1.42)
 for s in(-1,1):                                                      # 正脊两头的金鸱吻、当中一颗宝珠
  q=(cx+s*2.45*.66,t1+.32+1.42+.1,0);path([q,add(q,(s*.02,.30,0)),add(q,(-s*.16,.55,0)),add(q,(-s*.36,.60,0))],.12,金漆,13,6);tri([add(q,(s*.10,.1,.0)),add(q,(s*.34,.42,0)),add(q,(0,.42,0))],金漆,13)
 ball((cx,t1+1.98,0),.20,金漆,8);rod((cx,t1+1.7,0),(cx,t1+1.9,0),.12,金漆,13,6);rod((cx,t1+2.1,0),(cx,t1+2.55,0),.06,金漆,13,5,.01)
 lx,ly,lz=船灯
 for s in(-1,1):                                                      # 后檐两角各挂一盏大红灯
  r=.36;N=10 if not far else 6;c=(lx,ly,s*lz);path([(lx,e0+.42,s*lz),(lx,ly+r+.05,s*lz)],.035,铁色,2,4)
  V=[[(lx+r*1.05*cos(q)*cos(2*pi*i/N),ly+r*.92*sin(q),c[2]+r*1.05*cos(q)*sin(2*pi*i/N)) for i in range(N)] for q in(-1.05,-.5,0,.5,1.05)]
  for A,B in zip(V,V[1:]):
   for i in range(N):quad([A[i-1],A[i],B[i],B[i-1]],0xe0492a if i%2 else 0xc93a20,13)
  for g in(-1,1):rod((lx,ly+g*r*.78,c[2]),(lx,ly+g*(r*.78+.09),c[2]),r*.56,金漆,13,N,cap=True)
  if not far:
   for q in range(5):a=2*pi*q/5;p=(lx+.09*cos(a),ly-r*.86,c[2]+.09*sin(a));rod(p,add(p,(0,-.42,0)),.025,金漆,13,3)
船灯=(-17.62,9.72,3.36)
def aft():                                                           # 船尾：平板上的彩画和窗，挑出去的舵台，舵杆从当中穿过
 start('Legend stern gallery')
 E=lambda t,h,o=0.:(sternx(h)-o,hy(sternx(h),h),t*W(sternx(h))*full(sternx(h),h))
 Q=lambda a,b,l,t,c,o:quad([E(a,l,o),E(b,l,o),E(b,t,o),E(a,t,o)],c,13)
 for e in(-1,1):
  Q(e*.16,e*.90,4.55,6.25,血,.08);[rod(E(e*.16,h,.10),E(e*.90,h,.10),.055,金漆,13,4) for h in(4.55,6.25)]
  for i in range(3):
   a,b=.18+.24*i,.18+.24*(i+1);Q(e*(a+.03),e*(b-.03),4.80,6.0,窗,.11)
   if far:continue
   for k in range(6):t=a+.03+(b-a-.06)*k/5;rod(E(e*t,4.80,.13),E(e*t,6.0,.13),.022 if 0<k<5 else .045,金漆,13,4)
   for k in range(5):h=4.8+1.2*k/4;rod(E(e*(a+.03),h,.13),E(e*(b-.03),h,.13),.022 if 0<k<4 else .045,金漆,13,4)
  Q(e*.16,e*.90,2.75,4.25,0x1f4a44,.08);[rod(E(e*.16,h,.10),E(e*.90,h,.10),.055,金漆,13,4) for h in(2.75,4.25)]
  if not far:                                                         # 海水江崖，一轮红日
   P=lambda a,b,o:E(e*.53+a*.35,3.5+b*.72,.09+o);disc(P,0,.38,.17,.36,.02,0xd9422a,12)
   for r in range(3):
    for k in range(6-(r%2)):
     c=-.92+.36*k+.18*(r%2)+(.02);
     for q,cc in((1.,白),(.72,0x2f7a72),(.42,白)):poly(P,[(c+.21*q*cos(pi*i/6),-.80+.30*(2-r)*.62+.42*q*sin(pi*i/6)) for i in range(7)],.05+.055*r+.015*(1-q)+.0,cc)
 y=后板+up(-17.6)-.02;x0,x1=-17.35,-19.75                              # 舵台
 for e in(-1,1):
  box(((x0+x1)/2,y-.08,e*1.72),(x0-x1,.16,2.5),0x7a5636,1);box(((x0+x1)/2+.4,y-.32,e*2.6),(x0-x1+1.4,.34,.34),梁,1);box(((x0+x1)/2+.4,y-.32,e*.62),(x0-x1+1.4,.30,.26),梁,1)
  rod((x0+.05,y-.95,e*2.6),(x1+1.5,y-.40,e*2.6),.13,梁,1,5);n=2 if far else 6
  for k in range(n+1):z=.50+2.35*k/n;rod((x1+.08,y-.1,e*z),(x1+.08,y+.86,e*z),.05 if 0<k<n else .085,朱,13,5,cap=True)
  for k in range(1,2 if far else 5):a=x0+(x1-x0)*k/5;rod((a,y-.1,e*2.85),(a,y+.86,e*2.85),.05,朱,13,4)
  for h in(.42,.84):rod((x1+.08,y+h,e*.50),(x1+.08,y+h,e*2.85),.06,朱,13,5);rod((x1+.08,y+h,e*2.85),(x0-.02,y+h,e*2.85),.06,朱,13,5)
  rod((-19.35,y-.1,e*.95),(-19.35,y+2.05,e*.95),.12,梁,1,6);rod((-19.35,y+1.2,e*.95),(-18.2,y-.05,e*1.05),.08,梁,1,5)                     # 吊舵的架子，后帆的脚索也系在这儿
 rod((-19.35,y+1.95,-1.1),(-19.35,y+1.95,1.1),.15,梁,1,8,cap=True);rod((-19.35,y+1.05,-1.06),(-19.35,y+1.05,1.06),.20,0x7a5636,1,10,cap=True)
 if not far:
  for k in range(7):rod((-19.35,y+1.05,-.36+.11*k),(-19.35,y+1.05,-.27+.11*k),.25,0xb5894e,13,8)
def drum(c,r,l,t=0.):                                                # 大鼓：横搁在架子上，红桶身、花鼓皮
 a=(sin(t),0,cos(t));N=8 if far else 18;hoop=lambda q,w:[add(add(c,mul(a,q)),(w*cos(2*pi*i/N)*cos(t),w*sin(2*pi*i/N),-w*cos(2*pi*i/N)*sin(t))) for i in range(N)]
 S=[hoop(-l,r),hoop(-l*.5,r*1.13),hoop(0,r*1.17),hoop(l*.5,r*1.13),hoop(l,r)]
 for A,B in zip(S,S[1:]):
  for i in range(N):quad([A[i-1],A[i],B[i],B[i-1]],0xa82c20,13)
 for e in(-1,1):
  for f,w,cc in((.03,1.,0xe3cfa0),(.05,.55,靛),(.065,.36,朱),(.08,.16,赭)):
   if far and w in(.55,.16):continue
   o=hoop(e*(l+f*(w<1)),r*w);m=add(c,mul(a,e*(l+f)));[tri([m,o[i-1],o[i]],cc,13) for i in range(N)]
  if not far:o=hoop(e*l*.98,r*1.02);path(o+[o[0]],.05,赭,13,4)
def cur(A,B,v,p=1.25):return (A[0]+(B[0]-A[0])*v,A[1]+(B[1]-A[1])*v**p,A[2]+(B[2]-A[2])*v)
def eave(f,cx,n,w,dy,cap=None):                                       # 一边檐口：瓦当一道、檐底朱板、底下一排彩椽
 L=[f(-1+2*i/12) for i in range(13)];path(L,.07,0x3a4045,13,4);low=lambda q:q[1]+dy if cap is None else min(q[1]+dy,cap)
 for a,b in zip(L,L[1:]):quad([a,b,(cx+(b[0]-cx)*w,low(b),b[2]*w),(cx+(a[0]-cx)*w,low(a),a[2]*w)],0x5a2a1c,13)
 if not far:
  for i in range(1,n):p=f(-1+2*i/n);v=(1+w)/2;q=(cx+(p[0]-cx)*v,low(p)-.03,p[2]*v);rod(add(p,(0,-.09,0)),q,.04,绿 if i%2 else 朱,13,4)
def tiles4(cx,y,ex,ez,ix,iz,h,lift):                                  # 一圈腰檐：四坡瓦，角上翘
 E=lambda a,b:(cx+a*ex*(1+.05*(abs(a*b))**4),y+lift*(abs(a*b))**4,b*ez*(1+.05*(abs(a*b))**4));I=lambda a,b:(cx+a*ix,y+h,b*iz)
 for s in(-1,1):
  tiles(lambda u,v:cur(E(2*u-1,s),I(2*u-1,s),v),18,2,瓦);tiles(lambda u,v:cur(E(s,2*u-1),I(s,2*u-1),v),18,2,瓦)
  for t in(-1,1):path([cur(E(s,t),I(s,t),i/3) for i in range(4)],.085,脊,13,5);q=E(s,t);rod(q,add(q,(.14*s,.15,.14*t)),.07,脊,13,5,.02)
  eave(lambda q:E(q,s),cx,24,.72,-.02);eave(lambda q:E(s,q),cx,24,.72,-.02)
def bigroof(cx,y,ex,ez,h):                                           # 歇山大顶：底下一圈四坡，上头两坡、两头山花，角翘得高
 k0=.46;mx,mz=ex*.66,ez*(1-k0*.92);yy=y+h*k0
 E=lambda a,b:(cx+a*ex*(1+.05*(abs(a*b))**4),y+.52*(abs(a*b))**4,b*ez*(1+.05*(abs(a*b))**4));I=lambda a,b:(cx+a*mx,yy,b*mz);top=lambda a:(cx+a*mx,y+h+.10*a*a,0)
 for s in(-1,1):
  tiles(lambda u,v:cur(E(2*u-1,s),I(2*u-1,s),v),20,3,瓦);tiles(lambda u,v:cur(E(s,2*u-1),I(s,2*u-1),v),20,3,瓦);tiles(lambda u,v:cur(I(2*u-1,s),top(2*u-1),v,1.12),14,3,瓦)
  G=lambda a,b,o=0.:(cx+s*(mx-.12+o),yy+b,a);tri([G(-mz,0),G(mz,0),G(0,y+h-yy)],0x8a3a24,13)                                         # 山花
  if not far:disc(G,0,.36,.20,.20,.02,赭,8);disc(G,0,.36,.11,.11,.035,靛,6)
  for t in(-1,1):
   path([cur(E(s,t),I(s,t),i/4) for i in range(5)],.10,脊,13,5);path([cur(I(s,t),top(s),i/4,1.12) for i in range(5)],.095,脊,13,5);q=E(s,t);rod(q,add(q,(.20*s,.24,.20*t)),.085,脊,13,5,.02)
   if not far:                                                       # 脊上一溜小兽
    for i in range(3):p=cur(E(s,t),I(s,t),.18+.16*i);rod(add(p,(0,.08,0)),add(p,(0,.30,0)),.06,0x4c5257,13,5,.03,cap=True)
  eave(lambda q:E(q,s),cx,28,.55,0.,y+.06);eave(lambda q:E(s,q),cx,28,.55,0.,y+.06)
 rod(add(top(-1),(-.12,.06,0)),(cx,y+h+.06,0),.13,脊,13,6);rod((cx,y+h+.06,0),add(top(1),(.12,.06,0)),.13,脊,13,6)
 for s in(-1,1):q=add(top(s),(.08*s,.06,0));path([q,add(q,(.16*s,.26,0)),add(q,(.05*s,.50,0)),add(q,(-.12*s,.56,0))],.10,0x4c5257,13,6)
def gear():                                                          # 甲板上的东西：战鼓、绞碇车、铁锚、大铳、旗
 start('Legend deck gear');x=-9.75;y=后板+up(x)
 for e in(-1,1):                                                      # 一对大战鼓，搁在高台前沿
  c=(x,y+1.35,e*2.75);drum(c,.95,.62,0.)
  for a in(-1,1):
   for q in(-.42,.42):rod((c[0]+a*1.1,y-.03,c[2]+q),(c[0]+a*.72,y+1.45,c[2]+q),.09,朱,13,5)
   rod((c[0]+a*1.02,y+.3,c[2]-.5),(c[0]+a*1.02,y+.3,c[2]+.5),.07,朱,13,5);ball((c[0]+a*.72,y+1.52,c[2]-.42),.10,金漆,6);ball((c[0]+a*.72,y+1.52,c[2]+.42),.10,金漆,6)
 x=13.9;y=前板+up(x)                                                  # 绞碇车
 for e in(-1,1):box((x,y+.42,e*1.25),(.30,.94,.22),梁,1);rod((x,y+.72,e*1.3),(x,y+.72,e*1.62),.10,铁色,2,6,cap=True)
 rod((x,y+.72,-1.3),(x,y+.72,1.3),.21,0x7a5636,1,10)
 if not far:
  for k in range(9):rod((x,y+.72,-.45+.1*k),(x,y+.72,-.37+.1*k),.27,0xb5894e,13,8)
 for e in(-1,1):                                                      # 四爪铁锚，挂在船头两边
  t=shell(15.9,前板+.85,e,.30);b=add(t,(.15,-2.5,.05*e));rod(t,b,.09,铁色,2,6);rod(add(t,(0,.02,-.30*e)),t,.06,铁色,2,5)
  for k in range(4):a=k*pi/2+.5;d=(cos(a),0,sin(a));m=add(b,(d[0]*.42,.12,d[2]*.42));rod(b,m,.08,铁色,2,5);rod(m,add(b,(d[0]*.62,.62,d[2]*.62)),.075,铁色,2,5,.015)
  path([(t[0]+.13*cos(k*pi/3),t[1]+.13*sin(k*pi/3),t[2]) for k in range(7)],.035,铁色,2,4)
 for x in(11.0,12.8,14.7):                                             # 船头高台舷顶上三对佛郎机，架在铁叉上朝外
  for e in(-1,1):
   p=shell(x,前板+.80,e,-.06);q=add(p,(0,.42,0));a=add(q,(0,.02,-.75*e));b=add(q,(0,.12,1.05*e));rod(p,add(p,(0,.22,0)),.08,铁色,2,6)
   for k in(-1,1):rod(add(p,(0,.18,0)),add(q,(k*.15,.06,0)),.045,铁色,2,4)
   rod(a,b,.15,brass,2,10,.10,cap=True);rod(a,add(a,(0,.02,-.45*e)),.04,铁色,2,5,.055,cap=True)
   for k in(.10,.42,.95):c=lerp(a,b,k);rod(c,add(c,(0,.005,.09*e)),.175-.05*k,brass,2,10,cap=True)
 if not far:
  for x,z in((-6.4,5.2),(-5.6,5.3),(1.6,-5.4),(2.4,-5.4),(5.6,5.0)):y=中板+up(x);rod((x,y-.02,z),(x,y+.62,z),.31,0x7a5636,1,10,.29,cap=True);[rod((x,y+h,z),(x,y+h+.06,z),.325,铁色,2,10) for h in(.10,.46)]
  for x in(-3.4,4.6):                                                 # 藤牌、长枪架
   for e in(-1,1):
    y=中板+up(x);z=e*3.6
    for q in(-.8,.8):rod((x+q,y-.03,z),(x+q,y+1.1,z),.06,梁,1,5,cap=True)
    for h in(.35,.95):rod((x-.95,y+h,z),(x+.95,y+h,z),.05,梁,1,4)
    for k in range(7):a=x-.72+.24*k;p=(a,y,z+.05);q=(a,y+2.0,z+.02);rod(p,q,.028,朱,13,4);rod(q,add(q,(0,.34,0)),.05,0xaab0b0,2,4,.006);rod(add(q,(0,-.10,0)),q,.07,0xb8332a,13,5,.03)
 for e in(-1,1):                                                      # 高台前沿两角各一面三角蜈蚣旗：血红地、金火焰边
  x=-9.05;t0=(x,后板+up(x)+1.3,e*(span(x)+.15));t=add(t0,(0,4.6,0));rod(t0,t,.07,朱,13,6,.05);rod(t,add(t,(0,.42,0)),.09,金漆,2,5,.01)
  n=4 if far else 12;S=lambda u,v:(t[0]-.05-3.6*u,t[1]-.1-1.9*(.5+(v-.5)*(1-u*.92))-.15*u*u,t[2]+.22*sin(u*6.+e)*u**.6)
  for i in range(n):
   a,c=i/n,(i+1)/n;quad([S(a,0),S(c,0),S(c,1),S(a,1)],0x8e1d16,13)
   if not far:
    f=(a+c)/2
    for v,g in((0,1),(1,-1)):q=S(f,v);tri([S(a,v),S(c,v),(q[0]-.10,q[1]+g*.20,q[2])],金漆,13)
  if not far:
   for o in(-.03,.03):poly(lambda a,b,q:add(S(.26+a*.10,.5+b*.27),(0,0,q)),[(cos(k*pi/6),sin(k*pi/6)) for k in range(12)],o,金漆);poly(lambda a,b,q:add(S(.26+a*.10,.5+b*.27),(0,0,q)),[(.62*cos(k*pi/6),.62*sin(k*pi/6)) for k in range(12)],o*1.8,墨)
def lids():                                                          # 没装炮的那一组，炮口拿板盖上
 for g in range(4):
  start('Shutter %d 0'%g)
  for x,y in 组[g]:
   for s in(-1,1):
    P=lambda a,b,o=0.:shell(x+a,y+b-up(x)*smooth(y/4.6),s,.12+o);quad([P(-.235,-.31),P(.235,-.31),P(.235,.31),P(-.235,.31)],血,13);rod(P(0,-.31,.0),P(0,.31,.0),.035,铁色,2,4)
def fan(n,a0,a1,b0,b1,L,q0,q1):                                      # 扇骨：桅前沿的脚从 (a0,b0) 升到 (a1,b1)，每根竹长 L，仰角从 q0 度张到 q1 度
 o=[]
 for i in range(n):t=i/(n-1);a=a0+(a1-a0)*t**1.6+.35*sin(pi*t);b=b0+(b1-b0)*t;l=ip(L,t);q=radians(q0+(q1-q0)*t**1.15);o.append((round(a,3),round(b,3),round(a-l*cos(q),3),round(b+l*sin(q),3)))
 return o
帆=[fan(11,3.1,2.1,9.5,26.6,[(0,10.6),(.25,12.2),(.5,13.0),(.75,12.2),(1,9.9)],4,68),fan(9,2.9,1.7,10.4,23.6,[(0,8.6),(.25,9.9),(.5,10.4),(.75,9.5),(1,7.4)],4,66),fan(7,1.55,1.1,14.4,22.2,[(0,7.2),(.3,8.2),(.55,8.3),(.8,7.2),(1,5.4)],6,64)]
def patch_(m,i,u):                                                   # 帆布一块块拼的：底色暗血红、赭红，补过的地方浅一档
 A,B,C,D=((0x7a2218,0x8a2a1c,0xb25a28,0xc06c30),(0xa8461f,0x9a3a1c,0x7a2218,0xc27434),(0x8a2a1c,0x9c3a20,0xb86430,0x74201a))[m]
 c=A if i%3 else B
 for r0,r1,u0,u1,q in(((1,4,.30,.62,C),(5,8,.52,1.1,B),(3,6,-1,.22,D),(7,10,.12,.45,C)),((1,3,.45,1.1,D),(3,6,.18,.55,C),(5,8,.6,1.1,B)),((1,3,.2,.6,C),(3,6,.5,1.1,D)))[m]:
  if r0<=i<r1 and u0<=u<u1:c=q
 return tint(c,(1,.95,1.04,.98)[(i*2+int(u*6))%4])
def sails():                                                         # 三面扇形大硬帆，竹条从桅前一点张开，像蝠翼
 global rigs,level,sheetLead,rope28;src=(root/'rig29.py').read_text().split('# Emit the same end stations')[0]
 a='quad(pos,tone[i%4],5,j,uv)';assert a in src;src=src.replace(a,'quad(pos,patch_(m,i,(k+.5)/n),5,j,uv)');rope28=0xb5894e
 exec(compile(src,'rig29.py','exec'),globals())
 rigs=[(0.,38.6,帆[0]),(11.5,32.6,帆[1]),(-11.5,28.9,帆[2])];deckh=lambda x:后板 if x<后沿 else 前板 if x>前沿 else 中板;level=lambda x:deckh(x)+up(x)
 帆脚=((-8.75,后板+up(-8.75)+1.12,.58),(4.6,中板+up(4.6)+1.12,.58),(-19.35,后板+up(-17.6)+1.98,.58));sheetLead=lambda m:帆脚[m]
 def rail_(x,d,s,o):fl=后板 if x<-8.2 else 中板;x=min(-8.98,x) if x<-8.2 else x;return (x,fl+1.36+up(x),s*(span(x)+1.32*.17-.03))
 g=globals();舷=g['side'];g.update(side=rail_);battenRig();g['side']=舷
 start('Legend bitts')
 for x,y,z in 帆脚[:2]:                                              # 系帆脚索的桩
  h=level(x);box((x,h+.05,z),(.55,.28,.55),梁,1);rod((x,h+.19,z),(x,y+.06,z),.15,梁,1,6,cap=True);rod((x-.31,y-.3,z),(x+.31,y-.3,z),.075,梁,1,5,cap=True)
 for m in(0.,11.5,-11.5):                                             # 桅座
  y=level(m)
  for e in(-1,1):box((m,y+.55,e*.46),(.62,1.24,.20),梁,1)
  for h in(.35,.90):rod((m,y+h,-.62),(m,y+h,.62),.08,铁色,2,6,cap=True)
  box((m,y+.04,0),(1.4,.30,1.5),0x7a5636,1);rod((m+1.26,y-.05,.33),(m+1.26,y+.92,.33),.12,梁,1,6,cap=True)
def seal():                                                          # 船身的封皮：断开时的断面、挡船舱里的水都照它。比外板缩进一点，到腰部甲板为止
 N,K=28,9;o=[]
 def P(i,j,s):x,y,z=skin(i/N,j/K,中板-.15);return x*.985,y,s*z*.965
 def q(a,b,c,d):v=(a,b,c,d);o.extend(v[k] for k in(0,1,2,2,3,0))
 for i in range(N):
  for j in range(K):
   q(P(i,j,1),P(i+1,j,1),P(i+1,j+1,1),P(i,j+1,1));q(P(i,j+1,-1),P(i+1,j+1,-1),P(i+1,j,-1),P(i,j,-1))
  q(P(i,0,-1),P(i+1,0,-1),P(i+1,0,1),P(i,0,1));q(P(i,K,1),P(i+1,K,1),P(i+1,K,-1),P(i,K,-1))
 for j in range(K):q(P(0,j,-1),P(0,j,1),P(0,j+1,1),P(0,j+1,-1));q(P(N,j+1,-1),P(N,j+1,1),P(N,j,1),P(N,j,-1))
 return o
def deck():                                                          # 接舷时人站哪儿：腰部甲板连着两边战廊，船头船尾两段高台。每站（x 从 -18 到 18）甲板高、能站到多靠外、舷顶高，单位百分之一
 o=[]
 for k in range(37):
  x=k-18
  if x<-12 or x>16:o.append((0,0,0));continue
  if x<后沿:h,w,t=后板,span(x)-.5,后板+1.32
  elif x<前沿:h,w,t=中板,span(x)-.5,中板+1.32
  else:h,w,t=前板,W(x)*full(x,前板)-.45,前板+.80
  o.append((round((h+up(x))*100),round(w*100),round((t+up(x))*100)))
 return o
def build():
 hull();eyes();guns();wing();decks();prow();tower();aft();gear();lids();sails()
