"""大本营·日本的房子：町屋、土藏、天守、五重塔、门和围墙、造船的工棚。"""
from kit import *
from kit import cone
def crest(m,x0,x1,h=.42,w=.24,r=1):
    """叠了几层的屋脊，两头立鬼瓦"""
    for k,(a,b,q,mat,aux) in enumerate(((-.06,.10,1.,TRIM,LIME),(.10,.24,.82,TRIM,GREY),(.24,h,.66,ROOF,1))):
        for z in(-1,1):m.quad(P(x0,(1,1,a),(0,z*w*q)),P(x1,(1,1,a),(0,z*w*q)),P(x1,(1,1,b),(0,z*w*q*.92)),P(x0,(1,1,b),(0,z*w*q*.92)),(0,.15,z),mat,aux,r)
    m.quad(P(x0,(1,1,h),(0,-w*.6)),P(x1,(1,1,h),(0,-w*.6)),P(x1,(1,1,h),(0,w*.6)),P(x0,(1,1,h),(0,w*.6)),(0,1,0),ROOF,1,r)
    for x,q in((x0,-1),(x1,1)):
        m.box((x[0],x[1]-.10),(x[0],x[1]+.10),(1,1,-.12),(1,1,h+.22),(0,-w*1.25),(0,w*1.25),TRIM,GREY,r,'fblrt');m.box((x[0],x[1]-.07),(x[0],x[1]+.07),(1,1,h+.2),(1,1,h+.52),(0,-w*.45),(0,w*.45),TRIM,GREY,r,'fblrt')
def tiled(m,n,out=.85,verge=.42,plank=False,seed=0):
    """双坡大顶：檐口缓、近脊陡，有厚度。plank：木板顶压横木和石头"""
    x0,x1=(-1,-verge),(1,verge);low=(1,0,-out*.42);mid=(1,.40,.02);top=(1,1,0)
    for z in(-1,1):
        e=(z,z*out);zz=(z*.5,z*out*.42)
        m.quad(P(x0,low,e),P(x1,low,e),P(x1,mid,zz),P(x0,mid,zz),(0,1,z*.8),ROOF,0,0,None,1.,1);m.quad(P(x0,mid,zz),P(x1,mid,zz),P(x1,top,0),P(x0,top,0),(0,1,z*1.2),ROOF,0,0,None,1.,1)
        q=(low[0],low[1],low[2]-.17);m.quad(P(x0,q,e),P(x1,q,e),P(x1,low,e),P(x0,low,e),(0,0,z),TRIM,WOOD,1,None,.75);m.quad(P(x0,q,e),P(x1,q,e),P(x1,(1,0,.05),z),P(x0,(1,0,.05),z),(0,-1,0),TRIM,OAK,1,None,.5)
        rafters(m,z,x0,x1,n*4,low,out)
        if not plank:ribs(m,z,x0,x1,n*5,low,top,e,0,(mid,zz))
        else:
            r=Random(seed)
            for t in(.10,.34,.62,.88):                              # 横木一道道，石头压在上头
                a=lambda s,dy:(P((s[0],s[1]),(1,(t/.4 if t<.4 else 1)*.40*(1 if t<.4 else 1)+(0 if t<.4 else (t-.4)/.6*.60),(low[2]*(1-t/.4) if t<.4 else 0)+dy),((z*(1-.5*t/.4) if t<.4 else z*.5*(1-(t-.4)/.6)),z*out*((1-.58*t/.4) if t<.4 else .42*(1-(t-.4)/.6)))))
                m.quad(a(x0,.02),a(x1,.02),a(x1,.15),a(x0,.15),(0,.4,z),TRIM,OAK,1)
                k=n*2+1
                for i in range(k):
                    s=-1+(i+.5+r.uniform(-.25,.25))*2/k;c=a((s,0),.10);g=r.uniform(.15,.24)
                    for j in range(6):
                        p,w=j*pi/3,(j+1)*pi/3;f=lambda u,rr,yy:P((c.x[0],c.x[1]+cos(u)*rr),(c.y[0],c.y[1],c.y[2]+yy),(c.z[0],c.z[1]+sin(u)*rr));nn=(cos(p+.5),.35,sin(p+.5))
                        m.quad(f(p,g,-.05),f(w,g,-.05),f(w,g*.72,g*.75),f(p,g*.72,g*.75),nn,TRIM,GREY if (i+j)%3 else BROWN,2,None,.8);m.tri([f(p,g*.72,g*.75),f(w,g*.72,g*.75),f(0,0,g*.9)],(0,1,0),TRIM,STONE,2,None,.55)
    for x in(-1,1):
        m.tri([P(x,(1,0,0),-1),P(x,(1,0,0),1),P(x,(1,.97,0),0)],(x,0,0),WALL,0,0,None,.82);X=(x,x*verge)
        for z in(-1,1):                                            # 封檐板，跟着屋面折
            e=(z,z*out);zz=(z*.5,z*out*.42);d=lambda y,q=.26:(y[0],y[1],y[2]-q)
            m.quad(P(X,d(low),e),P(X,low,e),P(X,mid,zz),P(X,d(mid),zz),(x,0,0),TRIM,WOOD,1,None,.85);m.quad(P(X,d(mid),zz),P(X,mid,zz),P(X,top,0),P(X,d(top,.34),0),(x,0,0),TRIM,WOOD,1,None,.85)
            m.quad(P(X,d(low),e),P(X,d(mid),zz),P(x,(1,.38,-.1),(z*.5,0)),P(x,(1,0,0),z),(0,-1,0),TRIM,OAK,1,None,.45);m.quad(P(X,d(mid),zz),P(X,d(top,.34),0),P(x,(1,.95,0),0),P(x,(1,.38,-.1),(z*.5,0)),(0,-1,0),TRIM,OAK,1,None,.45)
        o=lambda q:(x,x*q)                                          # 山墙上露着的梁柱
        a,b=sorted((o(.02),o(.10)),key=lambda t:t[1])
        m.box(a,b,(1,0,-.12),(1,0,.12),-1,1,TRIM,WOOD,1,'fblrt');m.box(a,b,(1,.42,-.09),(1,.42,.09),(-.52,0),(.52,0),TRIM,WOOD,1,'lrt');m.box(a,b,(1,0,.1),(1,.93,0),(0,-.10),(0,.10),TRIM,WOOD,1,'fblr')
        for z in(-.45,.45):m.box(a,b,(1,0,.1),(1,.46,0),(z,-.07),(z,.07),TRIM,WOOD,1,'fblr')
    if plank:m.ridge(x0,x1,.22,.3,TRIM,WOOD,False)
    else:crest(m,x0,x1)
def pent(m,n,y,out,plank=False):
    """腰檐：楼下临街那一道"""
    a=(y[0],y[1],y[2]+.62);b=(y[0],y[1],y[2]-.02);x0,x1=(-1,-.25),(1,.25);e=(-1,-out)
    m.quad(P(x0,b,e),P(x1,b,e),P(x1,a,-1),P(x0,a,-1),(0,.85,-.5),ROOF,0,0);q=(b[0],b[1],b[2]-.15);m.quad(P(x0,q,e),P(x1,q,e),P(x1,b,e),P(x0,b,e),(0,0,-1),TRIM,WOOD,1,None,.7);m.quad(P(x0,q,e),P(x1,q,e),P(x1,(y[0],y[1],y[2]+.1),-1),P(x0,(y[0],y[1],y[2]+.1),-1),(0,-1,0),TRIM,OAK,1,None,.45)
    if not plank:ribs(m,-1,x0,x1,n*5,b,a,e,-1,None,0)
    rafters(m,-1,x0,x1,n*4,(b[0],b[1],b[2]+.06),out);m.box(x0,x1,(a[0],a[1],a[2]-.06),(a[0],a[1],a[2]+.12),(-1,-.16),-1,TRIM,LIME if not plank else WOOD,1,'flrt')
    for x,s in((x0,-1),(x1,1)):m.tri([P(x,q,e),P(x,(a[0],a[1],a[2]),-1),P(x,(y[0],y[1],y[2]),-1)],(s,0,0),TRIM,WOOD,1)
CLOTH=(BLUE,RED,GREEN,BROWN,CANVAS)
def shop(n,f,v):
    """临街的町屋。v 低两位：0 格子窗 1 开门做生意 2 半边格子半边门 3 木板顶的小户；高位换花样"""
    m=Module();k=v&3;r=Random(v*31+n*7+f);plank=k==3;up=f>1;y=(1/ (1.12+f-1)*1.12 if up else 1)
    m.walls(n,f,1 if k==1 else 0,2);g=(y,0,0)
    # 柱、梁、地栿，凸在墙外
    for i in range(n+1):
        x=-1+2*i/n;m.box((x,-.09),(x,.09),(0,0,0),(1,0,-.05),(-1,-.10),(-1,.02),TRIM,WOOD,1,'flr')
    for h in ((0,0,.22),(y,0,-.32) if up else (1,0,-.35)):m.box((-1,-.04),(1,.04),h,(h[0],h[1],h[2]+.2),(-1,-.12),-1,TRIM,WOOD,1,'flrtd')
    for x in(-1,1):                                               # 侧面的柱和板条
        for z in(-1,-.34,.33,1):a,b=sorted(((x,x*.0),(x,x*.07)),key=lambda t:t[1]);m.box(a,b,(0,0,0),(1,0,0),(z,-.08),(z,.08),TRIM,WOOD,1,'fblr')
        for t in range(1,13):z=-1+2*t/13;a,b=sorted(((x,x*.0),(x,x*.045)),key=lambda q:q[1]);m.box(a,b,(0,0,.1),(y*.86,0,0),(z,-.03),(z,.03),TRIM,OAK,2,'fblr')
    door=r.randrange(n);top=(y,0,-.35) if up else (1,0,-.4)
    for i in range(n):
        a,b=-1+2*i/n,-1+2*(i+1)/n;c=(a+b)/2;at=lambda t,q=0.:(a+(b-a)*t,q)
        lattice=k==0 and i!=door or k==2 and i%2==0 and i!=door or k==3 and i!=door
        if lattice:                                               # 千本格子
            m.box(at(0,.12),at(1,-.12),(0,0,.42),(0,0,.56),(-1,-.20),-1,TRIM,WOOD,1,'flrtd')
            for t in range(9):m.box(at((t+.5)/9,-.035),at((t+.5)/9,.035),(0,0,.55),(top[0],0,top[2]-.15),(-1,-.17),(-1,-.10),TRIM,WOOD,2,'flr')
            for h in(.5,.82):m.box(at(0,.1),at(1,-.1),(y*h,0,-.03),(y*h,0,.03),(-1,-.15),(-1,-.12),TRIM,WOOD,2,'ft')
        else:
            col=CLOTH[(v*3+n+f)%5];w=4                                # 暖帘，一幅幅垂着
            for t in range(w):m.quad(P(at((t+.08)/w,.05),(top[0],0,top[2]-1.05),(-1,-.24-.05*(t&1))),P(at((t+.92)/w,-.02),(top[0],0,top[2]-1.0),(-1,-.21)),P(at((t+.95)/w),(top[0],0,top[2]-.05),(-1,-.18)),P(at((t+.05)/w),(top[0],0,top[2]-.05),(-1,-.18)),(0,.1,-1),TRIM,col if i==door or k==1 else CANVAS,1)
            if k==1:                                               # 摆货的矮台
                m.box(at(.06),at(.94),(0,0,.50),(0,0,.60),(-1,-.85),(-1,-.05),TRIM,OAK,1,'flrtd')
                for t in range(5):
                    g_=r.choice((STRAW,RED,GREEN,LIME,BROWN));m.box(at(.12+t*.165,-.13),at(.12+t*.165,.15),(0,0,.60),(0,0,.60+r.uniform(.14,.34)),(-1,-.7),(-1,-.32),TRIM,g_,2,'flrt')
            m.box(at(.1),at(.9),(0,0,.02),(0,0,.20),(-1,-.6),(-1,-.1),TRIM,COPE,1,'flrt')
    if up:                                                         # 楼上：虫笼窗，抹灰的竖条
        for i in range(n):
            a,b=-1+2*i/n,-1+2*(i+1)/n;at=lambda t,q=0.:(a+(b-a)*t,q);lo,hi=(y,0,.72),(1,0,-.42)
            m.box(at(.12),at(.88),(lo[0],0,lo[2]-.08),lo,(-1,-.13),-1,TRIM,LIME,1,'flrt');m.box(at(.12),at(.88),hi,(hi[0],0,hi[2]+.08),(-1,-.13),-1,TRIM,LIME,1,'flrtd')
            for t in range(7):m.box(at(.15+t*.117,-.05),at(.15+t*.117,.05),lo,hi,(-1,-.10),(-1,-.02),TRIM,LIME if v&4 else WOOD,2,'flr')
        pent(m,n,g,1.15,plank)
    m.box((-1,-.16),(1,.16),(0,0,-.6),(0,0,.22),(-1,-.16),(1,.16),TRIM,STONE,1,'flr',.9);m.quad(P((-1,-.16),(0,0,.22),(-1,-.16)),P((1,.16),(0,0,.22),(-1,-.16)),P((1,.16),(0,0,.22),(1,.16)),P((-1,-.16),(0,0,.22),(1,.16)),(0,1,0),TRIM,OAK,1,None,.8)
    tiled(m,n,.95,.42,plank,v)
    # 檐下挂的灯笼、招牌
    x=-1+2*(door+.5)/n;yl=(y,0,-.55) if up else (1,0,-.75)
    for q in(-.62,.62):lantern(m,(x,q),yl,(-1,-.72 if up else -.55))
    if k==1:m.box((x,.95),(x,1.06),(yl[0],0,yl[2]-.9),(yl[0],0,yl[2]+.25),(-1,-.95),(-1,-.35),TRIM,OAK,1,'fblrt')
    return m
def kura(n,f,v):
    """土藏：白灰墙，下半截黑板，厚窗扇开着，檐口叠涩。山墙临街"""
    m=Module();r=Random(v);H=(1,0,0)
    for a,b,c,d,nn in((-1,-1,1,-1,(0,0,-1)),(1,-1,1,1,(1,0,0)),(1,1,-1,1,(0,0,1)),(-1,1,-1,-1,(-1,0,0))):
        m.quad(P(a,(0,0,-6),b),P(c,(0,0,-6),d),P(c,H,d),P(a,H,b),nn,WALL,0,0,None,(.7,.7,1,1))
        def slab(t0,t1,q0,q1,y0,y1,s0,s1,mat,aux,rk,a=a,b=b,c=c,d=d,nn=nn):
            """贴在这面墙上的一块板：t 沿墙的比例，q 再挪几米，s 离墙多远"""
            X=lambda s,t,q:((a+(c-a)*t,nn[0]*s+(c-a)*.5*q),(b+(d-b)*t,nn[2]*s+(d-b)*.5*q))
            (xa,za),(xb,zb)=X(s1,t0,q0),X(s1,t1,q1);(xc,zc),(xe,ze)=X(s0,t0,q0),X(s0,t1,q1)
            m.quad(P(xa,y0,za),P(xb,y0,zb),P(xb,y1,zb),P(xa,y1,za),nn,mat,aux,rk);m.quad(P(xa,y1,za),P(xb,y1,zb),P(xe,y1,ze),P(xc,y1,zc),(0,1,0),mat,aux,rk);m.quad(P(xa,y0,za),P(xb,y0,zb),P(xe,y0,ze),P(xc,y0,zc),(0,-1,0),mat,aux,rk,None,.5)
            e=((c-a)/2,0,(d-b)/2);m.quad(P(xb,y0,zb),P(xe,y0,ze),P(xe,y1,ze),P(xb,y1,zb),e,mat,aux,rk);m.quad(P(xa,y0,za),P(xc,y0,zc),P(xc,y1,zc),P(xa,y1,za),tuple(-q for q in e),mat,aux,rk)
        slab(0,1,0,0,(0,0,-.5),(0,0,.55),0,.10,TRIM,STONE,1)
        if v&1:                                                    # 下半截竖板
            slab(0,1,0,0,(0,0,.55),(.44,0,0),0,.05,TRIM,BLACK,1)
            for i in range(15):slab(i/14,i/14,-.03,.03,(0,0,.55),(.44,0,0),.05,.085,TRIM,WOOD,2)
        else:                                                      # 海参墙：斜格白灰条
            slab(0,1,0,0,(0,0,.55),(.40,0,0),0,.04,TRIM,LEAD,1)
            for i in range(11):slab(i/10,i/10,-.05,.05,(0,0,.55),(.40,0,0),.04,.10,TRIM,LIME,2)
            for h in(.16,.24,.32,.40):slab(0,1,0,0,(h,0,-.05),(h,0,.05),.04,.10,TRIM,LIME,2)
        for h,s in((-.62,.08),(-.42,.17),(-.20,.28)):slab(0,1,-s,s,(1,0,h),(1,0,h+.22),0,s,WALL,0,1)      # 檐口叠涩
        for t in((.5,) if nn[2] else (.28,.72)):                    # 厚窗，两扇推开
            slab(t,t,-.38,.38,(.60,0,-.40),(.60,0,.42),0,.12,TRIM,LIME,1);slab(t,t,-.24,.24,(.60,0,-.28),(.60,0,.30),.12,.125,TRIM,BLACK,1);slab(t,t,.40,.82,(.60,0,-.36),(.60,0,.40),.02,.13,TRIM,LIME,1);slab(t,t,-.82,-.40,(.60,0,-.36),(.60,0,.40),.02,.13,TRIM,LIME,1)
            slab(t,t,-.55,.55,(.60,0,.62),(.60,0,.74),0,.55,TRIM,GREY,1)
    # 大门
    m.box((0,-1.15),(0,1.15),(0,0,0),(0,0,2.55),(-1,-.30),-1,TRIM,LIME,1,'flrt');m.box((0,-.85),(0,.85),(0,0,.1),(0,0,2.25),(-1,-.34),(-1,-.28),TRIM,WOOD,1,'f')
    for i in range(6):m.box((0,-.75+i*.3),(0,-.68+i*.3),(0,0,.1),(0,0,2.25),(-1,-.38),(-1,-.33),TRIM,BLACK,2,'flr')
    m.box((0,-1.35),(0,1.35),(0,0,-.3),(0,0,.16),(-1,-1.1),-1,TRIM,COPE,1,'flrt')
    m.quad(P((0,-1.7),(0,0,2.75),(-1,-1.25)),P((0,1.7),(0,0,2.75),(-1,-1.25)),P((0,1.7),(0,0,3.35),-1),P((0,-1.7),(0,0,3.35),-1),(0,.9,-.45),ROOF,0,1);m.quad(P((0,-1.7),(0,0,2.60),(-1,-1.25)),P((0,1.7),(0,0,2.60),(-1,-1.25)),P((0,1.7),(0,0,2.75),(-1,-1.25)),P((0,-1.7),(0,0,2.75),(-1,-1.25)),(0,0,-1),TRIM,WOOD,1)
    # 双坡，山墙朝街：把瓦垄横过来铺
    out=.62;low=(1,0,-out*.5)
    for x in(-1,1):
        e=(x,x*out);z0,z1=(-1,-.55),(1,.55)
        m.quad(P(e,low,z0),P(e,low,z1),P(0,(1,1,0),z1),P(0,(1,1,0),z0),(x,1,0),ROOF,0,0,None,1.,2);q=(1,0,low[2]-.2);m.quad(P(e,q,z0),P(e,q,z1),P(e,low,z1),P(e,low,z0),(x,0,0),TRIM,GREY,1);m.quad(P(e,q,z0),P(e,q,z1),P(x,(1,0,0),z1),P(x,(1,0,0),z0),(0,-1,0),TRIM,LIME,1,None,.5)
        for k in range(23):
            t=k/22;z=lambda q:(-1+2*t,-.55+1.1*t+q);w=.085
            for s in(-1,1):m.quad(P(e,low,z(s*w)),P(0,(1,1,0),z(s*w)),P(0,(1,1,.075),z(s*w*.35)),P(e,(1,0,low[2]+.075),z(s*w*.35)),(x*.55,.6,s*.75),ROOF,1,2,None,.9,2)
            m.quad(P(e,(1,0,low[2]+.075),z(-w*.35)),P(e,(1,0,low[2]+.075),z(w*.35)),P(0,(1,1,.075),z(w*.35)),P(0,(1,1,.075),z(-w*.35)),(x,1,0),ROOF,1,2,None,1.,2)
        for z,s in((z0,-1),(z1,1)):m.quad(P(e,q,z),P(e,low,z),P(0,(1,1,0),z),P(0,(1,1,-.34),z),(0,0,s),TRIM,GREY,1)
    for z,s in((-1,-1),(1,1)):m.tri([P(-1,H,z),P(1,H,z),P(0,(1,.97,0),z)],(0,0,s),WALL,0,0);m.box((0,-.3),(0,.3),(1,.42,-.3),(1,.42,.3),(z,-.06 if s<0 else 0),(z,.06 if s>0 else 0),TRIM,BLACK,1,'fblrt')
    for a,b,q,mat,aux in((-.06,.12,1.,TRIM,LIME),(.12,.30,.8,TRIM,GREY),(.30,.46,.6,ROOF,1)):
        for x in(-1,1):m.quad(P((0,x*.26*q),(1,1,a),z0),P((0,x*.26*q),(1,1,a),z1),P((0,x*.23*q),(1,1,b),z1),P((0,x*.23*q),(1,1,b),z0),(x,.2,0),mat,aux,1)
    m.quad(P((0,-.15),(1,1,.46),z0),P((0,.15),(1,1,.46),z0),P((0,.15),(1,1,.46),z1),P((0,-.15),(1,1,.46),z1),(0,1,0),ROOF,1,1)
    for z in(z0,z1):m.box((0,-.3),(0,.3),(1,1,-.12),(1,1,.86),(z[0],z[1]-.1),(z[0],z[1]+.1),TRIM,GREY,1,'fblrt')
    return m
def flared(m,s,y0,y1,o,lift,r0=0,n=9,trim=GREY):
    """一层四坡翘角的檐。s 檐内墙的比例；y0 檐口、y1 檐根；o 挑出多远（米）；lift 角上翘多少"""
    s2=s[1];s=s[0]
    for a,q,c,d,nn in((-1,-1,1,-1,(0,.8,-.6)),(1,-1,1,1,(.6,.8,0)),(1,1,-1,1,(0,.8,.6)),(-1,1,-1,-1,(-.6,.8,0))):
        N=n
        def pt(t,k):                                               # k 0 檐口 1 檐根；角上翘
            u=2*t-1;w=lift*abs(u)**3*(1-k);oo=o*(1-k)+(.0)*k;S=s*(1-k)+s2*k
            x=(a+(c-a)*t);z=(q+(d-q)*t);y=y0 if k==0 else y1
            return P((x*S,(nn[0]>0)*oo-(nn[0]<0)*oo+(0 if nn[0] else u*(1 if c>a else -1)*oo)),(y[0],y[1],y[2]+w),(z*S,(nn[2]>0)*oo-(nn[2]<0)*oo+(0 if nn[2] else u*(1 if d>q else -1)*oo)))
        dn=lambda p,h:P(p.x,(p.y[0],p.y[1],p.y[2]-h),p.z);un=lambda p,h:P(p.x,(p.y[0],p.y[1],p.y[2]+h),p.z)
        for i in range(N):
            t,w=i/N,(i+1)/N;A,B,C,D=pt(t,0),pt(w,0),pt(w,1),pt(t,1)
            m.quad(A,B,C,D,nn,ROOF,0,r0);m.quad(dn(A,.22),dn(B,.22),B,A,(nn[0],0,nn[2]),TRIM,trim,1);m.quad(dn(A,.22),dn(B,.22),dn(C,.1),dn(D,.1),(0,-1,0),TRIM,LIME if trim==GREY else trim,1,None,.55)
            for g in(.25,.75):                                      # 瓦垄
                T=t+(w-t)*g;E,F_=pt(T,0),pt(T,1);e=.07
                along=(lambda p,k:P((p.x[0],p.x[1]+k),p.y,p.z)) if nn[2] else (lambda p,k:P(p.x,p.y,(p.z[0],p.z[1]+k)))
                m.quad(along(E,-e),un(along(E,0),.09),un(along(F_,0),.09),along(F_,-e),nn,ROOF,1,1);m.quad(along(E,e),un(along(E,0),.09),un(along(F_,0),.09),along(F_,e),nn,ROOF,1,1)
        A,B=pt(0,0),pt(0,1)                                         # 戗脊
        for k in(-1,1):m.quad(P((A.x[0],A.x[1]+k*.1),A.y,A.z),P((B.x[0],B.x[1]+k*.1),B.y,B.z),un(B,.30),un(A,.34),(nn[2]*.6 or k*.6,.6,nn[0]*.6 or k*.6),TRIM,GREY,1)
def keep(n,f,v):
    """天守：打磨过的石垣，三重白壁，层层收分，翘檐，正面有千鸟破风，脊上一对金鯱"""
    m=Module();b=4.6;T=[1.,.80,.60,.0];tiers=3
    # 石垣：四折，下缓上陡
    cur=lambda t:(1-t)**1.7*3.4
    for a,q,c,d,nn in((-1,-1,1,-1,(0,.3,-1)),(1,-1,1,1,(1,.3,0)),(1,1,-1,1,(0,.3,1)),(-1,1,-1,-1,(-1,.3,0))):
        for i in range(5):
            t0,t1=i/5,(i+1)/5;y=lambda t:(0,0,-2.5+(b+2.5)*t);g=lambda p,z,t:((p,p*(cur(t)+.25)),(z,z*(cur(t)+.25)))
            A,B,C,D=[P(g(p,z,t)[0],y(t),g(p,z,t)[1]) for p,z,t in((a,q,t0),(c,d,t0),(c,d,t1),(a,q,t1))];m.quad(A,B,C,D,tuple(x/1.06 for x in nn),TRIM,STONE,0,None,(.62+.3*t0,)*4)
            for k in range(14):                                     # 石头一块块鼓出来
                r=Random(i*97+k*13+int(a*3+q*5));u=(k+r.uniform(.1,.9))/14;w=r.uniform(.55,1.05);h=r.uniform(.42,.8);tt=t0+r.uniform(.02,.12);L=lambda e,yy,o:P((a+(c-a)*u if a!=c else a,(c-a)/2*e+(a*(cur(tt)+.25+o) if a==c else 0)),(0,0,-2.5+(b+2.5)*tt+yy),(q+(d-q)*u if q!=d else q,(d-q)/2*e+(q*(cur(tt)+.25+o) if q==d else 0)))
                m.quad(L(-w,0,.10),L(w,0,.10),L(w*.9,h,.05),L(-w*.9,h,.05),tuple(x/1.06 for x in nn),TRIM,r.choice((STONE,COPE,GREY)),1,None,r.uniform(.6,.95))
    Y=lambda t,e=0.:(t,0,b*(1-t)+e)
    for k in range(tiers):
        s,s2=T[k],T[k+1];y0,y1=Y(k/tiers),Y((k+1)/tiers)
        wt=(y1[0],0,y1[2]-1.15) if k<tiers-1 else Y(1.)
        for a,q,c,d,nn in((-1,-1,1,-1,(0,0,-1)),(1,-1,1,1,(1,0,0)),(1,1,-1,1,(0,0,1)),(-1,1,-1,-1,(-1,0,0))):
            m.quad(P(a*s,y0,q*s),P(c*s,y0,d*s),P(c*s,wt,d*s),P(a*s,wt,q*s),nn,WALL,0,0,None,(.8,.8,1,1))
            o=lambda t,e,yy,g:P(((a+(c-a)*t)*s,(c-a)/2*e+nn[0]*g),yy,((q+(d-q)*t)*s,(d-q)/2*e+nn[2]*g))
            lo=(y0[0],0,y0[2]+.15);md=(y0[0],0,y0[2]+1.15)               # 下见板：墙脚一圈黑板
            m.quad(o(0,0,lo,.08),o(1,0,lo,.08),o(1,0,md,.08),o(0,0,md,.08),nn,TRIM,BLACK,1)
            N=(6,5,4)[k]
            for i in range(N):                                      # 窗：黑洞，白灰竖棂
                t=(i+.5)/N;w=.62;a0,a1=(y0[0],0,y0[2]+1.65),(y0[0],0,y0[2]+2.85);m.quad(o(t,-w,a0,.03),o(t,w,a0,.03),o(t,w,a1,.03),o(t,-w,a1,.03),nn,FACADE,3,1,[(.05,.95),(.2,.95),(.2,.1),(.05,.1)])
                for e in(-.42,-.14,.14,.42):m.quad(o(t,e-.06,a0,.10),o(t,e+.06,a0,.10),o(t,e+.06,a1,.10),o(t,e-.06,a1,.10),nn,TRIM,LIME,1)
                m.quad(o(t,-w-.1,(a1[0],0,a1[2]),.16),o(t,w+.1,(a1[0],0,a1[2]),.16),o(t,w+.1,(a1[0],0,a1[2]+.14),.16),o(t,-w-.1,(a1[0],0,a1[2]+.14),.16),nn,TRIM,LIME,1)
        if k<tiers-1:
            flared(m,(s,s2),(wt[0],0,wt[2]-.15),(y1[0],0,y1[2]+.35),1.7,.55,0,8)
            if k==0:gable(m,s,s2,wt,y1,2.9,2.7)
            if k==1:gable(m,s,s2,wt,y1,1.9,1.9)
    s=T[2];flared(m,(s,s*.62),(1,0,-.25),(1,.44,0),1.75,.6,0,8)       # 顶层歇山
    gx=(s*.62,.35)
    for z in(-1,1):
        m.quad(P((-gx[0],-gx[1]),(1,.40,0),(z*s*.62,z*.25)),P(gx,(1,.40,0),(z*s*.62,z*.25)),P(gx,(1,1,0),0),P((-gx[0],-gx[1]),(1,1,0),0),(0,.7,z*.7),ROOF,0,0);ribs(m,z,(-gx[0],-gx[1]),gx,16,(1,.40,0),(1,1,0),(z*s*.62,z*.25),0,None,0,1)
    for x in(-1,1):
        X=(x*s*.62,x*.10);m.tri([P(X,(1,.42,0),-s*.60),P(X,(1,.42,0),s*.60),P(X,(1,.96,0),0)],(x,0,0),WALL,0,0)
        for z in(-1,1):m.quad(P((x*gx[0],x*gx[1]),(1,.32,0),(z*s*.62,z*.25)),P((x*gx[0],x*gx[1]),(1,.42,0),(z*s*.62,z*.25)),P((x*gx[0],x*gx[1]),(1,1,0),0),P((x*gx[0],x*gx[1]),(1,.86,0),0),(x,0,0),TRIM,LIME,1)
        m.box((x*s*.62,x*.12-.08),(x*s*.62,x*.12+.08),(1,.62,-.3),(1,.62,.3),(0,-.25),(0,.25),TRIM,GOLD,1,'fblrt')
    crest(m,(-gx[0],-gx[1]),gx,.62,.34)
    for x in(-1,1):                                                # 金鯱：尾巴朝天
        c=lambda dx,dy,dz:P((x*gx[0],x*(gx[1]-.25)+x*dx),(1,1,.55+dy),(0,dz))
        path=[(0.,0.,.24),(-.30,.22,.27),(-.42,.62,.20),(-.26,1.05,.13),(.12,1.42,.22)]
        for (a0,h0,w0),(a1,h1,w1) in zip(path,path[1:]):
            for z in(-1,1):m.quad(c(a0-.12,h0,z*w0),c(a0+.16,h0,z*w0),c(a1+.14,h1,z*w1),c(a1-.10,h1,z*w1),(0,.2,z),TRIM,GOLD,1)
            m.quad(c(a0+.16,h0,-w0),c(a0+.16,h0,w0),c(a1+.14,h1,w1),c(a1+.14,h1,-w1),(x,.3,0),TRIM,GOLD,1);m.quad(c(a0-.12,h0,-w0),c(a0-.12,h0,w0),c(a1-.10,h1,w1),c(a1-.10,h1,-w1),(-x,.3,0),TRIM,GOLD,1)
    return m
def gable(m,s,s2,wt,y1,half,rise):
    """千鸟破风：腰檐正面坐一个三角山花"""
    for z in(-1,1):
        zz=(z*s,z*1.25);back=(z*s2,0);y=(wt[0],0,wt[2]+.10);top=(wt[0],0,wt[2]+rise)
        m.tri([P((0,-half),y,(z*s,z*.9)),P((0,half),y,(z*s,z*.9)),P((0,0),(top[0],0,top[2]-.3),(z*s,z*.9))],(0,0,z),WALL,0,0)
        for x in(-1,1):
            e,e2=(0,x*(half+.55)),(0,x*(half+.55))
            m.quad(P(e,(y[0],0,y[2]-.2),zz),P((0,0),top,zz),P((0,0),top,back),P(e2,(y[0],0,y[2]-.2),back),(x*.6,.8,0),ROOF,0,0)
            for g in range(6):
                t=(g+.5)/6;Z=lambda q:(z*(s+(s2-s)*t),z*1.25*(1-t)+q)
                m.quad(P(e,(y[0],0,y[2]-.2),Z(-.08)),P((0,0),top,Z(-.08)),P((0,0),(top[0],0,top[2]+.09),Z(0)),P(e,(y[0],0,y[2]-.11),Z(0)),(x*.6,.8,0),ROOF,1,2);m.quad(P(e,(y[0],0,y[2]-.2),Z(.08)),P((0,0),top,Z(.08)),P((0,0),(top[0],0,top[2]+.09),Z(0)),P(e,(y[0],0,y[2]-.11),Z(0)),(x*.6,.8,0),ROOF,1,2)
            f=(z*s,z*1.28);m.quad(P(e,(y[0],0,y[2]-.45),f),P(e,(y[0],0,y[2]-.15),f),P((0,0),(top[0],0,top[2]+.05),f),P((0,0),(top[0],0,top[2]-.38),f),(0,0,z),TRIM,LIME,1)
        a,b=sorted((zz,back),key=lambda t:t[0]*10+t[1]);m.box((0,-.18),(0,.18),(top[0],0,top[2]-.05),(top[0],0,top[2]+.32),a,b,TRIM,GREY,1,'fblrt');m.box((0,-.16),(0,.16),(top[0],0,top[2]-1.0),(top[0],0,top[2]-.5),(z*s,z*1.3-.03),(z*s,z*1.3+.03),TRIM,GOLD,1,'fblr')
def tower5(n,f,v):
    """五重塔：木构，层层大出檐，相轮。朱柱白壁"""
    m=Module();b=1.3;K=5
    for y0,y1,o in((-1.5,.55,1.7),(.55,b,.95)):
        m.box((-1,-o),(1,o),(0,0,y0),(0,0,y1),(-1,-o),(1,o),TRIM,COPE,0,'fblrt')
    Y=lambda t,e=0.:(t,0,b*(1-t)+e);T=[.92-.085*k for k in range(K)]+[.42]
    for k in range(K):
        s=T[k];y0,y1=Y(k/K),Y((k+1)/K);wt=(y1[0],0,y1[2]-1.55)
        for a,q,c,d,nn in((-1,-1,1,-1,(0,0,-1)),(1,-1,1,1,(1,0,0)),(1,1,-1,1,(0,0,1)),(-1,1,-1,-1,(-1,0,0))):
            m.quad(P(a*s,y0,q*s),P(c*s,y0,d*s),P(c*s,y1,d*s),P(a*s,y1,q*s),nn,WALL,0,0)
            o=lambda t,e,yy,g:P(((a+(c-a)*t)*s,(c-a)/2*e+nn[0]*g),yy,((q+(d-q)*t)*s,(d-q)/2*e+nn[2]*g));R=lambda t0,e0,t1,e1,ya,yb,g,aux,rk=1:m.quad(o(t0,e0,ya,g),o(t1,e1,ya,g),o(t1,e1,yb,g),o(t0,e0,yb,g),nn,TRIM,aux,rk)
            for t in(0,1/3,2/3,1):R(t,-.14,t,.14,y0,wt,.07,RED)
            R(0,0,1,0,(wt[0],0,wt[2]-.32),wt,.10,RED);R(0,0,1,0,y0,(y0[0],0,y0[2]+.24),.10,RED);R(.40,0,.60,0,(y0[0],0,y0[2]+.24),(wt[0],0,wt[2]-.32),.05,WOOD);R(.12,0,.24,0,(y0[0],0,y0[2]+.7),(wt[0],0,wt[2]-.5),.05,GREEN);R(.76,0,.88,0,(y0[0],0,y0[2]+.7),(wt[0],0,wt[2]-.5),.05,GREEN)
            for i,(g,h) in enumerate(((.35,.0),(.75,.28),(1.15,.56))):   # 斗拱三挑
                m.quad(o(0,-g,(wt[0],0,wt[2]+h),g),o(1,g,(wt[0],0,wt[2]+h),g),o(1,g,(wt[0],0,wt[2]+h+.2),g),o(0,-g,(wt[0],0,wt[2]+h+.2),g),nn,TRIM,RED if i&1 else OAK,1);m.quad(o(0,-g,(wt[0],0,wt[2]+h),g),o(1,g,(wt[0],0,wt[2]+h),g),o(1,0,(wt[0],0,wt[2]+h),0),o(0,0,(wt[0],0,wt[2]+h),0),(0,-1,0),TRIM,WOOD,1,None,.5)
            if k:                                                   # 平座栏杆
                g=.85;yy=(y0[0],0,y0[2]+.30)
                for h in(.32,.62):m.quad(o(0,-g,(yy[0],0,yy[2]+h),g),o(1,g,(yy[0],0,yy[2]+h),g),o(1,g,(yy[0],0,yy[2]+h+.09),g),o(0,-g,(yy[0],0,yy[2]+h+.09),g),nn,TRIM,RED,1)
                for i in range(7):t=i/6;e=-g+2*g*t;m.quad(o(t,e-.05,yy,g),o(t,e+.05,yy,g),o(t,e+.05,(yy[0],0,yy[2]+.75),g),o(t,e-.05,(yy[0],0,yy[2]+.75),g),nn,TRIM,RED,2)
        if k<K-1:flared(m,(s,T[k+1]),(y1[0],0,y1[2]-.70),(y1[0],0,y1[2]+.40),2.5,.55,0,7,WOOD)
        else:flared(m,(s,.02),(1,0,-.75),(1,.62,0),2.5,.6,0,7,WOOD)
    ring=lambda y,r,h:[m.quad(P((0,cos(i*pi/4)*r),(1,.62,y),(0,sin(i*pi/4)*r)),P((0,cos((i+1)*pi/4)*r),(1,.62,y),(0,sin((i+1)*pi/4)*r)),P((0,cos((i+1)*pi/4)*r*.9),(1,.62,y+h),(0,sin((i+1)*pi/4)*r*.9)),P((0,cos(i*pi/4)*r*.9),(1,.62,y+h),(0,sin(i*pi/4)*r*.9)),(cos(i*pi/4+.4),.1,sin(i*pi/4+.4)),TRIM,GOLD,1) for i in range(8)]
    ring(-.1,.62,.5);ring(.4,.11,6.2)
    for i in range(9):ring(1.1+i*.42,.50-.022*i,.13)
    ring(5.1,.34,.5);ring(5.7,.18,.6)
    return m
def wallrun(n,f,v):
    """武家的白墙：石脚，黑板腰，白壁开矢狭间，瓦顶。w 是长"""
    m=Module();k=n*3
    for z in(-1,1):
        m.quad(P(-1,(0,0,-3),(0,z*.62)),P(1,(0,0,-3),(0,z*.62)),P(1,(0,0,.7),(0,z*.42)),P(-1,(0,0,.7),(0,z*.42)),(0,.2,z),TRIM,STONE,0);m.quad(P(-1,(0,0,.7),(0,z*.26)),P(1,(0,0,.7),(0,z*.26)),P(1,(0,0,2.5),(0,z*.26)),P(-1,(0,0,2.5),(0,z*.26)),(0,0,z),WALL,0,0)
        m.quad(P(-1,(0,0,.7),(0,z*.30)),P(1,(0,0,.7),(0,z*.30)),P(1,(0,0,1.25),(0,z*.30)),P(-1,(0,0,1.25),(0,z*.30)),(0,0,z),TRIM,BLACK,1)
        m.quad(P(-1,(0,0,2.45),(0,z*.72)),P(1,(0,0,2.45),(0,z*.72)),P(1,(0,0,2.98),(0,0)),P(-1,(0,0,2.98),(0,0)),(0,.8,z*.6),ROOF,0,0);m.quad(P(-1,(0,0,2.34),(0,z*.72)),P(1,(0,0,2.34),(0,z*.72)),P(1,(0,0,2.45),(0,z*.72)),P(-1,(0,0,2.45),(0,z*.72)),(0,0,z),TRIM,GREY,1)
        for i in range(k*2):
            x=-1+(i+.5)/k;m.quad(P((x,-.07),(0,0,2.46),(0,z*.72)),P((x,.07),(0,0,2.46),(0,z*.72)),P((x,.05),(0,0,3.04),0),P((x,-.05),(0,0,3.04),0),(0,.8,z*.6),ROOF,1,2)
        for i in range(n):x=-1+(2*i+1)/n;m.box((x,-.12),(x,.12),(0,0,1.65),(0,0,2.05),(0,min(z*.24,z*.30)),(0,max(z*.24,z*.30)),TRIM,BLACK,2,'fb')
    m.box(-1,1,(0,0,2.95),(0,0,3.16),(0,-.13),(0,.13),TRIM,GREY,1,'fblrt')
    return m
def gatehouse(n,f,v):
    """城门：两根大柱，板门包铁，上头一层门楼"""
    m=Module()
    for x in(-2.4,2.4):m.box((0,x-.32),(0,x+.32),(0,0,-1),(0,0,4.1),(0,-.32),(0,.32),TRIM,WOOD,0,'fblrt');m.box((0,x-.36),(0,x+.36),(0,0,0),(0,0,.5),(0,-.36),(0,.36),TRIM,BLACK,1,'fblrt')
    m.box((0,-3.6),(0,3.6),(0,0,3.5),(0,0,4.15),(0,-.45),(0,.45),TRIM,WOOD,0,'fblrtd')
    for x in(-1,1):
        m.box((0,min(x*2.1,x*.9)),(0,max(x*2.1,x*.9)),(0,0,.1),(0,0,3.4),(0,.5),(0,.62),TRIM,OAK,0,'fblrt')
        for i in range(4):m.box((0,min(x*2.1,x*.9)),(0,max(x*2.1,x*.9)),(0,0,.5+i*.8),(0,0,.62+i*.8),(0,.45),(0,.5),TRIM,BLACK,1,'f')
    m.box((0,-4.2),(0,4.2),(0,0,4.15),(0,0,6.4),(0,-1.5),(0,1.5),WALL,0,0,'fblr');m.box((0,-4.25),(0,4.25),(0,0,4.15),(0,0,4.9),(0,-1.56),(0,1.56),TRIM,BLACK,1,'fblr')
    for i in range(5):
        x=-3.2+i*1.6;m.box((0,x-.45),(0,x+.45),(0,0,5.2),(0,0,5.95),(0,-1.55),(0,-1.5),TRIM,LEAD,1,'f')
        for t in range(4):m.box((0,x-.34+t*.23),(0,x-.26+t*.23),(0,0,5.2),(0,0,5.95),(0,-1.62),(0,-1.55),TRIM,LIME,2,'flr')
    for z in(-1,1):
        m.quad(P((0,-5.),(0,0,6.2),(0,z*2.6)),P((0,5.),(0,0,6.2),(0,z*2.6)),P((0,5.),(0,0,8.1),0),P((0,-5.),(0,0,8.1),0),(0,.8,z*.6),ROOF,0,0);m.quad(P((0,-5.),(0,0,6.0),(0,z*2.6)),P((0,5.),(0,0,6.0),(0,z*2.6)),P((0,5.),(0,0,6.2),(0,z*2.6)),P((0,-5.),(0,0,6.2),(0,z*2.6)),(0,0,z),TRIM,LIME,1);m.quad(P((0,-5.),(0,0,6.0),(0,z*2.6)),P((0,5.),(0,0,6.0),(0,z*2.6)),P((0,5.),(0,0,6.35),(0,z*1.5)),P((0,-5.),(0,0,6.35),(0,z*1.5)),(0,-1,0),TRIM,LIME,1,None,.5)
        for i in range(23):
            x=-4.95+i*.45;m.quad(P((0,x-.08),(0,0,6.21),(0,z*2.6)),P((0,x+.08),(0,0,6.21),(0,z*2.6)),P((0,x+.06),(0,0,8.18),0),P((0,x-.06),(0,0,8.18),0),(0,.8,z*.6),ROOF,1,2)
    for x in(-1,1):m.tri([P((0,x*4.3),(0,0,6.35),(0,-1.9)),P((0,x*4.3),(0,0,6.35),(0,1.9)),P((0,x*4.3),(0,0,7.9),0)],(x,0,0),WALL,0,0)
    m.box((0,-5.1),(0,5.1),(0,0,8.05),(0,0,8.5),(0,-.2),(0,.2),TRIM,GREY,1,'fblrt')
    return m
def shed(n,f,v):
    """造船的工棚：四面敞着，木板顶压石头，里头锯木台、弯好的肋骨、一摞船板"""
    m=Module()
    for x in np.linspace(-.94,.94,n+1):
        for z in(-.92,.92):m.box((x,-.13),(x,.13),(0,0,-.6),(1,0,.05),(z,-.13),(z,.13),TRIM,WOOD,0,'fblr')
        m.box((x,-.10),(x,.10),(1,0,-.36),(1,0,-.10),-1,1,TRIM,WOOD,1,'lrd')
    for z in(-.92,.92):m.box(-1,1,(1,0,-.18),(1,0,.10),(z,-.12),(z,.12),TRIM,WOOD,0,'fbtd')
    tiled(m,n,.9,.5,True,5);r=Random(3);Q=lambda x,y,z:(x,y,z)
    for x in(-3.6,-1.9):
        for z in(-.7,.7):bar(m,(x-.25,0,z),(x+.05,.95,z),.10,.10,OAK,1);bar(m,(x+.35,0,z),(x+.05,.95,z),.10,.10,OAK,1)
        bar(m,(x+.05,.95,-.9),(x+.05,.95,.9),.16,.14,OAK,1)
    bar(m,(-5.0,1.10,0),(-.6,1.10,0),.42,.16,STRAW,1)
    for i in range(6):bar(m,(.9+r.uniform(-.1,.1),.12+i*.16,.9),(4.8+r.uniform(-.3,.3),.12+i*.16,.9),.9,.12,OAK if i%2 else STRAW,1)
    for i in range(4):                                             # 靠着柱子的弯肋骨
        x=1.4+i*.8;pts=[(x,.1,-1.6),(x,1.0,-1.35),(x,1.9,-.75),(x,2.4,.1)]
        for a,b in zip(pts,pts[1:]):bar(m,a,b,.20,.18,OAK,1)
    return m
FORMS.update({'shop':(shop,8,(3,4,5),(1,2)),'kura':(kura,2,(2,),(1,)),'keep':(keep,1,(2,),(1,)),'tower5':(tower5,1,(2,),(1,)),'wallrun':(wallrun,1,(2,4,6),(1,)),'gatehouse':(gatehouse,1,(2,),(1,)),'shed':(shed,1,(4,),(1,))})
