"""三艘终极船共用的雕件和线脚：legend.py 先执行它，再执行各船的脚本。工具函数（quad、box、rod、side、start……）来自 caravel.py。"""
if far:                                                              # 远看：细杆一律三棱，不封头；短而粗的（宝石、钉头）照旧封
 _rod=rod
 def rod(a,b,r,c,m=0,n=6,R=None,j=0,uv=None,cap=False):
  w=max(r,r if R is None else R);l=sqrt(sum((p-q)**2 for p,q in zip(a,b)));_rod(a,b,r,c,m,3 if w<.13 else min(n,4),R,j,uv,cap and l<2.5*w)
金,深,红,黑,乌,窗,铁=0xf0bc58,0xb07a30,0x8f1b17,0x1a1715,0x2b2623,0x214753,0x3c4246
def on(x,h,s,d):return side(x,h,s,d)                                # 船舷外 d 处的一点
def strip(a,b,lo,hi,c,d,step=1.):
 n=max(1,round((b-a)/(step*(2 if far else 1))))
 for s in(-1,1):
  for i in range(n):
   p,q=a+(b-a)*i/n,a+(b-a)*(i+1)/n
   quad([on(p,lo,s,d),on(q,lo,s,d),on(q,hi,s,d),on(p,hi,s,d)],c,13)
def bead(a,b,h,r,c,d,m=13,step=1.,n=5):
 k=max(1,round((b-a)/(step*(2 if far else 1))))
 for s in(-1,1):path([on(a+(b-a)*i/k,h,s,d) for i in range(k+1)],r,c,m,n)
def plate(x,h,w,t,s,c,d,m=13):
 quad([on(x-w,h-t,s,d),on(x+w,h-t,s,d),on(x+w,h+t,s,d),on(x-w,h+t,s,d)],c,m)
def ball(p,r,c,n=8,squash=1.):
 k=n//2 if not far else 3;n=n if not far else 5;R=[[add(p,(r*sin(pi*i/k)*cos(2*pi*j/n),r*squash*cos(pi*i/k),r*sin(pi*i/k)*sin(2*pi*j/n))) for j in range(n)] for i in range(k+1)]
 for a,b in zip(R,R[1:]):
  for j in range(n):quad([a[j-1],a[j],b[j],b[j-1]],c,13)
def arc(pts,r,c,n=10,k=6):                                          # 顺滑曲线：三次样条过各点
 n=n//2 if far else n;P=[pts[0]]+list(pts)+[pts[-1]];o=[]
 for i in range(1,len(P)-2):
  a,b,d,e=P[i-1:i+3]
  for j in range(n):
   t=j/n;o.append(tuple(.5*(2*b[q]+(d[q]-a[q])*t+(2*a[q]-5*b[q]+4*d[q]-e[q])*t*t+(3*b[q]-a[q]-3*d[q]+e[q])*t**3) for q in range(3)))
 o.append(tuple(pts[-1]));path(o,r,c,13,k)
def boss(p,n,r):                                                     # 狮头钉：一圈鬃、脸、口鼻、耳
 up=(0,1,0);u=norm(cross(up,n));v=cross(n,u);at=lambda a,q,d:add(add(p,mul(n,d)),add(mul(u,q*cos(a)),mul(v,q*sin(a))))
 K=5 if far else 14
 for i in range(K):
  a,b=2*pi*i/K,2*pi*(i+1)/K;w=r*(1. if i%2 else .80)
  tri([at((a+b)/2,w,.02),at(a,r*.55,.13),at(b,r*.55,.13)],金 if i%2 else 深,13);tri([at(a,r*.55,.13),at(b,r*.55,.13),at(0,0,.16)],深,13)
 c=add(p,mul(n,.10));rod(c,add(c,mul(n,.16)),r*.55,金,13,10,r*.36,cap=True)
 if far:return
 m=add(c,add(mul(n,.13),mul(v,-r*.16)));rod(m,add(m,mul(n,.12)),r*.24,金,13,8,r*.17,cap=True);e=add(m,mul(n,.125));rod(e,add(e,mul(n,.012)),r*.10,黑,13,6,cap=True)
 for s in(-1,1):
  q=add(c,add(mul(u,s*r*.44),mul(v,r*.42)));rod(q,add(q,mul(n,.08)),r*.15,金,13,6,r*.07,cap=True)
  q=add(add(c,mul(n,.165)),add(mul(u,s*r*.17),mul(v,r*.12)));rod(q,add(q,mul(n,.012)),r*.06,黑,13,5,cap=True)
def scroll(x,h,s,w,flip=1,r=.032,d=.19):                             # 一对卷草
 for k in(-1,1):
  o=[on(x+k*w*(1-.92*(t/12)**.8*(1 if t<9 else .9))*cos(.35*t)*(1 if t<4 else 1),h+flip*.20*sin(.62*t)*(1-t/16),s,d) for t in range(0,13,1)]
  path(o,r,金,13,3)
def urn(p,k):
 for a,b,r,q in((0,.10,.13,.13),(.10,.20,.07,.07),(.20,.44,.10,.17),(.44,.52,.17,.09),(.52,.66,.05,.03)):rod(add(p,(0,a*k,0)),add(p,(0,b*k,0)),r*k,金,13,8,q*k,cap=True)
