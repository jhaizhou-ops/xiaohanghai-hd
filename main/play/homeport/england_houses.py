"""大本营·新英格兰的房子：灰木瓦的盐盒屋、鳕角小屋、楼上外挑的木屋、船长宅、码头鱼库、架空的镇公所，
风车、白尖塔会堂、木灯塔，还有矮晒鱼架、炼油灶、鲸骨门、木桩篱笆、石矮墙、蔓越莓地。"""
from kit import *
from kit import cone,_WALL
A=lambda x,y,z:P((0,x),(0,0,y),(0,z))                          # 全用米
def ab(m,x0,x1,y0,y1,z0,z1,c,rk=1,s='fblrt',ao=1.,mat=TRIM):m.box((0,x0),(0,x1),(0,0,y0),(0,0,y1),(0,z0),(0,z1),mat,c,rk,s,ao)
def unit(v):l=max(1e-6,sum(t*t for t in v)**.5);return tuple(t/l for t in v)
def lips(m,H,rows,y0=.5,sides='fblr',d=.028,start=0.):
    """一道道木瓦、护墙板压出来的横影"""
    for sd in sides:
        for k in range(rows):t=(k+.5)/rows;y=(H[0]*(start+(1-start)*t),0,y0*(1-t)+H[2]*t);slab(m,sd,(-1,0),(1,0),up(y,-.02),up(y,.012),0,d,WALL,0,2,.72)
def corners(m,H,col,y0=.4,w=.17,sides='fblr'):
    for sd in sides:
        for u in(-1,1):slab(m,sd,(u,min(0,-u*w)),(u,max(0,-u*w)),(0,0,y0),H,0,.05,TRIM,col,1)
def stack(m,x,z,w,d,up_,fr=.6,col=BRICK):
    """大砖烟囱：上头出两道线"""
    m.box((x,-w/2),(x,w/2),(1,fr*.6,0),(1,1,up_),(z,-d/2),(z,d/2),TRIM,col,0)
    for a,o in((up_-.42,.07),(up_-.14,.13)):m.box((x,-w/2-o),(x,w/2+o),(1,1,a),(1,1,a+.14),(z,-d/2-o),(z,d/2+o),TRIM,col,1,'fblrtd')
    for q in(-.2,.2):m.box((x,q*w-.13),(x,q*w+.13),(1,1,up_-.02),(1,1,up_+.02),(z,-.2),(z,.2),TRIM,BLACK,2,'t')
def salt(n,f,v):
    """盐盒屋：前头两层，后坡一直拖到一层，脊偏前，砖烟囱骑在脊上"""
    m=Module();r=Random(v*3+n);zr=-.22;yb=(.46,0,0);o=.34;v_=.26;tr=WHITE if v&1 else OAK
    for sd,(a,b) in(('f',((1,0,0),(1,0,0))),('b',(yb,yb))):slab(m,sd,(-1,0),(1,0),(0,0,0),a,0,0,WALL,0,0,(.72,.72,1,1))
    for x in(-1,1):
        m.quad(P(x,(0,0,0),-1),P(x,(0,0,0),1),P(x,yb,1),P(x,(1,0,0),-1),(x,0,0),WALL,0,0,None,(.72,.72,1,1));m.tri([P(x,(1,0,0),-1),P(x,yb,1),P(x,(1,.985,0),zr)],(x,0,0),WALL,0,0,None,.97)
    base(m,.42)
    lo=[((1,0,-o*.7),(-1,-o)),((.46,0,-o*.55),(1,o))];top=(1,1,0)
    for i,(y,z) in enumerate(lo):
        s=(-1,1)[i];at=lambda x,t,h:P(x,(y[0]+(1-y[0])*t,t,y[2]*(1-t)+h),(z[0]*(1-t)+zr*t,z[1]*(1-t)));N=(0,1.,s*(.9 if i==0 else .62));X0,X1=(-1,-v_),(1,v_)
        m.quad(at(X0,0,0),at(X1,0,0),at(X1,1,0),at(X0,1,0),N,ROOF,0,0);m.quad(at(X0,0,-.16),at(X1,0,-.16),at(X1,0,0),at(X0,0,0),(0,0,s),TRIM,tr,1,None,.85)
        m.quad(at(X0,0,-.16),at(X1,0,-.16),P(1,(y[0],0,.02),z[0]),P(-1,(y[0],0,.02),z[0]),(0,-1,0),TRIM,OAK,1,None,.45)
        rows=11 if i==0 else 20
        for k in range(rows):a,b=k/rows,(k+1)/rows;m.quad(at(X0,a,.05),at(X1,a,.05),at(X1,b,.004),at(X0,b,.004),N,ROOF,0,1);m.quad(at(X0,a,0),at(X1,a,0),at(X1,a,.05),at(X0,a,.05),(0,.1,s),TRIM,BLACK,2,None,.55)
        for X in(X0,X1):
            k=X[0];m.quad(at(X,0,-.26),at(X,0,.03),at(X,1,.03),at(X,1,-.28),(k,0,0),TRIM,tr,1,None,.95);m.quad(at(X,0,-.16),at(X,1,-.16),P(k,(1,.97,0),zr),P(k,(y[0],0,0),z[0]),(0,-1,0),TRIM,OAK,1,None,.42)
    m.box((-1,-v_),(1,v_),(1,1,-.04),(1,1,.13),(zr,-.13),(zr,.13),TRIM,GREY,1,'fblrt')
    corners(m,(1,0,0),tr,sides='f');lips(m,(1,0,0),13,sides='f')
    for sd in'lr':
        for k in range(12):
            t=(k+.5)/12;w=1 if t<.46 else None;e=.0 if t<.46 else (t-.46)/.54;u1=1-2*e
            b=(-1,u1);a_,b_=(b if sd=='r' else (-b[1],1));slab(m,sd,(a_,0),(b_,0),(t,0,.2*(1-t)-.02),(t,0,.2*(1-t)+.012),0,.028,WALL,0,2,.72)
    dk=n//2;ds=(RED,GREEN,BLUE,OAK)[v&3]
    for k in range(n):
        u=-1+2*(k+.5)/n
        if k==dk:door(m,'f',u,0,1.05,(0,0,.45),1.95,ds,WHITE)
        else:window(m,'f',u,0,.86,(0,0,1.15),1.15,14,WHITE,None,bay=k%4)
        window(m,'f',u,0,.80,(.5,0,.78),1.05,14,WHITE,None,bay=(k+1)%4)
    for sd,s in(('r',1),('l',-1)):
        for u in(-.55,.3):window(m,sd,u*s,0,.74,(0,0,1.15),1.05,14,WHITE,bay=1)
        window(m,sd,-.55*s,0,.70,(.5,0,.78),1.0,14,WHITE,bay=2);window(m,sd,-.26*s,0,.52,(1,.18,0),.7,14,WHITE,bay=3)
    stack(m,0,zr,1.75,1.35,1.15);return m
def cape(n,f,v):
    """鳕角小屋：一层矮檐，陡顶，门居中，烟囱居中"""
    m=Module();box4(m);base(m,.36);tr=WHITE if v!=2 else OAK;R=Roof(m,'x',1.0,.30,.22,.14,tr);R.courses(13,1,.05);m.box((-1,-.22),(1,.22),(1,1,-.04),(1,1,.12),(0,-.13),(0,.13),TRIM,GREY,1,'fblrt')
    corners(m,(1,0,0),tr);lips(m,(1,0,0),7);dk=n//2;ds=(BLUE,RED,OAK,GREEN)[v&3]
    for k in range(n):
        u=-1+2*(k+.5)/n
        if k==dk:door(m,'f',u,0,1.0,(0,0,.38),1.9,ds,WHITE)
        else:window(m,'f',u,-.42 if n<4 else 0,.72,(0,0,1.0),1.15,14,WHITE,(None,GREEN,None,BLUE)[v&3],bay=k%4);n<4 and window(m,'f',u,.72,.72,(0,0,1.0),1.15,14,WHITE,None,bay=(k+2)%4)
    for sd in'lr':
        for u in(-.5,.5):window(m,sd,u,0,.72,(0,0,1.0),1.1,14,WHITE,bay=1)
        for u in(-.2,.2):window(m,sd,u,0,.6,(1,.20,0),.85,14,WHITE,bay=2)
    stack(m,0,0,1.55,1.25,1.0)
    if v&1:                                                        # 后头接一截披屋
        m.box((.15,0),(.85,0),(0,0,-2),(.72,0,0),1,(1,2.6),WALL,0,0,'blr');m.quad(P((.12,0),(.70,0,-.05),(1,2.9)),P((.88,0),(.70,0,-.05),(1,2.9)),P((.88,0),(1,.12,0),(1,-.3)),P((.12,0),(1,.12,0),(1,-.3)),(0,1,.4),ROOF,0,0)
    return m
def garrison(n,f,v):
    """楼上外挑的老木屋：楼板下垂着雕花木坠，陡顶，临街一到两个山墙尖"""
    m=Module();r=Random(v+n);J=.55;h=.48;tr=OAK
    for sd in'fblr':slab(m,sd,(-1,0),(1,0),(0,0,0),(h if sd=='f' else 1,0,0),0,0,WALL,0,0,(.72,.72,1,1))
    slab(m,'f',(-1,0),(1,0),(h,0,0),(1,0,0),0,J,WALL,0,0,.98);base(m,.42)
    for x in(-1,1):m.quad(P(x,(h,0,0),(-1,-J)),P(x,(h,0,0),-1),P(x,(1,0,0),-1),P(x,(1,0,0),(-1,-J)),(x,0,0),WALL,0,0)
    slab(m,'f',(-1,-.03),(1,.03),(h,0,-.12),(h,0,.10),J-.02,J+.06,TRIM,tr,1)
    for i in range(n+1):
        x=(-1+2*i/n,.0 if 0<i<n else (.12 if i==0 else -.12));m.box((x[0],x[1]-.10),(x[0],x[1]+.10),(h,0,-.62),(h,0,.0),(-1,-J),(-1,-J+.2),TRIM,WOOD,1,'fblrd');m.box((x[0],x[1]-.065),(x[0],x[1]+.065),(h,0,-.80),(h,0,-.62),(-1,-J+.03),(-1,-J+.17),TRIM,WOOD,2,'fblrd')
    R=Roof(m,'x',1.05,.75,.32,.16,OAK);R.courses(13,1,.05);m.box((-1,-.32),(1,.32),(1,1,-.04),(1,1,.13),(0,-.13),(0,.13),TRIM,GREY,1,'fblrt')
    for c in((0,) if n<4 else (-.5,.5)):                            # 临街的山墙尖
        w=1.55;z=(-1,-J-.12);zb=(-.1,0);y0=(1,.0,.0);pk=(1,.70,.35)
        m.tri([P((c,-w),y0,(-1,-J)),P((c,w),y0,(-1,-J)),P((c,0),pk,(-1,-J))],(0,0,-1),WALL,0,0,None,.98)
        for t in(-1,1):
            q=[P((c,t*(w+.28)),(1,0,-.34),z),P((c,t*(w+.28)),(1,0,-.34),zb),P((c,0),up(pk,.08),zb),P((c,0),up(pk,.08),z)];m.quad(*q,(t*.8,.6,0),ROOF,0,0)
            m.quad(P((c,t*(w+.28)),(1,0,-.56),z),P((c,t*(w+.28)),(1,0,-.32),z),P((c,0),up(pk,.12),z),P((c,0),up(pk,-.16),z),(0,0,-1),TRIM,OAK,1)
        window(m,'f',c,0,.62,(1,.18,.1),.8,14,WHITE,d=J,bay=1);m.box((c,-.05),(c,.05),up(pk,0),up(pk,.55),(-1,-J-.2),(-1,-J-.1),TRIM,WOOD,2,'fblrt')
    lips(m,(1,0,0),12,sides='lr');dk=v%n if n>3 else n//2
    for k in range(n):
        u=-1+2*(k+.5)/n
        if k==dk:door(m,'f',u,0,1.15,(0,0,.45),1.9,(OAK,RED,GREEN,BLUE)[v&3],OAK)
        else:window(m,'f',u,0,1.05,(0,0,1.05),1.05,1,OAK,bay=k%4)
        window(m,'f',u,0,1.0,(h,0,.80),1.05,1,OAK,d=J,bay=(k+1)%4)
    for sd in'lr':
        for y in((0,0,1.05),(h,0,.8)):window(m,sd,.2,0,.8,y,1.0,1,OAK,bay=2)
        window(m,sd,0,0,.6,(1,.25,0),.8,1,OAK,bay=3)
    stack(m,0 if n<4 else .02,.12,1.8,1.3,1.2);return m
def captain(n,f,v):
    """船长宅：刷漆的护墙板，折线顶，门头有三角楣，屋顶上一圈白栏杆的望海台"""
    m=Module();box4(m);base(m,.55);tr=WHITE;corners(m,(1,0,0),tr,.5,.26);lips(m,(1,0,0),17,.55)
    for sd in'fb':slab(m,sd,(-1,0),(1,0),(1,0,-.34),(1,0,-.02),0,.12,TRIM,tr,1)
    if v&1:                                                        # 折线顶：下陡上缓
        X0,X1=(-1,-.22),(1,.22)
        for z in(-1,1):
            p=((1,0,-.20),(z,z*.40)),((1,.72,0),(z*.55,0)),((1,1,0),(0,0))
            for i in(0,1):
                (ya,za),(yb,zb)=p[i],p[i+1];N=(0,(.45,1.)[i],z*(1.,.42)[i]);m.quad(P(X0,ya,za),P(X1,ya,za),P(X1,yb,zb),P(X0,yb,zb),N,ROOF,0,0);rows=(9,7)[i]
                for k in range(rows):
                    g=lambda X,t,h_:P(X,tuple(a+(b-a)*t+(h_ if j==2 else 0) for j,(a,b) in enumerate(zip(ya,yb))),(za[0]+(zb[0]-za[0])*t,za[1]+(zb[1]-za[1])*t+z*h_*(1-i)));a,b=k/rows,(k+1)/rows;m.quad(g(X0,a,.05),g(X1,a,.05),g(X1,b,0),g(X0,b,0),N,ROOF,0,1)
            m.quad(P(X0,(1,0,-.36),(z,z*.40)),P(X1,(1,0,-.36),(z,z*.40)),P(X1,(1,0,-.18),(z,z*.40)),P(X0,(1,0,-.18),(z,z*.40)),(0,0,z),TRIM,tr,1);m.quad(P(X0,(1,0,-.36),(z,z*.40)),P(X1,(1,0,-.36),(z,z*.40)),P(1,(1,0,0),z),P(-1,(1,0,0),z),(0,-1,0),TRIM,tr,1,None,.5)
        for x in(-1,1):
            m.quad(P(x,(1,0,0),-1),P(x,(1,0,0),1),P(x,(1,.71,0),.55),P(x,(1,.71,0),-.55),(x,0,0),WALL,0,0);m.tri([P(x,(1,.71,0),-.55),P(x,(1,.71,0),.55),P(x,(1,.98,0),0)],(x,0,0),WALL,0,0)
            X=(x,x*.23)
            for z in(-1,1):m.quad(P(X,(1,0,-.40),(z,z*.4)),P(X,(1,0,-.14),(z,z*.4)),P(X,(1,.72,.05),(z*.55,0)),P(X,(1,.72,-.24),(z*.55,0)),(x,0,0),TRIM,tr,1);m.quad(P(X,(1,.72,-.24),(z*.55,0)),P(X,(1,.72,.05),(z*.55,0)),P(X,(1,1,.05),0),P(X,(1,1,-.24),0),(x,0,0),TRIM,tr,1)
    else:R=Roof(m,'x',.7,.42,.26,.18,tr);R.courses(12,1,.05)
    m.box((-1,-.22),(1,.22),(1,1,-.04),(1,1,.12),(0,-.13),(0,.13),TRIM,GREY,1,'fblrt')
    if v&2:                                                        # 望海台
        for z in(-1.25,1.25):
            for y in(.35,1.05):m.box((-.42,0),(.42,0),(1,1,y),(1,1,y+.09),(0,z-.05),(0,z+.05),TRIM,WHITE,1,'fbtd')
            for k in range(13):x=-.42+.84*k/12;m.box((x,-.04),(x,.04),(1,1,-.4 if k%4==0 else .35),(1,1,1.1 if k%4==0 else 1.05),(0,z-.04),(0,z+.04),TRIM,WHITE,1 if k%4==0 else 2,'fblr')
        for x in(-.42,.42):
            for y in(.35,1.05):m.box((x,-.05),(x,.05),(1,1,y),(1,1,y+.09),(0,-1.25),(0,1.25),TRIM,WHITE,1,'lrtd')
        m.box((-.42,0),(.42,0),(1,1,.22),(1,1,.36),(0,-1.3),(0,1.3),TRIM,OAK,1,'fblrt')
    dk=n//2;ds=(GREEN,BLUE,RED,GREEN)[v&3]
    for k in range(n):
        u=-1+2*(k+.5)/n
        if k==dk:
            door(m,'f',u,0,1.15,(0,0,.58),2.05,ds,WHITE);[slab(m,'f',(u,t*.86-.11),(u,t*.86+.11),(0,0,.5),(0,0,2.95),.02,.20,TRIM,WHITE,1) for t in(-1,1)];slab(m,'f',(u,-1.15),(u,1.15),(0,0,2.92),(0,0,3.12),0,.32,TRIM,WHITE,1)
            m.tri([P((u,-1.15),(0,0,3.12),(-1,-.30)),P((u,1.15),(0,0,3.12),(-1,-.30)),P((u,0),(0,0,3.72),(-1,-.30))],(0,0,-1),TRIM,WHITE,1);[m.quad(P((u,t*1.2),(0,0,3.10),(-1,-.36)),P((u,t*1.2),(0,0,3.10),(-1,0)),P((u,0),(0,0,3.80),(-1,0)),P((u,0),(0,0,3.80),(-1,-.36)),(t*.5,.85,0),TRIM,WHITE,1) for t in(-1,1)]
        else:window(m,'f',u,0,.98,(0,0,1.15),1.45,14,WHITE,(None,GREEN,BLACK,BLUE)[v&3],bay=k%4)
        window(m,'f',u,0,.94,(.5,0,.78),1.35,14,WHITE,(None,GREEN,BLACK,BLUE)[v&3],bay=(k+1)%4)
    for sd in'lr':
        for u in(-.5,.5):window(m,sd,u,0,.9,(0,0,1.15),1.4,14,WHITE,bay=1);window(m,sd,u,0,.9,(.5,0,.78),1.3,14,WHITE,bay=2)
        window(m,sd,0,0,.7,(1,.30,0),.95,14,WHITE,bay=3)
    for x in(-.62,.62):stack(m,x,.05,.95,.85,1.15,.8)
    return m
def fishhouse(n,f,v):
    """码头上的鱼库：灰木瓦，山墙朝海，大木门，山尖上一根吊梁，墙上挂着浮子和网"""
    m=Module();r=Random(v+11);box4(m,b=(0,0,-.1));R=Roof(m,'z',1.0,.28,.35,.14,OAK);R.courses(11,1,.055);corners(m,(1,0,0),OAK if v&1 else WHITE,0.);lips(m,(1,0,0),9,.1)
    for x in(-1,-.33,.33,1):
        for z in(-1,0,1):m.box((x,-.15),(x,.15),(0,0,-8),(0,0,-.05),(z,-.15),(z,.15),TRIM,BROWN,0,'fblr',.75)
    q=(-.36,.36,0,0)[v&3];door(m,'f',q,0,1.9,(0,0,.04),2.35,(GREEN,OAK,RED,BLUE)[v&3],WHITE,step=False);door(m,'f',0,0,1.0,(1,.10,0),1.25,(GREEN,OAK,RED,BLUE)[v&3],WHITE,step=False)
    if q:window(m,'f',-q*1.35,0,.8,(0,0,1.1),1.0,14,WHITE,bay=1)
    for sd in'lr':
        for u in(-.5,.15,.7):window(m,sd,u,0,.75,(0,0,1.1),.95,14,WHITE,bay=2)
    m.box((0,-.10),(0,.10),(1,.80,0),(1,.80,.22),(-1,-1.35),(-1,.3),TRIM,OAK,1,'flrtd');m.box((0,-.03),(0,.03),(1,.80,-1.5),(1,.80,0),(-1,-1.22),(-1,-1.16),TRIM,STRAW,2,'flr')
    for k in range(9):                                             # 一串浮子
        a=.72+k*.03;y=1.1+.25*(k%3)+r.uniform(0,.1);s=1 if q<=0 else -1;slab(m,'f',(s*.80,k%3*.19-.19-.07),(s*.80,k%3*.19-.19+.07),(0,0,1.+.42*(k//3)),(0,0,1.28+.42*(k//3)),.03,.18,TRIM,(WHITE,RED,OAK,LIME)[r.randrange(4)],2)
    return m
def townhall(n,f,v):
    """镇公所兼交易所：底下一圈木柱敞着做买卖，楼上外挑，屋顶一座小钟亭"""
    m=Module();h=.44;J=.6;tr=WHITE
    for i in range(n+1):
        for z in(-1,-.33,.33,1):
            x=-1+2*i/n;m.box((x*.97,-.17),(x*.97,.17),(0,0,-.6),(h,0,0),(z*.96,-.17),(z*.96,.17),TRIM,OAK,0,'fblr')
            if z==-1:
                for t in(-1,1):m.quad(P((x*.97,t*.12),(h,0,-1.0),(z*.96,-.05)),P((x*.97,t*.12),(h,0,-.72),(z*.96,-.05)),P((x*.97,t*.95),(h,0,0),(z*.96,-.05)),P((x*.97,t*.72),(h,0,0),(z*.96,-.05)),(0,0,-1),TRIM,OAK,1)
    m.box((-1,-.3),(1,.3),(0,0,-.8),(0,0,.24),(-1,-.3),(1,.3),TRIM,STONE,0,'fblrt',.92);m.box((-.6,0),(.6,0),(0,0,.2),(h,0,0),(-.05,0),(.9,0),WALL,0,0,'fblr',.7)
    for sd in'fblr':slab(m,sd,(-1,-J),(1,J),(h,0,0),(1,0,0),0,J,WALL,0,0,.98);slab(m,sd,(-1,-J),(1,J),(h,0,-.14),(h,0,.14),J,J+.08,TRIM,tr,1);slab(m,sd,(-1,-J),(1,J),(1,0,-.3),(1,0,0),J,J+.14,TRIM,tr,1);[slab(m,sd,(u,min(0,-u*.24)+u*J),(u,max(0,-u*.24)+u*J),(h,0,.1),(1,0,0),J,J+.06,TRIM,tr,1) for u in(-1,1)]
    m.quad(P((-1,-J),(h,0,-.1),(-1,-J)),P((1,J),(h,0,-.1),(-1,-J)),P((1,J),(h,0,-.1),(1,J)),P((-1,-J),(h,0,-.1),(1,J)),(0,-1,0),TRIM,OAK,0,None,.4)
    for sd in'fblr':
        for k in range(9):t=(k+.5)/9;y=(h+(1-h)*t,0,.1);slab(m,sd,(-1,-J),(1,J),up(y,-.02),up(y,.012),J,J+.03,WALL,0,2,.72)
    R=Roof(m,'x',.85,1.0,1.0,.18,tr);R.courses(13,1,.055)
    for x in(-1,1):m.tri([P((x,x*J),(1,0,0),(-1,-J)),P((x,x*J),(1,0,0),(1,J)),P((x,x*J),(1,.97,0),0)],(x,0,0),WALL,0,0,None,.95)
    for c in(-.62,.62):                                            # 两个临街山尖
        w=1.75;z=(-1,-J-.10);zb=(-.05,0);pk=(1,.66,.35);m.tri([P((c,-w),(1,0,-.05),(-1,-J)),P((c,w),(1,0,-.05),(-1,-J)),P((c,0),pk,(-1,-J))],(0,0,-1),WALL,0,0)
        for t in(-1,1):m.quad(P((c,t*(w+.3)),(1,0,-.4),z),P((c,t*(w+.3)),(1,0,-.4),zb),P((c,0),up(pk,.08),zb),P((c,0),up(pk,.08),z),(t*.75,.65,0),ROOF,0,0);m.quad(P((c,t*(w+.3)),(1,0,-.62),z),P((c,t*(w+.3)),(1,0,-.36),z),P((c,0),up(pk,.12),z),P((c,0),up(pk,-.16),z),(0,0,-1),TRIM,tr,1)
        window(m,'f',c,0,.8,(1,.14,.1),1.05,14,WHITE,d=J,bay=1)
    N=n*2+1
    for k in range(N):window(m,'f',-1+2*(k+.5)/N,0,.86,(h,0,.8),1.45,14,WHITE,None,d=J,bay=k%4)
    for sd in'lr':
        for u in(-.6,0,.6):window(m,sd,u,0,.86,(h,0,.8),1.4,14,WHITE,d=J,bay=2)
    g=1.15;m.box((0,-g),(0,g),(1,.7,0),(1,1,.55),(0,-g),(0,g),WALL,0,0,'fblrt')   # 钟亭
    for x in(-1,1):
        for z in(-1,1):m.box((0,x*.92-.11),(0,x*.92+.11),(1,1,.55),(1,1,2.35),(0,z*.92-.11),(0,z*.92+.11),TRIM,WHITE,0,'fblr')
    m.box((0,-g),(0,g),(1,1,2.3),(1,1,2.52),(0,-g),(0,g),TRIM,WHITE,0,'fblrtd');m.box((0,-g),(0,g),(1,1,.55),(1,1,.75),(0,-g),(0,g),TRIM,WHITE,1,'fblrt');m.box((0,-.33),(0,.33),(1,1,1.35),(1,1,2.0),(0,-.33),(0,.33),TRIM,GOLD,1,'fblrd')
    for i in range(8):
        a,b=i*pi/4+pi/8,(i+1)*pi/4+pi/8
        for (q0,y0),(q1,y1) in zip(((1.35,2.5),(1.05,3.15),(.55,3.75)),((1.05,3.15),(.55,3.75),(.07,4.5))):e=lambda u,q,y:P((0,cos(u)*q),(1,1,y),(0,sin(u)*q));m.quad(e(a,q0,y0),e(b,q0,y0),e(b,q1,y1),e(a,q1,y1),(cos(a+.4)*.7,.7,sin(a+.4)*.7),TRIM,GREY,0)
    m.box((0,-.04),(0,.04),(1,1,4.4),(1,1,5.7),(0,-.04),(0,.04),TRIM,BLACK,1,'fblr');m.box((0,-.55),(0,.45),(1,1,5.2),(1,1,5.42),(0,-.03),(0,.03),TRIM,GOLD,1,'fbtd');return m
def yardbits(n,f,v):
    """0 矮晒鱼架 1 炼油灶 2 白木桩篱 3 石矮墙 4 蔓越莓地 5 鲸骨门 6 捕鲸艇架 7 一堆龙虾笼和浮子 8 干草垛"""
    m=Module();r=Random(v*37+3)
    if v==0:
        for x in(-3.,-1.,1.,3.):
            for z in(-1.3,0,1.3):bar(m,(x,-.6,z),(x,.95,z),.11,.11,OAK,0 if z else 1)
            bar(m,(x,.92,-1.6),(x,.92,1.6),.10,.09,OAK,1)
        m.quad(A(-3.4,.98,-1.6),A(3.4,.98,-1.6),A(3.4,.98,1.6),A(-3.4,.98,1.6),(0,1,0),TRIM,BROWN,0,None,.55)
        for k in range(12):z=-1.55+k*.282;bar(m,(-3.4,1.0,z),(3.4,1.0,z),.05,.04,OAK,2)
        for i in range(17):
            for j in range(6):                                     # 剖开摊平的鳕鱼
                if r.random()<.08:continue
                x,z=-3.15+i*.394+r.uniform(-.05,.05),-1.32+j*.53+r.uniform(-.05,.05);a=r.uniform(-.3,.3)+(pi if j%2 else 0);L,w=.24,.15;c,s=cos(a),sin(a);q=lambda u,t,y=1.045:A(x+c*u-s*t,y,z+s*u+c*t);col=(LIME,CANVAS,CANVAS,STRAW)[r.randrange(4)]
                m.quad(q(-w,-L),q(w,-L),q(w*.8,.05),q(-w*.8,.05),(0,1,0),TRIM,col,0 if (i+j)%2 else 1);m.tri([q(-w*.8,.05),q(w*.8,.05),q(0,L+.06)],(0,1,0),TRIM,col,1,None,.85);m.quad(q(-.02,-L,1.05),q(.02,-L,1.05),q(.015,L,1.05),q(-.015,L,1.05),(0,1,0),TRIM,OAK,2)
    if v==1:
        ab(m,-2.1,2.1,-.6,1.15,-.95,.95,BRICK,0);ab(m,-2.2,2.2,1.1,1.25,-1.05,1.05,STONE,1,'fblrt')
        for x in(-1.05,1.05):
            ab(m,x-.38,x+.38,.1,.7,-1.0,-.94,BLACK,1,'f');
            for i in range(10):
                a,b=i*pi/5,(i+1)*pi/5;g=lambda u,q,y:A(x+cos(u)*q,y,sin(u)*q);m.quad(g(a,.74,1.2),g(b,.74,1.2),g(b,.92,1.62),g(a,.92,1.62),(cos(a+.3),-.2,sin(a+.3)),TRIM,BLACK,0);m.quad(g(a,.92,1.62),g(b,.92,1.62),g(b,.80,1.62),g(a,.80,1.62),(0,1,0),TRIM,GREY,1);m.tri([g(a,.8,1.5),g(b,.8,1.5),A(x,1.5,0)],(0,1,0),TRIM,STRAW,0,None,.7)
        ab(m,-.35,.35,1.2,3.6,.5,1.1,BRICK,0);ab(m,-.45,.45,3.5,3.7,.4,1.2,BRICK,1,'fblrtd')
        for x in(-3.,3.):
            for z in(-1.8,1.9):bar(m,(x,-.4,z),(x,3.7,z),.15,.15,OAK,0)
        for z0,z1,y0,y1 in((-2.3,.1,3.55,4.7),(.1,2.4,4.7,3.55)):m.quad(A(-3.5,y0,z0),A(3.5,y0,z0),A(3.5,y1,z1),A(-3.5,y1,z1),(0,.9,-.4 if z0<0 else .4),TRIM,OAK,0);m.quad(A(-3.5,y0-.1,z0),A(3.5,y0-.1,z0),A(3.5,y1-.1,z1),A(-3.5,y1-.1,z1),(0,-1,0),TRIM,WOOD,1,None,.5)
        bar(m,(-1.6,1.7,-1.7),(-1.0,1.65,-.1),.06,.06,OAK,2)
    if v==2:
        for y in(.38,.86):m.box((-1,0),(1,0),(0,0,y-.04),(0,0,y+.04),(0,.0),(0,.05),TRIM,WHITE,0,'fbt')
        for k in range(17):
            x=-1+2*k/16;big=k%8==0;w=.07 if big else .045;m.box((x,-w),(x,w),(0,0,-.3),(0,0,1.22 if big else 1.02),(0,-.05),(0,.0 if not big else .07),TRIM,WHITE,0 if k%2==0 else 1,'fblrt')
            if not big:m.tri([P((x,-w),(0,0,1.02),(0,-.05)),P((x,w),(0,0,1.02),(0,-.05)),P((x,0),(0,0,1.12),(0,-.05))],(0,0,-1),TRIM,WHITE,2)
    if v==3:
        for j in range(3):
            for k in range(9-j):
                x=-1+2*(k+.5+j*.5)/9;w=.115;h=.32;o=r.uniform(-.05,.05);t=.36-.07*j+r.uniform(-.04,.04);m.box((x-w,.02),(x+w,-.02),(0,0,-.5 if j==0 else j*h-.02),(0,0,(j+1)*h+r.uniform(-.05,.05)),(0,-t+o),(0,t+o),TRIM,STONE,0,'fblrt',r.uniform(.42,.74))
    if v==4:
        m.quad(A(-5,.05,-3),A(5,.05,-3),A(5,.05,3),A(-5,.05,3),(0,1,0),TRIM,BROWN,0,None,.6)
        for k in range(330):
            x,z=r.uniform(-4.9,4.9),r.uniform(-2.9,2.9)
            if abs(z)<.18 or abs(abs(x)-2.5)<.15:continue
            g=r.uniform(.16,.30);h=r.uniform(.14,.26);a=r.uniform(0,pi);col=GREEN if r.random()<.62 else BRICK if r.random()<.75 else BROWN
            for e in(a,a+1.57):m.tri([A(x-cos(e)*g,.04,z-sin(e)*g),A(x+cos(e)*g,.04,z+sin(e)*g),A(x,.04+h,z)],(0,1,0),TRIM,col,0 if k%2 else 1,None,(.6,.6,1.))
    if v==5:
        for s in(-1,1):
            p=[(s*(1.75-.25*t-1.5*t**3.2),-.5+5.6*t**.86,0) for t in np.linspace(0,1,10)]
            for k,(a,b) in enumerate(zip(p,p[1:])):w=.42-.026*k;bar(m,a,b,w*.62,w,LIME,0)
        for s in(-1,1):ab(m,s*1.75-.35,s*1.75+.35,-.4,.28,-.35,.35,STONE,1)
    if v==6:
        for x in(-1.6,1.6):bar(m,(x,-.3,-.8),(x,.55,-.8),.14,.14,OAK,1);bar(m,(x,-.3,.8),(x,.55,.8),.14,.14,OAK,1);bar(m,(x,.5,-1.),(x,.5,1.),.14,.12,OAK,1)
        X=np.linspace(-4.1,4.1,11);w=lambda t:.92*max(0.,1-abs(t/4.15)**2.3)+.02;h=lambda t:1.35+.55*abs(t/4.1)**2.4
        for a,b in zip(X,X[1:]):
            for s in(-1,1):
                for k in range(3):p,q=k/3,(k+1)/3;e=lambda t,g:A(t,.62+.12*abs(t/4.1)**2+(h(t)-.62)*g**1.2,s*w(t)*(.12+.88*g**.65));m.quad(e(a,p),e(b,p),e(b,q),e(a,q),(0,-.4+.3*k,s),TRIM,(WHITE,WHITE,GREEN)[k],0);m.quad(e(a,p),e(b,p),e(b,q),e(a,q),(0,.6,-s*.7),TRIM,OAK,1,None,.6)
        for t in(-2.2,-.8,.8,2.2):bar(m,(t,1.3,-w(t)),(t,1.3,w(t)),.22,.05,OAK,1)
    if v==7:
        for k in range(9):
            x,z,y=-1.3+(k%4)*.86,-.4+(k%2)*.75,0 if k<6 else .46
            if k>5:x=-.9+(k-6)*.9;z=0
            for q in(-.36,0,.36):bar(m,(x+q,y,z-.3),(x+q,y+.44,z-.24),.04,.04,OAK,1);bar(m,(x+q,y,z+.3),(x+q,y+.44,z+.24),.04,.04,OAK,1);bar(m,(x+q,y+.44,z-.24),(x+q,y+.44,z+.24),.04,.04,OAK,2)
            for t in np.linspace(-.24,.24,5):bar(m,(x-.38,y+.45,z+t),(x+.38,y+.45,z+t),.05,.025,STRAW,1)
            for s in(-.29,.29):
                for t in(.08,.22,.36):bar(m,(x-.38,y+t,z+s),(x+.38,y+t,z+s),.03,.05,STRAW,2)
        for k in range(7):bar(m,(1.6+.12*k,.1,-.5+.17*k),(1.75+.1*k,.38,-.42+.17*k),.13,.13,(WHITE,RED,LIME)[k%3],1)
    if v==8:
        q=[(1.3,0),(1.75,.8),(1.6,1.9),(.9,2.8),(.06,3.4)]
        for (a,y0),(b,y1) in zip(q,q[1:]):
            for i in range(12):t0,t1=i*pi/6,(i+1)*pi/6;g=lambda u,R_,y:A(cos(u)*R_,y,sin(u)*R_);m.quad(g(t0,a,y0),g(t1,a,y0),g(t1,b,y1),g(t0,b,y1),(cos(t0+.26),.35,sin(t0+.26)),TRIM,STRAW,0,None,.82+.18*((i*5)%3)/2)
        bar(m,(0,2.8,0),(0,4.2,0),.12,.12,OAK,1)
    return m
def octa(m,R0,y0,R1,y1,mat,aux=0,rk=0,cz=0.,ao=1.,n=8,cx=0.,turn=.5,only=None):
    for i in range(n):
        if only is not None and i not in only:continue
        a,b=(i+turn)*2*pi/n,(i+1+turn)*2*pi/n;c=(a+b)/2;g=lambda u,q,y:A(cx+cos(u)*q,y,cz+sin(u)*q);N=unit((cos(c)*(y1-y0),(R0-R1),sin(c)*(y1-y0)));m.quad(g(a,R0,y0),g(b,R0,y0),g(b,R1,y1),g(a,R1,y1),N,mat,aux,rk,None,ao)
def disc(m,R0,R1,y,aux,rk=0,cz=0.,n=8,d=1,cx=0.):
    for i in range(n):a,b=(i+.5)*2*pi/n,(i+1.5)*2*pi/n;g=lambda u,q:A(cx+cos(u)*q,y,cz+sin(u)*q);m.quad(g(a,R0),g(b,R0),g(b,R1),g(a,R1),(0,d,0),TRIM,aux,rk,None,1. if d>0 else .5)
def pane(m,x,y,z,nx,nz,w,h,style=14,frame=WHITE,bay=1,arch=False,rk=1,bars=True):
    """立在任意位置、朝任意方向的窗，全用米"""
    role,du,v0,v1=GLASS[style];c=(bay+.5)/4;tx,tz=-nz,nx;p=lambda s,yy,o:A(x+tx*s+nx*o,yy,z+tz*s+nz*o);m.quad(p(-w/2,y,.03),p(w/2,y,.03),p(w/2,y+h,.03),p(-w/2,y+h,.03),(nx,0,nz),FACADE,role,0,[(c-du,v1),(c+du,v1),(c+du,v0),(c-du,v0)])
    t=.13;R=[(-w/2-t,-w/2,y-.1,y+h),(w/2,w/2+t,y-.1,y+h),(-w/2-t*1.7,w/2+t*1.7,y-.20,y-.04)]+([] if arch else [(-w/2-t*1.4,w/2+t*1.4,y+h,y+h+t*1.3)])
    for a,b,y0,y1 in R:
        q=lambda s,yy,o=.10:p(s,yy,o);m.quad(q(a,y0),q(b,y0),q(b,y1),q(a,y1),(nx,0,nz),TRIM,frame,rk);m.quad(q(a,y1),q(b,y1),q(b,y1,0),q(a,y1,0),(0,1,0),TRIM,frame,2);[m.quad(q(s,y0),q(s,y1),q(s,y1,0),q(s,y0,0),(tx*k,0,tz*k),TRIM,frame,2) for s,k in((a,-1),(b,1))]
    if arch:
        K=8;r0,r1=w/2,w/2+t
        for i in range(K):a,b=i*pi/K,(i+1)*pi/K;g=lambda u,q,o:p(cos(u)*q,y+h+sin(u)*q-.001,o);m.quad(g(a,r0,.10),g(b,r0,.10),g(b,r1,.10),g(a,r1,.10),(nx,0,nz),TRIM,frame,rk);m.tri([p(0,y+h,.035),g(a,r0,.035),g(b,r0,.035)],(nx,0,nz),TRIM,GREY,0,None,.55);i%2==0 and i and bar(m,(x+nx*.06,y+h,z+nz*.06),(x+tx*cos(a)*r0+nx*.06,y+h+sin(a)*r0,z+tz*cos(a)*r0+nz*.06),.05,.05,frame,2)
def windmill(n,f,v):
    """八角木瓦风车：下大上小的塔身，能转的顶盖，四片蒙帆布的风翼，后头一根推杆带轮子"""
    m=Module();octa(m,4.6,-3,4.6,.7,TRIM,STONE);disc(m,4.6,4.2,.7,COPE);R=lambda y:4.25-(y-.7)*.158
    octa(m,R(.7),.7,R(11.),11.,WALL)
    for k in range(24):y=.9+k*.42;octa(m,R(y)+.045,y,R(y+.42)+.004,y+.42,WALL,0,1)
    for i in range(8):a=(i+.5)*pi/4;bar(m,(cos(a)*(R(.7)+.02),.7,sin(a)*(R(.7)+.02)),(cos(a)*(R(11)+.02),11.,sin(a)*(R(11)+.02)),.20,.20,OAK,1)
    octa(m,2.95,10.85,2.95,11.25,TRIM,WHITE);disc(m,2.95,2.4,10.86,OAK,1,d=-1);octa(m,2.95,11.25,2.35,12.5,ROOF,0,0,-.0);octa(m,2.35,12.5,1.35,13.7,ROOF);octa(m,1.35,13.7,.08,14.4,ROOF);[octa(m,a+.05,y,b,z,ROOF,0,1) for (a,y),(b,z) in zip(((2.95,11.25),(2.75,11.67),(2.55,12.09),(2.35,12.5),(2.02,12.9),(1.68,13.3),(1.35,13.7)),((2.75,11.67),(2.55,12.09),(2.35,12.5),(2.02,12.9),(1.68,13.3),(1.35,13.7),(.75,14.05)))];bar(m,(0,14.3,0),(0,15.1,0),.10,.10,BLACK,1);octa(m,.16,15.,.16,15.25,TRIM,GOLD,1)
    for y in(4.4,8.3):r=R(y+.5)*cos(pi/8);pane(m,0,y,-r,0,-1,.85,1.05);pane(m,r,y,0,1,0,.85,1.05);pane(m,-r,y,0,-1,0,.85,1.05)
    r=R(1.8)*cos(pi/8);ab(m,-.62,.62,.7,2.75,-r-.28,-r+.1,RED,0,'flrt');[ab(m,x-.1,x+.1,.7,2.9,-r-.36,-r+.1,WHITE,1,'flrt') for x in(-.72,.72)];ab(m,-.86,.86,2.85,3.05,-r-.42,-r+.1,WHITE,1,'flrtd');ab(m,-1.1,1.1,-.6,.45,-r-1.3,-r,STONE,0,'flrt')
    hub=np.array((0,11.75,-3.75));bar(m,(0,12.0,-1.4),tuple(hub+(0,-.02,-.35)),.42,.42,WOOD,0);ab(m,-.36,.36,11.4,12.1,-3.98,-3.5,BLACK,1,'fblrtd')
    for q in range(4):                                             # 风翼
        a=.42+q*pi/2;d=np.array((cos(a),sin(a),0));t=np.array((-sin(a),cos(a),0));L=8.6;o=hub+(0,0,-.1);bar(m,tuple(o),tuple(o+d*L),.22,.24,WHITE,0)
        for s in(.62,1.24,1.86):bar(m,tuple(o+d*1.7+t*s),tuple(o+d*L+t*s),.07,.07,OAK,0 if s>1.8 else 1)
        for k in range(12):p=o+d*(1.7+k*(L-1.7)/11);bar(m,tuple(p-t*.28),tuple(p+t*1.9),.07,.07,OAK,0 if k%3==0 else 1)
        N=9;c0,c1=(2.3,L-.25) if q%2==0 else (3.6,L-.25)
        for k in range(N):                                         # 帆布，兜着一点风
            u0,u1=c0+(c1-c0)*k/N,c0+(c1-c0)*(k+1)/N
            for j in range(3):
                s0,s1=.12+j*.58,.12+(j+1)*.58;b=lambda u,s:tuple(o+d*u+t*s+np.array((0,0,-.10-.20*sin(pi*(s-.12)/1.74)*(.6+.4*sin(u*2.1)))));m.quad(*(A(*b(u,s)) for u,s in((u0,s0),(u1,s0),(u1,s1),(u0,s1))),(0,0,-1),TRIM,CANVAS,0,None,.92+.08*((k+j)%2));m.quad(*(A(*b(u,s)) for u,s in((u0,s0),(u1,s0),(u1,s1),(u0,s1))),(0,0,-1),TRIM,CANVAS,2,None,.95) if 0 else m.quad(*(A(b(u,s)[0],b(u,s)[1],b(u,s)[2]+.05) for u,s in((u0,s0),(u1,s0),(u1,s1),(u0,s1))),(0,0,1),TRIM,CANVAS,0,None,.7)
    bar(m,(0,11.6,2.2),(0,.9,8.6),.24,.24,OAK,0);bar(m,(-1.5,11.2,1.8),(0,3.4,7.1),.14,.14,OAK,1);bar(m,(1.5,11.2,1.8),(0,3.4,7.1),.14,.14,OAK,1);bar(m,(-.9,.7,8.4),(.9,.7,8.4),.12,.12,OAK,1)
    for s in(-.9,.9):
        for i in range(10):a,b=i*pi/5,(i+1)*pi/5;bar(m,(s,.65+sin(a)*.65,8.4+cos(a)*.65),(s,.65+sin(b)*.65,8.4+cos(b)*.65),.12,.12,OAK,1);i%2 or bar(m,(s,.65,8.4),(s,.65+sin(a)*.62,8.4+cos(a)*.62),.07,.07,OAK,2)
    return m
def meeting(n,f,v):
    """白会堂：高窗的白木大厅，门廊立柱，前头方塔、钟楼、八角亭，一根白尖塔顶着金风信鸡"""
    m=Module();B=lambda *a,s='fblr',ao=1.:ab(m,*a,0,0,s,ao,WALL);T=lambda *a,**k:ab(m,*a,WHITE,**k)
    ab(m,-8.,8.,-3,.9,-5.4,17.4,STONE,0,'fblrt',.9);B(-7.5,7.5,.9,9.4,-4.,17.)
    for x in(-1,1):
        for z in(-4.,17.):ab(m,min(x*7.55,x*7.05),max(x*7.55,x*7.05),.9,9.0,z-.06 if z<0 else z-.5,z+.5 if z<0 else z+.06,WHITE,1,'fblr')
    ab(m,-7.75,7.75,8.8,9.5,-4.25,17.25,WHITE,0,'fblrtd')
    for k in range(17):y=1.3+k*.45;ab(m,-7.54,7.54,y-.02,y+.012,-4.04,17.04,0,2,'fblr',.74,WALL)
    for x in(-1,1):                                                # 屋面
        n_=unit((5.6*x,8.1,0));m.quad(A(x*8.1,9.3,-4.7),A(x*8.1,9.3,17.7),A(0,14.9,17.7),A(0,14.9,-4.7),n_,ROOF,0,0)
        for k in range(16):a,b=k/16,(k+1)/16;q=lambda t,h:(x*8.1*(1-t),9.3+5.6*t+h);p,w=q(a,.07),q(b,.005);m.quad(A(*p,-4.7),A(*p,17.7),A(*w,17.7),A(*w,-4.7),n_,ROOF,0,1)
        for z,s in((-4.72,-1),(17.72,1)):m.quad(A(x*8.2,9.0,z),A(x*8.2,9.45,z),A(0,15.1,z),A(0,14.5,z),(0,0,s),TRIM,WHITE,0);m.quad(A(x*8.2,9.05,z),A(0,14.6,z),A(0,14.6,z-s*.8),A(x*8.2,9.05,z-s*.8),(0,-1,0),TRIM,WHITE,1,None,.6)
    for z,s in((-4.,-1),(17.,1)):m.tri([A(-7.6,9.4,z),A(7.6,9.4,z),A(0,14.7,z)],(0,0,s),WALL,0,0,None,.97)
    for k in range(6):
        z=-1.7+k*3.35
        for x in(-1,1):pane(m,x*7.5,3.0,z,x,0,1.35,3.4,22,WHITE,k%4,True)
    for x in(-5.2,5.2):pane(m,x,3.0,-4.,0,-1,1.35,3.4,22,WHITE,1,True)
    # 方塔，立在正面当中
    Z0,Z1=-8.6,-2.6;zc=(Z0+Z1)/2;ab(m,-3.6,3.6,-3,.9,-9.4,-2,STONE,0,'fblrt',.9);B(-3.,3.,.9,16.2,Z0,Z1)
    for k in range(33):y=1.3+k*.45;ab(m,-3.04,3.04,y-.02,y+.012,Z0-.04,Z1+.04,0,2,'fblr',.74,WALL)
    for x in(-1,1):
        for z in(Z0,Z1):ab(m,x*3.06-.24 if x>0 else -3.06,x*3.06 if x>0 else -3.06+.24,.9,16.,z-.06 if z<zc else z-.24,z+.24 if z<zc else z+.06,WHITE,1,'fblr')
    for y,o in((9.2,.18),(15.8,.32)):ab(m,-3.-o,3.+o,y,y+.42,Z0-o,Z1+o,WHITE,0,'fblrtd')
    ab(m,-1.0,1.0,.9,3.9,Z0-.08,Z0,GREEN,0,'f');[ab(m,x-.24,x+.24,.9,4.3,Z0-.34,Z0,WHITE,0,'flrt') for x in(-1.35,1.35)];ab(m,-1.85,1.85,4.2,4.65,Z0-.5,Z0,WHITE,0,'flrtd')
    m.tri([A(-1.9,4.65,Z0-.45),A(1.9,4.65,Z0-.45),A(0,5.6,Z0-.45)],(0,0,-1),TRIM,WHITE,0);[m.quad(A(x*1.95,4.62,Z0-.52),A(x*1.95,4.62,Z0),A(0,5.72,Z0),A(0,5.72,Z0-.52),(x*.5,.85,0),TRIM,WHITE,1) for x in(-1,1)]
    for q in range(4):ab(m,-.98+.02,.98-.02,.9+.12+q*.74,.9+.62+q*.74,Z0-.12,Z0-.08,GREEN,2,'fblrtd',.75);ab(m,-.02,.02,.9,3.9,Z0-.13,Z0-.08,BLACK,2,'f')
    for k in range(4):ab(m,-2.2+.15*k,2.2-.15*k,-2,-.0+.25*k,Z0-2.6+.42*k,Z0,STONE,0,'flrt')
    pane(m,0,6.3,Z0,0,-1,1.1,1.8,22,WHITE,1,True)
    for nx,nz in((0,-1),(1,0),(-1,0)):                             # 钟面
        c=(3.05*nx,12.9,zc+nz*3.05);tx,tz=-nz,nx
        for i in range(16):
            a,b=i*pi/8,(i+1)*pi/8;g=lambda u,q,o:A(c[0]+tx*cos(u)*q+nx*o,c[1]+sin(u)*q,c[2]+tz*cos(u)*q+nz*o);m.tri([A(c[0]+nx*.08,c[1],c[2]+nz*.08),g(a,1.05,.08),g(b,1.05,.08)],(nx,0,nz),TRIM,BLACK,0,None,.8);m.quad(g(a,1.05,.10),g(b,1.05,.10),g(b,1.25,.10),g(a,1.25,.10),(nx,0,nz),TRIM,GOLD,0);i%4==0 and bar(m,(c[0]+tx*cos(a)*.8+nx*.12,c[1]+sin(a)*.8,c[2]+tz*cos(a)*.8+nz*.12),(c[0]+tx*cos(a)*1.0+nx*.12,c[1]+sin(a)*1.0,c[2]+tz*cos(a)*1.0+nz*.12),.10,.06,GOLD,1)
        for u,l in((1.05,.62),(2.6,.85)):bar(m,(c[0]+nx*.13,c[1],c[2]+nz*.13),(c[0]+tx*cos(u)*l+nx*.13,c[1]+sin(u)*l,c[2]+tz*cos(u)*l+nz*.13),.09,.05,GOLD,1)
    # 钟楼：四面大拱，看得见钟
    y0=16.2;ab(m,-2.9,2.9,y0,y0+.75,zc-2.9,zc+2.9,WHITE,0,'fblrt')
    for x in(-1,1):
        for z in(-1,1):ab(m,x*2.1-.45,x*2.1+.45,y0+.7,y0+5.0,zc+z*2.1-.45,zc+z*2.1+.45,WHITE,0,'fblr');bar(m,(x*2.75,y0+.7,zc+z*2.75),(x*2.75,y0+2.0,zc+z*2.75),.22,.22,WHITE,1);octa(m,.22,y0+2.0,.02,y0+2.7,TRIM,WHITE,1,zc+z*2.75,cx=x*2.75)
    for sd in range(4):
        P_=lambda s,y:(s,y,zc-2.3) if sd==0 else (s,y,zc+2.3) if sd==1 else (-2.3,y,zc+s) if sd==2 else (2.3,y,zc+s);K=8;N=((0,0,-1),(0,0,1),(-1,0,0),(1,0,0))[sd]
        for i in range(K):a,b=i*pi/K,(i+1)*pi/K;h=lambda u:(cos(u)*1.65,y0+3.0+sin(u)*1.5);m.quad(A(*P_(*h(a))),A(*P_(*h(b))),A(*P_(h(b)[0],y0+5.)),A(*P_(h(a)[0],y0+5.)),N,TRIM,WHITE,0)
        for k in range(9):s=-1.55+k*.39;bar(m,P_(s,y0+.75),P_(s,y0+1.6),.08,.08,WHITE,2)
        bar(m,P_(-1.7,y0+1.62),P_(1.7,y0+1.62),.12,.12,WHITE,1)
    octa(m,1.0,y0+2.3,.72,y0+2.9,TRIM,COPPER,0,zc);octa(m,.72,y0+2.9,.45,y0+3.8,TRIM,COPPER,0,zc);bar(m,(-2.,y0+3.95,zc),(2.,y0+3.95,zc),.2,.2,WOOD,1)
    ab(m,-2.95,2.95,y0+4.9,y0+5.4,zc-2.95,zc+2.95,WHITE,0,'fblrtd')
    y1=y0+5.4;octa(m,2.15,y1,2.15,y1+.5,TRIM,WHITE,0,zc);octa(m,1.85,y1+.5,1.8,y1+3.5,WALL,0,0,zc)
    for i in(0,2,4,6):nx,nz=cos(i*pi/4),sin(i*pi/4);r=1.83*cos(pi/8)+.04;tx,tz=-nz,nx;p=lambda s,y,o=0.:A(nx*(r+o)+tx*s,y,zc+nz*(r+o)+tz*s);m.quad(p(-.42,y1+1.0),p(.42,y1+1.0),p(.42,y1+2.9),p(-.42,y1+2.9),(nx,0,nz),TRIM,BLACK,0,None,.7);[m.quad(p(-.42,y1+1.05+k*.27,.03),p(.42,y1+1.05+k*.27,.03),p(.42,y1+1.2+k*.27,.03),p(-.42,y1+1.2+k*.27,.03),(nx,.3,nz),TRIM,WHITE,1) for k in range(7)]
    for i in range(8):a=(i+.5)*pi/4;bar(m,(cos(a)*1.85,y1+.5,zc+sin(a)*1.85),(cos(a)*1.82,y1+3.4,zc+sin(a)*1.82),.18,.18,WHITE,1)
    octa(m,2.2,y1+3.4,2.2,y1+3.8,TRIM,WHITE,0,zc);disc(m,2.2,1.5,y1+3.8,WHITE,0,zc);y2=y1+3.8;octa(m,1.62,y2,.07,y2+12.8,WALL,0,0,zc)
    for k in range(18):t=k/18;q=lambda t:1.62+(.07-1.62)*t;octa(m,q(t)+.03,y2+12.8*t,q(t+1/18)+.004,y2+12.8*(t+1/18),WALL,0,2,zc)
    Y=y2+12.7;bar(m,(0,Y,zc),(0,Y+2.1,zc),.09,.09,BLACK,1);octa(m,.05,Y+.2,.26,Y+.45,TRIM,GOLD,1,zc);octa(m,.26,Y+.45,.05,Y+.7,TRIM,GOLD,1,zc);bar(m,(-.75,Y+1.35,zc),(.75,Y+1.35,zc),.07,.05,GOLD,1);m.quad(A(-.6,Y+1.5,zc),A(.35,Y+1.5,zc),A(.6,Y+2.3,zc),A(-.75,Y+2.2,zc),(0,0,-1),TRIM,GOLD,1);return m
def lighthouse(n,f,v):
    """木灯塔：石座，八角的白塔身，上头一圈铁栏杆，玻璃灯室，黑顶盖"""
    m=Module();octa(m,4.3,-5,4.1,1.3,TRIM,STONE);disc(m,4.1,3.3,1.3,COPE);R=lambda y:3.4-(y-1.3)*.079;octa(m,R(1.3),1.3,R(18.4),18.4,WALL)
    for k in range(38):y=1.5+k*.44;octa(m,R(y)+.035,y,R(y+.44)+.004,y+.44,WALL,0,2)
    for i in range(8):a=(i+.5)*pi/4;bar(m,(cos(a)*(R(1.3)+.02),1.3,sin(a)*(R(1.3)+.02)),(cos(a)*(R(18.4)+.02),18.4,sin(a)*(R(18.4)+.02)),.20,.20,WHITE,0)
    for k,y in enumerate((5.2,9.8,14.2)):r=R(y+.6)*cos(pi/8);pane(m,0,y,-r,0,-1,.8,1.25);pane(m,-r,y+1.5,0,-1,0,.8,1.25);pane(m,r,y+1.5,0,1,0,.8,1.25)
    r=R(2.)*cos(pi/8);ab(m,-.7,.7,1.3,3.7,-r-.35,-r+.1,RED,0,'flrt');[ab(m,x-.14,x+.14,1.3,3.9,-r-.5,-r+.1,WHITE,1,'flrt') for x in(-.84,.84)];m.tri([A(-1.15,3.9,-r-.5),A(1.15,3.9,-r-.5),A(0,4.6,-r-.5)],(0,0,-1),TRIM,WHITE,1);[m.quad(A(x*1.2,3.88,-r-.55),A(x*1.2,3.88,-r+.2),A(0,4.7,-r+.2),A(0,4.7,-r-.55),(x*.5,.85,0),TRIM,GREY,1) for x in(-1,1)]
    for k in range(4):ab(m,-1.5+.1*k,1.5-.1*k,-2,.35+.26*k,-r-2.6+.45*k,-r,STONE,0,'flrt')
    octa(m,2.05,18.0,3.0,18.5,TRIM,WHITE);octa(m,3.0,18.5,3.0,18.75,TRIM,BLACK);disc(m,3.0,.5,18.75,GREY)
    for i in range(24):
        a,b=i*pi/12,(i+1)*pi/12;q=2.85;bar(m,(cos(a)*q,18.7,sin(a)*q),(cos(a)*q,19.85,sin(a)*q),.06,.06,BLACK,0 if i%3==0 else 2)
        for y in(19.25,19.85):bar(m,(cos(a)*q,y,sin(a)*q),(cos(b)*q,y,sin(b)*q),.06,.07,BLACK,0 if y>19.5 else 1)
    octa(m,1.75,18.75,1.75,19.4,TRIM,BLACK);m.limb=9;octa(m,1.62,19.4,1.62,21.7,TRIM,LIME);m.limb=0
    for i in range(8):a=(i+.5)*pi/4;bar(m,(cos(a)*1.7,19.4,sin(a)*1.7),(cos(a)*1.7,21.7,sin(a)*1.7),.12,.12,BLACK,0)
    for y in(20.15,20.95):
        for i in range(8):a,b=(i+.5)*pi/4,(i+1.5)*pi/4;bar(m,(cos(a)*1.66,y,sin(a)*1.66),(cos(b)*1.66,y,sin(b)*1.66),.05,.05,BLACK,1)
    octa(m,2.05,21.65,1.95,21.9,TRIM,BLACK);octa(m,1.95,21.9,1.2,22.8,TRIM,BLACK);octa(m,1.2,22.8,.25,23.4,TRIM,BLACK);octa(m,.25,23.4,.25,23.75,TRIM,BLACK,1);octa(m,.30,23.75,.05,24.2,TRIM,GOLD,1);bar(m,(0,24.1,0),(0,25.5,0),.06,.06,BLACK,1);return m
FORMS.update({'salt':(salt,4,(3,),(1,)),'cape':(cape,4,(3,),(1,)),'garrison':(garrison,4,(3,4),(1,)),'captain':(captain,4,(3,),(1,)),'fishhouse':(fishhouse,4,(2,),(1,)),'townhall':(townhall,1,(4,),(1,)),'ybits':(yardbits,9,(2,),(1,)),'windmill':(windmill,1,(2,),(1,)),'meeting':(meeting,1,(2,),(1,)),'lighthouse':(lighthouse,1,(2,),(1,))})
