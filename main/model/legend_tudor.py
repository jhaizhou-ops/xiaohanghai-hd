"""都铎大舰（1514，亨利八世的“大哈里”）：一座浮着的城堡。船头四层艏楼一层比一层往前、往外挑，艉楼三级往上，中间腰低；层层铜炮眼、彩盾、绿白斜纹，船头船尾各一朵都铎玫瑰。
骨架是 15 型（战列舰）：船身、炮、三根桅照旧，艉楼顶上另添第四根。"""
船=dict(底='line',
 去=('Caravel 02','Caravel 03','Caravel 04','Caravel Removable','Caravel Fixed','Caravel Taffrail','Caravel Aft ensign','Caravel Figure','Caravel Beakhead','Caravel Barge','Caravel Cap','Armor','Caravel Clad','Ports 2','Caravel Quarterdeck','Caravel Upper 0.5','Caravel Haul 0.5','Caravel Upper 2.6','Caravel Haul 2.6'),
 色={'Caravel 01 •':[(.62,0x1d1410),(20,0x55351f)],'Caravel Shutter':[(20,0x3a2314)],'Caravel Gun deck':[(20,0x3a2314)],'Caravel Standing gear':[(60,0x7d5230)],'Caravel Cargo':[(20,0x7a4f2c)],'Caravel Course':dict(底=0xe9d3a0),'Caravel Upper':dict(底=0xe9d3a0),'Caravel Truck pennant':dict(底=0xf2ead6,条=0x1f6b3c,数=4)},
 灯=(-22.05,13.4475,2.7),
 像座=(20.9,3.9),
 添桅=[(2,-19.95,10.13,.69,.62,-.25)],
)
橡,橡浅,柱色,梁,绿,白,朱,蓝=0x5a3820,0x6b4527,0xa8743a,0x3b2415,0x1f6b3c,0xf2ead6,0xb3211d,0x23407f
# —— 小工具 ——
def cells(K,L,pitch):                                               # 一面墙分格：每段折面自己分，格子不跨折角。返回 [(u0,u1)…]
 o=[]
 for k in range(K):n=max(1,round(L[k]/pitch));o+=[((k+i/n)/K,(k+(i+1)/n)/K) for i in range(n)]
 return o
def runs(S):return [sqrt((b[0]-a[0])**2+(b[3]-a[3])**2) for a,b in zip(S,S[1:])]
def span(p,a,b):q,t=p(a,.5),p(b,.5);return sqrt(sum((x-y)**2 for x,y in zip(q,t)))      # 一格实宽
def stud(p,u,v0,v1,w,d,c,g):                                        # 一根立柱：贴在墙上的方木。w 实宽，g 是一格 (a,b)，用来换算
 e=w/2*(g[1]-g[0])/span(p,*g);e0=e if u-e>=0 else 0;e1=e if u+e<=1 else 0;a,b,q,t=p(u-e0,v0,d),p(u+e1,v0,d),p(u+e1,v1,d),p(u-e0,v1,d);quad([a,b,q,t],c,13)
 if not far:quad([p(u-e0,v0,0),a,t,p(u-e0,v1,0)],tint(c,.62),13);quad([b,p(u+e1,v0,0),p(u+e1,v1,0),q],tint(c,.62),13)
def barber(p,cs,v0,v1,o=.045,k=2):                                  # 绿白斜纹带
 for i,(a,b) in enumerate(cs):
  if far:quad([p(a,v0,o),p(b,v0,o),p(b,v1,o),p(a,v1,o)],绿 if i%2 else 白,13);continue
  d=(b-a)/k
  for j in range(k):
   x=a+d*j;quad([p(x,v0,o),p(x+d/2,v0,o),p(x+d,v1,o),p(x+d/2,v1,o)],绿,13);tri([p(x+d/2,v0,o),p(x+d,v0,o),p(x+d,v1,o)],白,13);tri([p(x,v0,o),p(x+d/2,v1,o),p(x,v1,o)],白,13)
def crest(p,u,v,w,h,k,o=.07):                                       # 盾：0 圣乔治红十字 1 绿白对半 2 英法四分 3 金底红竖条 4 绿地金花
 P=lambda x,y,q=0.:p(u+w*x,v+h*y,o+q);X=[(-1,1),(1,1),(1,-.2),(.62,-.68),(0,-1),(-.62,-.68),(-1,-.2)];C=P(0,.15);底=(白,白,朱,金,绿)[k]
 for i in range(7):tri([C,P(*X[i-1]),P(*X[i])],底,13)
 R=lambda a,b,c,d,col:quad([P(a,b,.025),P(c,b,.025),P(c,d,.025),P(a,d,.025)],col,13)
 if k==0:R(-.17,-.82,.17,.98,朱);R(-.98,.12,.98,.46,tint(朱,1.02))
 elif k==1:R(-.98,-.2,0,.98,绿);tri([P(-.98,-.2,.025),P(0,-.98,.025),P(0,-.2,.025)],绿,13)
 elif k==2:R(-.98,.1,0,.98,蓝);R(0,-.62,.7,.1,蓝);not far and [R(x,y,x+.26,y+.28,金) for x,y in((-.62,.42),(-.45,-.32),(.38,.42),(.22,-.36))]
 elif k==3:R(-.72,-.5,-.36,.98,朱);R(-.15,-.82,.15,.98,朱);R(.36,-.5,.72,.98,朱)
 elif not far:
  for i in range(5):a,b=2*pi*i/5,2*pi*(i+1)/5;tri([P(0,.15,.03),P(.6*cos(a),.15+.5*sin(a),.03),P(.6*cos(b),.15+.5*sin(b),.03)],金,13)
 if not far:path([P(*X[i%7],.015) for i in range(8)],.032,金,13,3)
次=(0,1,2,0,3,1,4,2)
def rose(c,n,r):                                                    # 都铎玫瑰：外圈红瓣、里圈白瓣、金心、绿萼。n 朝哪边
 n=norm(n);u=norm(cross((0,1,0),n));v=cross(n,u);at=lambda a,q,d:add(add(c,mul(n,d*r)),add(mul(u,q*r*cos(a)),mul(v,q*r*sin(a))))
 for i in range(5):a=pi/2+2*pi*(i+.5)/5;tri([at(a,1.18,.03),at(a-.26,.6,.05),at(a+.26,.6,.05)],绿,13)
 for q,col,z,t in((1.,朱,.10,0),(.60,白,.22,pi/5)):
  for i in range(5):
   m=pi/2+t+2*pi*i/5;k=4 if not far else 2;w=2*pi/5*.98;L=[]
   for j in range(k+1):f=2*j/k-1;L.append(at(m+f*w/2,q*(.80+.20*(1-f*f)-(.10 if abs(f)<.01 else 0)),z*.55+.05*(1-abs(f))))
   for a,b in zip(L,L[1:]):tri([at(m,.08,z),a,b],col,13)
   if not far:path(L,.045*r,金,13,3)
 rod(at(0,0,.05),at(0,0,.34),.20*r,金,13,8,.12*r,cap=True)
def crown(p,k):                                                     # 立在柱头的小王冠
 N=6 if not far else 4;P=lambda i,q,h:add(p,(q*k*cos(2*pi*i/N),h*k,q*k*sin(2*pi*i/N)))
 rod(p,add(p,(0,.16*k,0)),.26*k,金,13,N,.28*k,cap=True)
 for i in range(N if not far else 0):rod(P(i,.27,.12),P(i,.31,.40),.05*k,金,13,4,.02*k);path([P(i,.27,.16),P(i,.24,.42),P(i,.0,.56)],.03*k,金,13,3)
 rod(add(p,(0,.10*k,0)),add(p,(0,.42*k,0)),.20*k,朱,13,N,.10*k,cap=True);ball(add(p,(0,.60*k,0)),.10*k,金,6)
def turret(p,h,k=1.):rod(add(p,(0,-.25,0)),add(p,(0,h,0)),.11,柱色,13,6,cap=True);crown(add(p,(0,h-.02,0)),k)
def eye(p,u,v,r,l=.42,g=.09,o=.05):                                 # 一只小炮眼：黑洞、木框、一截铜炮
 A=p(u,v,o);N=norm(sub(p(u,v,o+1.),A));U=norm(sub(p(u+1e-3,v,o),A));W=norm(cross(N,U));q=lambda x,y,z=0.:add(A,add(add(mul(U,x),mul(W,y)),mul(N,z)))
 quad([q(-r,-r),q(r,-r),q(r,r),q(-r,r)],0x0d0b0a,13)
 if far:return
 R=r+.075
 for a,b,c,d in((-R,-R,R,-r),(-R,r,R,R),(-R,-r,-r,r),(r,-r,R,r)):quad([q(a,b,.045),q(c,b,.045),q(c,d,.045),q(a,d,.045)],柱色,13)
 for (a,b),(c,d) in(((-R,-R),(R,-R)),((R,-R),(R,R)),((R,R),(-R,R)),((-R,R),(-R,-R))):quad([q(a,b,-.04),q(c,d,-.04),q(c,d,.045),q(a,b,.045)],tint(柱色,.7),13)
 m=q(0,0,l-.10);rod(q(0,0,-.03),m,g,brass,2,6,g*.75);rod(m,q(0,0,l),g*.75,0xc99a55,2,6,g*1.25,cap=True)
# —— 一层船楼的外皮 ——
def storey(S,pitch=.92,band=False,c=橡,bottom=True,win=lambda n,i,m:False):
 R=house(S,c,rows=4,roof=False,bottom=bottom);deckline(R['顶'],rows=8);K=len(S)-1;L=runs(S);F=[(R['右'],cells(K,L,pitch),K),(R['左'],cells(K,L,pitch),K),(R['头'],cells(1,[2*S[-1][3]],pitch),1),(R['尾'],cells(1,[2*S[0][3]],pitch),1)]
 for n_,(p,cs,k) in enumerate(F):
  edge(p,.05,.105,梁,.03,n=k*2);edge(p,.96,.085,梁,.03,n=k*2);far or edge(p,.165,.032,金,.045,n=k*2,k=4);hi=.74 if band else .92
  if band:barber(p,cs,.78,.90);edge(p,.755,.030,金,.05,n=k*2,k=4)
  for i,(a,b) in enumerate(cs):
   w_=win(n_,i,len(cs))                                             # 真：窗；假：炮眼；None：空着；'空'：连左边那根柱也不要
   if w_!='空':stud(p,a,.10,hi,.13,.085,柱色,(a,b))
   if w_ in(None,'空'):continue
   if w_:window(p,a+(b-a)*.20,b-(b-a)*.20,.24,hi-.03,金,o=.045)
   else:eye(p,(a+b)/2,.17+(hi-.17)*.5,.19)
  stud(p,1.,.10,hi,.13,.085,柱色,cs[-1])
 return R,F
def parapet(F,h=.72,off=0):                                         # 楼顶一圈实心栏板，外头挂满盾
 for p,cs,_ in F:
  P=lambda u,v,o=0.,p=p:add(p(u,1.,o),(0,.04+h*v,0))
  for a,b in cs:quad([P(a,0),P(b,0),P(b,1),P(a,1)],橡浅,13);quad([P(a,0,-.09),P(b,0,-.09),P(b,1,-.09),P(a,1,-.09)],tint(橡浅,.8),13)
  U=[a for a,b in cs]+[cs[-1][1]];path([P(u,1.,-.045) for u in U],.075,柱色,13,5);path([P(u,.0,.03) for u in U],.04,金,13,4)
  for i,(a,b) in enumerate(cs):
   crest(P,(a+b)/2,.50,(b-a)*.33,.46,次[(i+off)%8],o=.05)
   if not far and i%3==0:rod(P(a,0,-.045),P(a,1.22,-.045),.055,柱色,13,4,cap=True)
# —— 船身 ——
def hullwork():
 start('Legend hull')
 for h,t,d in((.62,.34,.17),(2.56,.26,.17),(4.24,.22,.16)):wale(-16.9,17.3,h,t,d,梁,step=.8)
 for h in(.82,2.72,4.38):bead(-16.8,17.0,h,.035,金,.13,n=4)
 deckline([(x,side(x,4.72,1)[1],side(x,4.72,1,-.06)[2]) for x in(-6.55,-3,1,5,8.85)],rows=9);skin(-6.7,9.0,4.40,5.98,橡,rows=5,d=.04);cs=[(i/17,(i+1)/17) for i in range(17)]      # 腰舷：一排小炮眼，顶上一排盾
 for p in hullface(-6.6,8.9,4.45,5.95):
  for i,(a,b) in enumerate(cs):
   if a>0:stud(p,a,.02,.50,.13,.11,柱色,(a,b))
   eye(p,(a+b)/2,.27,.17,o=.06);crest(p,(a+b)/2,.83,.30/15.5,.165,次[i%8],o=.08)
  barber(p,cs,.53,.62,o=.07);edge(p,.50,.035,金,.08,n=17,k=4);edge(p,.65,.035,金,.08,n=17,k=4);edge(p,1.02,.10,柱色,.0,n=17)
  for i in range(0,18,3):rod(p(i/17,.95,0),p(i/17,1.2,0),.09,柱色,13,5,cap=True)
 for s in(-1,1):                                                    # 腰舷里侧
  for i in range(8):a,b=-6.6+15.5*i/8,-6.6+15.5*(i+1)/8;quad([side(a,4.75,s,-.10),side(b,4.75,s,-.10),side(b,5.95,s,-.10),side(a,5.95,s,-.10)],tint(橡,.9),1)
# —— 船头：四层艏楼 ——
def fore():
 start('Legend forecastle')
 S1=[(8.9,5.10,7.25,3.80,3.80),(12.,5.35,7.42,3.72,3.78),(15.,5.65,7.62,3.55,3.66),(17.6,5.95,7.82,3.10,3.22),(19.2,6.15,7.95,2.45,2.55),(19.9,6.25,8.02,1.65,1.75)]
 S2=[(12.9,7.56,9.02,3.95,3.98),(15.4,7.74,9.16,3.85,3.90),(18.1,7.95,9.32,3.42,3.48),(19.9,8.10,9.44,2.72,2.78),(20.7,8.16,9.50,1.85,1.9)]
 S3=[(13.9,9.10,10.60,4.14,4.18),(16.2,9.24,10.72,4.06,4.10),(18.8,9.40,10.86,3.66,3.70),(20.7,9.54,10.97,2.92,2.96),(21.5,9.60,11.02,2.0,2.05)]
 S4=[(14.9,10.68,12.15,4.34,4.40),(17.1,10.80,12.25,4.26,4.32),(19.6,10.94,12.38,3.86,3.92),(21.5,11.05,12.48,3.10,3.15),(22.3,11.10,12.52,2.15,2.2)]
 T=[storey(S1),storey(S2,band=True),storey(S3),storey(S4,band=True)];R1,F1=T[0];R4,F4=T[3]
 parapet(F4);parapet([(q,[c for c in cc if c[1]<=.41],k) for q,cc,k in F1[:2]])
 for _,F in T[1:3]:parapet([(q,[c for c in cc if c[1]<=.13],k) for q,cc,k in F[:2]]+[F[3]],off=1)
 if not far:                                                        # 层层挑出的托木
  for R,F in T[1:]:
   for j,(p,cs,_) in enumerate(F[:3]):
    for a,b in cs[1:]:q=p(a,.0,.0);d=norm(sub(p(a,.03,1.),p(a,.03,0.)));w=.26 if j<2 else .82;rod(q,add(add(q,mul(d,-w)),(0,-.22-.4*w,0)),.06,金,13,4)
 p=R1['右'];N=16 if not far else 6                                  # 船身到艏楼：张开的托底和肋
 def M(t,f,s):a=side(9.+8.75*t,4.42,s,.02);b=p(t,0.);b=(b[0],b[1],s*b[2]);return add(lerp(a,b,f),(0,-.22*sin(pi*f)*(b[0]-a[0]+.3),0))
 for s in(-1,1):
  for i in range(N):
   k=3 if not far else 1
   for j in range(k):quad([M(i/N,j/k,s),M((i+1)/N,j/k,s),M((i+1)/N,(j+1)/k,s),M(i/N,(j+1)/k,s)],shades(橡)[(i+j)%4],1)
   if i%2==1:arc([M(i/N,f,s) for f in(0,.35,.7,1.)],.10,金 if i>N*.55 else 柱色,5,5)
 k=3 if not far else 1
 for j in range(k):quad([M(1,j/k,1),M(1,(j+1)/k,1),M(1,(j+1)/k,-1),M(1,j/k,-1)],shades(橡)[j],1)
 # 艏材往前伸成一段喙，喙尖就是船首像的座
 lo=[(16.1,1.80,0),(17.3,2.22,0),(18.75,2.95,0),(20.0,3.47,0),(20.98,3.70,0)];up=[(17.55,4.62,0),(18.5,4.50,0),(19.4,4.32,0),(20.2,4.10,0),(20.98,3.86,0)]
 beam(lo,[.27,.27,.26,.25,.24],[.34,.30,.26,.22,.20],橡浅,1,橡浅)
 for s in(-1,1):
  for i in range(4):
   a,b,c,d=[(q[0],q[1],s*w) for q,w in((lo[i],.17),(lo[i+1],.17),(up[i+1],.15),(up[i],.15))];quad([a,b,c,d],shades(橡)[i%4],1)
  if not far:                                                       # 喙板上一枝卷草
   o=s*.20;arc([(17.7,2.95,o),(18.2,3.9,o),(18.9,3.95,o),(19.0,3.5,o),(18.65,3.45,o)],.05,金,6,4);arc([(18.9,3.95,o),(19.6,4.05,o),(20.2,3.85,o)],.045,金,5,4)
  arc([on(14.6,4.24,s,.14),on(16.2,4.24,s,.14),(18.2,4.62,s*.72),(19.7,4.32,s*.42),(20.9,3.98,s*.22)],.12,橡浅,8,6);arc([on(14.6,4.40,s,.16),on(16.2,4.40,s,.16),(18.2,4.77,s*.74),(19.7,4.46,s*.44),(20.85,4.10,s*.20)],.045,金,8,4)
  arc([on(15.2,2.72,s,.12),(17.6,3.05,s*.52),(19.4,3.42,s*.36),(20.8,3.72,s*.25)],.07,金,8,5)
  for t in(18.1,19.0):
   z=.72-(t-18.2)*.18 if t>17.5 else .86;arc([(t+.2,4.62 if t<18.5 else 4.5,s*z),(t+.75,5.2,s*(z+.35)),(t+.95,6.15,s*(z+.62))],.075,金,5)
 rod((20.86,3.55,0),(20.86,3.95,0),.40,梁,0,8,cap=True)
 rose(R1['头'](.5,.52,.13),(1,0,0),.72)
 for u in(0.,1.):turret(R4['头'](u,1.,-.05),1.05,1.15)
 for s in('右','左'):
  for u in(0.,.5,.75):turret(R4[s](u,1.,-.05),1.05,1.)
 a,b,c=(15.,8.45,0),(23.4,10.62,0),(28.9,11.75,0);tube([a,lerp(a,b,.5),b],[.36,.33,.25],0x4a2f1c,0,10);tube([lerp(a,b,.72),c],[.17,.09],0x5a3a22,0,8)      # 斜桅从第三层鼻尖穿出来
 for t in(.90,.985):rod(lerp(a,b,t-.012),lerp(a,b,t+.012),.31,梁,0,8,cap=True)
 for s in(-1,1):                                                    # 锚
  anchor(lambda x,h,o=0.,s=s:side(13.9+x,4.55+h,s,o),s,wood=梁)
# —— 船尾：三级艉楼 ——
def aft():
 start('Legend sterncastle')
 A=[(-19.9,6.35,8.62,2.80,2.72),(-17.2,5.85,8.18,3.12,3.02),(-14.2,5.45,7.70,3.48,3.22),(-10.4,5.10,7.45,3.84,3.40),(-6.6,5.02,7.30,4.0,3.55)]
 B=[(-21.0,8.80,10.18,3.13,3.16),(-17.4,8.28,9.72,3.42,3.44),(-14.4,7.82,9.35,3.58,3.58)]
 C=[(-22.0,10.34,11.60,3.42,3.46),(-19.25,10.02,11.24,3.64,3.68)]
 (RA,FA),(RB,FB),(RC,FC)=storey(A,win=lambda n,i,m:(None if i in(0,m-2) else '空' if i in(1,m-1) else True) if n==3 else n<2 and i<4),storey(B,band=True,win=lambda n,i,m:None if n==3 and abs(i-m//2)<2 else n==3 or n<2 and i<3),storey(C,win=lambda n,i,m:n==2)
 parapet([(q,[c for c in cc if c[0]>=.47],k) for q,cc,k in FA[:2]]+[FA[2]]);parapet([(q,[c for c in cc if c[0]>=.52],k) for q,cc,k in FB[:2]]);parapet([FC[0],FC[1],FC[3]])
 p=RA['尾'];N=6;q=lambda u:(-16.95,3.7,(2*u-1)*abs(side(-17.,3.7,1)[2]))      # 尾板下的斜底
 for i in range(N):a,b=i/N,(i+1)/N;quad([p(a,0),p(b,0),q(b),q(a)],shades(橡)[i%4],1)
 for i in range(N+1):u=i/N;g=q(u);h=p(u,0,.05);arc([h,add(lerp(h,g,.5),(-.05,-.10,0)),add(g,(-.05,0,0))],.10,金,5)
 for s in(-1,1):                                                    # 两侧从船舷接到楼底
  f=RA['右'];n=10;g=lambda u:side(max(-17.,-19.9+13.3*u),4.45,s,.03);k=lambda u:(lambda a:(a[0],a[1],s*a[2]))(f(u,0.))
  for i in range(n):
   u,w=i/n,(i+1)/n;quad([g(u),g(w),k(w),k(u)],shades(橡)[i%4],1)
   if not far and i:arc([k(u),add(lerp(k(u),g(u),.5),(0,-.1,s*.05)),g(u)],.075,柱色,4)
  b=q(.5+s*.5);c=side(-17.,4.45,s,.03);tri([k(0),b,c],橡,1);tri([b,side(-17.,3.7,s,0),c],橡,1)
 for z in(-1,1):                                                    # 尾炮的炮门，底下一面盾
  u=.5+z*1.70/5.46;gunhole(RA['尾'],u,.75,.27,金,o=.05,gun=False,frame=.05);crest(RA['尾'],u,.385,.36/5.5,.165,0 if z<0 else 2)
  for q in(-.62,.62):crest(RA['尾'],u+q/5.5,.50,.22/5.5,.12,1)
 for p,skip in((RB['尾'],()),(RC['尾'],(3,4))):                                     # 尾楼一层层往后挑的托木
  for i in range(8 if not far else 0):
   if i in skip:continue
   q=p(.08+.12*i,0.,0.);rod(q,add(q,(.80,-.55,0)),.065,金,13,4)
 rose(RB['尾'](.5,.46,.12),(-1,0,0),.84)
 for i in(0,1):turret(RC['尾'](i,1.,-.05),1.05,1.2);turret(RC['头'](i,1.,-.05),1.05,1.)
 for s in('右','左'):turret(RB[s](1.,1.,-.05),1.05,1.);turret(RA[s](1.,1.,-.05),1.05,1.)
 for s in(-1,1):lantern((-22.05,12.26,2.7*s),1.25)
 turret(RC['尾'](.5,1.,-.05),.98,1.2)
def deck():
 o=[]
 for x in range(-18,19):
  if x<=-15:o.append((int(100*(9.72-.123*(x+17.4))),260,1040))
  elif x<=-7:o.append((int(100*(7.30-.04*(x+6.6) if x>-11 else 7.70 if x==-14 else 7.45-.066*(x+10.4))),270,820))
  elif x<=8:o.append((472,300,595))
  elif x<=12:o.append((int(100*(7.25+.055*(x-8.9))),290,815))
  else:o.append((0,0,0))
 return o
def build():hullwork();fore();aft()
