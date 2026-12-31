"""大本营·海南的房子：黎家船型屋、疍家水棚、青砖硬山厝和临街铺面、天后宫、八角石塔、城门楼、石牌坊，和街上的零碎。"""
from kit import *
from kit import cone
from buildkit import ring,jar
M=lambda t:(0,t)                                              # 全用米的 x、z
H_=lambda t:(0,0,t)                                           # 全用米的 y
def red(m,x,y,z,s=1.):
    """红灯笼：上下金圈，垂着穗子"""
    m.limb=9;K=((-.26,.12),(-.12,.25),(.08,.27),(.24,.13))
    for (a,ra),(b,rb) in zip(K,K[1:]):
        for i in range(7):
            p,q=i*2*pi/7,(i+1)*2*pi/7;f=lambda u,rr,yy:P((x[0],x[1]+cos(u)*rr*s),(y[0],y[1],y[2]+yy*s),(z[0],z[1]+sin(u)*rr*s));m.quad(f(p,ra,a),f(q,ra,a),f(q,rb,b),f(p,rb,b),(cos(p+.45),.1,sin(p+.45)),TRIM,RED,1)
    m.limb=0
    for a,b,r,c in((-.32,-.26,.13,GOLD),(.24,.31,.14,GOLD),(-.62,-.32,.04,RED)):m.box((x[0],x[1]-r*s),(x[0],x[1]+r*s),(y[0],y[1],y[2]+a*s),(y[0],y[1],y[2]+b*s),(z[0],z[1]-r*s),(z[0],z[1]+r*s),TRIM,c,2,'fblr')
def slope(m,x0,x1,n,out,back,r=0,low=-.20,ribs_=7,skin=ROOF):
    """两面坡：檐口缓、近脊陡。out 前檐挑多远，back 后檐"""
    mid=(1,.40,.04);top=(1,1,0)
    for z,o in((-1,out),(1,back)):
        e=(z,z*o);zz=(z*.5,z*o*.42);lo=(1,0,low)
        m.quad(P(x0,lo,e),P(x1,lo,e),P(x1,mid,zz),P(x0,mid,zz),(0,1,z*.8),skin,0,r,None,1.,1);m.quad(P(x0,mid,zz),P(x1,mid,zz),P(x1,top,0),P(x0,top,0),(0,1,z*1.2),skin,0,r,None,1.,1)
        q=(1,0,low-.15);m.quad(P(x0,q,e),P(x1,q,e),P(x1,lo,e),P(x0,lo,e),(0,0,z),TRIM,WOOD,1,None,.8);m.quad(P(x0,q,e),P(x1,q,e),P(x1,(1,0,.03),z),P(x0,(1,0,.03),z),(0,-1,0),TRIM,OAK,1,None,.5)
        if ribs_:ribs(m,z,x0,x1,n*ribs_,lo,top,e,0,(mid,zz))
def wing(m,x0,x1,y,h=.40,w=.17,lift=.5,body=LIME,cap=BLACK,r=1,N=8,fork=0.):
    """屋脊：灰塑的脊身，中间平、两头翘；fork 是燕尾岔开多少"""
    f=lambda t:(x0[0]+(x1[0]-x0[0])*t,x0[1]+(x1[1]-x0[1])*t);up=lambda t:lift*abs(2*t-1)**3
    for i in range(N):
        a,b=i/N,(i+1)/N
        for z in(-1,1):
            m.quad(P(f(a),(y[0],y[1],y[2]-.10),(0,z*w)),P(f(b),(y[0],y[1],y[2]-.10),(0,z*w)),P(f(b),(y[0],y[1],y[2]+h+up(b)),(0,z*w)),P(f(a),(y[0],y[1],y[2]+h+up(a)),(0,z*w)),(0,.1,z),TRIM,body,r)
            m.quad(P(f(a),(y[0],y[1],y[2]+h+up(a)),(0,z*w*1.35)),P(f(b),(y[0],y[1],y[2]+h+up(b)),(0,z*w*1.35)),P(f(b),(y[0],y[1],y[2]+h+.12+up(b)),0),P(f(a),(y[0],y[1],y[2]+h+.12+up(a)),0),(0,.8,z*.5),TRIM,cap,r)
    for t,s in((0,-1),(1,1)):
        X=f(t);Y=y[2]+h+up(t)
        for k in((-1,1) if fork else (0,)):                       # 燕尾
            for z in(-1,1):m.quad(P(X,(y[0],y[1],Y-.42),(0,k*.03+z*.05)),P(X,(y[0],y[1],Y+.10),(0,k*.03+z*.05)),P((X[0],X[1]+s*1.15),(y[0],y[1],Y+.92),(0,k*fork)),P((X[0],X[1]+s*1.15),(y[0],y[1],Y+.74),(0,k*fork)),(0,.2,z),TRIM,cap,r)
def crown(z,k):
    """山墙顶的样子：z 从 -1 到 1，返回 (随屋高几成, 米)"""
    a=abs(z)
    if k==1:return (1.,.55+.95*max(0.,1-(a/.56)**2)**.5) if a<=.56 else (1-a,.50)      # 镬耳
    if k==2:return (1-a*.96,.42+.42*abs(cos(1.5*pi*z)))                                # 水式：三道波
    return (1-a,.46)                                                                   # 人字
def gables(m,k,body=WALL,cap=BLACK,band=LIME,N=18):
    """两头的山墙，高出屋面：顶上压一道灰瓦，底下一条白灰带"""
    zs=[-1+2*i/N for i in range(N+1)]
    if k==1:zs=sorted(set(zs+[-.561,-.559,.559,.561]))
    for x in(-1,1):
        X=(x,x*.10);X0=(x,-x*.22)
        for a,b in zip(zs,zs[1:]):
            A,B=crown(a,k),crown(b,k);pa,pb=(1,A[0],A[1]),(1,B[0],B[1]);d=lambda p,q:(p[0],p[1],p[2]-q)
            m.quad(P(X,(1,0,0),a),P(X,(1,0,0),b),P(X,pb,b),P(X,pa,a),(x,0,0),body,0,0,None,.97)
            m.quad(P(X0,(1,0,0),a),P(X0,(1,0,0),b),P(X0,pb,b),P(X0,pa,a),(-x,0,0),body,0,1,None,.8)
            m.quad(P((x,x*.14),d(pa,.52),a),P((x,x*.14),d(pb,.52),b),P((x,x*.14),d(pb,.02),b),P((x,x*.14),d(pa,.02),a),(x,0,0),TRIM,band,1);m.quad(P((x,x*.16),d(pa,.16),a),P((x,x*.16),d(pb,.16),b),P((x,x*.16),d(pb,.08),b),P((x,x*.16),d(pa,.08),a),(x,0,0),TRIM,BLACK,2)
            o,i=(x,x*.26),(x,-x*.36);m.quad(P(o,pa,a),P(o,pb,b),P((x,-x*.06),(1,B[0],B[1]+.17),b),P((x,-x*.06),(1,A[0],A[1]+.17),a),(x*.6,.8,0),TRIM,cap,0);m.quad(P(i,pa,a),P(i,pb,b),P((x,-x*.06),(1,B[0],B[1]+.17),b),P((x,-x*.06),(1,A[0],A[1]+.17),a),(-x*.6,.8,0),TRIM,cap,1)
            m.quad(P(o,d(pa,.12),a),P(o,d(pb,.12),b),P(o,pb,b),P(o,pa,a),(x,0,0),TRIM,cap,1,None,.8)
        for z in(-1,1):                                               # 前后墀头：一截挑出来的砖叠涩
            lo,hi=sorted(((z,z*.02),(z,z*.52)),key=lambda t:t[1]);c,e=sorted((X,X0),key=lambda t:t[1])
            m.box(c,e,(1,0,-.75),(1,0,.44),lo,hi,body,0,1,'fblrtd');lo,hi=sorted(((z,z*.02),(z,z*.60)),key=lambda t:t[1]);m.box(c,e,(1,0,-.05),(1,0,.12),lo,hi,TRIM,band,1,'fblrtd')
def lattice(m,x0,x1,y0,y1,z,col=WOOD,nx=5,ny=4,rk=2):
    """棂花窗：透着后头的暗"""
    m.quad(P(x0,y0,z),P(x1,y0,z),P(x1,y1,z),P(x0,y1,z),(0,0,-1),FACADE,3,1,[(.05,.95),(.20,.95),(.20,.1),(.05,.1)])
    f=lambda t:(x0[0]+(x1[0]-x0[0])*t,x0[1]+(x1[1]-x0[1])*t);g=lambda t:tuple(y0[i]+(y1[i]-y0[i])*t for i in range(3));zz=(z[0],z[1]-.05)
    for i in range(nx+1):c=f(i/nx);m.box((c[0],c[1]-.03),(c[0],c[1]+.03),y0,y1,zz,z,TRIM,col,rk,'flr')
    for i in range(ny+1):c=g(i/ny);m.box(x0,x1,(c[0],c[1],c[2]-.03),(c[0],c[1],c[2]+.03),zz,z,TRIM,col,rk,'ftd')
def cuo(n,f,v):
    """青砖硬山厝。v 低两位：山墙 0 人字 1 镬耳 2 水式 3 人字加披檐；v&4 临街开铺：楼下敞着摆货，楼上挑廊"""
    m=Module();k=v&3;shop=v&4;r=Random(v*19+n*5+f);mid=n//2;y=(.54,0,0) if f>1 else (1,0,0)
    base(m,.34,.10,STONE);box4(m,sides='blr');z=(-1,.42 if not shop else .9)                # 正面缩进去，留出檐廊
    m.quad(P(-1,(0,0,0),z),P(1,(0,0,0),z),P(1,y,z),P(-1,y,z),(0,0,-1),WALL,0,0,None,.80);m.quad(P(-1,(0,0,.35),(-1,-.10)),P(1,(0,0,.35),(-1,-.10)),P(1,(0,0,.35),z),P(-1,(0,0,.35),z),(0,1,0),TRIM,COPE,0,None,.85)
    for x in(-1,1):a,b=sorted(((x,x*.02),(x,-x*.34)),key=lambda t:t[1]);m.box(a,b,(0,0,-.2),(1,0,0),(-1,-.02),z,WALL,0,0,'flrt')
    top=(y[0],0,-.34 if f>1 else -.42)
    for i in range(n):
        a,b=-1+2*i/n,-1+2*(i+1)/n;at=lambda t,q=0.:(a+(b-a)*t,q)
        if i:m.box((a,-.10),(a,.10),(0,0,.3),top,(-1,.02),(-1,.22),TRIM,WOOD,0,'flr');m.box((a,-.17),(a,.17),(0,0,.3),(0,0,.52),(-1,-.05),(-1,.29),TRIM,STONE,1,'flrt')
        if i==mid and not shop:                                       # 凹进去的大门，石门框，两扇红漆板，贴着春联
            m.box((0,-.74),(0,.74),(0,0,.35),(0,0,2.55),(z[0],z[1]-.03),z,TRIM,RED,0,'f')
            for q in(-1,1):e=sorted((q*.74,q*.98));m.box(M(e[0]),M(e[1]),(0,0,.35),(0,0,2.75),(z[0],z[1]-.14),z,TRIM,COPE,1,'flr');e=sorted((q*1.05,q*1.30));m.box(M(e[0]),M(e[1]),(0,0,.95),(0,0,2.5),(z[0],z[1]-.03),z,TRIM,RED,2,'f');m.box(M(q*.12-.05),M(q*.12+.05),(0,0,1.35),(0,0,1.5),(z[0],z[1]-.10),z,TRIM,GOLD,2,'flrt')
            m.box(M(-.98),M(.98),(0,0,2.55),(0,0,2.80),(z[0],z[1]-.16),z,TRIM,COPE,1,'flrtd');m.box(M(-.02),M(.02),(0,0,.35),(0,0,2.55),(z[0],z[1]-.05),z,TRIM,BLACK,2,'f')
        elif not shop:lattice(m,at(.20),at(.80),(0,0,1.15),(0,0,2.35),(z[0],z[1]-.04),GREEN if v&1 else WOOD);m.box(at(.16),at(.84),(0,0,1.02),(0,0,1.15),(z[0],z[1]-.16),z,TRIM,COPE,1,'flrtd')
        else:                                                          # 铺面：里头的货架和柜台
            m.quad(P(at(.04),(0,0,.35),(z[0],z[1]-.02)),P(at(.96),(0,0,.35),(z[0],z[1]-.02)),P(at(.96),top,(z[0],z[1]-.02)),P(at(.04),top,(z[0],z[1]-.02)),(0,0,-1),TRIM,BLACK,0,None,.7)
            for h in(1.25,1.95):
                m.box(at(.08),at(.92),(0,0,h),(0,0,h+.05),(z[0],z[1]-.38),z,TRIM,OAK,1,'ftd')
                for t in range(6):c=at(.14+t*.144);w=r.uniform(.09,.16);m.box((c[0],c[1]-w),(c[0],c[1]+w),(0,0,h+.05),(0,0,h+r.uniform(.22,.46)),(z[0],z[1]-.32),(z[0],z[1]-.10),TRIM,r.choice((BLUE,LIME,RED,BROWN,GREEN,CANVAS)),2,'flrt')
            if i!=mid:
                m.box(at(.08),at(.92),(0,0,.35),(0,0,1.10),(-1,.16),(-1,.62),TRIM,OAK,1,'flrt')
                for t in range(5):c=at(.18+t*.16);w=r.uniform(.12,.2);m.box((c[0],c[1]-w),(c[0],c[1]+w),(0,0,1.10),(0,0,1.10+r.uniform(.10,.28)),(-1,.22),(-1,.54),TRIM,r.choice((STRAW,RED,GREEN,LIME,BROWN,BLUE)),2,'flrt')
    m.box((-1,.1),(1,-.1),(top[0],0,top[2]),(top[0],0,top[2]+.28),(-1,.0),(-1,.24),TRIM,WOOD,0,'fd')
    if shop:                                                           # 招牌：黑底金字
        m.box(M(-1.15),M(1.15),(top[0],0,top[2]-.62),(top[0],0,top[2]-.06),(-1,-.12),(-1,-.03),TRIM,BLACK,1,'flrtd')
        for i in range(4):m.box(M(-.88+i*.48),M(-.58+i*.48),(top[0],0,top[2]-.50),(top[0],0,top[2]-.20),(-1,-.14),(-1,-.12),TRIM,GOLD,2,'f')
    if f>1:
        m.quad(P(-1,y,(-1,0)),P(1,y,(-1,0)),P(1,(1,0,0),(-1,0)),P(-1,(1,0,0),(-1,0)),(0,0,-1),WALL,0,0) if not shop else m.quad(P(-1,y,(-1,.55)),P(1,y,(-1,.55)),P(1,(1,0,0),(-1,.55)),P(-1,(1,0,0),(-1,.55)),(0,0,-1),TRIM,OAK,0,None,.8)
        for i in range(n):
            a,b=-1+2*i/n,-1+2*(i+1)/n;at=lambda t,q=0.:(a+(b-a)*t,q);d=(-1,.50) if shop else (-1,-.02)
            lattice(m,at(.18),at(.82),(y[0],0,.72),(1,0,-.62),d,WOOD if v&1 else GREEN,6,3)
        if shop:                                                       # 挑廊：栏杆、廊柱
            m.box(-1,1,(y[0],0,-.06),(y[0],0,.10),(-1,-.80),(-1,.55),TRIM,OAK,0,'flrtd');rafters(m,-1,(-1,0),(1,0),n*3,(y[0],0,.10),.78)
            for h in(.48,1.02):m.box(-1,1,(y[0],0,h),(y[0],0,h+.08),(-1,-.76),(-1,-.68),TRIM,WOOD,1,'fbtd')
            for i in range(n*6+1):x=-1+2*i/(n*6);m.box((x,-.03),(x,.03),(y[0],0,.10),(y[0],0,1.02),(-1,-.74),(-1,-.70),TRIM,WOOD,2,'flr')
            for i in range(n+1):x=-1+2*i/n;q=.12*(i==0)-.12*(i==n);m.box((x,q-.07),(x,q+.07),(y[0],0,.1),(1,0,-.1),(-1,-.78),(-1,-.64),TRIM,WOOD,1,'flrb')
    if k==3 and not shop and f<2:
        b=(1,0,-.55);m.quad(P(-1,b,(-1,-1.5)),P(1,b,(-1,-1.5)),P(1,(1,0,.02),(-1,-.3)),P(-1,(1,0,.02),(-1,-.3)),(0,.85,-.5),ROOF,0,0);[m.box((x,-.07),(x,.07),(0,0,-.3),b,(-1,-1.42),(-1,-1.28),TRIM,WOOD,0,'fblr') for x in(-.94,-.33,.33,.94)]
    slope(m,(-1,.12),(1,-.12),n,.95 if shop and f>1 else .72,.45);gables(m,1 if k==1 else 2 if k==2 else 0);wing(m,(-1,.15),(1,-.15),(1,1,0),.34,.15,.34)
    if v&4 or v&1:
        for q in(-1.55,1.55):red(m,M(q),(y[0],0,-.80 if f>1 else -.95),(-1,-.42 if not shop else -.55))
    return m
def chuan(n,f,v):
    """黎家船型屋：竹架子弯成船篷，茅草从脊上一直披到地，山墙朝前，门口一方晒台。架空半人高"""
    m=Module();N=12;fl=.62;arc=lambda i:(cos(pi*i/N),(max(0.,sin(pi*i/N))**.82,0,fl-.25));Z0,Z1=(-1,.0),(1,.0)
    for i in range(N):
        (a,ya),(b,yb)=arc(i),arc(i+1);t=pi*(i+.5)/N;q=1 if a>0 else -1
        m.quad(P((a,a*.12),ya,(-1,-.55)),P((b,b*.12),yb,(-1,-.55)),P((b,b*.12),yb,(1,.45)),P((a,a*.12),ya,(1,.45)),(cos(t),max(.15,sin(t)),0),ROOF,0,0,None,.80+.2*sin(t),2)
        m.quad(P((a*.94,0),ya,(-1,-.5)),P((b*.94,0),yb,(-1,-.5)),P((b*.94,0),yb,1),P((a*.94,0),ya,1),(-cos(t),-sin(t),0),TRIM,BROWN,1,None,.45)
        for z in((-1,-.55),(1,.45)):m.quad(P((a,a*.12),ya,z),P((b,b*.12),yb,z),P((b*.93,0),(yb[0]*.95,0,yb[2]),z),P((a*.93,0),(ya[0]*.95,0,ya[2]),z),(0,0,z[0]),TRIM,STRAW,1,None,.75)
    r=Random(v)
    for j in range(5):                                             # 茅草一层压一层，层边毛着
        i=j+1
        for q in(-1,1):
            u=pi*(i+.2)/N/1.0;c,s=q*cos(u),(max(0.,sin(u))**.82,0,fl-.25);c2,s2=q*cos(u-.16),(max(0.,sin(u-.16))**.82,0,fl-.30)
            m.quad(P((c,c*.12+q*.02),s,(-1,-.58)),P((c,c*.12+q*.02),s,(1,.48)),P((c2,c2*.12+q*.13),s2,(1,.48)),P((c2,c2*.12+q*.13),s2,(-1,-.58)),(q,.4,0),ROOF,1,1,None,.88,2)
    for x in(-.86,-.3,.3,.86):
        for z in(-1,-.33,.33,.95):m.box((x,-.08),(x,.08),(0,0,-.9),(0,0,fl),(z,-.08),(z,.08),TRIM,WOOD,0,'fblr')
    m.box((-1,.05),(1,-.05),(0,0,fl-.12),(0,0,fl),(-1,-1.7),1,TRIM,STRAW,0,'fblrtd')                     # 竹地板，伸出一方晒台
    for i in range(14):m.box((-.96+i*.148,-.015),(-.96+i*.148,.015),(0,0,fl),(0,0,fl+.02),(-1,-1.7),(-1,.5),TRIM,BROWN,2,'t')
    z=(-1,.55);m.quad(P((-.93,0),(0,0,fl),z),P((.93,0),(0,0,fl),z),P((.60,0),(.80,0,fl-.25),z),P((-.60,0),(.80,0,fl-.25),z),(0,0,-1),WALL,0,0,None,.72);m.tri([P((-.60,0),(.80,0,fl-.25),z),P((.60,0),(.80,0,fl-.25),z),P(0,(1,0,fl-.3),z)],(0,0,-1),WALL,0,0,None,.6)
    m.box(M(-.48),M(.48),(0,0,fl),(0,0,fl+1.72),(-1,.50),z,TRIM,BLACK,1,'f');m.box(M(-1.42),M(-.50),(0,0,fl),(0,0,fl+1.70),(-1,.42),(-1,.48),TRIM,STRAW,1,'fblr')
    for i in range(3):m.box(M(-.5),M(.5),(0,0,.02+i*.2),(0,0,.12+i*.2),(-1,-2.3+i*.22),(-1,-2.1+i*.22),TRIM,OAK,1,'fblrt')
    for x in(-.7,.7):m.box((x,-.05),(x,.05),(0,0,-.6),(0,0,fl+.9),(-1,-1.66),(-1,-1.56),TRIM,OAK,1,'fblr')
    m.box((-.7,0),(.7,0),(0,0,fl+.84),(0,0,fl+.92),(-1,-1.65),(-1,-1.57),TRIM,OAK,1,'fblrtd')
    for i in range(4):jar(m,r.uniform(-1.6,1.6),0,fl,.18,.4) if False else None
    return m
def danjia(n,f,v):
    """疍家水棚：木桩戳在浅水里，竹篾卷棚，前头一方晾台挂着渔网"""
    m=Module();r=Random(v+5);B=lambda x0,x1,y0,y1,z0,z1,c,rk=1,s='fblrt':m.box(M(x0),M(x1),H_(y0),H_(y1),M(z0),M(z1),TRIM,c,rk,s)
    for x in(-2.5,-.85,.85,2.5):
        for z in(-4.6,-2.2,.3,3.2):bar(m,(x+r.uniform(-.12,.12),-4.5,z),(x,.0,z),.17,.17,OAK if r.random()<.5 else BROWN,0)
    for z in(-4.5,-2.2,.3,3.1):bar(m,(-2.9,-.08,z),(2.9,-.08,z),.15,.16,OAK,1)
    for i in range(19):B(-2.8+r.uniform(-.1,.1),2.8+r.uniform(-.1,.1),0,.07,-4.7+i*.43,-4.7+i*.43+.38,OAK if i%3 else STRAW,0,'fblrt')
    N=8;arc=lambda i:(2.3*cos(pi*i/N),1.05+1.55*sin(pi*i/N))
    for i in range(N):
        (a,b),(c,d)=arc(i),arc(i+1);t=pi*(i+.5)/N;m.quad(P(M(a),H_(b),M(-1.9)),P(M(c),H_(d),M(-1.9)),P(M(c),H_(d),M(3.4)),P(M(a),H_(b),M(3.4)),(cos(t),sin(t)+.1,0),ROOF,0,0,None,1.,2)
        for z,s in((-1.9,-1),(3.4,1)):m.tri([P(M(a),H_(b),M(z+.25*s*-1)),P(M(c),H_(d),M(z+.25*s*-1)),P(M(0),H_(1.05),M(z+.25*s*-1))],(0,0,s),WALL,0,0,None,.75)
    for x,s in((-2.2,-1),(2.2,1)):m.quad(P(M(x),H_(.05),M(-1.7)),P(M(x),H_(.05),M(3.2)),P(M(x),H_(1.1),M(3.2)),P(M(x),H_(1.1),M(-1.7)),(s,0,0),WALL,0,0)
    for z,s in((-1.66,-1),(3.16,1)):m.quad(P(M(-2.2),H_(.05),M(z)),P(M(2.2),H_(.05),M(z)),P(M(2.2),H_(1.1),M(z)),P(M(-2.2),H_(1.1),M(z)),(0,0,s),WALL,0,0,None,.8)
    B(-.5,.5,.05,1.75,-1.78,-1.68,BLACK,1,'f')
    for i in range(6):z=-1.7+i;[bar(m,(2.34*cos(pi*j/6),1.07+1.58*sin(pi*j/6),z),(2.34*cos(pi*(j+1)/6),1.07+1.58*sin(pi*(j+1)/6),z),.06,.06,STRAW,2) for j in range(6)]
    for x in(-2.6,2.6):bar(m,(x,0,-4.4),(x,2.5,-4.4),.09,.09,OAK,1)
    bar(m,(-2.8,2.4,-4.4),(2.8,2.4,-4.4),.07,.07,OAK,1)
    for i in range(26):x=-2.5+i*.2;h=.95+.45*sin(x*1.9+v);bar(m,(x,2.4,-4.4),(x+.05*sin(i*2.3),h,-4.35),.035,.035,STRAW if i%4 else OAK,1)
    for k in(1.5,1.95):bar(m,(-2.5,k,-4.4),(2.5,k-.06,-4.4),.03,.03,STRAW,2)
    red(m,M(-1.2),H_(1.75),M(-2.2),.8);return m
def miao(n,f,v):
    """天后宫。v0 前殿：三川脊燕尾，龙柱，红门绿匾；v1 后殿：更高，重檐"""
    m=Module();b=.85;tall=v&1;y=(.62,0,0) if tall else (1,0,0)
    m.box((-1,-.9),(1,.9),H_(-3),H_(b),(-1,-1.6),(1,.9),TRIM,STONE,0,'fblrt')
    for i in range(4):m.box(M(-2.8),M(2.8),H_(-.4),H_(b-.2*i-.05),(-1,-2.0-i*.36),(-1,-1.6-i*.36),TRIM,COPE,1,'flrt')
    g=lambda t,q:(t[0],t[1],t[2]+q);z=(-1,1.5)
    for sd in'blr':slab(m,sd,(-1,0),(1,0),(0,0,b),(1,0,0),0,0,WALL,0,0,(.75,.75,1,1))
    m.quad(P(-1,(0,0,b),z),P(1,(0,0,b),z),P(1,(1,0,0),z),P(-1,(1,0,0),z),(0,0,-1),WALL,0,0,None,.78)
    for x in(-1,1):a,c=sorted(((x,0),(x,-x*.3)),key=lambda t:t[1]);m.box(a,c,(0,0,b),(1,0,0),-1,z,WALL,0,0,'flr')
    for i,x in enumerate((-.60,-.23,.23,.60)):                       # 石龙柱：一条盘上去
        cx=(x,0);zz=(-1,.05)
        for y0,y1,rr,c in((H_(b),H_(b+.32),.44,STONE),(H_(b+.32),(y[0],0,-.70),.27,COPE),((y[0],0,-.70),(y[0],0,-.48),.36,STONE)):m.box((x,-rr),(x,rr),y0,y1,(-1,.05-rr),(-1,.05+rr),TRIM,c,0,'fblrt')
        for j in range(18):
            a,c=j*.72,(j+1)*.72;q=lambda u,h,o=.0:P((x,cos(u)*(.34+o)),(y[0]*h,0,(b+.4)*(1-h)-.72*h),(-1,.05+sin(u)*(.34+o)));m.quad(q(a,j/18),q(c,(j+1)/18),q(c,(j+1.7)/18,.02),q(a,(j+.7)/18,.02),(cos(a+.4),.3,sin(a+.4)),TRIM,GOLD if tall else STONE,1)
    for a,c,h in((-.18,.18,3.1),(-.52,-.32,2.6),(.32,.52,2.6)):         # 三樘门
        m.box((a,0),(c,0),H_(b),H_(b+h),(z[0],z[1]-.05),z,TRIM,RED,0,'f');m.box((a,-.16),(c,.16),H_(b+h),H_(b+h+.24),(z[0],z[1]-.18),z,TRIM,COPE,1,'flrtd')
        for t in(a,c):m.box((t,-.12),(t,.12),H_(b),H_(b+h),(z[0],z[1]-.16),z,TRIM,COPE,1,'flr')
        w=lambda t:a+(c-a)*t
        for t in(.12,.30,.70,.88):
            for h_ in range(5):m.box((w(t),-.05),(w(t),.05),H_(b+.35+h_*.5),H_(b+.45+h_*.5),(z[0],z[1]-.09),z,TRIM,GOLD,2,'flrt')
    for x in(-.78,.78):
        for j in range(8):                                             # 圆窗
            p,q=j*pi/4,(j+1)*pi/4;m.tri([P((x,cos(p)*.62),H_(b+1.9+sin(p)*.62),(z[0],z[1]-.03)),P((x,cos(q)*.62),H_(b+1.9+sin(q)*.62),(z[0],z[1]-.03)),P((x,0),H_(b+1.9),(z[0],z[1]-.03))],(0,0,-1),TRIM,GREEN,1)
    m.box(M(-1.5),M(1.5),(y[0],0,-1.32),(y[0],0,-.62),(-1,-.30),(-1,-.18),TRIM,BLUE,1,'flrtd');[m.box(M(-1.05+i*.75),M(-.45+i*.75),(y[0],0,-1.18),(y[0],0,-.76),(-1,-.33),(-1,-.30),TRIM,GOLD,2,'f') for i in range(3)]
    for j,(o,h) in enumerate(((.15,-.48),(.5,-.28),(.85,-.10))):m.box((-1,-.1*j),(1,.1*j),(y[0],0,h),(y[0],0,h+.16),(-1,-o),(-1,.2),TRIM,(GREEN,RED,GOLD)[j],1,'fd')
    for i in range(n*3):x=-1+(2*i+1)/(n*3);m.box((x,-.10),(x,.10),(y[0],0,-.50),(y[0],0,.04),(-1,-.95),(-1,.1),TRIM,(RED,BLUE,GREEN)[i%3],2,'flrd')
    if tall:                                                          # 腰檐，再起一层
        flared(m,(1,.78),(y[0],0,-.02),(y[0],0,1.35),1.5,.7,0,8,RED);s=.78
        for a,q,c,d,nn in((-s,-s,s,-s,(0,0,-1)),(s,-s,s,s,(1,0,0)),(s,s,-s,s,(0,0,1)),(-s,s,-s,-s,(-1,0,0))):
            m.quad(P(a,(y[0],0,1.2),q),P(c,(y[0],0,1.2),d),P(c,(1,0,0),d),P(a,(1,0,0),q),nn,WALL,0,0)
            for i in range(7):t=i/6;X,Z=a+(c-a)*t,q+(d-q)*t;m.box((X,-.09),(X,.09),(y[0],0,1.2),(1,0,0),(Z,-.09),(Z,.09),TRIM,RED,1,'fblr')
        flared(m,(s,.40),(1,0,-.1),(1,.40,0),1.6,.8,0,8,RED);gx=(.62,.3)
        for q in(-1,1):m.quad(P((-gx[0],-gx[1]),(1,.38,0),(q*.40,q*.2)),P(gx,(1,.38,0),(q*.40,q*.2)),P(gx,(1,1,0),0),P((-gx[0],-gx[1]),(1,1,0),0),(0,.7,q*.7),ROOF,0,0);ribs(m,q,(-gx[0],-gx[1]),gx,18,(1,.38,0),(1,1,0),(q*.40,q*.2),0,None,0,1);m.tri([P((q*gx[0],q*.1),(1,.36,0),-.40),P((q*gx[0],q*.1),(1,.36,0),.40),P((q*gx[0],q*.1),(1,.97,0),0)],(q,0,0),TRIM,RED,0)
        wing(m,(-gx[0],-gx[1]),gx,(1,1,0),.62,.22,.85,RED,GREEN,0,10,.30);top=(1,1,.75);X=.16
    else:
        for x0,x1,h in((-1,-.42,0.),(.42,1,0.),(-.42,.42,1.05)):         # 三川脊：中间一截高
            lo,mi,hi=(1,0,-.25+h),(1,.42,.0+h),(1,1,h);o=.35*(h==0);a,c=(x0,-o if x0==-1 else -.3 if h else 0),(x1,o if x1==1 else .3 if h else 0)
            for q in(-1,1):
                e=(q,q*1.35);zz=(q*.5,q*.55);m.quad(P(a,lo,e),P(c,lo,e),P(c,mi,zz),P(a,mi,zz),(0,1,q*.8),ROOF,0,0,None,1.,1);m.quad(P(a,mi,zz),P(c,mi,zz),P(c,hi,0),P(a,hi,0),(0,1,q*1.2),ROOF,0,0,None,1.,1);d=(1,0,lo[2]-.26);m.quad(P(a,d,e),P(c,d,e),P(c,lo,e),P(a,lo,e),(0,0,q),TRIM,GREEN,1);m.quad(P(a,d,e),P(c,d,e),P(c,(1,0,.05),q),P(a,(1,0,.05),q),(0,-1,0),TRIM,RED,1,None,.5);ribs(m,q,a,c,round((x1-x0)*13),lo,hi,e,0,(mi,zz))
                for X_ in(a,c):s=1 if X_[0]>0 else -1;m.quad(P(X_,d,e),P(X_,lo,e),P(X_,mi,zz),P(X_,(1,.36,h-.3),zz),(s,0,0),TRIM,GREEN,1);m.quad(P(X_,(1,.36,h-.3),zz),P(X_,mi,zz),P(X_,hi,0),P(X_,(1,.9,h-.4),0),(s,0,0),TRIM,GREEN,1)
            for X_ in(a,c):s=1 if X_[0]>0 else -1;m.tri([P((X_[0],X_[1]-s*.3),(1,0,h-.3),-1),P((X_[0],X_[1]-s*.3),(1,0,h-.3),1),P((X_[0],X_[1]-s*.3),(1,.96,h),0)],(s,0,0),WALL,0,0)
            wing(m,a,c,hi,.50,.20,.75,RED,GREEN,0,8,.28 if h else .22)
        top=(1,1,1.70);X=.20
    for q in(-1,1):                                                   # 双龙戏珠
        p=[(q*3.0,.05,.10),(q*2.5,.55,.17),(q*2.0,.18,.20),(q*1.45,.62,.19),(q*.95,.34,.17),(q*.60,.80,.20)]
        for (x0,h0,w0),(x1,h1,w1) in zip(p,p[1:]):
            for s in(-1,1):m.quad(P(M(x0),g(top,h0-w0),M(s*.09)),P(M(x1),g(top,h1-w1),M(s*.09)),P(M(x1),g(top,h1+w1),M(s*.09)),P(M(x0),g(top,h0+w0),M(s*.09)),(0,.1,s),TRIM,GOLD if h0>.3 else GREEN,1)
            m.quad(P(M(x0),g(top,h0+w0),M(-.09)),P(M(x1),g(top,h1+w1),M(-.09)),P(M(x1),g(top,h1+w1),M(.09)),P(M(x0),g(top,h0+w0),M(.09)),(0,1,0),TRIM,GOLD,1)
    ring(m,8,.10,g(top,.35),.26,g(top,.62),TRIM,GOLD,1);ring(m,8,.26,g(top,.62),.06,g(top,.92),TRIM,GOLD,1)
    for x in(-.42,.42):red(m,(x,0),(y[0],0,-1.35),(-1,-.75),1.35)
    return m
from japan_houses import flared,shed                             # 翘角的檐、造船的工棚，做法是通用的
def ta(n,f,v):
    """八角七层石塔：条石砌的塔身，叠涩出檐，一层比一层收，拱门隔面错开，顶上铜葫芦"""
    m=Module();T=7;R_=lambda k:5.0-.46*k;b=1.5;sp=.5;Y=lambda k,o=0.:(k/T,0,b*(1-k/T)+o)
    ring(m,8,7.6,H_(-5),7.2,H_(.55),TRIM,STONE,0,spin=sp);ring(m,8,7.2,H_(.55),.1,H_(.60),TRIM,COPE,0,spin=sp);ring(m,8,6.2,H_(.55),6.0,H_(b),TRIM,STONE,0,spin=sp);ring(m,8,6.0,H_(b),.1,H_(b+.03),TRIM,COPE,0,spin=sp)
    for i in range(3):m.box(M(-1.5),M(1.5),H_(-.3),H_(.5*(i+1)),M(-8.9+i*.7),M(-5.8),TRIM,COPE,1,'flrt')
    ap=cos(pi/8)
    for k in range(T):
        r=R_(k);r1=R_(k+1);y0,y1=Y(k),Y(k+1);wt=(y1[0],0,y1[2]-1.15)
        ring(m,8,r,y0,r-.12,wt,WALL,0,0,spin=sp)
        for j in range(8):                                             # 角柱
            a=(j+.5)*pi/4;c,s=cos(a),sin(a);q=lambda rr,t,yy:P(M(c*rr-s*t),yy,M(s*rr+c*t));[m.quad(q(r+.04,-.22,y0),q(r+.04,.22,y0),q(r-.08,.22,wt),q(r-.08,-.22,wt),(c,0,s),TRIM,COPE,1)]
            a=j*pi/4;c,s=cos(a),sin(a);d=r*ap;W=lambda t,yy,o:P(M(c*(d+o)-s*t),yy,M(s*(d+o)+c*t));h=lambda t:(y0[0],0,y0[2]+t)   # 每面：拱门或佛龛
            if (j+k)%2==0:
                w=.62-.03*k;m.quad(W(-w,h(.25),.03),W(w,h(.25),.03),W(w,h(1.7),.0),W(-w,h(1.7),.0),(c,0,s),TRIM,BLACK,0)
                for i in range(6):p,u=pi*i/6,pi*(i+1)/6;m.tri([W(cos(p)*w,h(1.7+sin(p)*w),.02),W(cos(u)*w,h(1.7+sin(u)*w),.02),W(0,h(1.7),.02)],(c,0,s),TRIM,BLACK,0);m.quad(W(cos(p)*w,h(1.7+sin(p)*w),.10),W(cos(u)*w,h(1.7+sin(u)*w),.10),W(cos(u)*(w+.2),h(1.7+sin(u)*(w+.2)),.10),W(cos(p)*(w+.2),h(1.7+sin(p)*(w+.2)),.10),(c,0,s),TRIM,COPE,1)
                for e in(-1,1):l,u=sorted((e*w,e*(w+.2)));m.quad(W(l,h(.25),.12),W(u,h(.25),.12),W(u,h(1.7),.10),W(l,h(1.7),.10),(c,0,s),TRIM,COPE,1)
            else:m.quad(W(-.42,h(.9),.02),W(.42,h(.9),.02),W(.42,h(2.0),.0),W(-.42,h(2.0),.0),(c,0,s),TRIM,LEAD,1);m.quad(W(-.16,h(1.0),.10),W(.16,h(1.0),.10),W(.13,h(1.75),.08),W(-.13,h(1.75),.08),(c,0,s),TRIM,COPE,2)
        for i,(o,h_) in enumerate(((.18,0),(.42,.26),(.72,.52))):ring(m,8,r+o-.12,(wt[0],0,wt[2]+h_),r+o,(wt[0],0,wt[2]+h_+.26),TRIM,(COPE,STONE,COPE)[i],0 if i==2 else 1,spin=sp);ring(m,8,r+o-.34,(wt[0],0,wt[2]+h_),r+o-.12,(wt[0],0,wt[2]+h_+.01),TRIM,STONE,1,spin=sp,ao=.5)
        ring(m,8,r+1.25,(wt[0],0,wt[2]+.80),r+1.25,(wt[0],0,wt[2]+.96),TRIM,GREY,0,spin=sp);ring(m,8,r+.55,(wt[0],0,wt[2]+.78),r+1.25,(wt[0],0,wt[2]+.80),TRIM,COPE,1,spin=sp,ao=.5);ring(m,8,r+1.25,(wt[0],0,wt[2]+.96),r1+.05,(y1[0],0,y1[2]+.42),ROOF,0,0,spin=sp)
        for j in range(8):                                             # 戗脊翘角，挂铃
            a=(j+.5)*pi/4;c,s=cos(a),sin(a);q=lambda rr,t,h_:P(M(c*rr-s*t),(wt[0],0,wt[2]+h_),M(s*rr+c*t))
            for t in(-1,1):m.quad(q(r+1.25,t*.09,.94),q(r1+.05,t*.09,1.50),q(r1+.05,0,1.80),q(r+1.55,0,1.42),(-s*t,.5,c*t),TRIM,GREY,1)
            m.box(M(c*(r+1.32)-.07),M(c*(r+1.32)+.07),(wt[0],0,wt[2]+.46),(wt[0],0,wt[2]+.72),M(s*(r+1.32)-.07),M(s*(r+1.32)+.07),TRIM,GOLD,2,'fblr')
            if k:                                                      # 平座石栏
                a2=(j+1.5)*pi/4;p=lambda h_,rr=r+.62:(P(M(cos(a)*rr),(y0[0],0,y0[2]+h_),M(sin(a)*rr)),P(M(cos(a2)*rr),(y0[0],0,y0[2]+h_),M(sin(a2)*rr)));(A,B),(C,D)=p(.42),p(.98);nn=(cos((a+a2)/2),0,sin((a+a2)/2));m.quad(A,B,D,C,nn,TRIM,COPE,1);m.quad(B,A,C,D,tuple(-t for t in nn),TRIM,COPE,2,None,.7)
    r=R_(T)+.1;ring(m,8,r,(1,0,.1),.5,(1,.45,0),ROOF,0,0,spin=sp)
    for y0,a,y1,b_ in((.40,.55,.50,.75),(.50,.75,.60,.75),(.60,.75,.66,.30),(.66,.30,.72,.55),(.72,.55,.80,.48),(.80,.48,.84,.16),(.84,.16,.90,.28),(.90,.28,1.,.03)):ring(m,8,a,(1,y0,0),b_,(1,y1,0),TRIM,GOLD,0)
    return m
def chenglou(n,f,v):
    """城门楼：条石台子开一孔券门，垛口；台上五开间、两重檐的楼"""
    m=Module();b=6.6;W,D=9.6,4.6;A=2.1
    def wall(sd,z):
        for i in range(13):                                             # 正背两面，中间留门洞
            x0,x1=-W+2*W*i/13,-W+2*W*(i+1)/13;h=lambda x:0 if abs(x)>=A else 3.1+(A*A-x*x)**.5*.95
            m.quad(P(M(x0),H_(max(-4 if h(x0)==0 else 0,h(x0))),M(z*1.04 if h(x0)==0 else z)),P(M(x1),H_(max(-4 if h(x1)==0 else 0,h(x1))),M(z*1.04 if h(x1)==0 else z)),P(M(x1),H_(b),M(z)),P(M(x0),H_(b),M(z)),(0,0,sd),WALL,0,0,None,(.8,.8,1,1))
        for i in range(8):p,q=pi*i/8,pi*(i+1)/8;y=lambda t,rr:H_(3.1+sin(t)*rr);m.quad(P(M(cos(p)*A),y(p,A),M(z+sd*.06)),P(M(cos(q)*A),y(q,A),M(z+sd*.06)),P(M(cos(q)*(A+.5)),y(q,A+.5),M(z+sd*.06)),P(M(cos(p)*(A+.5)),y(p,A+.5),M(z+sd*.06)),(0,0,sd),TRIM,COPE,0)
        for x in(-1,1):a,c=sorted((x*A,x*(A+.5)));m.box(M(a),M(c),H_(-1),H_(3.1),M(min(z,z+sd*.07)),M(max(z,z+sd*.07)),TRIM,COPE,0,'fb')
    wall(-1,-D);wall(1,D)
    for x in(-1,1):m.quad(P(M(x*W*1.02),H_(-4),M(-D)),P(M(x*W*1.02),H_(-4),M(D)),P(M(x*W),H_(b),M(D)),P(M(x*W),H_(b),M(-D)),(x,0,0),WALL,0,0);m.quad(P(M(x*A),H_(-1),M(-D)),P(M(x*A),H_(-1),M(D)),P(M(x*A),H_(3.1),M(D)),P(M(x*A),H_(3.1),M(-D)),(-x,0,0),TRIM,STONE,0,None,.5);m.quad(P(M(x*A),H_(3.1),M(-D)),P(M(x*A),H_(3.1),M(D)),P(M(0),H_(3.1+A),M(D)),P(M(0),H_(3.1+A),M(-D)),(-x*.5,-.8,0),TRIM,STONE,0,None,.4);m.box(M(min(x*A,x*.12)),M(max(x*A,x*.12)),H_(0),H_(4.6),M(-1.2),M(-1.05),TRIM,RED,0,'f')
    m.quad(P(M(-W),H_(b),M(-D)),P(M(W),H_(b),M(-D)),P(M(W),H_(b),M(D)),P(M(-W),H_(b),M(D)),(0,1,0),TRIM,COPE,0)
    m.box(M(-2.),M(2.),H_(5.55),H_(6.3),M(-D-.14),M(-D-.02),TRIM,COPE,1,'flrtd');[m.box(M(-1.5+i*1.1),M(-.7+i*1.1),H_(5.66),H_(6.18),M(-D-.17),M(-D-.14),TRIM,BLACK,2,'f') for i in range(3)]
    m.box(M(-W-.12),M(W+.12),H_(b-.18),H_(b+.04),M(-D-.12),M(D+.12),TRIM,COPE,1,'fblr')
    for i in range(16):
        x=-W+.6+i*(2*W-1.2)/15
        for z in(-D+.2,D-.2):m.box(M(x-.42),M(x+.42),H_(b),H_(b+1.15),M(z-.22),M(z+.22),WALL,0,0,'fblrt')
    for i in range(6):
        for x in(-W+.2,W-.2):z=-D+.9+i*1.5;m.box(M(x-.22),M(x+.22),H_(b),H_(b+1.15),M(z-.42),M(z+.42),WALL,0,0,'fblrt')
    # 楼：宽 13、深 5.6，用比例写，方便借翘檐
    s=.68;sz=.62;lo=(.60,0,b*.4);mid=(.78,0,0);box=lambda k,y0,y1,mat,aux,rk:[m.quad(P(M(a*k*W),y0,M(q*k*D)),P(M(c*k*W),y0,M(d*k*D)),P(M(c*k*W),y1,M(d*k*D)),P(M(a*k*W),y1,M(q*k*D)),nn,mat,aux,rk) for a,q,c,d,nn in((-1,-1,1,-1,(0,0,-1)),(1,-1,1,1,(1,0,0)),(1,1,-1,1,(0,0,1)),(-1,1,-1,-1,(-1,0,0)))]
    h1,h2,h3=b+3.4,b+6.4,b+9.6;box(.62,H_(b),H_(h1),TRIM,RED,0);box(.46,H_(h1),H_(h2),TRIM,RED,0)
    for k,y0,y1,N in((.62,b,h1,5),(.46,h1+1.1,h2,5)):
        for i in range(N+1):
            x=-k*W+2*k*W*i/N
            for z in(-1,1):m.box(M(x-.16),M(x+.16),H_(y0),H_(y1),M(z*(k*D+.55)-.16),M(z*(k*D+.55)+.16),TRIM,RED,1,'fblr')
            if i<N:lattice(m,M(x+.35),M(x+2*k*W/N-.35),H_(y0+.35),H_(y1-.75),M(-k*D-.04),GREEN,5,4)
    def eave(k0,k1,y0,y1,o,up):
        for a,q,c,d,nn in((-1,-1,1,-1,(0,.8,-.6)),(1,-1,1,1,(.6,.8,0)),(1,1,-1,1,(0,.8,.6)),(-1,1,-1,-1,(-.6,.8,0))):
            N=10
            def pt(t,e):
                u=2*t-1;x,z=a+(c-a)*t,q+(d-q)*t;return P(M(x*(k0*W+o if e==0 else k1*W)),H_(y0+up*abs(u)**3 if e==0 else y1),M(z*(k0*D+o if e==0 else k1*D)))
            dn=lambda p,h:P(p.x,(0,0,p.y[2]-h),p.z)
            for i in range(N):
                A_,B_,C_,D_=pt(i/N,0),pt((i+1)/N,0),pt((i+1)/N,1),pt(i/N,1);m.quad(A_,B_,C_,D_,nn,ROOF,0,0);m.quad(dn(A_,.24),dn(B_,.24),B_,A_,(nn[0],0,nn[2]),TRIM,GREEN,1);m.quad(dn(A_,.24),dn(B_,.24),dn(C_,.5),dn(D_,.5),(0,-1,0),TRIM,RED,1,None,.5)
                for e in(.25,.75):
                    t=(i+e)/N;E,F_=pt(t,0),pt(t,1);sh=(lambda p,j,h:P((0,p.x[1]+j),(0,0,p.y[2]+h),p.z)) if nn[2] else (lambda p,j,h:P(p.x,(0,0,p.y[2]+h),(0,p.z[1]+j)))
                    for j in(-1,1):m.quad(sh(E,j*.09,0),sh(E,0,.10),sh(F_,0,.10),sh(F_,j*.09,0),nn,ROOF,1,1)
            A_,B_=pt(0,0),pt(0,1);[m.quad(P((0,A_.x[1]+j*.1),A_.y,A_.z),P((0,B_.x[1]+j*.1),B_.y,B_.z),P(B_.x,(0,0,B_.y[2]+.32),B_.z),P(A_.x,(0,0,A_.y[2]+.42),A_.z),(j*.6,.6,nn[2]*.5),TRIM,GREY,1) for j in(-1,1)]
    eave(.62,.46,h1-.15,h1+1.25,1.7,.75);eave(.46,.30,h2-.15,h2+1.15,1.7,.85);gx=.33*W
    for q in(-1,1):
        m.quad(P(M(-gx-.3),H_(h2+1.05),M(q*.30*D)),P(M(gx+.3),H_(h2+1.05),M(q*.30*D)),P(M(gx+.3),H_(h3),M(0)),P(M(-gx-.3),H_(h3),M(0)),(0,.7,q*.7),ROOF,0,0);ribs(m,q,M(-gx-.3),M(gx+.3),18,H_(h2+1.05),H_(h3),M(q*.30*D),M(0),None,0,1);m.tri([P(M(q*gx),H_(h2+1.),M(-.30*D)),P(M(q*gx),H_(h2+1.),M(.30*D)),P(M(q*gx),H_(h3-.1),M(0))],(q,0,0),TRIM,RED,0)
        for s_ in(-1,1):m.quad(P(M(q*(gx+.34)),H_(h2+.8),M(s_*.30*D)),P(M(q*(gx+.34)),H_(h2+1.12),M(s_*.30*D)),P(M(q*(gx+.34)),H_(h3+.05),M(0)),P(M(q*(gx+.34)),H_(h3-.35),M(0)),(q,0,0),TRIM,GOLD,1)
    wing(m,M(-gx-.4),M(gx+.4),H_(h3),.55,.22,.8,LIME,GREY,0,8,.0)
    for q in(-1,1):m.box(M(q*(gx+.25)-.2),M(q*(gx+.25)+.2),H_(h3+.8),H_(h3+2.0),M(-.12),M(.12),TRIM,GREEN,1,'fblrt')
    m.box(M(-1.3),M(1.3),H_(h1+1.35),H_(h1+2.15),M(-.46*D-.95),M(-.46*D-.80),TRIM,BLUE,1,'flrtd');[m.box(M(-.95+i*.7),M(-.35+i*.7),H_(h1+1.48),H_(h1+2.02),M(-.46*D-.98),M(-.46*D-.95),TRIM,GOLD,2,'f') for i in range(3)]
    for x in(-3.6,-1.3,1.3,3.6):red(m,M(x),H_(h1-.9),M(-.62*D-1.0),1.3)
    return m
def chengqiang(n,f,v):
    """城墙一段：条石脚、砖身、垛口。w 是长"""
    m=Module();b=5.4;k=n*2
    for z,c in((-1,1.9),(1,1.6)):m.quad(P(-1,H_(-4),M(z*(c+.55))),P(1,H_(-4),M(z*(c+.55))),P(1,H_(b),M(z*c)),P(-1,H_(b),M(z*c)),(0,.05,z),WALL,0,0,None,(.75,.75,1,1));m.quad(P(-1,H_(0),M(z*(c+.40))),P(1,H_(0),M(z*(c+.40))),P(1,H_(1.3),M(z*(c+.25))),P(-1,H_(1.3),M(z*(c+.25))),(0,.05,z),TRIM,STONE,1);m.box(-1,1,H_(b-.16),H_(b+.03),M(min(z*c,z*(c+.12))),M(max(z*c,z*(c+.12))),TRIM,COPE,1,'fbtd')
    m.quad(P(-1,H_(b),M(-1.9)),P(1,H_(b),M(-1.9)),P(1,H_(b),M(1.6)),P(-1,H_(b),M(1.6)),(0,1,0),TRIM,COPE,0)
    for x in(-1,1):m.quad(P(x,H_(-4),M(-2.3)),P(x,H_(-4),M(2.)),P(x,H_(b),M(1.6)),P(x,H_(b),M(-1.9)),(x,0,0),WALL,0,0)
    for i in range(k*2):x=-1+(i+.5)/k;m.box((x*.99,-.40),(x*.99,.40),H_(b),H_(b+1.1),M(-1.9),M(-1.5),WALL,0,0,'fblrt')
    return m
def pailou(n,f,v):
    """石牌坊：四柱三间，抱鼓石，三座小檐"""
    m=Module();X=(-4.6,-2.1,2.1,4.6)
    for x in X:
        h=7.2 if abs(x)<3 else 5.0;m.box(M(x-.30),M(x+.30),H_(-1),H_(h),M(-.30),M(.30),TRIM,STONE,0,'fblrt');m.box(M(x-.42),M(x+.42),H_(-.4),H_(.5),M(-1.15),M(1.15),TRIM,COPE,0,'fblrt')
        for z in(-1,1):cone_=[(.5,1.0),(1.2,.72),(1.9,.42)];[m.box(M(x-.20),M(x+.20),H_(a),H_(a+.7),M(min(z*.3,z*(.3+d))),M(max(z*.3,z*(.3+d))),TRIM,COPE,1,'fblrt') for a,d in cone_]
    for x0,x1,ys in((-2.1,2.1,((5.1,5.6),(6.3,6.9))),(-4.6,-2.1,((3.5,3.95),(4.5,5.0))),(2.1,4.6,((3.5,3.95),(4.5,5.0)))):
        for a,b in ys:m.box(M(x0),M(x1),H_(a),H_(b),M(-.26),M(.26),TRIM,STONE,0,'fbtd')
        a,b=ys[0][1],ys[1][0];m.box(M(x0+.3),M(x1-.3),H_(a),H_(b),M(-.10),M(.10),TRIM,COPE,0,'fb')
        k=3 if x1-x0>3 else 2;[m.box(M((x0+x1)/2-(k-1)*.45+i*.9-.28),M((x0+x1)/2-(k-1)*.45+i*.9+.28),H_(a+.10),H_(b-.10),M(-.13),M(-.10),TRIM,RED,1,'f') for i in range(k)]
        t=ys[1][1]
        for z in(-1,1):
            m.quad(P(M(x0-.7),H_(t+.15),M(z*1.0)),P(M(x1+.7),H_(t+.15),M(z*1.0)),P(M(x1+.5),H_(t+1.0),M(0)),P(M(x0-.5),H_(t+1.0),M(0)),(0,.8,z*.6),ROOF,0,0);m.quad(P(M(x0-.7),H_(t),M(z*1.0)),P(M(x1+.7),H_(t),M(z*1.0)),P(M(x1+.7),H_(t+.15),M(z*1.0)),P(M(x0-.7),H_(t+.15),M(z*1.0)),(0,0,z),TRIM,GREY,1);m.quad(P(M(x0-.7),H_(t),M(z*1.0)),P(M(x1+.7),H_(t),M(z*1.0)),P(M(x1+.3),H_(t),M(0)),P(M(x0-.3),H_(t),M(0)),(0,-1,0),TRIM,STONE,1,None,.5)
            for i in range(12):x=x0-.6+i*(x1-x0+1.2)/11;m.quad(P(M(x-.07),H_(t+.16),M(z)),P(M(x+.07),H_(t+.16),M(z)),P(M(x+.05),H_(t+1.08),M(0)),P(M(x-.05),H_(t+1.08),M(0)),(0,.8,z*.6),ROOF,1,2)
        wing(m,M(x0-.6),M(x1+.6),H_(t+.95),.26,.12,.45,COPE,GREY,1,6)
    return m
def hbits(n,f,v):
    """街上的零碎，全用米。0 石狮 1 香炉 2 椰子堆 3 鱼露缸 4 红灯笼杆 5 土地庙 6 晒鱼的竹匾 7 茶摊凉棚 8 龙舟架 9 晾网 10 水缸和瓦罐 11 风帆布晾着 12 石井 13 竹轿"""
    m=Module();r=Random(v*23+1);B=lambda x0,x1,y0,y1,z0,z1,c,rk=1,s='fblrt':m.box(M(x0),M(x1),H_(y0),H_(y1),M(z0),M(z1),TRIM,c,rk,s);C=lambda x,z,y0,a,y1,b,c,rk=1,k=8:cone(m,x,z,y0,a,a,y1,b,b,TRIM,c,rk,k)
    if v==0:
        B(-.55,.55,-.3,.9,-.8,.8,STONE,0);B(-.46,.46,.9,1.05,-.68,.68,COPE,1);C(0,.18,1.05,.42,1.75,.30,COPE,0);C(0,-.20,1.55,.34,2.05,.36,COPE,0);C(0,-.20,2.05,.36,2.35,.16,COPE,0);B(-.18,.18,1.62,1.88,-.66,-.40,COPE,1)
        for x in(-.26,.26):B(x-.10,x+.10,1.05,1.65,-.52,-.30,COPE,1);B(x-.08,x+.08,2.2,2.42,-.28,-.10,COPE,2)
    if v==1:
        B(-.75,.75,-.3,.35,-.55,.55,STONE,0)
        for x,z in((-.45,-.3),(.45,-.3),(0,.38)):bar(m,(x,.35,z),(x*.85,.85,z*.85),.13,.13,LEAD,1)
        C(0,0,.8,.48,1.35,.62,LEAD,0,10);C(0,0,1.35,.68,1.45,.68,GOLD,1,10);[bar(m,(r.uniform(-.35,.35),1.4,r.uniform(-.3,.3)),(r.uniform(-.4,.4),2.0,r.uniform(-.3,.3)),.03,.03,RED,2) for _ in range(9)]
    if v==2:
        for k,(q,h) in enumerate(((5,.16),(4,.42),(3,.66),(1,.88))):
            for i in range(q*q if q<5 else 20):a=r.uniform(0,6.28);d=r.uniform(0,.23*q);x,z=cos(a)*d,sin(a)*d;c=GREEN if r.random()<.6 else BROWN;C(x,z,h-.16,.09,h,.17,c,1 if q>2 else 0,6);C(x,z,h,.17,h+.15,.05,c,1,6)
    if v in(3,10):
        for i in range(3):
            for j in range(3 if v==3 else 2):
                x,z=-1.15+i*1.15,-.6+j*1.1;s=r.uniform(.85,1.05);c=BROWN if v==3 else r.choice((BROWN,BLUE,LEAD));C(x,z,0,.27*s,.55*s,.46*s,c,0);C(x,z,.55*s,.46*s,.95*s,.36*s,c,0)
                if v==3:C(x,z,.92*s,.52*s,1.22*s,.06,STRAW,0)
                else:C(x,z,.95*s,.38*s,1.0*s,.38*s,BLACK,1)
    if v==4:
        B(-.09,.09,-.3,4.2,-.09,.09,RED,0);B(-.22,.22,-.2,.35,-.22,.22,STONE,0);B(-.95,.95,3.85,3.97,-.06,.06,WOOD,0);B(-.06,.06,4.2,4.45,-.06,.06,GOLD,1)
        for x in(-.8,.8):red(m,M(x),H_(3.35),M(0),1.15)
    if v==5:
        B(-1.0,1.0,-.3,.4,-.9,.9,STONE,0);m.box(M(-.8),M(.8),H_(.4),H_(1.7),M(-.6),M(.7),WALL,0,0,'fblr');B(-.40,.40,.45,1.35,-.64,-.60,BLACK,1,'f');B(-.62,-.46,.6,1.4,-.63,-.6,RED,1,'f');B(.46,.62,.6,1.4,-.63,-.6,RED,1,'f')
        for z in(-1,1):m.quad(P(M(-1.05),H_(1.62),M(z*1.0+.05)),P(M(1.05),H_(1.62),M(z*1.0+.05)),P(M(1.05),H_(2.4),M(.05)),P(M(-1.05),H_(2.4),M(.05)),(0,.8,z*.6),ROOF,0,0)
        for x in(-1,1):m.tri([P(M(x*.8),H_(1.7),M(-.6)),P(M(x*.8),H_(1.7),M(.7)),P(M(x*.8),H_(2.32),M(.05))],(x,0,0),WALL,0,0)
        wing(m,M(-1.),M(1.),H_(2.36),.16,.09,.4,RED,GREY,1,6);B(-.2,.2,.4,.62,-.92,-.7,LEAD,1)
    if v==6:
        for i in range(3):
            for j in range(2):
                x,z=-1.7+i*1.7,-.8+j*1.6;[bar(m,(x+a,0,z+b),(x+a*.8,.62,z+b*.8),.05,.05,STRAW,1) for a,b in((-.5,-.4),(.5,-.4),(-.5,.4),(.5,.4))];C(x,z,.62,.70,.70,.74,STRAW,0,12);C(x,z,.695,.66,.70,.01,r.choice((LEAD,COPE,BROWN,RED)),1,10)
    if v==7:
        for x in(-1.9,1.9):
            for z,h in((-1.3,2.3),(1.3,2.8)):bar(m,(x,-.3,z),(x,h,z),.10,.10,OAK,0)
        for k in(0,1):m.quad(P(M(-2.3),H_(2.2+.02*k),M(-1.8)),P(M(2.3),H_(2.2+.02*k),M(-1.8)),P(M(2.3),H_(2.9+.02*k),M(1.7)),P(M(-2.3),H_(2.9+.02*k),M(1.7)),(0,1 if k else -1,-.2),ROOF,0,0,None,1. if k else .5)
        B(-1.5,.3,.0,.95,.4,1.0,OAK,0);[C(-1.3+i*.35,.7,.95,.09,1.15,.11,LIME if i%2 else BLUE,2,6) for i in range(5)]
        for x,z in((-1.0,-.8),(1.0,-.6)):
            B(x-.45,x+.45,.66,.74,z-.45,z+.45,OAK,0);B(x-.06,x+.06,0,.66,z-.06,z+.06,WOOD,1)
            for a,b in((-.8,0),(.8,0)):B(x+a-.16,x+a+.16,0,.42,z+b-.16,z+b+.16,BROWN,1)
        red(m,M(-1.9),H_(1.75),M(-1.75),.9)
    if v==8:
        for x in(-3.2,0,3.2):bar(m,(x,0,-.7),(x,.8,.0),.12,.12,OAK,1);bar(m,(x,0,.7),(x,.8,.0),.12,.12,OAK,1)
        L=[(-6.6,1.55,.10),(-5.4,1.05,.42),(-3,.85,.58),(0,.80,.62),(3,.85,.58),(5.4,1.05,.42),(6.6,1.55,.10)]
        for (a,h,w),(b,g,q) in zip(L,L[1:]):
            for s in(-1,1):m.quad(P(M(a),H_(h),M(0)),P(M(b),H_(g),M(0)),P(M(b),H_(g+.50),M(s*q)),P(M(a),H_(h+.50),M(s*w)),(0,-.2,s),TRIM,RED,0);m.quad(P(M(a),H_(h+.42),M(s*w*1.02)),P(M(b),H_(g+.42),M(s*q*1.02)),P(M(b),H_(g+.52),M(s*q*1.04)),P(M(a),H_(h+.52),M(s*w*1.04)),(0,0,s),TRIM,GOLD,1);m.quad(P(M(a),H_(h+.45),M(s*w)),P(M(b),H_(g+.45),M(s*q)),P(M(b),H_(g+.18),M(0)),P(M(a),H_(h+.18),M(0)),(0,1,-s*.4),TRIM,OAK,1)
        B(6.5,7.3,1.75,2.25,-.16,.16,GREEN,0);B(7.1,7.7,1.7,1.95,-.12,.12,GOLD,1);[bar(m,(6.7,2.2,s*.08),(6.3,2.8,s*.22),.05,.05,GOLD,1) for s in(-1,1)];bar(m,(-6.5,1.9,0),(-7.2,2.7,0),.12,.20,GREEN,1)
    if v==9:
        for x in(-3.,0,3.):bar(m,(x,-.3,0),(x,2.7,0),.10,.10,OAK,0)
        bar(m,(-3.2,2.6,0),(3.2,2.6,0),.07,.07,STRAW,0)
        for i in range(34):
            x=-3+i*6/33;h=.45+.5*abs(sin(x*1.05));w=.35+.22*cos(x*2.)
            for s in(-1,1):bar(m,(x,2.6,0),(x+.06*sin(i*1.7),h,s*w),.035,.035,STRAW if i%3 else OAK,1)
        for k in(.33,.62):
            for s in(-1,1):bar(m,(-3,2.6-1.8*k,s*.4*k),(3,2.6-1.8*k,s*.4*k),.03,.03,STRAW,2)
    if v==11:
        for x in(-2.4,2.4):bar(m,(x,-.3,0),(x*.98,3.8,0),.13,.13,OAK,0)
        bar(m,(-2.6,3.7,0),(2.6,3.7,0),.10,.10,OAK,0)
        for i in range(5):
            y0,y1=.5+i*.64,.5+(i+1)*.64
            for s in(-1,1):m.quad(P(M(-2.1),H_(y0),M(.10*(i%2))),P(M(2.1),H_(y0),M(.10*(i%2))),P(M(2.1),H_(y1),M(.10*((i+1)%2))),P(M(-2.1),H_(y1),M(.10*((i+1)%2))),(0,0,s),TRIM,CANVAS,0 if s<0 else 1)
            bar(m,(-2.25,y0,0),(2.25,y0,0),.07,.07,STRAW,1)
    if v==12:
        C(0,0,-.3,.95,.65,.85,STONE,0,8);C(0,0,.65,.85,.68,.62,COPE,0,8);C(0,0,.66,.60,.30,.60,BLACK,1,8)
        for x in(-1.15,1.15):B(x-.12,x+.12,-.3,2.0,-.12,.12,COPE,0)
        bar(m,(-1.3,1.85,0),(1.3,1.85,0),.13,.13,OAK,0);B(-.16,.16,1.0,1.3,-.16,.16,OAK,1);bar(m,(0,1.3,0),(0,1.85,0),.04,.04,STRAW,1)
    if v==13:
        B(-.55,.55,.35,1.75,-.6,.6,GREEN,0);B(-.65,.65,1.75,1.85,-.7,.7,GOLD,1);C(0,0,1.85,.5,2.15,.05,GREEN,1,6);B(-.4,.4,.9,1.6,-.63,-.6,BLACK,1,'f')
        for x in(-.62,.62):bar(m,(x,.85,-2.2),(x,.85,2.2),.08,.08,OAK,0)
    return m
FORMS.update({'cuo':(cuo,8,(3,5),(1,2)),'chuan':(chuan,3,(2,),(1,)),'danjia':(danjia,3,(2,),(1,)),'miao':(miao,2,(5,),(1,)),'ta':(ta,1,(2,),(1,)),'chenglou':(chenglou,1,(2,),(1,)),'chengqiang':(chengqiang,1,(4,),(1,)),'pailou':(pailou,1,(2,),(1,)),'hbits':(hbits,14,(2,),(1,))})
# ---------- 船长自己的宅子：院墙、门楼、凉亭、望海楼 ----------
def yuanqiang(n,f,v):
    """白粉院墙一段，灰瓦压顶，当中一扇漏窗。w 是长"""
    m=Module()
    for z in(-1,1):
        m.quad(P(-1,H_(-1.5),M(z*.30)),P(1,H_(-1.5),M(z*.30)),P(1,H_(.5),M(z*.27)),P(-1,H_(.5),M(z*.27)),(0,.1,z),TRIM,STONE,0);m.quad(P(-1,H_(.5),M(z*.20)),P(1,H_(.5),M(z*.20)),P(1,H_(2.1),M(z*.20)),P(-1,H_(2.1),M(z*.20)),(0,0,z),WALL,0,0)
        m.quad(P(-1,H_(2.05),M(z*.62)),P(1,H_(2.05),M(z*.62)),P(1,H_(2.52),M(0)),P(-1,H_(2.52),M(0)),(0,.8,z*.6),ROOF,0,0);m.quad(P(-1,H_(1.94),M(z*.62)),P(1,H_(1.94),M(z*.62)),P(1,H_(2.05),M(z*.62)),P(-1,H_(2.05),M(z*.62)),(0,0,z),TRIM,BLACK,1)
        for i in range(n*3):x=-1+(i+.5)*2/(n*3);m.quad(P((x,-.06),H_(2.07),M(z*.62)),P((x,.06),H_(2.07),M(z*.62)),P((x,.05),H_(2.58),M(0)),P((x,-.05),H_(2.58),M(0)),(0,.8,z*.6),ROOF,1,2)
    m.box(-1,1,H_(2.5),H_(2.68),M(-.11),M(.11),TRIM,BLACK,1,'fblrt');lattice(m,M(-.55),M(.55),H_(1.0),H_(1.75),M(-.22),COPE,5,4,1);return m
def menlou(n,f,v):
    """宅门：两堵砖垛，红漆大门开着，翘脊门楼，一对灯笼，门前三级石阶"""
    m=Module()
    for x in(-1,1):a,b=sorted((x*1.35,x*2.25));m.box(M(a),M(b),H_(-1),H_(3.5),M(-.55),M(.55),WALL,0,0,'fblr');m.box(M(a-.06),M(b+.06),H_(-.5),H_(.55),M(-.62),M(.62),TRIM,STONE,0,'fblrt');a,b=sorted((x*1.3,x*1.42));m.box(M(a),M(b),H_(.3),H_(2.9),M(-.1),M(1.25),TRIM,RED,0,'fblrt')
    m.box(M(-2.3),M(2.3),H_(2.95),H_(3.5),M(-.5),M(.5),TRIM,WOOD,0,'fbd');m.box(M(-.95),M(.95),H_(3.0),H_(3.42),M(-.58),M(-.5),TRIM,BLACK,1,'f');[m.box(M(-.55+i*.62),M(-.07+i*.62),H_(3.08),H_(3.34),M(-.61),M(-.58),TRIM,GOLD,2,'f') for i in range(2)]
    for i in range(3):m.box(M(-1.5),M(1.5),H_(-.6),H_(.3-.1*i),M(-.6-.35*i),M(.6),TRIM,COPE,1,'flrt')
    for z in(-1,1):m.quad(P(M(-2.9),H_(3.5),M(z*1.35)),P(M(2.9),H_(3.5),M(z*1.35)),P(M(2.7),H_(4.75),M(0)),P(M(-2.7),H_(4.75),M(0)),(0,.8,z*.6),ROOF,0,0);m.quad(P(M(-2.9),H_(3.32),M(z*1.35)),P(M(2.9),H_(3.32),M(z*1.35)),P(M(2.9),H_(3.5),M(z*1.35)),P(M(-2.9),H_(3.5),M(z*1.35)),(0,0,z),TRIM,WOOD,1);m.quad(P(M(-2.9),H_(3.32),M(z*1.35)),P(M(2.9),H_(3.32),M(z*1.35)),P(M(2.3),H_(3.5),M(z*.5)),P(M(-2.3),H_(3.5),M(z*.5)),(0,-1,0),TRIM,OAK,1,None,.5);ribs(m,z,M(-2.85),M(2.85),12,H_(3.5),H_(4.75),M(z*1.35),M(0),None,0)
    for x in(-1,1):m.tri([P(M(x*2.3),H_(3.5),M(-.9)),P(M(x*2.3),H_(3.5),M(.9)),P(M(x*2.3),H_(4.6),M(0))],(x,0,0),WALL,0,0)
    wing(m,M(-2.75),M(2.75),H_(4.70),.32,.14,.16,LIME,BLACK,0,8,.18)
    for x in(-1.75,1.75):red(m,M(x),H_(2.75),M(-1.),1.15)
    return m
def pavilion(m,s,y0,wt,col=RED,N=3,rail=True):
    """一层敞廊：红柱、花格、栏杆。s 半宽的比例；y0 楼面，wt 檐下"""
    for a,q,c,d,nn in((-s,-s,s,-s,(0,0,-1)),(s,-s,s,s,(1,0,0)),(s,s,-s,s,(0,0,1)),(-s,s,-s,-s,(-1,0,0))):
        o=lambda t,e,yy,g:P((a+(c-a)*t,(c-a)/(2*s)*e+nn[0]*g),yy,(q+(d-q)*t,(d-q)/(2*s)*e+nn[2]*g));R=lambda t0,e0,t1,e1,ya,yb,g,aux,rk=1:m.quad(o(t0,e0,ya,g),o(t1,e1,ya,g),o(t1,e1,yb,g),o(t0,e0,yb,g),nn,TRIM,aux,rk)
        for i in range(N+1):R(i/N,-.15,i/N,.15,y0,wt,.05,col,0)
        h=lambda y,e:(y[0],y[1],y[2]+e);R(0,0,1,0,h(wt,-.38),wt,.08,col,0)
        if rail:
            for e in(.35,.85):R(0,0,1,0,h(y0,e),h(y0,e+.10),.06,col)
            for i in range(N*5+1):R(i/(N*5),-.03,i/(N*5),.03,h(y0,.35),h(y0,.95),.04,col,2)
def ting(n,f,v):
    """四角凉亭：石台、红柱、翘角绿瓦顶，里头一张石桌"""
    m=Module();m.box((-1,-.5),(1,.5),H_(-1.2),H_(.4),(-1,-.5),(1,.5),TRIM,STONE,0,'fblrt');pavilion(m,.92,H_(.4),(1,0,-.1),RED,2,True)
    flared(m,(.92,.02),(1,0,-.12),(1,1,0),1.15,.75,0,8,GREEN);cone(m,0,0,.4,.5,.5,1.1,.5,.5,TRIM,COPE,1,8,cap=True)
    ring(m,8,.22,(1,.94,0),.30,(1,1,.25),TRIM,GOLD,0);ring(m,8,.30,(1,1,.25),.04,(1,1,.75),TRIM,GOLD,0)
    red(m,M(0),(1,0,-.55),M(0),1.);return m
def wanghai(n,f,v):
    """望海楼：三层楼阁，层层红柱回廊、翘角绿瓦，顶上看得见整片海湾"""
    m=Module();b=1.0;m.box((-1,-.9),(1,.9),H_(-3),H_(b),(-1,-.9),(1,.9),TRIM,STONE,0,'fblrt');Y=lambda t,e=0.:(t,0,b*(1-t)+e);S=(.86,.70,.54,.30)
    for k in range(3):
        s=S[k];y0,y1=Y(k/3),Y((k+1)/3);wt=(y1[0],0,y1[2]-.95);q=s*.74
        for a,c,d,e,nn in((-q,-q,q,-q,(0,0,-1)),(q,-q,q,q,(1,0,0)),(q,q,-q,q,(0,0,1)),(-q,q,-q,-q,(-1,0,0))):m.quad(P(a,y0,c),P(d,y0,e),P(d,y1,e),P(a,y1,c),nn,WALL,0,0,None,.8)
        for i in range(3):x=-q+2*q*i/3;lattice(m,(x,.25),(x+2*q/3,-.25),(y0[0],0,y0[2]+.5),(wt[0],0,wt[2]-.5),(-q,-.05),GREEN,4,4,1)
        pavilion(m,s,y0,wt,RED,3,True)
        if k<2:flared(m,(s,S[k+1]),(wt[0],0,wt[2]+.05),(y1[0],0,y1[2]+.15),1.5,.75,0,8,GREEN)
        for x in(-s,s):red(m,(x,0),(wt[0],0,wt[2]-.55),(-s,-.7),1.1)
    s=S[2];flared(m,(s,.34),(1,0,-.9),(1,.36,0),1.6,.9,0,8,GREEN);gx=(.48,.3)
    for z in(-1,1):m.quad(P((-gx[0],-gx[1]),(1,.34,0),(z*.34,z*.2)),P(gx,(1,.34,0),(z*.34,z*.2)),P(gx,(1,1,0),0),P((-gx[0],-gx[1]),(1,1,0),0),(0,.7,z*.7),ROOF,0,0);ribs(m,z,(-gx[0],-gx[1]),gx,12,(1,.34,0),(1,1,0),(z*.34,z*.2),0,None,0,1);m.tri([P((z*gx[0],z*.1),(1,.32,0),-.34),P((z*gx[0],z*.1),(1,.32,0),.34),P((z*gx[0],z*.1),(1,.96,0),0)],(z,0,0),TRIM,RED,0)
    wing(m,(-gx[0],-gx[1]),gx,(1,1,0),.46,.18,.8,LIME,GREEN,0,8,.24);return m
FORMS.update({'yuanqiang':(yuanqiang,1,(3,),(1,)),'menlou':(menlou,1,(2,),(1,)),'ting':(ting,1,(2,),(1,)),'wanghai':(wanghai,1,(2,),(1,))})
