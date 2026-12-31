"""大本营·拉普拉塔河口的西班牙房子：茅草泥屋、白灰平顶宅、筒瓦宅、带院子的两层宅、瞭望塔、拱廊交易所、双塔大教堂、棱堡石城。"""
from kit import *
from kit import cone
A=lambda x,y,z:P((0,x),(0,0,y),(0,z))                          # 全用米
def ab(m,x0,x1,y0,y1,z0,z1,c,rk=1,s='fblrt',ao=1.,mat=TRIM):m.box((0,x0),(0,x1),(0,0,y0),(0,0,y1),(0,z0),(0,z1),mat,c,rk,s,ao)
def reja(m,side,u,q,w,y,h,d=0.,belly=.26,cage=False):
    """铁花窗栅，凸在墙外；cage 是木头的窗笼，下有托、上有瓦檐"""
    a=lambda t:(u,q+t);c=WOOD if cage else BLACK;e=d+belly
    if cage:
        slab(m,side,a(-w/2-.12),a(w/2+.12),up(y,-.34),up(y,-.10),d,e+.10,TRIM,OAK,1);slab(m,side,a(-w/2-.12),a(w/2+.12),up(y,h+.06),up(y,h+.20),d,e+.12,TRIM,OAK,1);slab(m,side,a(-w/2-.2),a(w/2+.2),up(y,h+.20),up(y,h+.32),d,e+.26,TRIM,BRICK,1)
        slab(m,side,a(-w/2-.06),a(w/2+.06),up(y,-.10),up(y,h*.30),e-.03,e,TRIM,c,1)
    n=7 if cage else 5
    for k in range(n+1):t=-w/2+w*k/n;slab(m,side,a(t-.022),a(t+.022),up(y,-.10),up(y,h+.08),e-.04,e,TRIM,c,1 if k in(0,n) else 2)
    for z in(-.08,h*.5,h+.04):
        slab(m,side,a(-w/2),a(w/2),up(y,z),up(y,z+.05),e-.04,e,TRIM,c,1)
        for t in(-1,1):slab(m,side,a(t*w/2-.025),a(t*w/2+.025),up(y,z),up(y,z+.05),d,e,TRIM,c,2)
def parapet(m,h=.80,t=.30,col=LIME,spouts=True,floor=True):
    """平顶：铺红砖的露台，四周女儿墙，墙外一道线脚、几个排水嘴"""
    if floor:m.quad(P(-1,(1,0,0),-1),P(1,(1,0,0),-1),P(1,(1,0,0),1),P(-1,(1,0,0),1),(0,1,0),ROOF,0,0,None,.9)
    for sd in'fblr':
        slab(m,sd,(-1,0),(1,0),(1,0,0),(1,0,h),-t,0,WALL,0,0);X,n=_wall(sd);c=lambda u,y,d:(lambda p:P(p[0],y,p[1]))(X(u,0,d));m.quad(c(-1,(1,0,0),-t),c(1,(1,0,0),-t),c(1,(1,0,h),-t),c(-1,(1,0,h),-t),(-n[0],0,-n[2]),WALL,0,0,None,.8)
        slab(m,sd,(-1,-.08),(1,.08),(1,0,h),(1,0,h+.13),-t-.06,.08,TRIM,col,1);slab(m,sd,(-1,-.10),(1,.10),(1,0,-.10),(1,0,.08),0,.12,TRIM,col,1)
        if spouts and sd in'fb':
            for u in(-.7,0,.7):slab(m,sd,(u,-.07),(u,.07),(1,0,.12),(1,0,.24),0,.55,TRIM,BRICK,2)
def _wall(sd):
    from kit import _WALL;return _WALL[sd]
def portal(m,u,q,w,h,col=GREEN,stone=COPE,y=(0,0,.32),crown=True):
    """石头门框、两扇钉门、门楣上一截山花"""
    a=lambda t:(u,q+t);door(m,'f',u,q,w,y,h,col,stone)
    for t in(-1,1):e=sorted((t*(w/2+.14),t*(w/2+.44)));slab(m,'f',a(e[0]),a(e[1]),(0,0,-.2),up(y,h+.2),0,.14,TRIM,stone,1);slab(m,'f',a(e[0]-.05),a(e[1]+.05),up(y,h+.08),up(y,h+.26),0,.20,TRIM,stone,2)
    slab(m,'f',a(-w/2-.56),a(w/2+.56),up(y,h+.26),up(y,h+.46),0,.24,TRIM,stone,1);slab(m,'f',a(-.02),a(.02),up(y,.03),up(y,h-.03),.04,.06,TRIM,BLACK,2)
    if crown:
        X,n=_wall('f');c=lambda t,z,d:(lambda p:P(p[0],up(y,z),p[1]))(X(u,q+t,d));m.tri([c(-w/2-.5,h+.46,.16),c(w/2+.5,h+.46,.16),c(0,h+1.05,.16)],n,TRIM,stone,1)
def casa(n,f,v,smoke=True,terrace=True):
    """临街白灰宅。v 末位：0 平顶 1 筒瓦坡顶；再两位换门窗的花样"""
    m=Module();box4(m);base(m,.42,.06,(COPE,STONE,BROWN,COPE)[v>>1&3]);dk=n//2;look=v>>1&3
    if v&1:R=Roof(m,'x',.45,.62,.18,.12,OAK);R.tiles(n*6);m.ridge((-1,-.18),(1,.18),.2,.2)
    else:parapet(m,floor=terrace)
    for g in range(1,f):
        for sd in'flr':slab(m,sd,(-1,0),(1,0),(g/f,0,-.08),(g/f,0,.10),0,.10,TRIM,LIME,1)
    for sd in'fblr':
        for t in(-1,1):slab(m,sd,(t,min(0,-t*.34)),(t,max(0,-t*.34)),(0,0,.4),(1,0,-.05),0,.05,TRIM,LIME,1)
    for k in range(n):
        u=-1+2*(k+.5)/n
        if k==dk:portal(m,u,0,1.25,2.25,(GREEN,OAK,BLUE,OAK)[look])
        else:window(m,'f',u,0,.95,(0,0,1.0),1.65,5,LIME,None,True,bay=k%4);reja(m,'f',u,0,1.05,(0,0,1.0),1.65,cage=look==1)
        if f>1:
            y=(.5,0,.34 if look!=2 or k%2 else .95);h=2.0 if look!=2 or k%2 else 1.3;window(m,'f',u,0,.95,y,h,5,LIME,(GREEN,None,BLUE,GREEN)[look],False,bay=(k+1)%4)
            if look!=2:                                            # 楼上小阳台
                slab(m,'f',(u,-.95),(u,.95),(.5,0,.14),(.5,0,.26),0,.72,TRIM,LIME,1)
                for t in range(8):slab(m,'f',(u,-.9+t*.257-.015),(u,-.9+t*.257+.015),(.5,0,.26),(.5,0,1.12),.66,.69,TRIM,BLACK,2)
                slab(m,'f',(u,-.93),(u,.93),(.5,0,1.10),(.5,0,1.16),.64,.71,TRIM,BLACK,1)
    for sd in'lr':
        for u in(-.45,.45):window(m,sd,u,0,.8,(0,0,1.15),1.3,5,LIME,bay=1);reja(m,sd,u,0,.86,(0,0,1.15),1.3)
        if f>1:window(m,sd,0,0,.85,(.5,0,.7),1.35,5,LIME,GREEN if look==0 else None,bay=2)
    if smoke:m.chimney(.6,.35,.6,.6,1.1 if v&1 else 1.0,LIME,1,False,.7 if v&1 else 0)
    if not v&1 and f==1:                                           # 露台上晾着东西、摆着花盆
        for x in(-.5,.1):cone(m,0,0,0,0,0,.01,0,0,TRIM,BRICK,2,4)
        m.box((-.55,0),(-.55,.5),(1,0,0),(1,0,.45),(.3,0),(.3,.5),TRIM,BRICK,2);m.box((-.55,.05),(-.55,.45),(1,0,.45),(1,0,.95),(.3,.05),(.3,.45),TRIM,GREEN,2)
    return m
def arches(m,Q,L,n,y0,spring,rise,top,nn,rk=0,pier=.42,depth=.5,mat=WALL,aux=0,trim=LIME):
    """一排连拱。Q(沿 0–L, 高, 往里) 给点；柱、拱肩、拱底都有厚度"""
    w=L/n;hw=w/2-pier/2;e=tuple(np.subtract(Q(1,0,0),Q(0,0,0)));q=lambda a,b,c,d,nr,ao=1.,mt=mat,ax=aux,r=rk:m.quad(*(A(*Q(*t)) for t in(a,b,c,d)),nr,mt,ax,r,None,ao)
    for k in range(n+1):
        a,b=max(0,k*w-pier/2),min(L,k*w+pier/2);q((a,y0,0),(b,y0,0),(b,spring,0),(a,spring,0),nn);q((a,y0,0),(a,y0,depth),(a,spring,depth),(a,spring,0),tuple(-t for t in e),.8);q((b,y0,0),(b,y0,depth),(b,spring,depth),(b,spring,0),e,.8)
        q((a-.07,spring-.14,-.07),(b+.07,spring-.14,-.07),(b+.07,spring+.06,-.07),(a-.07,spring+.06,-.07),nn,1.,TRIM,trim,1);q((a-.06,y0,-.06),(b+.06,y0,-.06),(b+.06,y0+.4,-.06),(a-.06,y0+.4,-.06),nn,.9,TRIM,COPE,1)
        if k<n:
            c=(k+.5)*w;N=8;pt=lambda j:(c-cos(j*pi/N)*hw,spring+sin(j*pi/N)*rise)
            for j in range(N):
                (x0,y_0),(x1,y_1)=pt(j),pt(j+1);q((x0,y_0,0),(x1,y_1,0),(x1,top,0),(x0,top,0),nn);q((x0,y_0,0),(x1,y_1,0),(x1,y_1,depth),(x0,y_0,depth),(0,-1,0),.6)
                o=lambda j,s:(c-cos(j*pi/N)*(hw+s),spring+sin(j*pi/N)*(rise+s));u0,u1=o(j,.16),o(j+1,.16);q((x0,y_0,-.05),(x1,y_1,-.05),(*u1,-.05),(*u0,-.05),nn,1.,TRIM,trim,1)
        if 0<k<n:q((a,spring,0),(b,spring,0),(b,top,0),(a,top,0),nn)
    for a,b in((0,pier/2),(L-pier/2,L)):q((a,spring,0),(b,spring,0),(b,top,0),(a,top,0),nn)
def patio(n,f,v):
    """带院子的宅：四面房围一个铺地的院子，院里一圈廊、一口井。v&1 筒瓦往院里披，否则平顶。宽 14 深 15 用米写"""
    m=Module();W_,D_=7.,7.5;X0,X1,Z0,Z1=-3.3,3.3,-2.2,4.2;box4(m);base(m,.42,.06,COPE);dk=n//2;H=(1,0,0);Y=lambda y:(y,0,0)
    q=lambda x,y,z:P((0,x),y,(0,z));R0,R1=(-W_,-D_),(W_,D_)
    ring4=lambda a,b,ya,yb,nrm,mat,aux,rk,ao=1.:[m.quad(q(p[0],ya,p[1]),q(r[0],ya,r[1]),q(s[0],yb,s[1]),q(t[0],yb,t[1]),nrm(i),mat,aux,rk,None,ao) for i,(p,r,s,t) in enumerate((((a[0],a[2]),(a[1],a[2]),(b[1],b[2]),(b[0],b[2])),((a[1],a[2]),(a[1],a[3]),(b[1],b[3]),(b[1],b[2])),((a[1],a[3]),(a[0],a[3]),(b[0],b[3]),(b[1],b[3])),((a[0],a[3]),(a[0],a[2]),(b[0],b[2]),(b[0],b[3]))))]
    O=(-W_,W_,-D_,D_);I=(X0,X1,Z0,Z1);inn=((0,0,1),(-1,0,0),(0,0,-1),(1,0,0))
    if v&1:                                                        # 四面瓦坡，外头高、院里低
        hi=(1,1,0);lo=(1,0,-.1);O2=(-W_-.3,W_+.3,-D_-.4,D_+.4);I2=(X0+.5,X1-.5,Z0+.5,Z1-.5);M=(-5.,5.,-4.9,6.)
        ring4(M,I2,hi,lo,lambda i:((0,.94,.34),(-.34,.94,0),(0,.94,-.34),(.34,.94,0))[i],ROOF,0,0);ring4(M,O2,hi,lo,lambda i:((0,.9,-.43),(.43,.9,0),(0,.9,.43),(-.43,.9,0))[i],ROOF,0,0);ring4(O2,O2,(1,0,-.24),lo,lambda i:((0,0,-1),(1,0,0),(0,0,1),(-1,0,0))[i],TRIM,OAK,1,.8);ring4(I2,I2,(1,0,-.24),lo,lambda i:inn[i],TRIM,OAK,1,.8)
        def rows(a,b,s0,s1,k,nrm):
            for i in range(k+1):
                t=i/k;p=[s0[j]+(s1[j]-s0[j])*t for j in(0,1)];g=[a[j]+(b[j]-a[j])*t for j in(0,1)];d=(s1[0]-s0[0],s1[1]-s0[1]);l=hypot_(d);d=(d[0]/l*.09,d[1]/l*.09)
                for s in(-1,1):m.quad(q(p[0]+s*d[0],lo,p[1]+s*d[1]),q(g[0]+s*d[0],hi,g[1]+s*d[1]),P((0,g[0]),(1,1,.08),(0,g[1])),P((0,p[0]),(1,0,-.02),(0,p[1])),(nrm[0]+s*d[0]*7,.8,nrm[2]+s*d[1]*7),ROOF,1,2,None,.95)
        cs=lambda B:((B[0],B[2]),(B[1],B[2]),(B[1],B[3]),(B[0],B[3]))
        for i in range(4):
            j=(i+1)%4;rows(cs(M)[i],cs(M)[j],cs(O2)[i],cs(O2)[j],38,((0,0,-.4),(.4,0,0),(0,0,.4),(-.4,0,0))[i]);rows(cs(M)[i],cs(M)[j],cs(I2)[i],cs(I2)[j],20,((0,0,.4),(-.4,0,0),(0,0,-.4),(.4,0,0))[i])
            a,b=cs(M)[i],cs(M)[j];d=(b[1]-a[1],-(b[0]-a[0]));l=hypot_(d);d=(d[0]/l*.18,d[1]/l*.18)
            for s in(-1,1):m.quad(P((0,a[0]+s*d[0]),(1,1,-.04),(0,a[1]+s*d[1])),P((0,b[0]+s*d[0]),(1,1,-.04),(0,b[1]+s*d[1])),P((0,b[0]),(1,1,.18),(0,b[1])),P((0,a[0]),(1,1,.18),(0,a[1])),(s*d[0]*4,.7,s*d[1]*4),ROOF,1,1)
    else:
        ring4(O,I,H,H,lambda i:(0,1,0),ROOF,0,0,.9);parapet(m,.75,floor=False);ring4(I,I,H,(1,0,.45),lambda i:tuple(-t for t in inn[i]),WALL,0,0,.8);ring4(I,I,H,(1,0,.45),lambda i:inn[i],WALL,0,0,.8);ring4((X0-.2,X1+.2,Z0-.2,Z1+.2),(X0+.1,X1-.1,Z0+.1,Z1-.1),(1,0,.46),(1,0,.46),lambda i:(0,1,0),TRIM,LIME,1)
    ring4(I,I,(0,0,.3),H,lambda i:inn[i],WALL,0,0,.75)            # 院子
    for i in range(7):
        for j in range(7):x,z=X0+(X1-X0)*i/7,Z0+(Z1-Z0)*j/7;m.quad(A(x,.34,z),A(x+(X1-X0)/7,.34,z),A(x+(X1-X0)/7,.34,z+(Z1-Z0)/7),A(x,.34,z+(Z1-Z0)/7),(0,1,0),TRIM,COPE if (i+j)%2 else BRICK,1,None,.8)
    cone(m,0,1.0,.3,.55,.55,1.15,.55,.55,TRIM,LIME,1,10);cone(m,0,1.0,1.15,.62,.62,1.27,.62,.62,TRIM,COPE,1,10);[ab(m,s*.5-.03,s*.5+.03,1.2,2.5,.97,1.03,BLACK,2,'fblr') for s in(-1,1)];ab(m,-.5,.5,2.45,2.52,.97,1.03,BLACK,2)
    for x in(X0+.55,X1-.55):
        for z in(Z0+.55,Z1-.55):cone(m,x,z,.3,.28,.28,.85,.34,.34,TRIM,BRICK,1,7);cone(m,x,z,.8,.5,.5,1.5,.62,.62,TRIM,GREEN,1,7);cone(m,x,z,1.5,.62,.62,2.1,.1,.1,TRIM,GREEN,1,7)
    for k in range(5):                                             # 廊柱
        z=Z0+(Z1-Z0)*k/4
        for s in(-1,1):x=s*(X1-.55);m.box((0,x-.07),(0,x+.07),(0,0,.3),(1,0,-.2),(0,z-.07),(0,z+.07),TRIM,WOOD,2,'fblr')
    for k in range(n):                                             # 朝街
        u=-1+2*(k+.5)/n
        if k==dk:portal(m,u,0,1.5,2.5,(GREEN,OAK,GREEN,BLUE)[v&3],COPE,crown=f>1)
        else:window(m,'f',u,0,1.0,(0,0,1.05),1.7,5,LIME,bay=k%4);reja(m,'f',u,0,1.1,(0,0,1.05),1.7,cage=v&2>0)
        if f>1:window(m,'f',u,0,1.0,(.5,0,.36),2.0,5,LIME,GREEN if v&2 else None,False,bay=(k+2)%4)
    if f>1:                                                        # 一整条带瓦檐的木阳台
        slab(m,'f',(-.62,0),(.62,0),(.5,0,.10),(.5,0,.28),0,1.15,TRIM,OAK,1);slab(m,'f',(-.62,0),(.62,0),(.5,0,1.12),(.5,0,1.2),1.05,1.13,TRIM,WOOD,1)
        for k in range(29):u=-.62+1.24*k/28;slab(m,'f',(u,-.025),(u,.025),(.5,0,.28),(.5,0,1.12),1.07,1.11,TRIM,WOOD,2)
        for u in(-.61,-.2,.2,.61):slab(m,'f',(u,-.07),(u,.07),(.5,0,.2),(1,0,-.48),1.02,1.14,TRIM,WOOD,1);slab(m,'f',(u,-.08),(u,.08),(.5,0,-.35),(.5,0,.10),0,.7,TRIM,WOOD,2)
        m.quad(P(-.66,(1,0,-.55),(-1,-1.45)),P(.66,(1,0,-.55),(-1,-1.45)),P(.66,(1,0,-.08),-1),P(-.66,(1,0,-.08),-1),(0,.95,-.3),ROOF,0,1);slab(m,'f',(-.66,0),(.66,0),(1,0,-.66),(1,0,-.55),1.38,1.45,TRIM,OAK,1)
        for sd in'lr':slab(m,sd,(-1,0),(1,0),(.5,0,-.08),(.5,0,.10),0,.10,TRIM,LIME,1)
    for sd in'lr':
        for u in(-.6,-.1,.4):window(m,sd,u,0,.85,(0,0,1.2),1.35,5,LIME,bay=1);reja(m,sd,u,0,.9,(0,0,1.2),1.35);f>1 and window(m,sd,u,0,.85,(.5,0,.75),1.35,5,LIME,GREEN if v&2 else None,bay=3)
    m.chimney(.75,.75,.7,.7,.9,LIME,1,False,.6);return m
def hypot_(d):return (d[0]**2+d[1]**2)**.5
def mirador(n,f,v):
    """平顶宅，屋顶一角再起一座方塔，望船用"""
    m=casa(n,f,v&~1,False,False);m.quad(P(-1,(1,0,0),-1),P(1,(1,0,0),-1),P(1,(1,0,0),1),P(-1,(1,0,0),1),(0,1,0),TRIM,BRICK,0,None,.8);x0,x1,z0,z1=(-4.2,-.6,-2.6,1.0) if v&1 else (.6,4.2,-2.6,1.0);B=lambda a,b,c,d,y0,y1,mat,aux,rk,s='fblr',ao=1.:m.box((0,a),(0,b),(1,0,y0),(1,0,y1),(0,c),(0,d),mat,aux,rk,s,ao)
    B(x0,x1,z0,z1,0,5.4,WALL,0,0);B(x0-.14,x1+.14,z0-.14,z1+.14,2.7,2.9,TRIM,LIME,1,'fblrt');B(x0-.2,x1+.2,z0-.2,z1+.2,5.2,5.42,TRIM,LIME,1,'fblrtd');xc,zc=(x0+x1)/2,(z0+z1)/2
    for s0,s1,o in((x0,x1,z0),(x0,x1,z1)):B(s0-.1,s1+.1,o-.1,o+.1,5.42,6.1,WALL,0,0,'fblrt')
    for o in(x0,x1):B(o-.1,o+.1,z0,z1,5.42,6.1,WALL,0,0,'fblrt')
    for a in(x0,x1):
        for b in(z0,z1):B(a-.2,a+.2,b-.2,b+.2,5.42,6.55,TRIM,LIME,1,'fblrt')
    g=GLASS[5];du,v0,v1=g[1:];cc=.375
    for nx,nz in((0,-1),(0,1),(1,0),(-1,0)):
        for y in(.7,3.3):
            t=(-nz,nx);c=lambda s,yy,o:P((0,xc+nx*(1.8+o)+t[0]*s),(1,0,yy),(0,zc+nz*(1.8+o)+t[1]*s))
            m.quad(c(-.42,y,.02),c(.42,y,.02),c(.42,y+1.5,.02),c(-.42,y+1.5,.02),(nx,0,nz),FACADE,3,0,[(cc-du,v1),(cc+du,v1),(cc+du,v0),(cc-du,v0)])
            for a,b,p,q in((-.6,-.42,y-.1,y+1.65),(.42,.6,y-.1,y+1.65),(-.6,.6,y+1.5,y+1.7),(-.68,.68,y-.24,y-.08)):m.quad(c(a,p,.07),c(b,p,.07),c(b,q,.07),c(a,q,.07),(nx,0,nz),TRIM,LIME,1)
    B(xc-.04,xc+.04,zc-.04,zc+.04,5.2,8.2,TRIM,BLACK,1);return m
def pulperia(n,f,v):
    """酒馆：平顶白屋，门前一整条瓦顶木廊，摆着桌凳酒桶"""
    m=casa(n,1,0);m.quad(P((-1,-.4),(1,0,-1.35),(-1,-3.0)),P((1,.4),(1,0,-1.35),(-1,-3.0)),P((1,.4),(1,0,-.45),-1),P((-1,-.4),(1,0,-.45),-1),(0,.96,-.3),ROOF,0,0)
    for k in range(n*6+1):
        x=-1+2*k/(n*6)
        for s in(-1,1):m.quad(P((x,s*.10),(1,0,-1.35),(-1,-3.0)),P((x,s*.10),(1,0,-.45),-1),P((x,0),(1,0,-.38),-1),P((x,0),(1,0,-1.28),(-1,-3.0)),(s*.7,.7,-.2),ROOF,1,2)
    slab(m,'f',(-1,-.4),(1,.4),(1,0,-1.52),(1,0,-1.36),2.9,3.0,TRIM,OAK,1)
    for k in range(n+2):x=-1+2*k/(n+1);slab(m,'f',(x,-.10),(x,.10),(0,0,-1.2),(1,0,-1.45),2.70,2.90,TRIM,WOOD,0);slab(m,'f',(x,-.3),(x,.3),(1,0,-1.62),(1,0,-1.48),2.68,2.92,TRIM,WOOD,2)
    slab(m,'f',(-1,-.3),(1,.3),(0,0,-1.2),(0,0,.16),0,3.05,TRIM,BRICK,0)
    for x in(-.72,.60):
        slab(m,'f',(x,-.7),(x,.7),(0,0,.86),(0,0,.94),1.2,1.95,TRIM,OAK,1)
        for t in(-.55,.55):slab(m,'f',(x,t-.05),(x,t+.05),(0,0,.16),(0,0,.86),1.5,1.62,TRIM,WOOD,1)
        for d in(.85,2.15):slab(m,'f',(x,-.7),(x,.7),(0,0,.52),(0,0,.60),d,d+.28,TRIM,OAK,1);[slab(m,'f',(x,t-.05),(x,t+.05),(0,0,.16),(0,0,.52),d+.1,d+.18,TRIM,WOOD,2) for t in(-.55,.55)]
    m.limb=9
    for x in(-.35,.35):slab(m,'f',(x,-.12),(x,.12),(1,0,-1.95),(1,0,-1.6),1.6,1.84,TRIM,LIME,1)
    m.limb=0;slab(m,'f',(0,.95),(0,2.2),(1,0,-1.36),(1,0,-.72),3.0,3.06,TRIM,OAK,1);return m
def rancho(n,f,v):
    """牧人的泥屋：土墙抹灰，厚草顶压得低，门上挂牛皮，旁边一间草棚"""
    m=Module();r=Random(v*11+n);box4(m);base(m,.16,.10,BROWN);R=Roof(m,'x',.95,.75,.55,.30,BROWN)
    for z in(-1,1):                                                # 草一层层披下来，檐口参差
        for k in range(6):
            a=k/6;R.m.quad(R.at(R.x0,a,.10,z),R.at(R.x1,a,.10,z),R.at(R.x1,min(1,a+.2),.0,z),R.at(R.x0,min(1,a+.2),.0,z),(0,1,z*.9),ROOF,0,1,None,1.,1)
            for i in range(34):t=-1+2*(i+r.random())/34;w=r.uniform(.10,.2);m.tri([R.at((t,-w),a+.03,.09,z),R.at((t,w),a+.03,.09,z),R.at((t,r.uniform(-.1,.1)),a-r.uniform(.03,.07),.05,z)],(0,.8,z),TRIM,STRAW if r.random()<.6 else CANVAS,2,None,.72)
    for t in np.linspace(-1,1,9):bar_=.10;m.box((t,-.07),(t,.07),(1,1,-.02),(1,1,.16),(0,-.55),(0,.55),TRIM,WOOD,1,'fblrt')
    door(m,'f',(-.25,.3)[v&1],0,.95,(0,0,.12),1.72,CANVAS if v&2 else OAK,WOOD);window(m,'f',(.45,-.4)[v&1],0,.55,(0,0,.95),.6,5,WOOD,OAK,bay=1);window(m,'r',0,0,.5,(0,0,.95),.55,5,WOOD,bay=1)
    for t in(-.94,-.45,.1,.7,.96):slab(m,'f',(t,-.07),(t,.07),(0,0,-.2),(1,0,0),0,.07,TRIM,BROWN,1)
    if v&2:                                                        # 草棚
        x0,x1=(1,.55),(1,3.7)
        for x in(x0,x1):
            for z in(-.85,.75):m.box((x[0],x[1]-.08),(x[0],x[1]+.08),(0,0,-.8),(0,0,2.35),(z,-.08),(z,.08),TRIM,WOOD,0,'fblr')
        m.box((1,.3),(1,4.0),(0,0,2.32),(0,0,2.55),(-1,-.1),(1,.0),TRIM,STRAW,0,'fblrtd');m.box((1,1.0),(1,3.2),(0,0,.0),(0,0,.5),(.1,0),(.6,0),TRIM,STRAW,1)
    m.chimney(-.7,.2,.55,.55,.5,BROWN,1,False,.8);return m
def lonja(n,f,v):
    """交易所：底下一排石拱廊，楼上一溜落地窗，当中山墙挂着钟。宽 17 深 11"""
    m=Module();W_,D_=8.5,5.5;Y=lambda y:(0,0,y);B=lambda x0,x1,y0,y1,z0,z1,mat=WALL,aux=0,rk=0,s='fblr',ao=1.:m.box((0,x0),(0,x1),Y(y0),Y(y1),(0,z0),(0,z1),mat,aux,rk,s,ao)
    B(-W_,W_,-6,.35,-D_-.15,D_,TRIM,COPE,0,'fblrt',.9);B(-W_,W_,.35,7.9,-D_+3.0,D_);B(-W_,W_,4.35,7.9,-D_,-D_+3.);ab(m,-W_,W_,4.3,4.36,-D_+.4,-D_+3,OAK,0,'d')
    arches(m,lambda u,y,d:(-W_+u,y,-D_+d),17.,6,.35,2.75,1.15,4.4,(0,0,-1));[arches(m,lambda u,y,d,s=s:(s*(W_-d),y,-D_+u*1.0),3.2,1,.35,2.75,1.15,4.4,(s,0,0)) for s in(-1,1)]
    B(-W_-.16,W_+.16,4.4,4.64,-D_-.16,D_+.1,TRIM,LIME,1,'fblrt');B(-W_-.25,W_+.25,7.7,7.95,-D_-.25,D_+.25,TRIM,LIME,1,'fblrtd')
    H=7.9;R=2.5;zr=0
    for s in(-1,1):                                                # 瓦顶四坡
        m.quad(A(-W_-.5,H,s*(D_+.5)),A(W_+.5,H,s*(D_+.5)),A(W_-4.6,H+R,0),A(-W_+4.6,H+R,0),(0,.92,s*.4),ROOF,0,0);m.tri([A(s*(W_+.5),H,-D_-.5),A(s*(W_+.5),H,D_+.5),A(s*(W_-4.6),H+R,0)],(s*.45,.9,0),ROOF,0,0)
        for k in range(47):
            x=-W_-.4+(2*W_+.8)*k/46;t=min(1,(W_+.5-abs(x))/5.1)
            for e in(-1,1):m.quad(A(x+e*.1,H,s*(D_+.5)),A(x+e*.1,H+R*t,s*(D_+.5)*(1-t)),A(x,H+R*t+.07,s*(D_+.5)*(1-t)),A(x,H+.07,s*(D_+.5)),(e*.7,.7,s*.3),ROOF,1,2)
        for k in range(1,28):
            z=-D_-.5+(2*D_+1)*k/28;t=1-abs(z)/(D_+.5)
            for e in(-1,1):m.quad(A(s*(W_+.5),H,z+e*.1),A(s*(W_+.5-5.1*t),H+R*t,z+e*.1),A(s*(W_+.5-5.1*t),H+R*t+.07,z),A(s*(W_+.5),H+.07,z),(s*.3,.7,e*.7),ROOF,1,2)
    ab(m,-W_+4.5,W_-4.5,H+R-.08,H+R+.16,-.2,.2,1,1,'fblrt',1.,ROOF)
    for k in range(6):
        u=(k+.5)*17./6-8.5;window(m,'f',0,u,1.1,Y(4.75),2.2,5,LIME,GREEN,False,bay=k%4);slab(m,'f',(0,u-1.),(0,u+1.),Y(4.64),Y(4.74),0,.65,TRIM,LIME,1);slab(m,'f',(0,u-.98),(0,u+.98),Y(5.6),Y(5.66),.58,.64,TRIM,BLACK,1);[slab(m,'f',(0,u-.96+j*.24-.014),(0,u-.96+j*.24+.014),Y(4.74),Y(5.6),.59,.62,TRIM,BLACK,2) for j in range(9)]
        ab(m,u-.55,u+.55,.4,2.9,-D_+2.94,-D_+3.0,GREEN if k%2 else OAK,1,'f')
        for t in(0,.6):ab(m,u-1.1+t,u-.6+t,.35,.35+.55*(1+(k%2)),-D_+1.6,-D_+2.2,(OAK,STRAW,BROWN)[(k+int(t*2))%3],2)
    for sd in'lr':
        for t in(-1.2,1.6,4.0):window(m,sd,0,t if sd=='r' else -t,.95,Y(5.0),1.6,5,LIME,GREEN,bay=1)
    # 当中的山花和钟
    B(-2.0,2.0,7.9,10.1,-D_-.12,-D_+.5,WALL,0,0,'fblrt');B(-1.1,-.72,10.1,12.2,-D_-.1,-D_+.45,WALL,0,0);B(.72,1.1,10.1,12.2,-D_-.1,-D_+.45,WALL,0,0);B(-1.25,1.25,12.2,12.5,-D_-.2,-D_+.55,TRIM,LIME,0,'fblrtd');m.tri([A(-1.2,12.5,-D_),A(1.2,12.5,-D_),A(0,13.5,-D_)],(0,0,-1),WALL,0,0);m.tri([A(-1.2,12.5,-D_+.4),A(1.2,12.5,-D_+.4),A(0,13.5,-D_+.4)],(0,0,1),WALL,0,0)
    for s in(-1,1):m.quad(A(s*1.3,12.45,-D_-.1),A(s*1.3,12.45,-D_+.5),A(0,13.65,-D_+.5),A(0,13.65,-D_-.1),(s*.6,.8,0),TRIM,LIME,1);m.quad(A(s*2.0,7.95,-D_-.1),A(s*3.6,7.95,-D_-.1),A(s*2.6,8.6,-D_-.1),A(s*2.,10.,-D_-.1),(0,0,-1),WALL,0,0)
    cone(m,0,-D_+.18,10.7,.46,.46,11.3,.30,.30,TRIM,GOLD,0,9);cone(m,0,-D_+.18,11.3,.30,.30,11.6,.08,.08,TRIM,GOLD,1,9);B(-2.1,2.1,9.95,10.15,-D_-.2,-D_+.55,TRIM,LIME,1,'fblrtd');window(m,'f',0,0,.9,Y(8.3),1.2,5,LIME,None,d=.13,bay=1)
    return m
def tinglado(n,f,v):
    """船厂的敞棚：木柱瓦顶，里头锯木台和一摞船板"""
    m=Module()
    for x in np.linspace(-.94,.94,n+1):
        for z in(-.9,.9):m.box((x,-.14),(x,.14),(0,0,-3),(1,0,0),(z,-.14),(z,.14),TRIM,WOOD,0,'fblr')
        for s in(-1,1):m.box((x,-.07),(x,.07),(1,0,-.5),(1,0,-.34),(s*.55,-.0),(s*.9,0),TRIM,WOOD,2) if s>0 else m.box((x,-.07),(x,.07),(1,0,-.5),(1,0,-.34),(-.9,0),(-.55,0),TRIM,WOOD,2)
    for z in(-.9,.9):m.box(-1,1,(1,0,-.2),(1,0,.06),(z,-.13),(z,.13),TRIM,WOOD,0,'fbtd')
    R=Roof(m,'x',.5,.6,.45,.12,OAK);R.tiles(n*6);m.ridge((-1,-.4),(1,.4),.2,.2)
    bar(m,(-5.,1.1,0),(-.6,1.1,0),.42,.18,STRAW,1);[bar(m,(x,0,-.6),(x,1.,.0),.1,.1,OAK,1) for x in(-4.4,-1.4)];[bar(m,(1.,.14+i*.17,.9),(5.,.14+i*.17,.9),.9,.13,OAK if i%2 else STRAW,1) for i in range(6)];return m
def bits(n,f,v):
    """0 晾牛皮的架子 1 街灯 2 牛栏一段（可拉长） 3 高轮牛车 4 泥炉 5 铁架水井 6 牛 7 白灰矮墙一段（可拉长） 8 炮 9 陶缸酒桶 10 长旒"""
    m=Module();r=Random(v*37+3)
    def tube(x,z,y0,r0,y1,r1,c,rk=0,k=10,ao=1.):cone(m,x,z,y0,r0,r0,y1,r1,r1,TRIM,c,rk,k,ao)
    if v==0:
        for x in(-3.3,-1.1,1.1,3.3):bar(m,(x,-.4,0),(x,2.7,0),.13,.13,WOOD,0)
        for y in(2.6,):bar(m,(-3.6,y,0),(3.6,y,0),.10,.10,OAK,0)
        for k in range(3):
            c=(BROWN,CANVAS,WOOD)[k];x=-2.2+k*2.2;pts=[(-.80,2.4),(-.45,2.5),(0,2.38),(.45,2.5),(.80,2.4),(.60,1.9),(.72,1.1),(.95,.55),(.45,.72),(0,.45),(-.45,.72),(-.95,.55),(-.72,1.1),(-.60,1.9)]
            for i in range(len(pts)):
                a,b=pts[i],pts[(i+1)%len(pts)]
                for s in(-1,1):m.tri([A(x+a[0],a[1],s*.03+.05*sin(a[0]*4)),A(x+b[0],b[1],s*.03+.05*sin(b[0]*4)),A(x,1.5,s*.03+.10)],(0,.15,s),TRIM,c,0,None,.9)
            for i in range(5):a=r.uniform(0,6.3);q=r.uniform(.12,.25);m.tri([A(x-.3+i*.15-q,1.3+.2*(i%3),-.045),A(x-.3+i*.15+q,1.3+.2*(i%3),-.045),A(x-.3+i*.15,1.3+.2*(i%3)+q*1.4,-.045)],(0,.15,-1),TRIM,LIME,2)
    if v==1:
        bar(m,(0,-.4,0),(0,2.9,0),.14,.14,WOOD,0);bar(m,(0,2.75,0),(0,2.75,-.75),.06,.06,BLACK,1);bar(m,(0,2.15,0),(0,2.72,-.5),.04,.04,BLACK,2);m.limb=9;ab(m,-.13,.13,2.15,2.55,-.82,-.56,LIME,1,'fblr');m.limb=0;ab(m,-.18,.18,2.55,2.66,-.87,-.51,BLACK,1);ab(m,-.15,.15,2.09,2.15,-.84,-.54,BLACK,1)
    if v==2:
        for k in range(12):x=-1+2*(k+.5)/12;h=r.uniform(1.35,1.75);m.box((x,-.09),(x,.09),(0,0,-.6),(0,0,h),(0,-.08),(0,.08),TRIM,(WOOD,BROWN,OAK)[k%3],0,'fblrt')
        m.box(-1,1,(0,0,.95),(0,0,1.10),(0,-.15),(0,-.06),TRIM,OAK,1,'fbt')
    if v==3:
        for x in(-1.05,1.05):
            for i in range(14):
                a,b=i*pi/7,(i+1)*pi/7;g=lambda u,q,o:A(x+o,1.15+cos(u)*q,sin(u)*q)
                for o,s in((-.06,-1),(.06,1)):m.quad(g(a,1.15,o),g(b,1.15,o),g(b,.98,o),g(a,.98,o),(s,0,0),TRIM,WOOD,0)
                m.quad(g(a,1.15,-.06),g(b,1.15,-.06),g(b,1.15,.06),g(a,1.15,.06),(0,cos(a),sin(a)),TRIM,BLACK,0)
                if i%2==0:bar(m,(x,1.15,0),(x,1.15+cos(a)*1.0,sin(a)*1.0),.07,.07,OAK,1)
        ab(m,-.85,.85,1.15,1.28,-1.9,1.9,OAK,0,'fblrtd');bar(m,(0,1.2,-1.8),(0,1.05,-4.6),.14,.14,WOOD,0);bar(m,(-.9,1.12,-4.4),(.9,1.12,-4.4),.14,.14,OAK,1)
        for x in(-.85,.85):
            for k in range(7):bar(m,(x,1.2,-1.8+k*.6),(x*1.03,2.0,-1.8+k*.6),.05,.05,OAK,1)
        N=7                                                        # 芦席篷，盖着牛皮
        for i in range(N):
            a,b=i*pi/N,(i+1)*pi/N;g=lambda u,z,q=.92:A(cos(u)*q,1.95+sin(u)*.95,z)
            for s,n_ in((.93,1),(.90,-1)):m.quad(g(a,-1.7,s),g(b,-1.7,s),g(b,1.8,s),g(a,1.8,s),(cos(a+.2)*n_,sin(a+.2)*n_,0),TRIM,CANVAS if n_>0 else BROWN,0)
    if v==4:
        for a0,a1 in((0,1),):tube(0,0,-.3,.95,.45,.95,BROWN);N=5
        for k in range(5):t0,t1=k*pi/10,(k+1)*pi/10;tube(0,0,.45+sin(t0)*1.0,cos(t0)*.9,.45+sin(t1)*1.0,cos(t1)*.9+.001,CANVAS,0,10,.9)
        ab(m,-.26,.26,.5,1.0,-.95,-.86,BLACK,0,'f');tube(.35,.3,1.1,.12,1.75,.10,BROWN,1,6)
    if v==5:
        tube(0,0,-.5,.85,.75,.82,LIME,0,12);tube(0,0,.75,.92,.90,.92,COPE,0,12);tube(0,0,.90,.92,.905,.55,COPE,0,12)
        for s in(-1,1):bar(m,(s*.8,.8,0),(s*.8,2.2,0),.07,.07,BLACK,0)
        for i in range(8):a,b=i*pi/8,(i+1)*pi/8;bar(m,(cos(a)*.8,2.2+sin(a)*.5,0),(cos(b)*.8,2.2+sin(b)*.5,0),.07,.07,BLACK,0)
        bar(m,(0,2.7,0),(0,1.45,0),.03,.03,STRAW,1);tube(0,0,1.1,.16,1.45,.20,OAK,1,8)
    if v==6:                                                       # 牛，朝 +x
        c=BROWN;S=lambda pts:[m.quad(*[A(p[0],p[1]+q*p[3],s*p[2]) for p,q in((a,0),(b,0),(b,1),(a,1))],(0,.2,s),TRIM,c,0) for a,b in zip(pts,pts[1:]) for s in(-1,1)]
        B=[(-1.05,.72,.20,.62),(-.8,.66,.33,.74),(0,.60,.36,.78),(.6,.64,.33,.82),(.95,.85,.20,.55)];S(B)
        for a,b in zip(B,B[1:]):m.quad(A(a[0],a[1]+a[3],-a[2]),A(b[0],b[1]+b[3],-b[2]),A(b[0],b[1]+b[3],b[2]),A(a[0],a[1]+a[3],a[2]),(0,1,0),TRIM,c,0)
        m.quad(A(-1.05,.72,-.2),A(-1.05,.72,.2),A(-1.05,1.34,.2),A(-1.05,1.34,-.2),(-1,0,0),TRIM,c,0);ab(m,.9,1.5,1.0,1.38,-.15,.15,c,0,'fblrtd');ab(m,1.48,1.62,.98,1.2,-.11,.11,LIME,1)
        for x in(-.8,.65):[bar(m,(x,-.05,z),(x,.72,z),.13,.13,c,0) for z in(-.2,.2)]
        for s in(-1,1):bar(m,(1.05,1.34,s*.12),(1.12,1.52,s*.5),.06,.06,LIME,1);bar(m,(1.12,1.52,s*.5),(1.16,1.72,s*.55),.045,.045,LIME,1)
        bar(m,(-1.07,1.3,0),(-1.18,.6,0),.05,.05,WOOD,1)
        for k in range(3):m.quad(*[A(-.5+k*.45+dx,1.0+dy,s*.375) for dx,dy in((-.12,-.12),(.16,-.08),(.12,.18),(-.14,.12))],(0,.1,s),TRIM,LIME,1) if (s:=(-1)**k) else 0
    if v==7:
        m.box(-1,1,(0,0,-2),(0,0,1.75),(0,-.18),(0,.18),TRIM,LIME,0,'fblr',.95)
        for s in(-1,1):m.quad(P(-1,(0,0,1.72),(0,s*.30)),P(1,(0,0,1.72),(0,s*.30)),P(1,(0,0,2.0),0),P(-1,(0,0,2.0),0),(0,.8,s*.6),TRIM,BRICK,0)
    if v==8:
        cone_=lambda z0,r0,z1,r1,rk=0:[m.quad(A(cos(a)*r0,.92+sin(a)*r0,z0),A(cos(b)*r0,.92+sin(b)*r0,z0),A(cos(b)*r1,.92+sin(b)*r1,z1),A(cos(a)*r1,.92+sin(a)*r1,z1),(cos(a+.3),sin(a+.3),0),TRIM,BLACK,rk) for a,b in((i*pi/4,(i+1)*pi/4) for i in range(8))]
        cone_(.9,.10,.75,.25);cone_(.75,.25,-1.1,.17);cone_(-1.1,.22,-1.3,.22)
        for x in(-.32,.32):ab(m,x-.07,x+.07,.25,.85,-.6,.9,OAK,0,'fblrt');[tube(x*1.35,z,0,.0,.01,.0,OAK,2,3) for z in()]
        for z in(-.4,.6):ab(m,-.5,.5,.05,.42,z-.18,z+.18,WOOD,0)
    if v==9:
        for x,z,s in((-.7,0,1.),(.05,.25,.9),(.7,-.1,1.05)):
            for (y0,a),(y1,b) in zip(((0,.18),(.35,.40),(.75,.42),(1.0,.22),(1.12,.26)),((.35,.40),(.75,.42),(1.0,.22),(1.12,.26),(1.121,.1))):tube(x,z,y0*s,a*s,y1*s,b*s,BRICK if x else CANVAS,0,9)
    if v==10:
        bar(m,(0,-.5,0),(0,9.4,0),.13,.13,WOOD,0);tube(0,0,9.4,.12,9.6,.03,GOLD,1,6);m.limb=7;H0,H1=6.9,9.1;N=10
        for i in range(N):
            x0,x1=.08+3.6*i/N,.08+3.6*(i+1)/N
            lo,hi=(lambda q:H0+(H1-H0)*.44*q),(lambda q:H1-(H1-H0)*.44*q)                      # 素红长旒，越往外越窄。不画十字：那是丹麦旗
            for s in(-1,1):m.quad(A(x0,lo(i/N),s*.01),A(x1,lo((i+1)/N),s*.01),A(x1,hi((i+1)/N),s*.01),A(x0,hi(i/N),s*.01),(0,0,s),TRIM,RED,0)
        m.limb=0
    return m
def dome(m,x,z,y,r_,h,N=16,K=7,a=BLUE,b=LIME,rk=0,ribs=True):
    """瓷砖穹顶：蓝白格子，一道道白棱"""
    pt=lambda i,k:(lambda u,t:A(x+cos(u)*r_*cos(t),y+h*sin(t),z+sin(u)*r_*cos(t)))(2*pi*(i+.5)/N,k*pi/2/K*.94)
    for i in range(N):
        u=2*pi*(i+1)/N
        for k in range(K):t=(k+.5)*pi/2/K;m.quad(pt(i,k),pt(i+1,k),pt(i+1,k+1),pt(i,k+1),(cos(u)*cos(t),sin(t)*r_/h+.1,sin(u)*cos(t)),TRIM,b if (i+k)%2==0 else a,rk,None,(.8,.8,1,1) if k==0 else 1.)
def ogive(m,Q,c,w,y0,y1,n,col=BLACK,rk=0,frame=LIME,glass=None):
    """墙上一个圆拱洞：里头是暗的或玻璃，外头一圈石框。Q(沿墙, 高, 外凸)"""
    N=8;r_=w/2;pt=lambda j,s=0.:(c-cos(j*pi/N)*(r_+s),y1-r_+sin(j*pi/N)*(r_+s));q=lambda a,b,d,e,mat,aux,rr,uv=None:m.quad(*(A(*Q(*t)) for t in(a,b,d,e)),n,mat,aux,rr,uv)
    if glass:g=(.375-.066,.375+.066,.08,.86);uv=[(g[0],g[3]),(g[1],g[3]),(g[1],g[2]+.2),(g[0],g[2]+.2)];q((c-r_,y0,.03),(c+r_,y0,.03),(c+r_,y1-r_*.7,.03),(c-r_,y1-r_*.7,.03),FACADE,1,rk,uv)
    else:q((c-r_,y0,.03),(c+r_,y0,.03),(c+r_,y1-r_,.03),(c-r_,y1-r_,.03),TRIM,col,rk)
    for j in range(N):
        a,b=pt(j),pt(j+1);m.tri([A(*Q(*a,.035)),A(*Q(*b,.035)),A(*Q(c,y1-r_,.035))],n,TRIM,LEAD if glass else col,rk,None,.45 if glass else 1.);u,v_=pt(j,.26),pt(j+1,.26);q((*a,.12),(*b,.12),(*v_,.12),(*u,.12),TRIM,frame,1)
    for s in(-1,1):e=sorted((c+s*r_,c+s*(r_+.26)));q((e[0],y0,.12),(e[1],y0,.12),(e[1],y1-r_,.12),(e[0],y1-r_,.12),TRIM,frame,1)
def catedral(n,f,v):
    """大教堂：两座方钟楼顶着蓝白瓷砖穹顶，中殿瓦顶，十字交口再起一座大穹顶。正面朝海"""
    m=Module();W=lambda x0,x1,y0,y1,z0,z1,s='fblr',ao=1.:ab(m,x0,x1,y0,y1,z0,z1,0,0,s,ao,WALL);T=lambda *a,**k:ab(m,*a,**k)
    F=lambda z:(lambda u,y,d:(u,y,z-d));Bk=lambda z:(lambda u,y,d:(-u,y,z+d));Rt=lambda x:(lambda u,y,d:(x+d,y,u));Lt=lambda x:(lambda u,y,d:(x-d,y,-u))
    for k in range(4):T(-13.5+k*.35,13.5-k*.35,-6 if k==0 else 0,.35+.3*k,-24.5+k*.7,20.5,COPE if k%2 else STONE,0)
    y0=1.2;W(-10.5,10.5,y0,10.5,-14,12);W(-5.6,5.6,10.5,16.,-14.5,19);W(-5.6,5.6,y0,10.5,12,19);W(-12.2,12.2,y0,14.5,3.,13.)
    for x0,x1,z0,z1,y in((-10.5,10.5,-14,12,10.5),(-5.6,5.6,-14.5,19,16.),(-12.2,12.2,3,13,14.5)):T(x0-.25,x1+.25,y-.28,y+.05,z0-.25,z1+.25,LIME,0,'fblrtd')
    for s in(-1,1):                                                # 侧廊瓦顶、中殿瓦顶、耳堂瓦顶
        m.quad(A(s*10.7,10.5,-14),A(s*10.7,10.5,3),A(s*5.6,12.8,3),A(s*5.6,12.8,-14),(s*.4,.9,0),ROOF,0,0);m.quad(A(s*6.0,16.,-14.5),A(s*6.0,16.,19.3),A(0,19.2,19.3),A(0,19.2,-14.5),(s*.47,.88,0),ROOF,0,0)
        for k in range(60):
            z=-14.3+k*.56
            for e in(-1,1):m.quad(A(s*6.0,16.,z+e*.13),A(0,19.2,z+e*.13),A(0,19.3,z),A(s*6.,16.1,z),(s*.3,.7,e*.7),ROOF,1,2);k<30 and m.quad(A(s*10.7,10.5,z+e*.13),A(s*5.6,12.8,z+e*.13),A(s*5.6,12.9,z),A(s*10.7,10.6,z),(s*.3,.7,e*.7),ROOF,1,2)
        for z,n_ in((2.8,-1),(13.2,1)):m.quad(A(s*5.6,14.5,z),A(s*12.5,14.5,z),A(s*12.5,17.2,8),A(s*5.6,17.2,8),(0,.88,n_*.46),ROOF,0,0)
        m.tri([A(s*12.2,14.5,3),A(s*12.2,14.5,13),A(s*12.2,17.,8)],(s,0,0),WALL,0,0);Q=Rt(12.2) if s>0 else Lt(12.2);Q=(lambda u,y,d,s=s:(s*(12.2+d),y,8+u));ogive(m,Q,0,2.6,6.,12.,(s,0,0),glass=1)
        S=(lambda u,y,d,s=s:(s*(10.5+d),y,u));N_=(lambda u,y,d,s=s:(s*(5.6+d),y,u))
        for z in(-10.6,-6.4,-2.2):ogive(m,S,z,1.7,4.,8.6,(s,0,0),glass=1);ogive(m,N_,z,1.3,12.95,15.3,(s,0,0),rk=1,glass=1)
        for z in(-12.7,-8.5,-4.3,-.1):T(min(s*10.5,s*11.2),max(s*10.5,s*11.2),0,9.2,z-.45,z+.45,LIME,0,'fblrt')
    m.tri([A(-5.6,16,19),A(5.6,16,19),A(0,19,19)],(0,0,1),WALL,0,0)
    # 十字交口的大穹顶
    c8=lambda y0_,r0,y1_,r1,col,rk=0,k=16,mat=TRIM,x=0,z=8.,ao=1.:cone(m,x,z,y0_,r0,r0,y1_,r1,r1,mat,col,rk,k,ao)
    c8(16.,5.2,21.,5.2,0,0,16,WALL);c8(20.7,5.6,21.2,5.6,LIME);c8(21.2,5.6,21.21,4.8,LIME)
    for i in range(8):
        a=2*pi*i/8;t=(-sin(a),cos(a));nn=(cos(a),0,sin(a));ogive(m,lambda u,y,d,a=a,t=t:(cos(a)*(5.15+d)+t[0]*u,y,8+sin(a)*(5.15+d)+t[1]*u),0,1.3,17.6,20.4,nn,glass=1)
    dome(m,0,8.,21.2,5.1,5.4,20,9);c8(26.5,1.1,28.9,1.1,0,0,8,WALL);c8(28.9,1.35,29.1,1.35,LIME,0,8);dome(m,0,8.,29.1,1.2,1.4,8,3,rk=0);bar(m,(0,30.3,8),(0,32.6,8),.13,.13,BLACK,0);bar(m,(-.6,31.8,8),(.6,31.8,8),.12,.12,BLACK,1)
    for i in range(4):a=pi/4+i*pi/2;x,z=cos(a)*1.12,sin(a)*1.12;T(x-.28,x+.28,27.,28.5,8+z-.28,8+z+.28,BLACK,1,'fblr')
    # 正面：中间高墙、山花、大门、圆花窗
    W(-6.,6.,y0,15.6,-18.6,-14.2);T(-6.2,6.2,8.3,8.75,-18.9,-18.5,LIME,0,'fblrtd');T(-6.4,6.4,15.3,15.8,-19.0,-14.2,LIME,0,'fblrtd');m.tri([A(-6.2,15.8,-18.7),A(6.2,15.8,-18.7),A(0,19.6,-18.7)],(0,0,-1),WALL,0,0);m.tri([A(-6.2,15.8,-14.2),A(6.2,15.8,-14.2),A(0,19.6,-14.2)],(0,0,1),WALL,0,0)
    for s in(-1,1):m.quad(A(s*6.6,15.7,-19.0),A(s*6.6,15.7,-14.1),A(0,19.9,-14.1),A(0,19.9,-19.0),(s*.55,.83,0),TRIM,LIME,0);m.quad(A(s*6.6,15.4,-19.0),A(s*6.6,15.85,-19.),A(0,20.,-19.),A(0,19.5,-19.),(0,0,-1),TRIM,LIME,0)
    bar(m,(0,19.8,-18.8),(0,21.8,-18.8),.15,.15,BLACK,0);bar(m,(-.55,21.1,-18.8),(.55,21.1,-18.8),.13,.13,BLACK,1)
    for x in(-5.4,-2.9,2.9,5.4):
        for a,b in((y0,8.3),(8.75,15.3)):T(x-.42,x+.42,a,b,-18.95,-18.5,LIME,0,'flr');T(x-.55,x+.55,b-.5,b,-19.05,-18.5,LIME,1,'flrd');T(x-.55,x+.55,a,a+.6,-19.05,-18.5,COPE,1,'flrt')
    P_=F(-18.6);ogive(m,P_,0,2.9,y0,6.6,(0,0,-1),OAK);T(-.04,.04,y0,6.5,-18.68,-18.62,BLACK,1,'f');[ogive(m,P_,x,1.3,y0,4.6,(0,0,-1),OAK) for x in(-4.15,4.15)]
    for k in range(5):T(-1.4,1.4,y0+.7+k*.9,y0+.78+k*.9,-18.70,-18.62,BLACK,2,'ft')
    c=(.494,.52);r_=1.75;yc=11.9                                   # 圆花窗，立面图 22 第 4 张
    m.quad(A(-r_,yc-r_,-18.64),A(r_,yc-r_,-18.64),A(r_,yc+r_,-18.64),A(-r_,yc+r_,-18.64),(0,0,-1),FACADE,4,0,[(c[0]-.135,c[1]+.36),(c[0]+.135,c[1]+.36),(c[0]+.135,c[1]-.36),(c[0]-.135,c[1]-.36)])
    for i in range(20):a,b=i*pi/10,(i+1)*pi/10;g=lambda u,q:A(cos(u)*q,yc+sin(u)*q,-18.72);m.quad(g(a,r_*.96),g(b,r_*.96),g(b,r_*1.52),g(a,r_*1.52),(0,0,-1),TRIM,LIME,0)
    for x in(-4.15,4.15):ogive(m,P_,x,1.3,10.2,13.4,(0,0,-1),glass=1)
    # 两座钟楼
    for s in(-1,1):
        cx,cz,h=s*9.4,-17.2,3.5;W(cx-h,cx+h,y0,16.4,cz-h,cz+h);T(cx-h-.3,cx+h+.3,-5,1.9,cz-h-.3,cz+h+.3,COPE,0,'fblrt')
        for y in(8.3,16.1):T(cx-h-.3,cx+h+.3,y,y+.45,cz-h-.3,cz+h+.3,LIME,0,'fblrtd')
        h2=3.0;W(cx-h2,cx+h2,16.4,22.6,cz-h2,cz+h2);T(cx-h2-.35,cx+h2+.35,22.4,22.9,cz-h2-.35,cz+h2+.35,LIME,0,'fblrtd')
        for a in(-1,1):
            for b in(-1,1):
                T(cx+a*h-.45,cx+a*h+.45,1.9,16.1,cz+b*h-.45,cz+b*h+.45,LIME,0,'fblr') if 0 else [T(min(cx+a*(h-.75),cx+a*(h+.1)),max(cx+a*(h-.75),cx+a*(h+.1)),p,q,min(cz+b*(h-.75),cz+b*(h+.1)),max(cz+b*(h-.75),cz+b*(h+.1)),LIME,0,'fblr') for p,q in((1.9,8.3),(8.75,16.1))]
                T(cx+a*2.75-.3,cx+a*2.75+.3,16.5,22.4,cz+b*2.75-.3,cz+b*2.75+.3,LIME,1,'fblr') if 0 else None
                cone(m,cx+a*2.7,cz+b*2.7,22.9,.36,.36,23.7,.30,.30,TRIM,LIME,1,6);cone(m,cx+a*2.7,cz+b*2.7,23.7,.42,.42,24.9,.03,.03,TRIM,BLUE,1,6)
        for (nx,nz) in((0,-1),(1,0),(-1,0),(0,1)):
            t=(-nz,nx);G=lambda hh:(lambda u,y,d,nx=nx,nz=nz,t=t,hh=hh:(cx+nx*(hh+d)+t[0]*u,y,cz+nz*(hh+d)+t[1]*u))
            ogive(m,G(h2),0,2.4,17.3,21.9,(nx,0,nz));cone(m,cx+nx*2.6,cz+nz*2.6,18.6,.0,.0,18.61,.0,.0,TRIM,GOLD,2,3)
            for a,b,y in((.62,.62,18.4),(.62,.36,19.4),(.36,.1,20.0)):cone(m,cx+nx*3.0,cz+nz*3.0,y,a,a,{18.4:19.4,19.4:20.0,20.0:20.2}[y],b,b,TRIM,GOLD,1,8)
            if nz!=1:ogive(m,G(h),0,1.3,10.6,14.2,(nx,0,nz),glass=1);ogive(m,G(h),0,1.3,3.6,6.9,(nx,0,nz),glass=1)
        c8(22.9,2.55,25.,2.55,0,0,8,WALL,cx,cz);c8(24.8,2.85,25.15,2.85,LIME,0,8,TRIM,cx,cz)
        for i in range(8):a=2*pi*(i+0)/8+pi/8*0;x,z=cx+cos(a)*2.40,cz+sin(a)*2.40;c8(23.4,.42,24.5,.42,BLACK,1,6,TRIM,x,z)
        dome(m,cx,cz,25.15,2.6,3.6,16,7);c8(28.5,.62,30.,.62,LIME,0,8,TRIM,cx,cz);dome(m,cx,cz,30.,.75,1.1,8,3);bar(m,(cx,31,cz),(cx,33.4,cz),.13,.13,BLACK,0);bar(m,(cx-.6,32.5,cz),(cx+.6,32.5,cz),.12,.12,BLACK,1)
    return m
def ciudadela(n,f,v):
    """棱堡石城：四角尖棱堡，斜收的石墙，垛口架炮，尖角上挑着岗亭；正面城门吊桥，院里营房和望楼"""
    m=Module();T=lambda *a,**k:ab(m,*a,**k);K=[(-11,-17),(-13.5,-20.5),(-24,-24),(-20.5,-13.5),(-17,-11)]
    def turn(p,k):
        for _ in range(k):p=(-p[1],p[0])
        return p
    E=[]
    for k in range(4):E+=[turn(p,k) for p in reversed(K)]          # 从左前棱堡起，顺着一圈
    N=len(E);cl=lambda p,s=10.5:(max(-s,min(s,p[0])),max(-s,min(s,p[1])));at=lambda p,k,y:A(p[0]*k,y,p[1]*k)
    for i in range(N):
        a,b=E[i],E[(i+1)%N];d=(b[0]-a[0],b[1]-a[1]);L=hypot_(d);nn=(d[1]/L,0,-d[0]/L)
        if nn[0]*(a[0]+b[0])+nn[2]*(a[1]+b[1])<0:nn=(-nn[0],0,-nn[2])
        off=lambda p,o:(p[0]+nn[0]*o,p[1]+nn[2]*o)
        for k0,y0,k1,y1,ao in((1.12,-9.,1.055,.0,.75),(1.055,0.,1.0,6.4,(.8,.8,1,1))):
            j=max(1,round(L/7))
            for q in range(j):
                p,r=[(a[0]+d[0]*t,a[1]+d[1]*t) for t in(q/j,(q+1)/j)];m.quad(at(p,k0,y0),at(r,k0,y0),at(r,k1,y1),at(p,k1,y1),(nn[0],.13,nn[2]),WALL,0,0,None,ao)
        for y0,y1,o in((6.4,6.75,.22),):m.quad(at(off(a,o),1,y0),at(off(b,o),1,y0),at(off(b,o),1,y1),at(off(a,o),1,y1),nn,TRIM,COPE,0);m.quad(at(off(a,o),1,y1),at(off(b,o),1,y1),at(b,1,y1),at(a,1,y1),(0,1,0),TRIM,COPE,1);m.quad(at(off(a,o),1,y0),at(off(b,o),1,y0),at(b,1,y0),at(a,1,y0),(0,-1,0),TRIM,COPE,1,None,.5)
        k_=max(3,round(L/1.55)|1)                                   # 胸墙和垛口
        for q in range(k_):
            u0,u1=q/k_,(q+1)/k_;top=8.35 if q%2==0 else 7.45;p,r=[(a[0]+d[0]*t,a[1]+d[1]*t) for t in(u0,u1)];p2,r2=off(p,-1.1),off(r,-1.1)
            m.quad(at(p,1,6.7),at(r,1,6.7),at(r,1,top),at(p,1,top),nn,WALL,0,0);m.quad(at(p2,1,6.4),at(r2,1,6.4),at(r2,1,top),at(p2,1,top),tuple(-t for t in nn),WALL,0,0,None,.8);m.quad(at(p,1,top),at(r,1,top),at(r2,1,top+.12),at(p2,1,top+.12),(0,1,0),TRIM,COPE,0)
            if q%2==0:
                for w,w2,s in((p,p2,-1),(r,r2,1)):m.quad(at(w,1,7.4),at(w2,1,7.4),at(w2,1,top),at(w,1,top),(s*d[0]/L,0,s*d[1]/L),WALL,0,0,None,.8)
        c,e=cl(a),cl(b);m.quad(at(a,1,6.4),at(b,1,6.4),at(e,1,6.4),at(c,1,6.4),(0,1,0),TRIM,COPE,0,None,.85)
    for s in range(4):                                             # 内墙一圈拱洞营房
        p=lambda u,y,o=0.:A(*(lambda q:(q[0],y,q[1]))(turn((u,-10.5+o),s)));nn=turn((0,1),s);nn=(nn[0],0,nn[1]);m.quad(p(-10.5,.2),p(10.5,.2),p(10.5,6.4),p(-10.5,6.4),nn,WALL,0,0,None,.8)
        for u in(-7.5,-4.5,4.5,7.5):m.quad(p(u-.8,.3,.04),p(u+.8,.3,.04),p(u+.8,3.4,.04),p(u-.8,3.4,.04),nn,TRIM,OAK,1)
    m.quad(A(-10.5,.3,-10.5),A(10.5,.3,-10.5),A(10.5,.3,10.5),A(-10.5,.3,10.5),(0,1,0),TRIM,COPE,0,None,.8)
    # 院里：司令官的白楼，当中一座望楼，瓷砖小穹顶
    W=lambda x0,x1,y0,y1,z0,z1,c=LIME,s='fblrt':T(x0,x1,y0,y1,z0,z1,c,0,s)
    W(-7.5,7.5,.3,10.4,1.5,8.5,LIME,'fblr');T(-7.8,7.8,10.1,10.5,1.2,8.8,COPE,0,'fblrtd')
    for s,z in((-1,1.1),(1,8.9)):m.quad(A(-8,10.5,z),A(8,10.5,z),A(6.,12.9,5),A(-6.,12.9,5),(0,.86,s*.5),ROOF,0,0)
    for s in(-1,1):m.tri([A(s*8,10.5,1.1),A(s*8,10.5,8.9),A(s*6,12.9,5)],(s*.75,.66,0),ROOF,0,0)
    W(-2.4,2.4,10.4,17.6,2.6,7.4,LIME,'fblr');T(-2.8,2.8,17.4,17.9,2.2,7.8,COPE,0,'fblrtd');T(-2.6,2.6,14.,14.3,2.4,7.6,COPE,1,'fblrtd');dome(m,0,5.,17.9,2.3,2.7,16,6);bar(m,(0,20.4,5),(0,22.6,5),.12,.12,BLACK,0);bar(m,(-.5,21.8,5),(.5,21.8,5),.1,.1,BLACK,1)
    for nx,nz in((0,-1),(0,1),(1,0),(-1,0)):t=(-nz,nx);ogive(m,lambda u,y,d:(nx*(2.4+d)+t[0]*u,y,5+nz*(2.4+d)+t[1]*u),0,1.7,14.6,17.2,(nx,0,nz));ogive(m,lambda u,y,d:(nx*(2.4+d)+t[0]*u,y,5+nz*(2.4+d)+t[1]*u),0,1.0,11.4,13.4,(nx,0,nz),glass=1)
    for x in(-6,-4,4,6):ogive(m,lambda u,y,d:(u,y,1.5-d),x,1.1,6.9,9.3,(0,0,-1),glass=1)
    # 城门
    T(-4.6,4.6,-8,9.4,-18.6,-10.6,COPE,0,'fblrt',.95);T(-5.,5.,8.4,8.8,-18.95,-16.5,LIME,0,'fblrtd');m.tri([A(-4.9,9.4,-18.7),A(4.9,9.4,-18.7),A(0,12.,-18.7)],(0,0,-1),TRIM,COPE,0);m.tri([A(-4.9,9.4,-16.7),A(4.9,9.4,-16.7),A(0,12.,-16.7)],(0,0,1),TRIM,COPE,0)
    for s in(-1,1):m.quad(A(s*5.2,9.25,-18.95),A(s*5.2,9.25,-16.5),A(0,12.3,-16.5),A(0,12.3,-18.95),(s*.5,.85,0),TRIM,LIME,0);[T(x-.4,x+.4,.2,8.4,-18.95,-18.55,LIME,0,'flr') for x in(s*4.1,s*2.6)]
    ogive(m,lambda u,y,d:(u,y,-18.6-d),0,3.6,.3,5.4,(0,0,-1),BLACK);cone(m,0,-18.75,9.9,.0,.0,9.91,.0,.0,TRIM,GOLD,2,3);T(-.75,.75,6.1,7.9,-18.72,-18.62,GOLD,0,'f');T(-.55,.55,6.3,7.7,-18.76,-18.70,RED,1,'f')
    T(-1.9,1.9,.05,.25,-25.5,-18.6,OAK,0,'fblrtd');[T(-1.95,1.95,.25,.31,-25.3+k*.62,-25.0+k*.62,WOOD,1,'ft') for k in range(11)]
    for s in(-1,1):bar(m,(s*1.8,.3,-24.8),(s*1.9,7.4,-18.7),.09,.09,BLACK,0);T(s*1.4-.3,s*1.4+.3,-8,.05,-25.6,-24.6,STONE,0,'fblr')
    for i in range(4):                                             # 尖角岗亭、角上的炮
        x,z=turn((-24,-24),i);c=lambda y0,a,y1,b,col,rk=0:cone(m,x*.985,z*.985,y0,a,a,y1,b,b,TRIM,col,rk,8);c(5.2,.35,6.7,1.35,COPE);c(6.7,1.25,9.6,1.25,LIME);c(9.6,1.5,9.85,1.5,COPE);c(9.85,1.4,10.5,1.05,BRICK);c(10.5,1.05,11.2,.15,BRICK);c(11.2,.16,11.6,.16,GOLD,1)
        for k in range(4):a=k*pi/2+.4;T(x*.985+cos(a)*1.2-.14,x*.985+cos(a)*1.2+.14,7.9,8.8,z*.985+sin(a)*1.2-.14,z*.985+sin(a)*1.2+.14,BLACK,1)
        for p,d in(((-20.6,-21.6),(-.25,-1)),((-17.2,-20.8),(-.1,-1)),((-21.6,-20.6),(-1,-.25)),((-20.8,-17.2),(-1,-.1))):
            (px,pz),(dx,dz)=turn(p,i),turn(d,i);bar(m,(px-dx*1.0,7.3,pz-dz*1.0),(px+dx*1.5,7.75,pz+dz*1.5),.36,.36,BLACK,0);bar(m,(px-dx*1.2,6.75,pz-dz*1.2),(px+dx*.4,6.75,pz+dz*.4),.8,.5,OAK,0)
    return m
FORMS.update({'rancho':(rancho,4,(3,),(1,)),'casa':(casa,8,(3,4,5),(1,2)),'patio':(patio,4,(5,),(1,2)),'mirador':(mirador,4,(4,),(1,)),'pulperia':(pulperia,1,(5,),(1,)),'lonja':(lonja,1,(2,),(1,)),'tinglado':(tinglado,1,(4,),(1,)),'pbits':(bits,11,(2,),(1,)),'catedral':(catedral,1,(2,),(1,)),'ciudadela':(ciudadela,1,(2,),(1,))})
