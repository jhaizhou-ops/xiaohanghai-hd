"""飞翔的荷兰人号，照设计图“荷兰人乙”用代码造：5 型的船身，加高的烂舷墙（缺板处露肋、透鬼火）、鲸骨栏、冰柱、海草，船头一座冰浪撞角，船尾哥特式尖塔。
名字带 ice、glow 的两件走冰和鬼火那套着色（livery.inc 的 legendSkin），木头走船板自己的贴图。炮窗：底船各炮窗的中心，legend.py 量好传进来。"""
import random
R=random.Random(1641)
朽,梁,霜,骨,草,火=0x2a2521,0x191614,0xb4c4c6,0xb9b19b,0x25342a,0x59d89a
冰色=(0xa9dce4,0x7fc3d2,0xc9ecf0,0x5fa9bd,0xe6f6f8)
def noise(x,y,z):                                                    # 三维值噪声，0…1
 def h(i,j,k):n=(i*374761393+j*668265263+k*2147483647*3)&0xffffffff;n=((n^(n>>13))*1274126177)&0xffffffff;return((n^(n>>16))&0xffff)/65535.
 i,j,k=int(x//1),int(y//1),int(z//1);u,v,w=x-i,y-j,z-k;u,v,w=(t*t*(3-2*t) for t in(u,v,w));L=lambda a,b,t:a+(b-a)*t
 return L(L(L(h(i,j,k),h(i+1,j,k),u),L(h(i,j+1,k),h(i+1,j+1,k),u),v),L(L(h(i,j,k+1),h(i+1,j,k+1),u),L(h(i,j+1,k+1),h(i+1,j+1,k+1),u),v),w)
def ridge(p,f):return 1-abs(2*noise(p[0]*f+7,p[1]*f*1.3+3,p[2]*f+11)-1)      # 起棱的噪声
def tone(a,b,c,deep=0.):                                              # 冰面的颜色：朝上的积霜，朝下和凹处发青
 n=norm(cross(sub(b,a),sub(c,a)));m=mul(add(add(a,b),c),1/3);out=n[1];k=noise(m[0]*2.3,m[1]*2.3,m[2]*2.3)
 t=max(0,min(1,.40+.62*out+.45*(k-.5)-deep));L=(0x2f7f96,0x5cacc0,0x92d1de,0xc6e8ee,0xf1f9fa);return L[min(4,int(t*5))]
def icicle(p,l,r=.05):
 q=add(p,(0,-l,0));n=3 if far else 4;E=[add(p,(r*cos(2*pi*i/n),.02,r*sin(2*pi*i/n))) for i in range(n)]
 for i in range(n):tri([E[i-1],E[i],q],冰色[i%5],13)
def ram():
 start('Legend glaze')
 # 冰壳：顺着船艏往两舷漫，越往后越薄，边缘参差。船头那座大冰是雕件，见 legend.py
 A,B_=(64,30) if not far else (16,8);H=lambda i,j:(17.7-7.4*i/A,-1.3+7.0*j/B_)
 for s in(-1,1):
  G=[]
  for i in range(A+1):
   r=[]
   for j in range(B_+1):
    x,h=H(i,j);q=on(x,h,s,0.);f=max(0,1-i/A);w=2.2+3.6*noise(h*1.1+s*5,3.1,s*2.)+1.4*ridge((0,h*2.0,s*4.),1.1)
    t=.55*f**1.2*(.35+.8*ridge(q,.60))+.16*ridge(q,1.5)*f**.6-.05-max(0,(17.7-x)-w)*.16-max(0,-.4-h)*.35*(1+ridge(q,1.2))-max(0,h-4.7)*.30;r.append((on(x,h,s,.035+1.25*max(0,t)*f**.4),max(0,t)))
   G.append(r)
  for i in range(A):
   for j in range(B_):
    a,b,c,d=G[i][j],G[i+1][j],G[i+1][j+1],G[i][j+1]
    if max(a[1],b[1],c[1],d[1])<=0:continue
    for f in((a,b,c),(a,c,d)):
     n=cross(sub(f[1][0],f[0][0]),sub(f[2][0],f[0][0]));f=f if n[2]*s>0 else (f[0],f[2],f[1])
     for q in f:put(q[0],int(min(1.,q[1]/.55)*255),13,0,(0,0))      # 颜色里放厚度，legend.py 写进 uv
 start('Legend ice under the prow')
 K=[(14.0,.9,1.0,1.05),(15.6,2.0,2.0,1.45),(17.2,3.3,2.35,1.40),(18.6,4.7,1.9,1.05),(20.2,6.3,1.0,.60)]      # 冰芯：把雕件和船艏之间填实
 n,m=(16,16) if not far else (6,8);G=[]
 for i in range(n+1):
  t=i/n*(len(K)-1);k=min(len(K)-2,int(t));p,q=K[k],K[k+1];x,y,a,b=(p[c]+(q[c]-p[c])*(t-k) for c in range(4));G.append([])
  for j in range(m):e=2*pi*j/m;q=(x+.25*sin(e),y+a*sin(e),b*cos(e));g=.30*(ridge(q,.8)-.55)+.14*(ridge(q,2.2)-.5);G[-1].append(add(q,(0,g*sin(e),g*cos(e))))
 for i in range(n):
  for j in range(m):
   for f in((G[i][j-1],G[i][j],G[i+1][j]),(G[i][j-1],G[i+1][j],G[i+1][j-1])):tri(f,0x8fc4d0,13)
 for i in range(64 if not far else 16):                               # 浪底一排排冰锥，长短错落，越往前越长
  t=R.random();x=16.8+8.6*t;y=.5+1.02*(x-16.8);z=R.uniform(-1,1)*(1.25-.95*t);icicle((x,y+.25,z),R.uniform(.4,1.2)*(1.25-.6*t),R.uniform(.06,.12))
def row(a,b,n):return [a+(b-a)*i/n for i in range(n+1)]
墙=5.75;头,尾=13.2,-13.0
def bulwark():
 start('Legend rotten bulwark')
 n=5;lo=3.72;gap={(j,k) for j in range(5) for k in range(13) if R.random()<(.17 if j else .04)}
 for j in range(n):                                                   # 五道板，一截一截，缺的地方空着
  a=lo+(墙-lo)*j/n;b=a+(墙-lo)/n-.05
  for k in range(13):
   x0=尾+(头-尾)*k/13;x1=x0+(头-尾)/13-.02
   for s in(-1,1):
    if (j,(k+(3 if s>0 else 0))%13) in gap:
     if far:缺.append(([on(x0,a,s,.05),on(x1,a,s,.05),on(x1,b,s,.05),on(x0,b,s,.05)],(0x2f8a63,0x3da676)[k%2]))
     continue
    d=.15+R.uniform(-.025,.035);w=R.uniform(-.035,.035);m=.5*(x0+x1);c=(朽,0x231f1c,0x332c27)[R.randrange(3)]
    for u,v in((x0,m),(m,x1)) if not far else((x0,x1),):quad([on(u,a+w,s,d),on(v,a,s,d),on(v,b,s,d),on(u,b+w,s,d)],c,1)
    if not far:quad([on(x0,b+w,s,d),on(x1,b,s,d),on(x1,b,s,d-.12),on(x0,b+w,s,d-.12)],霜,13)
 for s in(-1,1):                                                      # 里侧一层烂板，挡住鬼火，从甲板上看不成一条绿带
  for k in range(13):a,b=尾+(头-尾)*k/13,尾+(头-尾)*(k+1)/13;quad([on(a,3.7,s,-.13),on(b,3.7,s,-.13),on(b,墙-.05,s,-.17),on(a,墙-.05,s,-.17)],(朽,0x231f1c)[k%2],1)
 for x in row(尾,头,26 if not far else 9):                            # 肋骨顶着船板，伸出墙头
  for s in(-1,1):arc([on(x,3.5,s,.02),on(x,4.7,s,.10),on(x,墙+.16,s,.02)],.085,梁,4,4)
 bead(尾,头,lo,.13,梁,.15,0);bead(尾,头,墙+.02,.10,梁,.08,0);bead(尾,头,墙+.12,.045,霜,.09)
 for h in(1.15,3.72):bead(-14.6,14.2,h,.05,霜,.17)
 # 鲸骨栏：一根根肋骨往外弯再收尖
 start('Legend whale ribs')
 for i,x in enumerate(row(尾+.6,头-.5,17 if not far else 8)):
  for s in(-1,1):
   k=1.05+.45*sin(i*2.1)**2;a=on(x,墙-.55,s,.16);P=[a,add(a,(.05,.75*k,s*.42*k)),add(a,(-.02,1.45*k,s*.46*k)),add(a,(-.20,2.05*k,s*.12*k))]
   n=9 if not far else 3;L=[]
   for j in range(n+1):
    t=j/n*3;e=min(2,int(t));u=t-e;w=[P[max(0,e-1)],P[e],P[e+1],P[min(3,e+2)]];L.append(tuple(.5*(2*w[1][z]+(w[2][z]-w[0][z])*u+(2*w[0][z]-5*w[1][z]+4*w[2][z]-w[3][z])*u*u+(3*w[1][z]-w[0][z]-3*w[2][z]+w[3][z])*u**3) for z in range(3)))
   for j in range(n):W=lambda t:.135*(1-t)**.55+.012;rod(L[j],L[j+1],W(j/n),骨,13,6,W((j+1)/n))
   if not far:rod(add(a,(-.17,.12,s*.02)),add(a,(.17,.12,s*.02)),.06,0x4a3b2c,3,4);rod(add(a,(-.17,.27,s*.05)),add(a,(.17,.27,s*.05)),.06,0x4a3b2c,3,4)
 start('Legend weed')
 for i in range(60 if not far else 16):                               # 海草：一条条贴着船舷往下挂
  x=R.uniform(-14,13.5);h=R.choice((1.12,3.68,.35));L=R.uniform(.5,1.35);s=R.choice((-1,1));w=R.uniform(.06,.15);y=lambda t,e:on(x+e*w*(1-.7*t)+.10*sin(5*t+i),h-L*t,s,.20)
  for j in range(3):quad([y(j/3,-1),y(j/3,1),y((j+1)/3,1),y((j+1)/3,-1)],(草,0x31422f,0x1c2a24)[i%3],13)
def glow():
 start('Legend glow')
 for x,h in 炮窗:
  for s in(-1,1):
   quad([on(x-.21,h-.27,s,.03),on(x+.21,h-.27,s,.03),on(x+.21,h+.27,s,.03),on(x-.21,h+.27,s,.03)],0x35956a,13)      # 炮窗里头的光，开着才看得见
   quad([on(x-.23,h+.395,s,.10),on(x+.23,h+.395,s,.10),on(x+.20,h+.43,s,.10),on(x-.20,h+.43,s,.10)],火,13)      # 门缝漏出来的一线
 for f,c in 缺:quad(f,c,13)                                              # 远看只在缺板的洞里放亮片：引擎把远船挨得近的点并成一格，整条光带会和里侧的烂板串位，从甲板上看成一条绿
 for s in(-1,1) if not far else():                                    # 舷墙里头透出来的光，从缺板处看见
  for k in range(26):
   a,b=尾+(头-尾)*k/26,尾+(头-尾)*(k+1)/26;quad([on(a,3.75,s,-.06),on(b,3.75,s,-.06),on(b,墙-.1,s,-.10),on(a,墙-.1,s,-.10)],(0x2f8a63,0x3da676,0x2b7d5a,0x37986c)[(k*7)%4],13)
 for f in 亮:quad(f,火,13)
 for p,r in 灯:ball(p,r,火,8)
亮=[];灯=[];缺=[]
def lancet(at,w,h,lit=True):                                          # 尖拱窗：石框、两扇小尖拱、鬼火
 P=lambda f,g,d:at(f*w,g*h,d);n=6 if not far else 3
 def arch(x0,x1,top,d):
  c=.5*(x0+x1);return [P(x0,0,d)]+[P(x0+(c-x0)*t/n,top*(.62+.38*sin(pi/2*t/n)),d) for t in range(n+1)]+[P(x1+(c-x1)*(1-t/n),top*(.62+.38*sin(pi/2*(1-t/n))),d) for t in range(1,n+1)]+[P(x1,0,d)]
 o=arch(-.5,.5,1.,.05)
 if lit:
  c=P(0,.45,.03)
  L=arch(-.45,.45,.94,.03) if not far else [P(-.45,0,.03),P(-.45,.6,.03),P(0,.94,.03),P(.45,.6,.03),P(.45,0,.03)]
  for a,b in zip(L,L[1:]):亮.append([c,a,b,b])
 if far:                                                              # 远看：石框就是一圈平片
  for a,b,c,d in zip(o,o[1:],arch(-.60,.60,1.14,.06),arch(-.60,.60,1.14,.06)[1:]):quad([a,b,d,c],霜,13)
  return
 path(o,.055,梁,0,5);path([add(q,(0,.02,0)) for q in arch(-.56,.56,1.10,.06)],.030,霜,13,3)
 if not far:
  rod(P(0,0,.06),P(0,.70,.06),.035,梁,0,4);path(arch(-.45,0,.72,.06),.024,梁,0,3);path(arch(0,.45,.72,.06),.024,梁,0,3)
  for g in(.2,.4,.6):rod(P(-.45,g,.055),P(.45,g,.055),.014,梁,0,3)
def pinnacle(p,k):                                                    # 小尖塔：方墩、四面山花、尖锥、顶花
 a=.17*k;box(add(p,(0,.35*k,0)),(2*a,.70*k,2*a),朽,1);t=add(p,(0,.70*k,0));E=[add(t,(sx*a*1.25,0,sz*a*1.25)) for sx,sz in((-1,-1),(1,-1),(1,1),(-1,1))];top=add(t,(0,1.75*k,0))
 for i in range(4):tri([E[i-1],E[i],top],(朽,梁)[i%2],1);rod(E[i],top,.028*k,霜,13,3,.012)
 ball(add(top,(0,.03,0)),.07*k,霜,5)
def tower():
 start('Legend gothic tower')
 cx=-15.55;y=3.3;F=[(2.45,2.55,2.0),(2.15,2.30,1.75),(1.85,2.02,1.65),(1.52,1.70,1.6),(1.20,1.36,1.5)]      # 每层：半长、半宽、层高，越高越小
 # 底托：从船尾两角接上去
 for s in(-1,1):
  for i in range(5):
   a,b=i/5,(i+1)/5;p=lambda u,v:lerp(side(-16.95+3.6*u,1.9+.3*u,s,.02),(cx-2.45+4.9*u,y,s*2.55),v);quad([p(a,0),p(b,0),p(b,1),p(a,1)],朽,1)
   arc([p(a+.1,0),add(p(a+.1,.5),(0,-.1,s*.10)),p(a+.1,1)],.075,梁,5,4)
 for i in range(6):
  a,b=-1+2*i/6,-1+2*(i+1)/6;quad([(-16.9,2.0,a*.9),(-16.9,2.0,b*.9),(cx-2.45,y,b*2.55),(cx-2.45,y,a*2.55)],朽,1);m=(a+b)/2;arc([(-16.9,2.0,m*.9),(-17.6,2.35,m*1.6),(cx-2.45,y,m*2.55)],.075,梁,5,4)
 for v,(hx,hz,h) in enumerate(F):
  W=[((cx-hx,-hz),(0,1),2*hz,(-1,0),4 if v<3 else 3 if v<4 else 2),((cx+hx,-hz),(0,1),2*hz,(1,0),4 if v<3 else 3 if v<4 else 2),((cx-hx,hz),(1,0),2*hx,(0,1),4 if v<2 else 3 if v<4 else 2),((cx-hx,-hz),(1,0),2*hx,(0,-1),4 if v<2 else 3 if v<4 else 2)]
  for o,d,L,nn,n in W:
   at=lambda f,g,k:(o[0]+d[0]*f+nn[0]*k,y+g,o[1]+d[1]*f+nn[1]*k);m=3 if not far else 1
   for j in range(m*2):quad([at(0,h*j/(m*2),0),at(L,h*j/(m*2),0),at(L,h*(j+1)/(m*2)-.02,0),at(0,h*(j+1)/(m*2)-.02,0)],(朽,0x231f1c,0x302a25)[(j+v)%3],1)
   w=L/n
   for i in range(n):
    c=(i+.5)*w;lancet(lambda f,g,k,c=c:at(c+f,h*.17+g,k),w*.62,h*.66)
    if not far:
     for t in(0,1):rod(at(i*w+t*w,0,.05),at(i*w+t*w,h*.92,.05),.07,梁,0,5,.05) if t==0 else None
   for g,r,c,k in((.03,.10,梁,.06),(.96,.12,梁,.08),(.995,.05,霜,.13)):rod(at(-.05,h*g,k),at(L+.05,h*g,k),r,c,0 if c==梁 else 13,4)
   if not far:
    for i in range(round(L/.34)):icicle(at((i+.3+.5*R.random())*.34,h*.93,.14),R.uniform(.18,.75),.045)
  z=y+h;nx,nz=(F[v+1][:2] if v<4 else (0,0));quad([(cx-hx,z,-hz),(cx+hx,z,-hz),(cx+hx,z,hz),(cx-hx,z,hz)],朽,1)
  for sx in(-1,1):
   for sz in(-1,1):
    p=(cx+sx*hx,y,sz*hz);box(add(p,(sx*.05,h*.5,sz*.05)),(.26,h,.26),梁,1);pinnacle(add(p,(sx*.05,h,sz*.05)),.78 if v<4 else .95)
    if v<4:arc([add(p,(sx*.12,h*.75,sz*.12)),add(p,(-sx*.02,h+.75,-sz*.02)),(cx+sx*nx,z+1.15,sz*nz)],.06,梁,5,4)      # 飞扶壁
  if v in(1,3):                                                       # 外廊：石栏杆和托臂
   a,b=hx+.38,hz+.38;E=[(cx-a,z,-b),(cx+a,z,-b),(cx+a,z,b),(cx-a,z,b)]
   for p,q in zip(E,E[1:]+E[:1]):
    quad([p,q,(cx+(q[0]-cx)*hx/a,z-.28,q[2]*hz/b),(cx+(p[0]-cx)*hx/a,z-.28,p[2]*hz/b)],朽,1);rod(p,q,.07,梁,0,4);rod(add(p,(0,.55,0)),add(q,(0,.55,0)),.06,梁,0,4);rod(add(p,(0,.61,0)),add(q,(0,.61,0)),.03,霜,13,3);L=sqrt(sum((i-j)**2 for i,j in zip(p,q)));n=round(L/(.42 if not far else 1.2))
    for i in range(n):c=lerp(p,q,(i+.5)/n);rod(c,add(c,(0,.55,0)),.035,梁,0,4)
  y=z
 # 主尖顶：八棱高锥，四面小老虎窗，顶上一盏灯
 hx,hz,_=F[4];n=8;E=[(cx+hx*1.06*cos(2*pi*(i+.5)/n)*1.08,y,hz*1.06*sin(2*pi*(i+.5)/n)*1.08) for i in range(n)];top=(cx,y+5.6,0)
 for i in range(n):
  p,q=E[i-1],E[i]
  for j in range(5 if not far else 2):
   k=5 if not far else 2;a,b=j/k,(j+1)/k;quad([lerp(p,top,a),lerp(q,top,a),lerp(q,top,b*.985),lerp(p,top,b*.985)],(朽,0x231f1c)[(i+j)%2],1)
  rod(q,top,.055,梁,0,4,.02)
  if not far:
   for j in range(1,9):c=lerp(q,top,j/9.5);d=norm((c[0]-cx,.4,c[2]));tri([add(c,(0,-.07,0)),add(c,mul(d,.20*(1-j/14))),add(c,(0,.12,0))],霜,13)      # 脊上的卷叶
 for a in(0,pi/2,pi,3*pi/2):
  d=(cos(a),0,sin(a));e=(-sin(a),0,cos(a));b=add((cx,y+.35,0),mul(d,(hx if a in(0,pi) else hz)*.80));lancet(lambda f,g,k,b=b,d=d,e=e:add(add(b,mul(e,f)),add((0,g,0),mul(d,k+.10))),.55,1.0)
 rod(top,add(top,(0,.9,0)),.05,梁,0,5,.02);灯.append((add(top,(0,.18,0)),.17))
 for s in(-1,1):灯.append(((cx-2.62,3.3+2.0+1.75+.95,s*2.35),.17))
 # 船头斜桅：断过又绑起来，挂满冰
 start('Legend bowsprit')
 a,b=(13.6,6.3,0),(25.6,9.72,0);rod(a,b,.27,梁,0,8 if not far else 5,.12,cap=True)
 for t in(.30,.34,.38,.42):p,q=lerp(a,b,t-.010),lerp(a,b,t+.010);rod(p,q,.31,0x3b3f42,2,8,cap=True)
 rod(add(lerp(a,b,.24),(0,.24,.10)),add(lerp(a,b,.52),(0,.20,.10)),.12,朽,0,6,.10,cap=True)
def hang():
 start('Legend ice drips')
 for i in range(150 if not far else 24):                              # 舷上三道腰线底下的冰柱
  x=R.uniform(-14.2,13.6);s=R.choice((-1,1));h=R.choice((3.66,墙,1.08));icicle(on(x,h,s,.17),R.uniform(.15,.62),.045)
 for i in range(22 if not far else 6):t=R.uniform(.3,.97);p=lerp((13.6,6.3,0),(25.6,9.72,0),t);icicle(add(p,(0,-.12,0)),R.uniform(.25,.8),.05)
def build():ram();bulwark();tower();hang();glow()
