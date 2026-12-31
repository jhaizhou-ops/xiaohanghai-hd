"""武装卡拉维尔（1510 年代，葡萄牙护航的小战船）：细长尖低的深色油木船身，舷边一道红白红的带子；艏楼底下探出一只长尖喙；艉楼往上收两级，一圈浅橡木拱窗拱廊；四根桅，后头三面三角帆一面比一面小。
骨架是 5 型（轻帆船）：船身、炮、前桅中桅后桅、帆照旧；甲板、船楼、尖喙、斜桅、艇是这里造的，第四根桅立在艉楼最后头。"""
船=dict(底='light',
 去=('Caravel 01b','Caravel 02','Caravel Removable','Caravel Stem','Caravel Square','Caravel Barge','Caravel Beakhead','Caravel Figure','Caravel 07','Caravel Gun deck','Caravel Shutter','Armor','Caravel Clad','Ports 2'),
 色={'Caravel 01 •':[(-.05,0x231812),(1.5,0x38271c),(20,0x432e20)],'Caravel Rudder':[(-.05,0x231812),(20,0x432e20)],'Caravel Rebates':[(20,0x6e4a2c)],'Ports 0':[(20,0x4a3322)],'Caravel Cargo':[(20,0x6b5238)],'Caravel Standing gear':[(20,0x5a3f2a)],
  'Caravel Course':dict(底=0xf1ead9),'Caravel Upper':dict(底=0xf1ead9),'Caravel Course 1':dict(底=0xf1ead9,条=0xb2261b,数=7),'Caravel Upper 1':dict(底=0xf1ead9,条=0xb2261b,数=7),'Caravel Course 2':dict(底=0xb2261b),'Caravel Upper 2':dict(底=0xb2261b)},
 添桅=[(2,-17.75,7.42,.58,.64,0.)],
 放帆={'1.4':(1.55,1.35)},
 灯=(-18.62,10.72,2.02),
 像座=(21.92,5.94),
)
油木,油暗,橡,橡暗,红漆,白漆,木沿,板色,洞=0x432e20,0x2a1d15,0x94683e,0x634327,0xa3261c,0xe9e1cd,0x553a26,0xa67f54,0x0d0a08
后,前,后板,前板,尾板=-8.1,10.6,5.62,4.52,7.10                          # 后甲板、前甲板从哪里起；几层甲板离基准多高
def hz(x,h):                                                         # 真的 x 处的站号、船舷离中线多远
 a,b=-17.,18.
 for _ in range(30):
  m=(a+b)/2;a,b=(m,b) if side(m,h,1)[0]<x else(a,m)
 return a,side(a,h,1)[2]
def cr(L,t):                                                        # 过各点的顺滑曲线上一点
 t*=len(L)-1;k=min(len(L)-2,int(t));f=t-k;g=lambda i:L[max(0,min(len(L)-1,i))];a,b,c,d=g(k-1),g(k),g(k+1),g(k+2);return tuple(.5*(2*b[q]+(c[q]-a[q])*f+(2*a[q]-5*b[q]+4*c[q]-d[q])*f*f+(3*b[q]-a[q]-3*c[q]+d[q])*f**3) for q in range(len(b)))
def sm(L,n):n=n if not far else max(3,n//3);return [cr(L,i/n) for i in range(n+1)]
def lid(x,y,s):                                                     # 炮窗盖：和船身一色，三块板两条铁箍
 q=lambda a,b,o:(lambda u:side(u,y+b,s,.035+o))(hz(x+a,y+b)[0]);w=.41 if not far else .47
 for j in range(3 if not far else 1):n=3 if not far else 1;a,b=-w+2*w*j/n,-w+2*w*(j+1)/n;quad([q(-w,a,0),q(w,a,0),q(w,b,0),q(-w,b,0)],tint(橡暗,(.9,.78,.98)[j]),1)
 if far:return
 for a in(-.24,.24):quad([q(a-.035,-w+.06,.022),q(a+.035,-w+.06,.022),q(a+.035,w,.022),q(a-.035,w,.022)],0x1b1a1c,2);[rod(q(a,b,.0),q(a,b,.05),.028,0x1b1a1c,2,4,cap=True) for b in(-.22,.10,.36)]
 path([q(.075*cos(i*pi/3),-.20+.075*sin(i*pi/3),.045) for i in range(7)],.018,铁,2,3)
def lids():
 for g in range(4):
  start('Shutter %d 0'%g)
  for x in((6.2,7.43,8.66),(-4.94,-3.71,-2.48),(2.48,3.71,4.94),(-8.66,-7.43,-6.2))[g]:
   for s in(-1,1):lid(x,2.65,s)
 start('Legend blank lids')
 for x in(-13.04,-11.59,-10.12,-1.235,0.,1.235,10.12,11.59,13.04):
  for s in(-1,1):
   lid(x,2.65,s);q=lambda a,b:(lambda u:side(u,2.65+b,s,.03))(hz(x+a,2.65+b)[0]);L=[q(-.44,-.44),q(.44,-.44),q(.44,.44),q(-.44,.44)]
   for i in range(4):rod(L[i-1],L[i],.05,橡暗,0,4 if not far else 3)
def cap(a,b,h,c=木沿,w=.20,t=.11,step=1.):                           # 压在舷墙顶上的一条帽木
 n=max(2,round((b-a)/(step*(2 if far else 1))));q=[(-w,-.02),(-w,t),(w,t),(w,-.02),(-w,-.02)]
 for s in(-1,1):
  C=lambda x,k:on(x,h+q[k][1],s,q[k][0]+.02)
  for i in range(n):
   x,y=a+(b-a)*i/n,a+(b-a)*(i+1)/n
   for k in range(4):quad([C(x,k),C(y,k),C(y,k+1),C(x,k+1)],tint(c,(.8,1.25,1,.6)[k]),0)
  for x in(a,b):quad([C(x,k) for k in range(4)],c,0)
def wall(a,b,lo,hi,rows,c=油木,d=.06,inner=True):                      # 一段舷墙：外头横板，里头也铺上
 n=max(2,round((b-a)/(1. if not far else 2.)));R=rows if not far else max(1,rows//2);S=shades(c,(1,.90,1.10,.95))
 for s in(-1,1):
  for i in range(n):
   x,y=a+(b-a)*i/n,a+(b-a)*(i+1)/n
   for j in range(R):
    p,q=lo+(hi-lo)*j/R,lo+(hi-lo)*(j+1)/R;quad([on(x,p,s,d),on(y,p,s,d),on(y,q,s,d),on(x,q,s,d)],S[(j*3+i//3)%4],1)
    if j and not far:quad([on(x,p-.012,s,d+.013),on(y,p-.012,s,d+.013),on(y,p+.012,s,d+.013),on(x,p+.012,s,d+.013)],油暗,1)
   if inner:quad([on(x,lo,s,-.12),on(y,lo,s,-.12),on(y,hi,s,-.12),on(x,hi,s,-.12)],tint(橡暗,(1,.9)[i%2]),1)
  for x in(a,b):quad([on(x,lo,s,-.12),on(x,lo,s,d),on(x,hi,s,d),on(x,hi,s,-.12)],c,1)
def topside():
 start('Legend topsides')
 wall(-17,18.,3.62,4.50,1);wall(-17,后,4.50,6.32,5);wall(前,18.,4.50,5.74,4)
 for lo,hi,c in((3.60,3.88,红漆),(3.88,4.26,白漆),(4.26,4.54,红漆)):strip(-17,18.,lo,hi,c,.095,.9)      # 就这一道红白红的带子，从船头通到船尾
 for h in(3.74,4.42):bead(-17,18.,h,.032,油暗,.10,0,1.,4)
 if not far:                                                          # 白条上一溜钉头
  for i in range(29):
   x=-16.4+i*1.18
   for s in(-1,1):p=on(x,4.08,s,.095);rod(p,on(x,4.08,s,.135),.055,油暗,2,5,.035,cap=True)
 cap(后,前,4.50);cap(-13.7,后,6.32);cap(前,17.95,5.74)

 a,b=[on(18.,3.6,s,.06) for s in(-1,1)],[on(18.,5.85,s,.06) for s in(1,-1)];quad(a+b,油木,1)      # 船头收口
 wale(-17,18.,3.50,.24,.19,油暗,step=1.);wale(-17,17.9,1.66,.22,.17,油暗,step=1.);wale(-17,17.9,.55,.20,.14,油暗,step=1.);wale(-17,后,5.62,.16,.15,油暗,step=1.);wale(前,18.,4.62,.12,.13,油暗,step=1.)
 for a,b,h,d in((-17,-15.4,-.2,.5),):wale(a,b,h,.5,d,0x231812,step=.6)
 for x in(-11.1,-9.45,-5.57,-1.88,1.88,5.57,9.36,10.85,12.3):               # 竖着的护木，从水线一直压到舷沿
  hi=4.47 if 后<x<前 else 5.6 if x>0 else 6.2;rider(x,1.66,hi,.17,.20,橡暗,n=4)
def swivel(p,s,k=1.,fwd=0.):                                        # 青铜小回旋炮，p 落脚处
 q=add(p,(0,.28*k,0));rod(p,q,.05*k,铁,2,5);c=add(q,(0,.12*k,0));d=norm((fwd,-.04,s*(1-abs(fwd))));[rod(q,add(q,(e*.11*k,.12*k,0)),.022*k,铁,2,4) for e in(-1,1)]
 a,b=add(c,mul(d,-.36*k)),add(c,mul(d,.62*k));tube([a,add(c,mul(d,-.1*k)),add(c,mul(d,.48*k)),b],[.11*k,.105*k,.07*k,.095*k],0xb98a45,2,8);rod(add(b,mul(d,-.03)),add(b,mul(d,.006)),.05*k,黑,13,6,cap=True);rod(a,add(a,mul(d,-.24*k)),.022*k,木沿,0,4,cap=True);rod(add(c,(-.13*k,0,0)),add(c,(.13*k,0,0)),.03*k,0xb98a45,2,5)
def decks():
 start('Legend decks');y=lambda x,h:side(x,h,1)[1];W=lambda x,h:abs(side(x,h,1)[2])-.10
 dl=lambda a,b,h,n,r=10:deckline([(x,form.sheer(x)+h,W(x,h)) for x in [a+(b-a)*i/n for i in range(n+1)]],板色,rows=r)
 dl(后,前,3.665,9);dl(-17.,后,后板,6);dl(前,18.,前板,5,8)
 for x,lo,hi,g in((后-.05,3.65,后板,1),(前+.05,3.65,前板,-1)):                      # 两道横墙：门、小窗、梯子
  z=W(x,lo)+.1;yo=form.sheer(x);p=lambda u,v,o=0.:(x+g*o,yo+lo+(hi-lo)*v,(2*u-1)*z);planked(p,6,4,油木);edge(p,1.,.09,橡暗,.03,mat=0);edge(p,.03,.05,油暗,.03,mat=0)
  if g>0:
   window(p,.44,.56,.03,.88,橡,glass=洞,kind='圆',mullion=False,o=.05)
   for a in(.12,.80):window(p,a,a+.08,.36,.82,橡,o=.05)
   for s in(-1,1):stairs((x+1.35,yo+lo,s*1.42),(x+.05,yo+hi,s*1.42),.78,6,橡暗)
  else:
   for s in(-1,1):stairs((x-.80,yo+lo,s*.95),(x-.05,yo+hi,s*.95),.70,3,橡暗)
 for x0,x1,w in((1.0,2.7,.85),(-3.65,-2.35,.75)):                            # 舱口木格
  yo=form.sheer(x0)+3.69
  for a,b in(((x0,-w),(x1,-w)),((x1,-w),(x1,w)),((x1,w),(x0,w)),((x0,w),(x0,-w))):beam([(a[0],yo+.07,a[1]),(b[0],yo+.07,b[1])],.08,.12,橡暗,0)
  quad([(x0,yo+.06,-w),(x1,yo+.06,-w),(x1,yo+.06,w),(x0,yo+.06,w)],洞,13)
  if not far:
   for i in range(1,7):x=x0+(x1-x0)*i/7;box((x,yo+.13,0),(.10,.07,2*w),板色,0)
   for i in range(1,7):z=-w+2*w*i/7;box(((x0+x1)/2,yo+.135,z),(x1-x0,.07,.10),tint(板色,.88),0)
 boat()
def boat():                                                         # 甲板上的小艇，扣在两道垫木上
 start('Legend boat');x0,x1=3.7,7.3;yo=3.68;N=10 if not far else 5;K=4 if not far else 2
 def P(u,k,s):
  t=2*u-1;b=.72*(1-abs(t)**2.4*(1. if t>0 else .55));h=.62+.16*t*t;f=k/K;return x0+(x1-x0)*(u if t<0 else u*(1-.0*f)),yo+.22+.10*max(0.,t)**2*(1-f)+h*f,s*b*(.30+.70*f**.6)
 for s in(-1,1):
  for i in range(N):
   for k in range(K):quad([P(i/N,k,s),P((i+1)/N,k,s),P((i+1)/N,k+1,s),P(i/N,k+1,s)],tint(橡,(1,.86,1.08,.93)[(k*2+i//4)%4]),1)
  path([P(i/N,K,s) for i in range(N+1)],.045,红漆,13,4)
 for i in range(N):quad([P(i/N,0,-1),P((i+1)/N,0,-1),P((i+1)/N,0,1),P(i/N,0,1)],橡暗,1)
 quad([P(0,0,-1),P(0,K,-1),P(0,K,1),P(0,0,1)],橡,1)
 for u in(.22,.45,.68):a,b=P(u,K*.8,-1),P(u,K*.8,1);box((a[0],a[1],0),(.18,.05,2*b[2]),橡暗,0)
 for u in(.2,.8):box((x0+(x1-x0)*u,yo+.10,0),(.16,.26,1.1),木沿,0)
# —— 艉楼 ——
def aft(y):return -17.02-.45*max(0.,y-4.85)                             # 整面船尾往后仰的斜面
def BW(x):x_=max(-17.,x);return abs(side(x_,5.62,1)[2])*1.0+.24*min(1.,(-13.6-x)/1.2+.3)+(x+17.)*.10*(x<-17)
def castle(s):                                                       # 上层艉楼的侧面：比船身挑出一截
 def f(u,v,o=0.):
  x=-18.3;[x:=aft(form.sheer(x)+后板-.05+(尾板-后板+.05)*v) for _ in range(4)];x=x+(-13.75-x)*u;return x,form.sheer(x)+后板-.05+(尾板-后板+.05)*v,s*(BW(x)+.05*v+o)
 return f
def tail(u,v,o=0.):                                                  # 上层艉楼的后脸
 t=2*u-1;p=castle(1)(0.,v);return p[0]+.22*t*t-o,p[1],t*p[2]
def lower(u,v,o=0.):                                                 # 下层：从船身尾板接上来
 t=2*u-1;y0,y1=4.55,castle(1)(0.,0.)[1]-.02;y=y0+(y1-y0)*v;return aft(y)+.18*t*t*v-o,y,t*(2.18-.02*v)
def arcade(p,n,h,c,c2,u0=0.,u1=1.,v=1.,o=.02):                         # 上沿一圈小拱廊：细柱、圆拱、扶手
 U=[u0+(u1-u0)*i/n for i in range(n+1)];up=lambda u,y,q=0.:add(p(u,v,o+q),(0,y,0))
 for y,r in((.05,.055),(h,.075)):path([up(u,y) for u in U],r,c2 if y>.1 else c,0,5)
 for i,u in enumerate(U):
  if far and i%2:continue
  (rod(up(u,.05),up(u,h),.05,c,0,3)) if far else rod(up(u,.05),up(u,.16),.075,c,0,5,.045)
  if far:continue
  rod(up(u,.14),up(u,h*.60),.042,c,0,5 if not far else 3);rod(up(u,h*.58),up(u,h*.66),.045,c,0,5,.075)
 if not far:
  for a,b in zip(U,U[1:]):
   k=6;t=[i/k for i in range(k+1)];g=lambda q:h*(.66+.27*arch('圆',2*q-1))
   for q,r in zip(t,t[1:]):quad([up(a+(b-a)*q,g(q)),up(a+(b-a)*r,g(r)),up(a+(b-a)*r,h),up(a+(b-a)*q,h)],c,0)
def finial(p,k=1.):rod(p,add(p,(0,.42*k,0)),.10*k,橡暗,0,6,.07*k);rod(add(p,(0,.40*k,0)),add(p,(0,.50*k,0)),.13*k,橡,0,6,.10*k,cap=True);ball(add(p,(0,.62*k,0)),.12*k,橡,7,1.15);rod(add(p,(0,.72*k,0)),add(p,(0,.92*k,0)),.05*k,橡,0,5,.01)
def pil(p,u,c,d,k=1.):V=lambda t:p(u,c+(d-c)*t,.05);rod(V(0),V(.12),.10*k,橡,0,6,.07*k);rod(V(.12),V(.84),.055*k,橡,0,6 if not far else 3);rod(V(.84),V(1),.06*k,橡,0,6,.12*k)
def bays(p,n,c,d,u0=0.,u1=1.,lit=(0,)):                                 # 一排圆拱窗，隔着小柱
 for i in range(n):
  a,b=u0+(u1-u0)*i/n,u0+(u1-u0)*(i+1)/n;g=(b-a)*.17;window(p,a+g,b-g,c+.03,d-.05,橡,glass=窗 if i%len(lit)==0 or lit==(0,) else 洞,rise=.38,o=.03)
 for i in range(n+1):pil(p,min(.99,max(.01,u0+(u1-u0)*i/n)),c,d)
def stern():
 start('Legend sterncastle')
 planked(lower,8,5,油木)
 角=[]
 for s in(-1,1):                                                      # 尾板两侧的三角封口
  def f(u,v,o=0.):a=lower(1. if s>0 else 0.,v);z=abs(side(-17,max(3.6,a[1]-form.sheer(-17)),1)[2])+.06;return a[0]+(-16.98-a[0])*u-o*.5,a[1],s*(abs(a[2])+(z-abs(a[2]))*u+o*.85)
  surf(f,1,4,油木,1);角.append(f)
 for i in range(3):                                                    # 红白红的带子绕过船尾
  a,b=(3.60,3.88,4.26,4.54)[i:i+2];y=lambda h:(form.sheer(-17)+h-4.55)/(castle(1)(0.,0.)[1]-.02-4.55);[surf(p,m,1,(红漆,白漆,红漆)[i],13,.035,0,1,y(a),y(b)) for p,m in((lower,8),(角[0],1),(角[1],1))]
 bays(lower,3,.50,.90,.10,.90);edge(lower,.47,.06,橡暗,.05,mat=0);edge(lower,.93,.07,橡,.05,mat=0)
 for j in range(4 if not far else 1):v0,v1=j/(4 if not far else 1),(j+1)/(4 if not far else 1);[surf(p,m,1,tint(橡暗,(1,.88,1.08,.94)[j]),1,0,0,1,v0,v1) for p,m in((castle(1),8),(castle(-1),8),(tail,8))]
 for p,n in((castle(1),5),(castle(-1),5),(tail,5)):
  bays(p,n,.20,.86,.02,.98)
  for v,r,c in((0.,.10,橡暗),(.16,.045,橡),(.90,.05,橡),(1.,.10,橡暗)):edge(p,v,r,c,.05,mat=0)
  if not far:                                                          # 窗下一排红白小方格
   for i in range(2*n):a,b=.02+.96*i/(2*n),.02+.96*(i+1)/(2*n);patch(p,a+.006,b-.006,.055,.125,(红漆,白漆)[i%2],.025)
 for s in(-1,1):                                                       # 挑出来那截的底和托座
  f=castle(s);M=8 if not far else 3
  for i in range(M):a,b=i/M,(i+1)/M;w=lambda u:(max(-17.,f(u,0)[0]),f(u,0)[1]-.42,s*(abs(side(max(-17.,f(u,0)[0]),5.2,1)[2])+.02));quad([f(a,0),f(b,0),w(b),w(a)],tint(橡暗,.7),1)
  if not far:
   for x in(-16.9,-15.28,-13.9):p=min((f(k/40,0,.02) for k in range(41)),key=lambda p:abs(p[0]-x));q=(x,p[1]-.75,s*(abs(side(x,4.9,1)[2])+.10));arc([p,(lerp(p,q,.5)[0],lerp(p,q,.45)[1],s*(max(abs(p[2]),abs(q[2]))-.02)),q],.075,橡,5,5)
 for i in range(5 if not far else 3):                                       # 后脸底下的弯托座，落在尾板上
  u=(i+.5)/(5 if not far else 3);p=tail(u,0,.03);q=lower(u,.90,.10);rod(p,q,.09,橡,0,5)
 L=[(x,form.sheer(x)+尾板,BW(x)) for x in(-18.85,-17.8,-16.5,-15.1,-13.75)];deckline(L,板色,rows=8)      # 顶上的甲板
 z=BW(-13.75);yo=form.sheer(-13.75);p=lambda u,v,o=0.:(-13.75+o,yo+后板+(尾板-后板)*v,(2*u-1)*z);planked(p,6,4,油木);edge(p,1.,.10,橡暗,.04,mat=0)      # 前脸：门和两扇窗
 window(p,.43,.57,.02,.86,橡,glass=洞,mullion=False,o=.05)
 for a in(.16,.72):window(p,a,a+.12,.34,.84,橡,o=.05)
 for s in(-1,1):stairs((-12.75,yo+后板,s*1.05),(-13.7,yo+尾板,s*1.05),.62,5,橡暗)
 h=.86;arcade(castle(1),9,h,橡,橡暗);arcade(castle(-1),9,h,橡,橡暗);arcade(tail,7,h,橡,橡暗);q=lambda u,v,o=0.:(-13.75+o,yo+尾板-1+v,(2*u-1)*(z+.05))
 for a,b in((0.,.18),(.42,.58),(.82,1.)):arcade(q,2,h,橡,橡暗,a,b)
 for s in(-1,1):
  c=castle(s)(1.,1.,.02);rod(add(c,(0,-.1,0)),add(c,(0,h+.05,0)),.11,橡暗,0,6);finial(add(c,(0,h,0)))
  c=castle(s)(0.,1.,.0);rod(add(c,(.05,-.1,0)),add(c,(.05,h+.05,0)),.12,橡暗,0,6);t=(-18.62,c[1]+h+.03,s*2.02);rod((c[0]+.05,c[1]+h-.05,c[2]),t,.09,橡暗,0,5);lantern(t,.98,metal=0xb98a45)
def rails():                                                        # 后甲板、艏楼舷墙上再添一道花瓶柱栏杆，几门小青铜炮
 start('Legend rails')
 for s in(-1,1):
  for a,b,h,n in((-13.6,后+.1,6.42,14),(前+.1,17.2,5.84,16)):rail(lambda u,v,o=0.:on(a+(b-a)*u,h,s,.02+o),n,.50,橡,橡,mat=0);[finial(add(on(x,h,s,.02),(0,.0,0)),1.) for x in(后+.1 if a<0 else 前+.1,)]
  p=lambda u,v,o=0.:on(前+(17.-前)*u,4.60+.82*v,s,.06+o);gunrow(p,3,.66,.20,橡,u0=.03,u1=.52,g=.085,l=.62,o=.03)
  for x in(-4.9,-1.2,3.7,8.0)if not far else(-1.2,8.0):swivel(on(x,4.60,s,.02),s,1.05)
  for x in(-12.2,-9.3)if not far else(-9.3,):swivel(add(on(x,6.42,s,.02),(0,.52,0)),s,.95)
  if not far:                                                          # 炮眼（下层艉楼侧面）
   p=lambda u,v,o=0.:on(-17+8.9*u,4.50+1.1*v,s,.06+o);[gunhole(p,(x+17)/8.9,.52,.21,橡,g=.09,l=.66,o=.03) for x in(-16.1,-14.55,-12.4,-10.3)]
# —— 船头 ——
def bow():
 start('Legend beak');st=form.stem
 beam([(st(-3.2+.6*i),-3.2+.6*i,0.) for i in range(13)]+[(18.0,4.3,0),(18.0,5.6,0)],.14,.16,木沿,0)
 A=[(st(.45)-.12,.45),(17.45,1.85),(18.9,3.1),(20.35,4.15),(21.3,4.96),(22.03,5.84)];B=[(st(.9)-.2,.9),(17.2,2.8),(17.9,4.1),(19.5,4.38),(20.85,4.95),(21.4,5.86)]
 N=18 if not far else 7;R=5 if not far else 1;S=shades(油木,(1,.88,1.1,.95))
 G=lambda t,k,s,o=0.:(lambda a,b:(a[0]+(b[0]-a[0])*k,a[1]+(b[1]-a[1])*k,s*(.17+o)))(cr(A,t),cr(B,t))
 for i in range(N):
  a,b=i/N,(i+1)/N
  for s in(-1,1):
   for j in range(R):quad([G(a,j/R,s),G(b,j/R,s),G(b,(j+1)/R,s),G(a,(j+1)/R,s)],S[(j*3+i//4)%4],1)
  quad([G(a,0,-1),G(b,0,-1),G(b,0,1),G(a,0,1)],木沿,0);quad([G(a,1,-1),G(b,1,-1),G(b,1,1),G(a,1,1)],木沿,0)
 quad([G(1,0,-1),G(1,0,1),G(1,1,1),G(1,1,-1)],木沿,0);beam([(21.22,5.84,0),(22.12,5.89,0)],.26,.10,橡暗,0);path([(21.67,5.87+.13*cos(i*pi/4),.29*sin(i*pi/4)) for i in range(9)],.045,0xb98a45,2,5)      # 喙尖：一块厚木箍着铜箍，船首像就坐在上头
 for s in(-1,1):path([G(.03+.97*i/N,.06,s,.015) for i in range(N+1)],.036,橡,0,4)
 U,L={},{}
 for s in(-1,1):                                                       # 喙的两边：上下两道弯梁，中间立花瓶柱，底下一面收拢的船板
  U[s]=[on(14.6,4.62,s,.16),on(16.2,4.50,s,.30),(17.9,4.90,s*1.05),(19.5,5.10,s*.70),(20.8,5.48,s*.40),(21.67,5.86,s*.21)];L[s]=[on(14.4,3.62,s,.16),on(16.0,3.52,s,.26),(17.8,3.94,s*.84),(19.35,4.16,s*.56),(20.6,4.70,s*.33),(21.52,5.47,s*.18)]
  u,l=sm(U[s],26),sm(L[s],26);w=lambda n,a:[a*min(1.,.25+.75*i/max(1,n*.12)) for i in range(n+1)];beam(u,w(len(u)-1,.075),w(len(u)-1,.11),橡暗,0,橡);beam(l,w(len(l)-1,.085),w(len(l)-1,.13),橡暗,0,橡);path([add(p,(0,0,s*.085)) for p in l[len(l)//5:]],.034,红漆,13,4)
  n=22 if not far else 7;T=lambda i:.30+.70*i/n
  F=lambda t,k:(lambda a,b:tuple(a[q]+(b[q]-a[q])*k for q in range(3)))(cr(L[s],t),G(max(0.,(t-.16)/.84),.62 if t>.42 else .62,s,.0))
  for i in range(n):
   for k in range(3 if not far else 1):K=3 if not far else 1;quad([F(T(i),k/K),F(T(i+1),k/K),F(T(i+1),(k+1)/K),F(T(i),(k+1)/K)],S[(k*3+i//5)%4],1)
  if not far:
   for i in range(17):
    t=.36+.60*i/16;a,b=cr(L[s],t),cr(U[s],t);m=lerp(a,b,.45);rod(add(a,(0,.05,0)),m,.030,橡,0,4,.062);rod(m,add(b,(0,-.05,0)),.062,橡,0,4,.030)
 M=16 if not far else 5                                                  # 喙上的踏板
 for i in range(M):
  a,b=.37+.55*i/M,.37+.55*(i+(.78 if not far else 1.))/M;p,q=[add(cr(L[s],t),(0,.13,0)) for t in(a,b) for s in(-1,1)][:2],[add(cr(L[s],b),(0,.13,0)) for s in(1,-1)];quad([p[0],p[1],q[0],q[1]],tint(板色,(1,.88)[i%2]),1)
 # 斜桅、绑索、支索
 a,b,c=(14.5,5.26,0),(22.6,8.50,0),(27.2,10.34,0);tube([a,lerp(a,b,.5),b],[.33,.30,.23],0x5a3f2a,0,12);tube([lerp(a,b,.94),c],[.20,.10],0x5a3f2a,0,8);BS=lambda x:5.26+(x-14.5)*.4
 for x,r in((15.6,.36),(18.4,.33),(21.6,.27),(24.4,.19),(26.9,.12)):y=BS(x);rod((x-.06,y-.024,0),(x+.06,y+.024,0),r,油暗,2,9,cap=True)
 for x in(18.55,18.75,18.95) if not far else(18.75,):
  y=BS(x);path([(x+.25,4.35,.19),(x,y-.1,.33),(x,y+.30,.16),(x,y+.30,-.16),(x,y-.1,-.33),(x+.25,4.35,-.19)],.045,hemp,3,4)
 for q,w in((21.9,(19.3,3.45,0)),(20.6,(18.3,2.65,0))):line((q,BS(q)-.12,0),w,.040,hemp,1)      # 支索都收在喙尖后头，前头给船首像空着
 for s in(-1,1):                                                       # 锚架和锚
  a,b=(14.5,5.55,s*1.2),(15.0,5.95,s*2.65);beam([a,b],.13,.13,橡暗,0);rod(b,add(b,(.03,.03,s*.05)),.15,红漆,13,8,cap=True)
  r=(14.95,5.22,s*2.48);cn=(11.75,4.95,s*(abs(side(11.75,4.6,1)[2])+.42));rod(add(b,(-.02,-.1,-s*.1)),r,.028,hemp,3,4);rod(r,cn,.085,铁,2,6,.12,cap=True)
  for e in(-1,1):
   k=[cn,add(cn,(.10,e*.42,0)),add(cn,(.42,e*.80,0)),add(cn,(.78,e*1.02,0))];tube(k,[.12,.10,.08,.05],铁,2,6);h=k[2];tri([add(h,(-.02,e*-.12,s*.20)),add(h,(-.02,e*-.12,-s*.20)),add(k[3],(.03,e*.03,0))],铁,2);tri([add(h,(.10,e*.02,s*.20)),add(h,(.10,e*.02,-s*.20)),add(k[3],(.03,e*.03,0))],tint(铁,.7),2)
  g=lerp(r,cn,.10);rod(add(g,(0,-.75,0)),add(g,(0,.62,0)),.085,橡暗,0,5,.07,cap=True);path([add(r,(.13*cos(i*pi/4),.13*sin(i*pi/4),0)) for i in range(9)] if not far else [r,add(r,(0,.1,0))],.026,铁,2,4)
  x=15.7;path([on(x+.19*cos(i*pi/5),2.75+.19*sin(i*pi/5),s,.08) for i in range(0,11,1 if not far else 2)],.05,橡,0,4);[tri([on(x,2.75,s,.05),on(x+.17*cos(i*pi/4),2.75+.17*sin(i*pi/4),s,.05),on(x+.17*cos((i+1)*pi/4),2.75+.17*sin((i+1)*pi/4),s,.05)],洞,13) for i in range(8)];rod(r,on(x,2.75,s,.06),.045,hemp,3,4)
def spike():                                                        # 没装船首像时，喙尖上一支青铜矛头。单独一件，装了就卸下
 start('Legend figure 0');铜=0xc2924a;a=(21.72,6.04,0);d=norm((1.,.36,0));P=lambda q:add(a,mul(d,q));rod(P(-.18),P(.10),.17,铜,2,8,.13,cap=True);rod(P(.10),P(.18),.16,铜,2,8,cap=True);u=(-d[1],d[0],0)
 L=[(.18,.05,.05),(.42,.20,.07),(.70,.13,.05),(1.18,.004,.004)]
 for (q,h,w),(r,H,Wd) in zip(L,L[1:]):
  A=[add(P(q),e) for e in(mul(u,h),(0,0,w),mul(u,-h),(0,0,-w))];B=[add(P(r),e) for e in(mul(u,H),(0,0,Wd),mul(u,-H),(0,0,-Wd))]
  for k in range(4):quad([A[k-1],A[k],B[k],B[k-1]],tint(铜,(1,1.12,.85,1)[k]),2)
def deck():                                                         # 人站哪儿：艉楼顶、后甲板、中段、艏楼四截，船头斜桅底下不站
 o=[]
 for x in range(-18,19):
  if not -17<=x<=14:o.append((0,0,0));continue
  h,t=(尾板,尾板+.95) if x<-13.75 else(后板,6.95) if x<后 else(前板,6.4) if x>前 else(3.665,4.62);w=BW(x)-.45 if x<-13.75 else abs(side(x,4.2,1)[2])-.50;o.append((round((form.sheer(x)+h)*100),round(w*100),round((form.sheer(x)+t)*100)))
 return o
def build():topside();decks();lids();stern();rails();bow();spike()
