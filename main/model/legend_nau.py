"""葡萄牙大黑船（1590 年代，果阿、澳门、长崎一线的“黑船”）：通身漆黑、赭金线脚；中段鼓出一圈大肚子，外头箍着竖护木；艏楼悬挑两层，船尾是一座圆尾楼，五层，两道带红瓦檐的游廊、一圈圈金窗，顶上一架镀金浑天仪；甲板上堆着货包、青花瓷箱、条纹凉棚。
骨架是 4 型（卡拉克）：船身、炮、桅、帆照旧。"""
船=dict(底='carrack',
 去=('Caravel 01b','Caravel 02','Caravel 07','Caravel 09','Caravel Flank','Caravel Deck','Caravel Counter','Armor','Caravel Clad','Ports 2','Caravel Upper 0.6','Caravel Haul 0.6','Caravel Upper 2.6','Caravel Haul 2.6'),
 舵='Caravel 02',
 色={'Caravel 01 •':[(-.15,0x35221a),(20,0x26201c)],'Caravel Shutter':[(20,0x3a2f28)],'Caravel 03':[(60,0x8a5a30)],'Caravel rig 0':dict(底=0xa3231d),'Caravel Course 0':dict(底=0xa3231d)},
 灯=(-20.35,13.05,2.2),
 像座=(20.7,4.95),
)
墨,墨浅,赭,赭深,瓦,朱,白,青=0x26201c,0x352c26,0xb98135,0x7a5122,0xa8492b,0xa3231d,0xeee6d4,0x2b4f8f
# —— 小工具 ——
def cells(K,L,pitch):                                               # 一面墙分格：每段折面自己分，格子不跨折角
 o=[]
 for k in range(K):n=max(1,round(L[k]/pitch));o+=[((k+i/n)/K,(k+(i+1)/n)/K) for i in range(n)]
 return o
def runs(S):return [sqrt((b[0]-a[0])**2+(b[3]-a[3])**2) for a,b in zip(S,S[1:])]
def span(p,a,b,v=.5):q,t=p(a,v),p(b,v);return sqrt(sum((x-y)**2 for x,y in zip(q,t)))
def stud(p,u,v0,v1,w,d,c,g):                                        # 贴在墙上的方木立柱。w 实宽，g 是一格 (a,b)
 e=w/2*(g[1]-g[0])/span(p,*g,v=v0);e0=e if u-e>=0 else 0;e1=e if u+e<=1 else 0;a,b,q,t=p(u-e0,v0,d),p(u+e1,v0,d),p(u+e1,v1,d),p(u-e0,v1,d);quad([a,b,q,t],c,13)
 if not far:quad([p(u-e0,v0,0),a,t,p(u-e0,v1,0)],tint(c,.62),13);quad([b,p(u+e1,v0,0),p(u+e1,v1,0),q],tint(c,.62),13)
def port(p,u,v,r,c=None,o=.05):                                     # 楼上的小方窗眼：黑洞、赭色木框
 c=c or 赭;A=p(u,v,o);N=norm(sub(p(u,v,o+1.),A));U=norm(sub(p(u+1e-3,v,o),A));W=norm(cross(N,U));q=lambda x,y,z=0.:add(A,add(add(mul(U,x),mul(W,y)),mul(N,z)));quad([q(-r,-r),q(r,-r),q(r,r),q(-r,r)],0x0b0908,13)
 if far:return
 R=r+.07
 for a,b,e,d in((-R,-R,R,-r),(-R,r,R,R),(-R,-r,-r,r),(r,-r,R,r)):quad([q(a,b,.04),q(e,b,.04),q(e,d,.04),q(a,d,.04)],c,13)
 for (a,b),(e,d) in(((-R,-R),(R,-R)),((R,-R),(R,R)),((R,R),(-R,R)),((-R,R),(-R,-R))):quad([q(a,b,-.04),q(e,d,-.04),q(e,d,.04),q(a,b,.04)],tint(c,.65),13)
def pane(p,a,b,c,d,o=.05):                                          # 一扇小圆拱金窗，比工具箱那扇省一半
 n=6 if not far else 2;m=(a+b)/2;w=(b-a)/2;t=d-(d-c)*.30;top=lambda q:t+(d-t)*sqrt(max(0.,1-(2*q-1)**2))
 for i in range(n):x,y=i/n,(i+1)/n;quad([p(a+2*w*x,c,o),p(a+2*w*y,c,o),p(a+2*w*y,top(y),o),p(a+2*w*x,top(x),o)],窗,13)
 if far:return
 path([p(a,c,o+.03)]+[p(a+2*w*i/n,top(i/n),o+.03) for i in range(n+1)]+[p(b,c,o+.03)],.04,金,13,3);rod(p(a-.1*w,c,o+.04),p(b+.1*w,c,o+.04),.05,金,13,4);rod(p(m,c,o+.02),p(m,d,o+.02),.02,金,13,3)
 for q in(.36,.74):rod(p(a,c+(t-c)*q,o+.02),p(b,c+(t-c)*q,o+.02),.016,金,13,3)
def balus(p,n,h,c,c2,o=0.,u0=0.,u1=1.,step=4,y=0.):                 # 栏杆：花瓶柱用三棱，隔几根一根方柱
 U=[u0+(u1-u0)*i/n for i in range(n+1)];up=lambda u,k:add(p(u,1.,o),(0,k+y,0));W=U if not far else U[::6]+([U[-1]] if n%6 else [])
 path([up(u,h) for u in W],.06,c,13,4);not far and path([up(u,.06) for u in W],.045,c,13,3)
 for i,u in enumerate(U):
  if i%step==0:rod(up(u,0),up(u,h+.10),.07,c,13,4,cap=not far)
  elif not far:rod(up(u,.06),up(u,h*.42),.028,c2,13,3,.07);rod(up(u,h*.42),up(u,h),.07,c2,13,3,.028)
def pattee(p,u,v,r,o=.06):                                          # 基督骑士团的红十字：白圆底
 A=p(u,v,o);N=norm(sub(p(u,v,o+1.),A));U=norm(sub(p(u+1e-3,v,o),A));W=norm(cross(N,U));q=lambda x,y,z=0.:add(A,add(add(mul(U,x*r),mul(W,y*r)),mul(N,z)));n=16 if not far else 8;c=lambda i,k,z:q(k*cos(2*pi*i/n),k*sin(2*pi*i/n),z)
 for i in range(n):tri([q(0,0,.02),c(i,1,.02),c(i+1,1,.02)],白,13)
 path([c(i,1.02,.02) for i in range(n+1)],.055,金,13,4 if not far else 3)
 for k in range(4):f=lambda x,y,k=k:q(*((x,y),(-y,x),(-x,-y),(y,-x))[k],.045);quad([f(.0,-.10),f(.78,-.34),f(.78,.34),f(.0,.10)],朱,13)
def lattice(p,cs,k,v0=.04,v1=.96,kind='眼',post=True,mid=None):      # 一层外皮：上下赭木、立柱、格里开窗眼或金窗
 edge(p,v0,.095,赭,.04,n=k*2);edge(p,v1,.085,赭,.04,n=k*2)
 if mid:edge(p,mid,.055,赭,.04,n=k*2,k=4)
 for i,(a,b) in enumerate(cs):
  t=kind(i,len(cs)) if callable(kind) else kind
  if post:stud(p,a,v0,v1,.12,.085,赭,(a,b))
  if t=='眼':port(p,(a+b)/2,(v0+v1)/2,.17)
  elif t=='窗':pane(p,a+(b-a)*.18,b-(b-a)*.18,v0+.12,v1-.08)
  elif t=='十':pattee(p,(a+b)/2,(v0+v1)/2,.42)
 if post:stud(p,1.,v0,v1,.12,.085,赭,cs[-1])
def storey(S,pitch=1.0,rows=4,kind=('眼','眼','眼','眼'),mid=None,bottom=True,deckon=True):
 R=house(S,墨,rows=rows,roof=False,bottom=bottom);K=len(S)-1;L=runs(S);F=[(R['右'],cells(K,L,pitch),K),(R['左'],cells(K,L,pitch),K),(R['头'],cells(1,[2*S[-1][3]],pitch),1),(R['尾'],cells(1,[2*S[0][3]],pitch),1)]
 if deckon:deckline(R['顶'],rows=8)
 for (p,cs,k),t in zip(F,kind):lattice(p,cs,k,kind=t,mid=mid)
 return R,F
def eave(P,n,w,drop,back=.3,c=None):                                # 瓦檐：P(u) 墙上一点和朝外的方向；往外挑 w，往下垂 drop
 c=c or 瓦;f=lambda u,v:(lambda a,d:add(add(a,mul(d,w*(1-v))),(0,back*v-drop*(1-v),0)))(*P(u));tiles(f,n,1 if far else 2,c,lip=.05)
 k=n//2 if not far else n//3;path([f(i/k,0) for i in range(k+1)],.05,金,13,4)
 for i in range(k):a,b=i/k,(i+1)/k;quad([add(f(a,0),(0,-.04,0)),add(f(b,0),(0,-.04,0)),add(f(b,1),(0,-.25,0)),add(f(a,1),(0,-.25,0))],0x3a2417,13)
# —— 大肚子 ——
区=[(-9.5,-5.4,1.0,2.08),(5.55,9.45,1.0,2.08),(1.75,5.55,2.9,4.16),(-9.5,-5.4,2.9,4.16)]      # 四组炮窗，外壳在这几块留口
def bulge(x,h):                                                     # 往外鼓多少
 return .03+.56*max(0.,1-abs((x-.2)/14.4)**3.2)*max(0.,sin(pi*min(1.,max(0.,(h+.55)/5.45))))**.8
def out(x,h,s,d=0.):return side(x,h,s,bulge(x,h)+d)
def belly():
 start('Legend belly');X=[-14.2,-13,-11.8,-10.6,-9.5,-8.1,-6.75,-5.4,-4.2,-3,-1.8,-.6,.6,1.75,3.0,4.3,5.55,6.85,8.15,9.45,10.7,11.9,13.1,14.4];H=[-.5,.0,.5,1.0,1.54,2.08,2.49,2.9,3.32,3.74,4.16,4.72]
 if far:X=[-14.2,-12.4,-9.5,-5.4,-3,-.6,1.75,5.55,9.45,12,14.4];H=[-.5,.3,1.0,2.08,2.9,4.16,4.72]
 S=shades(墨,(1,.86,1.16,.95))
 hole=lambda x,h:any(a<x<b and c<h<d for a,b,c,d in 区)
 for s in(-1,1):
  for i,(a,b) in enumerate(zip(X,X[1:])):
   for j,(c,d) in enumerate(zip(H,H[1:])):
    if hole((a+b)/2,(c+d)/2):continue
    k=.02*(j%2) if not far else 0;quad([out(a,c,s,k),out(b,c,s,k),out(b,d,s,k),out(a,d,s,k)],S[(j*3+i//2)%4],1)
  for a,b,c,d in 区:                                                # 炮窗四周的厚边：里侧深红，外沿一圈赭金
   P=[(x,c) for x in X if a<=x<=b]+[(b,h) for h in H if c<h<=d]+[(x,d) for x in reversed(X) if a<=x<b]+[(a,h) for h in reversed(H) if c<=h<d]
   for (x,h),(y,g) in zip(P,P[1:]):quad([out(x,h,s,.02),out(y,g,s,.02),side(y,g,s,.0),side(x,h,s,.0)],0x5c1a16,13)
   path([out(x,h,s,.05) for x,h in P],.075,赭,13,5)
 def band(a,b,h,t,d,c):                                             # 横护木，跟着肚子走；碰到炮窗口断开
  n=max(3,round((b-a)/(.9 if not far else 1.6)))
  for s in(-1,1):
   for i in range(n):
    x,y=a+(b-a)*i/n,a+(b-a)*(i+1)/n;W=lambda q:t/2*(.35+.65*min(1.,(q-a)/1.6,(b-q)/1.6));A,B=[[out(q,h-W(q),s,0),out(q,h-W(q),s,d),out(q,h+W(q),s,d),out(q,h+W(q),s,0)] for q in(x,y)]      # 两头收细，不齐头断掉
    for k in range(3):quad([A[k],B[k],B[k+1],A[k+1]],(tint(c,.55),c,tint(c,1.2))[k],13)
 band(-16.9,17.4,.50,.22,.15,赭深);band(-16.9,17.4,2.49,.24,.17,赭);band(-12.5,17.,4.52,.24,.17,赭)
 def rib(x,lo,hi,w,d,c):                                            # 竖护木
  m=5 if not far else 2
  for s in(-1,1):
   for i in range(m):
    a,b=lo+(hi-lo)*i/m,lo+(hi-lo)*(i+1)/m;L=lambda h,e,q:out(x+e*w/2,h,s,q);quad([L(a,-1,d),L(a,1,d),L(b,1,d),L(b,-1,d)],c,13)
    if not far:[quad([L(a,e,0.),L(a,e,d),L(b,e,d),L(b,e,0.)],tint(c,.6),13) for e in(-1,1)]
   quad([out(x-w/2,lo,s,0),out(x+w/2,lo,s,0),out(x+w/2,lo,s,d),out(x-w/2,lo,s,d)],tint(c,.5),13)
 for x in(-13.2,-12.,-10.8,-9.8,-5.1,-3.9,-2.7,-1.5,-.3,.9,2.,3.2,4.4,5.3,9.8,10.9,12.,13.2):rib(x,-.45,2.40,.20,.24,墨浅 if not far else 墨浅)
 for x in(-13.2,-12.,-10.8,-9.8,-5.1,-3.9,-2.7,-1.5,-.3,.9,6.1,7.2,8.3,9.4,10.6,11.8,13.):rib(x,2.55,4.45,.17,.22,赭)
 for x0,x1 in((-6.95,-4.65),(5.0,7.3)):                             # 桅侧支索的踏板
  for s in(-1,1):
   A=[side(x0,4.70,s,.0),side(x1,4.70,s,.0),side(x1,4.70,s,.62),side(x0,4.70,s,.62)];quad([add(q,(0,.07,0)) for q in A],赭,13);quad([add(q,(0,-.07,0)) for q in A],赭深,13);quad([add(A[3],(0,-.07,0)),add(A[2],(0,-.07,0)),add(A[2],(0,.07,0)),add(A[3],(0,.07,0))],赭,13)
   for q in(A[0],A[1]):o=(0,0,s*.62);quad([add(q,(0,-.07,0)),add(add(q,o),(0,-.07,0)),add(add(q,o),(0,.07,0)),add(q,(0,.07,0))],赭,13)
# —— 腰部 ——
def waist():
 start('Legend waist');skin(-6.5,9.7,4.66,6.02,墨,rows=4,d=.02);cs=[(i/16,(i+1)/16) for i in range(16)]
 deckline([(x,side(x,4.72,1)[1],side(x,4.72,1,-.06)[2]) for x in(-6.3,-3,1,5,9.65)],rows=9)
 for p in hullface(-6.4,9.6,4.80,5.98):
  lattice(p,cs,16,v0=.12,v1=.80,kind='眼',mid=None);balus(p,36,.62,赭,赭,-.02);edge(p,.93,.03,金,.05,n=16,k=4)
 for s in(-1,1):
  for i in range(8):a,b=-6.4+16*i/8,-6.4+16*(i+1)/8;quad([side(a,4.75,s,-.12),side(b,4.75,s,-.12),side(b,6.0,s,-.12),side(a,6.0,s,-.12)],0x4a3524,1)
def bale(c,l,w,h,turn=0.,col=0xd9c9a0,rope=0x6b4a2a):               # 一包货：鼓鼓的布包，捆两道绳
 k=cos(turn),sin(turn);P=lambda a,b,y:(c[0]+a*l*k[0]-b*w*k[1],c[1]+y*h,c[2]+a*l*k[1]+b*w*k[0]);n=8 if not far else 4;R=[]
 for y,q in((0,.40),(.18,.5),(.70,.5),(1.,.36)):
  R.append([P(q*max(-1,min(1,2.2*cos(2*pi*(i+.5)/n))),q*max(-1,min(1,2.2*sin(2*pi*(i+.5)/n))),y) for i in range(n)])
 for j,(a,b) in enumerate(zip(R,R[1:])):
  for i in range(n):quad([a[i-1],a[i],b[i],b[i-1]],tint(col,(1,.93)[i%2]),13)
 for i in range(n):tri([R[-1][i-1],R[-1][i],P(0,0,1.07)],tint(col,1.04),13)
 if far:return
 for a in(-.26,.26):path([P(a,-.51,.05),P(a,-.52,.7),P(a,-.36,1.0),P(a,0,1.08),P(a,.36,1.0),P(a,.52,.7),P(a,.51,.05)],.028,rope,13,3)
 path([P(-.51,0,.05),P(-.52,0,.7),P(-.36,0,1.02),P(0,0,1.09),P(.36,0,1.02),P(.52,0,.7),P(.51,0,.05)],.028,rope,13,3)
def vase(p,k):                                                      # 青花瓶：白身、两道青、细颈
 for a,b,r,q,c in((0,.10,.10,.14,青),(.10,.34,.14,.22,白),(.34,.46,.22,.20,青),(.46,.62,.20,.08,白),(.62,.74,.07,.07,青),(.74,.80,.07,.12,白)):rod(add(p,(0,a*k,0)),add(p,(0,b*k,0)),r*k,c,13,7,q*k)
def chest(c,l,w,h,open_=True):                                      # 瓷箱：板条箱，稻草里插着青花瓶
 x,y,z=c
 for a,b,e,d in((x,z-w/2,l,.07),(x,z+w/2,l,.07)):box((a,y+h/2,b),(e,h,d),0x9a6a38,1)
 for a in(-1,1):box((x+a*l/2,y+h/2,z),(.07,h,w+.07),0x86592c,1)
 box((x,y+h*.72,z),(l-.05,.06,w-.05),0xd8b764,13)
 if far:return
 for a in(-1,1):
  for b in(-1,1):box((x+a*l/2,y+h/2,z+b*w/2),(.16,h+.05,.16),赭深,0)
 n=max(2,round(l/.42))
 for i in range(n):
  for b in(-1,1):vase((x+(i+.5)/n*l-l/2,y+h*.70,z+b*w*.23),.72)
def hatch(x,y,l,w):                                                 # 舱口格栅
 for a in(-1,1):box((x,y+.12,a*w/2),(l+.16,.24,.14),赭深,0);box((x+a*l/2,y+.12,0),(.14,.24,w),赭深,0)
 box((x,y+.05,0),(l,.06,w),0x120e0c,13)
 if far:return
 for i in range(1,int(l/.22)):rod((x-l/2+i*.22,y+.20,-w/2),(x-l/2+i*.22,y+.20,w/2),.045,0xa9783f,0,4)
 for i in range(1,int(w/.22)):rod((x-l/2,y+.21,-w/2+i*.22),(x+l/2,y+.21,-w/2+i*.22),.04,0xb9864a,0,4)
def cargo():
 start('Legend cargo');y=4.76
 if not far:hatch(1.9,y,1.7,1.5);hatch(4.4,y,1.7,1.5)
 for c,l,w,h,t,q in(((6.9,y,.9),1.5,1.2,.95,.1,0xb8945c),((7.0,y,-.8),1.5,1.3,1.0,-.12,0x9c7748),((8.5,y,.1),1.4,1.5,1.0,.05,0xc9a970),((7.7,y+.95,.1),1.5,1.3,.9,.3,0xa98450),((-5.2,y,1.5),1.5,1.2,.95,.15,0x9c7748),((-5.3,y,-1.5),1.4,1.2,.95,-.1,0xb8945c)):bale(c,l,w,h,t,q)
 chest((-2.6,y,1.75),1.5,.95,.62);chest((-2.7,y,-1.8),1.4,.95,.62);chest((3.1,y,2.3),1.4,.9,.6);chest((3.2,y,-2.3),1.4,.9,.6)
 awning(-6.1,-1.9,7.75,3.7,(0xefe5cc,朱),sag=.45,n=14,leg=赭深,foot=3.0,fringe=金)
 if not far:                                                        # 凉棚的横梁
  for x in(-6.1,-4.0,-1.9):path([(x,7.72-.45*abs(v)**1.8,v*3.7) for v in(-1,-.5,0,.5,1)],.05,赭深,0,4)
# —— 船头：两层悬挑艏楼 ——
def fore():
 start('Legend forecastle')
 S1=[(9.6,5.02,6.55,4.34,4.30),(12.4,5.22,6.72,4.32,4.30),(15.0,5.48,6.95,3.95,3.98),(17.2,5.78,7.2,3.15,3.22),(18.7,6.0,7.38,2.2,2.28),(19.3,6.1,7.45,1.35,1.42)]
 S2=[(9.6,6.62,8.0,4.42,4.38),(12.4,6.79,8.15,4.42,4.38),(15.1,7.02,8.38,4.08,4.08),(17.5,7.28,8.62,3.3,3.32),(19.2,7.47,8.79,2.32,2.35),(19.8,7.54,8.85,1.5,1.52)]
 S3=[(12.9,8.28,10.0,4.62,4.62),(15.3,8.47,10.18,4.34,4.36),(17.8,8.71,10.42,3.58,3.6),(19.7,8.88,10.6,2.55,2.58),(20.5,8.95,10.68,1.65,1.68)]
 R1,F1=storey(S1,deckon=False,kind=('眼','眼',lambda i,n:'眼' if i in(0,n-1) else '无','眼'));R2,F2=storey(S2,kind=(lambda i,n:'十' if i in(n-4,) else '眼',)*2+('眼','眼'));R3,F3=storey(S3,kind=('窗','窗','窗',lambda i,n:'窗'),pitch=.98)
 for p,cs,k in F2[:2]:q=[c for c in cs if c[1]<=.33];balus(p,len(q)*3,.70,赭,赭,-.03,u1=q[-1][1],step=3)
 # 顶上一圈瓦檐，檐上才是栏杆
 G=[(x,y,w) for x,y,w in R3['顶']];G=G+[(x,y,-w) for x,y,w in G[::-1]];Z=[0.]
 for a,b in zip(G,G[1:]):Z.append(Z[-1]+sqrt((a[0]-b[0])**2+(a[2]-b[2])**2))
 def rim_(u):                                                       # 沿楼顶一圈走；拐角处方向取两边平均，檐才接得上
  t=u*Z[-1];k=min(len(G)-2,max(i for i in range(len(Z)) if Z[i]<=t+1e-9));f=(t-Z[k])/(Z[k+1]-Z[k]);nn=lambda i:norm((-(G[i+1][2]-G[i][2]),0,G[i+1][0]-G[i][0])) if 0<=i<len(G)-1 else None
  j=lambda i:(lambda A:mul(norm(A[0]),1/max(.6,sqrt(sum(x*x for x in A[0])))) )([add(nn(i-1) or nn(i),nn(i) or nn(i-1))]);m=lambda i:mul(j(i),1.) if nn(i-1) and nn(i) else (nn(i) or nn(i-1));a,b=m(k),m(k+1);d=lerp(a,b,f);d=norm(d);return add(lerp(G[k],G[k+1],f),(0,-.05,0)),(d if d[0]*0==0 else d)
 sg=1 if rim_(.02)[1][2]>0 else -1
 eave(lambda u:(rim_(u)[0],mul(rim_(u)[1],sg)),84 if not far else 30,.66,.24)
 p=R3['尾'];balus(p,21,.72,赭,赭,-.06,step=3)
 for p,k in((R3['右'],32),(R3['左'],32)):balus(p,k,.72,赭,金,-.06,y=.22)
 for a,b in((0.,.35),(.65,1.)):balus(R3['头'],4,.72,赭,金,-.06,u0=a,u1=b,y=.22)
 for z in(-1,1):box((17.9,10.55,z*.46),(2.1,.55,.20),赭深,0)          # 斜桅穿甲板处的夹木
 box((16.95,10.50,0),(.26,.62,1.12),赭深,0)
 for s in('右','左'):
  for u in(0.,.25,.5,.75,1.):q=R3[s](u,1.,-.06);rod(q,add(q,(0,1.12,0)),.10,赭,13,6,cap=True);ball(add(q,(0,1.22,0)),.14,金,7)
 # 悬挑的托底、托木
 p=R1['右'];N=16 if not far else 7
 def M(t,f,s):a=side(9.7+8.1*t,4.66,s,.02);b=p(t,0.);b=(b[0],b[1],s*b[2]);return add(lerp(a,b,f),(0,-.20*sin(pi*f)*(b[0]-a[0]+.2),0))
 k=3 if not far else 1
 for s in(-1,1):
  for i in range(N):
   for j in range(k):quad([M(i/N,j/k,s),M((i+1)/N,j/k,s),M((i+1)/N,(j+1)/k,s),M(i/N,(j+1)/k,s)],shades(墨)[(i+j)%4],1)
   if i%2==1:arc([M(i/N,f,s) for f in(0,.35,.7,1.)],.09,赭 if i<N*.55 else 金,5,5)
 for j in range(k):quad([M(1,j/k,1),M(1,(j+1)/k,1),M(1,(j+1)/k,-1),M(1,j/k,-1)],shades(墨)[j],1)
 if not far:                                                        # 第三层往外挑出来的托木
  for p,cs,_ in F3[:3]:
   for a,b in cs:q=p(a,0.);d=norm(sub(p(a,.03,1.),p(a,.03,0.)));w=.22 if p is not R3['头'] else .68;rod(q,add(add(q,mul(d,-w)),(0,-.25-.5*w,0)),.06,金,13,4)
 pattee(R1['头'],.5,.52,.50)
 # 艏柱、喙：喙尖是船首像的座
 y=[(form.stem(h),h) for h in(-3.9,-3.6,-3.0,-2.2,-1.2,0.,1.2,2.4,3.6)];beam([(x+.06,h,0) for x,h in y],.21,.14,0x4a3018,0)
 lo=[(16.2,2.25,0),(17.3,3.0,0),(18.7,3.95,0),(19.8,4.52,0),(20.75,4.76,0)];up=[(17.6,5.75,0),(18.4,5.68,0),(19.2,5.48,0),(20.0,5.2,0),(20.75,4.92,0)]
 beam(lo,[.27,.27,.26,.25,.24],[.34,.30,.26,.22,.20],赭深,0,赭深)
 for s in(-1,1):
  for i in range(4):quad([(q[0],q[1],s*w) for q,w in((lo[i],.17),(lo[i+1],.17),(up[i+1],.15),(up[i],.15))],shades(墨)[i%4],1)
  if not far:o=s*.20;arc([(17.6,3.9,o),(18.1,4.95,o),(18.75,5.0,o),(18.85,4.55,o),(18.5,4.5,o)],.05,金,6,4);arc([(18.75,5.0,o),(19.5,5.05,o),(20.1,4.86,o)],.045,金,5,4)
  arc([on(15.2,4.52,s,.16),on(16.6,4.6,s,.14),(18.4,5.35,s*.62),(19.7,5.32,s*.40),(20.7,5.02,s*.22)],.11,赭,8,6)
  arc([on(15.6,2.49,s,.14),(17.4,3.55,s*.42),(19.2,4.45,s*.34),(20.6,4.80,s*.25)],.07,金,8,5)
 rod((20.66,4.58,0),(20.66,5.05,0),.27,赭深,0,8,cap=True)
 a,b=(14.6,9.0,0),(24.2,12.7,0);tube([a,lerp(a,b,.5),b],[.33,.28,.16],0x6b4526,0,10);p=R2['尾'];balus(p,12,.70,赭,赭,-.03,u0=.26,u1=.74,step=3)      # 斜桅
 for t in(.62,.80,.985):rod(lerp(a,b,t-.012),lerp(a,b,t+.012),.33-.15*t,赭,0,8,cap=True)
 for s in(-1,1) if not far else ():stairs((7.7,4.76,s*3.0),(9.55,8.0,s*3.0),.95,11,0x8a5a30)
 for s in(-1,1):                                                    # 锚
  anchor(lambda x,h,o=0.,s=s:out(13.9+x,4.50+h,s,o+.04),s,wood=赭深)
# —— 船尾：后甲板一层，接一座圆尾楼 ——
层=(4.55,6.0,7.45,8.85,10.0,10.75)
def plan(u,o=0.,w=3.95,back=0.):                                    # 圆尾楼的平面：u 从右舷前角绕过船尾到左舷前角。返回 (x,z) 和朝外的方向
 a=4.1;d=3.35+back;m=pi/2*sqrt((w*w+d*d)/2)*2*.985;T=2*a+m;t=u*T                              # 前头两段直，后头半个椭圆
 if t<a:return(-12.55-t,w+o),(0,1)
 if t>T-a:return(-12.55-(T-t),-w-o),(0,-1)
 g=pi*(t-a)/m;n=norm((-sin(g)/d,cos(g)/w,0));return(-12.55-a-d*sin(g)+n[0]*o,w*cos(g)+n[1]*o),(n[0],n[1])
def tower(v,wide=0.):                                               # 第 v 层的墙面，p(u,w,o)
 def p(u,w,o=0.):
  h=v+w;k=min(4,int(h));f=h-k;(x,z),_=plan(u,o,3.95+wide+.05*h-.045*max(0,h-3)**2,.10*h);return(x,层[k]+(层[k+1]-层[k])*f+.045*max(0.,-13.2-x)**1.35*(.55+.09*h),z)
 return p
def aft():
 start('Legend sterncastle')
 A=[(-12.7,5.18,7.42,4.06,3.98),(-9.6,5.02,7.28,4.38,4.08),(-6.3,4.92,7.15,4.58,4.22)];RA=house(A,墨,rows=6,roof=False,back=False)
 deckline([(x,b,w) for x,b,w in RA['顶']],rows=8);cs=cells(2,runs(A),1.0)
 for s in('右','左'):lattice(RA[s],cs,2,v0=.04,v1=.50,kind='眼');lattice(RA[s],cs,2,v0=.50,v1=.96,kind=lambda i,n:'窗');balus(RA[s],15,.70,赭,赭,-.04,step=3)
 lattice(RA['头'],cells(1,[9.1],1.0),1,v0=.04,v1=.96,kind=lambda i,n:'窗' if i not in(4,) else '无');balus(RA['头'],12,.70,赭,赭,-.04,u0=.26,u1=.74,step=3);[stairs((-4.75,4.76,z*3.05),(-6.25,7.15,z*3.05),.95,9,0x8a5a30) for z in(-1,1)];patch(RA['头'],.445,.555,.02,.80,0x6b4526,.06)
 n=18;N=n if not far else 10;cs=[(i/n,(i+1)/n) for i in range(n)]
 for v in range(5):
  p=tower(v);r=3 if not far else 1;S=shades(墨,(1,.86,1.16,.95))
  for j in range(r):surf(p,n*2 if not far else 24,1,lambda i,_:S[(j*3+i//4)%4],1,0,0,1,j/r,(j+1)/r)
  mid=lambda i,n:i in(n//2-1,n//2)
  lattice(p,cs,n,v0=.05,v1=.95,kind=(lambda i,n:'眼',lambda i,n:'窗',lambda i,n:'窗',lambda i,n:'窗',lambda i,n:'眼')[v],mid=None)
 # 两道游廊：挑出来的楼板、金栏杆、细柱、红瓦檐
 for v in(1,3):
  p=tower(v);O=.72;m=n*2 if not far else 12;f=lambda u,o,y=0.:add(p(u,0.,o),(0,y,0))
  for i in range(m):a,b=i/m,(i+1)/m;quad([f(a,0,.07),f(b,0,.07),f(b,O,.07),f(a,O,.07)],0x8a5a30,1);quad([f(a,0,-.09),f(b,0,-.09),f(b,O,-.09),f(a,O,-.09)],赭深,13);quad([f(a,O,-.09),f(b,O,-.09),f(b,O,.07),f(a,O,.07)],赭,13)
  for u in(0.,1.):quad([f(u,0,-.09),f(u,O,-.09),f(u,O,.07),f(u,0,.07)],赭,13)
  balus(lambda u,w,o=0.:f(u,O-.07+o,.07),n*3,.58,金,金,step=3);q=tower(v+1)
  for u in(0.,1.):path([f(u,0,.65),f(u,O-.07,.65)],.06,金,13,4)
  eave(lambda u,q=q:(q(u,.06),(lambda d:(d[0],0,d[1]))(plan(u,0.,4.2,.3)[1])),64 if not far else 36,.98,.20,back=.26)
  for i in range(0,n+1):
   u=i/n;rod(f(u,O-.07,.05),add(q(u,.06,O-.07),(0,-.10,0)),.045,金,13,5 if not far else 3)
   if not far:path([add(p(u,0,.02),(0,-.75,0)),add(p(u,0,O*.45),(0,-.42,0)),add(p(u,0,O-.05),(0,-.09,0))],.075,赭 if i%2 else 金,13,4)
 # 收进船身的圆底
 p=tower(0);m=24 if not far else 12
 def low(u):
  (x,z),_=plan(u);s=1 if z>=0 else -1;t=max(-16.4,x);return side(t,3.55,s,.02) if x>-16.4 else (lambda a:(a[0]-.05,a[1],z/3.6*abs(a[2]) if abs(z)<3.6 else s*abs(a[2])))(side(-16.6,3.55,s,0.))
 C=lambda u,f:add(lerp(low(u),p(u,0.),f),(0,-.30*sin(pi*f),0));k=4 if not far else 2
 for i in range(m):
  for j in range(k):a,b=i/m,(i+1)/m;quad([C(a,j/k),C(b,j/k),C(b,(j+1)/k),C(a,(j+1)/k)],S[(i//2+j)%4],1)
 for i in range(4,n-3) if not far else ():path([C(i/n,f) for f in(1.,.75,.5,.25,.02)],.085,金,13,4)
 # 顶甲板、栏杆、尾冠
 p=tower(4);U=[i/40 for i in range(21)];D=[]
 for u in U[::2] if not far else U[::4]:a=p(u,1.,-.02);D.append((a[0],a[1]-.03,max(.02,a[2])))
 deckline(D[::-1],rows=8);balus(p,n*3,.66,赭,金,-.06,step=3)
 for i in range(0,n+1,2):q=p(i/n,1.,-.06);rod(q,add(q,(0,1.0,0)),.10,赭,13,6,cap=True);ball(add(q,(0,1.12,0)),.14,金,7)
 f=lambda u,v,o=0.:(-12.55+o,7.35+(10.72-7.35)*v,(2*u-1)*(4.1-.05*v));planked(f,6,7,墨);cs=cells(1,[8.2],1.02)
 lattice(lambda u,v,o=0.:f(u,v*.5,o),cs,1,kind=lambda i,n:'窗' if i not in(3,4) else '无');lattice(lambda u,v,o=0.:f(u,.5+v*.5,o),cs,1,kind=lambda i,n:'窗');patch(f,.42,.58,.02,.36,0x6b4526,.06);balus(f,21,.66,赭,金,-.06,step=3)
 # 尾冠：弧形山花、基督十字、镀金浑天仪
 c=p(.5,1.,-.10);m=14 if not far else 7;q=lambda a,r:(c[0]-.02,c[1]+.10+1.55*r*sin(a),2.35*r*cos(a))
 for i in range(m):
  a,b=pi*i/m,pi*(i+1)/m;tri([q(0,0),q(a,1),q(b,1)],朱,13);tri([add(q(0,0),(.3,0,0)),add(q(a,1),(.3,0,0)),add(q(b,1),(.3,0,0))],赭深,13);quad([q(a,1),q(b,1),add(q(b,1),(.3,0,0)),add(q(a,1),(.3,0,0))],赭,13)
 path([add(q(pi*i/m,1),(-.04,0,0)) for i in range(m+1)],.13,金,13,6);path([add(q(pi*i/m,.82),(-.04,0,0)) for i in range(m+1)],.045,金,13,4);path([add(q(0,1),(-.03,0,0)),add(q(pi,1),(-.03,0,0))],.08,金,13,5)
 pattee(lambda u,v,o=0.:(c[0]-.06-o,c[1]+.10+1.55*v,2.35*(1-2*u)),.5,.44,.50,o=.02)
 sphere((c[0]-.05,c[1]+2.60,0),.76)
 for s in(-1,1):lantern((-20.35,12.1,2.2*s),1.0)
def sphere(c,r):                                                    # 浑天仪：葡萄牙国王的徽记
 rod(add(c,(0,-1.32*r,0)),add(c,(0,-.95*r,0)),.16*r,金,13,8,.10*r);n=20 if not far else 8
 for a,b in(((1,0,0),(0,1,0)),((0,0,1),(0,1,0)),((1,0,0),(0,0,1)),((.71,0,.71),(0,1,0))):path([add(c,add(mul(a,r*cos(2*pi*i/n)),mul(b,r*sin(2*pi*i/n)))) for i in range(n+1)],.075*r,金,13,4)
 if not far:
  for y in(-.62,.62):path([add(c,(r*.785*cos(2*pi*i/n),y*r,r*.785*sin(2*pi*i/n))) for i in range(n+1)],.035,金,13,3)
  a,b=norm((0,.42,1)),(1,0,0);[path([add(add(c,mul(norm(cross(a,b)),z)),add(mul(a,r*1.02*cos(2*pi*i/n)),mul(b,r*1.02*sin(2*pi*i/n)))) for i in range(n+1)],.05,朱 if z else 金,13,3) for z in(-.07,.07)]
 rod(add(c,(0,-r*1.0,0)),add(c,(0,r*1.45,0)),.045,金,13,5);ball(c,.26*r,金,8);ball(add(c,(0,r*1.5,0)),.09,金,6)
def deck():
 o=[]
 for x in range(-18,19):
  if x<=-13:o.append((int(100*(10.72+.045*max(0.,-13.2-x)**1.35)),(200 if x==-18 else 290),1150))
  elif x<=-7:o.append((int(100*(7.15+.0415*(-6.3-x))),330,800))
  elif x<=9:o.append((472,400,620))
  elif x<=12:o.append((int(100*(8.0+.054*(x-9.6))),340,870))
  else:o.append((0,0,0))
 return o
def build():belly();waist();cargo();fore();aft()
