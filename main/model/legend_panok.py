"""板屋船：龟船的老大哥，没有龟背。平底厚板船身，方头方尾；桨手在底下，上头整整高出一层：一圈兽面高墙围着敞开的战斗甲板，正中一座两层黑瓦将台。
骨架是 28 型（福船），和 legend_turtle.py 一个造法：炮位、双桅的桅位照旧，船身、舷墙、甲板、将台、帆全是这里新造的。"""
船=dict(底='junk',舵='Caravel 03',断桅=1,藏=1,      # 底船上只留炮、舵和换得上的那几面帆
 去=('Caravel 0','Caravel Fuchuan','Caravel Stem','Caravel Standing','Caravel Bamboo','Caravel Battened','Caravel Sheet spans','Caravel Shutter','Caravel Rebates','Caravel Clad','Armor','Ports'),
 桨=dict(型=16,距=2.05,中=-.6,高=1.22,宽=5.64,收=(.0055,.3),翘=(.85/8.6**2,.6,7)),
 灯=(-19.2,5.98,2.75),
 像座=(17.6,6.34),
)
松,松深,梁,朱,靛,绿,赭,墨,白,瓦,脊=0x84562f,0x573720,0x6a4223,0x9c2f20,0x20477f,0x2b6b58,0xc9923c,0x14100d,0xe8dfca,0x2b3035,0x8f8d86
import bisect
宽=[(-17.6,4.05),(-14.5,4.62),(-11,5.02),(-7,5.32),(-3,5.50),(0,5.53),(2,5.47),(6,5.24),(9,4.98),(12,4.70),(14.5,4.46),(16.4,4.24)]
def ip(t,x):
 if x<=t[0][0]:return t[0][1]
 if x>=t[-1][0]:return t[-1][1]
 k=bisect.bisect([a for a,_ in t],x)-1;(a,p),(b,q)=t[k],t[k+1];u=(x-a)/(b-a);return p+(q-p)*u
def W(x):return .5*ip(宽,x)+.25*(ip(宽,x-.9)+ip(宽,x+.9))      # 炮层的墙离中线多远
def up(x):return .85*max(0.,(abs(x-.6)-7)/8.6)**2                  # 两头翘起
底,架,炮顶,板,墙顶=-2.75,1.55,3.06,3.62,5.06                          # 船底、舷架、炮层顶、战斗甲板、兽面墙顶
挑=.32                                                              # 兽面墙比炮层探出去多少
尾,头=-17.1,16.1
def floor(x):return 底+1.35*max(0.,(abs(x-.4)-8.5)/6.6)**2
def ends(y):t=(y-底)/(架-底);return -14.7-2.2*t,13.4+2.45*t         # 船头船尾都是斜的平板
def skin(u,k):                                                       # 船身：u 船尾到船头，k 船底到舷架
 a,b=ends(底+(架-底)*k);x=a+(b-a)*u;f=floor(x);y=f+(架+up(x)-f)*k
 return x,y,W(x)*(.64+.33*k**.66)
def at(x,y,s,d=0.):return (x,y+up(x),s*(W(x)+d))
def poly(P,L,o,c,m=13):                                              # 面上一块多边形，从当中撒开
 n=len(L);C=P(sum(a for a,_ in L)/n,sum(b for _,b in L)/n,o);Q=[P(a,b,o) for a,b in L]
 for i in range(n):tri([C,Q[i-1],Q[i]],c,m)
def disc(P,a,b,r,q,o,c,n=8):poly(P,[(a+r*cos(2*pi*i/n),b+q*sin(2*pi*i/n)) for i in range(n)],o,c)
脸=[(朱,靛,0x6fa6c8,白,赭),(靛,0xb8431f,赭,0xe0c27a,朱),(朱,绿,0x7fb08c,0xe6d6a8,靛),(靛,0x8c2b1d,0xd9763a,白,绿)]      # 地、鬃、里鬃、脸、眉
def beast(P,k,l=0.):                                                 # 一张兽面：a、b 从 -1 到 1，o 往外
 g,m,i_,h,e=脸[k%4]
 if far:
  Q=lambda L,o,c:quad([P(a,b,l+o) for a,b in L],c,13)
  Q([(-.95,0),(0,-.95),(.95,0),(0,.95)],.02,m);Q([(-.66,-.66),(.66,-.66),(.66,.66),(-.66,.66)],.035,m);Q([(-.60,.42),(.60,.42),(.50,-.70),(-.50,-.70)],.06,h);Q([(-.44,-.30),(.44,-.30),(.34,-.60),(-.34,-.60)],.09,0x5a0f10);tri([P(-.24,-.12,l+.10),P(.24,-.12,l+.10),P(0,.26,l+.10)],e,13)
  for s in(-1,1):Q([(s*.06,.16),(s*.62,.50),(s*.70,.34),(s*.14,.02)],.09,e);tri([P(s*.16,.0,l+.10),P(s*.50,.0,l+.10),P(s*.46,.24,l+.10)],墨,13);tri([P(s*.42,-.28,l+.11),P(s*.22,-.28,l+.11),P(s*.32,-.56,l+.11)],白,13);tri([P(s*.40,.52,l+.05),P(s*.62,.40,l+.05),P(s*.88,.95,l+.05)],赭,13)
  return
 star=lambda n,r,q,o,c:poly(P,[((r if t%2 else q)*cos(pi*t/n),(r if t%2 else q)*sin(pi*t/n)+.02) for t in range(2*n)],o,c)
 star(13,.97,.76,l+.02,m);star(13,.83,.66,l+.035,i_)
 poly(P,[(-.60,.38),(-.34,.60),(0,.50),(.34,.60),(.60,.38),(.68,-.08),(.56,-.60),(.26,-.80),(-.26,-.80),(-.56,-.60),(-.68,-.08)],l+.05,h)
 poly(P,[(-.57,-.20),(0,-.26),(.57,-.20),(.47,-.56),(.2,-.70),(-.2,-.70),(-.47,-.56)],l+.07,0x561012);poly(P,[(-.24,-.52),(0,-.44),(.24,-.52),(.16,-.67),(-.16,-.67)],l+.085,0xc23a2a)
 for t in range(6):a=-.36+.12*t;quad([P(a+.012,-.225,l+.09),P(a+.108,-.225,l+.09),P(a+.095,-.35,l+.10),P(a+.025,-.35,l+.10)],白,13)
 for s in(-1,1):
  tri([P(s*.38,-.21,l+.09),P(s*.55,-.21,l+.09),P(s*.50,-.58,l+.12)],白,13);tri([P(s*.24,-.68,l+.09),P(s*.36,-.64,l+.09),P(s*.31,-.42,l+.11)],白,13)
  poly(P,[(s*.36,.55),(s*.58,.42),(s*.70,.62),(s*.90,.96),(s*.60,.80)],l+.055,赭)                                                   # 角
  poly(P,[(s*.07,.20),(s*.16,.42),(s*.46,.56),(s*.72,.50),(s*.50,.36),(s*.24,.24)],l+.085,e)                                     # 眉
  disc(P,s*.33,.12,.21,.18,l+.07,墨);disc(P,s*.33,.12,.18,.15,l+.09,白);disc(P,s*.30,.11,.10,.10,l+.105,0xd98a2a,6);disc(P,s*.30,.11,.05,.055,l+.12,墨,6)
  disc(P,s*.60,-.14,.09,.09,l+.07,e,6)
 poly(P,[(-.11,.20),(.11,.20),(.15,-.02),(.25,-.10),(.12,-.21),(-.12,-.21),(-.25,-.10),(-.15,-.02)],l+.13,e)
 for s in(-1,1):disc(P,s*.12,-.12,.045,.04,l+.145,墨,5)
def hull():
 start('Legend shell');N=11 if far else 32;K=4 if far else 9
 for s in(-1,1):
  for j in range(K):
   lap=.0 if far else .06
   for i in range(N):
    u,v=i/N,(i+1)/N;a,b=j/K,(j+1)/K
    P=[skin(u,a),skin(v,a),skin(v,b),skin(u,b)];q=[(x,y,s*(z+(lap if k<2 else 0.))) for k,(x,y,z) in enumerate(P)]
    quad(q,tint(松深 if P[2][1]<.10 else 松,(1,.90,1.07,.84)[(j*3+(i+2*j)//5)%4]),1)
    if lap:quad([(P[0][0],P[0][1],s*P[0][2]),(P[1][0],P[1][1],s*P[1][2]),q[1],q[0]],tint(松深,.7),1)
 for i in range(N):
  A,B=skin(i/N,0),skin((i+1)/N,0);quad([(A[0],A[1],-A[2]),(B[0],B[1],-B[2]),(B[0],B[1],B[2]),(A[0],A[1],A[2])],松深,1)
 for u,g in((0.,-1),(1.,1)):                                          # 两头的平板：横厚板，四边一圈大料，当中两道竖梁
  E=lambda t,k,o=0.:(lambda q:(q[0]+g*o,q[1]-o*.3,q[2]*t))(skin(u,k));R=3 if far else 8
  for j in range(R):
   for i in range(4):
    a,b=-1+i/2,-.5+i/2;d=0. if far else .05*(j%2);quad([E(a,j/R,d),E(b,j/R,d),E(b,(j+1)/R,d),E(a,(j+1)/R,d)],tint(松,(1,.88,1.06,.93)[(j*3+i//2)%4]),1)
  for t in(-.985,.985,-.34,.34):path([E(t,k/5,.03) for k in range(6)],.24 if abs(t)>.9 else .13,梁,1,5)
  for k in((.36,.68) if g<0 else (.22,.44)):rod(E(-1,k,.06),E(1,k,.06),.12,梁,1,5)
  if not far:
   for t in(-.985,.985,-.34,.34):
    for k in((.2,.36,.52,.68,.84) if g<0 else (.22,.44,.58,.72,.86)):p=E(t,k,.24 if abs(t)>.9 else .13);rod(p,add(p,(g*.07,0,0)),.075,iron,2,6,.05,cap=True)
 if True:                                                            # 船头正中一面大兽面，劈浪的那张脸
  g=lambda a,b,o=0.:(lambda q:(q[0]+.16+o,q[1]-o*.3,q[2]*a*.335))(skin(1.,.715+b*.245));quad([g(-1,-1),g(1,-1),g(1,1),g(-1,1)],朱,13);beast(lambda a,b,o:g(a*.76,b*.97,o*2.),0)
  for a in(-1,1):rod(g(a*.86,-1,.03),g(a*.86,1,.03),.05,赭,13,4)
 for k,r in((.50,.10),(.985,.16)):                                    # 护舷木
  for s in(-1,1):path([(x,y,s*(z+.05)) for x,y,z in (skin(i/N,k) for i in range(N+1))],r,梁,1,5)
def rowers():                                                        # 桨舱：舷架底下一排桨口，每支桨一个，两边一根短柱
 start('Legend oar ports')
 for m in range(16):
  x=(m-7.5)*2.05-.6
  for s in(-1,1):
   def P(a,b,o=0.):
    y=.98+b*.33+up(a);A,B=ends(y-up(a));t=(a-A)/(B-A);k=(y-floor(a))/(架+up(a)-floor(a));q=skin(min(1,max(0,t)),min(1,k));return a,y,s*(q[2]+.07+o)
   if x+.62>skin(1,.85)[0]-.2 or x-.62<skin(0,.85)[0]+.2:continue
   quad([P(x-.60,-1),P(x+.60,-1),P(x+.60,1),P(x-.60,1)],墨,0)
   if far:continue
   for b in(-1,1):rod(P(x-.62,b,.02),P(x+.62,b,.02),.06,梁,1,4)
   for a in(-.62,.62):rod(P(x+a,-1.1,.02),P(x+a,1.5,.02),.075,梁,1,4)
def frame():                                                         # 舷架：横梁一根根探出去，桨从它底下伸出来；上头一道大料托着炮层
 start('Legend outrigger');n=10 if far else 24
 for s in(-1,1):
  X=[尾+(头-尾)*i/n for i in range(n+1)]
  for a,b in zip(X,X[1:]):
   F=lambda x,y,d:(x,y+up(x),s*(W(x)+d))
   for A,B,c in(((架-.02,-1.3),(架-.02,.20),松深),((架-.02,.20),(架+.32,.20),梁),((架+.32,.20),(架+.32,-.1),tint(梁,1.2))):quad([F(a,*A),F(b,*A),F(b,*B),F(a,*B)],c,1)
  for i in range(n+1):
   if far and i%2:continue
   x=尾+.35+(头-尾-.7)*i/n;box((x,架+up(x)-.10,s*(W(x)-.12)),(.26,.24,1.0),tint(松,.86),0)
 for x,g in((尾,-1),(头,1)):
  z=W(x)+.55;box((x+g*.02,架+.15+up(x),0),(.40,.38,2*z),梁,1)
  for s in(-1,1):box((x+g*.02,架+.15+up(x),s*(z+.012)),(.28,.26,.03),朱,13)
窗=sorted((x,y) for x,y in 炮窗)
def gundeck():                                                       # 炮层：一排窄炮口，框是朱的；没炮的地方是厚板和关着的小窗
 start('Legend gun wall');lo,hi=架+.30,炮顶;h=.235;v=.33
 G=[x for x,_ in 窗];cut=[G[0]-.42]+[(a+b)/2 for a,b in zip(G,G[1:])]+[G[-1]+.42];X=[尾+(cut[0]-尾)*i/9 for i in range(9)]+cut+[cut[-1]+(头-cut[-1])*(i+1)/5 for i in range(5)]
 for s in(-1,1):
  def pan(a,b,l,t,c,m=1,d=0.):quad([at(a,l,s,d),at(b,l,s,d),at(b,t,s,d),at(a,t,s,d)],c,m)
  for i,(a,b) in enumerate(zip(X,X[1:])):
   g=next((q for q in 窗 if a<q[0]<b),None);c=tint(松,(1,.90,1.06)[i%3])
   if g:
    x,y=g;y-=up(x);l,r=x-h,x+h;pan(a,l,lo,hi,c);pan(r,b,lo,hi,c);pan(l,r,lo,y-v,c);pan(l,r,y+v,hi,c)
    I=lambda q:(q[0],q[1],q[2]-s*.40);C=[(l,y-v),(r,y-v),(r,y+v),(l,y+v)]
    for k in range(4):A,B=at(*C[k-1],s),at(*C[k],s);quad([A,B,I(B),I(A)],松深,0)
    if not far:
     for t in(y-v-.05,y+v+.05):pan(a+.01,b-.01,t-.055,t+.055,朱,13,.03)
     for t in(l-.03,r+.03):pan(t-.03,t+.03,y-v,y+v,朱,13,.03)
   elif far:pan(a,b,lo,hi,c)
   else:
    m=(a+b)/2;w=min(.40,(b-a)*.3);t=(hi-lo)/4
    for j in range(4):pan(a,b,lo+t*j,lo+t*(j+1),tint(松,(1,.88,1.06,.94)[(i+j*3)%4]))
    for j in(1,2,3):pan(a,b,lo+t*j-.014,lo+t*j+.014,松深,1,.012)
    pan(m-w-.09,m+w+.09,2.06,2.86,梁,1,.03);pan(m-w,m+w,2.15,2.77,tint(松,1.2),1,.05);pan(m-w,m+w,2.44,2.48,松深,1,.065)
    for e in(-1,1):p=at(m+e*w*.6,2.62,s,.05);rod(p,add(p,(0,0,s*.05)),.05,iron,2,5,cap=True)
   if not(cut[0]<=a<cut[-1]) or (not far and cut.index(a)%4==0):rod(at(a,lo,s,.05),at(a,hi,s,.05),.10,梁,1,4)
 n=6 if far else 14                                                    # 里头挡一道黑，免得从炮口看穿
 for s in(-1,1):
  for i in range(n):a,b=尾+.5+(头-尾-1.)*i/n,尾+.5+(头-尾-1.)*(i+1)/n;quad([at(a,架+.1,s,-1.35),at(b,架+.1,s,-1.35),at(b,板-.2,s,-1.35),at(a,板-.2,s,-1.35)],墨,0)
 for x,g in((尾,-1),(头,1)):
  z=W(x);n=4 if far else 10;y=up(x)
  for i in range(n):a,b=-z+2*z*i/n,-z+2*z*(i+1)/n;quad([(x,lo+y,a),(x,lo+y,b),(x,hi+y,b),(x,hi+y,a)],tint(松,(1,.88,1.06)[i%3]),1)
  for e in((-2.5,0.,2.5) if g>0 else (-2.3,2.3)):                       # 船头三门，船尾两门
   c=(x,2.42+y,e);S=[(-.40,-.40),(.40,-.40),(.40,.40),(-.40,.40)]
   quad([(x+g*.03,c[1]+b,e+a) for a,b in S],墨,0)
   for k in range(4):p,q=S[k-1],S[k];rod((x+g*.05,c[1]+p[1],e+p[0]),(x+g*.05,c[1]+q[1],e+q[0]),.085,朱,13,4)
   rod((x-g*.1,c[1],e),(x+g*.95,c[1]+.05,e),.21,brass,2,10,.155,cap=True)
   for q in(.35,.86):rod((x+g*q,c[1]+.02,e),(x+g*(q+.09),c[1]+.03,e),.225 if q<.5 else .20,brass,2,10,cap=True)
面数=18
def beasts():                                                        # 兽面高墙：比炮层挑出去一截，四面一圈，一格一张脸
 start('Legend beast wall');lo,hi=炮顶,墙顶;f0,f1=炮顶+.25,墙顶-.13;L,R=尾-挑,头+挑;w=(R-L)/面数
 for s in(-1,1):
  F=lambda x,y,o=0.:(x,y+up(x),s*(W(x)+挑+o))
  for i in range(面数):
   a,b=L+w*i,L+w*(i+1);m=(a+b)/2;k=(i if s>0 else i+1)
   quad([F(a,lo,-挑),F(b,lo,-挑),F(b,lo,.0),F(a,lo,.0)],tint(松深,.8),1)                                                              # 挑出去的底
   quad([F(a,f0),F(b,f0),F(b,f1),F(a,f1)],脸[k%4][0],13);beast(lambda u,v,o:F(m+u*(w/2-.13),(f0+f1)/2+v*(f1-f0)/2*.98,o),k)
   for y0,y1,d,c in((lo,f0,.07,梁),(f1,hi,.07,梁)):                                                                               # 上下两道大料
    quad([F(a,y0,d),F(b,y0,d),F(b,y1,d),F(a,y1,d)],tint(c,(1,.93)[i%2]),1);quad([F(a,y1,d),F(b,y1,d),F(b,y1,0),F(a,y1,0)],tint(c,1.2),1);quad([F(a,y0,0),F(b,y0,0),F(b,y0,d),F(a,y0,d)],tint(c,.6),1)
   quad([F(a,板-.05,-.16),F(b,板-.05,-.16),F(b,hi,-.16),F(a,hi,-.16)],tint(松,(1,.9,1.05)[i%3]),1);quad([F(a,hi,-.16),F(b,hi,-.16),F(b,hi,0),F(a,hi,0)],tint(梁,1.2),1)      # 里头这面、墙头
   if not far:quad([F(a,(板+hi)/2,-.2),F(b,(板+hi)/2,-.2),F(b,(板+hi)/2+.14,-.2),F(a,(板+hi)/2+.14,-.2)],梁,1)
   if i:stud(F,a,s,lo,hi)
   if i%2==0 and i:                                                                                                                # 墙头上的木桩，系帆索、插令旗都在这儿
    p=F(a,hi,-.04);q=add(p,(0,.42,0));rod(p,q,.16,梁,1,4,cap=True);rod(q,add(q,(0,.09,0)),.18,朱,13,4,.10,cap=True)
   if not far:                                                                                                                     # 横梁头从大料里探出来，头上一朵花
    c=F(m,lo+.135,.20);box(c,(.26,.20,.34),梁,1);box(add(c,(0,0,s*.175)),(.20,.15,.02),朱,13);box(add(c,(0,0,s*.19)),(.09,.08,.02),赭,13)
 for x,g in((L,-1),(R,1)):                                             # 船头船尾两面
  z=W(x)+挑;n=5;y=up(x);v=2*z/n;x0=尾 if g<0 else 头
  F=lambda t,h,o=0.:(x+g*o,h+y,t*g)
  quad([(x0,lo+y,-z),(x0,lo+y,z),(x,lo+y,z),(x,lo+y,-z)],tint(松深,.8),1)
  for i in range(n):
   a,b=-z+v*i,-z+v*(i+1);m=(a+b)/2;k=i+(0 if g>0 else 1)
   quad([F(a,f0),F(b,f0),F(b,f1),F(a,f1)],脸[k%4][0],13);beast(lambda u,q,o:F(m+u*(v/2-.13),(f0+f1)/2+q*(f1-f0)/2*.98,o),k)
   quad([F(a,板-.05,-.16),F(b,板-.05,-.16),F(b,hi,-.16),F(a,hi,-.16)],tint(松,(1,.9,1.05)[i%3]),1)
   if i:quad([F(a-.10,f0,.10),F(a+.10,f0,.10),F(a+.10,f1,.10),F(a-.10,f1,.10)],梁,1);[quad([F(a+e*.10,f0,0),F(a+e*.10,f0,.10),F(a+e*.10,f1,.10),F(a+e*.10,f1,0)],tint(梁,.7),1) for e in(-1,1)]
  for y0,y1 in((lo,f0),(f1,hi)):                                      # 两头的大料穿出墙角
   box((x,(y0+y1)/2+y,0),(.36,y1-y0+.02,2*z+.9),梁,1)
   for s in(-1,1):box((x,(y0+y1)/2+y,s*(z+.455)),(.26,(y1-y0)*.7,.02),朱,13)
  for s in(-1,1):box((x-g*.02,(lo+hi)/2+.12+y,s*(z-.02)),(.40,hi-lo+.45,.40),梁,1);box((x-g*.02,hi+.40+y,s*(z-.02)),(.48,.10,.48),朱,13)
  for t in(-.55,.55) if g>0 else (-.62,.62):p=F(t*z,hi,-.05);q=add(p,(0,.55,0));rod(p,q,.19,梁,1,4,cap=True);rod(q,add(q,(0,.09,0)),.21,朱,13,4,.12,cap=True)
def stud(F,x,s,lo,hi):                                               # 两张兽面之间的立柱
 e=d=.10;quad([F(x-e,lo,d),F(x+e,lo,d),F(x+e,hi,d),F(x-e,hi,d)],梁,1)
 for g in(-1,1):quad([F(x+g*e,lo,0),F(x+g*e,lo,d),F(x+g*e,hi,d),F(x+g*e,hi,0)],tint(梁,.7),1)
 if not far:
  for y in(lo+.42,hi-.28):p=F(x,y,d-.01);rod(p,add(p,(0,0,s*.06)),.055,iron,2,5,.035,cap=True)
def prow():                                                          # 船首像的座：一根大方木从甲板压着墙头挑出去，头上包铁。像座写在开头的 船 里，两边一起改
 start('Legend prow beam');X,Y=船座;x0=14.3;b=板+up(x0)
 beam([(x0-.5,Y-.36,0),(16.2,Y-.24,0),(X-.45,Y-.23,0),(X-.12,Y-.20,0),(X,Y-.16,0)],[.34,.34,.34,.32,.28],[.24,.24,.23,.18,.13],梁,1,tint(梁,1.25))
 for x in(16.12,16.72):box((x,Y-.24,0),(.13,.54,.76),iron,2)
 box((X+.012,Y-.16,0),(.03,.18,.42),朱,13)
 for e in(-1,1):                                                      # 后头压在一副夹柱上，柱间一根横闩
  h=Y+.18-b;box((x0,b+h/2-.03,e*.50),(.36,h+.06,.30),梁,1);box((x0,b+h+.04,e*.50),(.44,.10,.38),朱,13);tri([(x0-.18,b+.02,e*.5),(x0-.95,b+.02,e*.5),(x0-.18,b+1.1,e*.5)],tint(梁,.8),1)
 rod((x0,Y-.72,-.74),(x0,Y-.72,.74),.13,梁,1,6,cap=True)
船座=(17.6,6.34)
def topdeck():                                                       # 敞着的战斗甲板
 start('Legend fighting deck');n=12 if far else 34;k=4 if far else 14;L,R=尾-挑+.1,头+挑-.1
 for i in range(n):
  a,b=L+(R-L)*i/n,L+(R-L)*(i+1)/n
  for j in range(k):
   t,u=-1+2*j/k,-1+2*(j+1)/k;P=lambda x,q:(x,板+up(x),q*(W(x)+挑-.12));quad([P(a,t),P(b,t),P(b,u),P(a,u)],tint(0xa67a48,(1,.90,1.05,.95,1.02)[(j*3+(i+j)//5)%5]),1)
 if far:return
 for j in range(1,k):                                                 # 板缝
  t=-1+2*j/k;w=.016;X=[L+(R-L)*i/9 for i in range(10)]
  for a,b in zip(X,X[1:]):quad([(a,板+up(a)+.03,t*(W(a)+.2)-w),(b,板+up(b)+.03,t*(W(b)+.2)-w),(b,板+up(b)+.03,t*(W(b)+.2)+w),(a,板+up(a)+.03,t*(W(a)+.2)+w)],0x5e4023,1)
 for x in(-13.0,-9.4,-6.0,7.9):                                         # 舱口格栅
  y=板+up(x);box((x,y+.05,0),(1.5,.26,1.7),梁,1);box((x,y+.19,0),(1.26,.06,1.46),墨,0)
  for q in range(5):box((x-.5+.25*q,y+.235,0),(.07,.08,1.5),松,1)
  for q in range(6):box((x,y+.225,-.6+.24*q),(1.3,.08,.06),松,1)
def rack(x,z,n):                                                     # 一架三叉戟和长枪
 y=板+up(x)
 for e in(-1,1):rod((x+e*.62,y,z),(x+e*.62,y+1.15,z),.06,梁,1,5,cap=True)
 for h in(.35,1.0):rod((x-.72,y+h,z),(x+.72,y+h,z),.05,梁,1,4)
 for k in range(n):
  a=x-.52+1.04*k/(n-1);p=(a,y+.02,z+.06);q=(a+.02,y+2.35,z+.02);rod(p,q,.03,朱,13,4);rod(q,add(q,(0,.36,0)),.05,0xaab0b0,2,4,.006)
  if k%2:
   for e in(-1,1):rod(add(q,(0,.05,0)),add(q,(e*.13,.12,0)),.022,0xaab0b0,2,3);rod(add(q,(e*.13,.12,0)),add(q,(e*.13,.32,0)),.03,0xaab0b0,2,4,.005)
  rod(add(q,(0,-.10,0)),add(q,(0,.0,0)),.075,0xb8332a,13,5,.04)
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
def tower():                                                         # 将台：石青基座、朱柱格扇的底层，一圈黑瓦腰檐，上头带栏杆的敞厅，再一顶翘角大瓦顶
 start('Legend command tower');cx=2.8;y0=板+up(cx)
 box((cx,y0+.05,0),(5.2,.26,5.2),0x6f7470,13);box((cx,y0+.20,0),(4.9,.05,4.9),0x8d918a,13)
 b0,b1=y0+.2,y0+2.35;hx,hz=2.0,2.0
 def side4(hx,hz):return [lambda u,y,o=0.:(cx+(2*u-1)*hx,y,hz+o),lambda u,y,o=0.:(cx-(2*u-1)*hx,y,-hz-o),lambda u,y,o=0.:(cx+hx+o,y,-(2*u-1)*hz),lambda u,y,o=0.:(cx-hx-o,y,(2*u-1)*hz)]      # 四面墙：p(u,y,o)
 for q,F in enumerate(side4(hx,hz)):
  Q=lambda a,b,l,t,c,o=0.:quad([F(a,l,o),F(b,l,o),F(b,t,o),F(a,t,o)],c,13)
  for i in range(3):
   a,b=i/3,(i+1)/3
   if i==1 and q<2:continue                                           # 两侧当中一间敞着门
   Q(a,b,b0,b1,tint(绿,.62));Q(a+.035,b-.035,b0+.12,b0+.55,0x7a4a28,.03)
   if far:Q(a+.04,b-.04,b0+.65,b1-.45,0xcdb98a,.03);continue
   Q(a+.035,b-.035,b0+.62,b1-.42,0xd9c698,.03)
   for k in range(1,6):u=a+.035+(b-a-.07)*k/6;Q(u-.004,u+.004,b0+.62,b1-.42,绿,.05)
   for k in range(1,6):y=b0+.62+(b1-b0-1.04)*k/6;Q(a+.035,b-.035,y-.018,y+.018,绿,.055)
   u=(a+b)/2;Q(u-.012,u+.012,b0+.1,b1-.40,朱,.07)
  for i in range(4):
   u=i/3;rod(F(u,b0-.05),F(u,b1+.1),.125,朱,13,8 if not far else 4)
   if not far:rod(F(u,b0-.02),F(u,b0+.12),.18,0x9a9d94,13,8,.15,cap=True)
  Q(0,1,b1-.34,b1,靛,.06)
  if not far:
   Q(0,1,b1-.34,b1-.28,朱,.08);Q(0,1,b1-.06,b1,赭,.08)
   for k in range(9):u=(k+.5)/9;P=lambda a,b,o:F(u+a*.10/hx/2,b1-.17+b*.10,.06+o);disc(P,0,0,1,1,.02,(白,赭,朱)[k%3],6);disc(P,0,0,.45,.45,.035,墨,5)
 if not far:                                                         # 门里一扇日月五峰屏
  box((cx,b0+.95,0),(2.4,1.5,.08),朱,13)
  for e in(-1,1):
   box((cx,b0+.98,e*.05),(2.15,1.25,.04),靛,13);disc(lambda a,b,o:(cx+a,b0+1.32+b,e*(.065+o)),0,0,.20,.20,.01,0xd9422a,10)
   for k in(-1,0,1):poly(lambda a,b,o:(cx+a,b0+.98+b,e*(.065+o)),[(k*.6-.42,-.6),(k*.6,.18-.14*abs(k)),(k*.6+.42,-.6)],.02+.02*(k%2),绿 if k%2 else 0x4f8f78)
 e0=b1+.12;tiles4(cx,e0,2.72,2.86,1.95,1.95,.62,.26)                   # 腰檐
 f1=e0+.62;hx2=hz2=2.05
 box((cx,f1+.06,0),(2*hx2+.3,.16,2*hz2+.3),梁,1);box((cx,f1+.15,0),(2*hx2+.1,.04,2*hz2+.1),0xa67a48,1)
 t0,t1=f1+.16,f1+2.05;px=pz=1.62
 for F in side4(hx2+.02,hz2+.02):                                     # 栏杆：朱栏、绿花板
  n=6 if not far else 3
  for h,r in((.10,.05),(.40,.04),(.72,.065)):rod(F(0,t0+h),F(1,t0+h),r,朱,13,5)
  quad([F(0,t0+.12),F(1,t0+.12),F(1,t0+.38),F(0,t0+.38)],绿,13)
  for i in range(n+1):
   u=i/n;rod(F(u,t0),F(u,t0+.82),.055,朱,13,5)
   if not far:rod(F(u,t0+.82),F(u,t0+.93),.085,赭,13,6,.03,cap=True)
   if i<n and not far:m=u+.5/n;P=lambda a,b,o:F(m+a*.16/hx2/2,t0+.25+b*.10,o);disc(P,0,0,1,1,.02,赭,6);disc(P,0,0,.5,.5,.035,朱,5)
 for q,F in enumerate(side4(px,pz)):                                   # 上层敞厅的柱、额枋、斗拱
  Q=lambda a,b,l,t,c,o=0.:quad([F(a,l,o),F(b,l,o),F(b,t,o),F(a,t,o)],c,13)
  for i in range(4):rod(F(i/3,t0-.05),F(i/3,t1),.11,朱,13,8 if not far else 4)
  Q(0,1,t1-.36,t1-.02,绿,.03);Q(0,1,t1-.36,t1-.02,tint(绿,.6),-.03)
  if far:continue
  Q(0,1,t1-.36,t1-.30,朱,.05);Q(0,1,t1-.08,t1-.02,赭,.05)
  for i in range(3):                                                 # 柱间的花牙子
   for e in(0,1):u=(i+e)/3;d=(1-2*e)*.09;tri([F(u,t1-.36),F(u+d,t1-.36),F(u,t1-.66)],靛,13);tri([F(u+d*.1,t1-.37,.02),F(u+d*.75,t1-.37,.02),F(u+d*.1,t1-.58,.02)],赭,13)
  for k in range(7):                                                  # 斗拱：一层层挑出来托着檐
   for d,h,w,c in((.10,-.02,.22,靛),(.24,.10,.30,朱),(.40,.22,.36,绿)):p=F(k/6,t1+h,d/2);box(p,(w,.10,d+.12) if q<2 else (d+.12,.10,w),c,13)
 if not far:                                                         # 上层里头的将座
  box((cx,t0+.09,0),(1.5,.28,1.3),0x7a4a28,13);box((cx-.15,t0+.50,0),(.62,.12,.72),朱,13);box((cx-.45,t0+.85,0),(.10,.85,.72),朱,13);box((cx-.395,t0+.90,0),(.02,.55,.50),赭,13)
  for e in(-1,1):box((cx-.15,t0+.35,e*.32),(.55,.30,.06),0x5b2a18,13);box((cx-.12,t0+.72,e*.34),(.5,.06,.07),朱,13)
 bigroof(cx,t1+.30,2.92,2.86,1.72)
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
def aft():                                                           # 船尾：两根大料挑出去一座小台，舵杆从当中穿过；两角一对青红纱灯笼
 start('Legend stern');x=尾-挑;y=up(尾);x1=-19.35
 for e in(-1,1):
  box(((x+x1)/2+.3,板-.36+y,e*2.75),(x-x1+1.2,.36,.34),梁,1);box((x1-.31,板-.36+y,e*2.75),(.03,.26,.24),朱,13)
  box(((x+x1)/2,板-.12+y,e*1.68),(x-x1,.14,2.4),0xa67a48,1);box((x1+.05,板-.14+y,e*1.68),(.2,.24,2.5),梁,1)
  rod((x+.1,2.4+y,e*2.75),(x1+.5,板-.45+y,e*2.75),.11,梁,1,5)                                                        # 斜撑
  n=1 if far else 5
  for k in range(n+1):z=.50+2.3*k/n;rod((x1+.05,板-.1+y,e*z),(x1+.05,板+.92+y,e*z),.055 if k<n else .09,朱,13,5,cap=True)
  for k in range(1,1 if far else 4):a=x+(x1-x)*k/4;rod((a,板-.1+y,e*2.8),(a,板+.92+y,e*2.8),.05,朱,13,4)
  for h in(.45,.88):rod((x1+.05,板+h+y,e*.50),(x1+.05,板+h+y,e*2.8),.06,朱,13,5);rod((x1+.05,板+h+y,e*2.8),(x+.02,板+h+y,e*2.8),.06,朱,13,5)
  silk((-19.2,船灯-.62,e*2.75),板+.88+y)
船灯=5.98
def silk(p,foot):                                                    # 青红纱灯笼：灯芯在 p 往上 .62；foot 是底下栏杆的高
 x,y,z=p;N=8 if not far else 5;R=lambda h,r:[(x+r*cos(2*pi*i/N),y+h,z+r*sin(2*pi*i/N)) for i in range(N)]
 rod((x,foot-.1,z),(x,y+.30,z),.06,朱,13,5)
 S=[(.28,.17,None),(.40,.27,靛),(.62,.31,0xf0c878),(.84,.27,0xf0c878),(.98,.17,朱)]
 for (h,r,_),(H,Q,c) in zip(S,S[1:]):
  A,B=R(h,r),R(H,Q);[quad([A[i-1],A[i],B[i],B[i-1]],c,13) for i in range(N)]
 rod((x,y+.24,z),(x,y+.30,z),.21,赭,13,N,cap=True);rod((x,y+.96,z),(x,y+1.04,z),.30,朱,13,N,.10,cap=True);rod((x,y+1.03,z),(x,y+1.24,z),.05,赭,13,5,.01)
def gear():                                                          # 甲板上的东西：大鼓、枪架、炮弹箱、帅旗、令旗
 start('Legend deck gear');y=板+up(-11.3)
 for e in(-1,1):
  c=(-11.3,y+1.18,e*2.5);drum(c,.72,.52)
  for a in(-1,1):rod((c[0]+a*.95,y,c[2]),(c[0]+a*.62,y+1.2,c[2]),.08,朱,13,5);rod((c[0]+a*.95,y+.06,c[2]-.45),(c[0]+a*.95,y+.06,c[2]+.45),.07,朱,13,4)
  rod((c[0]-.9,y+.32,c[2]),(c[0]+.9,y+.32,c[2]),.06,朱,13,4)
 if not far:
  for x in(-14.6,-7.7,7.4,12.7):
   for e in(-1,1):rack(x,e*(W(x)-.35),6)
  for x,z in((-5.2,3.9),(-4.4,3.9),(6.6,-3.7),(9.6,3.6),(10.4,3.6),(-9.4,-4.0)):b=板+up(x);box((x,b+.24,z),(.66,.60,.6),松,1);box((x,b+.55,z),(.72,.07,.66),梁,1);[box((x+q*.2,b+.25,z),(.07,.62,.62),iron,2) for q in(-1,1)]
 # 帅旗：船尾右后一根高杆，靛蓝地、朱边，正中绣一张兽面
 b=(-15.6,板+up(-15.6),-2.9);t=add(b,(0,7.4,0));rod(b,t,.09,朱,13,6,.06);rod(t,add(t,(0,.55,0)),.10,赭,2,6,.01)
 n=4 if far else 14;S=lambda u,v,o=0.:(t[0]-.08-3.3*u,t[1]-.2-2.3*v-.22*u*u,t[2]+.26*sin(u*6.)*u**.6+o)
 for i in range(n):
  a,c=i/n,(i+1)/n;quad([S(a,0),S(c,0),S(c,1),S(a,1)],靛,13)
  if not far:
   for v0,v1 in((-.09,0.),(1.,1.09)):quad([S(a,v0),S(c,v0),S(c,v1),S(a,v1)],0xb8332a,13)
   f=(a+c)/2;tri([S(a,1.09),S(c,1.09),S(f+.02,1.24)],赭,13);tri([S(a,-.09),S(c,-.09),S(f+.02,-.2)],赭,13)
 for e in(-1,1):beast(lambda a,c,o:S(.48+a*.30*e,.5-c*.44,o*e),1)                                                                    # 两面都绣着兽面
 if not far:
  for k in range(7):q=S(1,(k+.5)/7);tri([S(1,k/7),S(1,(k+1)/7),(q[0]-.32,q[1]-.04,q[2])],赭,13)
  L=尾-挑;w=(头-尾+2*挑)/面数                                            # 两舷的小三角令旗，插在墙头木桩上
  for i in range(2,面数,4):
   for e in(-1,1):
    x=L+w*i;p=(x,墙顶+up(x)+.3,e*(W(x)+挑-.04));q=add(p,(0,1.75,0));rod(p,q,.035,朱,13,4);rod(q,add(q,(0,.2,0)),.045,赭,2,4,.006);c=(靛,朱,绿,赭)[(i//4)%4]
    T=[add(q,(0,-.06,0)),add(q,(0,-.86,0)),add(q,(-1.15,-.50,e*.14))];tri(T,c,13)
    for a in(0,1):rod(T[a],T[2],.03,赭 if c!=赭 else 朱,13,3)
def lids():                                                          # 没装炮的那一组，炮口拿板盖上
 for g in range(4):
  start('Shutter %d 0'%g)
  for x,y in 组[g]:
   for s in(-1,1):A=[at(x+a,y-up(x)+b,s,-.05) for a,b in((-.235,-.33),(.235,-.33),(.235,.33),(-.235,.33))];quad(A,朱,13);rod(lerp(A[0],A[1],.5),lerp(A[3],A[2],.5),.04,松深,0,4)
帆=[[(1.90-.02*k,9.7+2.58*k,-6.60+.13*k,10.15+2.63*k) for k in range(9)],[(1.95-.02*k,9.4+2.22*k,-4.05+.08*k,9.75+2.27*k) for k in range(7)]]
def sails():                                                         # 双桅高长方硬帆：比龟船的高一截、色深一档，老竹席
 global rigs,level;src=(root/'rig29.py').read_text().split('# Emit the same end stations')[0]
 for a,b in (('0x9e4327,0xb4532b,0xbe6032,0xc56833,0xc96c37,0xce773e,0xd58446,0xd69152','0x8d6a3f,0x977345,0x9e794a,0xa27d4d,0xa58050,0xab8655,0xb08c5b,0xb5925f'),('0xae572e,0xbd6835,0xc4753f,0xcf8247,0xd48e48,0xd69f5d','0x927044,0x9b784a,0xa17e4f,0xa68353,0xab8858,0xb18f5f'),('(2.44 if m else -15.97)','(6.25 if m else -15.6)')):assert a in src;src=src.replace(a,b)
 exec(compile(src,'rig29.py','exec'),globals())
 rigs=[(-2.2,34.2,帆[0]),(10.3,26.6,帆[1])];level=lambda x:板+up(x)
 g=globals();舷=g['side'];g.update(rope28=hemp,lead28=lambda x:1.05,side=lambda x,d,s,o:(x,墙顶+up(x),s*(W(x)+挑)));battenRig();g['side']=舷
 start('Legend bitts')
 for x in(-15.6,6.25):                                                # 系帆脚索的桩
  y=板+up(x);box((x,y+.06,.58),(.55,.28,.55),松,1);rod((x,y+.19,.58),(x,y+1.16,.58),.15,梁,1,6,cap=True);rod((x-.31,y+.80,.58),(x+.31,y+.80,.58),.075,梁,1,5,cap=True)
 for m in(-2.2,10.3):                                                 # 桅座：两块夹板，一圈箍；旁边一根系前角索的桩
  y=板+up(m)
  for e in(-1,1):box((m,y+.58,e*.46),(.62,1.32,.20),梁,1)
  for h in(.35,.95):rod((m,y+h,-.62),(m,y+h,.62),.08,iron,2,6,cap=True)
  box((m,y+.05,0),(1.5,.30,1.5),松,1);rod((m+1.26,y,.33),(m+1.26,y+.92,.33),.12,梁,1,6,cap=True)
def seal():                                                          # 船身的封皮：断开时的断面、挡船舱里的水都照它。比外板缩进一点，到战斗甲板为止
 N,K=28,9;o=[]
 def P(i,j,s):
  u,k=i/N,j/6
  if j<=6:x,y,z=skin(u,k)
  else:x=尾+.15+(头-尾-.3)*u;y,z=架+up(x)+(板-.12-架)*(j-6)/3,W(x)*.965
  return x*.985,y,s*z*.965
 def q(a,b,c,d):v=(a,b,c,d);o.extend(v[k] for k in(0,1,2,2,3,0))
 for i in range(N):
  for j in range(K):
   q(P(i,j,1),P(i+1,j,1),P(i+1,j+1,1),P(i,j+1,1));q(P(i,j+1,-1),P(i+1,j+1,-1),P(i+1,j,-1),P(i,j,-1))
  q(P(i,0,-1),P(i+1,0,-1),P(i+1,0,1),P(i,0,1));q(P(i,K,1),P(i+1,K,1),P(i+1,K,-1),P(i,K,-1))
 for j in range(K):q(P(0,j,-1),P(0,j,1),P(0,j+1,1),P(0,j+1,-1));q(P(N,j+1,-1),P(N,j+1,1),P(N,j,1),P(N,j,-1))
 return o
def deck():                                                          # 接舷时人就站在敞着的战斗甲板上。每站（x 从 -18 到 18）甲板高、能站到多靠外、墙头高，单位百分之一
 o=[]
 for k in range(37):
  x=k-18
  if not -16<=x<=15:o.append((0,0,0));continue
  o.append((round((板+up(x))*100),round((W(x)-.45)*100),round((墙顶+up(x))*100)))
 return o
def build():
 hull();rowers();frame();gundeck();beasts();prow();topdeck();tower();aft();gear();lids();sails()
