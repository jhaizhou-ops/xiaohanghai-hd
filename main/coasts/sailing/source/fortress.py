"""港口炮台的零件：墙、胸墙、炮、屋顶、塔、人。各地样式和依据在 batteries.py。
坐标：x 沿岸，y 向上，z 朝岸里，和 batteries.inc 里的炮口、甲板同一套轴，一格一米。
炮口（六门，(i-2.5)*4.9, 7.12, -13.1）、甲板高 6.4、外廓和中弹的范围由 batteries.inc、shore104.h 定，这里只管看上去什么样：
八米以下在 |x|<17 且 |z|<12.2，加四角 |(|x|-15.4)|+|(|z|-10.4)|<6.9；八米以上房子放在 |z-4.6|<4.4、|x|<15（十一米以上只许 |x|<7），不高过 14.6。
打坏时冒烟的三处 (9.4,10.2)、(-11.4,10.2)、(1.5,10.2)，z 4–6，下面都要有房子或塔。
网格格式、影子、着色和港里的船共用一条路，见 harbour_finish.metal.inc、harbour_stone.metal.inc。"""
import struct
from math import sin,cos,pi,hypot,atan2
import numpy as np
from strand import Site,unit,plus,diff,mul,cross,tone
from harbour_craft import *
from harbour_craft import Boat,cover,up,sides,rope
from buildkit import store

ASHLAR,BRICK,TILE,PLASTER,PAVE,TURF,ROCK,MARBLE,THATCH,EARTH,RUBBLE,SLATE=range(20,32);HOLE=96   # HOLE：黑洞洞的里头
H=DECK_Y=6.4;MUZZLE=[((i-2.5)*4.9,7.12,-13.1) for i in range(6)]
istria=0xc9c4b6;brick=0x9a6350;tile=0xa2573a;lawn=0x4a5030;pave=0x9f998b
def offset(poly,d):
    """多边形每条边往外挪 d，角点取相邻两边的交点"""
    n=len(poly);area=sum(poly[i-1][0]*poly[i][1]-poly[i][0]*poly[i-1][1] for i in range(n));s=1 if area>0 else -1;out=[]
    for i in range(n):
        (ax,az),(bx,bz),(cx,cz)=poly[i-1],poly[i],poly[(i+1)%n];u=unit((bx-ax,bz-az,0));v=unit((cx-bx,cz-bz,0));N=(s*u[1],-s*u[0]);M=(s*v[1],-s*v[0]);k=d/max(.3,1+N[0]*M[0]+N[1]*M[1]);out.append((bx+(N[0]+M[0])*k,bz+(N[1]+M[1])*k))
    return out
def star(dx=0.):
    """四角带棱堡的外廓"""
    half=[(9.2,-11.2),(15.4,-16.9),(21.9,-10.4),(17.,-5.2),(17.,5.2),(21.9,10.4),(15.4,16.9),(9.2,11.2)];return half+[(-x,z) for x,z in reversed(half)]
def rounds(r=5.4,back=True,n=7,front=-11.2):
    """四角圆塔、中间直墙"""
    out=[]
    for sx,sz in ((1,-1),(1,1),(-1,1),(-1,-1)):
        cx,cz=sx*15.4,sz*10.4;R=r if sz<0 or back else 1.2;x=cx-sx*(R*R-(front*-1-10.4)**2)**.5;z=cz-sz*(R*R-(cx-sx*17.)**2)**.5 if R>1.7 else cz
        a0=atan2(sz*11.2-cz,x-cx);a1=atan2(z-cz,sx*17.-cx);
        if sx*sz>0:a0,a1=a1,a0
        while a1<a0:a1+=2*pi
        out+=[(cx+R*cos(a0+(a1-a0)*k/n),cz+R*sin(a0+(a1-a0)*k/n)) for k in range(n+1)]
    return out
def block(w=17.,d=11.2,cut=2.6,bow=0.,n=6):
    """抹角的长方；bow：临海一面往外鼓多少"""
    front=[(-w+cut+(2*w-2*cut)*k/n,-d-bow*(1-(2*k/n-1)**2)) for k in range(n+1)] if bow else [(-w+cut,-d),(w-cut,-d)]
    return front+[(w,-d+cut),(w,d-cut),(w-cut,d),(-w+cut,d),(-w,d-cut),(-w,-d+cut)]
class Works(Boat):
    def __init__(self,build):
        Site.__init__(self,0,None);self.shift=0.;build(self)
        self.points=cover(self.points,self.bands,vox=.17,reach=5.2,skip=(CLOTH,FLAG,LINE))
    def quad(self,a,b,c,d,col,mat,tier=0,uv=None,hint=None,step=1.5):
        """一块四边面，按 step 米切细，遮挡才烘得出渐变。a-b 是底边，d-c 是顶边"""
        n=max(1,round(hypot(*diff(b,a))/step));m=max(1,round(hypot(*diff(d,a))/step));L=lambda p,q,t:plus(p,mul(diff(q,p),t))
        self.mesh([[L(L(a,b,i/n),L(d,c,i/n),j/m) for j in range(m+1)] for i in range(n+1)],col,mat,tier,uv=uv or (lambda i,j,p:(i/n*hypot(*diff(b,a)),p[1])),hint=hint)
    def slab(self,x0,x1,y0,y1,z0,z1,col,mat=MARBLE,tier=0,step=1.6,top=None,bottom=False):
        P=lambda x,y,z:(x,y,z)
        for z,s in ((z0,-1),(z1,1)):self.quad(P(x0,y0,z),P(x1,y0,z),P(x1,y1,z),P(x0,y1,z),col,mat,tier,uv=lambda i,j,p:(p[0],p[1]),hint=(0,0,s),step=step)
        for x,s in ((x0,-1),(x1,1)):self.quad(P(x,y0,z0),P(x,y0,z1),P(x,y1,z1),P(x,y1,z0),col,mat,tier,uv=lambda i,j,p:(p[2],p[1]),hint=(s,0,0),step=step)
        for y in ((y1,y0) if bottom else (y1,)):self.quad(P(x0,y,z0),P(x1,y,z0),P(x1,y,z1),P(x0,y,z1),top[0] if top else col,top[1] if top else mat,tier,uv=lambda i,j,p:(p[0],p[2]),hint=(0,1 if y==y1 else -1,0),step=step)
    def girdle(self,low,high,y0,y1,col,mat,step=1.5,rows=None,curve=1.,tier=0,crease=.55):
        """绕一圈的墙：下圈 low，上圈 high。curve 大于 1 时下脚往外撇成弧"""
        run=0
        for i in range(len(low)):
            a,b,c,d=low[i-1],low[i],high[i],high[i-1];w=hypot(b[0]-a[0],b[1]-a[1]);base=run;run+=w
            n=max(1,round(w/step));m=rows or max(1,round((y1-y0)/step))
            L=lambda p,q,t:(p[0]+(q[0]-p[0])*t,p[1]+(q[1]-p[1])*t)
            G=[]
            for s in range(n+1):
                A,B=L(a,b,s/n),L(d,c,s/n);G.append([(B[0]+(A[0]-B[0])*(1-j/m)**curve,y0+(y1-y0)*j/m,B[1]+(A[1]-B[1])*(1-j/m)**curve) for j in range(m+1)])
            self.mesh(G,col,mat,tier,uv=lambda i,j,p:(base+w*i/n,p[1]),hint=self.outward(a,b),crease=crease)
    def outward(self,a,b):
        s=self.turn;return (s*(b[1]-a[1]),0,-s*(b[0]-a[0]))
    def ball(self,x,y,z,r,col=0x2f2e2c,tier=2):
        self.ring(x,y,z,r,r,[(-r*.9,.42),(-r*.4,.92),(r*.2,.98),(r*.7,.70),(r,.12)],[col],tier,7,IRON)
    def shot(self,x,y,z,n=3,r=.13):
        for k in range(n):
            for i in range(n-k):
                for j in range(n-k):self.ball(x+(i-(n-k-1)/2)*2*r,y+r+k*r*1.45,z+(j-(n-k-1)/2)*2*r,r,tier=1 if k==n-1 or i in(0,n-k-1) else 2)
    def gun(self,m,back=3.5,col=0x3a3833):
        """铁炮：炮口、口箍、炮身三段、炮尾球；要塞炮车：两块阶梯状的侧板、四只小轮"""
        x,y,z=m;at=[(0,.21),(.10,.235),(.16,.20),(.34,.175),(.40,.20),(.46,.175),(1.45,.215),(1.50,.245),(1.58,.225),(2.55,.265),(2.62,.30),(2.75,.29),(3.0,.285),(3.10,.31),(3.20,.24),(3.30,.09),(3.42,.11),(3.50,.03)]
        self.tube([(x,y-.0*d,z+d) for d,_ in at],[r for _,r in at],col,1,IRON,12,caps=False);self.ring_disc(x,y,z+.012,.115,0x070707)
        self.tube([(x-.52,y-.03,z+1.95),(x+.52,y-.03,z+1.95)],[.095,.095],col,1,IRON,8)
        for s in sides:
            X=x+s*.42;prof=[(1.25,.02),(1.25,.62),(1.75,.66),(2.15,.66),(2.2,.52),(2.65,.50),(2.7,.38),(3.15,.36),(3.2,.02)];base=DECK_Y+.16
            for d in (-1,1):
                self.mesh([[(X+d*.07,base,z+a),(X+d*.07,base+h,z+a)] for a,h in prof],0x6b533c,PLANK,0,uv=lambda i,j,p:(p[2],p[1]),hint=(d,0,0))
            for (a,h),(b,g) in zip(prof,prof[1:]):self.face([(X-.07,base+h,z+a),(X+.07,base+h,z+a),(X+.07,base+g,z+b),(X-.07,base+g,z+b)],0x76603f,PLANK,1.,1,hint=(0,1,-.3))
            for a in (1.52,2.85):
                self.tube([(X+s*.08,DECK_Y+.21,z+a),(X+s*.23,DECK_Y+.21,z+a)],[.215,.215],0x4f3e2f,1,SPAR,12);self.tube([(X+s*.23,DECK_Y+.21,z+a),(X+s*.26,DECK_Y+.21,z+a)],[.07,.06],0x2c2a28,2,IRON,6)
        for a in (1.52,2.85):self.box(x,DECK_Y+.12,z+a,.92,.16,.18,0x5a4633,1,PLANK)
        self.box(x,DECK_Y+.50,z+2.95,.55,.12,.34,0x7a6246,2,PLANK)
        for s in sides:self.cord((x+s*.5,DECK_Y+.45,z+2.2),(x+s*1.15,DECK_Y+.55,z+.55),.045,2)
    def ring_disc(self,x,y,z,r,col,N=10):
        for l in range(1,N-1):self.face([(x+r*cos(2*pi*t/N),y+r*sin(2*pi*t/N),z) for t in (0,l,l+1)],col,HOLE,1.,0,hint=(0,0,-1))
    def roof(self,x0,x1,z0,z1,y,rise,col=tile,mat=TILE,over=.42,kind='四坡',p=1.,lift=0.,ridge=None,cheek=None):
        """屋顶。kind：四坡、双坡、歇山。p：坡面弯不弯（大于 1 往下凹，小于 1 往外鼓，像折坡）。lift：檐角翘多高。cheek：山墙的颜色和料"""
        x0,x1,z0,z1=x0-over,x1+over,z0-over,z1+over;wide=x1-x0>=z1-z0;a,c=((x1-x0)/2,(z1-z0)/2) if wide else ((z1-z0)/2,(x1-x0)/2);cx,cz=(x0+x1)/2,(z0+z1)/2
        W=lambda s,h,t:(cx+s,y+h,cz+t) if wide else (cx+t,y+h,cz+s)
        cut={'四坡':1.,'双坡':0.,'歇山':.42}[kind];R=a-c*cut;S=hypot(c,rise);rise_=lambda k:rise*k**p;half=lambda k:max(R,a-c*k);n=9;m=6 if p!=1 or lift else 4
        up_=lambda u,k:lift*abs(u)**4*(1-k)**2;ks=[j/m for j in range(m+1)]
        for t in sides:
            self.mesh([[W((2*i/n-1)*half(k),rise_(k)+up_(2*i/n-1,k),t*c*(1-k)) for k in ks] for i in range(n+1)],col,mat,0,uv=lambda i,j,P:((2*i/n-1)*half(ks[j]),ks[j]*S),hint=up,crease=.8)
        kk=[k*cut for k in ks]
        for s in sides:
            if cut:self.mesh([[W(s*half(k),rise_(k)+up_(2*i/6-1,k),(2*i/6-1)*c*(1-k)) for k in kk] for i in range(7)],col,mat,0,uv=lambda i,j,P:((2*i/6-1)*c,kk[j]*S),hint=up,crease=.8)
            if cut<1:
                q=[cut+(1-cut)*j/4 for j in range(5)];e,d=cheek or (0xb9b0a0,PLASTER)
                self.mesh([[W(s*(R-.12-(over*.7 if not cut else 0)),rise_(cut)-.02 if g==0 else rise_(k)-.05,t) for g in (0,1)] for k,t in [(k,-c*(1-k)) for k in q]+[(k,c*(1-k)) for k in reversed(q[:-1])]],e,d,0,uv=lambda i,j,P:(i*.4,P[1]),hint=((s,0,0) if wide else (0,0,s)))
        edge=[W(-a,up_(1,0),-c),W(a,up_(1,0),-c),W(a,up_(1,0),c),W(-a,up_(1,0),c)]
        for i in range(4):
            A,B=edge[i],edge[(i+1)%4];n_=6 if lift else 1;L=[plus(A,mul(diff(B,A),k/n_)) for k in range(n_+1)];L=[(q[0],y+up_(2*k/n_-1,0),q[2]) for k,q in enumerate(L)]
            self.mesh([[plus(q,(0,-.12,0)),q] for q in L],tone(col,.55),PLANK,0,hint=(A[0]+B[0]-2*cx,0,A[2]+B[2]-2*cz))
        self.quad((x0,y-.10,z0),(x1,y-.10,z0),(x1,y-.10,z1),(x0,y-.10,z1),0x4a3a2c,PLANK,0,uv=lambda i,j,p:(p[0],p[2]),hint=(0,-1,0),step=2)
        r=ridge or (.12,tone(col,.92))
        self.tube([W(-R,rise+.02,0),W(R,rise+.02,0)],[r[0]]*2,r[1],0,MARBLE if mat==SLATE else mat,6)
        for s in sides:
            for t in sides:
                if cut:self.tube([W(s*half(k),rise_(k)+up_(1,k)+.02,t*c*(1-k)) for k in kk],[r[0]*.85]*len(kk),r[1],1,MARBLE if mat==SLATE else mat,6)
                if cut<1:self.tube([W(s*R,rise_(cut+(1-cut)*k/4)+.02,t*c*(1-cut-(1-cut)*k/4)) for k in range(5)],[r[0]*.8]*5,r[1],1,MARBLE if mat==SLATE else mat,6)
        return y+rise
    def hip(self,x0,x1,z0,z1,y,rise,col=tile,over=.42):return self.roof(x0,x1,z0,z1,y,rise,col,over=over)
    def window(self,x,y,z,w,h,face,bars=True,shut=None,frame=istria):
        """窗：石框、窗台、暗的里头。face 是朝外的方向 (nx,nz)"""
        nx,nz=face;tx,tz=-nz,nx;P=lambda u,v,d:(x+tx*u+nx*d,y+v,z+tz*u+nz*d)
        self.face([P(-w/2,0,.015),P(w/2,0,.015),P(w/2,h,.015),P(-w/2,h,.015)],0x161a1c,GLASS,1.,0,hint=(nx,0,nz))
        for a,b,c,d,D in ((-w/2-.13,w/2+.13,-.14,0,.16),(-w/2-.12,w/2+.12,h,h+.14,.12),(-w/2-.12,-w/2,0,h,.10),(w/2,w/2+.12,0,h,.10)):
            self.face([P(a,c,D),P(b,c,D),P(b,d,D),P(a,d,D)],frame,MARBLE,1.,1,hint=(nx,0,nz))
            for q,H in (([P(a,d,D),P(b,d,D),P(b,d,0),P(a,d,0)],up),([P(a,c,D),P(b,c,D),P(b,c,0),P(a,c,0)],(0,-1,0)),([P(a,c,D),P(a,d,D),P(a,d,0),P(a,c,0)],(-tx,0,-tz)),([P(b,c,D),P(b,d,D),P(b,d,0),P(b,c,0)],(tx,0,tz))):self.face(q,frame,MARBLE,.9,1,hint=H)
        if bars:
            for u in (-.25,0,.25):self.rod(P(u*w,0,.06),P(u*w,h,.06),.05,0x2b2a28,2,IRON,False)
        if shut:
            for s in sides:
                a=s*(w/2+.13);b=s*(w/2+.13+w*.52);self.face([P(a,.0,.13),P(b,.0,.19),P(b,h,.19),P(a,h,.13)],shut,PLANK,1.,1,hint=(nx,0,nz));
                for v in (.18,.5,.82):self.rod(P(a,h*v,.15),P(b,h*v,.21),.05,tone(shut,.7),2,round_=False)
    def arch(self,x0,x1,w,y0,spring,ytop,zf,zb,col=istria,mat=ASHLAR,back=0x15120f,bm=GLASS,n=12):
        """一开间带拱的墙：两边墙垛、拱上的墙、拱圈内壁、里头的底"""
        cx=(x0+x1)/2;r=w/2;arc=[(cx-r*cos(pi*i/n),spring+r*sin(pi*i/n)) for i in range(n+1)];U=lambda i,j,p:(p[0],p[1]);F=(0,0,-1)
        for a,b in ((x0,cx-r),(cx+r,x1)):
            if b-a>.02:self.quad((a,y0,zf),(b,y0,zf),(b,ytop,zf),(a,ytop,zf),col,mat,0,uv=U,hint=F,step=1.)
        self.mesh([[(x,y,zf),(x,(y+ytop)/2,zf),(x,ytop,zf)] for x,y in arc],col,mat,0,uv=U,hint=F)
        path=[(cx-r,y0),*arc,(cx+r,y0)];self.mesh([[(x,y,zf),(x,y,(zf+zb)/2),(x,y,zb)] for x,y in path],tone(col,.9),MARBLE,0,uv=lambda i,j,p:(i*.4,p[2]),hint=lambda p:(cx-p[0],spring-p[1] if p[1]>spring else 0,0),crease=.8)
        self.mesh([[(x,y0,zb),(x,(y0+y)/2,zb),(x,y,zb)] for x,y in arc],back,bm,0,uv=U,hint=F)
        # 拱圈的楔形石，一块块凸一点
        for i in range(n-1 if n%2 else n):
            a,b=pi*(i+.06)/n,pi*(i+.94)/n;R=r+(.46 if i%2 else .34);q=[(cx-k*cos(t),spring+k*sin(t),zf-.05) for k,t in ((r,a),(r,b),(R,b),(R,a))];self.face(q,tone(col,.93+.1*(i%3)/2),MARBLE,1.,1,hint=F);self.face([q[2],q[3],plus(q[3],(0,0,.05)),plus(q[2],(0,0,.05))],tone(col,.8),MARBLE,.9,2,hint=(-cos(a),sin(a),0))
    def lion(self,x,y,z,s,col=istria):
        """圣马可的飞狮：浅浮雕，左爪按着书"""
        P=lambda u,v,d=.06:(x+u*s,y+v*s,z-d);T=lambda path,r,t=1:self.tube([P(*q) for q in path],[k*s for k in r],col,t,MARBLE,7)
        T([(-.62,.10),(-.25,.16),(.20,.17),(.52,.26)],[.17,.20,.21,.18],0);T([(.44,.24),(.60,.40),(.70,.56),(.74,.68)],[.21,.29,.27,.12],0);T([(.70,.50,.16),(.88,.47,.16),(.95,.44,.14)],[.15,.11,.06])
        T([(.42,.10),(.60,-.12),(.78,-.16)],[.10,.07,.06]);T([(.30,.05),(.30,-.22),(.30,-.44),(.40,-.45)],[.11,.08,.06,.05]);T([(-.50,.05),(-.60,-.20),(-.50,-.44),(-.40,-.45)],[.14,.09,.06,.05]);T([(-.68,.06),(-.80,-.20),(-.78,-.44),(-.68,-.45)],[.13,.08,.06,.05])
        T([(-.76,.14),(-.98,.18),(-1.02,.46),(-.88,.60)],[.05,.04,.035,.06])
        for i in range(6):T([(.24,.26,.10),(.10-.13*i,.60+.03*i,.10),(-.08-.20*i,1.00-.115*i,.08)],[.09,.095,.03])
        self.block(x+.90*s,z-.05,.30*s,.10,y-.30*s,y+.0*s,tone(col,1.05),MARBLE,1)
def rocks(b,ring,rng,n=150,col=0x8f897b):
    """墙脚的碎石：大的压在水下，小的填缝，长着水草"""
    run=[0.]
    for i in range(len(ring)):run.append(run[-1]+hypot(ring[i][0]-ring[i-1][0],ring[i][1]-ring[i-1][1]))
    for k in range(n):
        t=(k+rng.random()*.8)/n*run[-1];i=next(j for j in range(len(ring)) if run[j+1]>=t);u=(t-run[i])/(run[i+1]-run[i]);a,c=ring[i-1],ring[i];o=b.outward(a,c);o=unit(o);d=rng.uniform(-.1,1.1)
        x=a[0]+(c[0]-a[0])*u+o[0]*d;z=a[1]+(c[1]-a[1])*u+o[2]*d
        if abs(x)<6.8 and z<-11:continue
        r=rng.uniform(.34,.92)*(1.2-.35*d);y=-.42*r-.22*d+rng.uniform(-.12,.14);w=[[rng.uniform(.76,1.18) for _ in range(6)] for _ in range(4)];ph=rng.random()*6
        lev=[(-.6,.80),(.05,1.05),(.50,.72),(.76,.22)]
        G=[[(x+r*m*w[q][l%6]*1.25*cos(2*pi*l/6+ph),y+r*h*(.8+.2*w[q][(l+q)%6]),z+r*m*w[q][l%6]*sin(2*pi*l/6+ph)) for l in range(7)] for q,(h,m) in enumerate(lev)]
        shade=tone(col,rng.uniform(.72,1.1));b.mesh(G,shade,ROCK,0 if r>.72 else 1,loop=True,hint=lambda p:(p[0]-x,.01,p[2]-z),crease=.62,core=lambda i,j,p:(x,y,z),uv=lambda i,j,p:(p[0]+p[2],p[1]));top=G[-1]
        for l in range(1,5):b.face([top[0],top[l],top[l+1]],shade,ROCK,1.,0 if r>.72 else 1,hint=up)
def edges(plan):return [(plan[i-1],plan[i]) for i in range(len(plan))]
def lerp(a,c,t):return a[0]+(c[0]-a[0])*t,a[1]+(c[1]-a[1])*t
class Fort(Works):
    """一座炮台：先 ground 再 breast、floor，然后摆房子、炮和人"""
    def ground(self,plan,col,mat,batter=.62,y1=5.42,curve=1.,toe=True,cordon=istria,stones=(120,0x8f897b),step=1.35):
        self.plan=plan;self.turn=1 if sum(a[0]*c[1]-c[0]*a[1] for a,c in edges(plan))>0 else -1;self.batter=batter;self.y1=y1;self.lip=cordon
        foot=self.foot=offset(plan,batter);self.girdle(foot,plan,-1.4,y1,col,mat,step,curve=curve);self.toe=foot
        if toe:
            t=self.toe=offset(plan,batter+.33);self.girdle(t,t,-1.4,.42,tone(col,.93),mat,2.4);self.girdle(t,offset(plan,batter-.06),.42,.60,col,MARBLE if mat!=RUBBLE else RUBBLE,2.4,1)
        if cordon:
            c=offset(plan,.10);self.tube([(x,y1+.10,z) for x,z in (*c,c[0])],[.17]*(len(c)+1),cordon,0,MARBLE,8,caps=False)
        if stones:rocks(self,self.toe,self.r,*stones)
    def floor(self,col,mat,inset=.4,y=DECK_Y):
        """甲板面：从正中往外一圈圈铺到墙里"""
        out=[];ring=offset(self.plan,-inset)
        for a,c in edges(ring):
            n=max(1,round(hypot(c[0]-a[0],c[1]-a[1])/1.4));out+=[lerp(a,c,k/n) for k in range(n)]
        out.append(out[0]);m=9;self.mesh([[(x*i/m,y,z*i/m) for x,z in out] for i in range(m+1)],col,mat,0,uv=lambda i,j,p:(p[0],p[2]),hint=up)
    def cuts(self,a,c,near=.62):
        """这条边上要留的炮口：(位置，半宽)"""
        L=hypot(c[0]-a[0],c[1]-a[1]);out=[]
        for x,_,z in MUZZLE:
            if abs(c[0]-a[0])<.3 or max(a[1],c[1])>-9.5:continue
            t=(x-a[0])/(c[0]-a[0])
            if -.001<=t<.999:out.append((t,near if abs(a[1]-c[1])<.6 else near+.33))
            elif 0<t*L+near and t<0:out.append((t,near+.33))
            elif t>1 and (t-1)*L<near:out.append((t,near+.33))
        return sorted(out),L
    def breast(self,skin,mat,cap=istria,top='草',y1=7.72,thick=1.75,merlon=None,capm=MARBLE,lawn_=lawn):
        """胸墙。top：草、石。merlon=(宽,空,高,样子)：薄墙上立垛子，样子是 方、尖、圆"""
        high=offset(self.plan,-.10);inner=offset(self.plan,-thick);b0=self.y1+.13 if self.lip else self.y1-.04;self.girdle(high,high,b0,H+.10,skin,mat,1.6,1)
        for i in range(len(high)):
            a,c,d,e=high[i-1],high[i],inner[i-1],inner[i];cuts,L=self.cuts(a,c);out=self.outward(a,c);along=(c[0]-a[0],0,c[1]-a[1])
            def P(t,k,y):
                p,q=lerp(a,c,t),lerp(d,e,t);return p[0]+(q[0]-p[0])*k,y,p[1]+(q[1]-p[1])*k
            at=[0.]
            for t,w in cuts:at+=[max(0,min(1,t-w/L)),max(0,min(1,t+w/L))]
            at.append(1.)
            for q in range(0,len(at),2):
                s,t=at[q],at[q+1]
                if (t-s)*L<.12:continue
                self.quad(P(s,0,H+.1),P(t,0,H+.1),P(t,.02,y1-.16),P(s,.02,y1-.16),skin,mat,0,hint=out,step=1.6);self.quad(P(s,1,H),P(t,1,H),P(t,1,y1+.05),P(s,1,y1+.05),skin,mat,0,hint=mul(out,-1),step=1.6)
                for u,g,at_ in ((s,-1,q>0),(t,1,q+2<len(at))):
                    if at_:self.quad(P(u,0,H-.05),P(u,1,H-.05),P(u,1,y1+.05),P(u,0,y1-.16),cap,capm,0,hint=mul(along,g),step=1.)
                k=.24 if top=='草' else 1.
                self.quad(P(s,-.06,y1),P(t,-.06,y1),P(t,k,y1+.05),P(s,k,y1+.05),cap,capm,0,uv=lambda i,j,p:(p[0],p[2]),hint=up,step=1.6);self.quad(P(s,-.06,y1-.17),P(t,-.06,y1-.17),P(t,-.06,y1),P(s,-.06,y1),cap,capm,0,hint=out,step=1.6)
                if top=='草':
                    n=max(2,round((t-s)*L/.8));self.mesh([[plus(P(s+(t-s)*u/n,k,y1+.05),(0,(.05 if k in(.24,1) else .17)+.06*sin(u*2.7+k*9),0)) for k in (.24,.45,.72,1)] for u in range(n+1)],lawn_,TURF,0,uv=lambda i,j,p:(p[0],p[2]),hint=up,crease=.2)
                if merlon:
                    w,gap,h,look=merlon;n=max(1,round((t-s)*L/(w+gap)))
                    for j in range(n):
                        m=s+(t-s)*(j+.5)/n;r=min(w,(t-s)*L*.8)*.5/L;prof={'方':[(-1,0),(-1,1),(1,1),(1,0)],'尖':[(-1,0),(-1,.62),(0,1.12),(1,.62),(1,0)],'圆':[(-1,0),(-1,.55),(-.72,.86),(-.3,1.03),(.3,1.03),(.72,.86),(1,.55),(1,0)]}[look]
                        o,i_=[[P(m+u*r,k,y1+v*h) for u,v in prof] for k in (.02,.98)]
                        self.mesh([[(q[0],y1-.02,q[2]),q] for q in o],skin,mat,0,uv=lambda i,j,p:(i*.4,p[1]),hint=out);self.mesh([[(q[0],y1-.02,q[2]),q] for q in i_],skin,mat,1,uv=lambda i,j,p:(i*.4,p[1]),hint=mul(out,-1))
                        for x,y_,z,g in zip(o,o[1:],i_,i_[1:]):self.face([x,y_,g,z],cap if look=='方' else tone(skin,1.04),capm if look=='方' else mat,1.,0,hint=plus(up,mul(diff(y_,x),0)))
            for t,w in cuts:
                u,v=max(0,t-w/L),min(1,t+w/L)
                if v>u:self.quad(P(u,-.02,H+.02),P(v,-.02,H+.02),P(v,1,H+.10),P(u,1,H+.10),cap,capm,0,uv=lambda i,j,p:(p[0],p[2]),hint=up,step=1.);self.quad(P(u,-.02,H-.35),P(v,-.02,H-.35),P(v,-.02,H+.02),P(u,-.02,H+.02),cap,capm,0,hint=out,step=1.)
    def on_wall(self,a,c,t,y):
        """斜墙面上的一点和朝外方向"""
        o=unit(self.outward(a,c));k=self.batter*(1-(y+1.4)/(self.y1+1.4));x,z=lerp(a,c,t);return x+o[0]*k,z+o[2]*k,(o[0],o[2])
    def port(self,x,z,n,y=1.02,w=1.25,h=.72,col=istria,gun=True):
        """贴水的低炮眼：扁拱，里头黑洞洞探出一截炮口"""
        tx,tz=-n[1],n[0];P=lambda u,v,d:(x+tx*u+n[0]*d,y+v,z+tz*u+n[1]*d);arc=[(-w/2,0),(-w/2,h*.5)]+[(-w/2*cos(pi*k/6),h*.5+h*.5*sin(pi*k/6)) for k in range(1,6)]+[(w/2,h*.5),(w/2,0)];mid=(0,h*.45);O=(n[0],0,n[1])
        for a,c in zip(arc,arc[1:]+arc[:1]):self.face([P(*mid,.10),P(*a,.10),P(*c,.10)],0x0b0a09,HOLE,1.,0,hint=O)
        for k in range(len(arc)-1):
            a,c=arc[k],arc[k+1];g=lambda q:(q[0]*1.42,q[1]*1.46+(.0 if q[1]>0 else -.02));self.face([P(*a,.20),P(*c,.20),P(*g(c),.20),P(*g(a),.20)],tone(col,.95+.08*(k%2)),MARBLE,1.,0,hint=O)
            self.face([P(*a,.20),P(*c,.20),P(*c,.02),P(*a,.02)],tone(col,.7),MARBLE,.7,1,hint=(0,-1,0) if k not in(0,len(arc)-2) else mul((tx,0,tz),1 if k==0 else -1));self.face([P(*g(a),.20),P(*g(c),.20),P(*g(c),-.05),P(*g(a),-.05)],tone(col,.9),MARBLE,.9,1,hint=(tx*(a[0]+c[0]),1,tz*(a[0]+c[0])))
        for q,D in (([P(-w*.8,0,.34),P(w*.8,0,.34),P(w*.8,0,0),P(-w*.8,0,0)],up),([P(-w*.8,-.16,.34),P(w*.8,-.16,.34),P(w*.8,0,.34),P(-w*.8,0,.34)],O),([P(-w*.8,-.16,.34),P(w*.8,-.16,.34),P(w*.8,-.16,0),P(-w*.8,-.16,0)],(0,-1,0))):self.face(q,col,MARBLE,1.,1,hint=D)
        if gun:self.tube([P(0,.33,.0),P(0,.33,.30),P(0,.33,.36),P(0,.33,.42)],[.15,.14,.18,.17],0x2c2a27,1,IRON,9)
    def ports(self,every=3.4,skip=7.,**k):
        """沿墙脚一排低炮眼，正中 skip 米内让给门"""
        for a,c in edges(self.plan):
            L=hypot(c[0]-a[0],c[1]-a[1]);n=int(L/every)
            for j in range(n):
                x,z,o=self.on_wall(a,c,(j+.5)/n,1.2)
                if z>7 or (abs(x)<skip and z<0):continue
                self.port(x,z,o,**k)
    def house(self,x0,x1,z0,z1,h,rise,wall,mat,shut=None,roof=(tile,TILE,'四坡'),frame=istria,plinth=istria,door=0x5a4532,every=1.9,back=True,win=(.68,.98),p=1.,lift=0.,over=.42,y=DECK_Y,cornice=True,ends=True):
        self.slab(x0,x1,y-.05,y+h,z0,z1,wall,mat,0,1.3)
        if plinth:self.slab(x0-.06,x1+.06,y-.05,y+.45,z0-.06,z1+.06,plinth,MARBLE,0,2.4)
        if cornice:self.slab(x0-.10,x1+.10,y+h-.16,y+h+.02,z0-.10,z1+.10,frame,MARBLE,1,3.)
        if roof:self.roof(x0,x1,z0,z1,y+h,rise,roof[0],roof[1],over,roof[2],p,lift,cheek=(wall,mat))
        else:
            for a,c,d,e in ((x0,x1,z0,z0+.28),(x0,x1,z1-.28,z1),(x0,x0+.28,z0,z1),(x1-.28,x1,z0,z1)):self.slab(a,c,y+h,y+h+rise,d,e,wall,mat,0,1.6)
        n=max(1,round((x1-x0)/every))
        for i in range(n):
            u=x0+(x1-x0)*(i+.5)/n
            if i==n//2:self.window(u,y+.02,z0-.012,.95,min(1.95,h-.3),(0,-1),bars=False,frame=frame);self.box(u,y+.04,z0-.03,.90,min(1.88,h-.36),.09,door,0,PLANK)
            elif win:self.window(u,y+min(1.02,h*.4),z0,*win,(0,-1),shut=shut,frame=frame)
        if win and ends:
            for s,X in ((-1,x0),(1,x1)):
                for q in (.3,.7):self.window(X,y+min(1.02,h*.4),z0+(z1-z0)*q,*win,(s,0),shut=shut,frame=frame)
    def chimney(self,x,z,y0,y1,col=brick,mat=BRICK,cap=istria,pot=None):
        self.box(x,y0,z,.55,y1-y0,.7,col,0,mat);self.box(x,y1,z,.72,.12,.86,cap,1,MARBLE)
        if pot:self.tube([(x,y1+.1,z),(x,y1+.35,z),(x,y1+.62,z)],[.16,.19,.30],pot,1,PLASTER,8)
    def turret(self,x,z,y0,y1,r0,r1,col,mat,rows=4,N=20):
        """圆塔身，下粗上细"""
        self.ring(x,y0,z,1.,1.,[((y1-y0)*k/rows,r0+(r1-r0)*k/rows) for k in range(rows+1)],[col],0,N,mat)
    def crown(self,x,z,y,r,col,mat,n=10,h=.75,look='方',cap=None):
        """圆塔顶的一圈垛子"""
        self.ring(x,y-.32,z,r,r,[(0,1.0),(.14,1.07),(.32,1.07)],[cap or col],0,20,MARBLE,sharp=True)
        for i in range(n):
            for t in range(2):
                a,b=2*pi*(i+.18+.32*t)/n,2*pi*(i+.18+.32*(t+1))/n;top=h if look=='方' else h*(1.1 if True else 1)
                P=lambda g,k,v:(x+k*cos(g),y+v,z+k*sin(g));va,vb=(top,top) if look=='方' else ((h*.6,h*1.1) if t==0 else (h*1.1,h*.6));R,q=r*1.05,r*1.05-.38
                self.face([P(a,R,0),P(b,R,0),P(b,R,vb),P(a,R,va)],col,mat,1.,0,hint=(cos(a),0,sin(a)));self.face([P(a,q,0),P(b,q,0),P(b,q,vb),P(a,q,va)],col,mat,.9,0,hint=(-cos(a),0,-sin(a)));self.face([P(a,R,va),P(b,R,vb),P(b,q,vb),P(a,q,va)],cap or col,mat,1.,0,hint=up)
                if t==0:self.face([P(a,R,0),P(a,q,0),P(a,q,va),P(a,R,va)],col,mat,.9,0,hint=(sin(a),0,-cos(a)))
                else:self.face([P(b,R,0),P(b,q,0),P(b,q,vb),P(b,R,vb)],col,mat,.9,0,hint=(-sin(b),0,cos(b)))
    def dome(self,x,z,y,r,col,mat=MARBLE,drum=.5,finial=0xb0924e,shape=1.,N=18):
        self.ring(x,y,z,r,r,[(0,1),(drum,1),(drum+.02,1.05),(drum+.14,1.05)],[tone(col,.95)],0,N,mat,sharp=True)
        L=[(drum+.12+r*shape*sin(k*pi/14),cos(k*pi/14)) for k in range(7)]+[(drum+.12+r*shape,.03)];self.ring(x,y,z,r,r,L,[col],0,N,mat)
        t=y+drum+.12+r*shape;self.tube([(x,t-.05,z),(x,t+.55,z)],[.05,.03],finial,1,IRON,6);self.ring(x,t+.1,z,.12,.12,[(0,.4),(.12,1),(.24,.3)],[finial],1,8,MARBLE);return t+.6
    def sentry(self,x,z,col=istria,mat=MARBLE,body=None,top='圆',roofc=None,y=5.72):
        """角上挑出去的圆哨亭"""
        self.ring(x,y-1.5,z,1.,1.,[(0,.18),(.5,.42),(1.05,.80),(1.25,.92),(1.40,1.0),(1.55,.90)],[col],0,14,MARBLE);self.ring(x,y,z,.86,.86,[(0,1),(2.35,1)],[body[0] if body else col],0,14,body[1] if body else ASHLAR)
        L=[(0,.95),(.10,1.06),(.20,1.06),(.24,.92),(.52,.80),(.80,.55),(1.0,.22),(1.12,.12),(1.30,.17),(1.42,.05)] if top=='圆' else [(0,.95),(.10,1.12),(.18,1.12),(1.5,.06),(1.7,.08),(1.8,.02)]
        self.ring(x,y+2.33,z,1.,1.,L,[col,col,col,tone(roofc or col,.9)],0,14,mat if top=='圆' else SLATE,sharp=top!='圆')
        base=atan2(z,x) if abs(z)>1 else 0
        for d in (-.83,0,.83):
            a=base+d;c,q=cos(a),sin(a);u=(-q,0,c);o=(x+.875*c,y+1.28,z+.875*q);self.face([plus(o,plus(mul(u,k*.11),(0,h,0))) for k,h in ((-1,0),(1,0),(1,.72),(-1,.72))],0x0b0a09,HOLE,1.,1,hint=(c,0,q))
    def gate(self,col=istria,mat=ASHLAR,Z=-12.3,w=2.3,wide=4.2,top=5.3,spring=2.8,pediment=False,door=0x4b3a2b,steps=True,back=PLANK,blocks=True):
        """临水的一座门：一个拱，两边墙垛，上头檐板或三角楣"""
        self.arch(-wide/2-.0,wide/2,w,-1.4,spring,top,Z,Z+.8,col,mat,door,back)
        for s in sides:self.quad((s*wide/2,-1.4,Z),(s*wide/2,-1.4,-10.7),(s*wide/2,top,-10.7),(s*wide/2,top,Z),col,mat,0,uv=lambda i,j,p:(p[2],p[1]),hint=(s,0,0),step=1.)
        self.slab(-wide/2-.18,wide/2+.18,top,top+.28,Z-.20,-10.7,col,MARBLE,0,2.)
        if pediment:
            self.quad((-wide/2-.25,top+.28,Z-.16),(wide/2+.25,top+.28,Z-.16),(0,top+1.35,Z-.16),(0,top+1.35,Z-.16),col,MARBLE,0,hint=(0,0,-1),step=1.2)
            for s in sides:self.quad((s*(wide/2+.35),top+.24,Z-.28),(0,top+1.45,Z-.28),(0,top+1.45,-10.9),(s*(wide/2+.35),top+.24,-10.9),col,MARBLE,0,uv=lambda i,j,p:(p[0],p[2]),hint=(s*.3,1,0),step=1.4)
        if blocks:
            for u in (-.6,0,.6):self.rod((u,-.1,Z+.76),(u,spring+w/2-.2-abs(u)*.5,Z+.76),.06,0x2b2a28,1,IRON,False)
            for v in (.9,1.9,2.9):self.rod((-w*.48,v,Z+.74),(w*.48,v,Z+.74),.10,0x2b2a28,1,IRON,False)
        if steps:
            for k in range(4):self.slab(-w*.9-.2*k,w*.9+.2*k,-1.4,.62-.24*k,Z-.42*(k+1),Z+.1,tone(col,.92-.05*k),MARBLE,0,2.)
    def piles(self,x=7.9,z=-14.6,h=3.1,rope_=True):
        """门两边拴船的木桩"""
        for s in sides:
            for k in range(3):a=k*2*pi/3;self.tube([(s*x+.30*cos(a),-1.6,z+.30*sin(a)),(s*x+.09*cos(a),h+.35*(k==0),z+.09*sin(a))],[.15,.125],0x5c4a39,0,SPAR,8)
            if rope_:
                for y in (h-.9,h-.78,h-.66):self.ring_line((s*x,y,z),(0,1,0),.25,1,.09,0x3a332c)
    def battery(self,coat,hats=('帽','巾','帽','红帽','巾','帽'),crew=(0x6b3a34,0x6b3a34,0x8c7f68),gun=0x3a3833,skin=0xa87552,legs=0x3c3330,sled=False,look=None,arms=True):
        """六门炮，连炮弹、火药桶、通条、缆绳和人。look：塔顶哨兵站哪儿"""
        r=self.r
        for i,m in enumerate(MUZZLE):
            self.gun(m,col=gun);X=m[0]
            if i%2==0:self.shot(X+1.55,H,-8.9,3)
            else:self.barrel(X-1.45,H,-8.7,.25);self.barrel(X-1.5,H,-8.05,.25)
            self.tube([(X+1.05,H+.62,-9.7),(X+1.05,H+.62,-6.9)],[.03,.03],0x7c6a4e,2,OAR,5);self.tube([(X+1.05,H+.62,-9.95),(X+1.05,H+.62,-9.65)],[.10,.10],0x6d665a,2,SACK,7)
            for z in (-9.3,-7.3):self.rod((X+1.05,H,z),(X+1.05,H+.60,z),.07,0x5a4633,2,round_=False)
            self.coil(X-1.0,H,-9.2,.22)
        y=H+.02;k=dict(skin=skin,legs=legs)
        self.man(-1.3,y,-8.9,crew[0],hats[1],turn=-1.57,**k);self.man(3.6,y,-9.0,crew[1],hats[4],turn=-1.9,**k);self.man(8.8,y,-9.3,coat,hats[0],turn=-1.4,**k);self.man(-6.1,y,-9.2,crew[2],hats[3],turn=-1.2,**k);self.man(-3.0,y,-5.9,tone(crew[2],.8),hats[1],turn=1.6,**k);self.man(1.2,y,-3.4,coat,hats[0],turn=-2.2,**k)
        post=[(15.2,y,-11.4),(-15.0,y,-11.2)]+([look] if look else [])
        for x,Y,z in post:
            self.man(x,Y,z,coat,hats[5],turn=-1.4,**k)
            if arms:self.tube([(x+.3,Y,z-.2),(x+.36,Y+1.62,z-.16)],[.028,.018],0x3a2f27,2,OAR,5)
    def clutter(self,kinds='箱袋桶篮'):
        """平台上的零碎"""
        for x,z,q in ((5.4,-3.2,'箱'),(6.3,-3.4,'箱'),(5.8,-2.4,'袋'),(-8.2,-3.,'桶'),(-7.6,-2.6,'桶'),(-8.0,-2.2,'桶'),(12.8,-3.5,'篮'),(13.9,-3.1,'篮'),(13.3,-2.1,'篮')):
            if q not in kinds:continue
            if q=='箱':self.crate(x,H,z,.8,.62,.62)
            elif q=='袋':self.sack(x,H,z);self.sack(x+.3,H,z+.45);self.sack(x+.1,H+.32,z+.2)
            elif q=='桶':self.barrel(x,H,z,.3)
            else:self.ring(x,H,z,.46,.46,[(0,.92),(.3,1),(.7,.96),(1.0,1.02)],[0x8a7450],1,10,CANE);self.ring(x,H+.95,z,.40,.40,[(0,1),(.12,.6)],[0x6c5b43],1,8,TURF)          # 装土的柳条筐
    def well(self,x=-3.9,z=-4.6,col=istria):
        self.ring(x,H,z,.95,.95,[(0,1.05),(.18,1.05),(.22,.88),(.85,.96),(.95,1.05),(1.05,1.05)],[col],0,12,MARBLE);self.ring(x,H+1.06,z,.78,.78,[(0,1),(.005,.99)],[0x0c0c0b],0,12,HOLE)
        for a,c in (((-.85,1),(-.85,2.5)),((.85,1),(.85,2.5)),((-.85,2.5),(.85,2.5))):self.rod((x+a[0],H+a[1],z),(x+c[0],H+c[1],z),.08,0x2f2d2b,1,IRON)
    def palisade(self,run,y0,y1,col=0x6b563f,step=.34):
        """一排削尖的木桩"""
        for a,c in zip(run,run[1:]):
            n=max(1,round(hypot(c[0]-a[0],c[1]-a[1])/step))
            for k in range(n):
                x,z=lerp(a,c,k/n);h=y1+self.r.uniform(-.14,.14);t=tone(col,self.r.uniform(.78,1.12));self.tube([(x,y0,z),(x,h-.28,z),(x,h,z)],[.155,.15,.02],t,0,SPAR,5,caps=False)
