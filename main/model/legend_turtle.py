"""龟船：平底厚板船身，两头方；舷板上一排炮窗，桨从舷架底下伸出去；顶上一整片六角铁甲龟背，满插铁锥；船头龙头是雕件。
骨架是 28 型（福船）：炮位、双桅硬帆的桅位照旧。船身、舷墙、顶、帆全是这里新造的，船形不走 junk.form。"""
船=dict(底='junk',舵='Caravel 03',断桅=1,藏=1,      # 底船上只留炮、舵和换得上的那几面帆
 去=('Caravel 0','Caravel Fuchuan','Caravel Stem','Caravel Standing','Caravel Bamboo','Caravel Battened','Caravel Sheet spans','Caravel Shutter','Caravel Rebates','Caravel Clad','Armor','Ports'),
 雕=[('24',(17.0,4.75,0),4.5,-6,0,.92,0)],
 桨=dict(型=16,距=2.05,中=-.6,高=1.26,宽=5.62,收=(.0062,.3),翘=(.62/7.6**2,.6,8)),
 灯=(-18.75,6.25,2.4),
 像座=(17.35,4.42),                                                   # 装船首像时龙头卸下，托座咬在船头正中这块木头上
)
松,松深,朱,绿,赭,墨,白,甲,甲边,锥=0x8a5c35,0x5b3a22,0x8c2b1d,0x2c6656,0xc48b3a,0x14100d,0xe6d9b8,0x3a4146,0x23282c,0x8d9293
import bisect
宽=[(-17.6,3.55),(-14.5,4.35),(-11,4.92),(-7,5.30),(-3,5.50),(0,5.53),(2,5.47),(6,5.24),(9,4.98),(12,4.62),(14.5,4.22),(16.4,3.85)]
def ip(t,x):
 if x<=t[0][0]:return t[0][1]
 if x>=t[-1][0]:return t[-1][1]
 k=bisect.bisect([a for a,_ in t],x)-1;(a,p),(b,q)=t[k],t[k+1];u=(x-a)/(b-a);return p+(q-p)*u
def W(x):return .5*ip(宽,x)+.25*(ip(宽,x-.9)+ip(宽,x+.9))      # 舷墙离中线多远
def up(x):return .62*max(0.,(abs(x-.6)-8)/7.6)**2                  # 两头微微翘
底,架,檐=-2.75,1.55,4.30                                            # 船底、舷架、屋檐的高
def floor(x):return 底+1.35*max(0.,(abs(x-.4)-8.5)/6.6)**2
def ends(y):t=(y-底)/(架-底);return -14.4-2.35*t,12.9+2.5*t          # 这一高上船尾、船头到哪里：两头都是斜的平板
def skin(u,k):                                                       # 船身：u 船尾到船头，k 船底到舷架
 a,b=ends(底+(架-底)*k);x=a+(b-a)*u;f=floor(x);y=f+(架+up(x)-f)*k
 return x,y,W(x)*(.62+.34*k**.72)
def at(x,y,s,d=0.):return (x,y+up(x),s*(W(x)+d))
def stave(f,g,c,m=1,step=1.6):pass
def hull():
 start('Legend shell');N=11 if far else 30;K=4 if far else 8
 for s in(-1,1):
  for j in range(K):
   lap=.0 if far else .055
   for i in range(N):
    u,v=i/N,(i+1)/N;a,b=j/K,(j+1)/K
    P=[skin(u,a),skin(v,a),skin(v,b),skin(u,b)];q=[(x,y,s*(z+(lap if k<2 else 0.))) for k,(x,y,z) in enumerate(P)]
    c=tint(松深 if P[2][1]<.05 else 松,(1,.93,1.06,.9)[(j*3+i//5)%4]);quad(q,c,1)
    if lap:quad([(P[0][0],P[0][1],s*P[0][2]),(P[1][0],P[1][1],s*P[1][2]),q[1],q[0]],松深,1)
 for i in range(N):                                                   # 船底
  A,B=skin(i/N,0),skin((i+1)/N,0);quad([(A[0],A[1],-A[2]),(B[0],B[1],-B[2]),(B[0],B[1],B[2]),(A[0],A[1],A[2])],松深,1)
 for u,g in((0.,-1),(1.,1)):                                          # 两头的平板：竖厚板，一块块看得出
  n=5 if far else 9
  for j in range(K):
   A,B=skin(u,j/K),skin(u,(j+1)/K)
   for i in range(n):
    a,b=-1+2*i/n,-1+2*(i+1)/n;d=.0 if far else .05*(i%2)*g
    quad([(A[0]+d,A[1],A[2]*a),(A[0]+d,A[1],A[2]*b),(B[0]+d,B[1],B[2]*b),(B[0]+d,B[1],B[2]*a)],tint(松,(1,.88,1.05)[i%3]),1)
 # 护舷木两道、压条
 for k,r in((.60,.12),(.99,.17)):
  for s in(-1,1):path([(x,y,s*(z+.05)) for x,y,z in (skin(i/N,k) for i in range(N+1))],r,umber,0,5)
 for g,u in((-1,0.),(1,1.)):
  x,y,z=skin(u,.99);rod((x+.05*g,y,-z),(x+.05*g,y,z),.19,umber,0,6)
def frame():                                                         # 舷架：横梁一根根探出去，上头铺板，桨在底下
 start('Legend outrigger');n=10 if far else 22
 for i in range(n+1):
  x=-16.3+31.5*i/n
  if not far or i%2:
   for s in(-1,1):box((x,架+up(x)-.02,s*(W(x)-.12)),(.30,.30,1.05),tint(松,.86),0);quad([(x-.15,架+up(x)-.17,s*(W(x)+.411)),(x+.15,架+up(x)-.17,s*(W(x)+.411)),(x+.15,架+up(x)+.13,s*(W(x)+.411)),(x-.15,架+up(x)+.13,s*(W(x)+.411))],朱,13)
 for s in(-1,1):
  X=[-16.85+32.75*i/n for i in range(n+1)]
  for a,b in zip(X,X[1:]):
   quad([(a,架+.17+up(a),s*(W(a)-1.2)),(b,架+.17+up(b),s*(W(b)-1.2)),(b,架+.17+up(b),s*(W(b)+.30)),(a,架+.17+up(a),s*(W(a)+.30))],松,1)
   quad([(a,架+.02+up(a),s*(W(a)+.30)),(b,架+.02+up(b),s*(W(b)+.30)),(b,架+.22+up(b),s*(W(b)+.30)),(a,架+.22+up(a),s*(W(a)+.30))],松深,1)
   quad([(a,架-.05+up(a),s*(W(a)-1.2)),(b,架-.05+up(b),s*(W(b)-1.2)),(b,架+.02+up(b),s*(W(b)+.30)),(a,架+.02+up(a),s*(W(a)+.30))],松深,1)
窗=sorted((x,y) for x,y in 炮窗)
def wall():                                                          # 舷墙：每门炮一格，炮窗开在板上，上头一条彩画
 start('Legend wall');lo,hi=架+.17,檐
 G=[x for x,_ in 窗];mid=[(a+b)/2 for a,b in zip(G,G[1:])];cut=[G[0]-.62]+mid+[G[-1]+.62]
 left=[];x=cut[0]
 while x>-16.1:left.insert(0,x);x-=1.32
 left=[-16.9]+[v for v in left if v>-16.2];right=[];x=cut[-1]
 while x<15.2:right.append(x);x+=1.32
 X=left+cut[1:-1]+right+[15.9];h=.40
 for s in(-1,1):
  def pan(a,b,l,t,c,m=1,d=0.):quad([at(a,l,s,d),at(b,l,s,d),at(b,t,s,d),at(a,t,s,d)],c,m)
  for i,(a,b) in enumerate(zip(X,X[1:])):
   g=next((v for v in 窗 if a<v[0]<b),None);c=tint(松,(1,.92,1.05)[i%3]);top=3.52
   if g:                                                             # 四块板围出一个口
    x,y=g;y-=up(x);l,r=max(a,x-h),min(b,x+h);pan(a,l,lo,top,c);pan(r,b,lo,top,c);pan(l,r,lo,y-h,c);pan(l,r,y+h,top,c)      # 炮窗挨得比窗宽还近，各画各的一半，不许压着隔壁
    for p,q in(((x-h,y-h),(x+h,y-h)),((x+h,y-h),(x+h,y+h)),((x+h,y+h),(x-h,y+h)),((x-h,y+h),(x-h,y-h))):
     A,B=at(*p,s,.03),at(*q,s,.03);rod(A,B,.075,朱,13,4)
     I=lambda v:(v[0],v[1],v[2]-s*.42);quad([at(*p,s),at(*q,s),I(at(*q,s)),I(at(*p,s))],松深,0)
   else:
    pan(a,b,lo,top,c)
    if not far:
     for q in(lo+.62,lo+1.24):pan(a+.1,b-.1,q-.02,q+.02,松深,1,.012)
     if abs(a)<14.6:                                                  # 空格画一面小兽脸盾
      m_=(a+b)/2;y=2.62;pan(m_-.40,m_+.40,y-.44,y+.44,绿,13,.03);pan(m_-.31,m_+.31,y-.35,y+.35,朱,13,.045)
      for e in(-1,1):
       for r,cc,dd in((.12,白,.06),(.055,墨,.075)):
        P=at(m_+e*.14,y+.10,s,dd);R=[(P[0]+r*cos(2*pi*k/8),P[1]+r*sin(2*pi*k/8),P[2]) for k in range(8)]
        for k in range(8):tri([P,R[k-1],R[k]],cc,13)
       tri([at(m_+e*.05,y-.12,s,.06),at(m_+e*.12,y-.12,s,.06),at(m_+e*.085,y-.30,s,.06)],白,13)
      pan(m_-.22,m_+.22,y-.13,y-.09,白,13,.06)
   pan(a,b,top,檐,绿 if i%2 else tint(绿,.86),13,.0)                      # 彩画：绿地，朱边，赭团花
   pan(a,b,top,top+.10,朱,13,.02);pan(a,b,檐-.13,檐,朱,13,.02)
   if not far:
    m_=(a+b)/2;y=(top+檐)/2
    for k in range(6):
     t=k*pi/3;P=at(m_+.12*cos(t),y+.12*sin(t),s,.022);R=[(P[0]+.075*cos(q*pi/3),P[1]+.075*sin(q*pi/3),P[2]) for q in range(6)]
     for q in range(6):tri([P,R[q-1],R[q]],赭 if k%2 else 白,13)
   if not(cut[0]<a<cut[-1]) or cut.index(a)%3==0:rod(at(a,lo,s,.05),at(a,檐,s,.05),.095,朱,13,4)
  rod(at(X[-1],lo,s,.05),at(X[-1],檐,s,.05),.13,朱,13,4)
 # 里头挡一道黑，免得从炮窗看穿
 n=6 if far else 14
 for s in(-1,1):
  for i in range(n):
   a,b=-16.4+31.6*i/n,-16.4+31.6*(i+1)/n;quad([at(a,架+.2,s,-1.35),at(b,架+.2,s,-1.35),at(b,檐,s,-1.35),at(a,檐,s,-1.35)],墨,0)
 for x,g in((-16.9,-1),(15.9,1)):                                      # 船头船尾两面墙
  z=W(x);n=5 if far else 9
  for i in range(n):
   a,b=-z+2*z*i/n,-z+2*z*(i+1)/n;y=up(x)
   quad([(x,架+.1+y,a),(x,架+.1+y,b),(x,3.52+y,b),(x,3.52+y,a)],tint(松,(1,.9,1.06)[i%3]),1);quad([(x,3.52+y,a),(x,3.52+y,b),(x,檐+y,b),(x,檐+y,a)],绿 if i%2 else tint(绿,.86),13)
   if not far:rod((x+.04*g,架+.1+y,a),(x+.04*g,檐+y,a),.07,朱,13,4)
  for h_ in(3.52,檐-.05):rod((x+.05*g,h_+y,-z),(x+.05*g,h_+y,z),.09,朱,13,4)
  if g>0:                                                            # 船头两门，龙头两边
   for e in(-1,1):
    c=(x,2.75+y,e*2.35)
    for k in range(4):
     a=[(-.42,-.42),(.42,-.42),(.42,.42),(-.42,.42)];p,q=a[k],a[(k+1)%4];rod((c[0]+.06,c[1]+p[1],c[2]+p[0]),(c[0]+.06,c[1]+q[1],c[2]+q[0]),.08,朱,13,4)
    quad([(c[0]+.03,c[1]-.42,c[2]-.42),(c[0]+.03,c[1]-.42,c[2]+.42),(c[0]+.03,c[1]+.42,c[2]+.42),(c[0]+.03,c[1]+.42,c[2]-.42)],墨,0)
    rod((c[0]-.1,c[1],c[2]),(c[0]+.85,c[1]+.04,c[2]),.20,brass,2,10,.15,cap=True)
def dome(x,t,d=0.):                                                  # 龟背：t 从 -1 到 1，两头收低
 e=max(0.,(abs(x+.5)-11.6)/5.2);H=2.75*(1-.62*e*e*(3-2*min(1,e)));w=W(x)+.42;y=檐+up(x)-.02+H*(1-abs(t)**2.35);z=w*t
 if d:
  a=dome(x,min(1,t+.02));b=dome(x,max(-1,t-.02));n=norm((0,a[2]-b[2],-(a[1]-b[1])));return x,y+n[1]*d,z+n[2]*d
 return x,y,z
def shell():
 start('Legend carapace');L,R=-17.3,16.3;N=14 if far else 34;K=8 if far else 14
 for i in range(N):
  for k in range(K):
   a,b=L+(R-L)*i/N,L+(R-L)*(i+1)/N;t,u=-1+2*k/K,-1+2*(k+1)/K;quad([dome(a,t),dome(b,t),dome(b,u),dome(a,u)],甲边 if not far else (甲 if (i+k)%2 else tint(甲,.84)),2)
 for s in(-1,1):path([dome(L+(R-L)*i/N,s) for i in range(N+1)],.13,松深,0,5)
 for x,g in((L,-1),(R,1)):                                            # 两头封板
  P=[dome(x,-1+2*k/K) for k in range(K+1)]
  for a,b in zip(P,P[1:]):quad([(x,檐+up(x)-.1,a[2]),(x,檐+up(x)-.1,b[2]),b,a],tint(松,.8),1)
  path(P,.11,朱,13,5)
 if not far:                                                          # 六角甲片：一片片压着，中间鼓，边上一道斜口
  r=.60;w=r*sqrt(3);rows=int((R-L)/(1.5*r));S=[0.];pts=[dome(0,k/200) for k in range(201)]
  for a,b in zip(pts,pts[1:]):S.append(S[-1]+sqrt((a[1]-b[1])**2+(a[2]-b[2])**2))
  def tt(q):
   k=min(199,max(0,bisect.bisect(S,abs(q))-1));v=(k+min(1.,(abs(q)-S[k])/max(1e-9,S[k+1]-S[k])))/200;return min(.995,v)*(1 if q>=0 else -1)
  for i in range(rows+1):
   x=L+.45+1.5*r*i
   for j in range(-9,10):
    q=(j+.5*(i%2))*w
    if abs(q)>S[-1]-.30 or x>R-.35:continue
    V=[(x+r*.95*cos(k*pi/3),q+r*.95*sin(k*pi/3)) for k in range(6)]
    O=[dome(min(R,max(L,a)),tt(b),.012) for a,b in V];I=[dome(min(R,max(L,x+(a-x)*.80)),tt(q+(b-q)*.80),.085) for a,b in V];c=tint(甲,(1,.88,1.1,.95)[(i*5+j*3)%4]);M=dome(x,tt(q),.11)
    for k in range(6):quad([O[k-1],O[k],I[k],I[k-1]],tint(c,.74),2);tri([M,I[k-1],I[k]],c,2)
 # 铁锥：隔一片一根；桅跟前和正脊留出走人的道
 n=0
 for i in range(18 if not far else 9):
  x=-15.8+(1.8 if not far else 3.6)*i
  for j in range(-5,6):
   t=(j+(.5 if i%2 else 0.))*.178
   if abs(t)<.11 or abs(t)>.93 or x>15.4:continue
   p=dome(x,t,.08);q=dome(x,t,.86);rod(p,q,.125,锥,2,5 if not far else 3,.012);n+=1
 # 正脊的木道，桅边两道横的
 X=[-15.2+29.6*i/20 for i in range(21)]
 for a,b in zip(X,X[1:]):
  for z in(-.42,0.,.42):
   w=.19;P=lambda x,e:(x,dome(x,0)[1]+.13,z+e);quad([P(a,-w),P(b-.05,-w),P(b-.05,w),P(a,w)],tint(松,(1,.9,1.07)[(int(a*3)+int(z*5))%3]),1)
 for x in(-2.2,10.3):
  for k in range(7 if not far else 1):rod((x+.62*cos(k),dome(x,0)[1]+.1,.62*sin(k)),(x+.62*cos(k+1),dome(x,0)[1]+.1,.62*sin(k+1)),.12,朱,13,5)
def bow():                                                           # 船头：鬼面撞角、碇、龙颈
 start('Legend bow');x=15.55;y=.72
 for a,b,w,h in(((15.5,3.35,0),(17.3,4.05,0),.34,.30),((15.5,2.75,0),(16.75,3.5,0),.22,.20)):       # 龙颈底下的托木，前端探出船头
  for s in(-1,1):quad([(a[0],a[1]-h,s*w),(b[0],b[1]-h,s*w),(b[0],b[1]+h,s*w),(a[0],a[1]+h,s*w)],松深,0)
  quad([(a[0],a[1]+h,-w),(b[0],b[1]+h,-w),(b[0],b[1]+h,w),(a[0],a[1]+h,w)],松,0);quad([(a[0],a[1]-h,-w),(b[0],b[1]-h,-w),(b[0],b[1]-h,w),(a[0],a[1]-h,w)],松深,0);quad([(b[0],b[1]-h,-w),(b[0],b[1]-h,w),(b[0],b[1]+h,w),(b[0],b[1]+h,-w)],朱,13)
 rod((14.2,y-.1,0),(16.6,y,0),.62,松深,0,10,.50,cap=True)
 for a,r0,c in((0.,.50,绿),(.05,.38,朱)):rod((16.6+a,y,0),(16.72+a,y,0),r0,c,13,12,r0*.9,cap=True)
 for e in(-1,1):
  rod((16.76,y+.12,e*.17),(16.90,y+.12,e*.17),.10,白,13,8,.08,cap=True);rod((16.90,y+.12,e*.17),(16.93,y+.12,e*.17),.045,墨,13,6,cap=True);rod((16.7,y+.26,e*.24),(16.95,y+.62,e*.42),.085,赭,13,6,.02)
 for e in(-1,1):                                                       # 木碇
  p=(15.95,3.1+up(15.9),e*3.5);rod(p,(16.1,.75,e*3.62),.10,松深,0,6);rod((16.1,.78,e*3.62),(16.45,1.55,e*3.95),.10,松深,0,5,.03);rod((16.1,.78,e*3.62),(16.45,1.55,e*3.3),.10,松深,0,5,.03);rod((15.99,2.5,e*3.05),(15.99,2.5,e*4.1),.085,umber,0,5)
def stern():
 start('Legend stern');x=-16.9;y=up(x)
 for e in(-1,1):                                                       # 船尾挑出一座小台，舵杆从台中间穿过去
  box((x-.95,3.1+y,e*1.9),(2.0,.22,.24),umber,0);box((x-.95,3.28+y,e*1.52),(2.0,.14,2.0),松,1)
  for a in(-1.85,-.1):rod((x+a,3.3+y,e*2.4),(x+a,4.35+y,e*2.4),.075,朱,13,5,cap=True)
  rod((x-1.85,4.3+y,e*2.4),(x-.05,4.3+y,e*2.4),.07,朱,13,4);rod((x-1.85,4.3+y,e*.55),(x-1.85,4.3+y,e*2.4),.07,朱,13,4)
  for k in range(3 if not far else 1):rod((x-1.85,3.3+y,e*(.55+.62*k)),(x-1.85,4.3+y,e*(.55+.62*k)),.05,朱,13,4)
  if not far:                                                        # 封板上画一对团花
   for k in range(10):t0,t1=2*pi*k/10,2*pi*(k+1)/10;c=(x-.06,2.72+y,e*2.0);tri([c,(c[0],c[1]+.52*cos(t0),c[2]+.52*sin(t0)),(c[0],c[1]+.52*cos(t1),c[2]+.52*sin(t1))],(绿,赭)[k%2],13)
 for e in(-1,1):                                                       # 船尾小台两角各立一盏灯；灯位写在开头的 船 里，两边一起改
  a=(x-1.85,4.3+y,e*2.4);rod(a,(a[0],a[1]+.62,a[2]),.07,朱,13,5);z=a[1]+.62
  box((a[0],z+.04,a[2]),(.52,.08,.52),朱,13);box((a[0],z+.36,a[2]),(.36,.56,.36),0xf0c878,13);box((a[0],z+.68,a[2]),(.58,.09,.58),朱,13);rod((a[0],z+.72,a[2]),(a[0],z+.95,a[2]),.09,赭,13,5,.02)
def lids():                                                          # 没装炮的那一组，炮窗拿板盖上
 for g in range(4):
  start('Shutter %d 0'%g)
  for x,y in 组[g]:
   for s in(-1,1):A=[at(x+a,y-up(x)+b,s,-.05) for a,b in((-.38,-.38),(.38,-.38),(.38,.38),(-.38,.38))];quad(A,朱,13);rod(lerp(A[0],A[1],.5),lerp(A[3],A[2],.5),.05,松深,0,4)
def sails():                                                         # 双桅高长方硬帆，桅位和福船一样，八幅、六幅
 global rigs,level;src=(root/'rig29.py').read_text().split('# Emit the same end stations')[0]
 for a,b in (('0x9e4327,0xb4532b,0xbe6032,0xc56833,0xc96c37,0xce773e,0xd58446,0xd69152','0xb08a55,0xb99460,0xbe9a66,0xc4a06c,0xc7a471,0xcba977,0xceae7d,0xd1b282'),('0xae572e,0xbd6835,0xc4753f,0xcf8247,0xd48e48,0xd69f5d','0xb48f5a,0xbd9864,0xc3a06d,0xc8a673,0xccab79,0xd0b080')):assert a in src;src=src.replace(a,b)      # 本色草席帆
 exec(compile(src,'rig29.py','exec'),globals())
 rigs=[(-2.2,31.4,帆[0]),(10.3,24.6,帆[1])];level=lambda x:檐+2.4
 # 帆索系在正脊两根系索柱上，侧支索落在龟背上：福船那套落点高出屋脊，会悬着
 g=globals();舷=g['side'];g.update(rope28=hemp,lead28=lambda x:dome(x,0)[1]+.62-level(x),side=lambda x,d,s,o:dome(x,s*.66,.06));battenRig();g['side']=舷
 start('Legend bitts')
 for x in(-15.97,2.44):
  y=dome(x,0)[1];rod((x,y-.1,.58),(x,y+.70,.58),.13,朱,13,6,cap=True);rod((x-.32,y+.46,.58),(x+.32,y+.46,.58),.07,松深,0,5,cap=True)
帆=[[(2.55-.02*k,9.0+2.42*k,-6.55+.10*k,9.55+2.46*k) for k in range(9)],[(2.05-.02*k,8.6+2.18*k,-4.75+.08*k,9.02+2.22*k) for k in range(7)]]
def seal():                                                          # 船身的封皮：断开时的断面、挡船舱里的水都照它。比外板缩进一点，到屋檐为止
 N,K=28,9;o=[]
 def P(i,j,s):
  u,k=i/N,j/6
  if j<=6:x,y,z=skin(u,k)
  else:x=-16.75+32.5*u;y,z=架+up(x)+(檐-.1-架)*(j-6)/3,W(x)*.965
  return x*.985,y,s*z*.965
 def q(a,b,c,d):v=(a,b,c,d);o.extend(v[k] for k in(0,1,2,2,3,0))
 for i in range(N):
  for j in range(K):
   q(P(i,j,1),P(i+1,j,1),P(i+1,j+1,1),P(i,j+1,1));q(P(i,j+1,-1),P(i+1,j+1,-1),P(i+1,j,-1),P(i,j,-1))
  q(P(i,0,-1),P(i+1,0,-1),P(i+1,0,1),P(i,0,1));q(P(i,K,1),P(i+1,K,1),P(i+1,K,-1),P(i,K,-1))
 for j in range(K):q(P(0,j,-1),P(0,j,1),P(0,j+1,1),P(0,j+1,-1));q(P(N,j+1,-1),P(N,j+1,1),P(N,j,1),P(N,j,-1))
 return o
def deck():                                                          # 接舷时人站哪儿：都爬上龟背，沿正脊的木道两边站。每站（x 从 -18 到 18）甲板高、能站到多靠外、舷顶高，单位百分之一
 o=[]
 for k in range(37):
  x=k-18
  if not -14<=x<=13:o.append((0,0,0));continue
  o.append((round(dome(x,.30)[1]*100)+8,150,round(dome(x,0)[1]*100)+20))
 return o
def build():
 hull();frame();wall();shell();bow();stern();lids();sails()
