"""另外五处的家：纳尔维克的雕花木宅、鳕角的白漆船长宅、孟特维的亚的石门大宅、卡里比布的大圆屋、塔希提高台上的长屋。画法见 manse.py；屋面也是手绘的（图集里 gate 那一格，这五处放的是屋面）"""
from manse import *
from stone_houses import TAU
def roof_(m,A,B,C,D,n,w,h,tw=6.,th=4.6,ao=1.):
    """一面坡：A B 檐口左右，C D 屋脊右左，各是 (x, y, z) 三样（写法同 P）。横着隔块照镜子，接缝才对得上"""
    L=lambda p,q,t:tuple(tuple(a+(b-a)*t for a,b in zip(u if isinstance(u,tuple) else (u,0),v if isinstance(v,tuple) else (v,0))) for u,v in zip(p,q))
    nx,ny=max(1,round(w/tw)),max(1,round(h/th))
    for j in range(ny):
        v0,v1=0,1
        for i in range(nx):
            e=lambda s,t:P(*L(L(A,B,s),L(D,C,s),t));a,b=(i/nx,(i+1)/nx);c,d=j/ny,(j+1)/ny;u=(0.,1.) if i%2 else (1.,0.);m.quad(e(a,c),e(b,c),e(b,d),e(a,d),n,FACADE,PAINT,0,skin('gate',u0=u[0],u1=u[1]),ao,1 if abs(n[2])>0 else 2)
def eave(m,x0,x1,y,z,d=.24,c=WOOD,n=(0,0,-1)):m.quad(P(x0,(y[0],y[1],y[2]-d),z),P(x1,(y[0],y[1],y[2]-d),z),P(x1,y,z),P(x0,y,z),n,TRIM,c,0)
def gabled_house(n,f,v):
    """双坡两层大宅。v0 纳尔维克 14.4×9.2；v1 鳕角 12.6×8.8"""
    m=Module();H,R=(5.9,5.4) if v==0 else (6.2,3.7);vg=.70 if v==0 else .80;o,g=(.55,.6) if v==0 else (.55,.4);B=WOOD if v==0 else WHITE
    m.box((-1,-.25),(1,.25),H_(-4),H_(.03),(-1,-.25),(1,.25),TRIM,STONE,0,'fblrt');steps(m,4.2 if v==0 else 3.6,5,.03,(-1,-.25),.36,STONE if v==0 else COPE,.22)
    face(m,-1,1,H_(0),(1,0,0),-1,'front')
    for x in(-1,1):
        X=(x,0);flank(m,X,-1,1,H_(0),(1,0,0),'side',v1=vg);c=lambda u,w:skin('side',u0=u,v0=w)[0];z=1 if x>0 else -1;m.tri([P(X,(1,0,0),-z),P(X,(1,0,0),z),P(X,(1,1,0),0)],(x,0,0),FACADE,PAINT,0,[c(0,vg),c(1,vg),c(.5,.995)])
        for k in(-1,1):e=(x,x*g);m.quad(P(e,(1,0,-o*R/4.6-.3),(k,k*o)),P(e,(1,0,-o*R/4.6),(k,k*o)),P(e,(1,1,.05),0),P(e,(1,1,-.34),0),(x,0,0),TRIM,GOLD if v==0 else WHITE,0)      # 封檐板
    back(m,H_(0),vg);lo=(1,0,-o*R/4.6)
    for z in(-1,1):
        a,b=((-1,-g),(1,g)) if z<0 else ((1,g),(-1,-g));e=(z,z*o);roof_(m,(a,lo,e),(b,lo,e),(b,(1,1,0),0),(a,(1,1,0),0),(0,1,z),15.,6.4);eave(m,a,b,lo,e,.24,B,(0,0,z));m.quad(P(a,(1,0,lo[2]-.24),e),P(b,(1,0,lo[2]-.24),e),P(b,(1,0,-.02),z),P(a,(1,0,-.02),z),(0,-1,0),TRIM,B,0,None,.5)
    m.box((-1,-g),(1,g),(1,1,-.06),(1,1,.16),M(-.16),M(.16),TRIM,B if v==0 else BLACK,0,'fblrt')
    if v==0:
        from north_houses import dragon
        D=4.6                                                    # 当中的翘山墙：嵌着雕龙板
        for x in(-1,1):m.quad(P(M(x*3.1),H_(H-.1),M(-D-1.5)),P(M(x*3.1),H_(H-.1),M(-1.2)),P(M(0),H_(H+4.1),M(-1.2)),P(M(0),H_(H+4.1),M(-D-1.5)),(x*.8,.6,0),FACADE,PAINT,0,skin('gate',u1=.8));m.quad(P(M(x*3.1),H_(H-.38),M(-D-1.52)),P(M(x*3.1),H_(H-.02),M(-D-1.52)),P(M(0),H_(H+4.2),M(-D-1.52)),P(M(0),H_(H+3.8),M(-D-1.52)),(0,0,-1),TRIM,GOLD,0)
        m.tri([P(M(-2.8),H_(H),M(-D-.9)),P(M(2.8),H_(H),M(-D-.9)),P(M(0),H_(H+3.8),M(-D-.9))],(0,0,-1),FACADE,PAINT,0,[skin('side',u0=.12,v0=.72)[0],skin('side',u0=.88,v0=.72)[0],skin('side',u0=.5,v0=.995)[0]])
        for x in(-2.35,2.35):m.box(M(x-.13),M(x+.13),H_(-.6),H_(H-.1),M(-D-1.35),M(-D-1.09),TRIM,BROWN,0,'fblr');m.box(M(x-.2),M(x+.2),H_(H*.55),H_(H*.55+.2),M(-D-1.42),M(-D-1.02),TRIM,GOLD,1,'fblrt')
        dragon(m,(0,H+4.1,-D-1.4),(0,0,-1),1.);m.chimney(.5,.15,1.1,1.1,1.,STONE,0,False,.8)
        for x in(-1,1):dragon(m,(x*7.9,H+R,0),(x,0,0),1.2);[dragon(m,(x*7.9,H-.9,z*5.4),(x*.8,0,z*.5),.7) for z in(-1,1)]
        for x in(-2.05,2.05):lantern(m,M(x),H_(2.7),M(-D-.25),1.6)
    else:
        for x in(-.62,.62):m.chimney(x,.0,1.3,.9,1.3,BRICK,0,False,.8)
        y=(1,1,-.55);m.box((-.42,0),(.42,0),y,(1,1,-.42),M(-1.25),M(1.25),TRIM,WHITE,0,'fblrt')                   # 屋顶的望海台
        for z in(-1.2,1.2):[m.box((-.42,0),(.42,0),(1,1,h),(1,1,h+.09),M(z-.04),M(z+.04),TRIM,WHITE,0,'fbt') for h in(-.05,.42)];[m.box((-.42+.84*i/14,-.04),(-.42+.84*i/14,.04),y,(1,1,.5),M(z-.04),M(z+.04),TRIM,WHITE,0 if i%7==0 else 1,'fblr') for i in range(15)]
        for x in(-.42,.42):[m.box((x,-.04),(x,.04),(1,1,h),(1,1,h+.09),M(-1.2),M(1.2),TRIM,WHITE,0,'lrt') for h in(-.05,.42)];[m.box((x,-.04),(x,.04),y,(1,1,.5),M(z-.04),M(z+.04),TRIM,WHITE,1,'fblr') for z in(-.8,-.4,0,.4,.8)]
        m.box((-1,-.3),(1,.3),(1,0,-.30),(1,0,-.12),(-1,-.42),(-1,0),TRIM,WHITE,0,'flrtd')
        for x in(-1.35,1.35):lantern(m,M(x),H_(2.7),M(-4.65),1.6)
    return m
def casona(n,f,v):
    """孟特维的亚：两层五开间，石头大门，铁阳台，四面坡的筒瓦顶。14×11，墙高 7.3"""
    m=Module();o=.55;m.box((-1,-.15),(1,.15),H_(-4),H_(.03),(-1,-.15),(1,.15),TRIM,COPE,0,'fblrt');steps(m,3.6,4,.03,(-1,-.15),.36,COPE,.22);face(m,-1,1,H_(0),(1,0,0),-1,'front')
    for x in(-1,1):flank(m,(x,0),-1,1,H_(0),(1,0,0),'side',v1=.95)
    back(m,H_(0),.95);m.box((-1,-.35),(1,.35),(1,0,-.05),(1,0,.22),(-1,-.35),(1,.35),TRIM,COPE,0,'fblrd');lo=(1,0,.22);r=.42
    for z in(-1,1):s=-1 if z<0 else 1;a,b=(-s*-1,0),(0,0);q=(-1 if z<0 else 1);roof_(m,((q,q*o),lo,(z,z*o)),((-q,-q*o),lo,(z,z*o)),((-q*r,0),(1,1,0),0),((q*r,0),(1,1,0),0),(0,1,z),15.,6.)
    for x in(-1,1):roof_(m,((x,x*o),lo,(-x,-x*o)),((x,x*o),lo,(x,x*o)),((x*r,0),(1,1,0),0),((x*r,0),(1,1,0),0),(x,1,0),11.,6.)
    m.box((-r,-.1),(r,.1),(1,1,-.08),(1,1,.16),M(-.2),M(.2),TRIM,BRICK,0,'fblrt')
    for i in(0,1,3,4):                                          # 铁阳台真的挑出来
        x=-.795+.3975*i+(.0 if i<2 else .012);y=.555;m.box((x,-1.02),(x,1.02),(y,0,-.05),(y,0,.08),(-1,-.72),(-1,.02),TRIM,COPE,0,'flrtd');[m.box((x,-1.),(x,1.),(y,0,h),(y,0,h+.05),(-1,-.70),(-1,-.65),TRIM,BLACK,0,'fbt') for h in(.18,.98)];[m.box((x,-1.+k*.2-.018),(x,-1.+k*.2+.018),(y,0,.08),(y,0,1.),(-1,-.69),(-1,-.66),TRIM,BLACK,1,'flr') for k in range(11)]
        for q in(-1,1):m.box((x,q-.03),(x,q+.03),(y,0,.95),(y,0,1.03),(-1,-.68),(-1,0),TRIM,BLACK,1,'lrt')
    for x in(-1.75,1.75):lantern(m,M(x),H_(3.),(-1,-.35),1.8)
    m.chimney(.55,.35,.8,.8,.9,COPE,0,False,.8);return m
def keep(n,f,v):
    """望海塔：三层，四面手绘。v0 鳕角 v1 纳尔维克 v2 孟特维的亚。按 6.4 宽、10.6 高写"""
    from manor_parts import lookout
    m=lookout(n,f,(0,1,0)[v],True,v==2);return m
def boma(n,f,v):
    """卡里比布的大圆屋：彩绘墙绕一圈，檐柱一圈，草顶三层。按直径 13.6、墙高 3.3、顶高 6.4 写"""
    m=Module();N_=32;r=5.5;h=3.5;C=2*pi*r;pt=lambda t,q,y,k=0.:P(M(sin(t)*q),(0,0,y),M(-cos(t)*q))
    ring(m,N_,6.7,H_(-3),6.7,H_(.05),TRIM,STONE,0);[m.tri([pt(2*pi*(i+1)/N_,6.7,.05),pt(2*pi*i/N_,6.7,.05),pt(0,0.,.05)],(0,1,0),TRIM,COPE,0) for i in range(N_)]
    for i in range(N_):
        a,b=2*pi*(i-.5)/N_-0.,2*pi*(i+.5)/N_;U=lambda t:((t+pi)%(2*pi)-pi)*r/8.8+.5;q=(a+b)/2;ua=U(q)-(b-a)*r/17.6;ub=ua+(b-a)*r/8.8
        if ua<-.01 or ub>1.01:k=int(abs(q if q<=pi else 2*pi-q)/((b-a)))%4;ua,ub=(.02+k*(b-a)*r/8.8*.7,.02+(k+1)*(b-a)*r/8.8*.7)                    # 两边接着铺没有门的那一段
        n0=lambda t:(sin(t),0,-cos(t));m.quad(pt(a,r,0),pt(b,r,0),pt(b,r,h),pt(a,r,h),[n0(a),n0(b),n0(b),n0(a)],FACADE,PAINT,0,skin('front',u0=max(0,ua),u1=min(1,ub)))
    for i in range(18):t=2*pi*(i+.5)/18;x,z=sin(t)*6.45,-cos(t)*6.45;m.box(M(x-.11),M(x+.11),H_(-.2),H_(3.35),M(z-.11),M(z+.11),TRIM,BROWN,0,'fblr')
    for k,(r0,y0,r1,y1,c) in enumerate(((7.3,3.0,5.0,5.35,8),(5.35,5.25,2.75,7.6,8),(3.05,7.5,.12,10.3,4))):          # 草顶：三层压着，檐口厚
        for i in range(N_):
            a,b=2*pi*i/N_,2*pi*(i+1)/N_;w=N_//c;u=(i%w)/w;u0,u1=(u,u+1/w) if i//w%2 else (1-u,1-u-1/w);e=.62;n0=lambda t:(sin(t)*.7,.75,-cos(t)*.7);m.quad(pt(a,r0,y0),pt(b,r0,y0),pt(b,r1,y1),pt(a,r1,y1),[n0(a),n0(b),n0(b),n0(a)],FACADE,PAINT,0,skin('gate',u0=u0,u1=u1,v0=.0,v1=.74))
            m.quad(pt(a,r0-.5,y0-.42),pt(b,r0-.5,y0-.42),pt(b,r0,y0),pt(a,r0,y0),[(sin(t),-.3,-cos(t)) for t in(a,b,b,a)],FACADE,PAINT,0,skin('gate',u0=u0,u1=u1,v0=0.,v1=.09),.72)
    ring(m,8,.42,H_(10.15),.30,H_(10.7),TRIM,STRAW,0);ring(m,8,.16,H_(10.7),.03,H_(11.7),TRIM,GOLD,0)
    for x in(-1.6,1.6):lantern(m,M(x),H_(2.3),M(-5.9),1.9)
    return m
def drum(n,f,v):
    """圆锥石塔，顶上一圈人字纹和小草亭。10 米高"""
    m=Module();N_=28;pr=((-3.,3.05,0.),(0.,2.95,0.),(4.6,2.6,1.),(9.2,2.3,1.))
    for j,((y0,q0,_),(y1,q1,w)) in enumerate(zip(pr,pr[1:])):
        for i in range(N_):
            a,b=2*pi*(i-.5)/N_,2*pi*(i+.5)/N_;u=((i+N_//4)%(N_//2))/(N_//2);pt=lambda t,q,y:P(M(sin(t)*q),H_(y),M(-cos(t)*q));nn=[(sin(t),.08,-cos(t)) for t in(a,b,b,a)];m.quad(pt(a,q0,y0),pt(b,q0,y0),pt(b,q1,y1),pt(a,q1,y1),nn,FACADE,PAINT,0,skin('tower',u0=u,u1=u+2/N_,v0=0. if j else 0.,v1=1. if j else .3))
    pt=lambda t,q,y:P(M(sin(t)*q),H_(y),M(-cos(t)*q))
    for i in range(N_):a,b=2*pi*i/N_,2*pi*(i+1)/N_;m.tri([pt(b,2.3,9.0),pt(a,2.3,9.0),pt(0,0,9.0)],(0,1,0),TRIM,COPE,0);u=(i%7)/7;m.quad(pt(a,2.7,11.3),pt(b,2.7,11.3),pt(b,.08,13.4),pt(a,.08,13.4),[(sin(t)*.7,.7,-cos(t)*.7) for t in(a,b,b,a)],FACADE,PAINT,0,skin('gate',u0=u,u1=u+1/7,v1=.7))
    for i in range(8):t=2*pi*(i+.5)/8;x,z=sin(t)*2.05,-cos(t)*2.05;m.box(M(x-.09),M(x+.09),H_(9.),H_(11.5),M(z-.09),M(z+.09),TRIM,BROWN,0,'fblr')
    lantern(m,M(0),H_(10.8),M(-1.6),2.4);return m
def whare(n,f,v):
    """塔希提：高台上的长屋，草顶厚檐，两头圆。16.6×7.4，墙高 3，顶高 5.2。脚下的石台一起做了"""
    m=Module();b=1.8;m.box((-1,-1.6),(1,1.6),H_(-b-2),H_(-b*.45),(-1,-2.6),(1,1.6),TRIM,STONE,0,'fblrt');m.box((-1,-.9),(1,.9),H_(-b-1),H_(0),(-1,-1.8),(1,.9),TRIM,COPE,0,'fblrt');steps(m,4.2,8,.0,(-1,-1.8),.34,COPE,.225)
    for x in(-1,1):face(m,(0,x*2.6-(0 if x>0 else 3.4)),(0,x*2.6+(3.4 if x>0 else 0)),H_(-1.62),H_(-.26),(-1,-1.84),'ridge')          # 台子正面嵌的雕板
    face(m,M(-3.75),M(3.75),H_(0),(1,0,0),-1,'front')
    for x in(-1,1):a,q=((M(3.75),(1,0)) if x>0 else ((-1,0),M(-3.75)));u=dict(u0=0.,u1=.37) if x>0 else dict(u0=.63,u1=1.);face(m,a,q,H_(0),(1,0,0),-1,'front',**u);flank(m,(x,0),-1,1,H_(0),(1,0,0),'front',u0=.62,u1=1.)
    m.quad(P(1,H_(0),1),P(-1,H_(0),1),P(-1,(1,0,0),1),P(1,(1,0,0),1),(0,0,1),WALL,0,0);o=1.15;r=.60
    for k,(e0,y0,e1,y1) in enumerate(((0.,0.,.52,.50),(.47,.47,1.,1.))):
        L=lambda t:((1+(r-1)*t,o*(1-t)),(1,t,-.30*(1-t)),(1-t,o*(1-t)));A_,B_=L(e0),L(e1);p=lambda S,sx,sz:((sx*S[0][0],sx*S[0][1]),(1,S[1][1],S[1][2]-(.12*k if S is A_ else 0)),(sz*S[2][0],sz*S[2][1]))
        for z in(-1,1):s=-1 if z<0 else 1;roof_(m,p(A_,s,z),p(A_,-s,z),p(B_,-s,z),p(B_,s,z),(0,1,z),18.,4.);q=lambda S,h,sx:P((sx*S[0][0],sx*(S[0][1]-h*.8)),(1,S[1][1],S[1][2]-.12*k-h),(z*S[2][0],z*(S[2][1]-h*.8)));m.quad(q(A_,.42,s),q(A_,.42,-s),q(A_,0,-s),q(A_,0,s),(0,-.2,z),FACADE,PAINT,0,skin('gate',v1=.10),.75)
        for x in(-1,1):roof_(m,p(A_,x,-x),p(A_,x,x),p(B_,x,x),p(B_,x,-x),(x,1,0),9.,4.);q=lambda S,h,sz:P((x*S[0][0],x*(S[0][1]-h*.8)),(1,S[1][1],S[1][2]-.12*k-h),(sz*S[2][0],sz*(S[2][1]-h*.8)));m.quad(q(A_,.42,-x),q(A_,.42,x),q(A_,0,x),q(A_,0,-x),(x,-.2,0),FACADE,PAINT,0,skin('gate',v1=.10),.75)
    m.box((-r,-.3),(r,.3),(1,1,-.12),(1,1,.26),M(-.34),M(.34),TRIM,RED,0,'fblrt')
    for i in range(9):x=-r+2*r*i/8;m.box((x,-.09),(x,.09),(1,1,.2),(1,1,.62),M(-.42),M(.42),TRIM,WHITE if i%2 else GOLD,1,'fblrt')
    for i in range(8):x=-1+2*i/7;m.box((x,-.12),(x,.12),H_(-.05),(1,0,-.3),(-1,-.95),(-1,-.71),TRIM,BROWN,0,'fblr')
    for x in(-1.6,1.6):lantern(m,M(x),H_(2.1),(-1,-.8),1.9)
    return m
def fale(n,f,v):
    """高台上的敞亭：四面画的雕栏，草顶。5 米见方"""
    m=Module();s,b=2.4,1.7;m.box(M(-4.4),M(4.4),H_(-3),H_(.9),M(-4.2),M(4.2),TRIM,COPE,0,'fblrt');m.box(M(-3.3),M(3.3),H_(0),H_(b),M(-3.1),M(3.1),TRIM,BLACK,0,'fblrt');steps(m,2.6,8,b,(0,-3.1),.34,COPE,.21);h=2.7;u=dict(v1=.79)
    for a,c,d,e,nn in((-s,-s,s,-s,(0,0,-1)),(s,-s,s,s,(1,0,0)),(s,s,-s,s,(0,0,1)),(-s,s,-s,-s,(-1,0,0))):m.quad(P(M(a),H_(b),M(c)),P(M(d),H_(b),M(e)),P(M(d),H_(b+h),M(e)),P(M(a),H_(b+h),M(c)),nn,FACADE,PAINT,0,skin('tower',**u))
    for k,(r0,y0,r1,y1) in enumerate(((3.7,b+h-.5,2.0,b+h+1.7),(2.3,b+h+1.55,.10,b+h+4.4))):
        for a,c,d,e,nn in((-1,-1,1,-1,(0,.8,-.6)),(1,-1,1,1,(.6,.8,0)),(1,1,-1,1,(0,.8,.6)),(-1,1,-1,-1,(-.6,.8,0))):m.quad(P(M(a*r0),H_(y0),M(c*r0)),P(M(d*r0),H_(y0),M(e*r0)),P(M(d*r1),H_(y1),M(e*r1)),P(M(a*r1),H_(y1),M(c*r1)),nn,FACADE,PAINT,0,skin('gate',v1=.62));m.quad(P(M(a*(r0-.3)),H_(y0-.34),M(c*(r0-.3))),P(M(d*(r0-.3)),H_(y0-.34),M(e*(r0-.3))),P(M(d*r0),H_(y0),M(e*r0)),P(M(a*r0),H_(y0),M(c*r0)),nn,FACADE,PAINT,0,skin('gate',v1=.08),.7)
    ring(m,6,.2,H_(b+h+4.2),.04,H_(b+h+5.5),TRIM,RED,0)
    for x in(-1,1):lantern(m,M(x*2.6),H_(b+2.),M(-2.6),1.9)
    return m
def fence(n,f,v):
    """院墙一段。v0 实的一道（纳尔维克、孟特维的亚、卡里比布），v1 抠好的（鳕角的白篱、塔希提的花墙）"""
    m=Module();h=1.
    if v:[m.quad(P(a,(0,1,0),M(z*.10)),P(-a,(0,1,0),M(z*.10)),P(-a,(0,1,0),M(z*.10)),P(a,(0,1,0),M(z*.10)),(0,.5,z*.8),FACADE,BLOOM,0,skin('wall')) for z,a in()]
    H1=(1,0,0)
    for z in(-1,1):
        a=-1 if z<0 else 1;m.quad(P(a,H_(-.12),M(z*(.10 if v else .16))),P(-a,H_(-.12),M(z*(.10 if v else .16))),P(-a,H1,M(z*(.10 if v else .13))),P(a,H1,M(z*(.10 if v else .13))),(0,.5,-.85) if v else (0,0,z),FACADE,BLOOM if v else PAINT,0,skin('wall'))
        if not v:m.quad(P(a,H_(-1.6),M(z*.2)),P(-a,H_(-1.6),M(z*.2)),P(-a,H_(-.05),M(z*.2)),P(a,H_(-.05),M(z*.2)),(0,0,z),TRIM,STONE,0)
    if not v:m.quad(P(-1,H1,M(-.18)),P(1,H1,M(-.18)),P(1,H1,M(.18)),P(-1,H1,M(.18)),(0,1,0),FACADE,PAINT,0,skin('wall',v0=.92))
    return m
FORMS.update({'gabled_house':(gabled_house,2,(5,),(2,)),'casona':(casona,1,(5,),(2,)),'keep':(keep,3,(2,),(1,)),'boma':(boma,1,(5,),(1,)),'drum':(drum,1,(2,),(1,)),'whare':(whare,1,(5,),(1,)),'fale':(fale,1,(2,),(1,)),'fence':(fence,2,(4,),(1,))})
