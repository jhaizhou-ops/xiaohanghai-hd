"""大本营·南部非洲的房子：席棚、泥拱屋、夯土圆屋、粮囤、牛栏里的长角牛，和罗兹维石城那样一层层带花纹的石台、大围墙、圆锥石塔。"""
from kit import *
TAU=2*pi
A=lambda x,y,z:P((0,x),(0,0,y),(0,z))
def rim(a,d=0.,k=1.):return ((cos(a)*k,cos(a)*d),(sin(a)*k,sin(a)*d))
def ring(m,N,y0,y1,d0,d1,mat,aux=0,rk=0,k0=1.,k1=1.,ao=1.,a0=0.,a1=TAU,skip=None):
    """一圈墙或一圈坡：k 是半径的比例，d 再加几米"""
    for i in range(N):
        a,b=a0+(a1-a0)*i/N,a0+(a1-a0)*(i+1)/N
        if skip and skip((a+b)/2):continue
        c=lambda t,d,k,y:(lambda q:P(q[0],y,q[1]))(rim(t,d,k));flat=abs(d1-d0)+abs(k1-k0)*3>.3;n=lambda t:(cos(t),.75 if flat else 0,sin(t));A_=ao if isinstance(ao,tuple) else (ao,)*4
        m.quad(c(a,d0,k0,y0),c(b,d0,k0,y0),c(b,d1,k1,y1),c(a,d1,k1,y1),[n(a),n(b),n(b),n(a)],mat,aux,rk,None,A_)
def motif(m,N,y,h,kind,c0,c1,d=.02,rk=1,skip=None):
    """绕墙一圈的彩绘：0 三角 1 菱形 2 人字 3 方块"""
    for i in range(N):
        a,b=TAU*i/N,TAU*(i+1)/N;c=(a+b)/2
        if skip and skip(c):continue
        p=lambda t,u:(lambda q:P(q[0],up(y,h*u),q[1]))(rim(a+(b-a)*t,d));n=(cos(c),0,sin(c))
        if kind==0:m.tri([p(0,0),p(1,0),p(.5,1)],n,TRIM,c0,rk);m.tri([p(.5,.98),p(1,.12),p(1.45,.98)],n,TRIM,c1,rk) if c1 is not None else None
        if kind==1:m.quad(p(0,.5),p(.5,0),p(1,.5),p(.5,1),n,TRIM,c0,rk);m.quad(p(.28,.5),p(.5,.28),p(.72,.5),p(.5,.72),n,TRIM,c1 if c1 is not None else BLACK,rk+1 if rk<2 else 2)
        if kind==2:m.quad(p(0,0),p(.5,.55),p(.5,1),p(0,.45),n,TRIM,c0,rk);m.quad(p(.5,.55),p(1,0),p(1,.45),p(.5,1),n,TRIM,c0,rk)
        if kind==3:m.quad(p(0,0),p(.5,0),p(.5,.5),p(0,.5),n,TRIM,c0,rk);m.quad(p(.5,.5),p(1,.5),p(1,1),p(.5,1),n,TRIM,c0,rk)
DOOR=lambda a:abs((a+pi/2+pi)%TAU-pi)<.30
def cone_thatch(m,r,H=(1,0,0),out=.8,drop=.55,tiers=3,top=(1,1,0),N=20,cap=True):
    """茅草尖顶：一层压一层，檐口厚、草梢碎，尖上捆一把"""
    for j in range(tiers):                                          # 每层下沿都搭在下一层外头
        a,b=j/tiers,(j+1)/tiers;f=lambda t,e:(1,t,-drop*(1-t)+e);K=lambda t:1-t;D=lambda t,e:out*(1-t)+e
        ring(m,N,f(a,.16 if j else 0),f(b,.0),D(a,.12 if j else 0),D(b,0),ROOF,0,0,K(a),K(b))
        if j:ring(m,N,f(a,-.06),f(a,.16),D(a,.0),D(a,.12),TRIM,BROWN,1,K(a),K(a),.6)
    ring(m,N,(1,0,-drop-.26),(1,0,-drop),out-.10,out,TRIM,STRAW,0,1,1,.72);ring(m,N,(1,0,-drop-.26),(1,0,-.05),out-.10,0,TRIM,OAK,1,1,1,.42)
    for i in range(N*4):                                            # 草梢
        t=(i+r.random())/(N*4)*TAU;w=.05;h=r.uniform(.12,.34);q=lambda s,y,e:(lambda p:P(p[0],(1,0,-drop+y),p[1]))(rim(t+s,out+e));m.tri([q(-w,-.18,.02),q(w,-.18,.02),q(r.uniform(-.03,.03),-.24-h,.06)],(cos(t),.1,sin(t)),TRIM,STRAW if i%3 else BROWN,2)
    for i in range(N*3):                                            # 顶上翘起来的草束
        t=r.uniform(0,TAU);f=r.random()**1.4*.9;w=.06/(max(.2,1-f));q=lambda s,g,e:(lambda p:P(p[0],(1,min(1,f+g),-drop*(1-f)+e),p[1]))(rim(t+s,out*(1-f),1-f));m.tri([q(-w,0,.02),q(w,0,.02),q(0,-.055,.13)],(cos(t),.7,sin(t)),TRIM,STRAW,2,None,.92)
    if cap:
        for k,(y0,q0,y1,q1,c) in enumerate(((-.42,.42,.10,.24,STRAW),(.10,.24,.50,.10,OAK),(.50,.16,.72,.16,BRICK),(.72,.16,.90,.02,BRICK))):
            for i in range(8):a,b=i*pi/4,(i+1)*pi/4;m.quad(P((0,cos(a)*q0),up(top,y0),(0,sin(a)*q0)),P((0,cos(b)*q0),up(top,y0),(0,sin(b)*q0)),P((0,cos(b)*q1),up(top,y1),(0,sin(b)*q1)),P((0,cos(a)*q1),up(top,y1),(0,sin(a)*q1)),(cos(a+.4),.4,sin(a+.4)),TRIM,c,1)
def rondavel(n,f,v):
    """夯土圆屋：彩绘的墙，厚茅草尖顶。v&1 有一圈檐柱；n 3 是大屋"""
    m=Module();r=Random(v*17+n);N=20 if n<3 else 26;H=(1,0,0)
    ring(m,N,(0,0,-3),(0,0,.34),.22,.16,TRIM,BROWN,0,1,1,.8);ring(m,N,(0,0,.34),(0,0,.34),.16,0,TRIM,STRAW,1);ring(m,N,(0,0,.3),H,.0,0,WALL,0,0,1,1,(.78,.78,1,1))
    pal=((LIME,BLACK),(BLACK,LIME),(LIME,RED),(BROWN,LIME))[v>>1&3];g=(0,0,0)
    ring(m,N,(0,0,.34),(0,0,.86),.015,.015,TRIM,(BLACK,BROWN,RED,BLACK)[v>>1&3],1,1,1,.9,0,TAU,DOOR)
    motif(m,N+2,(0,0,1.0),.72,(0,1,2,3)[v%4],pal[0],pal[1] if v%4==1 else None,.018,1,DOOR);[ring(m,N,(0,0,y),(0,0,y+.09),.02,.02,TRIM,pal[0],1,1,1,1,0,TAU,DOOR) for y in(.88,1.78)]
    if n>2:motif(m,N+2,(0,0,2.1),.6,(2,0,3,1)[v%4],pal[0],pal[1] if (2,0,3,1)[v%4]==1 else None,.018,1)
    for i in range(6):                                              # 门洞和泥塑门边
        a,b=-pi/2-.21+.42*i/6,-pi/2-.21+.42*(i+1)/6;h=lambda t:1.72+.28*(1-((t+pi/2)/.21)**2)**.5 if abs(t+pi/2)<.21 else 1.72;c=lambda t,y,d:(lambda q:P(q[0],(0,0,y),q[1]))(rim(t,d));m.quad(c(a,.36,.03),c(b,.36,.03),c(b,h(b),.03),c(a,h(a),.03),(0,0,-1),TRIM,BLACK,0);m.quad(c(a,h(a),.03),c(b,h(b),.03),c(b,h(b)+.22,.16),c(a,h(a)+.22,.16),(0,.4,-1),TRIM,LIME if v&2 else BRICK,1)
    for s in(-1,1):a=-pi/2+s*.25;c=lambda t,y,d:(lambda q:P(q[0],(0,0,y),q[1]))(rim(t,d));m.quad(c(a-.045,.34,.14),c(a+.045,.34,.14),c(a+.045,1.86,.14),c(a-.045,1.86,.14),(0,0,-1),TRIM,LIME if v&2 else BRICK,1)
    if v&1 or n>2:                                                  # 檐柱
        k=12 if n<3 else 18
        for i in range(k):
            a=TAU*(i+.5)/k;X,Z=rim(a,1.15);m.box((X[0],X[1]-.09),(X[0],X[1]+.09),(0,0,-.5),(1,0,-.28),(Z[0],Z[1]-.09),(Z[0],Z[1]+.09),TRIM,OAK,1,'fblr')
        ring(m,N,(0,0,-1.2),(0,0,.20),1.5,1.45,TRIM,BROWN,0,1,1,.8);ring(m,N,(0,0,.20),(0,0,.24),1.45,0,TRIM,STRAW,0)
        cone_thatch(m,r,out=1.55,drop=.62,tiers=4,N=N)
    else:cone_thatch(m,r,out=.52,drop=.24,tiers=3,N=N)
    return m
def dome(n,f,v):
    """席棚和泥拱屋：弯木条撑起来的半球，盖席子（v 0、1）或抹泥（v 2）"""
    m=Module();r=Random(v+4);N=16;K=6;mud=v==2;y=lambda j:(sin(j/K*pi/2)**.82,0,0);k=lambda j:cos(j/K*pi/2)**.72 if j<K else 0.
    for j in range(K):
        for i in range(N):
            a,b=TAU*i/N,TAU*(i+1)/N
            if j<3 and DOOR((a+b)/2):continue
            c=lambda t,q:(lambda p:P(p[0],y(q),p[1]))(rim(t,0,k(q)));n_=lambda t,q:(cos(t)*cos(q/K*1.5),sin(q/K*1.5)+.08,sin(t)*cos(q/K*1.5));L=(LIME,STRAW,CANVAS,BROWN)[(i//2+j*3+v)%4]
            m.quad(c(a,j),c(b,j),c(b,j+1),c(a,j+1),[n_(a,j),n_(b,j),n_(b,j+1),n_(a,j+1)],WALL,0,0,None,.80+.20*((i//2*5+j*3+v)%4)/3 if not mud else .9+.1*(j%2))
    for i in range(6):a=-pi/2-.36+.72*i/5;b=a+.144;c=lambda t,q,d:(lambda p:P(p[0],y(q),p[1]))(rim(t,d,k(q)));m.quad(c(a,0,-.35),c(b,0,-.35),c(b,3,-.25),c(a,3,-.25),(0,0,-1),TRIM,BLACK,0) if i<5 else None
    if not mud:
        for j in(1,2.2,3.5,4.6):                                    # 捆席子的绳
            for i in range(N):a,b=TAU*i/N,TAU*(i+1)/N;c=lambda t,e:(lambda p:P(p[0],up(y(j),e),p[1]))(rim(t,.04,k(j)));DOOR((a+b)/2) and j<3 or m.quad(c(a,-.03),c(b,-.03),c(b,.03),c(a,.03),(cos(a),.2,sin(a)),TRIM,BROWN,1)
        for i in range(10):t=TAU*i/10+.2;c=lambda j,w:(lambda p:P(p[0],y(j),p[1]))(rim(t+w,.05,k(j)));[m.quad(c(j,-.02),c(j,.02),c(j+1,.02),c(j+1,-.02),(cos(t),.5,sin(t)),TRIM,BROWN,2) for j in range(5) if not(DOOR(t) and j<3)]
    for i in range(9):t=TAU*i/9;X,Z=rim(t,.12);m.box((X[0],X[1]-.16),(X[0],X[1]+.16),(0,0,-.3),(0,0,.20),(Z[0],Z[1]-.16),(Z[0],Z[1]+.16),TRIM,STONE,2,'fblrt') if not DOOR(t) else None
    return m
def ball(m,c,R,col,rk=1,N=6,M=4):
    for j in range(M):
        p,q=-pi/2+pi*j/M,-pi/2+pi*(j+1)/M
        for i in range(N):a,b=TAU*i/N,TAU*(i+1)/N;f=lambda t,e:A(c[0]+cos(t)*cos(e)*R[0],c[1]+sin(e)*R[1],c[2]+sin(t)*cos(e)*R[2]);g=lambda t,e:(cos(t)*cos(e),sin(e),sin(t)*cos(e));m.quad(f(a,p),f(b,p),f(b,q),f(a,q),[g(a,p),g(b,p),g(b,q),g(a,q)],TRIM,col,rk)
def bits(n,f,v):
    """0 粮囤 1 火把架 2 长角牛 3 陶罐堆 4 石柱 5 席上晒的谷子 6 遮阴的草棚 7 独木舟 8 伏着的牛"""
    m=Module();r=Random(v*7+1)
    if v==0:
        for x in(-.7,.7):
            for z in(-.7,.7):m.box((0,x-.18),(0,x+.18),(0,0,-.5),(0,0,.5),(0,z-.18),(0,z+.18),TRIM,STONE,1,'fblr')
        N=12;pr=((.5,.78),(1.0,1.08),(1.9,1.15),(2.6,.92),(2.9,.62))
        for (y0,q0),(y1,q1) in zip(pr,pr[1:]):
            for i in range(N):a,b=TAU*i/N,TAU*(i+1)/N;m.quad(A(cos(a)*q0,y0,sin(a)*q0),A(cos(b)*q0,y0,sin(b)*q0),A(cos(b)*q1,y1,sin(b)*q1),A(cos(a)*q1,y1,sin(a)*q1),(cos(a+.25),.1,sin(a+.25)),TRIM,BRICK if y0!=1. else BROWN,0)
        for j,(y0,q0,y1,q1) in enumerate(((2.45,1.55,3.2,.92),(3.1,1.05,3.8,.45),(3.7,.55,4.4,.03))):
            for i in range(N):a,b=TAU*i/N,TAU*(i+1)/N;m.quad(A(cos(a)*q0,y0,sin(a)*q0),A(cos(b)*q0,y0,sin(b)*q0),A(cos(b)*q1,y1,sin(b)*q1),A(cos(a)*q1,y1,sin(a)*q1),(cos(a+.25),.8,sin(a+.25)),TRIM,STRAW,0,None,.86+.07*(i%3))
        for x in(-.18,.18):bar(m,(x,0,-1.7),(x,2.3,-1.1),.07,.07,OAK,1)
        for k in range(6):bar(m,(-.2,.35+k*.36,-1.62+k*.095),(.2,.35+k*.36,-1.62+k*.095),.05,.05,OAK,2)
    if v==1:
        for a in(0,2.1,4.2):bar(m,(cos(a)*.45,-.2,sin(a)*.45),(-cos(a)*.10,1.75,-sin(a)*.10),.08,.08,OAK,0)
        ball(m,(0,1.85,0),(.34,.20,.34),BRICK,0);m.limb=9;ball(m,(0,2.0,0),(.20,.16,.20),LIME,1);m.limb=0
    if v in(2,8):                                                   # 牛：头朝 +x，角又长又弯
        c=(BROWN,LIME,RED,BLACK)[0];dy=-.55 if v==8 else 0;ball(m,(0,1.12+dy,0),(1.02,.44,.38),c,0,8,5);ball(m,(.55,1.30+dy,0),(.45,.38,.30),c,0,7,4);ball(m,(1.22,1.42+dy,0),(.36,.20,.17),c,0,6,4);ball(m,(-.1,.98+dy,0),(.75,.32,.40),LIME,1,8,4)
        bar(m,(.8,1.30+dy,0),(1.05,1.45+dy,0),.26,.36,c,0)
        if v==2:
            for x in(-.72,.62):
                for z in(-.20,.20):bar(m,(x,.0,z),(x*.96,1.0,z),.13,.15,c,0)
        for z in(-1,1):
            q=[(1.12,1.58+dy,z*.12),(1.10,1.72+dy,z*.45),(1.12,2.02+dy,z*.66),(1.0,2.35+dy,z*.62)]
            for k,(a,b) in enumerate(zip(q,q[1:])):bar(m,a,b,.10-.024*k,.10-.024*k,LIME,0)
        bar(m,(-.98,1.25+dy,0),(-1.10,.45+dy,.05),.05,.05,c,1)
    if v==3:
        for x,z,s,c in((-.7,0,1.,BRICK),(0,.3,1.2,BROWN),(.7,-.1,.9,BRICK),(-.2,-.6,.8,RED),(.45,-.7,.7,BRICK)):ball(m,(x,.36*s,z),(.36*s,.36*s,.36*s),c,0,8,4);ball(m,(x,.74*s,z),(.17*s,.12*s,.17*s),c,1,6,3)
    if v==9:                                                        # 猴面包树：粗树干，旱季叶子掉光，光枝杈朝天
        N=11;pr=((-1.,2.2),(.6,1.75),(3.,1.62),(6.,1.45),(7.6,1.0))
        for (y0,q0),(y1,q1) in zip(pr,pr[1:]):
            for i in range(N):a,b=TAU*i/N,TAU*(i+1)/N;w=lambda t:1+.10*sin(3*t+1)+.06*sin(5*t);m.quad(A(cos(a)*q0*w(a),y0,sin(a)*q0*w(a)),A(cos(b)*q0*w(b),y0,sin(b)*q0*w(b)),A(cos(b)*q1*w(b),y1,sin(b)*q1*w(b)),A(cos(a)*q1*w(a),y1,sin(a)*q1*w(a)),[(cos(t),.1,sin(t)) for t in(a,b,b,a)],TRIM,STONE if 0 else BROWN,0,None,1.)
        for k in range(8):
            a=k*2.4;L=r.uniform(2.4,3.8);e=(cos(a)*L,8.8+r.uniform(.2,1.7),sin(a)*L);q=(cos(a)*.55,6.9,sin(a)*.55);h=tuple((s+t)/2+(.35 if j==1 else 0) for j,(s,t) in enumerate(zip(q,e)));bar(m,q,h,.52,.52,BROWN,0);bar(m,h,e,.28,.28,BROWN,0)
            for j in range(4):
                b=a+(j-1.5)*.55;s=r.uniform(.8,1.5);t=(e[0]+cos(b)*s,e[1]+r.uniform(.5,1.3),e[2]+sin(b)*s);bar(m,e,t,.15,.15,BROWN,0)
                for g in(-.7,0,.7):c=b+g;w=r.uniform(.5,.9);bar(m,t,(t[0]+cos(c)*w,t[1]+r.uniform(.2,.7),t[2]+sin(c)*w),.07,.07,BROWN,1)
    if v==4:bar(m,(0,-.6,0),(.12,3.6,.05),.42,.34,STONE,0);bar(m,(-.1,.0,.02),(.03,1.2,.04),.55,.45,COPE,1)
    if v==5:
        for x in(-1.4,1.4):m.quad(A(x-1.2,.06,-1.6),A(x+1.2,.06,-1.6),A(x+1.2,.06,1.6),A(x-1.2,.06,1.6),(0,1,0),TRIM,CANVAS,0);ball(m,(x,.05,.0),(.95,.22,1.25),STRAW if x<0 else RED,0,9,4)
    if v==6:
        for x in(-2.4,0,2.4):
            for z in(-1.5,1.5):bar(m,(x,-.4,z),(x,2.5,z),.15,.15,OAK,0)
        for z in(-1.5,1.5):bar(m,(-2.8,2.5,z),(2.8,2.5,z),.13,.13,OAK,0)
        for k in range(9):m.quad(A(-3.1+k*.69,2.62+.05*(k%2),-2.1),A(-2.38+k*.69,2.62+.05*(k%2),-2.1),A(-2.38+k*.69,2.78,2.1),A(-3.1+k*.69,2.78,2.1),(0,1,0),TRIM,STRAW,0,None,.82+.18*(k%3)/2)
        m.quad(A(-2.6,.05,-1.6),A(2.6,.05,-1.6),A(2.6,.05,1.6),A(-2.6,.05,1.6),(0,1,0),TRIM,CANVAS,0)
        for k in range(8):ball(m,(-2.1+k*.6,.22,r.uniform(-1.1,1.1)),(.26,.22,.26),(BRICK,RED,GREEN,STRAW)[k%4],1,6,3)
    if v==7:
        z=np.linspace(-3.6,3.6,11);w=lambda t:.46*max(0.,1-abs(t/3.7)**3)+.02;h=lambda t:.55+.35*abs(t/3.6)**3
        for a,b in zip(z,z[1:]):
            for x in(-1,1):m.quad(A(0,.02,a),A(0,.02,b),A(x*w(b),h(b),b),A(x*w(a),h(a),a),(x*.8,-.2,0),TRIM,OAK,0);m.quad(A(0,.10,a),A(0,.10,b),A(x*w(b)*.86,h(b),b),A(x*w(a)*.86,h(a),a),(-x*.6,.7,0),TRIM,WOOD,0,None,.7)
    return m
def pattern(m,q,L,y,kind,rk=1):
    """石墙上的一道花纹。q(u,y,d) 给出墙面上的点和法线；L 长；0 人字 1 棋盘 2 双人字 3 绳纹"""
    n=max(2,round(L/(.62 if kind!=1 else .56)))
    for i in range(n):
        a,b=L*i/n,L*(i+1)/n;c=(a+b)/2
        def f(p,col,d=.06):P4=[q(u,y+h,d) for u,h in p];m.quad(*[e[0] for e in P4],P4[0][1],TRIM,col,rk)
        if kind in(0,2):
            for t in((0,.55) if kind==2 else (0,)):f(((a,t),(c,t+.36),(c,t+.62),(a,t+.26)),COPE if t==0 else BLACK);f(((c,t+.36),(b,t),(b,t+.26),(c,t+.62)),COPE if t==0 else BLACK)
        if kind==1:
            for j in range(3):
                if (i+j)%2:f(((a,j*.34),(b-.02,j*.34),(b-.02,j*.34+.31),(a,j*.34+.31)),BLACK if j%2 else BROWN,.03)
                else:f(((a,j*.34),(b-.02,j*.34),(b-.02,j*.34+.31),(a,j*.34+.31)),COPE,.10)
        if kind==3:f(((a,0),(c,0),(b,.34),(c,.34)),COPE)
def tier(n,f,v):
    """一层石台：椭圆的挡土石墙往里收，墙上一道道花纹，正面留一条台阶。w、d 是外径，v 选哪一层的花纹"""
    m=Module();N=44;R0=(27.,20.5,14.,6.)[v];R=lambda t:1+.012*sin(5*t)+.01*sin(3*t+1.);H=1.9 if v==3 else 4.4;gate=lambda a:abs((a+pi/2+pi)%TAU-pi)<1.9/R0
    at=lambda t,y,d=0.:A(cos(t)*(R0*R(t)-y*.10+d),y,sin(t)*(R0*R(t)-y*.10+d)*.86)
    for i in range(N):
        a,b=TAU*i/N,TAU*(i+1)/N;g=lambda t:(cos(t),.10,sin(t));y0=-3. if v==0 else -.6
        m.quad(at(a,y0),at(b,y0),at(b,H),at(a,H),[g(a),g(b),g(b),g(a)],WALL,0,0,None,(.75,.75,1,1));m.tri([at(a,H-.05),at(b,H-.05),A(0,H+.0,0)],(0,1,0),ROOF,0,0,None,.95)
        if gate((a+b)/2):continue
        m.quad(at(a,H,.12),at(b,H,.12),at(b,H+.7,.02),at(a,H+.7,.02),[g(a),g(b),g(b),g(a)],WALL,0,0);m.quad(at(a,H+.7,.02),at(b,H+.7,.02),at(b,H+.7,-.7),at(a,H+.7,-.7),(0,1,0),TRIM,COPE,0);m.quad(at(b,H-.05,-.7),at(a,H-.05,-.7),at(a,H+.7,-.7),at(b,H+.7,-.7),(-cos(a),0,-sin(a)),WALL,0,1,None,.8)
        L=2*pi*R0/N*.94;q=lambda u,y,d,a=a,b=b,L=L:(at(a+(b-a)*u/L,y,d),(cos(a+(b-a)*u/L),.1,sin(a+(b-a)*u/L)))
        for y,k in(((.9,1),(2.5,0),(3.6,3)),((.8,3),(1.6,2),(3.2,1)),((.7,0),(1.7,1),(3.1,2)),((.75,1),))[v]:pattern(m,q,L,y,k)
        if i%4==1:X=at((a+b)/2,H,-.3);x,z=X.x[1],X.z[1];bar(m,(x,H,z),(x*1.01,H+1.9,z*1.01),.34,.30,STONE,1)
    for k in range(12):y=H*(k+1)/12;z=-(R0*.86)-4.4+k*.44;m.box((0,-1.7),(0,1.7),(0,0,y-1.1 if k else -2.5),(0,0,y),(0,z),(0,-R0*.86+1.6),TRIM,COPE if k%2 else STONE,0,'flrt')
    for x in(-1,1):m.box((0,min(x*1.7,x*2.5)),(0,max(x*1.7,x*2.5)),(0,0,-2.5),(0,0,H+.7),(0,-R0*.86-1.8),(0,-R0*.86+1.8),WALL,0,0,'fblrt')
    return m
def enclosure(n,f,v):
    """大围墙的一段弧：干垒石墙，墙头一道双人字纹，隔几步立一根石柱"""
    m=Module();RX,RZ=19.,15.;H=6.6;a0=-pi/2+.16+v*(TAU-.32)/8;a1=a0+(TAU-.32)/8;N=9;at=lambda t,y,d=0.:A(cos(t)*(RX-y*.09+d),y,sin(t)*(RZ-y*.09+d))
    for i in range(N):
        a,b=a0+(a1-a0)*i/N,a0+(a1-a0)*(i+1)/N;g=lambda t,s=1:(s*cos(t),.06,s*sin(t));m.quad(at(a,-2.),at(b,-2.),at(b,H),at(a,H),[g(a),g(b),g(b),g(a)],WALL,0,0,None,(.75,.75,1,1));m.quad(at(b,-2.,-2.6),at(a,-2.,-2.6),at(a,H,-1.5),at(b,H,-1.5),[g(b,-1),g(a,-1),g(a,-1),g(b,-1)],WALL,0,0,None,(.7,.7,.95,.95));m.quad(at(a,H),at(b,H),at(b,H,-1.5),at(a,H,-1.5),(0,1,0),TRIM,COPE,0)
        L=17*(b-a);q=lambda u,y,d,a=a,b=b,L=L:(at(a+(b-a)*u/L,y,d),(cos(a+(b-a)*u/L),.06,sin(a+(b-a)*u/L)));pattern(m,q,L,H-1.35,2);pattern(m,q,L,2.6,3)
        if i%3==1:X=at((a+b)/2,H,-.7);bar(m,(X.x[1],H-.2,X.z[1]),(X.x[1],H+2.1,X.z[1]),.36,.32,STONE,1)
    for t in(a0,a1):
        if v in(0,7) and (t==a0)==(v==0):p=lambda y,d:at(t,y,d);m.quad(p(-2,0),p(-2,-2.6),p(H,-1.5),p(H,0),(sin(t),0,-cos(t)),WALL,0,0)
    return m
def ctower(n,f,v):
    """圆锥石塔"""
    m=Module();N=20;pr=((-1.5,2.9),(3,2.75),(6,2.45),(8.6,2.0),(9.0,1.95))
    for (y0,q0),(y1,q1) in zip(pr,pr[1:]):
        for i in range(N):a,b=TAU*i/N,TAU*(i+1)/N;m.quad(A(cos(a)*q0,y0,sin(a)*q0),A(cos(b)*q0,y0,sin(b)*q0),A(cos(b)*q1,y1,sin(b)*q1),A(cos(a)*q1,y1,sin(a)*q1),[(cos(t),.12,sin(t)) for t in(a,b,b,a)],WALL,0,0)
    for i in range(N):
        a,b=TAU*i/N,TAU*(i+1)/N;m.tri([A(cos(a)*1.95,9.,sin(a)*1.95),A(cos(b)*1.95,9.,sin(b)*1.95),A(0,9.15,0)],(0,1,0),TRIM,COPE,0);q=lambda u,y,d:(lambda t:(A(cos(t)*(2.16+d),y,sin(t)*(2.16+d)),(cos(t),.1,sin(t))))(a+(b-a)*u/.66);pattern(m,q,.66,7.7,0)
    return m
def court(n,f,v):
    """院墙的一段：矮泥墙，墙头抹圆，画着花"""
    m=Module();m.box(-1,1,(0,0,-1.2),(0,0,1.25),(0,-.17),(0,.17),TRIM,(BRICK,BROWN,STRAW)[v],0,'fblr');m.box(-1,1,(0,0,1.25),(0,0,1.36),(0,-.21),(0,.21),TRIM,LIME,0,'fblrt')
    for k in range(6):
        a,b=-1+k/3,-1+(k+1)/3
        for z in(-.18,.18):m.tri([P((a,.04),(0,0,.35),(0,z)),P((b,-.04),(0,0,.35),(0,z)),P(((a+b)/2,0),(0,0,.98),(0,z))],(0,0,z),TRIM,LIME if v<2 else RED,1)
    return m
FORMS.update({'rondavel':(rondavel,8,(2,3),(1,)),'dome':(dome,3,(2,),(1,)),'bits':(bits,10,(2,),(1,)),'tier':(tier,4,(2,),(1,)),'enclosure':(enclosure,8,(2,),(1,)),'ctower':(ctower,1,(2,),(1,)),'court':(court,3,(2,),(1,))})
