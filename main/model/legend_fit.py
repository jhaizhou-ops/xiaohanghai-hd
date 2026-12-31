"""造新船壳的通用件。legend.py 先执行 legend_kit.py，再执行这份，再执行各船自己的脚本；quad、box、rod、path、side、on、strip、bead、ball、arc、urn 都现成。
坐标是船身单位：x 朝船头（船身约 -18 到 18），y 朝上，0 是水面，z 右舷为正。side(x,h,s,d)：底船船舷在 x 处、离甲板基准高 h、s 舷、往外 d 的一点。
多数件画在“面”上：面是一个函数 p(u,v,o)，u、v 从 0 到 1，o 往外多远。拼法：先用 house() 立一层船楼，拿到它的几面，再往面上摆窗、栏杆、盾。
三角很贵：近看整船不过 21.7 万（底船留下的帆、炮、桅约 5 到 8 万），远看（far 为真）不过 6.4 万，所以细件在 far 时要少画或不画。
躲开的坑：两层颜色不同的面至少错开 .02；杆件两头要插进别的东西里；凡是自己加的件都 start('Legend 名字')。画完跑 交接/创新/新船型/工具/体检.py。"""
def shades(c,ks=(1,.93,1.06,.89)):return [tint(c,k) for k in ks]
def surf(p,n,m,c,mat=1,o=0.,u0=0.,u1=1.,v0=0.,v1=1.):               # 把一块面铺满：c 是颜色，或 c(i,j)
 if far:n,m=max(1,(n+1)//2),max(1,(m+1)//2)
 for i in range(n):
  for j in range(m):
   a,b,d,e=u0+(u1-u0)*i/n,u0+(u1-u0)*(i+1)/n,v0+(v1-v0)*j/m,v0+(v1-v0)*(j+1)/m;quad([p(a,d,o),p(b,d,o),p(b,e,o),p(a,e,o)],c(i,j) if callable(c) else c,mat)
def planked(p,n,rows,c,mat=1,o=0.):                                 # 一条条横板：深浅不一，板缝一道暗线
 S=shades(c)
 for j in range(rows if not far else max(1,(rows+1)//2)):
  r=rows if not far else max(1,(rows+1)//2);a,b=j/r,(j+1)/r
  surf(p,n,1,lambda i,_:S[(j*3+i//2)%4],mat,o,0,1,a,b)
  if not far and j:g=.018;surf(p,max(1,n//2),1,tint(c,.55),mat,o+.012,0,1,a-g/2,a+g/2)
def patch(p,a,b,c,d,col,o,mat=13):quad([p(a,c,o),p(b,c,o),p(b,d,o),p(a,d,o)],col,mat)      # 面上贴一块
def hullface(x0,x1,h0,h1):                                          # 底船船舷上的一段当成面，返回左右两面
 def f(s):return lambda u,v,o=0.:side(x0+(x1-x0)*u,h0+(h1-h0)*v,s,.03+o)
 return f(1),f(-1)
def skin(a,b,lo,hi,c,rows=6,d=.045,step=1.3,mat=1):                 # 整段船舷覆一层自己的船板（底船的炮窗要露出来的那几行别盖，用 lo、hi 让开）
 S=shades(c);n=max(2,round((b-a)/(step*(2 if far else 1))));rows=rows if not far else max(1,(rows+1)//2)
 for s in(-1,1):
  for j in range(rows):
   p,q=lo+(hi-lo)*j/rows,lo+(hi-lo)*(j+1)/rows;w=d+(.0 if far else .016*(j%2))
   for i in range(n):
    x,y=a+(b-a)*i/n,a+(b-a)*(i+1)/n;quad([on(x,p,s,w),on(y,p,s,w),on(y,q,s,w),on(x,q,s,w)],S[(j*3+i//3)%4],mat)
   if not far:quad([on(a,q,s,w),on(b,q,s,w),on(b,q,s,w-.03),on(a,q,s,w-.03)],tint(c,.5),mat) if 0 else None
def wale(a,b,h,t,d,c,mat=0,step=1.2,base=.02):                      # 护舷木：一条凸出来的方木，h 中线，t 高，d 凸多少
 n=max(2,round((b-a)/(step*(2 if far else 1))))
 for s in(-1,1):
  P=[(a+(b-a)*i/n) for i in range(n+1)]
  for x,y in zip(P,P[1:]):
   A=[on(x,h-t/2,s,base),on(x,h-t/2,s,d),on(x,h+t/2,s,d),on(x,h+t/2,s,base)];B=[on(y,h-t/2,s,base),on(y,h-t/2,s,d),on(y,h+t/2,s,d),on(y,h+t/2,s,base)]
   for k in range(3):quad([A[k],B[k],B[k+1],A[k+1]],(tint(c,.7),c,tint(c,1.15))[k],mat)
  for x in(a,b):quad([on(x,h-t/2,s,base),on(x,h-t/2,s,d),on(x,h+t/2,s,d),on(x,h+t/2,s,base)],c,mat)
def rider(x,lo,hi,w,d,c,mat=0,n=6):                                 # 竖肋：贴着船舷从 lo 到 hi
 n=n if not far else 2
 for s in(-1,1):
  for i in range(n):
   a,b=lo+(hi-lo)*i/n,lo+(hi-lo)*(i+1)/n;L=lambda h,e,q:on(x+e*w/2,h,s,q)
   quad([L(a,-1,d),L(a,1,d),L(b,1,d),L(b,-1,d)],c,mat);[quad([L(a,e,.0),L(a,e,d),L(b,e,d),L(b,e,.0)],tint(c,.75),mat) for e in(-1,1)]
  quad([on(x-w/2,hi,s,0),on(x+w/2,hi,s,0),on(x+w/2,hi,s,d),on(x-w/2,hi,s,d)],tint(c,1.1),mat);quad([on(x-w/2,lo,s,0),on(x+w/2,lo,s,0),on(x+w/2,lo,s,d),on(x-w/2,lo,s,d)],tint(c,.6),mat)
# —— 船楼 ——
def house(S,c,floor=None,rows=5,mat=1,roof=True,front=True,back=True,bottom=False):
 """一层船楼。S：从船尾到船头几站，每站 (x, 下沿 y, 上沿 y, 下沿半宽, 上沿半宽)。c 墙板颜色。返回 dict：右、左、尾、头 四面 p(u,v,o)，顶 = 各站 (x, y, 半宽)。
 两侧的面 u 从船尾到船头；尾、头两面 u 从左舷到右舷。"""
 def at(u):
  t=u*(len(S)-1);k=min(len(S)-2,int(t));f=t-k;return [a+(b-a)*f for a,b in zip(S[k],S[k+1])]
 def f(s):
  def p(u,v,o=0.):
   x,a,b,w,q=at(u);l=sqrt((b-a)**2+(q-w)**2) or 1;return(x,a+(b-a)*v-o*(q-w)/l,s*(w+(q-w)*v+o*(b-a)/l))
  return p
 def e(k,g):
  x,a,b,w,q=S[k];return lambda u,v,o=0.:(x+g*o,a+(b-a)*v,(2*u-1)*(w+(q-w)*v))
 R=dict(右=f(1),左=f(-1),尾=e(0,-1),头=e(-1,1),顶=[(x,b,q) for x,a,b,w,q in S]);n=3*(len(S)-1)
 planked(R['右'],n,rows,c,mat);planked(R['左'],n,rows,c,mat)
 if back:planked(R['尾'],4,rows,c,mat)
 if front:planked(R['头'],4,rows,c,mat)
 for (x,b,q),(X,B,Q) in zip(R['顶'],R['顶'][1:]):
  if roof:quad([(x,b,-q),(X,B,-Q),(X,B,Q),(x,b,q)],floor or tint(wood,1.),1)
 if bottom:
  for a,b in zip(S,S[1:]):quad([(a[0],a[1],-a[3]),(b[0],b[1],-b[3]),(b[0],b[1],b[3]),(a[0],a[1],a[3])],tint(c,.5),mat)
 return R
def edge(p,v,r,c,o=.05,n=8,mat=13,u0=0.,u1=1.,k=5):                 # 沿面的一条横线脚
 n=n if not far else max(2,n//2);path([p(u0+(u1-u0)*i/n,v,o) for i in range(n+1)],r,c,mat,k)
def post(p,u,r,c,o=.05,v0=0.,v1=1.,mat=13,k=5):rod(p(u,v0,o),p(u,v1,o),r,c,mat,k)
def rail(p,n,h,c,c2=None,o=0.,style='瓶',v=1.,u0=0.,u1=1.,mat=13):   # 站在面上沿的栏杆：'瓶' 花瓶柱，'杆' 直杆，'板' 实心栏板，'格' 交叉木格
 c2=c2 or c;up=lambda u,y,q=0.:add(p(u,v,o+q),(0,y,0));U=[u0+(u1-u0)*i/n for i in range(n+1)]
 path([up(u,h) for u in (U if not far else U[::2]+[U[-1]])],.06,c,mat,5);path([up(u,.05) for u in (U if not far else U[::2]+[U[-1]])],.045,c,mat,4)
 if style=='板':
  for a,b in zip(U,U[1:]):quad([up(a,0),up(b,0),up(b,h),up(a,h)],c2,mat)
 for i,u in enumerate(U):
  if i%4==0 or style=='板':
   if i%4==0:rod(up(u,0),up(u,h+.12),.075,c,mat,4,cap=True)
  elif far:continue
  elif style=='瓶':a,m,b=up(u,.06),up(u,h*.45),up(u,h-.03);rod(a,m,.028,c2,mat,4,.06);rod(m,b,.06,c2,mat,4,.028)
  elif style=='杆':rod(up(u,.04),up(u,h),.032,c2,mat,3)
 if style=='格' and not far:
  for a,b in zip(U,U[1:]):rod(up(a,.05),up(b,h),.025,c2,mat,3);rod(up(b,.05),up(a,h),.025,c2,mat,3)
# —— 面上的格子 ——
def arch(kind,f):                                                   # 拱的形状：f 从 -1 到 1，返回 0（拱脚）到 1（拱顶）
 a=abs(f)
 if kind=='圆':return sqrt(max(0.,1-a*a))
 if kind=='尖':return 1-a**1.45
 if kind=='花':return max(0.,(1-a**1.5)*.86+.14*abs(cos(a*pi*2.5))) if a<.999 else 0.   # 莫卧儿花瓣拱
 return 1.
def window(p,a,b,c,d,frame,glass=None,kind='圆',rise=.3,o=.03,mullion=True,deep=0x14100d):
 """一扇窗：u 从 a 到 b，v 从 c 到 d，上头 rise 那一截是拱。kind：'圆' '尖' '花' '方'。glass 默认 窗（夜里会亮）；想要黑洞洞的就给 deep。"""
 glass=窗 if glass is None else glass;n=(8 if kind!='方' else 1) if not far else (3 if kind!='方' else 1);m=(a+b)/2;w=(b-a)/2;s=d-(d-c)*(rise if kind!='方' else 0)
 top=lambda t:s+(d-s)*arch(kind,2*t-1) if kind!='方' else d
 for i in range(n):
  x,y=i/n,(i+1)/n;quad([p(a+2*w*x,c,o),p(a+2*w*y,c,o),p(a+2*w*y,top(y),o),p(a+2*w*x,top(x),o)],glass,13)
 if far:return
 L=[p(a,c,o+.03)]+[p(a+2*w*i/n,top(i/n),o+.03) for i in range(n+1)]+[p(b,c,o+.03)];path(L,.035,frame,13,4);rod(p(a-.1*w,c,o+.05),p(b+.1*w,c,o+.05),.05,frame,13,4)
 if mullion:rod(p(m,c,o+.02),p(m,top(.5),o+.02),.018,frame,13,3);[rod(p(a,c+(s-c)*t,o+.02),p(b,c+(s-c)*t,o+.02),.014,frame,13,3) for t in(.36,.72)]
def windows(p,n,c,d,frame,u0=0.,u1=1.,gap=.28,**k):                 # 一排窗
 for i in range(n):a,b=u0+(u1-u0)*i/n,u0+(u1-u0)*(i+1)/n;g=(b-a)*gap/2;window(p,a+g,b-g,c,d,frame,**k)
def panels(p,n,c,d,cols,rim,u0=0.,u1=1.,gap=.12,o=.03,flower=None):  # 一排彩画板，中间可以点一朵花
 for i in range(n):
  a,b=u0+(u1-u0)*i/n,u0+(u1-u0)*(i+1)/n;g=(b-a)*gap/2;a+=g;b-=g;patch(p,a,b,c,d,rim,o)
  h=(b-a)*.07;q=(d-c)*.10;patch(p,a+h,b-h,c+q,d-q,cols[i%len(cols)],o+.025)
  if flower and not far:
   m=lambda x,y:p((a+b)/2+(b-a)*x,(c+d)/2+(d-c)*y,o+.05);C=m(0,0)
   for k in range(8):t,r=2*pi*k/8,2*pi*(k+1)/8;tri([C,m(.26*cos(t),.32*sin(t)),m(.17*cos((t+r)/2),.21*sin((t+r)/2))],flower,13);tri([C,m(.17*cos((t+r)/2),.21*sin((t+r)/2)),m(.26*cos(r),.32*sin(r))],flower,13)
def vine(p,n,v,amp,c,o=.05,r=.028,u0=0.,u1=1.):                     # 一条缠枝：波浪主茎，弯里一片叶
 if far:return
 L=[p(u0+(u1-u0)*i/(n*8),v+amp*sin(2*pi*i/8),o) for i in range(n*8+1)];path(L,r,c,13,3)
 for i in range(n*2):
  t=(i+.5)/(2*n);u=u0+(u1-u0)*t;s=1 if i%2==0 else -1;w=(u1-u0)/n*.15;tri([p(u-w,v-s*amp*.1,o),p(u+w,v-s*amp*.1,o),p(u,v-s*amp*.85,o)],c,13)
def shield(p,u,v,w,h,cols,rim,o=.05,kind='盾'):                      # 一面盾：四分色，底下尖
 L=[(-1,1),(1,1),(1,-.15),(0,-1),(-1,-.15)] if kind=='盾' else [(cos(2*pi*i/8),sin(2*pi*i/8)) for i in range(8)];P=lambda x,y,q=0.:p(u+w*x,v+h*y,o+q);C=P(0,.1,.05)
 for i in range(len(L)):
  a,b=L[i-1],L[i];tri([C,P(*a),P(*b)],cols[i%len(cols)],13)
  if not far:rod(P(*a),P(*b),.03,rim,13,3)
 if not far:rod(C,add(C,mul(norm(sub(P(0,.1,1.),P(0,.1,0.))),.07)),.07,rim,13,6,.03,cap=True)
def shieldrow(p,n,v,w,h,sets,rim,u0=0.,u1=1.,**k):
 for i in range(n):shield(p,u0+(u1-u0)*(i+.5)/n,v,w,h,sets[i%len(sets)],rim,**k)
def gunhole(p,u,v,r,c,o=.04,gun=True,l=.55,g=.10,frame=.05):         # 船楼上的小炮眼：方框、黑洞、一截铜炮
 A=p(u,v,o);N=norm(sub(p(u,v,o+1.),A));e=1e-3;U=norm(sub(p(u+e,v,o),A));W=norm(cross(N,U));q=lambda x,y,z=0.:add(A,add(add(mul(U,x),mul(W,y)),mul(N,z)))
 quad([q(-r,-r),q(r,-r),q(r,r),q(-r,r)],0x0d0b0a,13)
 if far:return
 for a,b in(((-r,-r),(r,-r)),((r,-r),(r,r)),((r,r),(-r,r)),((-r,r),(-r,-r))):rod(q(*a,.02),q(*b,.02),frame,c,13,4)
 if gun:rod(q(0,0,-.05),q(0,0,l),g,brass,2,7,g*.78,cap=True);rod(q(0,0,l*.86),q(0,0,l),g*1.1,brass,2,7,cap=True)
def gunrow(p,n,v,r,c,u0=0.,u1=1.,**k):
 for i in range(n):gunhole(p,u0+(u1-u0)*(i+.5)/n,v,r,c,**k)
# —— 顶 ——
def tiles(P,n,m,c,lip=.05):                                         # 一片瓦面：P(u,v) v 从檐到脊；一垄垄筒瓦
 S=shades(c,(1,.86));N=n if not far else max(2,n//3);M=m if not far else max(1,m//2)
 for i in range(N):
  for j in range(M):quad([P(i/N,j/M),P((i+1)/N,j/M),P((i+1)/N,(j+1)/M),P(i/N,(j+1)/M)],S[i%2] if far else tint(c,.62),13)
 if not far:
  for i in range(n):
   for j in range(m):
    a,b=(i+.18)/n,(i+.82)/n;k=(i+.5)/n;A,B,C,D=P(a,j/m),P(b,j/m),P(b,(j+1)/m),P(a,(j+1)/m);E,F=add(P(k,j/m),(0,lip+.02,0)),add(P(k,(j+1)/m),(0,lip,0));quad([A,E,F,D],S[0],13);quad([E,B,C,F],S[1],13)
def hiproof(cx,y,cz,hx,hz,h,c,ridge,up=.35,over=0.,turn=False,m=4,cut=.42):
 """歇山、庑殿式瓦顶：中心 (cx,cz)，檐高 y，半长 hx（沿 x）、半宽 hz，顶高 h，四角翘 up。cut：正脊长占多少。返回脊两头的点。"""
 def E(a,b):                                                        # 檐口一点，a、b 从 -1 到 1，角上翘
  k=(abs(a)*abs(b))**4;return(cx+a*hx*(1+.05*k),y+up*k,cz+b*hz*(1+.05*k))
 r=max(0.,hx-hz)*1. if cut is None else hx*cut
 R=lambda a:(cx+a*r,y+h,cz)
 cur=lambda A,B,v:(A[0]+(B[0]-A[0])*v,A[1]+(B[1]-A[1])*(v**1.35),A[2]+(B[2]-A[2])*v)
 nx,nz=max(4,int(hx/.26)),max(4,int(hz/.26))
 for s in(-1,1):
  tiles(lambda u,v:cur(E(2*u-1,s),R(2*u-1),v),2*nx,m,c);tiles(lambda u,v:cur(E(s,2*u-1),R(s),v),2*nz,m,c)
  for t in(-1,1):path([cur(E(s,t),R(s),i/5) for i in range(6)],.075,ridge,13,5);q=E(s,t);rod(q,add(q,(.16*s,.16,.12*t)),.07,ridge,13,5,.02)
  path([E(-1+2*i/8,s) for i in range(9)],.055,ridge,13,4);path([E(s,-1+2*i/8) for i in range(9)],.055,ridge,13,4)
 # 檐底
 for s in(-1,1):
  for i in range(6):a,b=-1+i/3,-1+(i+1)/3;quad([E(a,s),E(b,s),(cx+b*hx*.6,y+.02,cz),(cx+a*hx*.6,y+.02,cz)],tint(c,.4),13)
 rod(add(R(-1),(-.15,.05,0)),add(R(1),(.15,.05,0)),.12,ridge,13,6)
 for s in(-1,1):q=add(R(s),(.12*s,.05,0));arc([q,add(q,(.10*s,.22,0)),add(q,(-.06*s,.42,0))],.07,ridge,6)
 return R(-1),R(1)
def onion(c,r,h,col,rim,n=16,rings=9,fin=True):                      # 洋葱顶：c 底圆心
 n=n if not far else 6;rings=rings if not far else 4;pr=[(1.0,0),(1.12,.12),(1.16,.24),(1.08,.40),(.86,.56),(.54,.70),(.26,.82),(.10,.92),(.03,1.)]
 def at(t):
  t*=len(pr)-1;k=min(len(pr)-2,int(t));f=t-k;return pr[k][0]+(pr[k+1][0]-pr[k][0])*f,pr[k][1]+(pr[k+1][1]-pr[k][1])*f
 R=[[(c[0]+r*at(i/rings)[0]*cos(2*pi*j/n),c[1]+h*at(i/rings)[1],c[2]+r*at(i/rings)[0]*sin(2*pi*j/n)) for j in range(n)] for i in range(rings+1)]
 for a,b in zip(R,R[1:]):
  for j in range(n):quad([a[j-1],a[j],b[j],b[j-1]],col if j%2 else tint(col,.94),13)
 path([(c[0]+r*1.06*cos(2*pi*j/n),c[1]+.02,c[2]+r*1.06*sin(2*pi*j/n)) for j in range(n+1)],.06*max(1,r),rim,13,5)
 if fin:t=(c[0],c[1]+h*.97,c[2]);rod(t,add(t,(0,.55*r+.15,0)),.045,rim,13,5,.015);ball(add(t,(0,.14,0)),.10+.03*r,rim,6)
def cupola(c,r,h,col,rim,n=20,rings=6,ribs=8,flat=1.):              # 半圆顶，带肋
 n=n if not far else 8;rings=rings if not far else 3;P=lambda i,j:(c[0]+r*cos(pi/2*i/rings)*cos(2*pi*j/n),c[1]+h*sin(pi/2*i/rings),c[2]+r*flat*cos(pi/2*i/rings)*sin(2*pi*j/n))
 for i in range(rings):
  for j in range(n):quad([P(i,j),P(i,j+1),P(i+1,j+1),P(i+1,j)],col if (j*ribs//n)%2 else tint(col,.88),13)
 path([P(0,j) for j in range(n+1)],.07,rim,13,5)
 if not far:
  for k in range(ribs):path([P(i,k*n/ribs) for i in range(rings+1)],.04,rim,13,4)
 t=(c[0],c[1]+h,c[2]);rod(add(t,(0,-.05,0)),add(t,(0,.55,0)),.05,rim,13,5,.02);ball(add(t,(0,.16,0)),.13,rim,7)
def pavilion(c,r,h,n,post_c,rim,kind='花',rx=1.,base=None,arcade=True):  # 一圈柱子的亭子（没有顶）：c 地面圆心，r 半径，h 柱高，n 根柱，rx 沿 x 拉长
 P=lambda a,y,q=1.:(c[0]+r*rx*q*cos(a),c[1]+y,c[2]+r*q*sin(a))
 for i in range(n):
  a,b=2*pi*i/n,2*pi*(i+1)/n;A,B=P(a,0),P(a,h);rod(A,add(A,(0,.22,0)),.12,rim,13,6,.09);rod(add(A,(0,.2,0)),add(B,(0,-.2,0)),.065,post_c,13,6 if not far else 3);rod(add(B,(0,-.22,0)),B,.075,rim,13,6,.13)
  if arcade and not far:                                             # 柱间的拱
   k=8;L=[lerp(P(a,0),P(b,0),j/k) for j in range(k+1)]
   for j in range(k):y=lambda t:h-.10-.34*(1-arch(kind,2*t-1));quad([add(L[j],(0,y(j/k),0)),add(L[j+1],(0,y((j+1)/k),0)),add(L[j+1],(0,h,0)),add(L[j],(0,h,0))],post_c,13)
 for y,w in((h,.09),(.04,.07)):path([P(2*pi*i/n,y) for i in range(n+1)],w,rim,13,5)
 if base is not None:
  for i in range(n):a,b=2*pi*i/n,2*pi*(i+1)/n;tri([c,P(a,.03),P(b,.03)],base,13)
def chhatri(c,r,h,col,rim,post_c,n=6,rise=1.25):                    # 印度小亭：几根柱子顶一个洋葱顶，檐挑出来
 pavilion(c,r,h,n,post_c,rim);k=2*n if not far else n;y=c[1]+h
 for i in range(k):
  a,b=2*pi*i/k,2*pi*(i+1)/k;p=lambda t,q,z:(c[0]+r*q*cos(t),y+z,c[2]+r*q*sin(t));quad([p(a,1.45,-.10),p(b,1.45,-.10),p(b,.95,.14),p(a,.95,.14)],post_c,13);quad([p(a,1.45,-.12),p(b,1.45,-.12),p(b,.9,.02),p(a,.9,.02)],tint(post_c,.6),13)
 onion((c[0],y+.14,c[2]),r*.86,r*rise,col,rim,n=12,rings=7)
def lantern(p,k,metal=None,glass=None):                             # 大船灯：六面玻璃，p 是灯座底。灯位（开头的 灯）写 p 往上 .95k
 g=metal or 金;w=窗 if glass is None else glass
 rod(p,add(p,(0,.55*k,0)),.07*k,g,13,8,.05*k);c=add(p,(0,.55*k,0));N=6;ring=lambda h,r:[add(c,(r*k*cos(2*pi*i/N),h*k,r*k*sin(2*pi*i/N))) for i in range(N)];a,b,d=ring(.05,.22),ring(.72,.34),ring(.95,.12)
 for i in range(N):
  quad([a[i-1],a[i],b[i],b[i-1]],w,13);quad([b[i-1],b[i],d[i],d[i-1]],g,13);rod(b[i-1],b[i],.04*k,g,13,5)
  if not far:rod(a[i],b[i],.028*k,g,13,4);rod(a[i-1],a[i],.04*k,g,13,4);e=b[i];rod(e,add(e,(0,.20*k,0)),.045*k,g,13,4,.012*k)
 rod(add(c,(0,-.02,0)),add(c,(0,.06*k,0)),.24*k,g,13,N,cap=True);ball(add(c,(0,1.05*k,0)),.09*k,g,6)
def awning(x0,x1,y,w,cols,sag=.35,n=14,legs=True,leg=None,foot=1.6,fringe=None):   # 条纹凉棚：横跨左右，中间高两边低
 N=n if not far else max(4,n//2);K=6 if not far else 2;P=lambda u,v:(x0+(x1-x0)*u,y-sag*abs(2*v-1)**1.8-.06*sin(pi*u*3)**2,(2*v-1)*w)
 for i in range(N):
  for j in range(K):quad([P(i/N,j/K),P((i+1)/N,j/K),P((i+1)/N,(j+1)/K),P(i/N,(j+1)/K)],cols[i%len(cols)],13)
 for s in(0,1):path([P(i/N,s) for i in range(N+1)],.04,fringe or cols[0],13,4)
 if legs:
  for u in(0.,.34,.67,1.):
   for s in(0,1):q=P(u,s);rod((q[0],q[1]-foot,q[2]),q,.05,leg or umber,0,4)
def beam(L,W,H,c,mat=0,top=None):                                   # 沿一串点走的方木：W、H 每点的半宽、半高（可以是一个数）
 n=len(L);W=[W]*n if isinstance(W,(int,float)) else W;H=[H]*n if isinstance(H,(int,float)) else H;R=[]
 for i,p in enumerate(L):
  d=norm(sub(L[min(n-1,i+1)],L[max(0,i-1)]));z=norm(cross(d,(0,1,0)));u=cross(z,d);R.append([add(p,add(mul(z,a*W[i]),mul(u,b*H[i]))) for a,b in((-1,-1),(1,-1),(1,1),(-1,1))])
 for a,b in zip(R,R[1:]):
  for k in range(4):quad([a[k-1],a[k],b[k],b[k-1]],top if k==3 and top else (tint(c,.7),c,tint(c,1.12),c)[k],mat)
 quad(R[0],c,mat);quad(R[-1],c,mat)
def curve(pts,n=5):                                                 # 过各点的顺滑曲线，每两点之间取 n 份
 P=[pts[0]]+list(pts)+[pts[-1]];n=n if not far else max(2,n//2);o=[]
 for i in range(1,len(P)-2):
  a,b,d,e=P[i-1:i+3]
  for j in range(n):t=j/n;o.append(tuple(.5*(2*b[q]+(d[q]-a[q])*t+(2*a[q]-5*b[q]+4*d[q]-e[q])*t*t+(3*b[q]-a[q]-3*d[q]+e[q])*t**3) for q in range(3)))
 return o+[tuple(pts[-1])]
def anchor(at,s,L=2.3,a=.82,d=.16,wood=0x5a3a22):                    # 挂在船舷外的锚：at(dx,dh,o) 是船舷上的点，锚爪跟着船舷的弯走，两边都不会陷进船身
 top,foot=at(0,0,d+.05),at(0,-L,d);rod(top,foot,.085,铁,2,6);rod(at(-.70,-.20,d+.07),at(.70,-.20,d+.07),.10,wood,0,4)
 for e in(-1,1):
  tube([foot,at(e*a*.52,-L+.10,d),at(e*a,-L+.60,d+.02)],[.10,.085,.05],铁,2,5);m=at(e*a*.80,-L+.36,d+.03)
  for z in(-1,1):tri([at(e*a*1.06,-L+.74,d+.02),at(e*a*(.80+.30*z),-L+.40-.17*z,d+.07),at(e*a*.62,-L+.42,d+.07)],tint(铁,1.1 if z>0 else .85),2)
 rod(top,at(0,.62,.06),.045,hemp,3,3)
def tube(L,R,c,mat=13,n=10):                                        # 沿一串点走的圆管：R 每点半径。法线连得上，比一节节 rod 省
 n=n if not far else 5;Q=[]
 for i,p in enumerate(L):
  d=norm(sub(L[min(len(L)-1,i+1)],L[max(0,i-1)]));z=norm(cross(d,(0,1,0) if abs(d[1])<.9 else (1,0,0)));u=cross(z,d);Q.append([add(p,add(mul(z,R[i]*cos(2*pi*k/n)),mul(u,R[i]*sin(2*pi*k/n)))) for k in range(n)])
 for i,(a,b) in enumerate(zip(Q,Q[1:])):
  for k in range(n):quad([a[k-1],a[k],b[k],b[k-1]],c(i) if callable(c) else c,mat)
 for q,p in((Q[0],L[0]),(Q[-1],L[-1])):
  for k in range(n):tri([p,q[k-1],q[k]],c(0) if callable(c) else c,mat)
def pennon(p,l,w,cols,wave=.35,n=14,down=.25,split=True):            # 钉在杆上的长条旗，往船尾飘
 n=n if not far else 6;P=lambda t,v:(p[0]-l*t,p[1]-down*l*t*t+(v-.5)*w*(1-.55*t),p[2]+wave*sin(t*7.)*t)
 for i in range(n):
  a,b=i/n,(i+1)/n;m=len(cols)
  for k in range(m):
   if split and a>.72 and m==1:pass
   quad([P(a,k/m),P(b,k/m),P(b,(k+1)/m),P(a,(k+1)/m)],cols[k],13)
def stairs(a,b,w,n,c):                                              # 楼梯：a 下 b 上
 for i in range(n if not far else 2):p=lerp(a,b,(i+.5)/(n if not far else 2));box(p,(.26,.06,w),c,1)
 for s in(-1,1):rod(add(a,(0,0,s*w/2)),add(b,(0,0,s*w/2)),.05,tint(c,.7),0,4)
def deckline(S,c=None,rows=6):                                      # 铺甲板：S 各站 (x,y,半宽)
 c=c or wood;T=shades(c,(1,.93,1.05));k=rows if not far else 2
 for (x,y,w),(X,Y,Wd) in zip(S,S[1:]):
  for j in range(k):a,b=-1+2*j/k,-1+2*(j+1)/k;quad([(x,y,a*w),(X,Y,a*Wd),(X,Y,b*Wd),(x,y,b*w)],T[j%3],1)
