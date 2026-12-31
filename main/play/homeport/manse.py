"""船长自己的家：骨架。墙面、雕花、花木都是一处一张的手绘图集（界面/大本营/立面.py、图集.py → 地名_skin.pack），这里管立体的部分：台基、檐、脊、柱、台阶、门楼、院墙。
PAINT 是贴图集的面（aux 200），BLOOM 是抠好的花木（aux 201：不投影、不进倒影）。用的地方 own(...,style=1)，见 home.metal.inc 的 painted。"""
from kit import *
from buildkit import ring
from skinmap import at as skin
import hainan_houses as hai
from hainan_houses import M,H_,slope,wing,crown,flared,red,ribs
PAINT,BLOOM=200,201
def face(m,x0,x1,y0,y1,z,k,n=(0,0,-1),ao=1.,**u):m.quad(P(x0,y0,z),P(x1,y0,z),P(x1,y1,z),P(x0,y1,z),n,FACADE,PAINT,0,skin(k,**u),ao)
def flank(m,x,z0,z1,y0,y1,k,ao=1.,**u):                      # 侧面：从外头看，左右是对的
    a,b=(z0,z1) if x[0]*1e3+x[1]>0 else (z1,z0);m.quad(P(x,y0,a),P(x,y0,b),P(x,y1,b),P(x,y1,a),(1 if x[0]*1e3+x[1]>0 else -1,0,0),FACADE,PAINT,0,skin(k,**u),ao)
def back(m,y,vg):                                                # 后墙：拿侧面那张并排贴两遍，从坡上回望才不是一片白
    for a,b in((1,0),(0,-1)):m.quad(P(a,y,1),P(b,y,1),P(b,(1,0,0),1),P(a,(1,0,0),1),(0,0,1),FACADE,PAINT,0,skin('side',v1=vg))
def col(m,x,z,y0,y1,r,c=RED,foot=.34,n=8):                     # 圆柱，石础
    ring(m,n,r,y0,r*.94,y1,TRIM,c,0,at=(x[0],z[0])) if x[1]==z[1]==0 else None
    if x[1] or z[1]:m.box((x[0],x[1]-r),(x[0],x[1]+r),y0,y1,(z[0],z[1]-r),(z[0],z[1]+r),TRIM,c,0,'fblr')
    m.box((x[0],x[1]-r*1.5),(x[0],x[1]+r*1.5),y0,(y0[0],y0[1],y0[2]+foot),(z[0],z[1]-r*1.5),(z[0],z[1]+r*1.5),TRIM,COPE,1,'fblrt')
def steps(m,w,n,h,front,tread=.34,mat=COPE,rise=None):
    for k in range(n):m.box(M(-w/2-.1*(n-1-k)*0),M(w/2),H_(-3.),H_(h-rise*k if rise else h*(1-k/n)),(front[0],front[1]-tread*(k+1)),(front[0],front[1]+.1),TRIM,mat,0,'flrt')
def sprite(m,k,w,h,x=0.,z=0.,turn=0.,lean=0.,ao=1.,**u):       # 花木：一片，两面都看得见
    c,s=cos(turn)*w/2,sin(turn)*w/2;p=lambda q,y:P((0,x+q*c),(0,0,y),(0,z+q*s+(lean if y>0 else 0)));m.quad(p(-1,-.05),p(1,-.05),p(1,h),p(-1,h),(.25*sin(turn),.62,-.75),FACADE,BLOOM,0,skin(k,**u),(ao*.62,ao*.62,ao,ao))
# ---------- 海南 ----------
def zhai(n,f,v):
    """两层五开间，镬耳山墙，灰塑正脊。15×9.6，墙高 6.9，屋面高 4.7"""
    m=Module();H,R=6.9,4.7;E=lambda a:(a,0)
    m.box((-1,-.45),(1,.45),H_(-4),H_(.04),(-1,-1.15),(1,.4),TRIM,STONE,0,'fblrt');steps(m,4.6,6,.04,(-1,-1.15),.36,rise=.22)
    face(m,-1,1,H_(.2),(1,0,0),-1,'front')
    for x in(-1,1):flank(m,E(x),-1,1,H_(.2),(1,0,0),'side',v1=H/(H+R))
    back(m,H_(0),H/(H+R))
    zs=sorted(set([-1+2*i/18 for i in range(19)]+[-.561,-.559,.559,.561]))
    for x in(-1,1):                                             # 镬耳：墙身接着画，顶上压一道黑瓦
        X=(x,x*.10);X0=(x,-x*.24)
        for a,b in zip(zs,zs[1:]):
            A,B=crown(a,1),crown(b,1);pa,pb=(1,A[0],A[1]),(1,B[0],B[1]);U=lambda z,c:((1+(z if x>0 else -z))/2,min(1,(H+c[0]*R+c[1]*.4)/(H+R)));q0,q1=U(a,(0,0)),U(b,(0,0));q2,q3=U(b,B),U(a,A);s=lambda q:skin('side',u0=q[0],v0=q[1])[0]
            m.quad(P(X,(1,0,0),a),P(X,(1,0,0),b),P(X,pb,b),P(X,pa,a),(x,0,0),FACADE,PAINT,0,[s(q0),s(q1),s(q2),s(q3)]);m.quad(P(X0,(1,0,0),a),P(X0,(1,0,0),b),P(X0,pb,b),P(X0,pa,a),(-x,0,0),WALL,0,1,None,.8)
            up=lambda p,h:(p[0],p[1],p[2]+h);w0,w1=(x,x*.34),(x,-x*.40);nn=(0,1,0)
            m.quad(P(w1,up(pa,.05),a),P(w1,up(pb,.05),b),P(w0,up(pb,.05),b),P(w0,up(pa,.05),a),nn,TRIM,BLACK,0);m.quad(P(w0,up(pa,-.12),a),P(w0,up(pb,-.12),b),P(w0,up(pb,.06),b),P(w0,up(pa,.06),a),(x,.2,0),TRIM,GREY,0);m.quad(P(w1,up(pa,-.12),a),P(w1,up(pb,-.12),b),P(w1,up(pb,.06),b),P(w1,up(pa,.06),a),(-x,.2,0),TRIM,GREY,0)
    slope(m,(-1,.12),(1,-.12),n,1.05,.45)
    for z in(-1,1):m.quad(P((-1,1.4),(1,1,-.1),M(z*.24)),P((1,-1.4),(1,1,-.1),M(z*.24)),P((1,-1.4),(1,1,1.15),M(z*.16)),P((-1,1.4),(1,1,1.15),M(z*.16)),(0,.15,z),FACADE,PAINT,0,skin('ridge') if z<0 else skin('ridge',u0=1.,u1=0.))      # 灰塑正脊
    m.box((-1,1.3),(1,-1.3),(1,1,1.13),(1,1,1.30),M(-.28),M(.28),TRIM,BLACK,0,'fblrt')
    for x in(-1,1):m.box(*sorted(((x,-x*1.4),(x,-x*.2)),key=lambda t:t[0]*9+t[1]),(1,1,-.1),(1,1,.42),M(-.2),M(.2),TRIM,LIME,0,'fbt')
    for i in range(6):                                           # 檐柱，撑拱
        x=-1+2*i/5;q=.16*(i==0)-.16*(i==5);X=(x,q);m.box((x,q-.13),(x,q+.13),H_(.22),(1,0,-.1),(-1,-.95),(-1,-.69),TRIM,RED,0,'fblr');m.box((x,q-.21),(x,q+.21),H_(.2),H_(.62),(-1,-1.03),(-1,-.61),TRIM,COPE,1,'fblrt')
        m.box((x,q-.09),(x,q+.09),(1,0,-.62),(1,0,-.36),(-1,-.80),(-1,0),TRIM,GOLD,1,'flrtd')
    m.box((-1,.05),(1,-.05),(1,0,-.36),(1,0,-.08),(-1,-.92),(-1,-.74),TRIM,RED,0,'fbd');m.box((-1,.05),(1,-.05),(1,0,-.42),(1,0,-.36),(-1,-.96),(-1,-.72),TRIM,GOLD,1,'fbd')
    for x in(-4.5,-1.5,1.5,4.5):red(m,M(x),(1,0,-1.05),(-1,-.84),1.35)
    return m
def menlou(n,f,v):
    """门楼：砖垛、石门框、朱漆大门，黑瓦翘脊。4.8 宽"""
    m=Module();w,d,h=2.2,.7,3.2;face(m,M(-w),M(w),H_(-.05),H_(h),M(-d),'gate')
    for x in(-1,1):m.box(*sorted((M(x*w),M(x*(w-.02))),key=lambda t:t[1]),H_(-1.),H_(h),M(-d),M(d),WALL,0,0,'lr')
    m.quad(P(M(w),H_(-1),M(d)),P(M(-w),H_(-1),M(d)),P(M(-w),H_(h),M(d)),P(M(w),H_(h),M(d)),(0,0,1),WALL,0,0)
    for i in range(3):m.box(M(-1.9),M(1.9),H_(-1.),H_(.0-.14*i),M(-d-.36*(i+1)),M(-d+.05),TRIM,COPE,0,'flrt')
    for z in(-1,1):
        m.quad(P(M(-3.1),H_(h),M(z*1.6)),P(M(3.1),H_(h),M(z*1.6)),P(M(2.75),H_(h+1.05),M(0)),P(M(-2.75),H_(h+1.05),M(0)),(0,.8,z*.6),ROOF,0,0);m.quad(P(M(-3.1),H_(h-.2),M(z*1.6)),P(M(3.1),H_(h-.2),M(z*1.6)),P(M(3.1),H_(h),M(z*1.6)),P(M(-3.1),H_(h),M(z*1.6)),(0,0,z),TRIM,GOLD,0);m.quad(P(M(-3.1),H_(h-.2),M(z*1.6)),P(M(3.1),H_(h-.2),M(z*1.6)),P(M(2.4),H_(h),M(z*.6)),P(M(-2.4),H_(h),M(z*.6)),(0,-1,0),TRIM,RED,0,None,.5);ribs(m,z,M(-3.05),M(3.05),15,H_(h),H_(h+1.05),M(z*1.6),M(0),None,0)
        m.quad(P(M(-1.7),H_(h+.98),M(z*.16)),P(M(1.7),H_(h+.98),M(z*.16)),P(M(1.7),H_(h+1.5),M(z*.12)),P(M(-1.7),H_(h+1.5),M(z*.12)),(0,.1,z),FACADE,PAINT,0,skin('ridge',v0=.05,v1=.95))
    for x in(-1,1):m.tri([P(M(x*2.4),H_(h),M(-1.1)),P(M(x*2.4),H_(h),M(1.1)),P(M(x*2.4),H_(h+.98),M(0))],(x,0,0),WALL,0,0)
    wing(m,M(-2.8),M(2.8),H_(h+1.0),.16,.10,.34,LIME,BLACK,0,10,.2);m.box(M(-1.95),M(1.95),H_(h+1.49),H_(h+1.58),M(-.18),M(.18),TRIM,BLACK,0,'fblrt')
    for x in(-1.95,1.95):red(m,M(x),H_(2.6),M(-1.25),1.3)
    return m
def qiang(n,f,v):
    """院墙一段：画的那面朝外、朝里各一，黑瓦压顶"""
    m=Module();h=2.35
    for z in(-1,1):
        a,b=((-1,1) if z<0 else (1,-1));face(m,a,b,H_(-.1),H_(h),M(z*.24),'wall',(0,0,z))
        m.quad(P(a,H_(-1.6),M(z*.28)),P(b,H_(-1.6),M(z*.28)),P(b,H_(.05),M(z*.28)),P(a,H_(.05),M(z*.28)),(0,0,z),TRIM,STONE,0);m.quad(P(-1,H_(h-.02),M(z*.66)),P(1,H_(h-.02),M(z*.66)),P(1,H_(h+.46),M(0)),P(-1,H_(h+.46),M(0)),(0,.8,z*.6),ROOF,0,0);m.quad(P(-1,H_(h-.14),M(z*.66)),P(1,H_(h-.14),M(z*.66)),P(1,H_(h),M(z*.66)),P(-1,H_(h),M(z*.66)),(0,0,z),TRIM,BLACK,0)
        for i in range(n*3):x=-1+(i+.5)*2/(n*3);m.quad(P((x,-.07),H_(h),M(z*.66)),P((x,.07),H_(h),M(z*.66)),P((x,.06),H_(h+.53),M(0)),P((x,-.06),H_(h+.53),M(0)),(0,.8,z*.6),ROOF,1,1)
    m.box(-1,1,H_(h+.44),H_(h+.64),M(-.13),M(.13),TRIM,BLACK,0,'fblrt');return m
def lou(n,f,v):
    """望海楼：三层，层层朱柱回廊、绿瓦翘角，四面都是画的隔扇"""
    m=Module();b=1.0;m.box((-1,-.9),(1,.9),H_(-3),H_(b),(-1,-.9),(1,.9),TRIM,STONE,0,'fblrt');steps(m,3.,4,b,(-1,-.9),.34);Y=lambda t,e=0.:(t,0,b*(1-t)+e);S=(.86,.70,.54,.30)
    for k in range(3):
        s=S[k];y0,y1=Y(k/3),Y((k+1)/3);wt=(y1[0],0,y1[2]-.55);q=s*.80
        for a,c,d,e,nn in((-q,-q,q,-q,(0,0,-1)),(q,-q,q,q,(1,0,0)),(q,q,-q,q,(0,0,1)),(-q,q,-q,-q,(-1,0,0))):m.quad(P(a,y0,c),P(d,y0,e),P(d,y1,e),P(a,y1,c),nn,FACADE,PAINT,0,skin('tower'))
        hai.pavilion(m,s,y0,(y1[0],0,y1[2]-.95),RED,3,True)
        if k<2:flared(m,(s,S[k+1]),(y1[0],0,y1[2]-.90),(y1[0],0,y1[2]+.15),1.5,.75,0,8,GREEN)
        for x in(-s,s):red(m,(x,0),(y1[0],0,y1[2]-1.5),(-s,-.7),1.2)
    s=S[2];flared(m,(s,.34),(1,0,-.9),(1,.36,0),1.6,.9,0,8,GREEN);gx=(.48,.3)
    for z in(-1,1):m.quad(P((-gx[0],-gx[1]),(1,.34,0),(z*.34,z*.2)),P(gx,(1,.34,0),(z*.34,z*.2)),P(gx,(1,1,0),0),P((-gx[0],-gx[1]),(1,1,0),0),(0,.7,z*.7),ROOF,0,0);ribs(m,z,(-gx[0],-gx[1]),gx,12,(1,.34,0),(1,1,0),(z*.34,z*.2),0,None,0,1);m.tri([P((z*gx[0],z*.1),(1,.32,0),-.34),P((z*gx[0],z*.1),(1,.32,0),.34),P((z*gx[0],z*.1),(1,.96,0),0)],(z,0,0),TRIM,RED,0);m.quad(P((-.36,0),(1,1,0),M(z*.13)),P((.36,0),(1,1,0),M(z*.13)),P((.36,0),(1,1,.7),M(z*.1)),P((-.36,0),(1,1,.7),M(z*.1)),(0,.1,z),FACADE,PAINT,0,skin('ridge'))
    wing(m,(-gx[0],-gx[1]),gx,(1,1,0),.30,.10,.8,LIME,GREEN,0,8,.24);return m
def bloom(n,f,v):
    """花木：0 花拱门 1、2 花圃 3 花缸 4 果树盆 5 铺地（两米见方）"""
    m=Module()
    if v==0:
        for z,s,q in((.34,.985,.80),(.0,1.,1.),(-.30,1.015,.92)):sprite(m,'arch',4.5*s,4.5*s,0,z,0,.0,q)
    elif v in(1,2):
        for z,s,x,t,a in((.55,1.,.1,.10,.78),(.0,.9,-.15,-.08,.9),(-.5,.78,.12,.06,1.)):sprite(m,'bed',3.4*s,1.42*s,x,z,t,.12,a,**({'u0':1.,'u1':0.} if v==2 else {}))
    elif v in(3,4):
        u=dict(u0=.5,u1=1.) if v==3 else dict(u0=0.,u1=.5)
        for t in(0,pi/3,-pi/3):sprite(m,'pot',.95,1.7,0,0,t,0.,1.,**u)
    else:m.quad(P(-1,H_(.0),M(-1)),P(1,H_(.0),M(-1)),P(1,H_(.0),M(1)),P(-1,H_(.0),M(1)),(0,1,0),FACADE,PAINT,0,skin('floor'))
    return m
FORMS.update({'zhai':(zhai,1,(5,),(2,)),'menlou2':(menlou,1,(2,),(1,)),'qiang':(qiang,1,(4,),(1,)),'lou':(lou,1,(2,),(1,)),'bloom':(bloom,6,(2,),(1,))})
