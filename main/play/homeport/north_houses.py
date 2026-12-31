"""大本营·北欧的房子：码头仓屋、草皮顶原木屋、架空粮仓、水边红木屋、船屋、木板教堂、石堡，还有晒鳕鱼的架子。"""
from kit import *
from kit import cone
A=lambda x,y,z:P((0,x),(0,0,y),(0,z))                          # 全用米
def ab(m,x0,x1,y0,y1,z0,z1,c,rk=1,s='fblrt',ao=1.,mat=TRIM):m.box((0,x0),(0,x1),(0,0,y0),(0,0,y1),(0,z0),(0,z1),mat,c,rk,s,ao)
def hoist(m,y,out=1.5):
    """山尖上的吊梁，外头罩个小顶"""
    m.box((0,-.11),(0,.11),up(y,0),up(y,.24),(-1,-out),(-1,.4),TRIM,OAK,1,'flrtd');m.box((0,-.04),(0,.04),up(y,-1.5),up(y,.0),(-1,-out+.16),(-1,-out+.24),TRIM,STRAW,2,'flr');m.box((0,-.14),(0,.14),up(y,-1.72),up(y,-1.45),(-1,-out+.06),(-1,-out+.34),TRIM,BLACK,2,'flrtd')
def brygge(n,f,v):
    """码头仓屋：窄门脸，山墙朝海，三层木板墙，当中一溜装货的门，顶上吊梁"""
    m=Module();r=Random(v*13+n);box4(m);base(m,.45);R=Roof(m,'z',1.25,.45,.55);R.tiles(26);m.ridgez((-1,-.55),(1,.55),.18,.17)
    trim=(WHITE,WHITE,OAK,WHITE)[v&3];doors=(GREEN,OAK,RED,BLUE)[v&3]
    for sd in'fblr':                                               # 转角板、层间板
        for u in(-1,1):slab(m,sd,(u,min(0,-u*.26)),(u,max(0,-u*.26)),(0,0,.4),(1,0,.03),0,.055,TRIM,trim,1)
        for k in range(1,f):slab(m,sd,(-1,0),(1,0),(k/f,0,-.09),(k/f,0,.09),0,.075,TRIM,trim,1)
        for k in range(1,round(26 if sd in'lr' else 12)):u=-1+2*k/(26 if sd in'lr' else 12);slab(m,sd,(u,-.022),(u,.022),(0,0,.45),(1,0,0),0,.035,WALL,0,2,.8)
    for k in range(1,12):                                          # 山墙上的竖压条
        u=-1+2*k/12;slab(m,'f',(u,-.022),(u,.022),(1,0,0),(1,(1-abs(u))*.96,0),0,.035,WALL,0,2,.8)
    for k in range(f):
        y=(k/f,0,.50 if k==0 else .32);door(m,'f',0,0,1.55 if k==0 else 1.35,y,2.05 if k==0 else 1.75,doors,trim,step=k==0)
        for u in((-.62,.62) if n==2 else (-.70,-.42,.42,.70)):window(m,'f',u,0,.72,(k/f,0,1.05 if k==0 else .72),1.15,1,trim,GREEN if v&4 and k else None,bay=(k+(u>0))%4)
        for u in(-.7,-.25,.2,.65):window(m,'r',u,0,.62,(k/f,0,1.0),1.0,1,trim,bay=k%4,rk=2);window(m,'l',u,0,.62,(k/f,0,1.0),1.0,1,trim,bay=(k+1)%4,rk=2)
    door(m,'f',0,0,1.05,(1,.12,0),1.45,doors,trim,step=False);hoist(m,(1,.70,0))
    if v&2:                                                        # 山墙上的卷边
        for t in(-1,1):
            for k in range(6):a,b=k/6,(k+1)/6;m.quad(P((t*(1-a),0),(1,a,.05),(-1,-.62)),P((t*(1-b),0),(1,b,.05),(-1,-.62)),P((t*(1-b),0),(1,b,.30+.12*(k%2)),(-1,-.62)),P((t*(1-a),0),(1,a,.30+.12*((k+1)%2)),(-1,-.62)),(0,0,-1),TRIM,trim,2)
    return m
def stue(n,f,v):
    """原木屋：圆木叠墙，草皮顶，石头烟囱，门口一个小门廊"""
    m=Module();r=Random(v*7+n+f*3);box4(m,ao=(.6,.6,.8,.8));base(m,.42);logs(m,9*f,base=(0,0,.4));R=Roof(m,'x',.74,.62,.55,.20,OAK);R.turf(r,150)
    for k in range(5):                                             # 山墙尖上接着叠
        w=1-(k+.5)/5.4
        for sd in'lr':slab(m,sd,(-w,0),(w,0),(1,k/5.4,0),(1,(k+.9)/5.4,0),0,.10,WALL,0,1,.92)
    o=(n-1)/2;dk=v%n
    for k in range(n):
        u=-1+2*(k+.5)/n
        if k==dk:door(m,'f',u,0,1.0,(0,0,.45),1.85,(RED,GREEN,BLUE,OAK)[v&3],OAK if v&1 else WHITE,d=.08)
        else:window(m,'f',u,0,.82,(0,0,1.15) if f==1 else (0,0,1.05),.95,1,WHITE,(GREEN,None,RED,None)[v&3],d=.09,bay=k%4)
        if f>1:window(m,'f',u,0,.72,(.5,0,.72),.95,1,WHITE,d=.09,bay=(k+1)%4)
    for sd in'lr':window(m,sd,.0,0,.7,(0,0,1.15),.9,1,WHITE,d=.09,bay=2)
    window(m,'l',0,0,.5,(1,.22,0),.6,1,WHITE,d=.10,bay=1);window(m,'r',0,0,.5,(1,.22,0),.6,1,WHITE,d=.10,bay=3)
    m.chimney(.34,.15,.95,.95,.75,STONE,0,False,.78)
    x=-1+2*(dk+.5)/n                                               # 门廊
    if v&1:
        for t in(-1.05,1.05):m.box((x,t-.08),(x,t+.08),(0,0,-.5),(0,0,2.55),(-1,-1.5),(-1,-1.34),TRIM,OAK,1,'flrb')
        for t in(-1,1):m.quad(P((x,t*1.4),(0,0,2.45),(-1,-1.75)),P((x,t*1.4),(0,0,2.45),(-1,0)),P((x,0),(0,0,3.25),(-1,0)),P((x,0),(0,0,3.25),(-1,-1.75)),(t*.6,.8,0),ROOF,0,1);m.quad(P((x,t*1.4),(0,0,2.33),(-1,-1.76)),P((x,t*1.4),(0,0,2.5),(-1,-1.76)),P((x,0),(0,0,3.3),(-1,-1.76)),P((x,0),(0,0,3.12),(-1,-1.76)),(0,0,-1),TRIM,RED if v&2 else OAK,1)
        m.box((x,-1.2),(x,1.2),(0,0,-.5),(0,0,.30),(-1,-1.6),(-1,0),TRIM,STONE,1,'flrt')
    return m
def panel(n,f,v):
    """木板房：竖横板刷漆，白转角，陶瓦顶，两层正门居中"""
    m=Module();r=Random(v*5+n);box4(m);base(m,.5);R=Roof(m,'x',.95,.42,.32);R.tiles(n*7);m.ridge((-1,-.32),(1,.32),.18,.17);tr=WHITE
    for sd in'fblr':
        for u in(-1,1):slab(m,sd,(u,min(0,-u*.22)),(u,max(0,-u*.22)),(0,0,.45),(1,0,0),0,.06,TRIM,tr,1)
        slab(m,sd,(-1,0),(1,0),(1,0,-.28),(1,0,-.02),0,.09,TRIM,tr,1)
        for k in range(1,9*f):slab(m,sd,(-1,.05),(1,-.05),(k/(9*f),0,-.015),(k/(9*f),0,.02),0,.03,WALL,0,2,.75)
    dk=n//2
    for k in range(n):
        u=-1+2*(k+.5)/n
        for g in range(f):
            if g==0 and k==dk:door(m,'f',u,0,1.1,(0,0,.52),2.0,(GREEN,RED,BLUE,OAK)[v&3],tr);continue
            window(m,'f',u,0,.92,(g/f,0,1.0 if g==0 else .75),1.3,1,tr,(None,GREEN,None,BLUE)[v&3],bay=(k+g)%4)
    for sd in'lr':
        for g in range(f):
            for u in(-.45,.45):window(m,sd,u,0,.8,(g/f,0,1.0 if g==0 else .75),1.2,1,tr,bay=g)
        window(m,sd,0,0,.6,(1,.26,0),.85,1,tr,bay=3)
    for x in((-.55,.55) if n>3 else (.45,)):m.chimney(x,0,.62,.8,.95,BRICK,1,False,1.)
    if v&2:m.dormer(0,1.3,1.15,-.55,.42)
    return m
def stabbur(n,f,v):
    """架空的粮仓：石墩上架圆木，楼上比楼下大一圈，草皮顶"""
    m=Module();r=Random(v)
    for x in(-.62,.62):
        for z in(-.62,.62):ab_=[(x*1.0,-.26),(x,.26)];m.box((x,-.26),(x,.26),(0,0,-1.2),(0,0,.62),(z,-.26),(z,.26),TRIM,STONE,0,'fblr');m.box((x,-.42),(x,.42),(0,0,.62),(0,0,.76),(z,-.42),(z,.42),TRIM,COPE,1,'fblrtd')
    q=.80
    for sd in'fblr':                                               # 楼下
        s='z' if sd in'fb' else 'x';X,nn=_WALL_(sd)
        for j in range(6):
            y0,y1=(.0+.5*j/6,0,.8*(1-j/6)),(.5*(j+1)/6,0,.8*(1-(j+1)/6));mid=tuple((a+b)/2 for a,b in zip(y0,y1));c=lambda u,y,d:(lambda p:P((p[0][0]*q,p[0][1]),y,(p[1][0]*q,p[1][1])))(X(u,u*(.3 if (j+(sd in'lr'))%2 else .08),d));m.quad(c(-1,y0,0),c(1,y0,0),c(1,mid,.1),c(-1,mid,.1),(nn[0],-.4,nn[2]),WALL,0,0,None,.62);m.quad(c(-1,mid,.1),c(1,mid,.1),c(1,y1,0),c(-1,y1,0),(nn[0],.5,nn[2]),WALL,0,0,None,.95)
    m.quad(P(-1,(.5,0,0),-1),P(1,(.5,0,0),-1),P(1,(.5,0,0),1),P(-1,(.5,0,0),1),(0,-1,0),TRIM,OAK,0,None,.4);box4(m,b=(.5,0,0),ao=.8);logs(m,6,base=(.5,0,0),ends=.3)
    for t in(-.75,-.25,.25,.75):slab(m,'f',(t,-.09),(t,.09),(.5,0,.1),(1,0,-.15),.08,.20,TRIM,WOOD,1)
    door(m,'f',0,0,1.0,(0,0,.85),1.6,RED if v else OAK,OAK,d=-.45,step=False);R=Roof(m,'z',.72,.55,.65,.18,OAK);R.turf(r,90)
    slab(m,'f',(0,-.8),(0,.8),(0,0,-.6),(0,0,.35),.1,1.0,TRIM,STONE,1);window(m,'f',0,0,.5,(1,.18,0),.5,1,OAK,d=.02);return m
def _WALL_(sd):
    from kit import _WALL;return _WALL[sd]
def rorbu(n,f,v):
    """水边的红木屋：半边架在桩上，朝海一道窄廊，竖着船桨和渔网"""
    m=Module();r=Random(v+3);box4(m,b=(0,0,-.12),ao=.95)
    for i in range(n+1):
        x=-1+2*i/n
        for z in((-1,-1.5),(-1,.2),(0,0),(1,-.2)):m.box((x,-.13),(x,.13),(0,0,-8),(0,0,-.05),(z[0],z[1]-.13),(z[0],z[1]+.13),TRIM,BROWN,0,'fblr',.75)
        m.box((x,-.1),(x,.1),(0,0,-.3),(0,0,-.08),(-1,-1.7),1,TRIM,OAK,1,'flrd')
    m.box((-1,-.3),(1,.3),(0,0,-.1),(0,0,.05),(-1,-1.8),(-1,0),TRIM,OAK,0,'flrtd')
    for i in range(n*2+1):x=(-1+i/n,0);m.box((x[0],-.05),(x[0],.05),(0,0,0),(0,0,1.0),(-1,-1.72),(-1,-1.62),TRIM,WHITE,2,'fblr')
    m.box((-1,-.3),(1,.3),(0,0,.95),(0,0,1.05),(-1,-1.74),(-1,-1.60),TRIM,WHITE,1,'fbtd')
    for sd in'fblr':
        for u in(-1,1):slab(m,sd,(u,min(0,-u*.18)),(u,max(0,-u*.18)),(0,0,0),(1,0,0),0,.05,TRIM,WHITE,1)
        k_=round(18 if sd in'fb' else 14)
        for k in range(1,k_):slab(m,sd,(-1+2*k/k_,-.025),(-1+2*k/k_,.025),(0,0,0),(1,0,0),0,.035,WALL,0,2,.8)
    R=Roof(m,'x',.8,.5,.35,.18,WHITE);(R.turf(r,110) if v&1 else R.courses(9,1));dk=v%n
    for k in range(n):
        u=-1+2*(k+.5)/n
        if k==dk:door(m,'f',u,0,.95,(0,0,.06),1.9,WHITE if v&2 else GREEN,WHITE,step=False)
        else:window(m,'f',u,0,.85,(0,0,.95),1.0,1,WHITE,bay=k%4)
    for sd in'lr':window(m,sd,.1,0,.75,(0,0,.95),.95,1,WHITE,bay=1)
    m.chimney(-.4,.1,.6,.6,.7,STONE,1,False,.9)

    for k in range(3):m.box((.96,-.3-k*.16),(.96,-.24-k*.16),(0,0,.05),(1,0,-.1),(-1,-.22),(-1,-.12),TRIM,STRAW,2,'flr')
    return m
def naust(n,f,v):
    """船屋：石头侧墙，草皮顶压到很低，朝海敞开，里头一条船头翘着"""
    m=Module();r=Random(v+9)
    for sd in'lrb':slab(m,sd,(-1,0),(1,0),(0,0,-5),(1,0,0),-.4,.05,WALL,0,0,.85)
    R=Roof(m,'z',.85,.45,.6,.2,OAK);R.turf(r,120)
    for t in(-.98,.98):m.box((t,-.14),(t,.14),(0,0,-3),(1,0,.1),(-1,-.1),(-1,.18),TRIM,WOOD,1,'fblr')
    m.box(-1,1,(1,0,-.1),(1,0,.14),(-1,-.1),(-1,.12),TRIM,WOOD,1,'fbtd')
    z=np.linspace(-4.6,2.6,9)
    for a,b in zip(z,z[1:]):                                       # 船
        w=lambda t:1.05*max(0.,1-abs((t+1)/3.7)**2.4)+.03;h=lambda t:.95+.75*abs((t+1)/3.6)**2.6
        for x in(-1,1):
            for k in range(3):
                p,q=k/3,(k+1)/3;e=lambda t,g:A(x*w(t)*(.25+.75*g**.7),.15+(h(t)-.15)*g**1.3,t);m.quad(e(a,p),e(b,p),e(b,q),e(a,q),(x*.8,.1+(-.4+.3*k),0),TRIM,(OAK,BROWN,OAK)[k],0,None,.95);m.quad(e(a,p),e(b,p),e(b,q),e(a,q),(-x*.8,.5,0),TRIM,OAK,1,None,.55)
    bar(m,(0,1.2,-4.5),(0,2.3,-4.95),.12,.2,WOOD,1);return m
def bits(n,f,v):
    """0 晒鱼架 1 街灯 2 斜木条篱 3 扣着的划子 4 鱼桶和网 5 木桩码的鱼干垛"""
    m=Module();r=Random(v*31+5)
    if v==0:
        for x in(-3.,0,3.):
            for z in(-1,1):bar(m,(x,-.4,z*1.5),(x,3.5,-z*.12),.13,.13,OAK,0)
            bar(m,(x,1.6,-1.),(x,1.6,1.),.10,.10,BROWN,1)
        for y,z in((3.25,0),(2.5,-.55),(2.5,.55),(1.7,-1.),(1.7,1.)):
            bar(m,(-3.5,y,z),(3.5,y,z),.09,.09,OAK,0)
            for k in range(26):
                x=-3.3+k*.264+r.uniform(-.04,.04);h=r.uniform(.52,.72);w=r.uniform(.07,.10);c=(LIME,STRAW,CANVAS)[r.randrange(3)]
                for q in(-1,1):m.quad(A(x-w,y-.05,z+q*.03),A(x+w,y-.05,z+q*.03),A(x+w*.35,y-h,z+q*.09),A(x-w*.35,y-h,z+q*.09),(0,.1,q),TRIM,c,1 if k%2 else 0,None,(1,1,.75,.75))
    if v==1:
        bar(m,(0,-.4,0),(0,2.9,0),.13,.13,WOOD,0);bar(m,(0,2.75,0),(0,2.75,-.75),.08,.08,BLACK,1);bar(m,(0,2.2,0),(0,2.72,-.5),.05,.05,BLACK,2);m.limb=9;ab(m,-.12,.12,2.2,2.55,-.80,-.56,LIME,1,'fblr');m.limb=0;ab(m,-.16,.16,2.55,2.62,-.84,-.52,BLACK,1);ab(m,-.14,.14,2.14,2.2,-.82,-.54,BLACK,1)
    if v==2:
        for k in range(9):x=-2+k*.5;m.box((x/2,-.04),(x/2,.04),(0,0,-.4),(0,0,1.25),(0,-.12),(0,-.04),TRIM,OAK,0,'fblr');m.box((x/2,-.04),(x/2,.04),(0,0,-.4),(0,0,1.25),(0,.06),(0,.14),TRIM,OAK,1,'fblr')
        for k in range(12):
            x=-1.05+k*.17;a,b=P((x,0),(0,0,.08),(0,-.03)),P((x+.36,0),(0,0,1.02),(0,.05));m.quad(P((x,0),(0,0,.02),(0,-.03)),P((x+.38,0),(0,0,.98),(0,.05)),P((x+.38,0),(0,0,1.10),(0,.05)),P((x,0),(0,0,.14),(0,-.03)),(0,.2,-1),TRIM,STONE if k%3 else OAK,0)
    if v==3:
        z=np.linspace(-2.3,2.3,8)
        for a,b in zip(z,z[1:]):
            w=lambda t:.72*max(0,1-abs(t/2.35)**2.6);h=lambda t:.78-.30*abs(t/2.3)**2
            for x in(-1,1):
                for k in range(3):
                    p,q=k/3,(k+1)/3;e=lambda t,g:A(x*w(t)*(1-g**1.8),.10+h(t)*g**.75,t);m.quad(e(a,p),e(b,p),e(b,q),e(a,q),(x*(1-.3*k),.3+.35*k,0),TRIM,(RED,OAK,OAK)[k],0)
        bar(m,(0,.86,-2.2),(0,.86,2.2),.08,.09,WOOD,1)
        for q in(-1.2,1.2):bar(m,(-1.,.05,q),(1.,.05,q),.16,.16,BROWN,1)
    if v==4:
        def tub(x,z,s,c=OAK):
            for i in range(9):
                a,b=i*pi/4.5,(i+1)*pi/4.5;g=lambda u,q,y:A(x+cos(u)*q,y,z+sin(u)*q);m.quad(g(a,.30*s,0),g(b,.30*s,0),g(b,.36*s,.45*s),g(a,.36*s,.45*s),(cos(a+.35),0,sin(a+.35)),TRIM,c,0);m.quad(g(a,.36*s,.45*s),g(b,.36*s,.45*s),g(b,.30*s,.9*s),g(a,.30*s,.9*s),(cos(a+.35),0,sin(a+.35)),TRIM,c,0);m.tri([g(a,.30*s,.86*s),g(b,.30*s,.86*s),A(x,.86*s,z)],(0,1,0),TRIM,STRAW,0)
                for y in(.12,.76):m.quad(g(a,.335*s,y*s),g(b,.335*s,y*s),g(b,.345*s,(y+.07)*s),g(a,.345*s,(y+.07)*s),(cos(a+.35),0,sin(a+.35)),TRIM,BLACK,2)
        for x,z,s in((-.8,0,1.),(0,.25,1.05),(.75,-.1,1.),(-.35,-.65,.9)):tub(x,z,s)
    if v==5:
        for k in range(7):
            for i in range(14):
                a,b=i*pi/7,(i+1)*pi/7;R=1.15-.04*k;y=.25+k*.2;g=lambda u,q,yy:A(cos(u)*q,yy,sin(u)*q);m.quad(g(a,R,y),g(b,R,y),g(b,R-.08,y+.2),g(a,R-.08,y+.2),(cos(a+.2),.2,sin(a+.2)),TRIM,(STRAW,LIME,CANVAS)[(i+k)%3],0,None,.7+.3*((i*3+k)%2))
        for i in range(10):a,b=i*pi/5,(i+1)*pi/5;m.tri([A(cos(a)*1.0,1.62,sin(a)*1.0),A(cos(b)*1.0,1.62,sin(b)*1.0),A(0,2.0,0)],(0,1,0),TRIM,OAK,0)
    return m
def slopes(m,a,b,y0,y1,rows,rk=1,z=0.,lip=.07,mat=ROOF):
    """四面坡，从 a=(半宽,半深) 收到 b，一层层木瓦"""
    for s in range(rows+1):
        flat=s==rows;p,q=(0,1) if flat else (s/rows,(s+1)/rows);h=0 if flat else lip;c=lambda t:(a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t,y0+(y1-y0)*t);A0,A1=c(p),c(q);k=0 if flat else rk
        for sx,sz in((0,-1),(0,1),(-1,0),(1,0)):
            e=lambda C,g,o:A(g*(C[0]+o) if sz else sx*(C[0]+o),C[2]+(o*.4),z+(sz*(C[1]+o) if sz else g*(C[1]+o)));n=(sx*(y1-y0),abs(a[0]-b[0]) if sx else abs(a[1]-b[1]),sz*(y1-y0));l=max(1e-6,(sum(t*t for t in n))**.5);n=tuple(t/l for t in n)
            m.quad(e(A0,-1,h),e(A0,1,h),e(A1,1,0),e(A1,-1,0),n,mat,0,k)
            if not flat:m.quad(e(A0,-1,0),e(A0,1,0),e(A0,1,h),e(A0,-1,h),(n[0],-.5,n[2]),TRIM,BLACK,k,None,.5)
def gabled(m,w,z0,z1,y0,y1,rows=9,rk=1,al='z',o=0.,wall=True,x0=0.):
    """陡山墙小顶，屋脊沿 al。w 半宽"""
    Q=(lambda s,y,t:A(x0+s,y,t)) if al=='z' else (lambda s,y,t:A(t,y,x0+s));N=(lambda s,y,t:(s,y,t)) if al=='z' else (lambda s,y,t:(t,y,s));l=((y1-y0)**2+w*w)**.5
    for x in(-1,1):
        n=N(x*(y1-y0)/l,w/l,0);m.quad(Q(x*w,y0,z0),Q(x*w,y0,z1),Q(0,y1,z1),Q(0,y1,z0),n,ROOF,0,0)
        for k in range(rows):
            a,b=k/rows,(k+1)/rows;f=lambda t,h:(x*(w*(1-t)+h),y0+(y1-y0)*t+h*.4);p,q=f(a,.07),f(b,0);m.quad(Q(*p,z0),Q(*p,z1),Q(*q,z1),Q(*q,z0),n,ROOF,0,rk)
        for z,k in((z0,-1),(z1,1)):m.quad(Q(x*(w+.06),y0-.18,z),Q(x*(w+.06),y0+.10,z),Q(0,y1+.16,z),Q(0,y1-.16,z),N(0,0,k),TRIM,WOOD,rk)
    if wall:
        for z,k in((z0+.35,-1),(z1-.35,1)):m.tri([Q(-w*.93,y0-.05,z),Q(w*.93,y0-.05,z),Q(0,y1-.2,z)],N(0,0,k),WALL,0,0,None,.9)
def dragon(m,p,d,s=1.,up_=.9):
    """山墙尖上的龙头：脖子往外翘，张着嘴"""
    p=np.array(p,float);d=np.array(d,float);U=np.array((0,1.,0));pts=[p,p+(d*.5+U*.28)*s,p+(d*1.05+U*.85*up_)*s,p+(d*1.25+U*1.55*up_)*s,p+(d*1.7+U*1.95*up_)*s]
    for k,(a,b) in enumerate(zip(pts,pts[1:])):bar(m,a,b,(.26-.035*k)*s,(.34-.045*k)*s,WOOD,1)
    bar(m,pts[-1],pts[-1]+(d*.55+U*.18)*s,.15*s,.12*s,WOOD,1);bar(m,pts[-1]-U*.05*s,pts[-1]+(d*.48-U*.16)*s,.12*s,.08*s,WOOD,1);bar(m,pts[-1],pts[-1]+(-d*.30+U*.42)*s,.08*s,.10*s,WOOD,2)
def stave(n,f,v):
    """木板教堂：外廊、侧廊、中殿一层套一层往上收，六重木瓦顶，山墙尖都翘着龙头"""
    m=Module();B=lambda x0,x1,y0,y1,z0,z1,c=0,rk=0,s='fblr',mat=WALL,ao=.95:ab(m,x0,x1,y0,y1,z0,z1,c,rk,s,ao,mat)
    for x0,x1,z0,z1 in((-6.9,6.9,-9.2,7.4),(-4.4,4.4,7.,12.6)):B(x0,x1,-3.,.9,z0,z1,STONE,0,'fblrt',TRIM)
    def battens(x0,x1,y0,y1,z0,z1,step=.55):
        for sd,(a,b) in(('f',(x0,x1)),('b',(x0,x1)),('l',(z0,z1)),('r',(z0,z1))):
            k=round((b-a)/step)
            for i in range(k+1):
                t=a+(b-a)*i/k
                if sd in'fb':z=z0 if sd=='f' else z1;q=-1 if sd=='f' else 1;ab(m,t-.05,t+.05,y0,y1,min(z,z+q*.07),max(z,z+q*.07),WOOD,2,'fblr')
                else:x=x0 if sd=='l' else x1;q=-1 if sd=='l' else 1;ab(m,min(x,x+q*.07),max(x,x+q*.07),y0,y1,t-.05,t+.05,WOOD,2,'fblr')
    # 外廊：矮墙上一排小圆拱
    B(-6.4,6.4,.9,2.0,-8.6,6.8);battens(-6.4,6.4,.9,2.0,-8.6,6.8)
    B(-5.3,5.3,.9,4.6,-7.2,5.8)
    for sd in range(4):
        L=(-6.4,6.4) if sd<2 else (-8.6,6.8);k=round((L[1]-L[0])/1.05)
        for i in range(k+1):
            t=L[0]+(L[1]-L[0])*i/k;p=lambda t,y,o=0.:(t,y,(-8.6-o,6.8+o)[sd]) if sd<2 else ((-6.4-o,6.4+o)[sd-2],y,t);bar(m,p(t,2.0),p(t,3.05),.16,.16,WOOD,0 if i%2==0 else 1)
            if i<k:
                w=(L[1]-L[0])/k
                for j in range(4):a,b=j*pi/4,(j+1)*pi/4;bar(m,p(t+w/2-cos(a)*w/2,2.62+sin(a)*.42),p(t+w/2-cos(b)*w/2,2.62+sin(b)*.42),.10,.12,OAK,2)
        for y in(2.0,3.12):a,b=((L[0],y),(L[1],y));bar(m,p(*a),p(*b),.24,.18,WOOD,0)
    slopes(m,(7.3,9.6),(5.2,7.1),3.0,5.0,6,z=-.9)
    B(-4.6,4.6,4.6,6.3,-6.5,4.9);battens(-4.6,4.6,4.9,6.3,-6.5,4.9);slopes(m,(5.4,6.7),(2.9,4.3),6.1,9.0,8,z=-.8)
    B(-2.9,2.9,8.6,11.7,-5.1,3.5);battens(-2.9,2.9,8.9,11.7,-5.1,3.5)
    for x in(-1,1):
        for z in(-3.6,-1.6,.4,2.4):                                # 高处的小圆窗
            for i in range(8):a,b=i*pi/4,(i+1)*pi/4;m.tri([A(x*2.92,10.7,z),A(x*2.92,10.7+sin(a)*.30,z+cos(a)*.30),A(x*2.92,10.7+sin(b)*.30,z+cos(b)*.30)],(x,0,0),TRIM,BLACK,1)
    gabled(m,3.75,-5.75,4.15,11.2,17.0,13)
    for z,d in((-5.75,-1),(4.15,1)):dragon(m,(0,16.9,z),(0,0,d),1.35)
    # 屋脊上的塔楼，两重小顶，再一根尖
    B(-1.35,1.35,14.6,18.2,-2.1,.6);battens(-1.35,1.35,15.6,18.2,-2.1,.6,.45);slopes(m,(1.95,1.95),(1.05,1.05),17.9,19.5,5,z=-.75);B(-.95,.95,19.2,20.6,-1.7,.2)
    for sd in(-1,1):ab(m,-.5,.5,19.6,20.4,-.75+sd*.96-.02,-.75+sd*.96+.02,BLACK,1,'fb')
    slopes(m,(1.55,1.55),(.10,.10),20.4,26.4,14,z=-.75);bar(m,(0,26.2,-.75),(0,28.0,-.75),.10,.10,BLACK,1);bar(m,(-.42,27.4,-.75),(.42,27.4,-.75),.08,.08,GOLD,1);ab(m,-.17,.17,26.4,26.75,-.92,-.58,GOLD,1)
    # 圣坛和后殿
    B(-2.6,2.6,.9,7.6,5.4,10.6);battens(-2.6,2.6,4.6,7.6,5.4,10.6);slopes(m,(4.2,3.2),(2.8,2.2),3.0,4.7,5,z=9.4);gabled(m,3.2,5.0,11.0,7.3,11.8,10);dragon(m,(0,11.7,11.0),(0,0,1),1.05)
    for i in range(8):
        a,b=i*pi/8,(i+1)*pi/8;g=lambda u,q,y:A(cos(u)*q,y,10.6+sin(u)*q);m.quad(g(a,2.,.5),g(b,2.,.5),g(b,2.,4.9),g(a,2.,4.9),(cos(a+.2),0,sin(a+.2)),WALL,0,0);m.tri([g(a,2.5,4.7),g(b,2.5,4.7),A(0,8.2,10.6)],(cos(a+.2)*.7,.6,sin(a+.2)*.7),ROOF,0,0)
    # 正门和两侧的门斗
    B(-1.5,1.5,.9,4.0,-10.1,-8.4);gabled(m,2.1,-10.7,-7.6,3.8,7.0,7);dragon(m,(0,6.9,-10.7),(0,0,-1),.95)
    ab(m,-.72,.72,.9,3.1,-10.17,-10.10,BLACK,0,'f');[ab(m,x-.16,x+.16,.9,3.4,-10.32,-10.1,WOOD,1,'flrt') for x in(-.9,.9)];ab(m,-1.06,1.06,3.1,3.45,-10.34,-10.1,WOOD,1,'flrtd')
    for i in range(9):                                             # 门边的藤蔓雕花
        for x in(-1,1):ab(m,x*1.17-.09,x*1.17+.09,1.0+i*.27,1.15+i*.27,-10.16,-10.11,OAK if i%2 else STRAW,2,'f')
    for x in(-1,1):gabled(m,1.6,min(x*4.9,x*8.0),max(x*4.9,x*8.0),3.4,5.9,6,1,'x',0,True,-1.);dragon(m,(x*8.0,5.8,-1.),(x,0,0),.85);ab(m,min(x*6.4,x*7.4),max(x*6.4,x*7.4),.9,3.5,-2.1,.1,0,0,'fblr',.9,WALL)
    for k in range(3):ab(m,-1.7+.2*k,1.7-.2*k,-.6,.3+.3*k,-11.4+.42*k,-9,STONE,0,'flrt')
    return grow(m,1.3)
def borg(n,f,v):
    """石堡：一座方塔、一座阶梯山墙的大厅，厚石墙，窄窗"""
    m=Module();W=lambda x0,x1,y0,y1,z0,z1,s='fblr',ao=1.:m.box((0,x0),(0,x1),(0,0,y0),(0,0,y1),(0,z0),(0,z1),WALL,0,0,s,ao);T=lambda *a,**k:ab(m,*a,**k)
    def win(x,y,z,nx,nz,w=.6,h=1.3):
        """石墙上的窗：玻璃是立面图里的，框是浅石头"""
        t=(-nz,nx);c=(1+.5)/4;du=.034;p=lambda s,yy,o:A(x+t[0]*s+nx*o,yy,z+t[1]*s+nz*o);m.quad(p(-w/2,y,.03),p(w/2,y,.03),p(w/2,y+h,.03),p(-w/2,y+h,.03),(nx,0,nz),FACADE,2,0,[(c-du,.77),(c+du,.77),(c+du,.29),(c-du,.29)])
        for a,b,y0,y1 in((-w/2-.18,-w/2,y-.1,y+h+.1),(w/2,w/2+.18,y-.1,y+h+.1),(-w/2-.18,w/2+.18,y+h,y+h+.24),(-w/2-.26,w/2+.26,y-.22,y)):
            q=lambda s,yy:p(s,yy,.09);m.quad(q(a,y0),q(b,y0),q(b,y1),q(a,y1),(nx,0,nz),TRIM,COPE,1);m.quad(p(a,y1,.09),p(b,y1,.09),p(b,y1,0),p(a,y1,0),(0,1,0),TRIM,COPE,2)
    # 方塔
    X0,X1,Z0,Z1=-14,-4,-5,5;W(X0-.35,X1+.35,-6,1.4,Z0-.35,Z1+.35,'fblrt',.85);W(X0,X1,1.4,15.2,Z0,Z1)
    for y in(5.6,10.3):T(X0-.12,X1+.12,y,y+.26,Z0-.12,Z1+.12,COPE,1)
    for k in range(9):                                             # 挑出去的垛口
        for sd in range(4):
            t=-5+(k+.5)*10/9;x,z=((X0+X1)/2+t,Z0) if sd==0 else ((X0+X1)/2+t,Z1) if sd==1 else (X0,t) if sd==2 else (X1,t);o=((0,-1),(0,1),(-1,0),(1,0))[sd];T(min(x-.18,x-.18+o[0]*.4),max(x+.18,x+.18+o[0]*.4),14.2,15.2,min(z-.18,z-.18+o[1]*.4),max(z+.18,z+.18+o[1]*.4),COPE,1,'fblrd')
            if k%2==0:W(x-.62+o[0]*.18,x+.62+o[0]*.18,16.2,17.2,z-.62+o[1]*.18,z+.62+o[1]*.18,'fblrt') if 0 else T(x-.55 if sd<2 else x-.25+o[0]*.2,x+.55 if sd<2 else x+.25+o[0]*.2,16.2,17.1,z-.25+o[1]*.2 if sd<2 else z-.55,z+.25+o[1]*.2 if sd<2 else z+.55,STONE,0)
    W(X0-.45,X1+.45,15.2,16.2,Z0-.45,Z1+.45,'fblrt');W(X0+1.4,X1-1.4,16.2,18.4,Z0+1.4,Z1-1.4)
    slopes_=lambda a,b,y0,y1,cx,cz,rows:[m.quad(A(cx+sx*a*1. if sx else cx-a,y0,cz+(sz*a if sz else -a)),A(cx+sx*a if sx else cx+a,y0,cz+(sz*a if sz else a)),A(cx+sx*b if sx else cx+b,y1,cz+(sz*b if sz else b)),A(cx+sx*b if sx else cx-b,y1,cz+(sz*b if sz else -b)),(sx*.7,.7,sz*.7),ROOF,0,0) for sx,sz in((0,-1),(0,1),(-1,0),(1,0))]
    cx=(X0+X1)/2;slopes_(4.1,1.3,18.2,21.0,cx,0,6);W(cx-1.2,cx+1.2,20.8,23.0,-1.2,1.2)
    for nx,nz in((0,-1),(0,1),(1,0),(-1,0)):win(cx+nx*1.2,21.3,nz*1.2,nx,nz,.7,1.2)
    slopes_(1.6,.05,22.9,27.4,cx,0,6);bar(m,(cx,27.2,0),(cx,29.,0),.09,.09,BLACK,1);T(cx-.16,cx+.16,27.7,28.,-.16,.16,GOLD,1)
    for y in(3.,7.1,11.6):
        for t in(-2.6,0,2.6):win(cx+t,y,Z0,0,-1,.75,1.6);win(cx+t,y,Z1,0,1,.75,1.6);win(X0,y,t,-1,0,.75,1.6);win(X1,y+0,t,1,0,.75,1.6) if y>7 else None
    # 大厅：两头阶梯山墙
    x0,x1,z0,z1=-3.6,15.,-4.6,5.;W(x0-.3,x1+.3,-6,1.2,z0-.3,z1+.3,'fblrt',.85);W(x0,x1,1.2,9.4,z0,z1);zc=(z0+z1)/2;hw=(z1-z0)/2
    for z,s in((z0-.35,-1),(z1+.35,1)):m.quad(A(x0+.5,9.3,z),A(x1-.5,9.3,z),A(x1-.5,15.6,zc),A(x0+.5,15.6,zc),(0,.6,s*.8),ROOF,0,0);[m.quad(A(x0+.6,9.3+6.3*k/14+.09,z+(zc-z)*k/14+s*.05),A(x1-.6,9.3+6.3*k/14+.09,z+(zc-z)*k/14+s*.05),A(x1-.6,9.3+6.3*(k+1)/14,z+(zc-z)*(k+1)/14),A(x0+.6,9.3+6.3*(k+1)/14,z+(zc-z)*(k+1)/14),(0,.6,s*.8),ROOF,0,1) for k in range(14)]
    for x in(x0,x1-.8):
        for k in range(7):a=hw*(1-k/7)+.12;W(x,x+.8,9.4+k*.95-.2,9.4+(k+1)*.95+.35,zc-a,zc+a);T(x-.1,x+.9,9.4+(k+1)*.95+.35,9.4+(k+1)*.95+.5,zc-a-.08,zc-a+.75,COPE,1);T(x-.1,x+.9,9.4+(k+1)*.95+.35,9.4+(k+1)*.95+.5,zc+a-.75,zc+a+.08,COPE,1)
    for k in range(6):
        x=x0+2.0+k*2.95;win(x,5.0,z0,0,-1,1.05,2.9);win(x,5.0,z1,0,1,1.05,2.9)
        if k!=2:win(x,1.9,z0,0,-1,.6,1.1)
        T(x-1.75,x-1.25,-1,8.6,z0-.45,z0,STONE,0,'flrt') if k%2==0 else None
    T(x0+7.0,x0+8.8,1.0,3.6,z0-.10,z0-.02,OAK,0,'f');[T(x,x+.35,.9,3.9,z0-.3,z0,COPE,1,'flrt') for x in(x0+6.65,x0+8.8)];T(x0+6.6,x0+9.2,3.6,4.05,z0-.34,z0,COPE,1,'flrtd')
    for k in range(4):T(x0+6.4,x0+9.4,-1,1.0-.26*k,z0-.8-.4*k,z0,STONE,0,'flrt')
    for z in(-1.4,1.9):win(x1,5.4,z,1,0,.9,2.4)
    win(x1,10.6,zc,1,0,.8,1.5);T(x1-3,x1-2.1,12,17.2,zc-.45,zc+.45,STONE,1);return m
FORMS.update({'brygge':(brygge,8,(2,3),(1,2,3)),'stue':(stue,8,(2,3,4),(1,2)),'panel':(panel,4,(3,4),(1,2)),'stabbur':(stabbur,2,(2,),(1,)),'rorbu':(rorbu,4,(3,),(1,)),'naust':(naust,2,(2,),(1,)),'bits':(bits,6,(2,),(1,)),'stave':(stave,1,(2,),(1,)),'borg':(borg,1,(2,),(1,))})
