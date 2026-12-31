"""大本营：各地都用得上的构件，和装成一包的办法。写法同 buildkit.py（同一种点），但自成一包，不进港城那份 kit.pack。
三段：0 大形，1 檐脊柱，2 近看才画的细活。各地自己的房子在 <地方>_houses.py，往 FORMS 里添；用到哪个才装哪个。"""
import numpy as np
from random import Random
from math import sin,cos,pi
from buildkit import *
from buildkit import cone,sack
FORMS={}                                                       # 名字：(怎么做，几种花样，做几开间的，做几层的)
def ribs(m,z,x0,x1,n,low,top,ez,tz,mid=None,slope=1,r=2,h=.075,w=.085):
    """一面坡上的瓦垄：从檐口到屋脊一条条鼓起来。z 是坡朝哪边；ez、tz 是檐口、屋脊的 z；mid 是折点"""
    pts=[(low,ez),(mid[0],mid[1]),(top,tz)] if mid else [(low,ez),(top,tz)]
    up=lambda y,q=h:(y[0],y[1],y[2]+q)
    for k in range(n+1):
        t=k/n;x=lambda q:(x0[0]+(x1[0]-x0[0])*t,x0[1]+(x1[1]-x0[1])*t+q)
        for (ya,za),(yb,zb) in zip(pts,pts[1:]):
            for q in(-1,1):m.quad(P(x(q*w),ya,za),P(x(q*w),yb,zb),P(x(0),up(yb),zb),P(x(0),up(ya),za),(q*.6,.75,z*.6),ROOF,1,r,None,.94,slope)
        ya,za=pts[0];e=(za[0],za[1]+z*.03)                         # 檐口的圆瓦当
        m.box(x(-w*1.1),x(w*1.1),(ya[0],ya[1],ya[2]-.09),(ya[0],ya[1],ya[2]+.10),(e[0],min(e[1],e[1]-z*.10)),(e[0],max(e[1],e[1]-z*.10)),TRIM,GREY,r,'fb'[z>0]+'lr')
def rafters(m,z,x0,x1,n,y,out,r=2):
    """檐下的椽头"""
    for k in range(n):
        t=(k+.5)/n;x=lambda q:(x0[0]+(x1[0]-x0[0])*t,x0[1]+(x1[1]-x0[1])*t+q);a,b=(z,z*(out-.08)),(z,-z*.02)
        za,zb=(a,b) if z<0 else (b,a);m.box(x(-.05),x(.05),(y[0],y[1],y[2]-.30),(y[0],y[1],y[2]-.17),za,zb,TRIM,OAK,r,'flrd' if z<0 else 'blrd',.7)
def lantern(m,x,y,z,s=1.):
    """纸灯笼：夜里会亮（花色号 14 白灰，home.metal.inc 按 limb 9 认）"""
    m.limb=9
    for (a,ra),(b,rb) in zip(((-.30,.09),(-.20,.155),(.02,.165),(.13,.09)),((-.20,.155),(.02,.165),(.13,.09),(.16,.05))):
        for i in range(6):
            p,q=i*pi/3,(i+1)*pi/3;f=lambda u,rr,yy:P((x[0],x[1]+cos(u)*rr*s),(y[0],y[1],y[2]+yy*s),(z[0],z[1]+sin(u)*rr*s));m.quad(f(p,ra,a),f(q,ra,a),f(q,rb,b),f(p,rb,b),(cos(p+.5),0,sin(p+.5)),TRIM,LIME,1)
    m.limb=0
def bar(m,a,b,w,h,col,r=0,ao=1.,mat=TRIM):
    """两点之间一根方料，全用米"""
    a,b=np.array(a,float),np.array(b,float);t=(b-a)/max(1e-6,np.linalg.norm(b-a));s=np.cross((1.,0,0) if abs(t[1])>.92 else (0,1.,0),t);s/=np.linalg.norm(s);u=np.cross(t,s);s,u=s*w/2,u*h/2;p=lambda q:P((0,q[0]),(0,0,q[1]),(0,q[2]))
    for d,e in((s,u),(-s,-u),(u,-s),(-u,s)):m.quad(p(a+d-e),p(b+d-e),p(b+d+e),p(a+d+e),tuple(d/np.linalg.norm(d)),mat,col,r,None,ao)
    for q,n in((a,-t),(b,t)):m.quad(p(q-s-u),p(q+s-u),p(q+s+u),p(q-s+u),tuple(n),mat,col,r,None,ao)
# ---------- 各地墙面、门窗、屋顶的通用做法 ----------
_WALL={'f':(lambda u,q,d:((u,q),(-1,-d)),(0,0,-1)),'b':(lambda u,q,d:((-u,-q),(1,d)),(0,0,1)),'r':(lambda u,q,d:((1,d),(u,q)),(1,0,0)),'l':(lambda u,q,d:((-1,-d),(-u,-q)),(-1,0,0))}
def grow(m,k):
    """整件放大：只管写成米的部分"""
    for part in m.rank:
        for i,q in enumerate(part):v=pack.unpack(q);part[i]=pack.pack(*(round(t*k) for t in v[:3]),*v[3:])
    return m
def slab(m,side,a,b,y0,y1,d0,d1,mat,aux=0,rk=1,ao=1.,uv=None):
    """贴在一面墙上的板。a、b 是沿墙的 (比例, 米)，从 -1 到 1；d 是离墙多远"""
    X,n=_WALL[side];c=lambda u,y,d:(lambda q:P(q[0],y,q[1]))(X(u[0],u[1],d));e=(-n[2],0,n[0])
    m.quad(c(a,y0,d1),c(b,y0,d1),c(b,y1,d1),c(a,y1,d1),n,mat,aux,rk,uv,ao)
    if d1-d0>.012:
        m.quad(c(a,y1,d1),c(b,y1,d1),c(b,y1,d0),c(a,y1,d0),(0,1,0),mat,aux,rk,None,ao);m.quad(c(a,y0,d1),c(b,y0,d1),c(b,y0,d0),c(a,y0,d0),(0,-1,0),mat,aux,rk,None,ao*.5)
        m.quad(c(b,y0,d1),c(b,y0,d0),c(b,y1,d0),c(b,y1,d1),e,mat,aux,rk,None,ao*.9);m.quad(c(a,y0,d1),c(a,y0,d0),c(a,y1,d0),c(a,y1,d1),tuple(-t for t in e),mat,aux,rk,None,ao*.9)
up=lambda y,h:(y[0],y[1],y[2]+h)
GLASS={1:(2,.034,.29,.77),2:(2,.058,.24,.80),3:(2,.066,.24,.72),4:(3,.044,.25,.73),5:(3,.040,.22,.66),14:(2,.050,.20,.76),22:(1,.066,.08,.86),23:(2,.046,.20,.74)}   # 立面图里只取玻璃那一块：哪一张、半宽、上下
def window(m,side,u,q,w,y,h,style=1,frame=WHITE,shut=None,sill=True,rk=1,bay=1,d=.0,trim=.11):
    """一扇窗：玻璃用立面图，夜里会亮；窗框、窗台、两扇开着的窗板是实的"""
    role,du,v0,v1=GLASS[style];c=(bay+.5)/4;a=lambda t:(u,q+t);slab(m,side,a(-w/2),a(w/2),y,up(y,h),d,d+.012,FACADE,role,0,1.,[(c-du,v1),(c+du,v1),(c+du,v0),(c-du,v0)])
    if frame is not None:
        for t in(-1,1):e=sorted((t*w/2,t*(w/2+trim)));slab(m,side,a(e[0]),a(e[1]),up(y,-trim),up(y,h+trim),d,d+.07,TRIM,frame,rk)
        for z in(-trim,h):slab(m,side,a(-w/2),a(w/2),up(y,z),up(y,z+trim),d,d+.07,TRIM,frame,rk)
        if sill:slab(m,side,a(-w/2-trim*1.7),a(w/2+trim*1.7),up(y,-trim-.07),up(y,-trim),d,d+.15,TRIM,frame,rk+1 if rk<2 else 2)
    if shut is not None:
        for t in(-1,1):
            e=sorted((t*(w/2+trim+.02),t*(w+trim)));slab(m,side,a(e[0]),a(e[1]),up(y,-.04),up(y,h+.04),d,d+.055,TRIM,shut,rk)
            for z in(.16,.5,.84):slab(m,side,a(e[0]+.03),a(e[1]-.03),up(y,h*z-.03),up(y,h*z+.03),d+.055,d+.08,TRIM,shut,2,.7)
def door(m,side,u,q,w,y,h,col=GREEN,frame=WHITE,rk=1,d=.0,leaves=1,step=True):
    a=lambda t:(u,q+t);slab(m,side,a(-w/2),a(w/2),y,up(y,h),d,d+.035,TRIM,col,rk,.92)
    for t in(-1,1):e=sorted((t*w/2,t*(w/2+.14)));slab(m,side,a(e[0]),a(e[1]),y,up(y,h+.14),d,d+.10,TRIM,frame,rk)
    slab(m,side,a(-w/2-.14),a(w/2+.14),up(y,h),up(y,h+.18),d,d+.13,TRIM,frame,rk)
    for k in range(1,round(w/.24)):slab(m,side,a(-w/2+k*w/round(w/.24)-.012),a(-w/2+k*w/round(w/.24)+.012),up(y,.05),up(y,h-.05),d+.035,d+.05,TRIM,BLACK,2,.7)
    for z in(.22,.78):slab(m,side,a(-w/2+.05),a(w/2-.05),up(y,h*z-.07),up(y,h*z+.07),d+.035,d+.07,TRIM,col,2,.72)
    if step:
        for k in(0,1):slab(m,side,a(-w/2-.35+.15*k),a(w/2+.35-.15*k),(y[0],y[1],y[2]-.75),up(y,-.20+.18*k),0,.85-.38*k,TRIM,STONE,rk)
class Roof:
    """双坡顶，al 是屋脊的走向。at(t,f,h,z)：t 沿脊 (比例, 米)，f 从檐口 0 到屋脊 1，h 高出屋面几米，z 哪一坡"""
    def __init__(s,m,al,pitch,out=.5,verge=.35,thick=.16,board=WOOD,gable=WALL,wall=True,r=0):
        s.m,s.al,s.out,s.verge,s.low=m,al,out,verge,-out*pitch;s.x0,s.x1=(-1,-verge),(1,verge);S=1 if al=='x' else 2;s.S=S
        for z in(-1,1):
            m.quad(s.at(s.x0,0,0,z),s.at(s.x1,0,0,z),s.at(s.x1,1,0,z),s.at(s.x0,1,0,z),s.n(0,1,z),ROOF,0,r,None,1.,S)
            m.quad(s.at(s.x0,0,-thick,z),s.at(s.x1,0,-thick,z),s.at(s.x1,0,0,z),s.at(s.x0,0,0,z),s.n(0,0,z),TRIM,board,1,None,.85)
            m.quad(s.at(s.x0,0,-thick,z),s.at(s.x1,0,-thick,z),s.q((1,0),(1,0,.02),(z,0)),s.q((-1,0),(1,0,.02),(z,0)),(0,-1,0),TRIM,OAK,1,None,.45)
            for X in(s.x0,s.x1):
                k=-1 if X[0]<0 else 1;m.quad(s.at(X,0,-thick-.10,z),s.at(X,0,.03,z),s.at(X,1,.03,z),s.at(X,1,-thick-.14,z),s.n(k,0,0),TRIM,board,1,None,.95)
                if verge>.1:m.quad(s.at(X,0,-thick,z),s.at(X,1,-thick,z),s.q((k,0),(1,.98,0),0),s.q((k,0),(1,0,0),(z,0)),(0,-1,0),TRIM,OAK,1,None,.42)
        if wall:
            for k in(-1,1):m.tri([s.q((k,0),(1,0,0),-1),s.q((k,0),(1,0,0),1),s.q((k,0),(1,.98,0),0)],s.n(k,0,0),gable,0,r,None,.95)
    def q(s,t,y,c):return P(t,y,c) if s.al=='x' else P(c,y,t)
    def n(s,t,y,c):return (t,y,c) if s.al=='x' else (c,y,t)
    def at(s,t,f,h,z):return s.q(t,(1,f,s.low*(1-f)+h),(z*(1-f),z*s.out*(1-f)))
    def tiles(s,n,rk=2,h=.07,w=.10,col=1):
        """筒瓦：一垄垄从檐口到屋脊"""
        for k in range(n+1):
            t=k/n;x=lambda d:(s.x0[0]+(s.x1[0]-s.x0[0])*t,s.x0[1]+(s.x1[1]-s.x0[1])*t+d)
            for z in(-1,1):
                for d in(-1,1):s.m.quad(s.at(x(d*w),0,0,z),s.at(x(d*w),1,0,z),s.at(x(0),1,h,z),s.at(x(0),0,h,z),s.n(d*.7,.75,z*.5),ROOF,col,rk,None,.95,0)
    def courses(s,rows,rk=1,h=.055,aux=0):
        """木瓦、石板：一层压一层"""
        for z in(-1,1):
            for k in range(rows):
                a,b=k/rows,(k+1)/rows;s.m.quad(s.at(s.x0,a,h,z),s.at(s.x1,a,h,z),s.at(s.x1,b,.005,z),s.at(s.x0,b,.005,z),s.n(0,1,z*.94),ROOF,aux,rk,None,1.,s.S);s.m.quad(s.at(s.x0,a,0,z),s.at(s.x1,a,0,z),s.at(s.x1,a,h,z),s.at(s.x0,a,h,z),s.n(0,.1,z),TRIM,BLACK,rk,None,.55)
    def turf(s,r,n,rk=2):
        """草皮顶：檐口一根挡土的圆木，压着桦树皮，草一丛丛"""
        for z in(-1,1):
            s.m.quad(s.at(s.x0,0,.24,z),s.at(s.x1,0,.24,z),s.at(s.x1,1,.24,z),s.at(s.x0,1,.24,z),s.n(0,1,z),ROOF,0,1,None,1.,s.S);s.m.quad(s.at(s.x0,0,-.02,z),s.at(s.x1,0,-.02,z),s.at(s.x1,0,.24,z),s.at(s.x0,0,.24,z),s.n(0,.1,z),TRIM,OAK,1,None,.9)
            for X in(s.x0,s.x1):s.m.quad(s.at(X,0,0,z),s.at(X,0,.24,z),s.at(X,1,.24,z),s.at(X,1,0,z),s.n(X[0],0,0),TRIM,BROWN,1,None,.8)
            for k in range(n):
                t=r.uniform(-1,1);f=r.random();g=r.uniform(.12,.26);b=r.uniform(.20,.48)*(1.25 if f<.08 else 1);c=(t,r.uniform(-.2,.2));a=r.uniform(0,pi);col=GREEN if r.random()<.78 else STRAW
                for e in(a,a+1.57):
                    p,w=s.at((c[0],c[1]-cos(e)*g),f,.2,z),s.at((c[0],c[1]+cos(e)*g),f,.2,z);o=.16*cos(a);tip=s.at((c[0],c[1]+o),f,.24+b,z);d=sin(e)*g
                    sh=lambda v,q:P(v.x,v.y,(v.z[0],v.z[1]+q)) if s.al=='x' else P((v.x[0],v.x[1]+q),v.y,v.z);s.m.tri([sh(p,-d),sh(w,d),tip],(0,1,0),TRIM,col,rk,None,(.55,.55,1.))
def logs(m,rows,H=(1,0,0),base=(0,0,0),sides='fblr',out=.10,ends=.34,rk=1,mat=WALL,aux=0):
    """原木墙：一根根叠起来，转角互相咬住，头露在外面"""
    for j in range(rows):
        lo,hi=(tuple(base[i]+(H[i]-base[i])*(j+k)/rows for i in range(3)) for k in(0,1));mid=tuple((a+b)/2 for a,b in zip(lo,hi))
        for sd in sides:
            X,n=_WALL[sd];odd=(j+(sd in'lr'))%2;e=ends if odd else out;c=lambda u,y,d:(lambda q:P(q[0],y,q[1]))(X(u,u*e,d));sh=.90+.10*((j*7+ord(sd))%5)/4
            m.quad(c(-1,lo,.0),c(1,lo,.0),c(1,mid,out),c(-1,mid,out),(n[0],-.45,n[2]),mat,aux,rk,None,.62*sh);m.quad(c(-1,mid,out),c(1,mid,out),c(1,hi,.0),c(-1,hi,.0),(n[0],.55,n[2]),mat,aux,rk,None,sh)
            if odd and ends:
                for u in(-1,1):
                    k=(-n[2]*u,0,n[0]*u);m.quad(c(u,lo,0),c(u,mid,out),c(u,hi,0),c(u,mid,-.12),k,TRIM,STRAW,rk+1 if rk<2 else 2,None,.85)
def base(m,h=.5,out=.10,col=STONE,rk=0,deep=.6):
    """石脚，往下埋"""
    for sd in'fblr':slab(m,sd,(-1,-out),(1,out),(0,0,-deep),(0,0,h),0,out,TRIM,col,rk,.92);slab(m,sd,(-1,0),(1,0),(0,0,-7),(0,0,-deep),0,out*.5,TRIM,col,0,.6)
def box4(m,H=(1,0,0),b=(0,0,0),mat=WALL,aux=0,ao=(.72,.72,1,1),sides='fblr'):
    """四面素墙"""
    for sd in sides:slab(m,sd,(-1,0),(1,0),b,H,0,0,mat,aux,0,ao)
def yard(n,f,v):
    """院里和街边的零碎，全用米。0 柴垛 1 水井 2 菜畦 3 晾衣 4 天水桶 5 石灯笼 6 木板车 7 晒鱼架 8 竹篱 9 长凳 10 街灯 11 渔网架"""
    m=Module();r=Random(v*17);B=lambda x0,x1,y0,y1,z0,z1,c,rk=1,s='fblrt':m.box((0,x0),(0,x1),(0,0,y0),(0,0,y1),(0,z0),(0,z1),TRIM,c,rk,s)
    def log(x,y,z,L,q,c=OAK):
        for i in range(6):
            a,b=i*pi/3,(i+1)*pi/3;f=lambda u,xx:P((0,xx),(0,0,y+sin(u)*q),(0,z+cos(u)*q));m.quad(f(a,x),f(b,x),f(b,x+L),f(a,x+L),(0,sin(a+.5),cos(a+.5)),TRIM,c,1);m.tri([f(a,x),f(b,x),P((0,x),(0,0,y),(0,z))],(-1,0,0),TRIM,STRAW,1);m.tri([f(a,x+L),f(b,x+L),P((0,x+L),(0,0,y),(0,z))],(1,0,0),TRIM,STRAW,1)
    if v==0:
        for j in range(5):
            for i in range(9-j%2):log(-.45+r.uniform(-.04,.04),.12+j*.2,-1.+(i+.5*(j%2))*.235,.9,.115,OAK if r.random()<.6 else BROWN)
        for z in(-1.12,1.05):B(-.05,.05,0,1.25,z-.05,z+.05,WOOD)
        B(-.75,.75,1.25,1.33,-1.3,1.2,OAK)
    if v==1:
        for i in range(8):
            a,b=i*pi/4,(i+1)*pi/4;f=lambda u,q,y:P((0,cos(u)*q),(0,0,y),(0,sin(u)*q));m.quad(f(a,.8,-.4),f(b,.8,-.4),f(b,.75,.75),f(a,.75,.75),(cos(a+.4),0,sin(a+.4)),TRIM,STONE,0);m.quad(f(a,.75,.75),f(b,.75,.75),f(b,.55,.75),f(a,.55,.75),(0,1,0),TRIM,COPE,0);m.quad(f(a,.55,.75),f(b,.55,.75),f(b,.55,-.2),f(a,.55,-.2),(-cos(a+.4),0,-sin(a+.4)),TRIM,BLACK,0)
        for x in(-1.,1.):B(x-.07,x+.07,0,2.5,-.07,.07,WOOD)
        B(-1.3,1.3,2.42,2.54,-.06,.06,WOOD);B(-.05,.05,1.2,2.4,-.02,.02,STRAW);B(-.16,.16,.9,1.2,-.16,.16,OAK)
        for z in(-1,1):m.quad(P((0,-1.6),(0,0,2.45),(0,z*1.)),P((0,1.6),(0,0,2.45),(0,z*1.)),P((0,1.6),(0,0,3.1),0),P((0,-1.6),(0,0,3.1),0),(0,.8,z*.6),TRIM,OAK,0)
    if v==2:
        for j in range(5):
            z=-1.8+j*.9;m.box((0,-2.4),(0,2.4),(0,0,-.2),(0,0,.16),(0,z-.27),(0,z+.27),TRIM,BROWN,0,'fblrt')
            for i in range(11):
                x=-2.2+i*.44+r.uniform(-.05,.05);h=r.uniform(.22,.42);g=r.uniform(.14,.22)
                for a in(0,1.05,2.1):m.quad(P((0,x-cos(a)*g),(0,0,.14),(0,z-sin(a)*g)),P((0,x+cos(a)*g),(0,0,.14),(0,z+sin(a)*g)),P((0,x+cos(a)*g*1.3),(0,0,.14+h),(0,z+sin(a)*g*1.3)),P((0,x-cos(a)*g*1.3),(0,0,.14+h),(0,z-sin(a)*g*1.3)),(0,1,0),TRIM,GREEN,1)
    if v==3:
        for x in(-1.7,1.7):B(x-.05,x+.05,0,2.3,-.05,.05,OAK)
        B(-2.1,2.1,2.18,2.25,-.035,.035,STRAW);x=-1.5
        for c in(BLUE,LIME,CANVAS,RED,BLUE):
            w=r.uniform(.42,.62);h=r.uniform(.8,1.25)
            m.quad(P((0,x),(0,0,2.2-h),(0,.06)),P((0,x+w),(0,0,2.2-h),(0,-.05)),P((0,x+w),(0,0,2.2),0),P((0,x),(0,0,2.2),0),(0,.1,-1),TRIM,c,1);m.quad(P((0,x),(0,0,2.2-h),(0,.07)),P((0,x+w),(0,0,2.2-h),(0,-.04)),P((0,x+w),(0,0,2.2),(0,.01)),P((0,x),(0,0,2.2),(0,.01)),(0,.1,1),TRIM,c,1);x+=w+.05
    if v==4:
        def tub(x,y,z,s):
            for i in range(9):
                a,b=i*pi/4.5,(i+1)*pi/4.5;f=lambda u,q,yy:P((0,x+cos(u)*q),(0,0,yy),(0,z+sin(u)*q));m.quad(f(a,.27*s,y),f(b,.27*s,y),f(b,.32*s,y+.6*s),f(a,.32*s,y+.6*s),(cos(a+.35),0,sin(a+.35)),TRIM,OAK,0);m.quad(f(a,.30*s,y+.15*s),f(b,.30*s,y+.15*s),f(b,.31*s,y+.22*s),f(a,.31*s,y+.22*s),(cos(a+.35),0,sin(a+.35)),TRIM,STRAW,2);m.tri([f(a,.31*s,y+.6*s),f(b,.31*s,y+.6*s),P((0,x),(0,0,y+.6*s),(0,z))],(0,1,0),TRIM,LEAD,1)
        for x in(-.68,0,.68):tub(x,0,0,1)
        for x in(-.34,.34):tub(x,.62,0,.9)
        tub(0,1.18,0,.8)
    if v==5:
        for y0,y1,q in((-.3,.2,.42),(.2,1.15,.15),(1.15,1.32,.36),(1.32,1.75,.24),(1.75,1.95,.52),(1.95,2.2,.2)):B(-q,q,y0,y1,-q,q,STONE,0)
        m.limb=9;B(-.17,.17,1.38,1.70,-.25,.25,LIME);m.limb=0
    if v==6:
        B(-1.1,1.1,.62,.72,-.55,.55,OAK,0);[B(-1.1,1.1,.72,1.0,z-.04,z+.04,OAK) for z in(-.55,.55)];[B(1.,2.5,.60,.68,z-.04,z+.04,WOOD) for z in(-.45,.45)]
        for z in(-.68,.68):
            for i in range(12):
                a,b=i*pi/6,(i+1)*pi/6;f=lambda u,q,zz:P((0,cos(u)*q),(0,0,.56+sin(u)*q),(0,zz));m.quad(f(a,.56,z-.05),f(b,.56,z-.05),f(b,.56,z+.05),f(a,.56,z+.05),(cos(a),sin(a),0),TRIM,WOOD,1);m.quad(f(a,.46,z+.05*(z>0)-.05*(z<0)),f(b,.46,z+.05*(z>0)-.05*(z<0)),f(b,.56,z+.05*(z>0)-.05*(z<0)),f(a,.56,z+.05*(z>0)-.05*(z<0)),(0,0,1 if z>0 else -1),TRIM,WOOD,1)
                if i%2==0:m.quad(f(a,.05,z),f(a+.12,.05,z),f(a+.1,.5,z),f(a,.5,z),(0,0,1 if z>0 else -1),TRIM,OAK,2)
        for i in range(4):m.box((0,-.9+i*.45),(0,-.55+i*.45),(0,0,.72),(0,0,.72+r.uniform(.3,.6)),(0,-.4),(0,.4),TRIM,r.choice((STRAW,CANVAS,BROWN)),1,'fblrt')
    if v==7:
        for x in(-2.,0.,2.):
            for z in(-.55,.55):m.quad(P((0,x-.05),(0,0,0),(0,z)),P((0,x+.05),(0,0,0),(0,z)),P((0,x+.05),(0,0,2.1),0),P((0,x-.05),(0,0,2.1),0),(0,0,z),TRIM,OAK,0)
        for y,z in((2.05,0),(1.4,.19),(1.4,-.19),(.8,.35),(.8,-.35)):
            B(-2.3,2.3,y,y+.07,z-.035,z+.035,STRAW,0)
            for i in range(17):x=-2.1+i*.26;m.quad(P((0,x-.06),(0,0,y-.42),(0,z)),P((0,x+.06),(0,0,y-.42),(0,z)),P((0,x+.03),(0,0,y),(0,z)),P((0,x-.03),(0,0,y),(0,z)),(0,0,-1),TRIM,r.choice((LEAD,COPE,BROWN)),1)
    if v==8:
        for i in range(24):x=-1+(i+.5)/12;m.box((x,-.045),(x,.045),(0,0,-.4),(0,0,1.45+r.uniform(-.08,.08)),(0,-.03),(0,.03),TRIM,STRAW,1,'fblrt')
        for h in(.35,1.1):m.box(-1,1,(0,0,h),(0,0,h+.08),(0,-.07),(0,.07),TRIM,BROWN,0,'fblrt')
    if v==9:B(-.9,.9,.38,.46,-.2,.2,OAK,0);[B(x-.05,x+.05,0,.38,-.16,.16,WOOD,0) for x in(-.75,.75)]
    if v==10:
        B(-.07,.07,-.3,2.5,-.07,.07,WOOD,0);B(-.36,.36,2.62,2.72,-.36,.36,WOOD,0);B(-.24,.24,2.0,2.06,-.24,.24,WOOD,0);m.limb=9;B(-.2,.2,2.06,2.6,-.2,.2,LIME,0,'fblr');m.limb=0
        for x in(-1,1):m.quad(P((0,x*.5),(0,0,2.7),(0,-.5)),P((0,x*.5),(0,0,2.7),(0,.5)),P((0,0),(0,0,3.),(0,.4)),P((0,0),(0,0,3.),(0,-.4)),(x*.6,.8,0),TRIM,OAK,0)
    if v==11:
        for x in(-2.2,2.2):B(x-.07,x+.07,0,2.6,-.07,.07,WOOD,0)
        B(-2.6,2.6,2.5,2.6,-.05,.05,OAK,0)
        for i in range(10):
            a,b=-2.2+i*.44,-2.2+(i+1)*.44;h=lambda x:.5+.35*sin(x*2.1)+.12*x;m.quad(P((0,a),(0,0,h(a)),(0,.35)),P((0,b),(0,0,h(b)),(0,.35)),P((0,b),(0,0,2.5),0),P((0,a),(0,0,2.5),0),(0,.15,1),TRIM,BROWN,1);m.quad(P((0,a),(0,0,h(a)),(0,-.35)),P((0,b),(0,0,h(b)),(0,-.35)),P((0,b),(0,0,2.5),0),P((0,a),(0,0,2.5),0),(0,.15,-1),TRIM,BROWN,1)
    return m
def pole(n,f,v):
    """旗杆：石座，三脚斜撑，两节杆子套铁箍，金顶。旗布在 home.metal.inc 的 bannerV"""
    m=Module();c=lambda y0,a,y1,b,col,rk=0,k=10:cone(m,0,0,y0,a,a,y1,b,b,TRIM,col,rk,k)
    m.box((0,-1.0),(0,1.0),(0,0,-.6),(0,0,.35),(0,-1.0),(0,1.0),TRIM,STONE,0,'fblrt');m.box((0,-.7),(0,.7),(0,0,.35),(0,0,.62),(0,-.7),(0,.7),TRIM,COPE,0,'fblrt')
    c(.5,.17,7.4,.125,OAK);c(7.0,.10,13.2,.06,OAK)
    for y in(1.4,6.95,7.35):c(y,.19 if y<3 else .16,y+.16,.19 if y<3 else .16,BLACK,1)
    c(13.2,.13,13.32,.13,GOLD,1);c(13.32,.05,13.40,.19,GOLD,1);c(13.40,.19,13.62,.19,GOLD,1);c(13.62,.19,13.78,.03,GOLD,1)
    for a in(.5,2.6,4.7):
        x,z=cos(a),sin(a);p=lambda q,y,e:P((0,x*q-z*e),(0,0,y),(0,z*q+x*e));[m.quad(p(1.5,.0,-.07),p(1.5,.0,.07),p(.12,3.1,.07),p(.12,3.1,-.07),(x*s,.4,z*s),TRIM,WOOD,0) for s in(1,-1)]
    return m
SLOPE=.155                                                     # 船台的坡：z 朝岸里为正，每米抬这么多
def slip(n,f,v):
    """船台：两道滑木架在桩上，一头搭岸，一头下到水里；中间一溜垫木托着龙骨"""
    m=Module();y=lambda z:z*SLOPE
    for x in(-2.3,2.3):bar(m,(x,y(-15),-15),(x,y(9),9),.46,.42,WOOD);bar(m,(x*1.42,y(-15)+.30,-15),(x*1.42,y(9)+.30,9),.18,.5,OAK)
    for k in range(17):z=-14.4+k*1.45;bar(m,(-3.6,y(z)-.32,z),(3.6,y(z)-.32,z),.34,.30,OAK if k%3 else BROWN)
    for k in range(11):
        z=-14.+k*1.5
        for x in(-3.2,-1.1,1.1,3.2):bar(m,(x,y(z)-.4,z),(x*1.03,-7.5,z),.30,.30,BROWN,0,.75)
    for k in range(9):z=-8.6+k*2.1;bar(m,(-.8,y(z)+.18,z),(.8,y(z)+.18,z),.42,.38,WOOD,1);bar(m,(-.6,y(z)+.52,z),(.6,y(z)+.52,z),.34,.30,OAK,1)
    return m
def hullat(t):
    """船身在 t 处（0 船尾朝海，1 船头朝岸）：半宽、龙骨高、舷高"""
    u=2*t-1;b=2.75*max(0.,1-abs(u)**(2.3 if u>0 else 3.6))**(.72 if u>0 else .55)+(.95 if u<0 else 0)*max(0,-u-.72)/.28;k=.72+1.5*max(0,abs(u)-.80)**1.6*(5 if u>0 else 7);return b,k,4.15+1.25*u*u+(.5 if u<-.55 else 0)*min(1,(-u-.55)*4)
def hull(n,f,v):
    """船台上的船：龙骨、肋骨是木色（零件 3），船壳是墙料（材质 2），按进度从下往上钉，留着没钉完"""
    m=Module();L=19.;Z=lambda t:-9.3+L*t;N=22
    def at(t,s,out=0.):
        b,k,h=hullat(t);a=s*pi/2;x=(b+out)*sin(a)**.62 if s else 0.;yy=k+(h-k)*(1-cos(a))**.86-out*.5*(1-s);z=Z(t);return (x,yy+z*SLOPE,z)
    K=[(0,hullat(t)[1]-.16+Z(t)*SLOPE,Z(t)) for t in np.linspace(.02,.98,15)]
    for a,b in zip(K,K[1:]):bar(m,a,b,.36,.46,WOOD)
    b0=at(.98,0);bar(m,b0,(0,hullat(1)[2]+1.0+Z(1.05)*SLOPE,Z(1.055)),.34,.5,WOOD);s0=at(.02,0);bar(m,s0,(0,hullat(0)[2]+.6+Z(-.03)*SLOPE,Z(-.035)),.34,.5,WOOD)
    for i in range(17):                                            # 肋骨
        t=.05+.90*i/16;pts=[at(t,s,-.02) for s in(0,.22,.44,.66,.86,1.)]
        for x in(-1,1):
            q=[(p[0]*x,p[1],p[2]) for p in pts];q.append((q[-1][0],q[-1][1]+.55,q[-1][2]))
            for a,b in zip(q,q[1:]):bar(m,a,b,.24,.20,OAK,0 if i%2==0 else 1)
        if i%2 and 2<i<15:h=at(t,.86);bar(m,(-h[0],h[1],h[2]),(h[0],h[1],h[2]),.22,.20,OAK,1)
    P_=lambda q,x:P((0,q[0]*x),(0,0,q[1]),(0,q[2]))
    for i in range(N):                                             # 船壳，一道道列板，微微错开
        t0,t1=.03+.94*i/N,.03+.94*(i+1)/N
        for j in range(11):
            s0,s1=j/11,(j+1)/11
            for x in(-1,1):
                A,B,C,D=at(t0,s0,.10),at(t1,s0,.10),at(t1,s1-.012,.13),at(t0,s1-.012,.13);e=np.cross(np.subtract(B,A),np.subtract(D,A));e=e/max(1e-6,np.linalg.norm(e));e=e if e[0]>=0 else -e
                sh=.80+.16*((i*7+j*5)%4)/3;m.quad(P_(A,x),P_(B,x),P_(C,x),P_(D,x),(x*e[0],e[1],e[2]),WALL,0,0,None,sh)
                if j%2==0:m.quad(P_(at(t0,s0,.02),x),P_(at(t1,s0,.02),x),P_(at(t1,min(1,s0+.17),.02),x),P_(at(t0,min(1,s0+.17),.02),x),(-x*e[0],-e[1],-e[2]),WALL,0,0,None,.5)
    for i in range(N):                                             # 两道护舷木
        t0,t1=.03+.94*i/N,.03+.94*(i+1)/N
        for s in(.72,.97):
            for x in(-1,1):A,B=at(t0,s,.2),at(t1,s,.2);m.quad(P_((A[0],A[1]-.10,A[2]),x),P_((B[0],B[1]-.10,B[2]),x),P_((B[0],B[1]+.10,B[2]),x),P_((A[0],A[1]+.10,A[2]),x),(x,.2,0),WALL,1,1,None,.62)
    return m
def shears(n,f,v):
    """人字架：两根长杆绑成一副，前后拉着缆，吊着一根船料，慢慢升降"""
    m=Module();top=(0,12.6,-1.6)
    for x in(-4.6,4.6):bar(m,(x,-.2,1.2),(x*.03,13.1,-1.75),.34,.34,OAK)
    bar(m,(-2.9,5.2,.0),(2.9,5.2,.0),.18,.18,WOOD);bar(m,(-.5,12.4,-1.6),(.5,12.4,-1.6),.36,.36,BLACK)
    for x,z in((-3.2,13.),(3.2,13.),(-6.5,-3.4),(6.5,-3.4)):bar(m,top,(x,.1 if z>0 else -1.5,z),.07,.07,STRAW)
    bar(m,top,(0,6.4,-1.6),.07,.07,STRAW);m.limb=6;bar(m,(-2.6,5.0,-1.6),(2.6,5.25,-1.6),.34,.32,STRAW)
    for x in(-1.4,1.4):bar(m,(x,5.2,-1.6),(0,6.5,-1.6),.07,.07,CANVAS)
    m.limb=0;return m
FORMS.update({'yard':(yard,12,(2,),(1,)),'pole':(pole,1,(2,),(1,)),'slip':(slip,1,(2,),(1,)),'hull':(hull,1,(2,),(1,)),'shears':(shears,1,(2,),(1,))})
INDEX={}                                                       # 用到哪个才做哪个
def module(name,w=4,f=1,v=0):
    _,c,bays,floors=FORMS[name];n=min(bays,key=lambda b:abs(b-w/1.95));return INDEX.setdefault((name,n,min(f,floors[-1]),v%c),len(INDEX))
def bake():
    table,index,points=[],[],bytearray();size=0
    for (name,n,f,v) in INDEX:
        m=FORMS[name][0](n,f,v).rank;seen={};first=len(index);cum=[]
        for part in m:
            for q in part:
                if q not in seen:seen[q]=size;size+=1;points+=q
                index.append(seen[q])
            cum.append(len(index)-first)
        table.append((first,*cum))
    assert size<1<<18,size
    by={}
    for (name,*_),t in zip(INDEX,table):by.setdefault(name,[]).append([x//3 for x in t[1:]])
    print('点',size,'三角平均',{k:[round(sum(x[j] for x in v)/len(v)) for j in range(3)] for k,v in by.items()},'%.1f MB'%((len(points)+4*len(index))/1e6))
    return np.array(table,'<u4').tobytes(),np.array(index,'<u4').tobytes(),bytes(points),len(table),len(index)
