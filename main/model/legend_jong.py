"""爪哇大船：1511 年葡萄牙人在马六甲外海遇见的那种巨船。又圆又深的双头尖船身，柚木板一层压一层、全用木钉；两头弯柱卷头；斜挂的长方席帆；两把大舵桨绑在尾横梁上。
骨架是 29 型（福建大商船）：炮位、桅位、甲板高低照旧（水手值更站在那几层甲板上）。船身、矮舱、帆、舵桨全是这里新造的，船形不走 trader.form。"""
船=dict(底='trader',断桅=1,
 去=('Caravel 0','Caravel Pilot','Caravel Standing','Caravel Bamboo','Caravel Battened','Caravel Sheet','Caravel Screen','Caravel Shutter','Caravel Rebates','Caravel Clad','Armor','Ports'),
 添桅=[(2,-17.3,10.6,.55,.62,0.)],
 灯=(-17.87,11.13,3.12),
 像座=(19.35,5.72),                                                   # 艏柱前头伸出的一只厚木托，船首像的托座咬在它尖上
)
import bisect,random
from scipy.interpolate import PchipInterpolator as _曲
柚,柚深,柚灰,柚亮,油黑,端木=0x6b4930,0x3d2819,0x76593f,0x98714a,0x2c1e16,0xa88256
赤,赭,粉白,洞=0x93402a,0xbb8a45,0xcbb88f,0x120d0a
竹,竹深,席,席深=0xb08a50,0x7a5a32,0xa88a56,0x93764a
叶=(0x967b4d,0x846a42,0xa48a5b,0x745b39,0x8d7850)
底=-4.6
_首=_曲([-4.6,-4.1,-3.2,-1.6,0,2,4,6,8,10,12,14],[8.6,11.0,12.7,14.12,15.06,15.98,16.75,17.45,18.05,18.5,18.85,19.1])          # 船头柱：这一高上到哪里
_尾=_曲([-4.6,-4.1,-3.2,-1.6,0,2,4,6,8,10,12,14],[9.8,12.9,15.0,16.05,16.35,16.66,16.98,17.4,18.0,18.7,19.35,19.75])
_舷=_曲([-19.8,-17,-15.5,-14,-12.6,-11,-10,-8,-6,-4,-1,3,6,8,9.8,12,14,16,19.2],[12.9,11.25,10.4,9.72,9.08,8.35,7.9,7.0,6.32,5.92,5.66,5.70,6.02,6.42,6.92,7.7,8.5,9.4,11.1])      # 舷顶的弧
_肥=_曲([0,.05,.12,.2,.3,.42,.55,.68,.8,.9,1.],[.35,1.9,3.35,4.45,5.25,5.78,6.02,6.10,6.08,6.0,5.88])                                      # 正中断面：又圆又深
def xe(t,y):return float(_首(y)) if t>=0 else float(_尾(y))
def top(x):return float(_舷(max(-19.8,min(19.2,x))))
_顶={}
def yt(t):                                                          # 第 t 站（-1 船尾到 1 船头）的舷顶高
 k=round(t*4096)
 if k not in _顶:
  x=t*18
  for _ in range(24):x=t*xe(t,top(x))
  _顶[k]=top(x)
 return _顶[k]
def P(t,k):p=(2.1+.62*min(1.,k*1.4)) if t>=0 else (2.4+1.5*min(1.,k*1.4));return float(_肥(k))*(1-abs(t)**p)
def tk(x,y):t=max(-1.,min(1.,x/xe(x,y)));return t,max(0.,min(1.,(y-底)/(yt(t)-底)))
def W(x,y):return P(*tk(x,y))
def wt(x):return W(x,top(x))
def level(x):return depth(x)+(8.72 if x<-12.6 else 6.68 if x<-7.8 else 6.08 if x>9.8 else 4.6)      # 甲板高低和底船一样：水手站在那儿
# 船板：一道道搭着；外头再贴三层，一层比一层矮，也一层比一层短
道=[0,.06,.13,.20,.28,.36,.43,.50,.57,.635,.70,.76,.82,.88,.94,1.]
层=[(.88,.955,.15),(.70,.915,.15),(.50,.875,.16)]                      # 到多高、到多靠头、多厚
def tip(b,k):return b-(0 if far else .024)*((bisect.bisect(道,k)-1)%2)                    # 外层板的头一道长一道短，错开收
def off(t,k):return sum(d for a,b,d in 层 if k<a and abs(t)<tip(b,k))
def lap(k):j=min(len(道)-2,bisect.bisect(道,k)-1);return .07*(1-(k-道[j])/(道[j+1]-道[j]))
def out(x,y,tt=None,kk=None):                                        # 外板表面离中线多远；tt、kk 是拿来认层的那一格的中心
 t,k=tk(x,y);j=min(len(道)-2,bisect.bisect(道,kk if kk is not None else min(.9999,k))-1);f=max(0.,min(1.,(k-道[j])/(道[j+1]-道[j])))
 return P(t,k)+off(tt if tt is not None else t,kk if kk is not None else k)+.07*(1-f)
def pk(t,k,s,d=0.):y=底+(yt(t)-底)*k;x=t*xe(t,y);return (x,y,s*(P(t,k)+off(t,k)+lap(min(.9999,k))+d))
窗口=[]
for _x,_y in sorted(炮窗,key=lambda a:(round(a[1],1),a[0])):            # 底船量出来每门炮是左右两半边，并成一个
 if 窗口 and abs(窗口[-1][1]-_y)<.2 and 0<_x-窗口[-1][0]<.7 and len(窗口[-1])<3:窗口[-1]=((窗口[-1][0]+_x)/2,_y,1)
 else:窗口.append((_x,_y))
半=.41
def clip(q,a,c):                                                     # 多边形削一刀：留 a·(x,y) <= c
 o=[]
 for i in range(len(q)):
  p,r=q[i-1],q[i];u,v=a[0]*p[0]+a[1]*p[1]-c,a[0]*r[0]+a[1]*r[1]-c
  if (u<=0)!=(v<=0):f=u/(u-v);o.append((p[0]+(r[0]-p[0])*f,p[1]+(r[1]-p[1])*f))
  if v<=0:o.append(r)
 return o
def shade(x,j,s):                                                    # 每块板一个深浅：一道板分几段，段头错开
 L=3.7+.5*(j%3);n=int((x+40+1.63*j+(.7 if s<0 else 0))//L);r=random.Random(n*131+j*17+(s>0));c=柚灰 if r.random()<.13 else 柚
 return tint(c,(.88+.22*r.random())*(1.06 if j>12 else .96 if j>9 else .86 if j>6 else .50 if j<6 else .60))
def hull():
 start('Legend shell');n=10 if far else 24;T=[i/n for i in range(-n,n+1)]
 T+=[] if far else [-.98,.98]
 T+=[g*(b-e) for _,b,_d in 层 for g in(-1,1) for e in((0,) if far else (0,.024))]
 T=sorted(T);T=[t for i,t in enumerate(T) if i==0 or t-T[i-1]>.004];K=道 if not far else [0,.13,.28,.50,.70,.88,1.]
 for s in(-1,1):
  for k0,k1 in zip(K,K[1:]):
   km=(k0+k1)/2;j=bisect.bisect(道,km)-1
   for t0,t1 in zip(T,T[1:]):
    tm=(t0+t1)/2
    def q(t,k):y=底+(yt(t)-底)*k;return (t*xe(t,y),y)
    def z(p):return (p[0],p[1],s*(out(p[0],p[1],tm,km) if not far else W(*p)+off(tm,km)+.03))
    c=[q(t0,k0),q(t1,k0),q(t1,k1),q(t0,k1)];col=shade(sum(p[0] for p in c)/4,j,s);R=[c]
    if not far:
     for x,y,*_ in 窗口:                                                # 炮窗真掏空
      N=[]
      for g in R:
       if max(p[0] for p in g)<=x-半 or min(p[0] for p in g)>=x+半 or max(p[1] for p in g)<=y-半 or min(p[1] for p in g)>=y+半:N.append(g);continue
       N+=[clip(g,(1,0),x-半),clip(g,(-1,0),-(x+半))];g=clip(clip(g,(1,0),x+半),(-1,0),-(x-半));N+=[clip(g,(0,1),y-半),clip(g,(0,-1),-(y+半))]
      R=[g for g in N if len(g)>2]
    for g in R:
     g=[z(p) for p in g]
     if len(g)==4:quad(g,col,1)
     else:[tri([g[0],g[i],g[i+1]],col,1) for i in range(1,len(g)-1)]
    if k1<1:                                                          # 这道板的上沿到上一道的下沿：外层的板头露出厚度，搭缝是一道黑影
     kn=min(.999,k1+.01);a=[c[3],c[2]];e=0. if not far else .03;lo=[W(*p)+off(tm,km)+e for p in a];hi=[W(*p)+off(tm,kn)+(e or .07) for p in a]
     if abs(lo[0]-hi[0])>.004:quad([(*a[0],s*lo[0]),(*a[1],s*lo[1]),(*a[1],s*hi[1]),(*a[0],s*hi[0])],柚亮 if lo[0]>hi[0] else 油黑,1)
   for a,b,d in 层:                                                   # 外层板的头：离船头船尾柱还有一截就收住
    if km>a:continue
    for g in(-1,1):
     e=g*tip(b,km);o0,o1=off(e*1.004,km),off(e*.996,km);p,r=q(e,k0),q(e,k1);quad([(*p,s*(W(*p)+o0)),(*p,s*(W(*p)+o1+.07)),(*r,s*(W(*r)+o1)),(*r,s*(W(*r)+o0))],tint(柚亮,.70 if km>.5 else .30),1)
 if far:return
 start('Legend seams')                                                # 搭缝底下一道影子；外层厚板的上沿一道磨亮的棱
 for s in(-1,1):
  for j in range(7,len(道)-1):
   k=道[j]
   for t0,t1 in zip(T,T[1:]):
    tm=(t0+t1)/2
    if abs(tm)>.985:continue
    厚=off(tm,k-.01)-off(tm,k+.01);A=lambda t,h,d:(lambda y:(t*xe(t,y),y,s*(P(t,(y-底)/(yt(t)-底))+off(tm,k-.01)+d)))(底+(yt(t)-底)*k-h)
    if 厚>.05:quad([A(t0,.085,.022),A(t1,.085,.022),A(t1,.0,.012),A(t0,.0,.012)],tint(柚亮,.92),1)
    else:quad([A(t0,.062,.022),A(t1,.062,.022),A(t1,.0,.012),A(t0,.0,.012)],油黑,1)
 for s in(-1,1):                                                      # 补上去的短板：钉子密，颜色新旧不一
  for t,j,l,c in((-.80,10,.075,柚灰),(-.30,13,.06,柚亮),(-.13,8,.07,柚灰),(.10,11,.085,柚),(.19,7,.05,柚亮),(.66,9,.06,柚灰),(.78,11,.05,柚)):
   t+=.03 if s<0 else 0;a,b=道[j]+.006,道[j+1]-.006;q=lambda u,k,d:pk(t+l*u,k,s,d);C=[(-1,a),(1,a),(1,b),(-1,b)]
   for i in range(4):
    u,v=-1+.5*i,-.5+.5*i;quad([q(u,a,.085),q(v,a,.085),q(v,b,.13),q(u,b,.13)],tint(c,.9),1)
    for k,d,e in((a,.085,.5),(b,.13,1.25)):quad([q(u,k,-.02),q(v,k,-.02),q(v,k,d),q(u,k,d)],tint(c,e),1)
   for u in(-1,1):quad([q(u,a,-.02),q(u,b,-.02),q(u,b,.13),q(u,a,.085)],tint(c,.6),1)
   for u in(-.9,-.45,0,.45,.9):
    for k in(.22,.78):peg(t+l*u,a+(b-a)*k,s,.045,端木,.105+.045*k)
 start('Legend trenails')                                             # 板头缝和木钉
 for s in(-1,1):
  for j in range(6,len(道)-1):
   L=3.7+.5*(j%3);k0,k1=道[j],道[j+1];x=-40-1.63*j-(.7 if s<0 else 0)
   while x<17.5:
    x+=L;t=tk(max(-19,min(19,x)),1.5+.45*(j-9))[0]
    if abs(t)>.93:continue
    A,B=pk(t,k0+.004,s,.012),pk(t,k1-.004,s,.012)
    if any(abs(A[0]-w[0])<半+.35 and A[1]<w[1]+半+.1 and B[1]>w[1]-半-.1 for w in 窗口):continue
    quad([(A[0]-.02,A[1],A[2]),(A[0]+.02,A[1],A[2]),(B[0]+.02,B[1],B[2]),(B[0]-.02,B[1],B[2])],油黑,1)
    for e in(-.14,.14):
     for f in(.25,.72):peg(t+e/17,k0+(k1-k0)*f,s)
  for a,b,_ in 层:                                                    # 每层外板的上沿一排密钉
   for i in range(70):peg(-b+.012+(2*b-.024)*i/69,a-.018,s,.048,端木 if i%2 else 柚亮)
  for i in range(25):                                                 # 肋骨线上每道板一颗
   t=-.92+1.84*i/24
   for j in range(7,len(道)-1):
    if j not in(9,12):peg(t,(道[j]+道[j+1])/2+.006*((i*7+j*3)%5-2),s,.042,油黑 if (i+j)%3 else 端木)
def peg(t,k,s,r=.045,c=None,d_=.022):
 a=pk(t,k,s)
 if any(abs(a[0]-w[0])<半+.17 and abs(a[1]-w[1])<半+.17 for w in 窗口):return
 b,d=pk(min(1,t+.004),k,s),pk(t,min(.9999,k+.004),s);n=norm(cross(sub(b,a),sub(d,a)));n=n if n[2]*s>0 else mul(n,-1);u=norm(sub(b,a));v=cross(n,u);o=add(a,mul(n,d_))
 q=[add(o,add(mul(u,r*cos(i*pi/3)),mul(v,r*sin(i*pi/3)))) for i in range(6)];c=c or 端木;quad(q[:4],c,1);quad([q[3],q[4],q[5],q[0]],c,1)
def gunports():                                                      # 炮窗：厚板上掏的洞，粗木框
 start('Legend gunports');C=((-1,-1),(1,-1),(1,1),(-1,1))
 for x,y,*_ in 窗口:
  for s in(-1,1):
   if far:quad([(x+a*半,y+b*半,s*(W(x+a*半,y+b*半)+off(*tk(x,y))+.07)) for a,b in C],洞,0);continue
   z=min(out(x+a*半,y+b*半) for a,b in C)-.55;m=lambda v,o:(x+v[0]*o,y+v[1]*o)
   for i in range(4):
    a,b=C[i],C[(i+1)%4];p,q=m(a,半),m(b,半);quad([(*p,s*(out(*p)+.02)),(*q,s*(out(*q)+.02)),(*q,s*z),(*p,s*z)],柚深,0)
    p,q=m(a,半+.07),m(b,半+.07);rod((*p,s*(out(*p)+.03)),(*q,s*(out(*q)+.03)),.10,(赤,柚深,赤,柚深)[i],13 if i%2==0 else 0,4)
 n=5 if far else 10
 for a,b in((-9.5,-5.4),(5.4,9.5)):                                     # 里头挡一道黑，免得从炮窗看穿
  for s in(-1,1):
   for i in range(n):
    p,q=a+(b-a)*i/n,a+(b-a)*(i+1)/n;z0,z1=(s*(W(v,2.6)-1.5) for v in(p,q));quad([(p,.9,z0),(q,.9,z1),(q,4.3,z1),(p,4.3,z0)],洞,0);[quad([(p,h,z0),(q,h,z1),(q,h,s*W(q,h)),(p,h,s*W(p,h))],洞,0) for h in(.9,4.3)]
def rib(L,A,H,c,mat=0,face=None):                                     # 竖在中线面里的弯方木：A 半厚（左右），H 半宽（前后）
 n=len(L);R=[]
 for i,p in enumerate(L):
  d=norm(sub(L[min(n-1,i+1)],L[max(0,i-1)]));u=(-d[1],d[0],0);R.append([add(p,(u[0]*b*H[i],u[1]*b*H[i],a*A[i])) for a,b in((-1,-1),(1,-1),(1,1),(-1,1))])
 for i,(a,b) in enumerate(zip(R,R[1:])):
  for k in range(4):quad([a[k-1],a[k],b[k],b[k-1]],face if face and k%2==0 else tint(c,(.92,1.,1.1)[i%3] if not far else 1.),mat)
 quad(R[0],c,mat);quad(R[-1],c,mat);return R
def endpost(g):                                                      # 船头（g=1）、船尾（g=-1）的弯柱：贴着船壳上来，出了舷顶继续往上，收成一个大卷头
 start('Legend stem' if g>0 else 'Legend sternpost');f=_首 if g>0 else _尾;Y=[-4.6,-4.1,-3.2,-1.6,0,2,4,6,8,10,11.5]+([13.,14.4] if g>0 else [12.7,13.3]);y1=Y[-1]
 fx=lambda y:float(f(min(y,14.)))+max(0,y-14)*.02
 L=[(g*(fx(y)+.02),y,0.) for y in Y];x1=fx(y1)+.02;R0=1.12 if g>0 else .86;n=24 if not far else 10;turns=1.55 if not far else .95
 for i in range(1,n+1):a=2*pi*turns*i/n;r=R0*(1-.80*(i/n)**.85);L.append((g*(x1-R0+r*cos(a)),y1+r*1.02*sin(a),0.))
 m=len(Y);A=([.44]*3+[.46]*6+[.44,.42,.40,.38])[:m]+[.38+.10*min(1,i/n*1.6) for i in range(1,n+1)];H=[.30,.40,.46,.50,.52,.52,.52,.50,.48,.45,.43,.41,.38][:m]+[.36-.24*(i/n) for i in range(1,n+1)]
 rib(L,A,H,柚,0,tint(柚,.86))
 c=(g*(x1-R0),y1,0)                                                   # 卷心：近看一朵木花，远看一块圆板
 if far:rod(add(c,(0,0,-.42)),add(c,(0,0,.42)),R0*.62,柚亮,0,10,cap=True);return
 for s in(-1,1):
  rod(c,add(c,(0,0,s*.56)),.24,赭,13,10,.17,cap=True)
  for k in range(7):a=2*pi*k/7;p=add(c,(.30*cos(a),.30*sin(a),s*.47));rod(add(p,(0,0,-s*.2)),add(p,(0,0,s*.05)),.10,赤,13,6,.06,cap=True)
  for b in(-.60,.60):                                                  # 两侧面上：两道浅槽描赭，卷草顺着柱子往上爬
   o=[]
   for i in range(m-6,len(L)-7):d=norm(sub(L[i+1],L[i-1]));o.append(add(L[i],(-d[1]*b*H[i],d[0]*b*H[i],s*(A[i]+.012))))
   path(o,.035,赭,13,4)
  y0,m_=5.9 if g<0 else 7.1,6 if g>0 else 6;h=(y1-.5-y0)/m_;V=lambda q,o:(lambda y:(g*(fx(y)+o),y,s*(.445+(.02 if y<8 else 0.))))(y0+q)
  path([V(h*m_*i/36,.17*sin(pi*m_*i/36)) for i in range(37)],.040,赭,13,4)
  for q in range(m_):
   e=1 if q%2==0 else -1;c0=h*(q+.5);Q=[]
   for i in range(10):a=-pi/2+i/9*pi*2.6;r=.235*(1-.75*i/9);Q.append(V(c0+r*sin(a)*1.25,-e*(.10+0*r)+e*r*cos(a)))
   path(Q,.034,赤,13,4);tri([V(c0-.05,e*.21),V(c0+.13,e*.21),V(c0+.04,e*.31)],粉白,13)
 for y in((y1-.25,) if g>0 else (3.1,y1-.25)):                                                 # 藤箍
  for d in(-.09,0,.09):x=fx(y);a,h=(.52,.59) if y<5 else (.46,.46);path([(g*(x+u*h),y+d,v*a) for u,v in((-1,-.7),(-.7,-1),(.7,-1),(1,-.7),(1,.7),(.7,1),(-.7,1),(-1,.7),(-1,-.7))],.045,竹深 if d else 竹,0,4)
def knee():                                                          # 艏柱前头一只厚木托：船首像坐在它尖上。没装时它自己就是一截雕了卷头的撑木。像座写在开头的 船 里，两边一起改
 start('Legend knee');H=[(17.2,5.25,16.1,1.7,.37),(18.0,5.40,17.15,2.95,.37),(18.7,5.56,18.05,3.92,.35),(19.2,5.70,18.75,4.58,.32),(19.5,5.70,19.3,4.98,.28)]
 for a,b in zip(H,H[1:]):
  q=[[(h[0],h[1],-h[4]),(h[0],h[1],h[4]),(h[2],h[3],h[4]),(h[2],h[3],-h[4])] for h in(a,b)]
  for k in range(4):quad([q[0][k-1],q[0][k],q[1][k],q[1][k-1]],tint(柚,(.86,1.12,.86,.7)[k]),0)
 quad(q[1],柚,0)
 c=(19.42,5.34);rod((*c,-.35),(*c,.35),.37,柚亮,0,14,cap=True)
 if far:return
 for s in(-1,1):
  Q=[(c[0]+.29*(1-.8*i/14)*cos(-2.2+i*.62),c[1]+.29*(1-.8*i/14)*sin(-2.2+i*.62),s*.365) for i in range(15)];path(Q,.040,赭,13,4);rod((*c,s*.34),(*c,s*.41),.075,赤,13,8,cap=True)
  for a in(((17.45,5.12),(18.05,5.24),(18.7,5.42),(19.12,5.58)),((17.0,2.98),(17.3,3.32),(18.1,4.12),(18.72,4.70),(19.05,4.98))):path([(x,y,s*(.378-.03*max(0,x-18.))) for x,y in a],.036,赭,13,4)
  for x0,y0,R,e in((17.72,4.42,.40,1),(18.42,4.86,.26,-1)):                # 两朵相连的卷草，外头各出一片叶
   path([(x0+R*(1-.80*i/16)*cos(2.6+e*i*.55),y0+R*(1-.80*i/16)*sin(2.6+e*i*.55),s*.380) for i in range(17)],.036,赤,13,4);rod((x0,y0,s*.34),(x0,y0,s*.40),.055,赭,13,6,cap=True)
   tri([(x0-R*.6,y0-R*.95,s*.384),(x0+R*.1,y0-R*1.12,s*.384),(x0-R*.75,y0-R*1.55,s*.384)],赭,13)
def keel():
 start('Legend keel');rib([(-8.9,底-.12,0),(-4,底-.2,0),(4,底-.2,0),(8.9,底-.12,0)],[.42]*4,[.34]*4,柚深)
def gunwale():
 start('Legend gunwale');n=16 if far else 40;X=[-17.9+35.4*i/n for i in range(n+1)]
 for s in(-1,1):
  B=lambda x,a,b:(x,top(x)+a,s*(wt(x)+b));S=[(-.16,-.10),(-.16,.24),(.12,.27),(.17,-.16)]
  for x,y in zip(X,X[1:]):
   for i in range(3 if far else 4):p,q=S[i-1],S[i];quad([B(x,*p),B(y,*p),B(y,*q),B(x,*q)],tint(柚亮 if i in(2,3) else 柚,(1,.93,1.05)[int(x*7)%3]),0)
  a,b=-15.4,16.2;m=9 if far else 27;U=[a+(b-a)*i/m for i in range(m+1)];q=lambda x,h:(x,top(x)+.05+h,s*(wt(x)+.03))      # 上头一圈竹栏杆
  for i,x in enumerate(U):rod(q(x,0),q(x,.90),.075 if i%3 else .10,柚 if i%3 else 柚深,0,5,cap=not far)
  for r,h in((.075,.80),(.05,.42)):
   if far and h<.6:continue
   path([q(x,h) for x in U],r,竹,0,5)
   if not far and h>.6:
    for x in U[1:-1]:rod(q(x-.09,h),q(x+.09,h),.10,竹深,3,5)
 m=8 if not far else 4                                                # 横梁头：一根根穿出船壳，方头涂赭
 for i in range(m+1):
  x=-8.6+17.2*i/m;y=底+(yt(tk(x,5)[0])-底)*.925;z=out(x,y);C=((-1,-1),(1,-1),(1,1),(-1,1))
  for s in(-1,1):
   q=lambda u,v,w:(x+u*.2,y+v*.2,s*(z+w))
   for k in range(4):quad([q(*C[k-1],-.12),q(*C[k],-.12),q(*C[k],.42),q(*C[k-1],.42)],tint(柚,(.7,1,1.15,1)[k]),0)
   quad([q(*c,.42) for c in C],赭,13)
   if not far:quad([q(c[0]*.55,c[1]*.55,.445) for c in C],赤,13)
def band():                                                          # 船头船尾两截舷板上的彩绘：爪哇的三角齿纹（tumpal），褪了色的赭、赤
 start('Legend paint');lo,hi=.892,.985
 for g in(-1,1):
  for s in(-1,1):
   a,b=(.60,.955) if g>0 else (.60,.90);n=9 if far else 17;q=lambda t,k,d=.02:pk(g*t,k,s,d if not far else .12)
   for i in range(n):
    u,v=a+(b-a)*i/n,a+(b-a)*(i+1)/n;m=(u+v)/2
    for l,h in((lo,.9385),(.9405,hi)) if not far else((lo,hi),):quad([q(u,l),q(v,l),q(v,h),q(u,h)],tint(赤,(.92,1,.86)[i%3]),13)
    if far:tri([q(u+.003,lo+.01,.20),q(v-.003,lo+.01,.20),q(m,hi-.014,.20)],赭,13)
    else:tri([q(u+.0015,lo+.006,.075),q(v-.0015,lo+.006,.075),q(m,hi-.014,.075)],赭,13);tri([q(m-.0062,lo+.010,.10),q(m+.0062,lo+.010,.10),q(m,hi-.045,.10)],柚深,13)
   if not far:
    for k in(lo-.002,hi+.002):path([q(a+(b-a)*i/12,k,.05) for i in range(13)],.045,tint(赭,.85),13,4)
def deckwork():
 start('Legend deck')
 def lay(a,b,n,k):
  for i in range(n):
   x,y=a+(b-a)*i/n,a+(b-a)*(i+1)/n;f=lambda x:max(.05,W(x,min(top(x),level(x)))-.03);A,B=f(x+1e-4),f(y-1e-4)
   for j in range(k):u,v=-1+2*j/k,-1+2*(j+1)/k;quad([(x,level(x+1e-4),u*A),(y,level(y-1e-4),u*B),(y,level(y-1e-4),v*B),(x,level(x+1e-4),v*A)],tint(柚亮,(.80,.72,.86,.76,.82)[(j*2+(i+j*3)//4)%5]*.95),1)
 k=4 if far else 14;z=1 if far else 2
 lay(-18.2,-12.6,3*z,k);lay(-12.6,-7.8,2*z,k);lay(-7.8,9.8,5*z,k);lay(9.8,17.2,4*z,k)
 for s in(-1,1):                                                       # 舷墙里侧
  n=12 if far else 30;X=sorted([-18.2+35.4*i/n for i in range(n+1)]+[-12.6,-7.8,9.8])
  for x,y in zip(X,X[1:]):
   a,b=min(top(x),level(x+1e-3)),min(top(y),level(y-1e-3))
   if y-x>.01:quad([(x,a,s*(W(x,a)-.10)),(y,b,s*(W(y,b)-.10)),(y,top(y),s*(wt(y)-.12)),(x,top(x),s*(wt(x)-.12))],tint(柚,.8),1)
 for x,g in((-7.8,1),(9.8,-1)):                                        # 两处台阶的横墙
  a,b=level(x+.01*g),level(x-.01*g);w=W(x,b)-.06;m=4 if far else 14
  for i in range(m):u,v=-w+2*w*i/m,-w+2*w*(i+1)/m;quad([(x,a,u),(x,a,v),(x,b,v),(x,b,u)],tint(柚,(1,.86,1.1)[i%3]),1)
  rod((x+.05*g,b-.02,-w),(x+.05*g,b-.02,w),.13,柚深,0,5)
  if not far:
   for e in(-1,1):stairs((x+g*1.05,a,e*3.35),(x+g*.05,b,e*3.35),.95,5,柚亮)
 for x,l in((-7.8,5.6),(-12.6,4.9)):                                     # 台口的矮栏
  y=level(x-.01);w=min(l,W(x,min(top(x),y))-.25);m=4 if far else 10
  for i in range(m+1):
   z=-w+2*w*i/m
   if abs(z)>.9:rod((x-.06,y-.02,z),(x-.06,y+.72,z),.06,柚,0,4,cap=not far)
  for e in(-1,1):rod((x-.06,y+.70,e*w),(x-.06,y+.70,e*(w/m*2)),.065,竹,0,5)
def nodes(a,b,r,c=None,n=5,step=.62):                                 # 一根竹子，带竹节
 rod(a,b,r,c or 竹,0,n,cap=not far)
 if far:return
 l=sqrt(sum(q*q for q in sub(b,a)));k=int(l/step)
 for i in range(1,k):p=lerp(a,b,i/k);d=mul(norm(sub(b,a)),.022);rod(sub(p,d),add(p,d),r*1.22,竹深,0,n)
def thatch(x0,x1,ye,yr,hw,rows=6,pitch=.23,seed=1,sway=.28,over=.42):      # 棕榈叶顶：一层压一层，叶梢参差；脊两头翘、往外伸
 R=random.Random(seed);cx,hx=(x0+x1)/2,(x1-x0)/2;sl=sqrt(hw*hw+(yr-ye)**2);nx=(0,hw/sl,(yr-ye)/sl)
 def Q(u,v,s,d=0.):a=2*u-1;return (cx+a*(hx+over*v),ye+(yr-ye)*(v**1.12 if v>0 else v)+sway*a*a*(.35+.65*v)+nx[1]*d,s*(hw*(1-v)+nx[2]*d))
 for s in(-1,1):
  if far:
   for j in range(2):
    for i in range(3):quad([Q(i/3,j/2-.06,s,.10),Q((i+1)/3,j/2-.06,s,.10),Q((i+1)/3,j/2+.5,s,.02),Q(i/3,j/2+.5,s,.02)],叶[(i+j)%3],1)
   continue
  for i in range(8):quad([Q(i/8,0,s,-.03),Q((i+1)/8,0,s,-.03),Q((i+1)/8,1,s,-.03),Q(i/8,1,s,-.03)],tint(叶[3],.62),1)
  n=max(6,round(2*hx/pitch))
  for j in range(rows):
   a,b=j/rows,min(1.,(j+1.25)/rows)
   for i in range(n):
    u,w=max(0,(i+.5*(j%2)-.08)/n),min(1,(i+.5*(j%2)+1.08)/n)
    if w-u<.01:continue
    c=tint(叶[R.randrange(5)],.88+.22*R.random()+.05*j/rows);h=.07+.04*R.random()+.03*(i%2);e=.055*R.random();m_=u+(w-u)*(.3+.4*R.random())
    p,q,r,t=Q(u,b,s,.012+.02*(i%2)),Q(w,b,s,.012+.02*(i%2)),Q(w,a-.02-e,s,h),Q(u,a-.02-.055*R.random(),s,h);k=Q(m_,a-.085-.05*R.random(),s,h+.015)
    quad([p,q,r,t],c,1);tri([t,r,k],tint(c,.86),1)
  for v in(.30,.66):nodes(Q(-.01,v,s,.13),Q(1.01,v,s,.13),.045)                 # 压叶子的竹竿
 if far:rod(Q(0,1,1,.05),Q(1,1,1,.05),.12,叶[3],0,4);return
 U=[i/8 for i in range(9)]                                            # 脊：编叶压顶，竹钉交叉别住
 for a,b in zip(U,U[1:]):
  for s in(-1,1):quad([add(Q(a,1,1),(0,.20,0)),add(Q(b,1,1),(0,.20,0)),Q(b,.86,s,.16),Q(a,.86,s,.16)],tint(叶[1],(.8,.92)[int(a*8)%2]),1)
 path([add(Q(a,1,1),(0,.21,0)) for a in U],.075,竹深,0,5)
 for a in U[1:-1:2]:
  p=add(Q(a,1,1),(0,.1,0))
  for s in(-1,1):rod(add(p,(0,-.30,-s*.36)),add(p,(0,.34,s*.26)),.034,竹,0,4)
 for a in(0,1):                                                       # 山墙封檐：两根竹子在脊上交叉出头
  g=1 if a else -1;t=add(Q(a,1,1),(g*.05,.12,0))
  for s in(-1,1):e=add(Q(a,0,s,.05),(g*.05,-.05,0));d=norm(sub(t,e));nodes(e,add(t,mul(d,.55)),.065,竹)
def weave(p,n,m,c=席,d=席深):                                           # 剖竹片编的墙：竖片一上一下压着横片
 if far:quad([p(0,0),p(1,0),p(1,1),p(0,1)],c,1);return
 for i in range(n):
  for j in range(m):quad([p(i/n,j/m),p((i+1)/n,j/m),p((i+1)/n,(j+1)/m),p(i/n,(j+1)/m)],tint(c if (i+j)%2 else d,(1,.94,1.05,.90)[(i*7+j*3)%4]),1)
def hut(x0,x1,hw,yr,dh,seed):                                          # 一座矮舱：竹柱、编竹墙、撑起来的窗板、棕榈叶顶。dh 墙高
 start('Legend hut %d'%seed);y0=min(level(x0),level(x1))-.05;y=max(level(x0),level(x1));e=y+dh;H=e-y0
 for s in(-1,1):weave(lambda u,v:(x0+(x1-x0)*u,y0+H*v,s*hw),round((x1-x0)/.15),4)
 for x in(x0,x1):weave(lambda u,v:(x,y0+H*v,(2*u-1)*hw),round(2*hw/.15),4)
 for x,g in((x0,-1),(x1,1)):                                           # 山墙
  tri([(x,e,-hw),(x,e,hw),(x,yr-.25,0)],tint(席深,.92),1)
  if not far:
   rod((x+.04*g,e,-hw-.1),(x+.04*g,e,hw+.1),.07,柚深,0,5);rod((x+.04*g,e,0),(x+.04*g,yr-.2,0),.06,柚深,0,4)
   for s in(-1,1):rod((x+.04*g,e+.02,s*hw*.55),(x+.04*g,e+(yr-.25-e)*.45,s*hw*.55),.045,竹,0,4)
   for r,c,o in((.27,赭,.12),(.17,赤,.14)):k=(x+o*g,e+(yr-e)*.34,0);Q=[(k[0],k[1]+r*sin(i*pi/5)*(1 if i%2 else .72),r*cos(i*pi/5)*(1 if i%2 else .72)) for i in range(10)];[tri([k,Q[i-1],Q[i]],c,13) for i in range(10)]      # 山花上一朵小圆花
 n=max(3,round((x1-x0)/1.25))
 for s in(-1,1):
  for i in range(n+1):
   x=x0+(x1-x0)*i/n
   if not far or i in(0,n):nodes((x,y0,s*(hw+.03)),(x,e+.12,s*(hw+.03)),.075,竹,5,.5)
  for v in(.05,.52,.98):
   if not far:rod((x0-.08,y0+H*v,s*(hw+.05)),(x1+.08,y0+H*v,s*(hw+.05)),.052,竹深 if v==.52 else 柚深,0,4)
  for i in range(0,n,2):                                              # 窗：撑起来的窗板
   a,b=x0+(x1-x0)*(i+.2)/n,x0+(x1-x0)*(i+.8)/n;l,h=y0+H*.58,y0+H*.93;z=s*(hw+.055);quad([(a,l,z),(b,l,z),(b,h,z),(a,h,z)],窗,13)
   if far:continue
   for p,q in(((a,l),(b,l)),((b,l),(b,h)),((b,h),(a,h)),((a,h),(a,l))):rod((*p,z),(*q,z),.045,柚深,0,4)
   for k in(1,2):x=a+(b-a)*k/3;rod((x,l,z),(x,h,z),.024,竹,0,3)
   o=[(a-.05,h+.02,z+s*.05),(b+.05,h+.02,z+s*.05),(b+.05,h-.20,z+s*.50),(a-.05,h-.20,z+s*.50)];quad(o,席,1);quad([add(p,(0,-.035,0)) for p in o],席深,1);path(o+o[:1],.034,竹,0,4);rod((a+.05,l,z),(a,h-.20,z+s*.48),.024,竹,0,3)
 for g,x in((1,x1),(-1,x0)):                                           # 门
  X=x+g*.05;h=y0+H*.94;w=.46;quad([(X,y0,-w),(X,y0,w),(X,h,w),(X,h,-w)],洞,0)
  if far:continue
  for s in(-1,1):rod((X,y0,s*w),(X,h,s*w),.065,柚深,0,4);quad([(X+g*.03,h-.02,s*w),(X+g*.03,h-.02,s*w*.42),(X+g*.05,y0+.35,s*w*.62),(X+g*.05,y0+.35,s*w)],赤,13)
  rod((X,h,-w-.1),(X,h,w+.1),.07,柚深,0,4)
 thatch(x0-.32,x1+.32,e-.18,yr,hw+.42,seed=seed)
def poop():                                                          # 船尾高台：台下是船长舱，正面开门；台上棕榈凉棚罩着掌舵的
 start('Legend poop');x=-12.6;a,b=level(-12.59),level(-12.61);w=W(x,min(b,top(x)))-.08;weave(lambda u,v:(x,a+(b-a)*v,(2*u-1)*w),56,3,tint(柚,1.2),tint(柚,1.05))
 rod((x+.06,b-.02,-w-.05),(x+.06,b-.02,w+.05),.17,柚深,0,6);rod((x+.05,a+.05,-w),(x+.05,a+.05,w),.10,柚深,0,4)
 for z in(-4.35,-3.05,-1.85,-.65,.65,1.85,3.05,4.35):                    # 正中是桅，门开在两边
  c=赤 if abs(z)<2 else 柚深;m=13 if abs(z)<2 else 0;rod((x+.06,a,z),(x+.06,b,z),.12,c,m,6)
  if not far:rod((x+.06,b-.42,z),(x+.06,b-.14,z),.13,赭,13,6,.19,cap=True)
 X=x+.05;h=a+(b-a)*.80;l=a+(b-a)*.36
 for s in(-1,1):
  p,q=s*.80,s*1.70;quad([(X,a,p),(X,a,q),(X,h,q),(X,h,p)],洞,0)
  if not far:rod((X+.02,h,s*.70),(X+.02,h,s*1.80),.08,赭,13,4);[quad([(X+.04,h,s*u),(X+.04,h,s*v),(X+.06,a+.5,s*(v*.6+u*.4)),(X+.06,a+.5,s*u)],赤,13) for u,v in((.80,1.08),(1.70,1.42))]
  for q,r in((s*2.10,s*2.80),(s*3.35,s*4.05)):
   quad([(X,l,q),(X,l,r),(X,h,r),(X,h,q)],窗,13)
   if far:continue
   for c,d in(((l,q),(l,r)),((h,q),(h,r)),((l,q),(h,q)),((l,r),(h,r))):rod((X+.02,*c),(X+.02,*d),.045,赭,13,4)
   for k in(1,2,3):z=q+(r-q)*k/4;rod((X+.02,l,z),(X+.02,h,z),.022,竹,0,3)
 e=12.0                                                              # 凉棚
 for xx in(-15.0,-13.1):
  for s in(-1,1):nodes((xx,level(xx)-.03,s*1.95),(xx,e+.1,s*1.95),.075)
  rod((xx,e+.02,-2.1),(xx,e+.02,2.1),.06,竹深,0,4)
 for s in(-1,1):rod((-15.25,e,s*1.95),(-12.85,e,s*1.95),.06,竹深,0,4)
 thatch(-15.3,-12.8,e-.12,13.15,2.35,rows=5,seed=9,sway=.18,over=.3)
梁=[(-16.035,10.6+(top(-9.2)+.05-6.9)*.62,3.75),(-17.8665,10.6+(top(-12.53)+.05-6.9)*.62,3.35),(-16.95,7.0,3.75)]      # 船尾三根横梁：头两根也拴第四根桅的支索，高低照那边算
def steering():                                                      # 两把大舵桨：桨杆绑在上下两根横梁上，桨叶在水里
 start('Legend steering')
 for x,y,w in 梁:
  rod((x,y,-w),(x,y,w),.17,柚,0,7 if not far else 4,cap=True)
  if not far:
   for s in(-1,1):rod((x,y,s*(w-.12)),(x,y,s*(w+.05)),.20,赭,13,7,cap=True)
 A,B=梁[0],梁[2];d=norm((B[0]-A[0],B[1]-A[1],0));n=(d[1],-d[0],0);f=n      # d 顺着桨杆往下，n 朝船尾；桨杆贴在两根横梁的后面
 for s in(-1,1):
  z=s*3.35;P0=add((A[0],A[1],z),mul(n,.32));Q=lambda l:add(P0,mul(d,l))
  rod(Q(-2.0),Q(7.4),.17,柚亮,0,8 if not far else 4,.19,cap=True)
  L=[(6.3,.22,.24),(7.2,.50,.52),(9.0,.72,.80),(11.0,.80,.95),(12.6,.72,.92),(13.1,.45,.66)]      # 桨叶：三块厚板拼的，下宽上窄
  def C(i,u,e):l,a,b=L[i];return add(add(Q(l),mul(f,-a+(a+b)*u)),(0,0,e*(.15-.05*abs(2*u-1))))
  for i in range(len(L)-1):
   for k in range(3):
    for e in(-1,1):quad([C(i,k/3,e),C(i,(k+1)/3,e),C(i+1,(k+1)/3,e),C(i+1,k/3,e)],tint(柚亮,(.80,.95,.72)[k]*(1. if i<2 else .8)),1)
   for u in(0,1):quad([C(i,u,-1),C(i,u,1),C(i+1,u,1),C(i+1,u,-1)],柚深,1)
  for i in(0,len(L)-1):quad([C(i,0,-1),C(i,1,-1),C(i,1,1),C(i,0,1)],柚深,1)
  if not far:
   for l in(7.5,9.3,11.4):                                             # 夹板
    i=max(j for j in range(len(L)-1) if L[j][0]<=l);t=(l-L[i][0])/(L[i+1][0]-L[i][0]);a,b=(L[i][j]+(L[i+1][j]-L[i][j])*t for j in(1,2))
    for e in(-1,1):rod(add(add(Q(l),mul(f,-a)),(0,0,e*.13)),add(add(Q(l),mul(f,b)),(0,0,e*.13)),.065,柚深,0,4)
   for b in(A,B):                                                      # 绑绳：来回缠，交叉
    c=Q(sum((b[i]-P0[i])*d[i] for i in(0,1)))
    for k in range(5):m=add(c,mul(d,(k-2)*.09));path([add(m,add(mul(n,.25*cos(v*pi/4)),(0,0,.25*sin(v*pi/4)))) for v in range(9)],.05,(竹,席深)[k%2],0,4)
    for g in(-1,1):
     for k in range(3):w=g*(.26+.09*k);path([(b[0],b[1]+.18,z+w),add(c,add(mul(n,.22),mul(d,-.22+.1*k))),(b[0],b[1]-.18,z-w)],.042,席深,0,4)
  t=Q(-1.75);nodes(t,(t[0]+1.0,t[1]-.55,s*.95),.07,竹)                      # 舵柄，伸到掌舵的手边
 for s in(-1,1):                                                      # 第二根梁头挂一盏小油灯；灯位写在开头的 船 里，两边一起改
  x,y,w=梁[1];z=s*3.12;rod((x,y,z),(x,11.42,z),.022,竹深,0,4);k=8 if not far else 5
  rod((x,11.36,z),(x,11.50,z),.24,赭,13,k,.04,cap=True)
  for i in range(3):a=2*pi*i/3;rod((x+.19*cos(a),11.38,z+.19*sin(a)),(x+.19*cos(a),10.98,z+.19*sin(a)),.022,赭,13,3)
  rod((x,10.88,z),(x,11.0,z),.12,0x7d5a2c,13,k,.23,cap=True);rod((x,11.0,z),(x,11.13,z),.055,0xf0c878,13,5,.03,cap=True)
def bow():                                                           # 船头：斜桅挂一面小方席，木碇。斜桅从像座上头高高地过去
 start('Legend bow');a,b=(14.6,8.35,.74),(24.1,14.0,.74);rod(a,b,.24,柚亮,0,8 if not far else 4,.12,cap=True);on_=lambda t:lerp(a,b,t)
 rod((14.75,7.3,.74),(14.75,9.0,.74),.16,柚深,0,6,cap=True)
 if not far:
  for t in(.10,.13,.50,.70,.86):p=on_(t);d=mul(norm(sub(b,a)),.07);rod(sub(p,d),add(p,d),.27-.13*t,竹深,3,7)
  x=on_(.42);c=float(_首(x[1]))                                       # 斜桅和艏柱捆在一起
  for k in range(5):path([(c+u,x[1]-.2+.1*k,v) for u,v in((0,.99),(.54,.56),(.54,-.49),(-.52,-.49),(-.52,.56),(0,.99))],.05,竹 if k%2 else 竹深,0,4)
 u=(.62,0,.785);c=add(on_(.86),(0,-.42,0));w,h=1.75,2.9;M=lambda i,j:add(add(c,mul(u,w*(2*i-1)*(1-.05*j))),(-.55*sin(pi*j*.9)*(1-.4*(2*i-1)**2),-.1-h*j+.22*(2*i-1),0))      # 小方席：斜着挂，正面侧面都看得见
 n,m=(9,8) if not far else (3,3)
 for i in range(n):
  for j in range(m):quad([M(i/n,j/m),M((i+1)/n,j/m),M((i+1)/n,(j+1)/m),M(i/n,(j+1)/m)],tint(席色(i,j),.96),1)
 for j in(0,1):nodes(M(-.07,j),M(1.07,j),.075,竹)
 rod(on_(.86),M(.5,0),.045,竹深,0,4)
 if not far:
  for i in(0,1):path([M(i,j/m) for j in range(m+1)],.032,竹深,0,3)
  for i in range(n+1):p=M(i/n,0);rod(add(p,(0,-.05,0)),add(p,(0,.09,0)),.085,席深,0,4)
 start('Legend ropes')
 line(M(0,1),(17.4,top(17.4)+.1,-wt(17.4)),.03,竹深,2);line(M(1,1),(17.4,top(17.4)+.1,wt(17.4)),.03,竹深,2)
 start('Legend anchors')                                               # 木碇：木爪、石横杆
 for s in(-1,1):
  x=14.3;z=s*(wt(x)+.42);y=top(x);q=(x+.55,y-3.1,s*(W(x+.5,y-3.1)+.55));rod((x,y+.6,z),q,.15,柚深,0,6,.17,cap=True)
  for g in(-1,1):rod(q,(q[0]+g*.95,q[1]+1.15,q[2]+s*.12),.15,柚深,0,5,.05,cap=True)
  rod((x-.95,y-.15,z+s*.05),(x+1.05,y-.05,z+s*.05),.16,0x8b8375,0,6,cap=True)
  if not far:rod((x-.14,y-.10,z),(x+.22,y-.10,z),.21,竹深,0,6);[rod((x+.08*k-.1,y+.05,z+s*.1),(x+.08*k-.1,y+.22,s*(wt(x)-.1)),.05,竹,0,4) for k in range(4)]
def cargo():                                                         # 甲板上：大陶瓮、藤包、缆绳盘、缆柱
 start('Legend cargo');K=8 if not far else 5
 def jar(x,z,k,c):
  y=level(x)-.02;p=((0,.22),(.18,.36),(.45,.44),(.72,.34),(.84,.17),(.93,.21))
  for (a,r),(b,q) in zip(p,p[1:]):rod((x,y+a*k*1.15,z),(x,y+b*k*1.15,z),r*k,tint(c,1.12 if a>.4 else .95),13,K,q*k)
  rod((x,y+.88*k*1.15,z),(x,y+.95*k*1.15,z),.18*k,赤,13,K,cap=True)
 J=[(-6.95,4.15,1.05,0x5b3520),(-6.95,-4.15,1.05,0x6d4a28),(-6.9,3.2,.9,0x6d4a28),(-6.1,4.45,.85,0x4a3a26),(-6.9,-3.25,.85,0x5b3520),(9.0,3.9,.9,0x5b3520),(9.05,-3.75,1.,0x4a3a26),(8.35,-4.15,.8,0x6d4a28)]
 for q in J[:8 if not far else 2]:jar(*q)
 if not far:
  for x,z,r in((8.3,4.35,.42),(13.6,1.75,.45),(-10.4,-3.4,.45),(-.2,-4.6,.42)):
   for k in range(3):path([(x+r*(1-.10*k)*cos(i*pi/6),level(x)+.07+.12*k,z+r*(1-.10*k)*sin(i*pi/6)) for i in range(13)],.075,(竹,席深,竹)[k],0,4)
  for x,z,t in((-.6,4.35,0),(.35,4.45,0),(-.1,4.4,.61),(1.0,-4.4,0),(-1.1,-4.2,0)):              # 藤包
   y=level(x)+.02+t;box((x,y+.29,z),(.86,.60,.66),tint(席,.9),1);[box((x+e,y+.29,z),(.05,.63,.69),竹深,0) for e in(-.22,.22)]
 for x,y,z in [sheetLead(m) for m in(0,1,2)]+[(m+1.26,level(m+1.26)+.8,.33) for m in(0.,11.5,-11.5)]:      # 帆索的缆柱
  rod((x,level(x)-.05,z),(x,y+.22,z),.14,柚深,0,6,.12,cap=True);rod((x,y+.02,z-.30),(x,y+.02,z+.30),.075,柚,0,5,cap=True)
 rod((-16.607,level(-16.6)-.05,.18),(-16.607,11.5,.18),.10,柚深,0,5,cap=True)
def sheetLead(m):return ((-8.45,8.35,.58),(1.15,7.05,.58),(-15.7,level(-15.7)+.62,.58))[m]
def lids():                                                          # 没装炮的那一组，炮窗拿厚板盖上
 for g in range(4):
  start('Shutter %d 0'%g)
  for x,y,*_ in 窗口:
   if not any(abs(x-a)<.5 and abs(y-b)<.2 for a,b in 组[g]):continue
   for s in(-1,1):
    h=半-.03;A=[(x+a*h,y+b*h,s*(out(x+a*h,y+b*h)-.06)) for a,b in((-1,-1),(1,-1),(1,1),(-1,1))];quad(A,柚,1)
    for f in(.25,.75):rod(lerp(A[0],A[3],f),lerp(A[1],A[2],f),.05,柚深,0,4)
    c=lerp(A[0],A[2],.5);rod(c,add(c,(0,0,s*.12)),.07,竹深,0,6,cap=True)
def fan(n,f,h,lean=.22,roach=.25):                                     # 一面斜挂的长方席帆：f 下桁两头，h 上桁两头（离桅多远、多高），当中按直线排，两边稍稍鼓
 o=[]
 for i in range(n):t=i/(n-1);b=sin(pi*t);o.append(tuple(round(v,3) for v in(f[0]+(h[0]-f[0])*t-lean*b,f[1]+(h[1]-f[1])*t,f[2]+(h[2]-f[2])*t-roach*b,f[3]+(h[3]-f[3])*t)))
 return o
帆=[fan(11,(5.4,9.4,-6.0,13.6),(2.3,26.4,-9.2,34.6)),fan(9,(4.1,10.2,-5.6,13.6),(1.8,22.6,-8.0,29.8)),fan(7,(3.4,12.6,-3.0,14.9),(1.9,21.8,-4.8,26.6),.15,.1)]
def 席色(i,k,l=0):                                                    # 编席：一张张拼起来的，深浅不匀。引擎给 29 型的席子乘过一道红，这里先调黄绿一点
 r=random.Random((i*7919+k//3*104729+l//4*31)&0xffffff);return tint(0xcfb178,.90+.17*r.random()+(.03 if (i+k)%2 else 0))
def keep(name,rows):                                                 # 只留下桁、上桁那两串：斜帆中间没有竹条
 b=parts['Caravel '+name];z=pack.size*3;o=bytearray()
 for i in range(0,len(b),z):
  v=pack.unpack_from(b,i)[5]
  if v<0 or round(v) in rows:o+=b[i:i+z]
 parts['Caravel '+name]=o
def resume(name):
 global buf;buf=parts['Caravel '+name]
def sails():
 global rigs,rope28;src=(root/'rig29.py').read_text().split('# Emit the same end stations')[0]
 for a,b in (('height=rows[-1][1]+.64','height=top-1.5'),('.33 if not m else .234,0x68402c,0,10,.138','.40 if not m else .33,0x6b4a30,0,10,.17'),
  ('r=.362 if y<foot+2 else .185 if y<top else .109','r=(.44 if not m else .37) if y<foot+2 else .21 if y<top else .12'),('.137,brass,13,7,.035','.15,0xbb8a45,13,7,.04'),
  ('r=.137 if i in [0,len(rows)-1] else .085','r=.16'),('r=.143 if i in (0,len(rows)-1) else (.104 if not m else .091)','r=.19 if not m else .165'),
  ('wrap(-.021,1.027,r*.74,0xb47935','wrap(-.045,1.05,r*.74,0xa07a45'),('spar(i,-.018),spar(i,1.018),r,0x483220','spar(i,-.04),spar(i,1.04),r,0x8a6538'),
  ('.368*cos(k*pi/8),0,-.69+.373*sin(k*pi/8)','.47*cos(k*pi/8),0,-.69+.47*sin(k*pi/8)'),('quad(pos,tone[i%4],5,j,uv)','quad(pos,席色(i,k,l),5,j,uv)')):assert a in src,a;src=src.replace(a,b)
 exec(compile(src,'rig29.py','exec'),globals());rope28=0x7a5a32
 rigs=[(0.,36.6,帆[0]),(11.5,31.0,帆[1]),(-11.5,27.7,帆[2])]
 g=globals();舷=g['side'];g['side']=lambda x,h,s,o:(x,top(x)+.05,s*(wt(x)+.03));battenRig();g['side']=舷
 for m in range(3):n=len(帆[m])-1;keep('Bamboo %d'%m,(0,n));keep('Sheet spans %d'%m,(0,n))
 for m,(x,t,rows) in enumerate(rigs):                                   # 桅上一道道藤箍；前支索拴到船头
  resume('Standing timber %d'%m);f=level(x);h=t-1.5;r0,r1=(.40 if not m else .33),.17
  for k in range(7 if not far else 0):
   y=f+2.6+(h-f-4.)*k/6;r=r0+(r1-r0)*(y-f)/(h-f)
   for e in(-.12,0,.12):rod((x,y+e-.05,0),(x,y+e+.05,0),r+.03,竹 if e else 竹深,0,8)
  if m==1:line((x,t-2.,0),(23.2,13.46,.70),.045,tar,4);line((x,t-6.5,0),(18.95,12.6,0),.045,tar,4)
def seal():                                                          # 船身的封皮：比外板缩进一点，到舷顶为止
 N,K=28,[0,.05,.12,.2,.3,.42,.55,.68,.8,.9,.985];o=[]
 def Q(i,j,s):t=(-1+2*i/N)*.97;k=K[j];y=底+(yt(t)-底)*k;return (t*xe(t,y),y,s*max(.0,P(t,k)-.10))
 def q(a,b,c,d):v=(a,b,c,d);o.extend(v[k] for k in(0,1,2,2,3,0))
 M=len(K)-1
 for i in range(N):
  for j in range(M):q(Q(i,j,1),Q(i+1,j,1),Q(i+1,j+1,1),Q(i,j+1,1));q(Q(i,j+1,-1),Q(i+1,j+1,-1),Q(i+1,j,-1),Q(i,j,-1))
  q(Q(i,0,-1),Q(i+1,0,-1),Q(i+1,0,1),Q(i,0,1));q(Q(i,M,1),Q(i+1,M,1),Q(i+1,M,-1),Q(i,M,-1))
 for j in range(M):q(Q(0,j,-1),Q(0,j,1),Q(0,j+1,1),Q(0,j+1,-1));q(Q(N,j+1,-1),Q(N,j+1,1),Q(N,j,1),Q(N,j,-1))
 return o
def deck():                                                          # 接舷时人站哪儿：甲板三层，和底船同高；船头船尾两尖上不站人
 o=[]
 for k in range(37):
  x=k-18
  if not -15<=x<=15:o.append((0,0,0));continue
  o.append((round(level(x)*100),round((W(x,min(top(x),level(x)))-.35)*100),round((top(x)+.85)*100)))
 return o
def build():
 hull();keel();endpost(1);endpost(-1);knee();gunports();gunwale();band();deckwork()
 hut(3.35,8.05,2.15,8.75,2.05,1);hut(-6.7,-1.75,2.15,8.6,2.0,2);poop();steering();bow();cargo();lids();sails()
