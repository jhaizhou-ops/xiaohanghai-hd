"""自己家用得上的公用件：滩上的帐篷、婚礼的花拱门和花圃、长凳、小旗。六城都用，颜色由各城挑。"""
from kit import *
from kit import cone
M=lambda t:(0,t);Y=lambda t:(0,0,t)
def tent(n,f,v):
    """0 船长的大帐：两根立柱一道脊，帆布一直拉到地，门帘撩着；1 箱子、桶、折凳和一口吊锅"""
    m=Module()
    if v==0:
        for z in(-3.2,3.2):bar(m,(0,-.3,z),(0,3.5,z),.13,.13,OAK,0)
        bar(m,(0,3.42,-3.7),(0,3.42,3.7),.10,.10,OAK,0);N=6
        for i in range(N):
            z0,z1=-3.4+6.8*i/N,-3.4+6.8*(i+1)/N;sag=lambda z:.16*sin((z+3.4)/6.8*pi)
            for s in(-1,1):
                c=RED if i in(0,N-1) else CANVAS
                a,b,c0,d=(0,3.44-sag(z0),z0),(0,3.44-sag(z1),z1),(s*1.75,1.35-sag(z1)*.6,z1),(s*1.75,1.35-sag(z0)*.6,z0);e,g=(s*2.5,.05,z1),(s*2.5,.05,z0);q=lambda p:P(M(p[0]),Y(p[1]),M(p[2]))
                m.quad(q(a),q(b),q(c0),q(d),(s*.7,.7,0),TRIM,c,0,None,1.);m.quad(q(d),q(c0),q(e),q(g),(s*.9,.4,0),TRIM,c,0,None,.88);m.quad(q(b),q(a),q(d),q(c0),(-s*.7,-.7,0),TRIM,CANVAS,1,None,.5)
        for s in(-1,1):
            m.tri([P(M(0),Y(3.4),M(3.38)),P(M(s*2.4),Y(.05),M(3.38)),P(M(0),Y(.05),M(3.38))],(0,0,1),TRIM,CANVAS,0,None,.8);m.quad(P(M(s*.95),Y(.05),M(-3.5)),P(M(s*2.4),Y(.05),M(-3.38)),P(M(s*.9),Y(2.2),M(-3.38)),P(M(s*.55),Y(2.7),M(-3.45)),(0,0,-1),TRIM,CANVAS,0,None,.92)
            for z in(-3.,0,3.):bar(m,(s*2.45,.15,z),(s*3.5,-.1,z*1.12),.035,.035,STRAW,1)
        m.quad(P(M(-1.),Y(.06),M(-3.1)),P(M(1.),Y(.06),M(-3.1)),P(M(.3),Y(3.1),M(-3.1)),P(M(-.3),Y(3.1),M(-3.1)),(0,0,-1),TRIM,BLACK,1,None,.7)
    else:
        for x,z,s,c in((-1.3,.2,.8,OAK),(-.4,.5,.66,WOOD),(-1.1,.3,.5,BROWN)):y=.0 if c!=BROWN else .8;m.box(M(x-s/2),M(x+s/2),Y(y),Y(y+s*.85),M(z-s/2),M(z+s/2),TRIM,c,0,'fblrt')
        cone(m,.6,.6,0,.30,.30,.45,.38,.38,TRIM,OAK,0,8);cone(m,.6,.6,.45,.38,.38,.92,.30,.30,TRIM,OAK,0,8)
        for a in(0,2.1,4.2):bar(m,(1.9+cos(a)*.8,0,-.6+sin(a)*.8),(1.9,1.9,-.6),.06,.06,OAK,1)
        cone(m,1.9,-.6,.55,.12,.12,.75,.28,.28,TRIM,BLACK,1,8);cone(m,1.9,-.6,.75,.28,.28,.95,.26,.26,TRIM,BLACK,1,8);bar(m,(1.9,.95,-.6),(1.9,1.85,-.6),.02,.02,BLACK,2)
    return m
BLOOM=((RED,WHITE,GOLD),(WHITE,RED,WHITE),(GOLD,RED,BLUE))
def puff(m,r,x,y,z,s,cols,rk=1,leaf=.45):
    """一团花叶：几片斜着交叉的小面"""
    for k in range(5):
        a=r.uniform(0,pi);b=r.uniform(-.5,.5);q=s*r.uniform(.7,1.2);c=GREEN if r.random()<leaf else r.choice(cols);dx,dy,dz=r.uniform(-s,s)*.6,r.uniform(-s,s)*.5,r.uniform(-s,s)*.6;u=(cos(a)*q/2,sin(a)*q/2);h=q*.55
        m.quad(P(M(x+dx-u[0]),Y(y+dy-h),M(z+dz-u[1]+b*h)),P(M(x+dx+u[0]),Y(y+dy-h),M(z+dz+u[1]+b*h)),P(M(x+dx+u[0]),Y(y+dy+h),M(z+dz+u[1]-b*h)),P(M(x+dx-u[0]),Y(y+dy+h),M(z+dz-u[1]-b*h)),(-sin(a)*.6,.7,cos(a)*.6),TRIM,c,rk,None,r.uniform(.75,1.))
def flowers(n,f,v):
    """0–2 花拱门（三种颜色） 3–5 一垄花圃 6 花盆 7 长凳 8 一串小旗，两根杆子拉着 10 矮篱笆带花"""
    m=Module();r=Random(v*7+3)
    if v<3:
        cols=BLOOM[v];N=14
        for z in(-.45,.45):
            p=[(1.7*cos(pi*i/N),(1.55+1.75*sin(pi*i/N)) ,z) for i in range(N+1)];p=[(1.7,-.2,z)]+p+[(-1.7,-.2,z)]
            for a,b in zip(p,p[1:]):bar(m,a,b,.09,.09,WOOD,0)
        for i in range(N+1):
            a=pi*i/N;x,y=1.7*cos(a),1.55+1.75*sin(a);bar(m,(x,y,-.45),(x,y,.45),.05,.05,WOOD,1);puff(m,r,x,y+.05,0,.62,cols,0,.4)
        for s in(-1,1):
            for y in(.2,.65,1.1):puff(m,r,s*1.7,y,0,.52,cols,0,.5)
    elif v<6:
        cols=BLOOM[v-3];m.box(M(-2.4),M(2.4),Y(-.2),Y(.16),M(-.6),M(.6),TRIM,BROWN,0,'fblrt')
        for z in(-.62,.62):m.box(M(-2.5),M(2.5),Y(-.2),Y(.24),M(z-.06),M(z+.06),TRIM,STONE,1,'fbt')
        for i in range(12):puff(m,r,-2.2+i*.4,.42+.08*sin(i*2.),r.uniform(-.28,.28),.36,cols,0 if i%2 else 1,.45)
    elif v==6:
        cone(m,0,0,0,.26,.26,.5,.38,.38,TRIM,BRICK,0,8);cone(m,0,0,.5,.42,.42,.56,.42,.42,TRIM,BRICK,1,8,cap=True);puff(m,r,0,.9,0,.55,BLOOM[0],0,.5);puff(m,r,0,1.15,0,.4,BLOOM[1],0,.4)
    elif v==7:
        m.box(M(-1.3),M(1.3),Y(.40),Y(.49),M(-.22),M(.22),TRIM,OAK,0,'fblrtd');[m.box(M(x-.06),M(x+.06),Y(-.1),Y(.40),M(-.18),M(.18),TRIM,WOOD,1,'fblr') for x in(-1.05,1.05)]
    elif v==8:
        for x in(-4.,4.):bar(m,(x,-.3,0),(x,4.1,0),.10,.10,OAK,0)
        y=lambda x:4.-.9*(1-(x/4.)**2)
        for i in range(16):
            a,b=-4.+i*.5,-3.5+i*.5;bar(m,(a,y(a),0),(b,y(b),0),.025,.025,STRAW,1);c=(RED,WHITE,GOLD,BLUE)[i%4];h=(a+b)/2
            for s in(-1,1):m.tri([P(M(a+.04),Y(y(a)-.02),M(0)),P(M(b-.04),Y(y(b)-.02),M(0)),P(M(h),Y(y(h)-.62),M(.06*(i%3-1)))],(0,.1,s),TRIM,c,0)
    elif v==10:
        for i in range(9):x=-2.+i*.5;m.box(M(x-.05),M(x+.05),Y(-.2),Y(.95+.1*(i%2)),M(-.03),M(.03),TRIM,WHITE,0,'fblrt')
        for y in(.3,.72):m.box(M(-2.1),M(2.1),Y(y),Y(y+.08),M(-.05),M(.05),TRIM,WHITE,0,'fbtd')
        for i in range(5):puff(m,r,-1.8+i*.9,.35,-.25,.3,BLOOM[1],1,.55)
    return m
FORMS.update({'tent':(tent,2,(2,),(1,)),'flowers':(flowers,11,(2,),(1,))})
def lookout(n,f,v,art=False,flat=False):
    """宅子旁的望海塔，三层收分，顶层一圈回廊。v0 新英格兰：护墙板、白栏杆、铜顶小亭；v1 挪威：原木墙，角上翘着龙头，陡木瓦顶。按 6.4 宽、10.6 高写"""
    m=Module();W_=WHITE if v==0 else WOOD;S=(1.,.88,.74);base(m,.5,.12,STONE);Y3=lambda k:(k/3,0,0)
    for k in range(3):
        s=S[k];y0,y1=Y3(k),Y3(k+1)
        for a,q,c,d,nn in((-s,-s,s,-s,(0,0,-1)),(s,-s,s,s,(1,0,0)),(s,s,-s,s,(0,0,1)),(-s,s,-s,-s,(-1,0,0))):
            if art:from manse import PAINT,skin;m.quad(P(a,y0,q),P(c,y0,d),P(c,y1,d),P(a,y1,q),nn,FACADE,PAINT,0,skin('tower'))
            else:m.quad(P(a,y0,q),P(c,y0,d),P(c,y1,d),P(a,y1,q),nn,WALL,0,0,None,(.85,.85,1,1))
            o=lambda t,e,yy,g:P((a+(c-a)*t,(c-a)/(2*s)*e+nn[0]*g),yy,(q+(d-q)*t,(d-q)/(2*s)*e+nn[2]*g));R=lambda t0,e0,t1,e1,ya,yb,g,aux,rk=1:m.quad(o(t0,e0,ya,g),o(t1,e1,ya,g),o(t1,e1,yb,g),o(t0,e0,yb,g),nn,TRIM,aux,rk)
            h=lambda y,e:(y[0],y[1],y[2]+e)
            for t,e0,e1 in() if art else ((0,-.02,.26),(1,-.26,.02)):R(t,e0,t,e1,y0,y1,.06,W_)
            R(0,0,1,0,h(y1,-.24),y1,.10,W_)
            for t in() if art else ((.5,) if k==2 else (.30,.70)):                              # 窗
                R(t,-.62,t,.62,h(y0,.85),h(y0,2.65),.05,W_);m.quad(o(t,-.46,h(y0,1.),.08),o(t,.46,h(y0,1.),.08),o(t,.46,h(y0,2.5),.08),o(t,-.46,h(y0,2.5),.08),nn,FACADE,3,1,[(.05,.95),(.20,.95),(.20,.1),(.05,.1)]);R(t,-.04,t,.04,h(y0,1.),h(y0,2.5),.11,W_,2);R(t,-.46,t,.46,h(y0,1.72),h(y0,1.80),.11,W_,2)
            if v==1 and not art:
                for j in range(8):y=lambda t:(y0[0]+(y1[0]-y0[0])*t,0,0);R(0,-.18,1,.18,h(y(j/8),0),h(y(j/8),.10),.07,BROWN,1)
            if k==2:                                                             # 回廊
                g=1.05;m.quad(o(0,-g,h(y0,.02),g),o(1,g,h(y0,.02),g),o(1,0,h(y0,.02),0),o(0,0,h(y0,.02),0),(0,1,0),TRIM,OAK,0);m.quad(o(0,-g,h(y0,-.22),g),o(1,g,h(y0,-.22),g),o(1,g,h(y0,.02),g),o(0,-g,h(y0,.02),g),nn,TRIM,W_,0);m.quad(o(0,-g,h(y0,-.22),g),o(1,g,h(y0,-.22),g),o(1,0,h(y0,-.7),0),o(0,0,h(y0,-.7),0),(0,-1,0),TRIM,OAK,1,None,.5)
                for e in(.4,.92):m.quad(o(0,-g,h(y0,e),g),o(1,g,h(y0,e),g),o(1,g,h(y0,e+.09),g),o(0,-g,h(y0,e+.09),g),nn,TRIM,W_,0)
                for i in range(19):t=i/18;e=-g+2*g*t;m.quad(o(t,e-.04,h(y0,.02),g),o(t,e+.04,h(y0,.02),g),o(t,e+.04,h(y0,.95),g),o(t,e-.04,h(y0,.95),g),nn,TRIM,W_,1)
    if not art:slab(m,'f',(0,-.7),(0,.7),(0,0,.3),(0,0,2.5),0,.08,TRIM,RED if v else BLUE,0);slab(m,'f',(0,-.9),(0,.9),(0,0,2.5),(0,0,2.75),0,.2,TRIM,W_,1)
    s=S[2];o_=.55
    for a,q,c,d,nn in((-s,-s,s,-s,(0,.75,-.65)),(s,-s,s,s,(.65,.75,0)),(s,s,-s,s,(0,.75,.65)),(-s,s,-s,-s,(-.65,.75,0))):
        E=lambda x,z,t,h=0.:P((x*(1-t),(1 if x>0 else -1)*o_*(1-t)),(1,t,-.12*(1-t)+h),(z*(1-t),(1 if z>0 else -1)*o_*(1-t)));T_=.62 if v==0 else 1.
        if art:
            for k in range(3):t0,t1=T_*k/3,T_*(k+1)/3;m.quad(E(a,q,t0,.05*(k>0)),E(c,d,t0,.05*(k>0)),E(c,d,t1),E(a,q,t1),nn,FACADE,PAINT,0,skin('gate',v0=k*.3,v1=k*.3+.3,u1=1-.25*k))
        else:m.quad(E(a,q,0),E(c,d,0),E(c,d,T_),E(a,q,T_),nn,ROOF,0,0)
        for k in range(0 if art else 8):t0,t1=T_*k/8,T_*(k+1)/8;m.quad(E(a,q,t0,.07),E(c,d,t0,.07),E(c,d,t1,.01),E(a,q,t1,.01),nn,ROOF,0,1);m.quad(E(a,q,t0),E(c,d,t0),E(c,d,t0,.07),E(a,q,t0,.07),(nn[0],0,nn[2]),TRIM,BLACK,1,None,.6)
        m.quad(E(a,q,0,-.2),E(c,d,0,-.2),E(c,d,0),E(a,q,0),(nn[0],0,nn[2]),TRIM,W_,0)
    if v==0:                                                                     # 顶上小亭
        for x in(-.62,.62):
            for z in(-.62,.62):m.box(M(x-.09),M(x+.09),(1,.60,0),(1,.60,1.35),M(z-.09),M(z+.09),TRIM,WHITE,0,'fblr')
        m.box(M(-.85),M(.85),(1,.60,1.3),(1,.60,1.45),M(-.85),M(.85),TRIM,WHITE,0,'fblrt');ring(m,8,.85,(1,.60,1.45),.60,(1,.60,2.0),TRIM,COPPER,0);ring(m,8,.60,(1,.60,2.0),.05,(1,.60,2.7),TRIM,COPPER,0);bar(m,(0,10.6+1.6+2.6,0),(0,10.6+1.6+3.7,0),.05,.05,GOLD,1);bar(m,(-.45,10.6+1.6+3.3,0),(.45,10.6+1.6+3.3,0),.05,.14,GOLD,1)
    else:
        from north_houses import dragon
        for x in(-1,1):
            for z in(-1,1):dragon(m,(x*2.75,10.55,z*2.75),(x*.7,0,z*.7),.85)
        bar(m,(0,13.6,0),(0,15.4,0),.09,.09,WOOD,0);bar(m,(-.4,15.,0),(.5,15.,0),.05,.18,GOLD,1)
    return m
from buildkit import ring
FORMS.update({'lookout':(lookout,2,(2,),(1,))})
def hall(n,f,v):
    """挪威大木宅：黑红原木叠墙，石基，二层挑出一圈雕花廊，陡木瓦顶，当中一座翘山墙，屋脊四头翘着龙头。按 14.4 宽、9.2 深写"""
    from north_houses import logs,dragon,gabled
    m=Module();box4(m,ao=(.6,.6,.85,.85));base(m,.9);logs(m,16,base=(0,0,.9));R=Roof(m,'x',.95,.8,.9,.22,WOOD)
    R.courses(12)
    X=lambda t:(t,0);g=1.7;F_=(.5,0,.35)
    m.box((-1,-.2),(1,.2),F_,(.5,0,.6),(-1,-g),(-1,0),TRIM,OAK,0,'flrtd')
    m.box((-1,-.2),(1,.2),(1,0,-.45),(1,0,-.15),(-1,-g),(-1,-g+.24),TRIM,RED,0,'fbd')
    for i in range(9):
        t=-1+i/4;m.box((t,-.13),(t,.13),(0,0,-.6),(1,0,-.2),(-1,-g),(-1,-g+.26),TRIM,BROWN,0,'fblr')
        for y in((.25,0,.2),(.78,0,0)):m.box((t,-.2),(t,.2),y,(y[0],0,y[2]+.16),(-1,-g-.07),(-1,-g+.33),TRIM,GOLD,2,'fblrt')
    for e in(.75,1.55):m.box((-1,-.1),(1,.1),(.5,0,e),(.5,0,e+.14),(-1,-g+.02),(-1,-g+.16),TRIM,RED,1,'fbt')
    for i in range(48):t=-1+(i+.5)/24;m.box((t,-.055),(t,.055),(.5,0,.6),(.5,0,1.6),(-1,-g+.05),(-1,-g+.12),TRIM,WHITE if i%2 else OAK,2,'fb')
    for i in range(8):                                                           # 廊柱之间的弧形雕花牙子
        a,b=-1+i/4,-1+(i+1)/4
        for k in range(5):
            q=lambda u:(a+(b-a)*u,(1,0,-.45-.75*(2*u-1)**2));(x0,y0),(x1,y1)=q(k/5),q((k+1)/5);m.quad(P(x0,y0,(-1,-g+.06)),P(x1,y1,(-1,-g+.06)),P(x1,(1,0,-.4),(-1,-g+.06)),P(x0,(1,0,-.4),(-1,-g+.06)),(0,0,-1),TRIM,GOLD if k in(0,4) else RED,1)
    for i in(0,1,3,4):window(m,'f',-1+2*(i+.5)/5,0,1.0,(0,0,1.5),1.25,1,WHITE,(RED,GREEN)[i%2],d=.09,bay=i%4)
    for i in range(5):window(m,'f',-1+2*(i+.5)/5,0,.95,(.5,0,1.05),1.25,1,WHITE,d=.09,bay=(i+1)%4)
    door(m,'f',0,0,1.5,(0,0,.9),2.1,RED,GOLD,d=.1)
    for sd in'lr':
        for t in(-.45,.45):window(m,sd,t,0,.85,(0,0,1.6),1.1,1,WHITE,d=.09,bay=2);window(m,sd,t,0,.8,(.5,0,1.1),1.1,1,WHITE,d=.09,bay=1)
        window(m,sd,0,0,.7,(1,.25,0),.9,1,WHITE,d=.1,bay=3)
    for k in range(4):m.box((0,-1.5),(0,1.5),(0,0,-1.2),(0,0,.85-.22*k),(-1,-g-.4-.38*k),(-1,0),TRIM,STONE,1,'flrt')
    H,Ry,D=5.9,5.4,4.6                                                          # 当中的翘山墙和屋脊龙头，照写定的尺寸
    gabled(m,2.5,-D-g-.15,-.4,H+.35,H+4.0,9,1);dragon(m,(0,H+3.9,-D-g-.1),(0,0,-1),.95)
    for y in(H+1.1,):m.box(M(-.55),M(.55),(0,0,y),(0,0,y+1.1),M(-D-g+.12),M(-D-g+.2),TRIM,WHITE,0,'f');m.box(M(-.42),M(.42),(0,0,y+.12),(0,0,y+.98),M(-D-g+.08),M(-D-g+.12),TRIM,BLUE,0,'f')
    for x in(-1,1):dragon(m,(x*7.7,H+Ry-.1,0),(x,0,0),1.15);[dragon(m,(x*7.7,H-.2,z*5.2),(x*.8,0,z*.5),.7) for z in(-1,1)]
    m.chimney(.45,.12,1.1,1.1,1.0,STONE,0,False,.8);return m
FORMS.update({'hall':(hall,1,(1,),(1,))})
