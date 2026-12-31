"""郑和宝船，照设计图“宝船甲”用代码造：29 型的船身，金龙绕身（鳞、背鳍、爪一片片造），祥云、海浪边，船尾四层金顶楼阁。龙头是雕件，九桅在 legend.py。"""
朱,瓦,瓦底,木=0xa3261a,0xd9a445,0x8f5f22,0x3a2018
# 龙颈：从龙头的断口（x 19、y 6.4、半高 1.48、半宽 1.41）往后，一条脖子分成两股，绕过船艏贴到两舷。x、y、z、粗细、外侧朝向里带多少往前
颈=[(20.3,6.62,.16,1.02,.0),(19.5,6.46,.22,1.24,.0),(18.75,6.36,.55,1.32,.18),(17.85,6.22,1.55,1.27,.55),(16.85,6.02,2.28,1.18,.38)]
# 贴着船舷的走法：x、离水线多高（不算两头翘起）、粗细。前后炮窗从上头过，中腰沉到水边
龙=[(15.7,4.62,1.13),(14.2,4.42,1.09),(12.6,4.35,1.05),(10.8,4.6,.98),(8.8,5.42,.86),(6.4,5.45,.86),(4.5,4.3,.96),(2.3,2.35,1.0),(0,1.5,1.0),(-2.3,2.3,.97),(-4.5,4.2,.92),(-6.3,5.4,.82),(-8.6,5.42,.78),(-10.6,4.3,.76),(-12.5,3.05,.68),(-14.3,3.5,.56),(-15.7,5.0,.42),(-16.5,6.8,.27),(-16.8,8.1,.12)]
def spine(s):                                                        # 一侧整条龙：中心线、外侧方向、粗细、贴不贴船（1 贴）
 K=[((x,y,s*z),(o,0,s),r,0.) for x,y,z,r,o in 颈]
 for x,h,r in 龙:c=on(x,h,s,.02);K.append((c,norm(sub(on(x,h,s,1.),on(x,h,s,0.))),r,1.))
 K=[K[0]]+K+[K[-1]];o=[];n=5 if far else 13
 cr=lambda a,b,d,e,t:.5*(2*b+(d-a)*t+(2*a-5*b+4*d-e)*t*t+(3*b-a-3*d+e)*t**3)
 for i in range(1,len(K)-2):
  a,b,d,e=K[i-1:i+3]
  for j in range(n):
   t=j/n;o.append((tuple(cr(a[0][q],b[0][q],d[0][q],e[0][q],t) for q in range(3)),norm(lerp(b[1],d[1],t)),cr(a[2],b[2],d[2],e[2],t),b[3]+(d[3]-b[3])*t))
 o.append(K[-1]);D=[0.]                                              # 按等长重排：鳞才大小匀称，不会挤成一堆
 for p,q in zip(o,o[1:]):D.append(D[-1]+sqrt(sum((x-y)**2 for x,y in zip(p[0],q[0]))))
 n=round(D[-1]/(.36 if not far else 1.1));L=[];k=0
 for i in range(n+1):
  d=D[-1]*i/n
  while k<len(D)-2 and D[k+1]<d:k+=1
  t=(d-D[k])/max(1e-9,D[k+1]-D[k]);p,q=o[k],o[k+1];L.append((lerp(p[0],q[0],t),norm(lerp(p[1],q[1],t)),p[2]+(q[2]-p[2])*t,p[3]+(q[3]-p[3])*t))
 return L
def dragon():
 start('Legend dragon')
 for s in(-1,1):
  S=spine(s);C=[k[0] for k in S];F=[]
  for i,(c,out,r,g) in enumerate(S):
   T=norm(sub(C[min(i+1,len(C)-1)],C[max(i-1,0)]));N=norm(sub(out,mul(T,sum(p*q for p,q in zip(out,T)))));B=norm(cross(T,N));F.append([T,N,B if (B[1]>0 if i==0 else sum(p*q for p,q in zip(B,F[-1][2]))>0) else mul(B,-1),r,pi-(pi-1.72)*g])
  def at(i,f,out=0.):                                               # f：0 正外侧，±1 是贴船身的上下边；还没贴船的那截是整圆
   T,N,B,r,w=F[i];a=f*w;return add(C[i],add(mul(N,(r*.92+out)*cos(a)+.05*S[i][3]),mul(B,(r+out)*sin(a))))
  m=6 if far else 12
  for i in range(len(S)-1):
   for k in range(m):
    a,b=-1+2*k/m,-1+2*(k+1)/m;quad([at(i,a),at(i+1,a),at(i+1,b),at(i,b)],0x7c5120 if not far else 0xc99040,13)
  if far:
   for i in range(1,len(S)-1,3):
    u=1. if F[i][2][1]>=0 or F[i][2][1]>-.3 else -1.;tri([at(i-1,.72*u),at(i+1,.72*u),at(i,.8*u,F[i][3]*.6)],金,13)
   continue
  # 鳞：一圈七片，隔圈错开，尖头朝尾，中脊鼓起
  for i in range(0,len(S)-2,1):
   q_=11 if S[i][3]<.99 else 9;w=2/q_;off=.5*(i%2);z_=1. if S[i][3]<.5 else .93
   for k in range(q_):
    f=-z_+w*(k+off)*z_
    if f>z_-.06 and z_<1:continue
    r=F[i][3];lo=.022;hi=.075*r+.02;L=min(len(S)-1,i+2)
    a,b,c=at(i,f-w*.5,lo),at(i,f+w*.5,lo),at(L,f,hi*.8);d=at(i+1,f,hi)
    col=(0xcf9642,0xc18834,0xdba653)[(i*3+k)%3]
    tri([a,d,b],col,13);tri([a,c,d],col,13);tri([d,c,b],0xa9742c,13)
  # 背鳍：火焰状，一前一后两片贴成刃
  up=[1 if at(i,.6)[1]>at(i,-.6)[1] else -1 for i in range(len(S))]
  for i in range(2,len(S)-3,3):
   u=up[i];r=F[i][3];a,b=at(i-1,.70*u,.0),at(i+2,.70*u,.0);t=add(at(min(len(S)-1,i+3),.74*u,r*.62),(0,.05,0));z=mul(F[i][1],.07);g=lerp(a,b,.5)
   for q in(z,mul(z,-1)):tri([a,add(g,q),t],0xc9681f,13);tri([add(g,q),b,t],0xd79c45,13)
  # 颈鬃：五圈火焰片从龙头颈上往后披，一圈压一圈，盖过接口
  for row in range(5):
   for k in range(13):
    f=-1.+2/13*(k+.5*(row%2));i=row*2;e=(k*5+row*3)%4
    a,b=at(i,f-.085,.16),at(i,f+.085,.16);g=at(i+2,f,.52-.05*row);t=at(i+5+e//2,f+.03*(e-1.5),.50-.06*row);h=at(i+2,f,.10)
    c=(0xd8a04a,0xc58a34,0xdf9a3a,0xb97c2c)[e];tri([a,g,t],c,13);tri([g,b,t],0xe0ab55,13);tri([a,b,g],0xe6b765,13);tri([a,t,h],0x8a5a22,13);tri([h,t,b],0x8a5a22,13)
def cr_(a,b,c,t,q):return (1-t)**2*a[q]+2*t*(1-t)*(2*b[q]-.5*(a[q]+c[q]))+t*t*c[q]          # 过 b 的一段弧
def legs():                                                          # 四条腿。单独一件，清隐藏面时不动它：半截埋在龙身里的那一圈一清，就露出平切的断口
 start('Legend dragon legs')
 for s in(-1,1):
  S=spine(s)                                                          # 爪：上臂、小臂、四趾
  for x0,h0,x1,h1,sc in((13.2,3.55,11.3,2.35,1.),(3.3,3.0,4.6,1.35,.95),(-3.6,3.2,-2.2,4.9,.9),(-11.6,3.5,-12.9,1.55,.8)):
   a=on(x0,h0,s,.45);c=on(x1,h1,s,.40);m,out,r,_=min(S,key=lambda q:sum((u-v)**2 for u,v in zip(q[0],a)))
   a=add(m,mul(out,r*.50));b=add(lerp(a,c,.52),add(mul(out,.30*sc),(0,.16*sc,0)))      # 从龙身朝外那一面里头长出来，肩粗腕细
   L=[tuple(cr_(a,b,c,t/9,q) for q in range(3)) for t in range(10)];R=[sc*(.36-.17*(t/9)**.8) for t in range(10)]
   for t in range(9):rod(L[t],L[t+1],R[t],金,13,8,R[t+1])
   T=norm(sub(L[4],L[1]));u=norm(cross(T,out));w=cross(T,u)           # 肩上一圈火焰毛，盖过接口往下披
   for row in range(2):
    for k in range(9):
     f=2*pi*(k+.5*row)/9;z=lambda f,q:add(mul(u,q*cos(f)),mul(w,q*sin(f)));n=1+row;g,h=R[n]+.03,R[min(9,n+3)]+.10+.05*(k%2)
     p,q,t=add(L[n],z(f-.40,g)),add(L[n],z(f+.40,g)),add(L[min(9,n+3+k%2)],z(f+.12,h));e=add(L[n+1],z(f,g+.13))
     tri([p,e,t],(0xd8a04a,0xc58a34,0xb97c2c)[k%3],13);tri([e,q,t],0xe0ab55,13);tri([p,q,e],0xe6b765,13)
   arc([L[5],add(L[5],(-.35*sc,.42*sc,.10*s))],.07*sc,0xd46a22,4,5)
   d=1 if x1>x0 else -1
   for k in range(4):
    g=(-.75+.5*k);arc([c,add(c,(d*.42*sc*cos(g),-.42*sc*sin(g)+.05,.16*s)),add(c,(d*.78*sc*cos(g),-.70*sc*sin(g)-.05,.02*s))],.085*sc,金,5,6)
    q=add(c,(d*.78*sc*cos(g),-.70*sc*sin(g)-.05,.02*s));rod(q,add(q,(d*.16*sc,-.20*sc,-.02*s)),.075*sc,0xf4ead0,13,5,.008)
   ball(c,.20*sc,金,6)
def cloud(x,h,s,k,flip=1):                                         # 祥云：三朵卷头带一道长尾
 def vol(cx,cy,r,a0,turn):
  return [on(cx+flip*r*(1-t/11)*cos(a0+turn*t*.62),cy+r*(1-t/11)*sin(a0+turn*t*.62),s,.20) for t in range(10)]
 for cx,cy,r in((0,0,.46),(.66,.10,.36),(-.60,.06,.32)):
  X,Y,R=x+cx*k*flip,h+cy*k,r*k;o=on(X,Y,s,.19);E=[on(X+R*cos(2*pi*i/12),Y+R*sin(2*pi*i/12),s,.10) for i in range(12)]
  for i in range(12):tri([o,E[i-1],E[i]],0x6e1711,13)               # 云头底子暗红，金线卷在上面，外圈一道边
  path(vol(X,Y,R*.98,-1.2,1),.062*k,金,13,4);path(E+E[:1],.040*k,金,13,3)
 arc([on(x-.95*k*flip,h-.16*k,s,.18),on(x-1.7*k*flip,h-.02*k,s,.18),on(x-2.5*k*flip,h-.22*k,s,.16)],.085*k,金,6,5)
 arc([on(x+.9*k*flip,h-.10*k,s,.18),on(x+1.5*k*flip,h+.06*k,s,.18),on(x+2.0*k*flip,h-.08*k,s,.16)],.070*k,金,5,5)
def knee():                                                          # 船艏挑出来托住龙颈的大木，三道金箍
 start('Legend dragon knee')
 P=[(15.2,1.6,0),(16.9,3.2,0),(18.3,4.55,0),(19.4,5.0,0)]
 for a,b,r,q in zip(P,P[1:],(.50,.46,.40),(.46,.40,.26)):rod(a,b,r,朱,13,10 if not far else 6,q,cap=True)
 for k,t in((0,.6),(1,.35),(1,.85),(2,.6)):a,b=P[k],P[k+1];rod(lerp(a,b,t-.05),lerp(a,b,t+.05),.54-.06*k,金,13,10 if not far else 6,cap=True)
 for s in(-1,1):arc([on(15.6,1.5,s,.05),(16.9,3.0,s*.62),(18.4,4.6,s*.42)],.13,金,8,5)
def trim():
 start('Legend clouds and sea border')
 for s in(-1,1):
  for x,h,k,f in((14.4,2.7,.9,1),(1.8,4.6,1.0,1),(-1.6,4.75,.9,-1),(4.0,1.0,.7,-1),(-4.2,1.05,.7,1),(-13.9,1.6,.75,1),(-10.7,1.55,.7,-1),(11.2,2.6,.75,-1)):
   if not far or k>.8:cloud(x,h,s,k,f)
  n=34 if not far else 12                                          # 水线上一圈海浪纹，三叠
  for i in range(n):
   x=-15.4+29.8*i/n;w=29.8/n
   for j in range(3 if not far else 1):
    r=w*(.50-.14*j);path([on(x+w/2-r*cos(pi*t/6),.36+r*.95*sin(pi*t/6),s,.13) for t in range(7)],.040-.008*j,(金,深,0xf6e3b0)[j],13,3)
 bead(-15.7,15.0,.34,.07,金,.13);bead(-15.7,15.0,4.72,.06,金,.16)
# —— 船尾楼阁 ——
def roof(c,hx,hz,over,rise,tx,tz,spire=False):                      # 一重金顶：四坡，檐口外挑、四角起翘，瓦垄一道道。c 檐口中心；tx tz 顶上收到多大
 n=6 if far else 18;m=2 if far else 5;X,Z_=hx+over,hz+over
 def p(side_,u,v):                                                  # side_ 0 前 1 右 2 后 3 左；u −1…1 沿檐口；v 0 檐口 1 顶
  curl=abs(u)**5*(1-v)**2;k=1+.07*curl;a=(X+(tx-X)*v)*k;b=(Z_+(tz-Z_)*v)*k;y=rise*(.42*v+.58*v**2.1)+.62*curl*min(1.,over)
  return add(c,{0:(a,y,b*u),1:(a*u,y,b),2:(-a,y,-b*u),3:(-a*u,y,-b)}[side_])
 for q in range(4):
  for i in range(n):
   a,b=-1+2*i/n,-1+2*(i+1)/n
   for j in range(m):quad([p(q,a,j/m),p(q,b,j/m),p(q,b,(j+1)/m),p(q,a,(j+1)/m)],瓦底 if not far else 瓦,13)
   e=(0,-.10,0);quad([p(q,a,0),p(q,b,0),add(p(q,b,0),e),add(p(q,a,0),e)],朱,13)
   if q in(0,2):w=lambda u:add(c,((hx if q==0 else -hx),-.06,hz*u*(1 if q==0 else -1)))
   else:w=lambda u:add(c,(hx*u*(1 if q==1 else -1),-.06,(hz if q==1 else -hz)))
   quad([add(p(q,a,0),e),add(p(q,b,0),e),w(b),w(a)],0x6b1a12,13)     # 檐底
  if not far:
   k=round((Z_ if q in(0,2) else X)*2/.36)
   for i in range(k):
    u=-1+2*(i+.5)/k;L=[add(p(q,u,j/m),(0,.028,0)) for j in range(m+1)];path(L,.066,瓦,13,4)
    d=norm(sub(L[0],L[1]));rod(add(L[0],mul(d,-.02)),add(L[0],mul(d,.05)),.088,金,13,6,cap=True)      # 瓦当
  path([add(p(q,-1+2*i/n,0),(0,.02,0)) for i in range(n+1)],.055,金,13,4)
  R=[add(p(q,1,j/m),(0,.05,0)) for j in range(m+1)];path(R,.115,金,13,5)                             # 戗脊，头上翘出一只兽
  t=norm(sub(R[0],R[1]));arc([R[0],add(R[0],add(mul(t,.20),(0,.12,0))),add(R[0],add(mul(t,.30),(0,.40,0)))],.075,金,4,5)
  if not far:
   for j in(1,2,3):ball(add(R[j],(0,.15,0)),.075,金,5)
  g=add(p(q,1,0),(0,-.12,0));lantern(g)
 if spire:
  y=rise
  for h,r,k in((0,.42,.30),(.16,.22,.34),(.40,.34,.20),(.62,.14,.20),(.84,.20,.10),(1.05,.07,.04),(1.55,.04,.01)):
   pass
  t=add(c,(0,rise,0))
  for a,b,r,k in((-.05,.14,.44,.36),(.14,.34,.20,.34),(.34,.56,.34,.16),(.56,.74,.13,.24),(.74,.92,.24,.09),(.92,1.70,.08,.012)):rod(add(t,(0,a,0)),add(t,(0,b,0)),r,金,13,10 if not far else 5,k,cap=True)
 else:
  for q in range(4):path([add(p(q,-1+2*i/2,1),(0,.05,0)) for i in range(3)],.12,金,13,5)
def lantern(g):
 rod(g,add(g,(0,-.20,0)),.018,金,13,3);c=add(g,(0,-.44,0));ball(c,.23,0xc4201a,8,.92)
 for d in(.21,-.21):rod(add(c,(0,d-.03,0)),add(c,(0,d+.03,0)),.12,金,13,6,cap=True)
 rod(add(c,(0,-.24,0)),add(c,(0,-.46,0)),.035,0xe0a030,13,4,.015)
def storey(c,hx,hz,h,nx,nz):                                         # 一层：红柱、槛墙、花窗、额枋、斗拱、外廊栏杆
 def wall(o,d,L,n,out):
  w=L/n;P=lambda f,y,k:add(add(o,mul(d,f)),add((0,y,0),mul(out,k)))
  for i in range(n):
   a,b=i*w,(i+1)*w;pane=lambda f,g,q,r,k,col:quad([P(a+w*f,h*g,k),P(a+w*q,h*g,k),P(a+w*q,h*r,k),P(a+w*f,h*r,k)],col,13)
   pane(0,0,1,1,0,木);pane(.10,.06,.90,.30,.03,朱)
   if not far:pane(.20,.11,.80,.25,.045,金);pane(.24,.13,.76,.23,.055,0x7c1c14)
   pane(.10,.34,.90,.80,.03,金);pane(.15,.365,.85,.775,.045,窗)
   if not far:
    for t in(.325,.50,.675):pane(t-.018,.365,t+.018,.775,.06,朱)
    for t in(.47,.57,.67):pane(.15,t-.010,.85,t+.010,.065,朱)
    q=[P(a+w*.5+w*.15*cos(e),h*.57+h*.10*sin(e),.075) for e in(0,pi/2,pi,3*pi/2)];quad(q,金,13)
   pane(0,.83,1,.97,.06,0x1d5a57);pane(.12,.86,.88,.94,.072,金)       # 额枋：石青底描金
   if not far:
    for t in(.25,.75):                                              # 斗拱
     q=P(a+w*t,h*.985,.12);box(q,(.16,.10,.16),金,13);box(add(q,add((0,.10,0),mul(out,.12))),(.24,.08,.24),朱,13)
   rod(P(a,0,.07),P(a,h,.07),.115,朱,13,7 if not far else 4);rod(P(a,0,.07),P(a,.12,.07),.16,金,13,7 if not far else 4);rod(P(a,h*.80,.07),P(a,h*.86,.07),.135,金,13,7 if not far else 4)
  rod(P(L,0,.07),P(L,h,.07),.115,朱,13,6)
 x,y,z=c
 wall((x+hx,y,z-hz),(0,0,1),2*hz,nz,(1,0,0));wall((x-hx,y,z-hz),(0,0,1),2*hz,nz,(-1,0,0));wall((x-hx,y,z+hz),(1,0,0),2*hx,nx,(0,0,1));wall((x-hx,y,z-hz),(1,0,0),2*hx,nx,(0,0,-1))
def terrace(c,hx,hz,k):                                              # 楼台和栏杆
 x,y,z=c;quad([(x-hx,y,z-hz),(x+hx,y,z-hz),(x+hx,y,z+hz),(x-hx,y,z+hz)],0x5a2a1c,13)
 E=[(x-hx,y,z-hz),(x+hx,y,z-hz),(x+hx,y,z+hz),(x-hx,y,z+hz)]
 for a,b in zip(E,E[1:]+E[:1]):
  rod(a,b,.10,金,13,4);rod(add(a,(0,.52,0)),add(b,(0,.52,0)),.055,金,13,4);rod(add(a,(0,.26,0)),add(b,(0,.26,0)),.030,朱,13,4)
  L=sqrt(sum((p-q)**2 for p,q in zip(a,b)));n=max(2,round(L/(.62 if not far else 1.6)))
  for i in range(n):
   p=lerp(a,b,i/n);rod(p,add(p,(0,.60,0)),.052,朱,13,4)
   if not far:ball(add(p,(0,.66,0)),.075,金,5)
def palace():
 start('Legend palace')
 x=-14.35;y=9.35
 # 台基：从船尾甲板砌平，前后包金
 for s in(-1,1):quad([(x-3.4,8.2,s*4.0),(x+3.5,8.2,s*4.0),(x+3.5,y,s*4.0),(x-3.4,y,s*4.0)],朱,13)
 for q in(x-3.4,x+3.5):quad([(q,8.2,-4.0),(q,8.2,4.0),(q,y,4.0),(q,y,-4.0)],朱,13)
 for s in(-1,1):rod((x-3.4,y-.22,s*4.03),(x+3.5,y-.22,s*4.03),.07,金,13,4);rod((x-3.4,8.75,s*4.03),(x+3.5,8.75,s*4.03),.05,金,13,4)
 rod((x+3.53,y-.22,-4.),(x+3.53,y-.22,4.),.07,金,13,4);rod((x-3.43,y-.22,-4.),(x-3.43,y-.22,4.),.07,金,13,4)
 for s in(-1,1):                                                    # 台基侧面一格格的描金壶门
  for i in range(6):
   a=x-3.25+1.1*i;z=s*4.03;quad([(a,8.86,z),(a+.98,8.86,z),(a+.98,9.05,z),(a,9.05,z)],金,13)
 for q,d in((x-3.4,-1),(x+3.5,1)):
  for i in range(7):
   a=-3.85+1.11*i;f=lambda k,y0,y1,c:quad([(q+d*k,y0,a+.06+k),(q+d*k,y0,a+1.0-k),(q+d*k,y1,a+1.0-k),(q+d*k,y1,a+.06+k)],c,13);f(.02,8.32,9.02,金);f(.04,8.38,8.96,0x7c1c14);b=(q+d*.05,8.67,a+.53);quad([add(b,(0,.20,0)),add(b,(0,0,.28)),add(b,(0,-.20,0)),add(b,(0,0,-.28))],金,13)
 terrace((x+.05,y,0),3.5,4.05,1)
 for hx,hz,h,nx,nz,ov,rise in((2.75,3.2,1.55,4,5,.95,.70),(2.2,2.55,1.35,4,4,.90,.64),(1.65,1.9,1.20,3,3,.85,.58),(1.12,1.28,1.05,2,2,.85,1.05)):
  storey((x,y,0),hx,hz,h,nx,nz);top=hx==1.12
  roof((x,y+h,0),hx,hz,ov,rise,.12 if top else hx*.80,.12 if top else hz*.80,top)
  y+=h+rise*(.62 if not top else 1)
  if not top:terrace((x,y+.05,0),hx*.80+.28,hz*.80+.28,0)
  y+=.05
def build():dragon();far or legs();knee();trim();palace()
