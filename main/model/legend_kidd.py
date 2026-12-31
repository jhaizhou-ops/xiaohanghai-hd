"""冒险桨帆船（1695，基德船长的座船）：又黑又长又低，一道赭色细带；炮窗底下、水面上一整排带木框的圆桨孔，每边十六支长桨；船尾小而精，五扇暖黄灯窗，一盏大灯。
骨架是 14 型（护卫舰）：船身、炮、桅、帆、斜桅、甲板上的艇和绞盘照旧；舷墙、护舷木、桨孔、船头、船尾是这里造的。"""
船=dict(底='frigate',
 去=('Caravel 02','Caravel 03','Caravel 04','Caravel 14 • Swallow','Caravel 14 • Flying','Caravel Figure','Caravel Removable','Caravel Cap','Armor','Caravel Clad','Ports 2','Caravel Gun deck','Caravel Shutter','Caravel 07'),
 色={'Caravel 01 •':[(.16,0x4b1f17),(20,0x25211e)],'Caravel 01b':[(3.3,0x25211e),(20,0x9c7a52)],'Caravel Rebates':[(20,0x7a4f27)],'Ports 0':[(20,0x4a3424)],'Caravel Cargo':[(20,0x6b5238)],
  'Caravel 14 • Launch':[(20,0x7c5433)],'Caravel 14 Rudder':[(.16,0x4b1f17),(20,0x332a24)],'Caravel Standing gear':[(20,0x4a3424)],
  'Caravel Course':dict(底=0x93402a,条=0x82351f,数=12),'Caravel Upper':dict(底=0x93402a,条=0x82351f,数=12)},
 桨=dict(型=13,距=1.35,中=-.3,高=1.08,宽=3.96,收=(.00788,.288),翘=(0,0,0)),藏=1,
 灯=(-18.72,8.42,0.),
 像座=(22.05,5.95),
)
from math import atan2
炭,炭亮,赭,赭暗,旧金,暗金,桅木,框木,内红,暗红,灯黄,板色=0x25211e,0x312b27,0xc48a38,0x8a5c28,0xd9a548,0x9a6c30,0x4a3424,0xa06a35,0x6b2a1e,0x5c1916,0xe39a3c,0x9c7a52
def mix(a,b,x):t=min(1.,max(0.,(x-a)/(b-a)));return t*t*(3-2*t)
def T(x):return 4.28+.92*(1-mix(-11.3,-9.4,x))+.66*mix(11.3,12.9,x)      # 舷墙上沿：没有船楼，只在后甲板、前甲板各抬一小截，顺着坡上去
X0,X1=-17.,18.
def stations(a,b,step):n=max(2,round((b-a)/(step*(2 if far else 1))));return [a+(b-a)*i/n for i in range(n+1)]
def bulwark():                                                      # 实心黑舷墙，里头刷暗红，上头压一道帽木
 start('Legend bulwark');X=stations(X0,X1,.62);R=5 if not far else 2;S=shades(炭,(1,1.14,.90,1.07));lo=3.36
 for s in(-1,1):
  for i,(a,b) in enumerate(zip(X,X[1:])):
   for j in range(R):
    P=lambda x,k:on(x,lo+(T(x)-lo)*k/R,s,.13);quad([P(a,j),P(b,j),P(b,j+1),P(a,j+1)],S[(j*3+i//4)%4],1)
    if not far and j:G=lambda x,e:on(x,lo+(T(x)-lo)*j/R+e,s,.142);quad([G(a,-.012),G(b,-.012),G(b,.012),G(a,.012)],0x110f0d,1)
   I=lambda x,h:on(x,h,s,-.12);quad([I(a,3.40),I(b,3.40),I(b,T(b)),I(a,T(a))],内红 if i%3 else tint(内红,.88),1)
   c=lambda x,d,e:on(x,T(x)+e,s,d);q=[(-.20,-.02),(-.20,.09),(.21,.09),(.21,-.02),(-.20,-.02)]
   for k in range(4):quad([c(a,*q[k]),c(b,*q[k]),c(b,*q[k+1]),c(a,*q[k+1])],(tint(桅木,.8),tint(桅木,1.25),桅木,tint(桅木,.6))[k],0)
  for x in(X0,X1):quad([on(x,lo,s,-.12),on(x,lo,s,.13),on(x,T(x),s,.13),on(x,T(x),s,-.12)],炭,1)
  path([on(x,T(x)-.09,s,.15) for x in X],.038,赭,13,4)                 # 帽木底下一道细赭线
 a,b=[on(18.,3.36,s,.13) for s in(-1,1)],[on(18.,T(18.)+.09,s,.21) for s in(1,-1)];quad(a+b,炭,1)      # 船头两边舷墙收口
 wale(X0,18.,3.52,.30,.20,炭亮,step=1.);wale(-17.,17.9,1.46,.24,.17,炭亮,step=1.);wale(-17.,17.9,.40,.20,.13,炭亮,step=1.)
 for a,b,h,d in((-16.9,-14.6,-.2,.26),(-16.3,-14.7,-1.6,.18),(15.9,17.3,-1.6,.21)):wale(a,b,h,.5,d,0x4b1f17,step=.6)      # 水下船头船尾两片加厚的呆木
 strip(-17.,17.9,1.62,1.82,赭,.075,.9);bead(-17.,17.9,1.83,.030,tint(赭,1.2),.08,step=.9,n=4)       # 就这一道赭色带子
 bead(X0,18.,3.69,.026,赭暗,.20,step=1.,n=4)
 if not far:                                                          # 炮窗之间的竖肋，右舷左舷各一溜登船踏板
  for x in(-9.02,-5.38,-1.94,1.94,5.38,9.02):rider(x,1.86,3.36,.13,.10,炭亮,n=2)
def hz(x,h):                                                         # 真的 x 处船舷离中线多远（side 的 x 是站号，两头要换算）
 a,b=-17.,18.
 for _ in range(30):
  m=(a+b)/2;a,b=(m,b) if side(m,h,1)[0]<x else(a,m)
 return a,side(a,h,1)[2]
def lid(x,y,s):                                                     # 黑炮窗盖：三块板、两条铁箍、一只拉环
 q=lambda a,b,o:(lambda u:side(u,2.48+b,s,.035+o))(hz(x+a,2.48+b)[0]);w=.405 if not far else .47
 for j in range(3 if not far else 1):n=3 if not far else 1;a,b=-w+2*w*j/n,-w+2*w*(j+1)/n;quad([q(-w,a,0),q(w,a,0),q(w,b,0),q(-w,b,0)],tint(0x3a312b,(1,.86,1.08)[j]),1)
 if far:return
 for a in(-.24,.24):quad([q(a-.035,-w+.06,.022),q(a+.035,-w+.06,.022),q(a+.035,w,.022),q(a-.035,w,.022)],0x15161a,2);[rod(q(a,b,.0),q(a,b,.05),.028,0x15161a,2,4,cap=True) for b in(-.22,.10,.36)]
 path([q(.075*cos(i*pi/3),-.20+.075*sin(i*pi/3),.045) for i in range(7)],.018,铁,2,3)
def lids():
 for g in range(4):                                                 # 没装炮的那几组，用这几片盖上
  start('Shutter %d 0'%g)
  for x in((6.1,7.2,8.3),(-8.3,-7.2,-6.1),(2.5,3.6,4.7),(-4.7,-3.6,-2.5))[g]:
   for s in(-1,1):lid(x,2.48,s)
 start('Legend blank lids')                                         # 从来不开的几扇
 for x in(-12.75,-11.24,-9.73,-1.235,0.,1.235,9.73,11.24,12.75):
  for s in(-1,1):
   lid(x,2.48,s);q=lambda a,b:(lambda u:side(u,2.48+b,s,.03))(hz(x+a,2.48+b)[0]);L=[q(-.44,-.44),q(.44,-.44),q(.44,.44),q(-.44,.44)]
   for i in range(4):rod(L[i-1],L[i],.05,0x7a4f27,0,4 if not far else 3)
def planks():                                                       # 中段甲板：底船这一层和船身是同一件，跟着刷黑了，重铺一层
 start('Legend waist deck');X=[-10.28+22.36*i/10 for i in range(11)];deckline([(x,side(x,3.41,1)[1]+.025,side(x,3.41,1)[2]-.10) for x in X],板色,rows=12)
 y=form.sheer(12)+3.62;W=side(11.8,3.6,1)[2]-.13;box((11.72,y-.03,0),(.68,.06,2*W),板色,1);quad([(11.35,y-.24,-W),(11.35,y-.24,W),(11.35,y+.005,W),(11.35,y+.005,-W)],tint(板色,.7),1)      # 前甲板前头通长一级踏步
def breaks():                                                       # 前后甲板两道矮横墙：横板、压条
 start('Legend deck breaks')
 for x,lo,hi,g,zi in((-10.27,3.46,4.50,1,.56),(12.02,3.46,4.07,-1,.60)):
  yo=form.sheer(x);W=abs(side(x,3.8,1)[2])-.14
  for s in(-1,1):
   p=lambda u,v,o=0.:(x+g*o,yo+lo+(hi-lo)*v,s*(zi+(W-zi)*u));planked(p,3,3,桅木,o=.05);edge(p,.97,.05,赭暗,.07,n=2)
   if g>0 and not far:window(p,.36,.64,.24,.78,赭暗,o=.08,kind='方')
def grating():                                                      # 舱口：矮框、木格子
 start('Legend grating');x0,x1,w=-3.75,-1.95,.85;y=form.sheer(-3)+3.44
 for a,b in(((x0,-w),(x1,-w)),((x1,-w),(x1,w)),((x1,w),(x0,w)),((x0,w),(x0,-w))):beam([(a[0],y+.08,a[1]),(b[0],y+.08,b[1])],.08,.12,桅木,0)
 quad([(x0,y+.06,-w),(x1,y+.06,-w),(x1,y+.06,w),(x0,y+.06,w)],0x0d0b0a,13)
 if far:return
 for i in range(1,8):x=x0+(x1-x0)*i/8;box((x,y+.13,0),(.10,.07,2*w),板色,0)
 for i in range(1,7):z=-w+2*w*i/7;box(((x0+x1)/2,y+.135,z),(x1-x0,.07,.10),tint(板色,.88),0)
def pin(k):x=(k-7.5)*1.35-.3;return x,1.08,3.96-.00788*(x-.288)**2
def sweeps():                                                       # 桨孔：圆木框箍着黑洞，旁边掀开一片小圆盖
 start('Legend sweep ports');N=14 if not far else 6
 for s in(-1,1):
  for k in range(16):
   x,y,z=pin(k);dp=min(.03,hz(x,1.03)[1]+.035-z);m=(pin(k)[2]-(3.96-.00788*(x+.1-.288)**2))/.1;n=norm((m,.02,1.));n=(n[0],n[1],n[2]*s);u=norm((n[2]*s,0,-n[0]*s));v=(0,1,0)
   at=lambda a,r,o,cx=0.:add(add((x,y,s*z),mul(n,o)),add(mul(u,cx+r*cos(a)),mul(v,r*sin(a))))
   for i in range(N):
    a,b=2*pi*i/N,2*pi*(i+1)/N;c=(框木,tint(框木,.86),tint(框木,1.1))[i%3]
    quad([at(a,.385,.05),at(b,.385,.05),at(b,.27,.05),at(a,.27,.05)],c,0)
    quad([at(a,.41,-.34),at(b,.41,-.34),at(b,.385,.05),at(a,.385,.05)],tint(框木,.62),0)
    if not far:quad([at(a,.27,.05),at(b,.27,.05),at(b,.265,dp),at(a,.265,dp)],tint(框木,.40),0)
    o=dp if not far else .055;tri([at(0,0,o),at(a,.27,o),at(b,.27,o)],0x080706,13)
   if far:continue
   for i in range(6):a=2*pi*(i+.5)/6;q=at(a,.33,.045);rod(q,add(q,mul(n,.03)),.030,铁,2,4,cap=True)
   for i in range(8):                                                  # 小圆盖朝船头掀开，贴在船板上
    a,b=2*pi*i/8,2*pi*(i+1)/8;o=.02;tri([at(0,0,o,.675),at(a,.225,o,.675),at(b,.225,o,.675)],炭亮,1);quad([at(a,.225,o,.675),at(b,.225,o,.675),at(b,.235,-.30,.675),at(a,.235,-.30,.675)],tint(炭,.8),1)
   rod(at(0,.36,.055),at(0,.20,.035,.675),.028,铁,2,4);path([at(2*pi*i/8,.20,.035,.675) for i in range(9)],.014,赭暗,13,3)
def swivel(x,s):                                                    # 舷墙上的回旋炮
 p=on(x,T(x)+.06,s,0);q=add(p,(0,.30,0));rod(p,q,.05,铁,2,5);rod(add(p,(0,-.02,0)),add(p,(0,.05,0)),.10,桅木,0,6,cap=True)
 for e in(-1,1):rod(q,add(q,(e*.11,.12,0)),.022,铁,2,4)
 c=add(q,(0,.13,0));d=norm((0,-.05,s));a,b=add(c,mul(d,-.34)),add(c,mul(d,.52));tube([a,add(c,mul(d,-.1)),add(c,mul(d,.40)),b],[.105,.10,.065,.085],brass,2,8);rod(add(c,mul(d,.46)),b,.092,brass,2,8,cap=True);rod(a,add(a,mul(d,-.22)),.022,桅木,0,4,cap=True);rod(add(b,mul(d,-.03)),add(b,mul(d,.006)),.045,黑,13,6,cap=True);rod(add(c,(-.13,0,0)),add(c,(.13,0,0)),.03,brass,2,5)
def deckgear():
 start('Legend deck gear')
 for x in(-15.6,-13.9,-7.4,-6.0,.7,2.9,4.6,13.4)if not far else(-15.6,-7.4,2.9):
  for s in(-1,1):swivel(x,s)
# —— 船尾 ——
层=[(2.30,-16.70,1.00),(3.50,-17.72,2.18),(3.92,-17.92,2.50),(5.18,-18.28,2.62),(5.52,-18.40,2.74)]      # 尾板各级：高、x、半宽
def back(u,v,o=0.):
 t=2*u-1;v=min(4.,max(0.,v));k=min(3,int(v));f=v-k;y,x,w=[a+(b-a)*f for a,b in zip(层[k],层[k+1])];return x+.40*t*t-o,y-.13*t*t,t*w+o*.25*t
def wing(s):                                                        # 两边的小耳楼，从尾角收到船舷上
 def f(u,v,o=0.):
  c=back(1. if s>0 else 0.,v);e=side(-14.35,3.5,s);x=c[0]+(e[0]-c[0])*u;h=side(x,4.2,s)[2];z=abs(c[2])*(1-mix(0,.55,u))+(abs(h)+.07)*mix(0,.55,u)+.44*sin(pi*min(1.,u*1.02))**.8*(1. if u<.98 else 0.)
  return x-o*.3*(1-u)**4,c[1]-.40*u,s*(z+o)
 return f
def leaded(p,a,b,c,d,fr,nx=3,ny=4):                                   # 灯窗：铅条小格，格心暖黄，格边用夜里会亮的玻璃色
 m,w=(a+b)/2,(b-a)/2;s=c+(d-c)*.74;top=lambda t:s+(d-s)*arch('圆',2*t-1);n=8 if not far else 2
 for i in range(n):x,y=i/n,(i+1)/n;quad([p(a+2*w*x,c,.03),p(a+2*w*y,c,.03),p(a+2*w*y,top(y),.03),p(a+2*w*x,top(x),.03)],窗 if not far else 灯黄,13)
 if far:return
 for i in range(nx):
  for j in range(ny):
   l,r=a+2*w*(i+.12)/nx,a+2*w*(i+.88)/nx;q,t=c+(d-c)*(j+.10)/ny,c+(d-c)*(j+.90)/ny;hi=lambda e:min(t,top((e-a)/(2*w))-.03)
   if min(hi(l),hi(r))-q<.06:continue
   quad([p(l,q,.045),p(r,q,.045),p(r,hi(r),.045),p(l,hi(l),.045)],tint(灯黄,(1,.86,1.06,.93)[(i*2+j*3)%4]),13)
 path([p(a,c,.08)]+[p(a+2*w*i/n,top(i/n),.08) for i in range(n+1)]+[p(b,c,.08)],.042,fr,13,5);rod(p(a-.12*w,c,.10),p(b+.12*w,c,.10),.055,fr,13,5,cap=True)
 for i in range(1,nx):e=a+2*w*i/nx;rod(p(e,c,.055),p(e,top(i/nx),.055),.016,暗金,13,3)
 for j in range(1,ny):q=c+(d-c)*j/ny;l=0. if q<=s else .5*(1-sqrt(max(0.,1-((q-s)/(d-s))**2)));rod(p(a+2*w*l,q,.055),p(b-2*w*l,q,.055),.016,暗金,13,3)
def term(p,u,c,d,k=1.):                                              # 窗间的雕柱：下细上粗，顶上一个小人头，底下一只涡
 V=lambda t,o=.07:p(u,c+(d-c)*t,o)
 if far:rod(V(0),V(1),.08*k,暗金,13,4);return
 rod(V(0),V(.10),.105*k,暗金,13,6,.075*k,cap=True);rod(V(.10),V(.62),.050*k,赭暗,13,6,.095*k);rod(V(.62),V(.70),.12*k,旧金,13,6,.10*k,cap=True);ball(V(.80,.11),.095*k,旧金,6,1.15);rod(V(.90),V(1.),.08*k,暗金,13,6,.13*k,cap=True)
def curl(P,Q,c,r,R,turns=1.35,n=16,k=5,flip=1,w=None):                # 平面里的一只涡卷：P(x,y) 把平面坐标放到空间；从 Q 起头绕着 c 往里收
 a0=atan2(Q[1]-c[1],Q[0]-c[0]);L=sqrt((Q[0]-c[0])**2+(Q[1]-c[1])**2);n=n if not far else 6;O=[]
 for i in range(n+1):t=i/n;a=a0+flip*2*pi*turns*t;q=L*(1-.80*t**.9);O.append(P(c[0]+q*cos(a),c[1]+q*sin(a)))
 tube(O,[R+(r-R)*i/n for i in range(n+1)],w or 旧金,13,k)
def stern():
 start('Legend stern');n=14;S=shades(炭,(1,1.14,.9,1.07));r=3 if not far else 1
 for j in range(r):surf(back,n,1,S[j],1,0,0,1,j/r,(j+1)/r)                # 船尾下斜板
 surf(back,n,1,暗红,13,0,0,1,1,2);surf(back,n,1,炭,1,0,0,1,2,3);surf(back,n,1,暗红,13,0,0,1,3,4)
 for i in range(5):a,q=(i+.17)/5,(i+.83)/5;leaded(back,a,q,2.10,2.92,赭暗)
 for i in range(6):term(back,min(.985,max(.015,i/5)),2.02,2.98)
 for v,r in((1,.075),(2,.085),(3,.075),(4,.095)):edge(back,v,r,旧金,.07,n=12)
 edge(back,1.88,.035,赭暗,.05,n=12);edge(back,3.14,.03,赭暗,.05,n=12)
 vine(back,7,1.46,.24,旧金,.05,.024,.04,.96);vine(back,9,3.56,.20,旧金,.05,.022,.04,.96)
 for s in(-1,1):                                                      # 小耳楼：三扇窗、铅皮斜顶、底下收成一只垂坠
  w=wing(s);surf(w,9,1,炭,1,0,0,1,2,3);surf(w,9,1,暗红,13,0,0,1,3,4)
  for i in range(3):leaded(w,.06+.275*i,.06+.275*i+.215,2.12,2.90,赭暗,nx=2)
  for i in range(4):term(w,.03+.275*i,2.02,2.98,.85)
  for v,r in((2,.08),(3,.07),(4,.085)):edge(w,v,r,旧金,.06,n=9);ball(w(1,v,.06),r*1.25,旧金,6)
  vine(w,5,3.56,.20,旧金,.045,.022,.05,.95)
  quad([w(1,2),w(1,4),add(w(1,4),(0,0,-s*.7)),add(w(1,2),(0,0,-s*.7))],炭,1)
  D=(-15.55,2.42,s*(abs(side(-15.2,2.0,s)[2])+.05));K=5 if not far else 2;U=9 if not far else 4
  def drop(u,k):t=k/K;a=w(u,2);g=t**1.25;return a[0]+(D[0]-a[0])*g,a[1]+(D[1]-a[1])*t,s*(abs(a[2])+(abs(D[2])-abs(a[2]))*g**1.1)
  for k in range(K):
   for i in range(U):quad([drop(i/U,k),drop((i+1)/U,k),drop((i+1)/U,k+1),drop(i/U,k+1)],(暗红 if k==0 else S[(i+k)%4]),13 if k==0 else 1)
  for u in(0.,.25,.5,.75,1.):path([add(drop(u,k),(0,0,s*.02)) for k in range(K+1)],.035,暗金,13,4)
  path([add(drop(i/U,1),(0,0,s*.03)) for i in range(U+1)],.045,旧金,13,4);rod(add(D,(0,.10,0)),add(D,(.05,-.22,-s*.02)),.13,旧金,13,7,.03);ball(D,.13,旧金,7)
  for v in(0,1):                                                       # 尾角和船身之间封上
   A,B=back(1. if s>0 else 0.,v),back(1. if s>0 else 0.,v+1);H=lambda p,x:(x,p[1],s*(abs(side(x+.4,max(.2,p[1]-.8),s)[2])-.12));quad([A,B,H(B,-15.7),H(A,-15.9)],炭,1)
  M=6 if not far else 3;top=lambda u:on(w(u,4)[0],4.86,s,.10)              # 斜顶
  for i in range(M):
   a,b=i/M,(i+1)/M;p,q=w(a,4,.10),w(b,4,.10);A,B=top(a),top(b);m0,m1=add(lerp(p,A,.45),(0,.10,0)),add(lerp(q,B,.45),(0,.10,0));quad([p,q,m1,m0],0x3a3d40,13);quad([m0,m1,B,A],0x33363a,13)
   if not far:path([p,m0,A],.022,0x4b4f52,13,3)
  quad([w(0,4),w(0,4,.10),top(0),add(top(0),(0,0,-s*.5))],炭,1)
 for i in range(8):                                                      # 后甲板接到尾板
  a,b=i/8,(i+1)/8;g=lambda u:(-16.95,5.53,(2*u-1)*2.0);quad([back(a,4),back(b,4),g(b),g(a)],0x9c7a52,1)
 crest()
def crest():                                                        # 尾栏：一道弓背，暗红地，正中圆盾上两支交叉的金桨，两边涡卷
 start('Legend stern crest');N=20 if not far else 8;H=lambda t:6.16+.98*max(0.,cos(pi/2*min(1.,abs(t)*1.06)))**1.35
 P=lambda t,y,o=0.:(-18.40+.40*t*t-.16*(y-5.5)-o,y,t*2.74)
 for i in range(N):
  a,b=-1+2*i/N,-1+2*(i+1)/N;yo=lambda t:5.44-.13*t*t
  quad([P(a,yo(a)),P(b,yo(b)),P(b,H(b)),P(a,H(a))],暗红,13);quad([P(a,yo(a),-.17),P(b,yo(b),-.17),P(b,H(b),-.17),P(a,H(a),-.17)],桅木,1);quad([P(a,H(a)),P(b,H(b)),P(b,H(b),-.17),P(a,H(a),-.17)],桅木,0)
 path([P(-1+2*i/N,H(-1+2*i/N),-.085) for i in range(N+1)],.115,旧金,13,6);path([P(-1+2*i/N,H(-1+2*i/N)-.20,.02) for i in range(N+1)],.03,赭暗,13,4)
 c=(0.,6.33);rx,ry=.56,.62;F=lambda z,y,o=0.:P(z/2.74,y,o);M=18 if not far else 8                                    # 圆盾
 for i in range(M):a,b=2*pi*i/M,2*pi*(i+1)/M;tri([F(0,c[1],.10),F(rx*cos(a),c[1]+ry*sin(a),.05),F(rx*cos(b),c[1]+ry*sin(b),.05)],0x181513,13)
 path([F(rx*cos(2*pi*i/M),c[1]+ry*sin(2*pi*i/M),.07) for i in range(M+1)],.075,旧金,13,6)
 for e in(-1,1):                                                      # 交叉的桨
  o=.13+.03*e;A,B=F(-e*.29,c[1]-.42,o),F(e*.17,c[1]+.12,o);rod(A,B,.042,旧金,13,5,cap=True);ball(A,.06,旧金,5);U=norm(sub(B,A));V=norm(cross(U,(1,0,0)));C=add(B,mul(U,.13));E=add(B,mul(U,.36));quad([add(B,mul(V,.04)),add(C,mul(V,.115)),add(C,mul(V,-.115)),add(B,mul(V,-.04))],tint(旧金,1.12),13);quad([add(C,mul(V,.115)),add(E,mul(V,.10)),add(E,mul(V,-.10)),add(C,mul(V,-.115))],tint(旧金,1.12),13)
 if not far:
  for s in(-1,1):                                                     # 涡卷和叶子，从圆盾往两边铺
   Q=lambda z,y:F(s*z,y,.055);curl(Q,(.72,5.86),(1.08,6.12),.030,.075,1.3);curl(Q,(1.34,6.36),(1.72,6.02),.030,.060,1.25,flip=-1);curl(Q,(2.02,5.74),(2.28,5.90),.026,.045,1.2)
   path([Q(.66,6.62),Q(.86,6.66),Q(1.10,6.56),Q(1.34,6.36)],.040,旧金,13,5);path([Q(1.40,5.72),Q(1.72,5.66),Q(2.02,5.74)],.030,旧金,13,4)
   for z,y,a,l in((.80,6.40,.5,.24),(1.42,6.44,.2,.24),(1.95,6.20,-.2,.22),(2.44,5.94,.3,.18),(1.38,5.90,-1.2,.20)):q=lambda r,d:Q(z+l*r*cos(a+d),y+l*r*sin(a+d));tri([q(.15,2.5),q(.6,-.6),q(1,0)],旧金,13);tri([q(.15,2.5),q(1,0),q(.6,.6)],暗金,13)
 for s in(-1,1):urn(P(s*.985,H(1)+.05,-.085),.85)
 t=(-18.72,H(0)-.07,0.);rod((-18.60,H(0)-.10,0),add(t,(0,.06,0)),.15,旧金,13,8,.11,cap=True);lantern(t,1.42)
def cr(L,t):                                                        # 过各点的顺滑曲线上一点，t 从 0 到 1
 t*=len(L)-1;k=min(len(L)-2,int(t));f=t-k;g=lambda i:L[max(0,min(len(L)-1,i))];a,b,c,d=g(k-1),g(k),g(k+1),g(k+2);return tuple(.5*(2*b[q]+(c[q]-a[q])*f+(2*a[q]-5*b[q]+4*c[q]-d[q])*f*f+(3*b[q]-a[q]-3*c[q]+d[q])*f**3) for q in range(len(b)))
def sm(L,n):n=n if not far else max(3,n//3);return [cr(L,i/n) for i in range(n+1)]
def bow():
 start('Legend bow');st=lambda y:(form.stem(y),y,0.)
 beam([st(-3.4+.62*i) for i in range(13)]+[(18.0,4.62,0)],.15,.17,炭亮,0)
 A=[(15.62,.55),(17.15,1.62),(18.95,2.95),(20.55,4.15),(21.60,5.10),(22.20,5.95)];B=[(15.75,.95),(17.0,2.7),(17.85,4.45),(19.45,4.70),(20.85,5.28),(21.55,6.02)]
 N=18 if not far else 7;R=5 if not far else 1;S=shades(炭,(1,1.14,.9,1.07));w=lambda t:.18
 G=lambda t,k,s,o=0.:(lambda a,b:(a[0]+(b[0]-a[0])*k,a[1]+(b[1]-a[1])*k,s*(w(t)+o)))(cr(A,t),cr(B,t))
 for i in range(N):                                                    # 艏材：一整片厚木，拼板看得见
  a,b=i/N,(i+1)/N
  for s in(-1,1):
   for j in range(R):quad([G(a,j/R,s),G(b,j/R,s),G(b,(j+1)/R,s),G(a,(j+1)/R,s)],S[(j*3+i//4)%4],1)
  quad([G(a,0,-1),G(b,0,-1),G(b,0,1),G(a,0,1)],炭亮,0);quad([G(a,1,-1),G(b,1,-1),G(b,1,1),G(a,1,1)],炭亮,0)
 quad([G(1,0,-1),G(1,0,1),G(1,1,1),G(1,1,-1)],桅木,0);beam([(21.48,6.03,0),(22.26,5.96,0)],.24,.075,桅木,0)      # 艏材顶上一块压板，船首像的托座就咬在这儿
 for s in(-1,1):path([G(.03+.97*i/N,.07,s,.02) for i in range(N+1)],.034,赭,13,4)
 if not far:
  for s in(-1,1):                                                     # 艏材两面披着的叶子
   for t0,t1,k0,k1,r in((.97,.62,.45,.80,.055),(.95,.56,.24,.34,.050),(.82,.44,.62,.62,.036)):
    q=lambda f:G(t0+(t1-t0)*f,k0+(k1-k0)*f+.14*sin(pi*f),s,.03);tube([q(f/8) for f in range(9)],[r*(1.1-.9*f/8) for f in range(9)],旧金,13,5)
    for f in(.2,.45,.7):a=q(f);b=q(min(1.,f+.22));e=add(lerp(a,b,.6),(0,.17*(1-f*.5),s*.03));tri([a,b,e],暗金,13)
 for s in(-1,1):                                                      # 船头栏：两道往前收拢，中间几根弯肋
  U=[on(14.7,4.62,s,.18),on(16.0,4.58,s,.24),(17.6,4.86,s*.92),(19.2,5.02,s*.66),(20.6,5.44,s*.42),(21.55,5.90,s*.21)];L=[on(14.3,3.84,s,.20),on(15.8,3.78,s,.24),(17.5,4.12,s*.74),(19.2,4.36,s*.50),(20.6,4.94,s*.32),(21.45,5.50,s*.19)]
  u,l=sm(U,24),sm(L,24);beam(u,.065,.10,炭亮,0,桅木);beam(l,.06,.09,炭亮,0,桅木)
  path([add(p,(0,-.03,s*.07)) for p in u],.028,赭,13,4);path([add(p,(0,-.02,s*.065)) for p in l],.024,赭,13,4)
  C=sm([on(13.9,2.98,s,.10),on(15.6,2.96,s,.13),(17.55,3.28,s*.30),(19.2,3.86,s*.21),(20.5,4.52,s*.19)],16);beam(C,.08,.10,炭亮,0);path([add(p,(0,0,s*.09)) for p in C],.028,赭,13,4)      # 船颊
  if not far:
   for k in range(6):f=.38+.105*k;a,b=cr(U,f),cr(L,f);q=(b[0]-.12,b[1]-.55+.07*k,s*.17);arc([add(a,(0,.05,0)),add(lerp(a,b,.55),(0,0,s*.09)),b,q],.052,桅木,5,5)
  # 锚架、锚：锚收在前舷外
  a,b=(14.55,4.92,s*1.05),(15.05,5.42,s*2.52);beam([a,b],.13,.13,桅木,0);rod(b,add(b,(.03,.03,s*.05)),.15,赭,13,8,cap=True)
  r=(15.02,4.72,s*2.36);cn=(11.75,4.30,s*(abs(side(11.75,4.1,1)[2])+.40));rod(add(b,(-.02,-.1,-s*.1)),r,.028,hemp,3,4);rod(r,cn,.085,铁,2,6,.12,cap=True)
  for e in(-1,1):
   k=[add(cn,(0,0,0)),add(cn,(.10,e*.42,0)),add(cn,(.42,e*.82,0)),add(cn,(.78,e*1.06,0))];tube(k,[.12,.10,.08,.05],铁,2,6);h=k[2];tri([add(h,(-.02,e*-.12,s*.20)),add(h,(-.02,e*-.12,-s*.20)),add(k[3],(.03,e*.03,0))],铁,2);tri([add(h,(.10,e*.02,s*.20)),add(h,(.10,e*.02,-s*.20)),add(k[3],(.03,e*.03,0))],tint(铁,.7),2)
  g=lerp(r,cn,.10);rod(add(g,(0,-.78,0)),add(g,(0,.62,0)),.085,桅木,0,5,.07,cap=True);path([add(r,(.13*cos(i*pi/4),.13*sin(i*pi/4),0)) for i in range(9)] if not far else [r,add(r,(0,.1,0))],.026,铁,2,4)
  for x in(15.35,16.05):                                              # 锚链孔
   path([on(x+.19*cos(i*pi/5),2.45+.19*sin(i*pi/5),s,.08) for i in range(0,11,1 if not far else 2)],.05,赭暗,13,4);[tri([on(x,2.45,s,.05),on(x+.17*cos(i*pi/4),2.45+.17*sin(i*pi/4),s,.05),on(x+.17*cos((i+1)*pi/4),2.45+.17*sin((i+1)*pi/4),s,.05)],0x080706,13) for i in range(8)]
  rod(r,on(16.05,2.45,s,.06),.045,hemp,3,4)
def sprit():                                                        # 斜桅和前接的一节，位置照底船（三角帆挂在上头）；拉索全收在艏材尖后头，前头给船首像空着
 start('Legend bowsprit');a,b,c=(14.63,4.72,0),(24.35,9.0,0),(29.45,10.37,0);A=lambda x:(x,4.72+(x-14.63)*.4403,0);tube([a,A(19.5),b],[.30,.27,.18],桅木,0,12);d=add(A(21.0),(0,.30,0));tube([d,lerp(d,c,.5),c],[.13,.12,.075],0x5c422c,0,8)
 for x in(15.5,17.3,19.6,21.5,24.0):
  p,q=A(x-.10),A(x+.10);r=.335-.0125*(x-15);rod(p,q,r,炭,0,10,cap=True);rod(q,A(x+.15),r*.98,赭暗,13,10,cap=True)
 box(add(b,(-.10,.0,0)),(.24,.50,.44),桅木,0);rod(add(c,(-.08,-.02,0)),add(c,(.02,.01,0)),.11,赭暗,13,7,cap=True)
 if not far:
  for x,c0,q in((21.45,.10,.36),(21.75,.07,.32),(22.05,.04,.29)):y=A(x)[1];path([(x-.44*(c0+q*sin(i*pi/6)),y+c0+q*sin(i*pi/6),.245*cos(i*pi/6)) for i in range(13)],.04,hemp,3,4)      # 两节捆在一起的绳箍
 for x in(18.35,18.55,18.75) if not far else(18.55,):y=A(x)[1];path([(x+.35,4.30,.20),(x,y-.1,.30),(x,y+.27,.14),(x,y+.27,-.14),(x,y-.1,-.30),(x+.35,4.30,-.20)],.045,hemp,3,4)
 for x,w in((21.15,(19.5,3.55,0)),(20.0,(18.1,2.45,0))):line(add(A(x),(0,-.15,0)),w,.042,hemp,1)
 for s in(-1,1):line(add(A(21.15),(0,-.05,s*.15)),on(16.6,4.70,s,.10),.036,hemp,1)
def scrollhead():                                                   # 没装船首像时的船头：一只大涡卷。单独一件，装了就卸下
 start('Legend figure 0');n=40 if not far else 10;c=(21.92,6.80);r0=.68;O=[];f=[i/n for i in range(n+1)]
 for t in f:a=-1.45+2*pi*1.32*t;q=r0*(1-.72*t**.85);O.append((c[0]+q*cos(a),c[1]+q*sin(a),0))
 L=[(21.30,6.00,0),(21.62,6.04,0)]+O;H=[.04,.10]+[.125-.075*t for t in f];Wd=[.10,.17]+[.20-.05*t for t in f];K=[]      # beam 走到竖直处会拧，这里按平面曲线自己排截面
 for i,p in enumerate(L):d=norm(sub(L[min(len(L)-1,i+1)],L[max(0,i-1)]));K.append([(p[0]-d[1]*H[i]*v,p[1]+d[0]*H[i]*v,Wd[i]*w) for w,v in((-1,-1),(1,-1),(1,1),(-1,1))])
 for A,B in zip(K,K[1:]):
  for k in range(4):quad([A[k-1],A[k],B[k],B[k-1]],旧金,13)
 quad(K[0],旧金,13);quad(K[-1],旧金,13)
 rod((c[0],c[1],-.21),(c[0],c[1],.21),.13,暗金,13,10,cap=True)
 for s in(-1,1):path([(p[0],p[1],s*(.20-.05*t)) for p,t in zip(O,f)],.035,暗金,13,4)
def deck():                                                         # 人站哪儿：前后甲板高低照底船，舷顶是新舷墙；船头斜桅底下、最船尾两门炮跟前不站人
 o=[]
 for x in range(-18,19):
  if not -17<=x<=14:o.append((0,0,0));continue
  y=form.sheer(x)+(4.51 if x<-10.3 else 4.08 if x>12.05 else 3.62 if x==12 else 3.435);o.append((round(y*100),round((abs(side(x,4.2,1)[2])-.50)*100),round((form.sheer(x)+T(x)+.09)*100)))
 return o
def build():bulwark();planks();breaks();grating();lids();sweeps();deckgear();stern();bow();sprit();scrollhead()
