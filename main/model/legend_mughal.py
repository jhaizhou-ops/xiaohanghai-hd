"""莫卧儿大船（1616 起，苏拉特朝觐船“甘吉沙瓦伊”那一路）：柚木大船身，绿地金花的长幅彩带，船尾一整座白石宫殿：四层花瓣拱廊、角楼顶着洋葱顶小亭、正中八角楼上一座大圆顶。
骨架是 8 型（大帆船 pinas）：船身、炮、三桅、帆照旧，往上全换。"""
船=dict(底='pinas',
 去=('Caravel 02','Caravel 03','Caravel Flank • knees','Caravel Flank • stem','Caravel Counter','Armor','Caravel Clad','Ports 2'),
 色={'Caravel 01 •':[(.35,0x241711),(20,0x855131)],'Caravel Shutter':0x2a6b50,'Caravel Cargo':0x8a4a2c,'Caravel Course':dict(底=0xf3ecdb),'Caravel Upper':dict(底=0xf3ecdb)},
 灯=(-19.45,10.86,3.6),
 像座=(19.6,7.55),
)
石,石影,石暗,翠,翠深,柚,柚深,朱,粉=0xf4ecda,0xdccfb6,0xb7a78b,0x1f5e45,0x123f2f,0x855131,0x4a2b1a,0xa63a2a,0xe7b6a0
宫=(-16.4,0.)                                                        # 宫殿平面的中心，用来认哪边朝外
# —— 面：平面上 A 到 B 一堵直墙。p.L 宽、p.H 高；Q(p) 换成按船身单位走的 (a,b,o) ——
def face(A,B,y0,y1,c=宫):
 L=sqrt((B[0]-A[0])**2+(B[1]-A[1])**2);n=((B[1]-A[1])/L,-(B[0]-A[0])/L);m=((A[0]+B[0])/2-c[0],(A[1]+B[1])/2-c[1])
 if n[0]*m[0]+n[1]*m[1]<0:n=(-n[0],-n[1])
 def p(u,v,o=0.):return(A[0]+(B[0]-A[0])*u+n[0]*o,y0+(y1-y0)*v,A[1]+(B[1]-A[1])*u+n[1]*o)
 p.L=L;p.H=y1-y0;return p
def Q(p,L=None,H=None):
 L=L or p.L;H=H or p.H;return lambda a,b,o=0.:p(a/L,b/H,o)
def ribbon(q,P,w,c,o):                                               # 贴在面上的一条细带：P 一串 (a,b)
 for (a,b),(d,e) in zip(P,P[1:]):
  l=sqrt((d-a)**2+(e-b)**2) or 1;x,y=-(e-b)/l*w/2,(d-a)/l*w/2;quad([q(a+x,b+y,o),q(a-x,b-y,o),q(d-x,e-y,o),q(d+x,e+y,o)],c,13)
def rect(q,a,b,c,d,col,o):quad([q(a,c,o),q(b,c,o),q(b,d,o),q(a,d,o)],col,13)
def bloom(q,a,b,r,c,eye,o,n=6):                                      # 一朵镶嵌花
 for k in range(n):
  t=2*pi*k/n+pi/2;d=pi/n*.86;tri([q(a,b,o),q(a+r*.72*cos(t-d),b+r*.72*sin(t-d),o),q(a+r*cos(t),b+r*sin(t),o)],c,13);tri([q(a,b,o),q(a+r*cos(t),b+r*sin(t),o),q(a+r*.72*cos(t+d),b+r*.72*sin(t+d),o)],tint(c,.86),13)
 k=r*.30;quad([q(a-k,b,o+.006),q(a,b-k,o+.006),q(a+k,b,o+.006),q(a,b+k,o+.006)],eye,13)
def leaf(q,a,b,t,l,c,o,w=.30):                                       # 一片叶，t 朝向
 x,y=cos(t),sin(t);quad([q(a,b,o),q(a+l*.5*x-l*w*y,b+l*.5*y+l*w*x,o),q(a+l*x,b+l*y,o),q(a+l*.5*x+l*w*y,b+l*.5*y-l*w*x,o)],c,13)
def arabesque(q,L,H,o,c=None,n=None):                                # 缠枝花带：主茎走波浪，每个弯里卷出一枝，开一朵花
 if far:return
 c=c or 金;n=n or max(2,round(L/(H*1.25)));w=L/n;m=H/2;A=H*.27
 ribbon(q,[(w*i/8,m+A*sin(pi*i/8)) for i in range(n*8+1)],H*.055,c,o)
 for i in range(n):
  s=1 if i%2==0 else -1;x=w*(i+.5);y=m-s*A*.42;r=H*.23
  bloom(q,x,y,r,石 if i%2 else 粉,朱 if i%2 else c,o+.008)
  for t,l in((.9,.26),(2.24,.26)):leaf(q,x+cos(t)*r*1.0,y+s*sin(t)*r*1.0,s*t,H*l,c,o+.004)
  leaf(q,w*i,m,s*-1.2,H*.30,c,o+.004);leaf(q,w*(i+.06),m+s*A*.1,s*1.9,H*.24,c,o+.004)
def foils(k,m):                                                      # 花瓣拱的线：k 瓣，每瓣 m 段，x 从 -1 到 1，y 从 0 到 1
 o=[]
 for i in range(k):
  for j in range(m+(i==k-1)):
   t=pi*(i+j/m)/k;x=-cos(t);y=(1-abs(x)**1.9)*.86+.14*max(0.,1-abs(x)/.30)-.02+.105*sin(pi*j/m)*(1-.35*abs(x));o.append((x,max(0.,y)))
 o[0]=(-1.,0.);o[-1]=(1.,0.);return o
拱大,拱小=foils(7,2),foils(5,2)
def jali(q,a,b,c,d,n,o,col=None,w=.032):                              # 镂空花窗：斜格子
 col=col or 石;L,H=b-a,d-c;s=L/n;k=int(H/s)+1
 for i in range(-k,n):                                               # 两组斜条，裁在框里
  x0,x1,y0,y1=i*s,i*s+H,0.,H
  if x0<0:y0-=x0;x0=0.
  if x1>L:y1-=x1-L;x1=L
  if x1-x0<.05:continue
  ribbon(q,[(a+x0,c+y0),(a+x1,c+y1)],w,col,o);ribbon(q,[(b-x0,c+y0),(b-x1,c+y1)],w,col,o+.004)
def bay(q,a,b,c,d,deep=.30,rich=True,screen=.42,curve=None):
 """一间拱廊：a..b 宽，c..d 高。墙面在 o=0，花瓣拱挖进去 deep，里头是玻璃，下半截镂空花窗。"""
 w=(b-a);k=w*.13;x0,x1=a+k,b-k;m=(a+b)/2;r=(x1-x0)/2;h=min(r*1.15,(d-c)*.46);t=d-.10*(d-c);s=t-h
 if far:rect(q,a,b,c,d,石,0.);quad([q(x0,c,.02),q(x1,c,.02),q(x1,s,.02),q(x0,s,.02)],窗,13);tri([q(x0,s,.02),q(x1,s,.02),q(m,t,.02)],窗,13);return
 C=[(m+r*x,s+h*y) for x,y in (curve or (拱大 if w>.9 else 拱小))]
 rect(q,a,x0,c,d,石,0.);rect(q,x1,b,c,d,石,0.)
 for (x,y),(X,Y) in zip(C,C[1:]):quad([q(x,y),q(X,Y),q(X,d),q(x,d)],石,13)
 E=[(x0,c)]+C+[(x1,c)]
 for (x,y),(X,Y) in zip(E,E[1:]+E[:1]):quad([q(x,y),q(X,Y),q(X,Y,-deep),q(x,y,-deep)],石影,13)
 rect(q,x0,x1,c,t,窗,-deep)
 ribbon(q,E,.045,金,.012)
 z=c+(s-c)*screen
 if screen:jali(q,x0,x1,c,z,4 if w>.9 else 3,-deep+.05);ribbon(q,[(x0,z),(x1,z)],.05,石,-deep+.062)
 ribbon(q,[(m,z),(m,t)],.035,石,-deep+.05);ribbon(q,[(x0,s),(x1,s)],.035,石,-deep+.056)
 if rich:                                                            # 拱肩两角的镶花
  for e in(-1,1):x=m+e*r*.80;bloom(q,x,d-(d-s)*.26,min(.115,w*.11),翠,金,.012);leaf(q,x-e*r*.10,d-(d-s)*.20,pi/2+e*1.35,w*.16,金,.012,.22)
def pillar(q,a,c,d,r=.062,o=.05,k=5):                                    # 廊柱：金础金头，白身
 if far:return
 h=d-c;rod(q(a,c,o),q(a,c+.09*h,o),r*1.5,金,13,k,r*1.1);rod(q(a,c+.09*h,o),q(a,d-.12*h,o),r,石,13,k);rod(q(a,d-.13*h,o),q(a,d,o),r*.95,金,13,k,r*1.75)
def eave(p,n,out=.44,drop=.17,ends=(0.,0.),legs=True):                # 披檐：斜出去的石板，底下一排托
 L=p.L;A,B=-ends[0]/L,1+ends[1]/L;t=lambda u,o,y:add(p(u,1,o),(0,y,0))
 k=1 if far else max(1,int(L/1.6))
 for i in range(k):
  a,b=A+(B-A)*i/k,A+(B-A)*(i+1)/k;a0,b0=max(0.,a),min(1.,b)
  quad([t(a0,0,.05),t(b0,0,.05),t(b,out,.05-drop),t(a,out,.05-drop)],石,13);quad([t(a0,0,-.03),t(b0,0,-.03),t(b,out,-.02-drop),t(a,out,-.02-drop)],石暗,13);quad([t(a,out,-.03-drop),t(b,out,-.03-drop),t(b,out,.05-drop),t(a,out,.05-drop)],金,13)
 if legs and not far:
  for i in range(n+1):u=i/n;rod(t(u,.0,-.40),t(u,out*.74,-.06-drop*.8),.038,石影,13,4,.05)
def merlons(p,n,h=.50):                                              # 女墙：一排莲瓣垛子，立在面的上沿
 q=Q(p);w=p.L/n;y=p.H
 if far:rect(q,0,p.L,y,y+h*.7,石影,0.);return
 for i in range(n):
  x=w*(i+.5);r=w*.44;P=[(x-r,y),(x+r,y),(x+r,y+h*.52),(x,y+h),(x-r,y+h*.52)]
  for o in(.05,-.05):quad([q(*P[0],o),q(*P[1],o),q(*P[2],o),q(*P[4],o)],石,13);tri([q(*P[4],o),q(*P[2],o),q(*P[3],o)],石,13)
  for a,b in zip(P[1:],P[2:]+P[:1]):quad([q(*a,.05),q(*b,.05),q(*b,-.05),q(*a,-.05)],石影,13)
  leaf(q,x,y+h*.14,pi/2,h*.62,翠,.062,.26)
def frieze(p,v0,v1,o=.02):                                            # 楣带：绿地缠枝，上下金线
 q=Q(p);a,b=v0*p.H,v1*p.H;rect(q,0,p.L,a,b,翠,o)
 if far:return
 H=b-a;n=max(1,round(p.L/(H*2.1)));w=p.L/n
 for i in range(n):                                                  # 窄楣带：一朵四瓣花隔一对叶
  x=w*(i+.5);y=(a+b)/2;c=石 if i%2 else 粉
  for k in range(4):leaf(q,x,y,pi/4+pi/2*k,H*.46,c,o+.012,.26)
  rect(q,x-H*.09,x+H*.09,y-H*.09,y+H*.09,朱,o+.018)
  for e in(-1,1):leaf(q,x+e*w*.24,y,0. if e>0 else pi,w*.24,金,o+.012,.26)
 for y in(a,b):ribbon(q,[(0,y),(p.L,y)],.045,金,o+.030)
def dado(p,n,v0,v1,o=.02):                                            # 裙板：一格一枝花（泰姬陵墙脚那种）
 q=Q(p);a,b=v0*p.H,v1*p.H;w=p.L/n;rect(q,0,p.L,a,b,石影,0.)
 if far:return
 for i in range(n):
  x,X=w*(i+.10),w*(i+.90);rect(q,x,X,a+.05,b-.04,翠 if i%2==0 else 石,o);m=(x+X)/2;h=b-a-.09;g=金 if i%2==0 else 翠;y=a+.07;ribbon(q,[(m,y),(m,y+h*.55)],.022,g,o+.012)
  for e in(-1,1):leaf(q,m,y+h*.08,pi/2+e*.95,h*.55,g,o+.012,.20);leaf(q,m,y+h*.30,pi/2+e*1.15,h*.42,g,o+.014,.20)
  bloom(q,m,y+h*.66,h*.24,粉 if i%2==0 else 朱,金,o+.016,5)
def storey(p,n,kind=0):                                              # 一层：裙板、拱廊、楣带
 q=Q(p);H=p.H;w=p.L/n;c,d=(.20 if kind!=1 else .0)*H,.86*H
 if kind!=1:dado(p,n,0.,.20)
 for i in range(n):bay(q,w*i,w*(i+1),c,d,screen=(.40,.0,1.)[kind])
 for i in range(n+1):pillar(q,w*i,c,d)
 frieze(p,.86,1.)
def octagon(c,r,y0,y1):                                              # 八角楼的八面，朝外
 P=[(c[0]+r*cos(pi/8+pi*k/4),c[1]+r*sin(pi/8+pi*k/4)) for k in range(8)];return [face(P[k-1],P[k],y0,y1,c) for k in range(8)]
def ring(c,r0,y0,r1,y1,col,n=8,ph=pi/8):
 for k in range(n):
  a,b=ph+2*pi*k/n,ph+2*pi*(k+1)/n;quad([(c[0]+r0*cos(a),y0,c[1]+r0*sin(a)),(c[0]+r0*cos(b),y0,c[1]+r0*sin(b)),(c[0]+r1*cos(b),y1,c[1]+r1*sin(b)),(c[0]+r1*cos(a),y1,c[1]+r1*sin(a))],col,13)
def octeave(c,r,y,out=.36,drop=.14):
 ring(c,r,y+.04,r+out,y+.04-drop,石);ring(c,r,y-.04,r+out,y-.03-drop,石暗);ring(c,r+out,y-.035-drop,r+out,y+.04-drop,金)
轮=[(1.,0),(1.10,.10),(1.17,.21),(1.18,.31),(1.12,.42),(1.0,.52),(.84,.61),(.64,.70),(.44,.78),(.26,.86),(.13,.93),(.055,1.)]
def bulb(c,r,h,n=20,fin=1.):                                         # 洋葱顶：颈上一圈莲瓣，顶上倒扣莲座，金刹
 n=n if not far else 7;T=轮 if not far else 轮[::3]+[轮[-1]];P=lambda i,k:(c[0]+r*T[i][0]*cos(2*pi*k/n),c[1]+h*T[i][1],c[2]+r*T[i][0]*sin(2*pi*k/n))
 for i in range(len(T)-1):
  for k in range(n):quad([P(i,k),P(i,k+1),P(i+1,k+1),P(i+1,k)],石,13)
 if not far:
  for k in range(n//2):                                               # 颈上莲瓣、顶上莲座
   a=4*pi*k/n;g=2*pi/n;f=lambda t,q,y:(c[0]+r*q*cos(t),c[1]+h*y,c[2]+r*q*sin(t));tri([f(a-g*.9,1.03,.005),f(a+g*.9,1.03,.005),f(a,1.20,.21)],翠 if k%2 else 金,13)
   quad([f(a-g,.30,.86),f(a+g,.30,.86),f(a+g*.0,.70,.715),f(a-g*.0,.70,.715)],金,13);tri([f(a-g,.30,.862),f(a+g,.30,.862),f(a,.03,1.01)],金,13)
 path([(c[0]+r*1.03*cos(2*pi*k/n),c[1]+.0,c[2]+r*1.03*sin(2*pi*k/n)) for k in range(n+1)],.055*max(.8,r),金,13,4)
 t=c[1]+h*.99;k=fin*(.45+.5*r);rod((c[0],t-.05,c[2]),(c[0],t+k,c[2]),.05*fin,金,13,5,.012);ball((c[0],t+k*.22,c[2]),.13*k+.03,金,7);ball((c[0],t+k*.50,c[2]),.09*k+.02,金,6)
def kiosk(c,r,h,rd,hd,n=8,fin=1.,floor=True,m=20):                        # 小亭：n 根柱、花瓣拱、披檐、鼓座、洋葱顶
 y=c[1];Z=(c[0],c[2]);P=[(c[0]+r*cos(pi/8+2*pi*k/n),c[2]+r*sin(pi/8+2*pi*k/n)) for k in range(n)]
 for k in range(n):
  A=P[k];p=face(P[k-1],P[k],y,y+h,Z);q=Q(p);L=p.L;t=.20*h
  rod((A[0],y,A[1]),(A[0],y+t*.6,A[1]),.085*r+.03,金,13,6 if not far else 3);rod((A[0],y+t*.5,A[1]),(A[0],y+h,A[1]),.055*r+.022,石,13,6 if not far else 3)
  if far:rect(q,0,L,h*.80,h,石,0.);continue
  C=[(L/2+L*.42*x,h*.52+h*.30*v) for x,v in 拱小];C=[(0,C[0][1])]+C+[(L,C[0][1])]
  for o in(.0,-.05):
   for (a,b),(d,e) in zip(C,C[1:]):quad([q(a,b,o),q(d,e,o),q(d,h,o),q(a,h,o)],石,13)
  for (a,b),(d,e) in zip(C,C[1:]):quad([q(a,b,0),q(d,e,0),q(d,e,-.05),q(a,b,-.05)],石影,13)
  ribbon(q,C[1:-1],.035,金,.012);rect(q,.05,L-.05,.02,h*.20,石影,-.02);jali(q,.06,L-.06,.03,h*.20,3,.0,金,.022)
 octeave(Z,r*1.02,y+h+.06,.34*r+.10,.12) if n==8 else [ring(Z,r*1.02,y+h+.10,r*1.4+.08,y+h-.02,石,n),ring(Z,r*1.02,y+h+.02,r*1.4+.08,y+h-.05,石暗,n)]
 ring(Z,r*.98,y+h,r*.98,y+h+.09,石,n);ring(Z,rd*1.08,y+h+.05,rd*1.0,y+h+.24,翠,16 if not far else 8);bulb((c[0],y+h+.24,c[2]),rd,hd,m,fin)
 for k in range(n):tri([(c[0],y+h-.01,c[2]),(P[k-1][0],y+h-.01,P[k-1][1]),(P[k][0],y+h-.01,P[k][1])],石影,13)
 if floor:[tri([(c[0],y+.02,c[2]),(P[k-1][0],y+.02,P[k-1][1]),(P[k][0],y+.02,P[k][1])],石影,13) for k in range(n)]
层=[3.30,5.0,6.8,8.60,10.0]
前,中,后,宽前,宽后=-13.6,-15.55,-19.4,3.86,3.60
半宽=lambda x:宽前+(宽后-宽前)*(x-前)/(后-前)
角,角径,亭,鼓=(-19.45,3.60),.72,(-20.42,0.),(-21.25,1.22,2.12)                     # 角楼、正中敞亭；鼓：正中鼓出去的那一块，最外头的 x、外沿半宽、根上半宽
def course(p,h=.10,o=.10):                                           # 不出檐的那几层只走一道线脚
 q=Q(p);H=p.H;quad([q(0,H-h/2,o),q(p.L,H-h/2,o),q(p.L,H+h/2,o),q(0,H+h/2,o)],金,13);quad([q(0,H+h/2),q(p.L,H+h/2),q(p.L,H+h/2,o),q(0,H+h/2,o)],石,13);quad([q(0,H-h/2),q(p.L,H-h/2),q(p.L,H-h/2,o),q(0,H-h/2,o)],石暗,13)
def pishtaq(p):                                                      # 正中两层高的大拱门：绿地金花的方框里一道深深的花瓣拱，里头整面花窗
 q=Q(p);L,H=p.L,p.H;f=.24;d=.42
 if far:rect(q,0,L,0,H,石,0.);rect(q,f*1.6,L-f*1.6,.1,H*.62,窗,.02);tri([q(f*1.6,H*.62,.02),q(L-f*1.6,H*.62,.02),q(L/2,H*.86,.02)],窗,13);return
 for g,(a,b,c,e) in enumerate(((0,f,0,H),(L-f,L,0,H),(f,L-f,H-f*1.35,H))):
  rect(q,a,b,c,e,翠,.03)
  if g<2:arabesque(lambda x,y,z=0.,a=a,b=b:q(a+y*(b-a)/f,x,z),H,f,.042,n=9)
  else:arabesque(lambda x,y,z=0.,a=a,c=c:q(a+x,c+y,z),b-a,e-c,.042,n=5)
 for P in([(0,0),(0,H),(L,H),(L,0)],[(f,0),(f,H-f*1.35),(L-f,H-f*1.35),(L-f,0)]):ribbon(q,P,.05,金,.06)
 a,b,top=f,L-f,H-f*1.35;k=.14;x0,x1=a+k,b-k;m=L/2;r=(x1-x0)/2;h=r*1.25;s=top-.16-h;C=[(m+r*x,s+h*y) for x,y in foils(9,3)]
 rect(q,a,x0,0,top,石,0.);rect(q,x1,b,0,top,石,0.)
 for (x,y),(X,Y) in zip(C,C[1:]):quad([q(x,y),q(X,Y),q(X,top),q(x,top)],石,13)
 E=[(x0,0)]+C+[(x1,0)]
 for (x,y),(X,Y) in zip(E,E[1:]+E[:1]):quad([q(x,y),q(X,Y),q(X,Y,-d),q(x,y,-d)],石影,13)
 rect(q,x0,x1,0,top-.1,窗,-d);ribbon(q,E,.075,金,.014)
 for e in(-1,1):
  x=m+e*r*.72;y=top-.27;bloom(q,x,y,.20,朱,金,.016,8)
  for t,l in((0,.30),(pi*.72,.26),(-pi/2,.34)):leaf(q,x-e*.16*cos(t),y+.16*sin(t),pi-t if e>0 else t,l,翠,.012,.24)
 for z,w in((.0,.05),(s*.45,.08),(s,.10)):ribbon(q,[(x0,z+.03),(x1,z+.03)],w,石,-d+.07)
 jali(q,x0,x1,.05,s*.45,5,-d+.05,None,.036);jali(q,x0,x1,s*.45,s,5,-d+.05,None,.030)
 for x in(m-r*.36,m+r*.36):ribbon(q,[(x,0),(x,s+h*.86)],.055,石,-d+.075)
def palace():
 start('Legend palace walls')
 F=[((后,-鼓[2]),(鼓[0],-鼓[1])),((鼓[0],-鼓[1]),(鼓[0],鼓[1])),((鼓[0],鼓[1]),(后,鼓[2]))]
 for j in range(4):
  y0,y1=层[j],层[j+1];f=前 if j<3 else 中;n=5 if j<3 else 4;kind=(2,0,1,0)[j];大=j in(1,3)
  for s in(-1,1):
   p=face((f,s*半宽(f)),(后+.45,s*半宽(后+.45)),y0,y1);storey(p,n,kind);eave(p,n,out=.40,ends=(.32,0)) if 大 else course(p)
   b=face((后,s*(角[1]-.66)),(后,s*鼓[2]),y0,y1);storey(b,1,kind);eave(b,1,out=.36) if 大 else course(b)
  if j>=2:                                                           # 朝甲板的正面
   p=face((f,-半宽(f)),(f,半宽(f)),y0,y1);storey(p,7,kind);eave(p,7,out=.40,ends=(.32,.32)) if 大 else course(p)
  if j<3:                                                            # 正中鼓出去的三面：当中一座两层高的大拱门
   for g,(a,b) in enumerate(F):
    p=face(a,b,y0,y1)
    if g==1 and j:
     if j==1:p=face(a,b,层[1],层[3]);pishtaq(p);course(p)
     continue
    storey(p,2 if g==1 else 1,kind)
    if 大:eave(p,1,out=.34,ends=(.0,.0))
    else:course(p)
 里=-17.9;q=face((里,-鼓[2]),(里,鼓[2]),层[3],层[4]);storey(q,3,0)       # 大圆顶亭子后头凹进去一间敞厅
 for s in(-1,1):quad([(后,层[3],s*鼓[2]),(里,层[3],s*鼓[2]),(里,层[4],s*鼓[2]),(后,层[4],s*鼓[2])],石影,13)
 quad([(后-.01,层[3]+.02,-鼓[2]),(里,层[3]+.02,-鼓[2]),(里,层[3]+.02,鼓[2]),(后-.01,层[3]+.02,鼓[2])],石影,13)
 for a,b in F:tri([(后,层[3]+.02,0),(a[0],层[3]+.02,a[1]),(b[0],层[3]+.02,b[1])],石影,13);merlons(face(a,b,层[3]-1,层[3]),3 if a[0]!=b[0] else 6,.36)
 for s in(-1,1):                                                      # 前角的细柱，顶上一颗小顶子
  for x,y0,y1 in((前,层[0]-.3,层[3]),(中,层[3],层[4])):
   z=s*半宽(x);rod((x,y0,z),(x,y1+.42,z),.13,石,13,8,cap=True)
   if not far:[rod((x,y,z),(x,y+.10,z),.17,金,13,8,cap=True) for y in(y0+.2,(y0+y1)/2,y1+.02)]
   ball((x,y1+.50,z),.15,石,8,1.15);rod((x,y1+.6,z),(x,y1+.82,z),.03,金,13,4,.008)
  if not far:                                                         # 鼓出去那块的四条棱
   for x,z in((鼓[0],s*鼓[1]),(后,s*鼓[2])):
    rod((x,层[0]-.1,z),(x,层[3]+.55,z),.10,石,13,8,cap=True);ball((x,层[3]+.62,z),.12,金,7);[rod((x,y,z),(x,y+.09,z),.14,金,13,8) for y in(层[0]+.1,层[1],层[2],层[3])]
 for a,b,y in((前,中,层[3]),(中,后,层[4])):quad([(a,y+.01,-半宽(a)),(b,y+.01,-半宽(b)),(b,y+.01,半宽(b)),(a,y+.01,半宽(a))],石影,13)       # 屋面
 if not far:                                                          # 屋面拼花：绿白斜方格，当中一道水渠
  for i in range(5):
   for k in range(-4,5):
    if k==0:continue
    x,z=-16.15-.62*i,k*.70;c=翠 if (i+k)%2 else 石;quad([(x+.29,层[4]+.035,z),(x,层[4]+.035,z+.32),(x-.29,层[4]+.035,z),(x,层[4]+.035,z-.32)],c,13)
  quad([(中-.35,层[4]+.035,-.20),(-18.75,层[4]+.035,-.20),(-18.75,层[4]+.035,.20),(中-.35,层[4]+.035,.20)],窗,13)
 for s in(-1,1):
  merlons(face((前-.2,s*半宽(前)),(中,s*半宽(中)),层[3]-1,层[3]),4,.42);merlons(face((中-.2,s*半宽(中)),(后+.5,s*半宽(后+.5)),层[4]-1,层[4]),7,.50)
  merlons(face((后,s*(角[1]-.7)),(后,s*1.25),层[4]-1,层[4]),3,.50)
 merlons(face((前,-半宽(前)+.2),(前,半宽(前)-.2),层[3]-1,层[3]),14,.42);merlons(face((中,-半宽(中)+.2),(中,半宽(中)-.2),层[4]-1,层[4]),13,.50)
 start('Legend palace towers')
 for s in(-1,1):                                                      # 两座角楼
  c=(角[0],s*角[1])
  for j in range(4):
   for p in octagon(c,角径,层[j],层[j+1]):
    m=p(.5,.5)
    q=Q(p);H=p.H;L=p.L
    if (m[0]-c[0])>.4 or (m[2]-c[1])*s<-.6:rect(q,0,L,0,H,石影,0.);continue      # 贴着宫墙的几面只补平
    rect(q,0,L,0,.20*H,翠 if j%2 else 石影,0.);rect(q,0,L,.86*H,H,翠,.02)
    if not far:
     bloom(q,L/2,.10*H,.11,金 if j%2 else 朱,石 if j%2 else 金,.012,5);bloom(q,L/2,.93*H,.085,石,朱,.032,5)
     for e in(-1,1):leaf(q,L/2+e*.10,.93*H,0 if e>0 else pi,.15,金,.032,.24)
     ribbon(q,[(0,.86*H),(L,.86*H)],.04,金,.05);[ribbon(q,[(a,0),(a,H)],.04,金,.056) for a in(.02,L-.02)]
    bay(q,0,L,.20*H,.86*H,deep=.14,rich=False,screen=(1.,.5,.45,.5)[j])
    if j%2==0:course(p)
   if j%2:octeave(c,角径,层[j+1],.32,.13)
  kiosk((c[0],层[4]+.04,c[1]),.70,1.22,.66,1.42,fin=1.)
  R=[(角径,层[0]),(角径*1.16,层[0]-.16),(角径*1.02,层[0]-.42),(角径*.66,层[0]-.80),(角径*.30,层[0]-1.12),(.07,层[0]-1.32)]      # 楼脚：倒莲花收成一颗垂珠
  for k,((a,y),(b,z)) in enumerate(zip(R,R[1:])):ring(c,a,y,b,z,(石,金,翠,石,金)[k])
  ball((c[0],R[-1][1]-.08,c[1]),.12,金,7)
 start('Legend palace domes')                                          # 正中敞亭：尾炮从柱子间打出去，上头大圆顶
 kiosk((亭[0],层[3]+.04,0),1.20,2.05,1.13,2.60,fin=1.3,m=28)
 for s in(-1,1):kiosk((前-.66,层[3]+.03,s*3.15),.42,.72,.37,.60,n=6,fin=.62,m=14)
def 托(P):Q=curve(P,3);m=len(Q)-1;tube(Q,[.19-.08*i/m for i in range(m+1)],石,13,7)      # 象鼻托：从船身长出来，越往外越细，梢上托一粒金
def under():                                                         # 宫殿底下：绿地金花的板子斜收到船身，一排象鼻托
 start('Legend palace corbels');y=层[0];n=5
 B=lambda s,t:side(-17.3+3.5*t,1.45+.30*t,s,-.05);T=lambda s,t:(后+(前-后)*t,y,s*半宽(后+(前-后)*t))
 for s in(-1,1):
  for i in range(n):
   a,b=i/n,(i+1)/n;P=[T(s,a),T(s,b),B(s,b),B(s,a)];quad(P,柚,1);c=mul(add(add(P[0],P[1]),add(P[2],P[3])),.25);I=[add(add(c,mul(sub(v,c),.74)),(0,-.03,s*.03)) for v in P];quad(I,翠,13)
  quad([(前,y,s*半宽(前)),(前,层[2],s*半宽(前)),(前,层[2],s*2.6),(前,y,s*2.6)],石影,13)
 a,b=B(1,0),B(-1,0);外=[(后,y,-宽后),(后,y,-鼓[2]),(鼓[0],y,-鼓[1]),(鼓[0],y,鼓[1]),(后,y,鼓[2]),(后,y,宽后)];内=[lerp(b,a,k) for k in(0,.2,.36,.64,.8,1)]
 for k in range(5):
  P=[外[k],外[k+1],内[k+1],内[k]];quad(P,柚,1);c=mul(add(add(P[0],P[1]),add(P[2],P[3])),.25);quad([add(add(c,mul(sub(v,c),.78)),(-.02,-.035,0)) for v in P],翠,13)
 for s in(-1,1):                                                      # 象鼻托
  for i in range(1 if not far else 0,6 if not far else 2):
   t=i/5 if not far else .2+.6*i;P,R=T(s,t),lerp(B(s,t),T(s,t),.42);m=lerp(R,P,.55);托([add(R,(0,-.1,0)),add(m,(0,-.26,s*.12)),add(P,(0,-.12,s*.10)),add(P,(0,-.10,s*.32)),add(P,(0,-.28,s*.38))]);ball(add(P,(0,-.28,s*.38)),.13,金,6)
 for k in range(1,5):
  P,R=外[k],lerp(内[k],外[k],.62);托([add(R,(.1,-.1,0)),add(lerp(R,P,.55),(-.06,-.26,0)),add(P,(-.08,-.14,0)),add(P,(-.30,-.11,0)),add(P,(-.38,-.28,0))]);ball(add(P,(-.38,-.28,0)),.14,金,6)
def band(x0,x1,h0,h1):                                                # 船舷上一幅绿地金花，白边金线
 for p in hullface(x0,x1,h0,h1):
  L=x1-x0;H=h1-h0;q=Q(p,L,H);surf(p,round(L/.5),1,翠,13,.06);arabesque(q,L,H,.085)
  for v,s in((0,1),(1,-1)):
   if not far:ribbon(q,[(L*i/48,v*H+s*.055) for i in range(49)],.10,石,.10)
   edge(p,v,.055,金,.08,n=max(6,round(L/1.3)),k=4)
def topside():
 start('Legend topsides')
 for h,r,c in((2.38,.075,金),(.66,.06,石),(1.02,.05,金)):bead(-16.9,17.8,h,r,c,.06,step=.8)
 strip(-16.9,17.8,-.25,.64,翠深,.055,.55)                               # 水线上下一道绿
 band(-13.5,15.7,3.76,4.78)
 for p in hullface(-13.6,15.4,1.30,2.12):gunrow(p,22,.5,.23,金,o=.02,l=.46,g=.095)
 for p in hullface(-9.5,10.4,4.78,5.10):                              # 腰舷：矮墙里外两层，上头白石花栏
  planked(p,18,1,柚,o=.02);surf(p,10,1,柚深,1,-.10);balustrade(p,20)
 for x0,x1,h1,n in((-13.55,-9.4,6.35,5),(10.4,17.2,5.95,8)):          # 后甲板、艏楼：再起一层，白石花瓣龛
  for p in hullface(x0,x1,4.78,h1):
   p.L=x1-x0;p.H=h1-4.78;q=Q(p);surf(p,n,1,翠深,13,-.10);w=p.L/n
   for i in range(n if x1<0 else 6):bay(lambda a,b,o=0.:q(a,b,o+.13),w*i,w*(i+1),0.,p.H*.86,deep=.10,screen=.45,rich=False)
   for i in range(n+1 if x1<0 else 7):pillar(q,w*i,0.,p.H*.86,.05,.17,4)      # 艏楼最前两格让给船头翼板，不然花藤和窗子叠在一起
   frieze(p,.86,1.,.15);quad([q(0,p.H),q(p.L,p.H),q(p.L,p.H,.15),q(0,p.H,.15)],石,13);edge(p,1.,.075,金,.13,n=n);balustrade(p,n+1)
 for x,lo,hi,g in((-9.4,4.42,6.30,1),(10.45,4.42,5.80,-1)):           # 两道横墙：后甲板前沿、艏楼后沿
  w=side(x,5,1,-.10)[2];p=face((x,-w),(x,w),lo,hi,(x-g,0));q=Q(p);n=7;k=p.L/n
  for i in range(n):bay(q,k*i,k*(i+1),0.,p.H*.86,deep=.12,screen=0 if i==3 else .5,rich=False)
  for i in range(n+1):pillar(q,k*i,0.,p.H*.86,.05,.04)
  frieze(p,.86,1.);rod((x+.02*g,hi+.02,-w),(x+.02*g,hi+.02,w),.085,金,13,5)
def balustrade(p,n,h=.62,v=1.):                                       # 白石花栏：望柱、斜格子、金扶手
 up=lambda u,y,o=0.:add(p(u,v,o),(0,y,0));U=[i/n for i in range(n+1)]
 path([up(u,h) for u in U],.062,金,13,4)
 for i,u in enumerate(U):
  if far and i%2:continue
  rod(up(u,-.05),up(u,h+.10),.075,石,13,4 if far else 6)
  if not far:rod(up(u,h+.10),up(u,h+.24),.085,金,13,6,.015)
 for a,b in zip(U,U[1:]):
  if far:quad([up(a,.10),up(b,.10),up(b,h*.72),up(a,h*.72)],石影,13);continue
  w=(b-a);c=a+w*.08;d=b-w*.08;m=3
  for i in range(m):
   x,X=c+(d-c)*i/m,c+(d-c)*(i+1)/m;L=sqrt(sum((s-t)**2 for s,t in zip(up(x,0),up(X,0))));f=lambda a_,b_,o=0.,x=x,X=X,L=L:up(x+(X-x)*a_/L,b_,o)
   ribbon(f,[(0,.06),(L,h-.10)],.055,石,.0);ribbon(f,[(L,.06),(0,h-.10)],.055,石,.006)
  quad([up(a,.0,.01),up(b,.0,.01),up(b,.09,.01),up(a,.09,.01)],石,13);quad([up(a,h-.14,.01),up(b,h-.14,.01),up(b,h-.05,.01),up(a,h-.05,.01)],石,13)
def canopy():                                                        # 腰部两顶条纹凉棚
 start('Legend awnings')
 for a,b in((2.7,8.3),(-7.2,-3.6)):awning(a,b,6.72,3.35,(石,翠),.42,round((b-a)/.42)//2*2+1,True,柚深,2.25,金)
def prow():                                                          # 船头：艏柱往前挑，两颊绿地金花的翼板收到柱头，柱头留给船首像
 start('Legend prow')
 K=[(15.9,.55,0),(16.75,2.15,0),(17.55,4.2,0),(18.3,5.95,0),(18.95,6.95,0),(19.65,7.6,0)];beam(K,[.13,.16,.20,.23,.25,.27],[.16,.26,.34,.40,.36,.30],0x6a3e24,0,柚)
 for s in(-1,1):
  lo=[on(15.4,3.76,s,.09),on(16.8,3.95,s,.13),(18.35,5.45,s*.40),(19.45,7.02,s*.28)];hi=[on(15.4,5.60,s,.10),on(16.9,5.9,s,.22),(18.55,7.42,s*.62),(19.55,7.86,s*.33)]
  def f(L):
   P=[L[0]]+L+[L[-1]]
   def g(u):
    t=min(2.9999,u*3);i=int(t)+1;t-=int(t);a,b,d,e=P[i-1:i+3];return tuple(.5*(2*b[q]+(d[q]-a[q])*t+(2*a[q]-5*b[q]+4*d[q]-e[q])*t*t+(3*b[q]-a[q]-3*d[q]+e[q])*t**3) for q in range(3))
   return g
  A,C=f(lo),f(hi);p=lambda u,v,o=0.:add(lerp(A(u),C(u),v),(0,0,s*(o+.10*sin(pi*u)*sin(pi*v))));surf(p,8,2,翠,13);q=Q(p,5.2,1.5);arabesque(q,5.2,1.5,.035,n=4)
  arc([add(v,(0,0,s*.02)) for v in lo],.09,金,8,6);arc([add(v,(0,0,s*.02)) for v in hi],.10,金,8,6)
def build():palace();under();topside();canopy();prow()
def deck():                                                          # 宫殿里不站人；别处照底船，舷顶高了
 o=[(0,0,0)]*5
 for y,w,t in((681,331,860),(653,331,790),(644,356,780),(638,369,775),(631,369,770),(437,381,575),(432,406,572),(427,419,570),(423,419,567),(420,419,565),(418,431,565),(416,431,565),(414,406,565),(413,431,565),(413,431,565),(413,431,565),(414,419,566),(416,419,567),(418,419,569),(421,406,572),(424,394,575),(429,381,580),(433,369,585),(439,256,690),(445,256,700),(586,256,710),(593,256,715),(600,206,722),(609,169,730),(617,94,740),(0,0,0),(0,0,0)):o.append((y,w,t))
 return o
