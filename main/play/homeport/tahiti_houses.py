"""大本营·波利尼西亚的房子：圆头长屋、敞棚、大会堂、独木舟棚、架空的粮仓和神屋、双体大船，还有石祭坛的每一级、木雕、火把、芋田。
草顶按“一圈外沿往屋脊收”来做：圆头、直边同一套点。柱子落在 1.95 米的倍数上，和引擎里先立起来的木架对得上。"""
from kit import *
from kit import cone
A=lambda x,y,z:P((0,x),(0,0,y),(0,z))
def ab(m,x0,x1,y0,y1,z0,z1,c,rk=1,s='fblrt',ao=1.,mat=TRIM):m.box((0,x0),(0,x1),(0,0,y0),(0,0,y1),(0,z0),(0,z1),mat,c,rk,s,ao)
class Thatch:
    """圆头草顶。at(i,f,h)：外沿第 i 点往屋脊走到 f，抬高 h。keep 是屋脊两头比圆心多收进去多少个半深"""
    def __init__(s,m,out=.9,keep=.72,arc=8,rows=7,thick=.34,seed=0,lip=.13,fray=True):
        s.m,s.out,s.keep=m,out,keep;r=Random(seed);s.ring=[(1,cos(-pi/2+pi*k/arc),sin(-pi/2+pi*k/arc)) for k in range(arc+1)]+[(-1,cos(pi/2+pi*k/arc-pi),sin(pi/2-pi*k/arc)) for k in range(arc+1)]
        N=len(s.ring);low=-out*.62;s.low=low
        for i in range(N):
            j=(i+1)%N;long=i in(arc,N-1);a,b=s.ring[i],s.ring[j];n=lambda q:(q[0]*max(0,q[1]),1,q[2]);nn=[n(a),n(b),n(b),n(a)]
            if long:nn=[(0,1,a[2])]*4
            m.quad(s.at(a,0,0),s.at(b,0,0),s.at(b,1,0),s.at(a,1,0),nn,ROOF,0,0,None,1.,1)
            m.quad(s.at(a,0,-thick),s.at(b,0,-thick),s.at(b,0,0),s.at(a,0,0),(a[0]*max(.0,a[1]),-.05,a[2]),ROOF,0,0,None,(.42,.42,.75,.75))
            m.quad(s.at(a,0,-thick),s.at(b,0,-thick),s.at(b,.9,-.3),s.at(a,.9,-.3),(0,-1,0),TRIM,BROWN,1,None,.42)
            for k in range(rows):
                p,q=k/rows,(k+1)/rows;m.quad(s.at(a,p,lip),s.at(b,p,lip),s.at(b,q,.012),s.at(a,q,.012),nn,ROOF,0,1,None,(.98,.98,.86,.86),1);m.quad(s.at(a,p,-.02),s.at(b,p,-.02),s.at(b,p,lip),s.at(a,p,lip),(a[0]*max(0,a[1]),.1,a[2]),ROOF,0,1,None,.50)
                if fray:                                           # 每一层下沿的碎草
                    c=30 if long else 5
                    for z in range(c):
                        t=(z+r.uniform(.1,.9))/c;w=(.012 if long else .10)*r.uniform(.7,1.4);L=r.uniform(.12,.34) if k==0 else r.uniform(.03,.10);u,v=s.mix(a,b,t-w),s.mix(a,b,t+w);x=s.mix(a,b,t);hh=lip if k else -thick+.05
                        f0=max(-.06,p-(.035 if k else .0));m.tri([s.at(u,p,hh),s.at(v,p,hh),s.at(x,f0 if k else p,hh-L if not k else lip-.02)],(a[0]*max(0,a[1]),.6,a[2]),TRIM,STRAW if r.random()<.55 else BROWN if r.random()<.5 else CANVAS,2,None,(.8,.8,.62))
    def mix(s,a,b,t):return (a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t,a[2]+(b[2]-a[2])*t)
    def at(s,q,f,h):
        S,c,z=q;k=1-f;o=s.out*k;e=1 if S>0 else -1;return P((S,S*c*o),(1,f,s.low*k+h),(z*k,z*o),(S*((c-1)*k-s.keep*f),0))
    def ridge(s,n=9,w=.34,cap=CANVAS,pins=OAK):
        """压脊的编席，两头翘起，一对对交叉的压脊木"""
        m=s.m;X=lambda t,h,z:P((t,(.35 if t>0 else -.35) if abs(t)>.99 else 0),(1,1,h),(0,z),(-t*s.keep,0));S=[(-1.0*w*1.5,-.42),(-w*1.0,-.06),(-w*.45,.16),(w*.45,.16),(w,-.06),(w*1.5,-.42)]
        for (za,ha),(zb,hb) in zip(S,S[1:]):m.quad(X(-1,ha,za),X(1,ha,za),X(1,hb,zb),X(-1,hb,zb),(0,.8,(za+zb)*1.4),TRIM,cap,1,None,.92)
        for e in(-1,1):m.tri([X(e,-.42,-w*1.5),X(e,-.42,w*1.5),X(e,.3,0)],(e,.2,0),TRIM,STRAW,1)
        for k in range(n):
            t=-.94+1.88*k/(n-1)
            for z in(-1,1):p=lambda h,q,d:P((t,d+z*.05),(1,1,h),(0,q),(-t*s.keep,0));[m.quad(p(-.55,-z*.72,-.05),p(-.55,-z*.72,.05),p(.62,z*.34,.05),p(.62,z*.34,-.05),(0,.4,e),TRIM,pins,2) for e in(-1,1)]
def around(m,ins=0.,arc=6,straight=4,seg=None):
    """墙的外沿一圈点：(比例, 米, 半深倍数) 组成的 P 工厂；ins 往里收几米"""
    R=[(1,cos(-pi/2+pi*k/arc),sin(-pi/2+pi*k/arc)) for k in range(arc+1)]+[(-1,cos(-pi/2+pi*k/arc),-sin(-pi/2+pi*k/arc)) for k in range(arc+1)];out=[]
    f=lambda q,y,o=0.:P((q[0],q[0]*q[1]*(o-ins)),y,(q[2],q[2]*(o-ins)),(q[0]*(q[1]-1),0))
    for i in range(len(R)):
        a,b=R[i],R[(i+1)%len(R)];n=straight if i in(arc,len(R)-1) else 1
        for k in range(n):t,u=k/n,(k+1)/n;g=lambda t:(a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t,a[2]+(b[2]-a[2])*t);out.append((g(t),g(u),(a[0]*max(0,(a[1]+b[1])/2),0,(a[2]+b[2])/2)))
    return out,f
def posts(m,span,z0=-1,both=True,h=(1,0,.15),q=.13,xs=None):
    """直边上的柱子：x 是 1.95 米的倍数"""
    k=int(span/1.95)
    for i in range(-k,k+1):
        for z in((-1,1) if both else (z0,)):m.box((0,i*1.95-q),(0,i*1.95+q),(0,0,-.6),h,(z,-q),(z,q),WALL,0,0,'fblr')
def oval(n,f,v):
    """圆头长屋。v 低两位：0 四面敞着 1 竹栅围着，正面留门 2 半敞半围 3 编席墙；高位换草顶的花样"""
    m=Module();k=v&3;hx,hz={5:(4.9,2.8),7:(6.8,3.2),9:(8.8,3.6)}[n];posts(m,hx-hz+.2);W,f_=around(m,0.,6,n+1)
    for s in(-1,1):                                                 # 圆头的柱子
        for a in(-.78,0,.78):m.box((s,s*(cos(a)*.0)-.12),(s,.12),(0,0,-.6),(1,0,.1),(sin(a),-.12),(sin(a),.12),WALL,0,0,'fblr') if a==0 else None
    for i,(a,b,nn) in enumerate(W):
        mid=(a[0]+b[0])/2;front=nn[2]<-.9;door=front and abs(mid)<(.34 if n==5 else .24)
        shut=k in(1,3) and not door or k==2 and not (front and mid<.35) and not door
        if shut:
            if k==3:                                               # 编席：一块块斜纹
                m.quad(f_(a,(0,0,.1)),f_(b,(0,0,.1)),f_(b,(1,0,0)),f_(a,(1,0,0)),nn,WALL,0,0,None,(.62,.62,.8,.8))
                for j in range(4):y=(j/4,0,.12);y1=((j+1)/4,0,.02);m.quad(f_(a,y,.03),f_(b,y,.03),f_(b,y1,.03),f_(a,y1,.03),nn,TRIM,(STRAW,CANVAS)[(i+j)%2],1,None,.8)
            else:
                m.quad(f_(a,(0,0,.1),-.16),f_(b,(0,0,.1),-.16),f_(b,(1,0,0),-.16),f_(a,(1,0,0),-.16),nn,TRIM,BLACK,0,None,.8);c=9 if nn[2]*nn[2]>.98 else 6
                for j in range(c):t=(j+.5)/c;g=lambda t:tuple(a[q]+(b[q]-a[q])*t for q in range(3));m.quad(f_(g(t-.30/c),(0,0,.08)),f_(g(t+.30/c),(0,0,.08)),f_(g(t+.30/c),(1,0,.05)),f_(g(t-.30/c),(1,0,.05)),nn,TRIM,STRAW if (i*5+j)%4 else OAK,1)
                for y in(.28,.74):m.quad(f_(a,(y,0,-.05),.04),f_(b,(y,0,-.05),.04),f_(b,(y,0,.05),.04),f_(a,(y,0,.05),.04),nn,TRIM,BROWN,1)
        else:
            m.quad(f_(a,(0,0,.05),.05),f_(b,(0,0,.05),.05),f_(b,(0,0,.42),.05),f_(a,(0,0,.42),.05),nn,TRIM,OAK,1) if not door else None
        m.quad(f_(a,(0,0,-1.2),.35),f_(b,(0,0,-1.2),.35),f_(b,(0,0,.12),.35),f_(a,(0,0,.12),.35),nn,WALL,1,0,None,.85)     # 垫平的石边
        m.quad(f_(a,(0,0,.12),.35),f_(b,(0,0,.12),.35),f_(b,(0,0,.12),-1.),f_(a,(0,0,.12),-1.),(0,1,0),TRIM,CANVAS,1,None,.62)
        m.quad(f_(a,(1,0,-.12),.06),f_(b,(1,0,-.12),.06),f_(b,(1,0,.12),.06),f_(a,(1,0,.12),.06),nn,TRIM,WOOD,1,None,.7)
    ab(m,-hx+hz*.8,hx-hz*.8,.12,.14,-hz*.75,hz*.75,STRAW,1,'t',.7)
    T=Thatch(m,.95,.72,8,7 if n<9 else 8,.36,v*7+n);T.ridge(7+n//2,.34,CANVAS if v&4 else STRAW,OAK if v&4 else BROWN);return m
def dais(n,f,v):
    """石台：两层收分，砌石面，压边石，正中台阶。v 0 一米二 1 一米八 2 长堤的一段 3 半米的矮台 4 同 1，只留正中的台阶"""
    m=Module();h=(1.2,1.8,1.75,.5,1.8)[v];big=v in(0,1,4);Q=((-1.4,h*.52,0.),(h*.52,h,-.9)) if big else ((-4.5,h,0.),)
    for y0,y1,o in Q:
        for sd in'fblr':
            q=1.05 if v==2 else .16;X=lambda t,y:(lambda e:{'f':P((t,t*e),(0,0,y),(-1,-e)),'b':P((-t,-t*e),(0,0,y),(1,e)),'r':P((1,e),(0,0,y),(t,t*e)),'l':P((-1,-e),(0,0,y),(-t,-t*e))}[sd])(o+(q if y==y0 else 0));nn={'f':(0,.12,-1),'b':(0,.12,1),'r':(1,.12,0),'l':(-1,.12,0)}[sd]
            m.quad(X(-1,y0),X(1,y0),X(1,y1),X(-1,y1),nn,WALL,0,0,None,(.62,.62,1.,1.))
        m.quad(P((-1,-o),(0,0,y1),(-1,-o)),P((1,o),(0,0,y1),(-1,-o)),P((1,o),(0,0,y1),(1,o)),P((-1,-o),(0,0,y1),(1,o)),(0,1,0),WALL,0,0,None,.96)
        if v!=2:
            for sd in'flr':slab(m,sd,(-1,-o),(1,o),(0,0,y1-.02),(0,0,y1+.12),o-.45,o+.10,WALL,0,1,1.)
    if big:
        for x in((-12.,0,12.) if v==1 else (0,)):
            for k in range(5):ab(m,x-1.7,x+1.7,-1.4,h*(1-k*.2),0,0,0) if 0 else m.box((0,x-1.7),(0,x+1.7),(0,0,-1.4),(0,0,h*(1-k*.2)),(-1,.4-k*.42),(-1,1.2),WALL,0,0,'flrt',1.)
    return m
def chief(n,f,v):
    """头人屋：同是圆头屋，坐在石台上，檐下挂树皮布，门口两根雕柱"""
    m=Module();S=0.;hx,hz=(8.0,3.5);T=Thatch(m,1.0,.72,8,8,.40,v+40);T.ridge(12,.42,RED if v else CANVAS,OAK);W,f_=around(m,0.,6,7);u=lambda y:(y[0],y[1],y[2])
    for i in range(-2,3):
        for z in(-1,1):m.box((0,i*1.95-.17),(0,i*1.95+.17),(0,0,-.2),(1,0,.15),(z,-.17),(z,.17),WALL,0,0,'fblr')
    for i,(a,b,nn) in enumerate(W):
        door=nn[2]<-.9 and abs((a[0]+b[0])/2)<.3
        if not door:
            m.quad(f_(a,(0,0,S),-.1),f_(b,(0,0,S),-.1),f_(b,(1,0,0),-.1),f_(a,(1,0,0),-.1),nn,TRIM,BROWN,0,None,.6)
            for j in range(7):t=(j+.5)/7;g=lambda t:tuple(a[q]+(b[q]-a[q])*t for q in range(3));m.quad(f_(g(t-.045),(0,0,S)),f_(g(t+.045),(0,0,S)),f_(g(t+.045),(1,0,0)),f_(g(t-.045),(1,0,0)),nn,TRIM,STRAW,1)
            if nn[2]<-.9:m.quad(f_(a,(1,0,-1.0),.10),f_(b,(1,0,-1.0),.10),f_(b,(1,0,-.1),.10),f_(a,(1,0,-.1),.10),nn,TRIM,(LIME,RED)[(i+v)%2],1)
    for x in(-1.75,1.75):tiki(m,x,S,-4.4,1.9)
    return m
def tiki(m,x,y,z,h,c=WOOD):
    """蹲着的木雕人像"""
    s=h/2.0;B=lambda x0,x1,y0,y1,z0,z1,q=c,r=1:ab(m,x+x0*s,x+x1*s,y+y0*s,y+y1*s,z+z0*s,z+z1*s,q,r,'fblrt')
    B(-.34,.34,-.2,.28,-.30,.30,STONE,1);B(-.26,-.05,.28,.72,-.24,.10);B(.05,.26,.28,.72,-.24,.10);B(-.30,.30,.66,1.22,-.17,.17);B(-.38,-.28,.72,1.16,-.20,.04);B(.28,.38,.72,1.16,-.20,.04);B(-.27,.27,1.24,1.86,-.24,.20);B(-.20,-.05,1.52,1.66,-.28,-.24,LIME,1);B(.05,.20,1.52,1.66,-.28,-.24,LIME,1);B(-.18,.18,1.33,1.42,-.28,-.24,BLACK,2);B(-.20,.20,1.86,2.05,-.18,.16,OAK,1)
def unu(m,x,y,z,h,v):
    """立着的雕板：镂空锯齿，涂红白黑，顶上分叉"""
    w=.26;c=(RED,BLACK,LIME)[v%3];ab(m,x-w,x+w,y-.4,y+h*.62,z-.05,z+.05,c,0,'fblrt')
    for k in range(4):ab(m,x-w-.10,x+w+.10,y+h*(.16+.14*k),y+h*(.21+.14*k),z-.07,z+.07,(LIME,RED,BLACK)[(v+k)%3],1,'fblrt')
    for s in(-1,1):bar(m,(x+s*.12,y+h*.6,z),(x+s*.22,y+h,z),.13,.09,c,1)
    bar(m,(x,y+h*.6,z),(x,y+h*.84,z),.11,.09,OAK,1)
def shedroof(m,al,pitch,out,rows,seed,verge=.9,col=CANVAS):
    """长方的草棚顶：两坡，山墙敞着"""
    R=Roof(m,al,pitch,out,verge,.34,BROWN,WALL,False);r=Random(seed)
    for z in(-1,1):
        for k in range(rows):
            a,b=k/rows,(k+1)/rows;m.quad(R.at(R.x0,a,.13,z),R.at(R.x1,a,.13,z),R.at(R.x1,b,.01,z),R.at(R.x0,b,.01,z),R.n(0,1,z),ROOF,0,1,None,(1.,1.,.88,.88),R.S);m.quad(R.at(R.x0,a,0,z),R.at(R.x1,a,0,z),R.at(R.x1,a,.13,z),R.at(R.x0,a,.13,z),R.n(0,.1,z),ROOF,0,1,None,.55)
            for q in range(34):t=r.uniform(-1,1);w=.13;g=r.uniform(.04,.12);m.tri([R.at((t,-w),a,.12,z),R.at((t,w),a,.12,z),R.at((t,0),max(0,a-.03),.12-g,z)],R.n(0,.6,z),TRIM,STRAW if q%2 else BROWN,2,None,.85)
    for z in(-1,1):
        for k in range(70):
            t=r.uniform(-1,1);w=.12;a=r.uniform(.12,.36);m.tri([R.at((t,-w),0,-.3,z),R.at((t,w),0,-.3,z),R.at((t,0),0,-.3-a,z)],R.n(0,.4,z),TRIM,STRAW if k%2 else BROWN,2,None,.8)
    for z in(-1,1):m.quad(R.at(R.x0,.93,.10,z),R.at(R.x1,.93,.10,z),R.at(R.x1,1,.24,z),R.at(R.x0,1,.24,z),R.n(0,1,z),TRIM,col,1)
    for k in range(14):
        t=(-1+2*(k+.5)/14,0)
        for z in(-1,1):p,q=R.at(t,.86,.05,z),R.at((t[0],.1),1,.75,z);[m.quad(R.at((t[0],-.05),.86,.12,z),R.at((t[0],.05),.86,.12,z),R.at((t[0],.05),.99,.70,z),R.at((t[0],-.05),.99,.70,z),R.n(0,.5,e),TRIM,OAK,2) for e in(-1,1)]
    return R
def market(n,f,v):
    """交易大棚：一圈粗柱托着大草顶，四面敞开，里头席子上堆着货"""
    m=Module();r=Random(v+3);hx,hz=10.4,5.4;posts(m,hx-hz+.3,h=(1,0,.2),q=.2);W,f_=around(m,0.,6,7)
    for s in(-1,1):
        for a in(-.9,-.3,.3,.9):m.quad(*[P((s,s*(cos(a)*0.)+d),y,(sin(a),0),(s*(cos(a)-1),0)) for d,y in((-.17,(0,0,-.3)),(.17,(0,0,-.3)),(.17,(1,0,.1)),(-.17,(1,0,.1)))],(0,0,-1),WALL,0,0);m.quad(*[P((s,0),y,(sin(a),d),(s*(cos(a)-1),0)) for d,y in((-.17,(0,0,-.3)),(.17,(0,0,-.3)),(.17,(1,0,.1)),(-.17,(1,0,.1)))],(s,0,0),WALL,0,0)
    for a,b,nn in W:m.quad(f_(a,(1,0,-.2),.1),f_(b,(1,0,-.2),.1),f_(b,(1,0,.12),.1),f_(a,(1,0,.12),.1),nn,TRIM,WOOD,0,None,.8);m.quad(f_(a,(1,0,-.62),.7),f_(b,(1,0,-.62),.7),f_(b,(1,0,-.34),.75),f_(a,(1,0,-.34),.75),nn,TRIM,(RED,LIME)[W.index((a,b,nn))%2],1,None,.8)
    for i in range(26):                                             # 货：芋头筐、椰子、成卷树皮布、香蕉
        x,z=r.uniform(-8,8),r.choice((-1,1))*r.uniform(2.4,4.8);c=r.choice((GREEN,STRAW,BROWN,LIME,RED,OAK));w=r.uniform(.3,.6);ab(m,x-w,x+w,0,r.uniform(.25,.75),z-w*.7,z+w*.7,c,1,'flrt')
    T=Thatch(m,1.5,.55,9,10,.46,v+60);T.ridge(16,.48,CANVAS,OAK);return m
def great(n,f,v):
    """大会堂：五十来米的一条大草顶，坐在石台上。檐下一排雕柱，屋脊上一溜旗杆"""
    m=Module();r=Random(9);hx,hz=24.,7.;S=0.;k=int((hx-hz)/1.95)
    W,f_=around(m,0.,8,18);X=lambda i:i*1.95
    for i in range(-k,k+1):
        for z in(-1,1):m.box((0,X(i)-.26),(0,X(i)+.26),(0,0,-.4),(1,0,.3),(z,-.26),(z,.26),WALL,0,0,'fblr')
        for y,c in((.22,RED),(.40,LIME),(.58,BLACK),(.76,RED)):m.box((0,X(i)-.29),(0,X(i)+.29),(y,0,-.15),(y,0,.15),(-1,-.30),(-1,.05),TRIM,c,1,'flr')
    for i,(a,b,nn) in enumerate(W):
        m.quad(f_(a,(1,0,-.35),.12),f_(b,(1,0,-.35),.12),f_(b,(1,0,.2),.12),f_(a,(1,0,.2),.12),nn,TRIM,WOOD,0,None,.8);m.quad(f_(a,(1,0,-1.3),.34),f_(b,(1,0,-1.3),.34),f_(b,(1,0,-.35),.34),f_(a,(1,0,-.35),.34),nn,TRIM,(LIME,RED,LIME,STRAW)[i%4],1,None,.85)
        if nn[2]>-.6:
            m.quad(f_(a,(0,0,S),-.2),f_(b,(0,0,S),-.2),f_(b,(1,0,0),-.2),f_(a,(1,0,0),-.2),nn,TRIM,BROWN,0,None,.6)
            for j in range(6):t=(j+.5)/6;g=lambda t:tuple(a[q]+(b[q]-a[q])*t for q in range(3));m.quad(f_(g(t-.05),(0,0,S)),f_(g(t+.05),(0,0,S)),f_(g(t+.05),(1,0,0)),f_(g(t-.05),(1,0,0)),nn,TRIM,STRAW,1)
        else:m.quad(f_(a,(0,0,S),-2.6),f_(b,(0,0,S),-2.6),f_(b,(1,0,.2),-2.6),f_(a,(1,0,.2),-2.6),nn,TRIM,BLACK,0,None,.7)
    T=Thatch(m,2.1,.62,10,15,.62,77,.17);T.ridge(34,.62,CANVAS,OAK)
    for i in range(9):                                              # 屋脊上的雕柱和长旒
        t=-.92+1.84*i/8;p=lambda d,h,z=0.:P((t,d),(1,1,h),(0,z),(-t*.62,0));big=i in(0,4,8);H=4.6 if big else 3.2
        for e in(-1,1):m.quad(p(-.09,-.2),p(.09,-.2),p(.07,H),p(-.07,H),(0,0,e),TRIM,WOOD,0);m.quad(p(0,-.2,-.09),p(0,-.2,.09),p(0,H,.07),p(0,H,-.07),(e,0,0),TRIM,WOOD,0)
        L=4.6 if big else 3.2
        for j in range(5):
            u0,u1=j/5,(j+1)/5;y=lambda u:H-.05-.35*u*u;w=lambda u:1.05*(1-.72*u);z=lambda u:.22*sin(u*5+i);c=RED if i%2==0 else LIME
            for e in(-1,1):m.quad(p(u0*L,y(u0),z(u0)),p(u1*L,y(u1),z(u1)),p(u1*L,y(u1)-w(u1),z(u1)),p(u0*L,y(u0)-w(u0),z(u0)),(0,.2,e),TRIM,c,0)
    for x in(-15.6,-8.4,-3.6,3.6,8.4,15.6):tiki(m,x,S,-hz-1.9,2.7)
    return m
def canoehut(n,f,v):
    """独木舟棚：草顶一直垂到地面，朝海敞着口，船头探出来"""
    m=Module()
    for i in range(-2,3):
        for x in(-1,1):m.box((x,-.12),(x,.12),(0,0,-.6),(1,0,-.05),(0,i*1.95-.12),(0,i*1.95+.12),WALL,0,0,'fblr')
    shedroof(m,'z',1.45,.9,8,v+20,.7);vaa_(m,0,-1.6,6.4,.62,OAK,v);return m
def boathouse(n,f,v):
    """造船的长草棚：高柱，两头敞，里头堆着整根的独木和船板"""
    m=Module()
    for i in range(-4,5):
        for x in(-1,1):m.box((x,-.2),(x,.2),(0,0,-.8),(1,0,-.45),(0,i*1.95-.2),(0,i*1.95+.2),WALL,0,0,'fblr')
    for x in(-1,1):m.box((x,-.16),(x,.16),(1,0,-.82),(1,0,-.50),-1,1,TRIM,WOOD,1,'lrtd')
    shedroof(m,'z',.80,1.5,11,33,1.2);r=Random(2)
    for i in range(5):cone_log(m,(-2.6+i*.75,.34,-9.5),(-2.6+i*.75,.34,1.5),.34)
    for i in range(3):cone_log(m,(-2.2+i*.75,.94,-9.0),(-2.2+i*.75,.94,1.),.32)
    for i in range(7):bar(m,(2.6+r.uniform(-.1,.1),.15+i*.14,-8.9),(2.6+r.uniform(-.1,.1),.15+i*.14,-2.),1.1,.10,STRAW if i%2 else OAK,1)
    return m
def cone_log(m,a,b,q,c=OAK,rk=1):
    """圆木，沿 z"""
    for i in range(7):
        u,w=i*2*pi/7,(i+1)*2*pi/7;f=lambda t,p:A(p[0]+cos(t)*q,p[1]+sin(t)*q,p[2]);m.quad(f(u,a),f(w,a),f(w,b),f(u,b),(cos(u+.45),sin(u+.45),0),TRIM,c,rk);m.tri([f(u,a),f(w,a),A(*a)],(0,0,-1),TRIM,STRAW,rk)
def hullpart(L,w,h,stern=1.9,bow=.9):
    """一条船身：z 从船头 -L/2 到船尾 +L/2"""
    def at(t,s):
        u=2*t-1;b=w*max(0.,1-abs(u)**2.8)**.62+.03;top=h+(bow*max(0,-u)**4 if u<0 else stern*u**5);k=.55*h*abs(u)**5;return b*sin(s*pi/2)**.7,k+(top-k)*(1-cos(s*pi/2))**.8,-L/2+L*t
    return at
def onehull(m,x0,y0,L,w,h,stern,bow,mat,cols,N=16,J=4,rk=0,stripe=None,at=None,open_=True):
    at=at or hullpart(L,w,h,stern,bow)
    for i in range(N):
        a,b=i/N,(i+1)/N
        for j in range(J):
            p,q=j/J,(j+1)/J
            for s in(-1,1):
                e=lambda t,g:(lambda v:A(x0+s*v[0],y0+v[1],v[2]))(at(t,g));va,vb,vd=(np.array(at(*k)) for k in((a,p),(b,p),(a,q)));n=np.cross(vb-va,vd-va);n=n/max(1e-6,np.linalg.norm(n));n=n if n[0]>0 else -n
                m.quad(e(a,p),e(b,p),e(b,q),e(a,q),(s*n[0],n[1],n[2]),mat,(stripe if stripe is not None and j==J-1 else cols[(i+j)%len(cols)]) if mat==TRIM else 0,rk,None,.9+.1*((i*3+j)%2))
                if open_ and j>=J-2:m.quad(e(a,p),e(b,p),e(b,q),e(a,q),(-s*n[0],.4,-n[2]),mat,BROWN if mat==TRIM else 0,rk+1,None,.5)
    if not open_:
        for i in range(N):
            a,b=i/N,(i+1)/N;f=lambda t,s:(lambda v:A(x0+s*v[0],y0+v[1]-.12,v[2]))(at(t,1));m.quad(f(a,-1),f(b,-1),f(b,1),f(a,1),(0,1,0),TRIM,OAK,rk,None,.75)
    return at
def vaa_(m,x,z,L,w,col,v):
    """带舷外浮木的独木舟，头尾翘起"""
    sub=Module();onehull(sub,0,.25,L,w*.62,.62,.75,.35,TRIM,(col,BROWN if v&1 else col),12,3,0,LIME if v%3==0 else RED if v%3==1 else None);s=1 if v&1 else -1
    for q in(-1.1,.9):bar(sub,(-.4*s,.92,q),(2.0*s,.62,q),.09,.09,OAK,1)
    bar(sub,(1.95*s,.36,-2.4),(1.95*s,.36,1.9),.17,.17,OAK,0)
    for q in(-1.8,-.2,1.4):bar(sub,(-.34,.82,q),(.34,.82,q),.20,.05,STRAW,1)
    for part,to in zip(sub.rank,m.rank):
        for q in part:V=pack.unpack(q);to.append(pack.pack(round(V[0]+x*256),V[1],round(V[2]+z*256),*V[3:]))
def vaa(n,f,v):m=Module();vaa_(m,0,0,(6.6,7.8,5.8,7.2)[v&3],.62,(OAK,BROWN,WOOD,OAK)[v&3],v);return m
def twin(n,f,v):
    """船坞里那一对船身：船脊、肋骨是木料，船板（墙料）一道道往上拼"""
    m=Module();L=21.
    for x in(-1.95,1.95):
        at=hullpart(L,.86,1.75,2.5,1.1)
        for i in range(14):a,b=at(i/14,0),at((i+1)/14,0);bar(m,(x,a[1]+.10,a[2]),(x,b[1]+.10,b[2]),.30,.26,WOOD,0)
        for i in range(1,18):
            t=i/18;q=[at(t,s) for s in(0,.3,.55,.8,1.)]
            for s in(-1,1):
                for a,b in zip(q,q[1:]):bar(m,(x+s*a[0]*.94,a[1]+.06,a[2]),(x+s*b[0]*.94,b[1]+.06,b[2]),.13,.13,OAK,0 if i%2 else 1)
        onehull(m,x,0,L,.86,1.75,2.5,1.1,WALL,(0,),18,6,0,None,at)
    return m
def deck(n,f,v):
    """装到两条船身上的横梁、台板、桅座、草篷"""
    m=Module()
    for z in(-5.5,-3.2,-.9,1.4,3.7):bar(m,(-3.1,.05,z),(3.1,.05,z),.24,.24,OAK,0);[bar(m,(x-.35,.2,z),(x+.35,.2,z),.32,.12,CANVAS,2) for x in(-1.95,1.95)]
    for k in range(6):x=-.96+k*.385;bar(m,(x,.24,-3.4),(x,.24,3.9),.35,.09,STRAW if k%3 else OAK,1)
    for x in(-.9,.9):
        for z in(1.2,3.4):bar(m,(x,.3,z),(x,1.9,z),.12,.12,OAK,1)
    for s in(-1,1):m.quad(A(s*1.25,1.6,.8),A(s*1.25,1.6,3.8),A(0,2.6,3.8),A(0,2.6,.8),(s*.6,.8,0),ROOF,0,0)
    bar(m,(0,.2,-3.),(0,2.1,-3.),.42,.42,WOOD,1);return m
def claw(m,x,z,y0,H,W,tone,lean=.10,yaw=.35,seed=0):
    """蟹爪帆：两根弯桁夹着一张编席大帆，顶边往里弯成月牙"""
    c,s=cos(yaw),sin(yaw)
    def at(u,v):                                                   # u 0 前桁 1 后桁；v 0 帆脚 1 帆顶
        a=v**1.05;w=W*(.05+.95*sin(min(1.,v*1.02)*pi*.5)**1.25)*(1-.10*v);y=y0+H*(v*(1-.30*sin(pi*u)*v**4))*(1+.05*(u-.5));q=(u-.42)*w+lean*H*v*.6;bul=.55*sin(pi*u)*sin(pi*min(1,v*.95));return (x+s*q+c*bul,y,z+c*q-s*bul)
    U,V=7,9
    for i in range(U):
        for j in range(V):
            p=[at(*k) for k in((i/U,j/V),((i+1)/U,j/V),((i+1)/U,(j+1)/V),(i/U,(j+1)/V))];n=np.cross(np.subtract(p[1],p[0]),np.subtract(p[3],p[0]));n=n/max(1e-6,np.linalg.norm(n))
            for e in(-1,1):m.quad(*[A(*q) for q in p],tuple(e*n),TRIM,(tone if (i+j+seed)%5 else STRAW),0,None,.95 if e>0 else .85)
    for u in(0,1):
        q=[at(u,k/8) for k in range(9)]
        for a,b in zip(q,q[1:]):bar(m,a,b,.15,.15,OAK,0)
def pahi(n,f,v):
    """双体大帆船。v 1 帆收着；0 两面蟹爪帆张着。水面在 0"""
    m=Module();L=22.
    for x in(-2.0,2.0):onehull(m,x,-.75,L,.95,2.1,3.0,1.3,TRIM,(WOOD,BROWN,WOOD),18,4,0,LIME if v&2 else RED);bar(m,(x,1.2,-11.),(x,2.9,-11.9),.20,.26,WOOD,0);bar(m,(x,4.0,10.6),(x,6.4,11.4),.24,.30,WOOD,0);ab(m,x-.22,x+.22,6.2,6.9,11.2,11.7,RED,1)
    for z in(-6.5,-4.,-1.5,1.,3.5,6.):bar(m,(-3.4,1.5,z),(3.4,1.5,z),.24,.24,OAK,0)
    for k in range(8):x=-2.4+k*.69;bar(m,(x,1.68,-6.6),(x,1.68,6.2),.62,.09,STRAW if k%3 else OAK,0)
    for s in(-1,1):m.quad(A(s*2.0,2.9,2.0),A(s*2.0,2.9,6.6),A(0,4.4,6.6),A(0,4.4,2.0),(s*.6,.8,0),ROOF,0,0)
    for z in(2.0,6.6):m.tri([A(-1.8,2.9,z),A(1.8,2.9,z),A(0,4.3,z)],(0,0,-1 if z<3 else 1),TRIM,STRAW,0);ab(m,-1.5,1.5,1.7,3.,z-.05,z+.05,STRAW,0,'fb')
    for x in(-1.5,1.5):ab(m,x-.05,x+.05,1.7,3.,2.,6.6,STRAW,0,'lr')
    for z,H,W in((-4.6,11.5,6.6),(.6,13.0,7.4)):
        bar(m,(0,1.6,z),(0,1.6+H*.80,z-.2),.24,.24,WOOD,0)
        if v&1:bar(m,(.3,2.2,z+.2),(.5,2.2+H*.9,z+1.9),.46,.40,CANVAS,0);bar(m,(.3,2.1,z+.1),(.5,2.4+H*.95,z+2.),.16,.16,OAK,1)
        else:claw(m,.15,z,2.,H,W,CANVAS,.10,.42 if v==0 else -.3,int(z)+9)
        for x in(-3.2,3.2):bar(m,(0,1.6+H*.74,z-.2),(x,1.6,z+2.2),.05,.05,STRAW,1)
        for j in range(4):u0,u1=j/4,(j+1)/4;[m.quad(A(0,1.6+H*.82+.4-.2*u0,z+u0*2.4),A(0,1.6+H*.82+.4-.2*u1,z+u1*2.4),A(0,1.6+H*.82+.1-.05*u1,z+u1*2.4),A(0,1.6+H*.82-.05*u0,z+u0*2.4),(e,0,0),TRIM,RED,0) for e in(-1,1)]
        bar(m,(0,1.6+H*.78,z-.2),(0,2.1+H*.84,z-.2),.12,.12,WOOD,1)
    return m
def fata(n,f,v):
    """0 架空粮仓 1 神屋（更高更尖，挂红白布）2 供台：架子上堆着面包果、香蕉、猪"""
    m=Module();h=(1.9,2.5,1.7)[v];x0,z0=((1.7,1.3),(1.5,1.7),(1.8,1.0))[v]
    for x in(-x0,x0):
        for z in(-z0,z0):cone(m,x,z,-.6,.15,.15,h,.13,.13,TRIM,WOOD,0,7);cone(m,x,z,h-.5,.42,.42,h-.36,.30,.30,TRIM,OAK,1,8)
    ab(m,-x0-.4,x0+.4,h,h+.16,-z0-.4,z0+.4,OAK,0,'fblrtd')
    if v==2:
        r=Random(4)
        for i in range(34):x,z=r.uniform(-x0,x0),r.uniform(-z0,z0);q=r.uniform(.13,.24);ab(m,x-q,x+q,h+.16,h+.16+r.uniform(.2,.6),z-q,z+q,(GREEN,STRAW,BROWN,GREEN,OAK)[i%5],0 if i%2 else 1)
        return m
    y=h+.16;t=y+(1.25 if v==0 else 1.5);ab(m,-x0,x0,y,t,-z0,z0,BROWN,0,'fblr',.8)
    for i in range(9):x=-x0+.1+i*(2*x0-.2)/8;ab(m,x-.07,x+.07,y,t,-z0-.05,-z0,STRAW,1,'f')
    ab(m,-.36,.36,y+.1,t-.1,-z0-.09,-z0-.04,BLACK if v==0 else RED,1,'f');up_=2.0 if v==0 else 3.4;ox,oz=x0+.65,z0+.65;rx=x0*.45 if v==0 else .1
    for q in range(4):                                             # 四坡草顶，三层
        for k in range(4):
            a,b=k/4,(k+1)/4;e=lambda t_,s,l:(ox+(rx-ox)*t_+l,oz*(1-t_)+l);(xa,za),(xb,zb)=e(a,0,.10),e(b,0,0);ya,yb=t-.25+(up_+.25)*a+.05,t-.25+(up_+.25)*b
            if q<2:s=-1 if q==0 else 1;m.quad(A(-xa,ya,s*za),A(xa,ya,s*za),A(xb,yb,s*zb),A(-xb,yb,s*zb),(0,.6,s*.8),ROOF,0,0);m.quad(A(-xa,ya-.18,s*za),A(xa,ya-.18,s*za),A(xa,ya,s*za),A(-xa,ya,s*za),(0,0,s),TRIM,BROWN,1,None,.8)
            else:s=-1 if q==2 else 1;m.quad(A(s*xa,ya,-za),A(s*xa,ya,za),A(s*xb,yb,zb),A(s*xb,yb,-zb),(s*.8,.6,0),ROOF,0,0);m.quad(A(s*xa,ya-.18,-za),A(s*xa,ya-.18,za),A(s*xa,ya,za),A(s*xa,ya,-za),(s,0,0),TRIM,BROWN,1,None,.8)
    ab(m,-rx-.2,rx+.2,t+up_-.05,t+up_+.18,-.18,.18,CANVAS,1)
    if v==1:
        bar(m,(0,t+up_,0),(0,t+up_+1.5,0),.10,.10,WOOD,1)
        for s in(-1,1):
            for x in(-1.1,0,1.1):ab(m,x-.3,x+.3,y-1.2,y+.0,s*(z0+.42)-.02,s*(z0+.42)+.02,RED if x else LIME,1,'fb')
    return m
def bits(n,f,v):
    """0 三块雕板 1 火把 2 石矮墙（按 w 拉长）3 芋田 4 火塘地炉 5 晾网 6 旗杆长旒 7 大鼓 8 晒树皮布 9 大木雕像 10 立石 11 坐垫和卡瓦盆 12 珊瑚石堆的灯座 13 圆木料"""
    m=Module();r=Random(v*19+3)
    if v==0:[unu(m,x,0,r.uniform(-.1,.1),h,i) for i,(x,h) in enumerate(((-1.,2.7),(0,3.3),(1.,2.8)))]
    if v==1:bar(m,(0,-.4,0),(0,2.1,0),.11,.11,WOOD,0);cone(m,0,0,2.0,.09,.09,2.45,.19,.19,TRIM,STRAW,0,7);cone(m,0,0,2.45,.17,.17,2.62,.05,.05,TRIM,RED,1,7);bar(m,(-.12,1.95,0),(.12,1.95,0),.10,.10,CANVAS,2)
    if v==2:
        m.box(-1,1,(0,0,-.8),(0,0,.72),(0,-.42),(0,.42),WALL,0,0,'fblrt')
        for i in range(11):x=-1+2*(i+.5)/11;q=r.uniform(.055,.085);m.box((x-q,0),(x+q,0),(0,0,.66),(0,0,.86+r.uniform(0,.16)),(0,-.36),(0,.34),TRIM,(STONE,COPE,GREY)[i%3],1,'fblrt')
    if v==3:
        ab(m,-3.1,3.1,-.3,.10,-2.3,2.3,BROWN,0,'fblrt',.7)
        for i in range(8):
            for j in range(5):
                x,z=-2.6+i*.74+r.uniform(-.12,.12),-1.8+j*.9+r.uniform(-.1,.1);h=r.uniform(.5,.85)
                for k in range(4):
                    a=k*1.57+r.uniform(-.4,.4);c,s=cos(a),sin(a);L=r.uniform(.34,.5);tip=A(x+c*L*1.35,h-.16,z+s*L*1.35);m.tri([A(x+c*.1,h,z+s*.1),A(x+c*L*.7-s*.24,h+.06,z+s*L*.7+c*.24),tip],(0,1,0),TRIM,GREEN,0 if k<2 else 1);m.tri([A(x+c*.1,h,z+s*.1),A(x+c*L*.7+s*.24,h+.06,z+s*L*.7-c*.24),tip],(c*.3,1,s*.3),TRIM,GREEN,0 if k<2 else 1,None,.75);bar(m,(x,0,z),(x+c*.12,h,z+s*.12),.035,.035,STRAW,2)
    if v==4:
        for i in range(9):a=i*2*pi/9;q=.17+.05*(i%3);ab(m,cos(a)*.8-q,cos(a)*.8+q,-.1,.24,sin(a)*.8-q,sin(a)*.8+q,(GREY,STONE,COPE)[i%3],0)
        ab(m,-.55,.55,-.05,.06,-.55,.55,BLACK,0,'t');[bar(m,(cos(a)*.5,.08,sin(a)*.5),(-cos(a)*.4,.22,-sin(a)*.4),.10,.10,BROWN,1) for a in(.3,1.4,2.5)]
    if v==5:
        for x in(-2.6,0,2.6):bar(m,(x,-.4,0),(x,2.3,0),.10,.10,OAK,0)
        bar(m,(-2.8,2.2,0),(2.8,2.2,0),.07,.07,OAK,0)
        for i in range(22):x=-2.6+i*.247;bar(m,(x,2.2,0),(x+.10,.65+.35*abs(sin(i*.55)),.14),.025,.025,CANVAS,1)
        for k in range(5):y=2.0-k*.28;bar(m,(-2.6,y,.03),(2.6,y-.05,.05),.025,.025,CANVAS,1)
    if v==6:
        cone(m,0,0,-.5,.13,.13,9.,.06,.06,TRIM,WOOD,0,7)
        for j in range(9):
            u0,u1=j/9,(j+1)/9;y=lambda u:8.9-.9*u*u;w=lambda u:1.25*(1-.75*u);z=lambda u:.42*sin(u*6.5)*(.2+u)
            for e in(-1,1):m.quad(A(u0*4.6,y(u0),z(u0)),A(u1*4.6,y(u1),z(u1)),A(u1*4.6,y(u1)-w(u1),z(u1)),A(u0*4.6,y(u0)-w(u0),z(u0)),(0,.2,e),TRIM,LIME if j in(3,6) else RED,0)
        ab(m,-.16,.16,8.95,9.35,-.16,.16,LIME,1)
    if v==7:
        for x in(-.8,.8):
            cone(m,x,0,.0,.34,.34,.35,.28,.28,TRIM,WOOD,0,9);cone(m,x,0,.35,.34,.34,1.25,.36,.36,TRIM,RED if x<0 else OAK,0,9);m.box((0,x-.3),(0,x+.3),(0,0,1.24),(0,0,1.27),(0,-.3),(0,.3),TRIM,CANVAS,0,'t')
    if v==8:
        for x in(-2.2,2.2):bar(m,(x,-.4,0),(x,2.1,0),.09,.09,OAK,0)
        bar(m,(-2.4,2.05,0),(2.4,2.05,0),.07,.07,OAK,0);x=-2.0
        for c in(LIME,CANVAS,RED):
            w=1.2;[m.quad(A(x,.5,.1),A(x+w,.45,-.05),A(x+w,2.05,0),A(x,2.05,0),(0,.1,e),TRIM,c,0) for e in(-1,1)]
            for k in range(4):ab(m,x+.1+k*.28,x+.24+k*.28,.8,1.8,-.09,-.06,BROWN if c!=RED else LIME,2,'f')
            x+=w+.12
    if v==9:tiki(m,0,0,0,3.6)
    if v==10:
        for a,b,c,d in((-1,-1,1,-1),(1,-1,1,1),(1,1,-1,1),(-1,1,-1,-1)):m.quad(A(a*.55,-.5,b*.28),A(c*.55,-.5,d*.28),A(c*.40,2.3+.25*c,d*.18),A(a*.40,2.3+.25*a,b*.18),((a+c)/2,.12,(b+d)/2),TRIM,GREY,0)
        m.quad(A(-.4,2.05,-.18),A(.4,2.55,-.18),A(.4,2.55,.18),A(-.4,2.05,.18),(0,1,0),TRIM,STONE,0)
    if v==11:
        ab(m,-2.4,2.4,.0,.05,-1.6,1.6,STRAW,0,'t');cone(m,0,0,.05,.30,.30,.42,.62,.62,TRIM,WOOD,0,10);ab(m,-.42,.42,.34,.36,-.42,.42,BROWN,0,'t')
        for x,z in((-1.7,-.9),(-1.8,.6),(1.7,-.7),(1.6,.8),(0,1.3)):cone(m,x,z,.05,.26,.26,.24,.22,.22,TRIM,OAK,1,7);ab(m,x-.2,x+.2,.24,.26,z-.2,z+.2,CANVAS,1,'t')
    if v==12:cone(m,0,0,-.3,.8,.8,.9,.5,.5,TRIM,COPE,0,8);cone(m,0,0,.9,.5,.5,1.05,.62,.62,TRIM,STONE,0,8);ab(m,-.36,.36,1.0,1.06,-.36,.36,BLACK,0,'t')
    if v==13:
        for k in range(4):cone_log(m,(-.9+k*.62,.3,-3.2),(-.9+k*.62,.3,3.2),.30,OAK,0)
        for k in range(3):cone_log(m,(-.6+k*.62,.83,-3.),(-.6+k*.62,.83,3.1),.29,BROWN,0)
    return m
def step(n,f,v):
    """石祭坛的一级：四面石墙，顶面铺小石，边上一道珊瑚石压条"""
    m=Module();r=Random(v);h=1.6
    for sd in'fblr':slab(m,sd,(-1,0),(1,0),(0,0,-1.),(0,0,h),0,0,WALL,0,0,(.66,.66,1.,1.))
    m.quad(P(-1,(0,0,h),-1),P(1,(0,0,h),-1),P(1,(0,0,h),1),P(-1,(0,0,h),1),(0,1,0),WALL,0,0,None,.92);return m
def crown(n,f,v):
    """坛顶：木雕大鸟展着翅，两边立雕板和高旗"""
    m=Module();bar(m,(0,-.3,0),(0,3.4,0),.26,.26,WOOD,0);bar(m,(0,3.5,1.0),(0,3.9,-1.2),.55,.55,WOOD,0);bar(m,(0,3.9,-1.1),(0,4.5,-1.7),.30,.30,WOOD,0);bar(m,(0,4.5,-1.6),(0,4.35,-2.35),.16,.18,LIME,0)
    for s in(-1,1):
        for k in range(5):bar(m,(s*(.2+k*.55),3.6+k*.36-.04*k*k,.1),(s*(.55+k*.60),3.2+k*.30,1.25+.08*k),.50,.09,(RED,LIME,WOOD)[k%3],0)
        bar(m,(s*.2,3.7,0),(s*2.9,4.9,.2),.16,.18,WOOD,0)
    for k in(-1,0,1):bar(m,(k*.2,3.5,.9),(k*.55,3.55,2.3),.34,.08,RED if k else LIME,0)
    for i,(x,h) in enumerate(((-4.6,3.2),(-3.4,3.9),(3.4,3.9),(4.6,3.2))):unu(m,x,0,0,h,i)
    return m
FORMS.update({'oval':(oval,8,(5,7,9),(1,)),'chief':(chief,2,(9,),(1,)),'market':(market,2,(9,),(1,)),'great':(great,1,(9,),(1,)),'canoehut':(canoehut,2,(2,),(1,)),'boathouse':(boathouse,1,(2,),(1,)),'vaa':(vaa,4,(2,),(1,)),'twin':(twin,1,(2,),(1,)),'deck':(deck,1,(2,),(1,)),'pahi':(pahi,4,(2,),(1,)),'fata':(fata,3,(2,),(1,)),'tbits':(bits,14,(2,),(1,)),'step':(step,1,(2,),(1,)),'dais':(dais,5,(2,),(1,)),'crown':(crown,1,(2,),(1,))})
