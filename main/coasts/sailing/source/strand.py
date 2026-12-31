"""Offline coastal joinery. All coordinates shore-local, x along the beach,
y vertical, z inland. The original lots remain the terrain and collision survey.
Each location is one stream ordered by visibility tier, shared by all views."""
from math import cos,sin,pi,hypot,sqrt,ceil
from random import Random
import struct
from pathlib import Path
from streets import HOUSE
from sites import SITES
from buildkit import store
ASSETS=Path(__file__).resolve().parents[1]/'assets'
PALM,MAT,TIMBER,STONE,SOD,LEAF=range(6)
WICKER=0xac8758;POLE=0x795538;BARK=0x553822;CORD=0xcfac74;REED=0xb28b53;WOOD=0x956a41
vertex=struct.Struct('<3f2e3bB4B4e')
def diff(a,b):return a[0]-b[0],a[1]-b[1],a[2]-b[2]
def plus(a,b):return a[0]+b[0],a[1]+b[1],a[2]+b[2]
def mul(a,t):return a[0]*t,a[1]*t,a[2]*t
def unit(a):return mul(a,1/max(1.e-7,hypot(*a)))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def tone(rgb,m):
    return sum(min(255,max(0,round(((rgb>>j)&255)*m)))<<j for j in (16,8,0))
class Site:
    def __init__(self,site,row):
        self.site=site
        self.bands=[bytearray() for _ in range(3)]
        self.lookup={}
        self.points=bytearray()
        self.r=Random(1700169+site*151)
        self.row=row
        self.origin(0,0,0)
    def soil(self,x,z):
        # Same continuous construction datum as districts.contour.
        _,_,start,k,_,_,rise,*rest=self.row
        amp,centre,_,_=terrain[self.site]
        v=z-start-k*x*x
        ease=lambda t:(lambda u:u*u*(3-2*u))(max(0,min(t,1)))
        return 1.54+max(0,v)*rise+min(1,max(0,(v-5)/23))*min(1,rise*11)*(.94*sin(x*.059+v*.07)+.51*cos(v*.184-x*.029))+amp*ease((v-6)/67)*ease(1-abs(x-centre)/60)
    def origin(self,x,y,z,a=0):
        self.x,self.y,self.z=x,y,z
        self.c,self.s=cos(a),sin(a)
        self.shift=self.r.random()*3.9
    def floor(self,x,z):
        return self.soil(self.x+x*self.c-z*self.s,self.z+x*self.s+z*self.c)-self.y
    def face(self,pts,color,mat=TIMBER,ao=1.,tier=0,uv=None,hint=None,collapse=None,normals=None):
        p0,p1,p2=pts[:3]
        e=diff(p1,p0);d=diff(pts[-1],p0)
        n=unit(cross(e,d))
        if hypot(*n)<.98:return
        if hint and sum(x*y for x,y in zip(n,hint))<0:n=mul(n,-1)
        c,s=self.c,self.s
        turned=lambda n:(round(127*(n[0]*c-n[2]*s)),round(127*n[1]),round(127*(n[0]*s+n[2]*c)))
        flat=turned(n);round_=[turned(v) for v in normals] if normals else [flat]*len(pts)
        if uv is None:
            u=hypot(*e);v=hypot(*d)
            uv=((0,0),(u,0),(u,v),(0,v))
        if isinstance(ao,(float,int)):ao=(ao,)*4
        cr,cg,cb=color>>16,(color>>8)&255,color&255
        values=[]
        if collapse is None:
            mid=mul(tuple(map(sum,zip(*pts))),1/len(pts))
            collapse=[mid]*len(pts)
        for (x,y,z),(u,v),a,target,N in zip(pts,uv,ao,collapse,round_):
            dx,dy,dz=diff(target,(x,y,z)) if tier else (0,0,0)
            raw=vertex.pack(self.x+x*c-z*s,self.y+y,self.z+x*s+z*c,u+self.shift,v,*N,mat,cr,cg,cb,min(255,round(255*a)),dx*c-dz*s,dy,dx*s+dz*c,tier)
            index=self.lookup.get(raw)
            if index is None:
                index=len(self.lookup)
                assert index<65535,self.site
                self.lookup[raw]=index;self.points.extend(raw)
            values.append(index)
        out=self.bands[tier]
        out.extend(struct.pack('<3H',*values[:3]))
        if len(values)==4:out.extend(struct.pack('<3H',values[0],values[2],values[3]))
    def pole(self,A,B,w,col=POLE,tier=1,depth=None,mat=TIMBER):
        # Straight grain runs along the member, including diagonal braces.
        D=diff(B,A);v=unit(D)
        a=unit(cross(v,(0,0,1) if abs(v[2])<.93 else (1,0,0)))
        b=cross(a,v)
        a=mul(a,w*.5);b=mul(b,(depth or w)*.5)
        ring=[plus(mul(a,x),mul(b,z)) for x,z in [(-1,-1),(1,-1),(1,1),(-1,1)]]
        for j,o in enumerate(ring):
            p=ring[(j+1)%4]
            self.face([plus(A,o),plus(A,p),plus(B,p),plus(B,o)],col,mat,(.81,.81,.98,.98),tier,hint=plus(o,p),collapse=(A,A,B,B))
        if w>.23:
            self.face([plus(B,u) for u in ring],col,mat,.87,tier,hint=v)
            self.face([plus(A,u) for u in ring],col,mat,.62,tier,hint=mul(v,-1))
    def block(self,x,z,w,d,y,cap,col,mat=STONE,tier=0):
        ring=[(x+u*w*.5,z+v*d*.5) for u,v in [(-1,-1),(1,-1),(1,1),(-1,1)]]
        for i,(u,v) in enumerate(ring):
            X,Z=ring[(i+1)%4]
            self.face([(u,y,v),(X,y,Z),(X,cap,Z),(u,cap,v)],col,mat,(.42,.42,.87,.87),tier,hint=(u+X-2*x,0,v+Z-2*z))
        self.face([(u,cap,v) for u,v in ring],col,mat,.75,tier,hint=(0,1,0))
    def footing(self,w,d,col):
        self.block(0,0,w,d,-1.58,.11,col)
        for i in range(max(3,int(w/1.43))):
            step=w/int(w/1.43)
            x=-.5*w+step*(i+.5)
            self.block(x,-d*.5,step*.94,.48,self.floor(x,-d*.5)-.49,self.r.uniform(.11,.31),tone(col,self.r.uniform(.72,1.13)),tier=2)
    def palmroof(self,w,d,eave,rise,color,roundness):
        # Rounded hips share the same ridge, but the eave varies at each bundle.
        r=self.r
        length=w*.5+.66;depth=d*.5+.82
        spine=max(.56,length-depth*(.51+.36*roundness))
        bow=r.uniform(-.29,.24)
        def edge(end,side,t):
            u=abs(t)
            up=rise*(1-u)+eave-.31*sin(u*pi)+bow*(.31-end*end)
            return end*(spine+(length-spine)*u),up,side*depth*t
        # The two long faces are broken into strips with staggered ends.
        for side in (-1,1):
            N=max(9,round(w*.94))
            lines=[]
            for j in range(N+1):
                u=2*j/N-1
                l=[]
                for t in (0,.45,.8,1):
                    x,h,z=edge(u,side,t)
                    l.append((x,h+(r.uniform(-.105,.105) if t==1 and j not in (0,N) else 0),z))
                lines.append(l)
            for j in range(N):
                for k in range(3):
                    A,B=lines[j],lines[j+1]
                    pts=[A[k],B[k],B[k+1],A[k+1]]
                    uv=[(x,h*.945) for x,h,z in pts]
                    self.face(pts,tone(color,r.uniform(.93,1.065)),PALM,(1,1,.94,.88),0,uv,(0,1,side))
                a,b=lines[j][-1],lines[j+1][-1]
                self.face([a,b,plus(b,(0,-.31,0)),plus(a,(0,-.31,0))],color,PALM,(.77,.77,.34,.34),0,hint=(0,0,side))
                # Staggered fibrous tips are only submitted on final approach.
                for m in range(3):
                    t=(m+.13)/3
                    p=plus(a,mul(diff(b,a),t));q=plus(a,mul(diff(b,a),t+.24))
                    v=(0,-r.uniform(.29,.52),side*.053)
                    self.face([p,q,plus(q,v),plus(p,v)],tone(color,r.uniform(.68,1.04)),PALM,(.87,.87,.44,.44),2,hint=(0,0,side))
            self.pole((-length,eave-.23,side*(depth-.21)),(length,eave-.23,side*(depth-.21)),.26,BARK,1)
        for end in (-1,1):
            for j in range(8):
                def pt(i,t):
                    a=pi*(i/8-.5)
                    x,h,z=edge(end,sin(a),t)
                    return x+end*.48*roundness*t*cos(a),h+.16*roundness*t*cos(a),z
                for k,(lo,hi) in enumerate(((0,.45),(.45,.8),(.8,1))):
                    pts=[pt(j,lo),pt(j,hi),pt(j+1,hi)]
                    if k:pts.append(pt(j+1,lo))
                    self.face(pts,color,PALM,.91,0,[(z,y) for x,y,z in pts],(end,1,0))
                a,b=pt(j,1),pt(j+1,1)
                self.face([a,b,plus(b,(0,-.34,0)),plus(a,(0,-.34,0))],color,PALM,.55,0,hint=(end,0,0))
        # Keep an actual underside over open spaces; the edge bears on a plate.
        self.block(0,0,length*1.98,depth*1.99,eave-.29,eave-.24,BARK,TIMBER)
        self.face([(-length,eave-.29,-depth),(-length,eave-.29,depth),(length,eave-.29,depth),(length,eave-.29,-depth)],BARK,TIMBER,.39,0,hint=(0,-1,0))
        y=eave+rise-.69*bow
        self.pole((-spine-.17,y,0),(spine+.17,y,0),.43,tone(color,.87),1,.46,PALM)
        for j in range(-int(spine),int(spine)+1,2):
            self.pole((j,y+.19,-.23),(j,y+.19,.23),.093,CORD,2)
    def house(self,p,variant):
        x,z,w,d,f,h,roof,a,wall,cap,seed,tag=p
        r=self.r;site=self.site
        tropical=site in (98,108,117)
        self.origin(x,f,z,a)
        h=max(1.67,h)+(.31 if tropical else .17)
        d*=.86 if tropical else .91
        w*=.91 if tropical else .935
        isWood=(tag>>8)&255==21
        mat=TIMBER if isWood else MAT
        earth=0x887661 if site!=105 else 0x5e6150
        self.footing(w+.33,d+.26,earth)
        openwork=(site==108 or site==98 or site==117) and variant%3!=1
        deck=.13;front=-d*.5
        # Screens are pushed into the room. Gaps between them are real openings.
        bays=max(3,int(w/2.47+.45))
        door=(seed>>4)%(bays-2)+1
        if openwork and site==108:door=1 if variant%2 else bays-2
        xs=[w*(i/bays-.5) for i in range(bays+1)]
        # A shadowed interior, rear wall and central ridge supports.
        self.face([(xs[0],0,d*.495),(xs[-1],0,d*.495),(xs[-1],h,d*.495),(xs[0],h,d*.495)],tone(wall,.67),mat,(.42,.42,.28,.28),0,hint=(0,0,1))
        for sign in (-1,1):
            u=sign*w*.5
            self.face([(u,deck,front),(u,deck,-front),(u,h,-front),(u,h,front)],wall,mat,(.72,.71,.33,.39),0,hint=(sign,0,0))
            self.pole((u,deck,-front),(u,h,-front),.22,POLE,0)
            self.pole((u,deck+.07,front),(u,h-.16,-front),.13,WOOD,2)
        for j,u in enumerate(xs):
            self.pole((u,.07,front),(u,h+.15,front),.23 if tropical else .18,BARK,0)
            self.pole((u,h-.54,front),(u,h-.03,front-.65),.134,POLE,1)
            if j<bays:
                L,R=u+.057,xs[j+1]-.057;at=front+.24
                occupied=j not in (door,door+1) if openwork else j!=door
                if occupied:
                    # Reed blinds hang at unequal heights in each bay.
                    high=h-.18
                    low=deck if isWood or not openwork else r.uniform(.31,1.27)
                    pigment=tone(wall,r.uniform(.82,1.2))
                    if (seed+j)%4==0 and bays>3 and not openwork:
                        high=h*.55
                        self.pole((L,high,at-.08),(R,high,at-.08),.15,WOOD)
                    self.face([(L,low,at),(R,low,at),(R,high,at),(L,high,at)],pigment,mat,(.78,.84,.39,.4),0,hint=(0,0,-1))
                    if low>deck+.13 or high<h*.65 or not isWood:
                        self.pole((L,low+.09,at-.12),(R,low+.09,at-.12),.138,POLE)
                    if not isWood:
                        for t in (.25,.5,.75):
                            b=L+(R-L)*t
                            self.pole((b,low,at-.08),(b,high,at-.08),.068,tone(BARK,1.23),2)
                else:
                    self.pole((L,h-.45,front),(R,h-.45,front),.26,WICKER)
                    if openwork:
                        for k in range(3):
                            b=R-.05-k*.17
                            self.pole((b,.2,at),(b,h-.42,at),.078,WOOD,2)
            self.pole((u,h-.43,front),(u,h-.26,front),.29,CORD,2)
        self.pole((-w*.53,h-.19,front),(w*.53,h-.19,front),.2,WOOD,0)
        mid=(xs[door]+xs[door+1])*.5
        self.block(mid,front-.31,2.22,.72,self.floor(mid,front-.73)-.68,.11,0x8b765e,STONE,1)
        self.block(mid,front-.94,2.63,.58,self.floor(mid,front-1.1)-.84,-.08,0x90806c,STONE,1)
        if isWood or site in (115,120):
            # A framed gable with a shaded attic, a sod or shingle covering.
            ridge=roof+h
            for sign in (-1,1):
                side=sign*(d*.5+.75)
                self.face([(-w*.51,h-.06,side),(w*.51,h-.06,side),(0,ridge,side)],tone(wall,.72),mat,.84,0,hint=(0,0,sign))
                self.pole((-w*.56,h-.1,side),(w*.56,h-.1,side),.31,BARK,0)
                self.pole((0,h-.16,side),(0,ridge+.14,side),.23,BARK,1)
                for t in (-1,1):
                    self.pole((t*w*.32,h,side),(0,ridge*.91,side),.19,WOOD,1)
                rm=SOD if site in (105,112) else TIMBER if isWood else PALM
                lim=d*.5+.95
                for j in range(4):
                    x1,x2=sign*w*.56*j/4,sign*w*.56*(j+1)/4
                    y1=ridge-roof*j/4;y2=ridge-roof*(j+1)/4
                    self.face([(x1,y1,-lim),(x1,y1,lim),(x2,y2,lim),(x2,y2,-lim)],tone(cap,r.uniform(.89,1.12)),rm,.98,0,hint=(sign,1,0))
                self.pole((0,ridge,-lim),(w*.56*sign,h,-lim),.26,WOOD,0)
                self.pole((w*.56*sign,h,-lim),(w*.56*sign,h,lim),.29,BARK,0)
            self.pole((0,ridge,-lim-.27),(0,ridge,lim+.21),.29,BARK,1)
        else:
            self.palmroof(w,d,h,roof*r.uniform(.85,1.16),tone(cap,r.uniform(.81,1.07)),1 if site==108 else .3)
    def vessel(self,x,z,length,a,outrigger=False,inside=False):
        # Build a hollow hull around a swept keel with rising ends.
        self.origin(x,self.soil(x,z),z,a)
        beam=length*(.069 if outrigger else .081)
        def point(u,side,k):
            b=beam*max(.016,(1-u*u))**.69
            floor=.12+.44*u*u
            return (u*length*.5,floor+beam*(.28+.73*u**4)*k+.36*k,b*side*(.16+.84*k))
        for i in range(12):
            a1,a2=i/6-1,(i+1)/6-1
            for side in (-1,1):
                for j in range(2):
                    l,h=j*.5,(j+1)*.5
                    self.face([point(a1,side,l),point(a2,side,l),point(a2,side,h),point(a1,side,h)],POLE if j else BARK,TIMBER,.82,0,hint=(0,-1,side))
                self.pole(point(a1,side,1),point(a2,side,1),.132,0xb77743,1)
            self.face([point(a1,-1,.21),point(a2,-1,.21),point(a2,1,.21),point(a1,1,.21)],BARK,TIMBER,.49,1,hint=(0,1,0))
        for u in (-.52,0,.52):
            self.pole(point(u,-1,.84),point(u,1,.84),.19,WOOD)
        for u in (-.27,.31):
            X=u*length
            self.pole((X,self.floor(X,0)-.53,0),(X,.32,0),.46,BARK,0,beam*2.32)
        if outrigger:
            for u in (-.2,.16):
                self.pole((u*length,.81,.54),(u*length,.69,-2.02),.15,WOOD)
                self.pole((u*length,.69,-2.),(u*length,.24,-2.),.16,BARK)
            self.pole((-.36*length,.29,-2.),(.34*length,.29,-2.),.37,POLE)
        if not inside:
            for side in (-1,1):
                h=point(side,1,1)
                self.pole(h,plus(h,(side*.25,.63,0)),.17,WOOD)
    def shelter(self,p):
        x,z,w,d,f,h,r,a,*_=p
        boat=self.site==108
        self.origin(x,self.soil(x,z),z,a+(.52 if boat else 0))
        h=f-self.y
        if not boat:
            self.palmroof(w,d,h+.2,r,0xa17a47,.3)
            if self.site==115:
                self.block(0,0,w*.81,d*.83,h-1.18,h-.17,0x9b7848,MAT)
                self.block(0,0,w*.86,d*.9,h-1.34,h-1.17,BARK,TIMBER)
            elif self.site!=113:self.vessel(x,z,w*.92,a,False,True)
            return
        # Fare va'a. The two ends stay open, curved uprights run down to
        # the sand. The raised near mat exposes the hull between the ribs.
        half=w*.54
        peak=h+r+.31
        steps=7
        def rib(u,t,side):
            return u,peak*(1.-t)+.45*(u/half)**2,side*(d*.60*(1.44*t-.44*t*t))
        for side in (-1,1):
            low=1 if side==1 else .57
            for j in range(steps):
                for k in range(10):
                    u,v=half*(k*.2-1),half*(k*.2-.8)
                    l,z1=low*j/steps,low*(j+1)/steps
                    pts=[rib(u,l,side),rib(v,l,side),rib(v,z1,side),rib(u,z1,side)]
                    self.face(pts,tone(0x8b623c,self.r.uniform(.9,1.08)),PALM,(1.,1.,.94,.94),0,[(X,Y) for X,Y,Z in pts],(0,1,side))
            for n in range(9):
                u=half*(n*.25-1)
                for j in range(steps):
                    A=rib(u,j/steps,side);B=rib(u,(j+1)/steps,side)
                    self.pole(A,B,.27 if n in (0,8) else .169,BARK if n%2 else WOOD,0 if n in (0,8) or j>=4 else 1)
                foot=rib(u,1,side)
                self.pole(foot,(u,min(-.32,self.floor(u,foot[2])-.42),foot[2]),.21,BARK,0)
                if side<0:
                    self.pole(rib(u,low-.013,side),rib(u,low+.042,side),.227,CORD,1)
            for t in (.31,low):
                for k in range(4):
                    self.pole(rib(half*(.5*k-1),t,side),rib(half*(.5*k-.5),t,side),.27,POLE if t==low else BARK)
            for u in (-half,half):
                self.pole(rib(u,.59,side),rib(u,.59,-side),.18,BARK)
                self.pole(rib(u,.59,side),(u,peak-.32,0),.16,WOOD)
        self.pole((-half-.53,peak+.16,0),(half+.53,peak+.16,0),.49,0x826544,1,.48,PALM)
        self.vessel(x,z,w*.98,a+.52,True,True)
    def roundhouse(self,p):
        x,z,w,d,f,h,r,a,*_=p
        self.origin(x,f,z,a)
        tall=self.site in (106,111,113)
        cover=PALM if tall else SOD
        sides=13
        scale=self.r.uniform(.93,1.14)
        def shell(j,u):
            k=2*pi*j/sides
            b=cos(u*pi/2)*(.98+.043*sin(3*k+.3)+.029*cos(5*k))
            X,Z=sin(k)*w*.5*b,cos(k)*d*.5*b
            y=scale*r*sin(u*pi/2)+.09*cos(k*2)*b
            if not u:y=min(-.32,self.floor(X,Z)-.52)
            return X,y,Z
        for j in range(sides):
            for k in range(5):
                u=k*.2;v=u+.2
                pts=[shell(j,u),shell(j+1,u),shell(j+1,v)]
                if k!=4:pts.append(shell(j,v))
                coords=[(j*w*.235,u*r),((j+1)*w*.235,u*r),((j+1)*w*.235,v*r),(j*w*.235,v*r)]
                self.face(pts,tone(p[9],self.r.uniform(.91,1.1)),cover,(.64+.36*u,.64+.36*u,.70+.30*v,.70+.30*v),0,coords,(sin((j+.5)*2*pi/sides),.5,cos((j+.5)*2*pi/sides)))
                if j%3==1 and k<4:
                    self.pole(pts[0],shell(j,v),.11 if tall else .19,0x906543 if tall else 0x695038,1)
        for u in ([.54,.22] if tall else [.32]):
            for k in range(sides):self.pole(shell(k,u),shell(k+1,u),.109,0x5e452c,2)
        if self.site==119:
            for t in (-1,1):
                self.pole((t*.81,scale*r-.6,0),(t*1.42,scale*r+1.74,0),.23,BARK,0)
            self.pole((-1.53,scale*r+1.,0),(1.53,scale*r+1.,0),.25,WOOD,0)
        else:
            # Short, shadowed porch below a lintel of exposed poles.
            b=min(.91,w*.125);e=-.56*d;y=min(1.91,r*.69)
            for t in (-1,1):
                self.block(t*b,e+.69,.38,1.67,self.floor(t*b,e)-.73,y,POLE,TIMBER)
                self.pole((t*b,y,e),(t*b*.74,y+.52,e+.09),.18,WOOD)
            self.block(0,e+.57,b*2+.63,1.83,y-.12,y+.43,p[9],cover)
            self.block(0,e+.22,2*b,.21,self.floor(0,e)-.49,y,0x30251d,TIMBER)
            self.pole((-b-.42,y,e-.2),(b+.42,y,e-.2),.23,BARK)
    def cairn(self,p):
        # Flat wind-scoured stones, varying in thickness, axis and projection.
        x,z,w,d,y,h,_,a,*_=p
        self.origin(x,y,z,a)
        N=7
        shape=[self.r.uniform(.83,1.15) for _ in range(N)]
        lift=[self.r.uniform(-.12,.08) for _ in shape]
        def pt(j,t):
            k=j%N;theta=k*2*pi/N
            return (w*.6*cos(theta)*shape[k]*(1.-.25*t),(-.39 if not t else h)+lift[k],d*.56*sin(theta)*shape[k]*(1.-.18*t))
        for j in range(N):
            self.face([pt(j,0),pt(j+1,0),pt(j+1,1),pt(j,1)],p[8],STONE,.9,hint=(cos(2*pi*(j+.5)/N),0,sin(2*pi*(j+.5)/N)))
            self.face([pt(j,1),pt(j+1,1),(.08,h+.18,0)],p[9],STONE,1,hint=(0,1,0))
    def palm(self,x,v,height,dx,scale=1.):
        z=self.row[2]+self.row[3]*x*x+v
        self.origin(x,self.soil(x,z),z)
        def trunk(t):return (dx*(1.7*t-.7*t*t),height*t,.45*sin(t*5))
        for j in range(10):
            a,b=trunk(j*.1),trunk((j+1)*.1)
            self.pole(plus(a,(0,-.16 if j else -1.42,0)),b,.49-.19*j/10,tone(0x755336,self.r.uniform(.76,1.17)),0)
            self.pole(plus(b,(0,-.12,0)),b,.516-.19*j/10,0x49321e,2)
        for j in range(14):
            theta=2.39*j
            length=self.r.uniform(3.47,5.86)*scale
            col=self.r.choice((0x475c2f,0x708338,0x384f22,0x597634,0x4a5c2b,0x676e35))
            fall=-3.2+.41*j
            def node(t,s):
                width=sin(t*pi)**.64*scale
                along=length*t*(1.-max(.0,fall)*.12)
                off=s*(.59+.09*sin(33*t))*width
                return plus(trunk(1),(along*cos(theta)-off*sin(theta),fall*t+sin(t*pi)*1.34-abs(off)*.62,along*sin(theta)+off*cos(theta)))
            for k in range(6):
                u=k/6;v=(k+1)/6
                for side in (-1,1):
                    pts=[node(u,0),node(v,0),node(v,side),node(u,side)]
                    uv=[(.5,u*4),(.5,v*4),(.5+.5*side,v*4),(.5+.5*side,u*4)]
                    if k==5:pts.pop(2);uv.pop(2)
                    self.face(pts,col,LEAF,(.71,.94,1,.8),0,uv,(0,1,0))
                    if 0<k<5:
                        self.face([node(u,side*.64),node(v,side*.73),node(v+.06,side*1.29)],col,LEAF,.96,2,hint=(0,1,0))
    def rail(self,x,v,X,V):
        def depth(u,t):return self.row[2]+self.row[3]*u*u+t
        z=depth(x,v);Z=depth(X,V)
        self.origin(0,0,0)
        n=ceil(hypot(x-X,z-Z)/2.16)
        prev=None
        for j in range(n+1):
            a=x+(X-x)*j/n;b=z+(Z-z)*j/n;h=self.soil(a,b)
            self.pole((a,h-.57,b),(a,h+self.r.uniform(1.12,1.42),b),.145,POLE,1)
            if prev:
                for y in (.39,1.03):self.pole(plus(prev,(0,y,0)),(a,h+y,b),.121,WOOD,1)
            prev=a,h,b
    def fittings(self,p):
        x,z,w,d,f,h,roof,a,col,cap,seed,tag=p
        self.origin(x,f,z,a)
        if tag%16==4:
            # Actual landing width and overhang control the joint spacing.
            for end in (-1,1):
                u=end*(w*.5+.05)
                self.pole((u,h-.22,-d*.48),(u,h-.22,d*.48),.27,BARK,1)
                for j in range(3):
                    v=d*(j*.44-.44)
                    self.pole((u,-2.7,v),(u,h+.58,v),.32,BARK,0)
                    self.pole((u,h+.11,v),(u,h+.31,v),.375,CORD,2)
            if d>8:
                for j in range(8):
                    self.pole((-w*.52,h+.106,(j-4)*d/9),(w*.52,h+.106,(j-4)*d/9),.097,POLE,2)
        elif tag%16==12 and h>2.3 and (tag>>25)&7==4:
            # Sloping battery: coping, recessed joints and pale quoins.
            for sign in (-1,1):
                self.pole((sign*w*.5,h,-d*.52),(sign*w*.5,h,d*.52),.44,0xb4a184,1,.53,STONE)
            self.pole((-w*.51,h,-d*.501),(w*.51,h,-d*.501),.39,0xbda57d,1,.54,STONE)
        elif tag%16==0 and (tag>>8)&255 in (5,12,19) and h>2.6:
            # Eaves, corbels, timber threshold and narrow upper-storey balconies.
            side=-d*.538
            self.pole((-w*.537,h-.083,side),(w*.537,h-.083,side),.21,0x704835,0)
            if h>5.4 and seed%3!=0:
                y=h*.49;b=min(w*.31,3.41);v=-d*.5
                self.block(0,v-.53,2*b+.15,1.11,y-.19,y,POLE,TIMBER,1)
                self.pole((-b,y+.94,v-.98),(b,y+.94,v-.98),.146,BARK,1)
                for j in range(9):
                    u=b*(j/4-1)
                    self.pole((u,y-.03,v-.98),(u,y+.94,v-.98),.11,BARK,1 if j%4==0 else 2)
                    if j%4==0:
                        self.pole((u,y-.93,v+.04),(u,y-.14,v-.89),.178,WOOD,1)
                        if j!=4:self.pole((u,y+.94,v-.98),(u,y+.94,v),.12,BARK,1)
            elif seed%3==0:
                for k in (-1,1):
                    self.pole((w*.41*k,h-.72,-d*.49),(w*.41*k,h-.09,side-.09),.19,POLE,1)
        elif tag%16==12 and 3.5<w<9.4 and d<.6 and h<.45:
            for j in range(7):
                u=(j-3)*w/9
                self.pole((u,.12,-.17),(u+self.r.uniform(-.15,.16),-.82-.13*sin(j),-.24),.13,0xd5ac72,2)
    def compose(self,lots):
        import civic
        i=self.site
        skip=bytearray(len(lots))
        for j,p in enumerate(lots):
            if skip[j] or p[-1]&HOUSE==HOUSE:continue
            x,z,w,d,f,h,r,a,wall,cap,seed,tag=p
            cloth=(tag>>8)&255
            # A cabin has its own deck datum. The centreline of a curved
            # beach can sit seaward of the entire jetty on the opposite bend.
            if i in (48,51,82) and cloth==13 and tag&15==1 and tag&0x10000:
                _,_,front,k,span,_,_,_,_,_,bend,shift=self.row
                u=max(0.,min(1.,1.-abs(x-shift)/(.51*span)))
                bank=front+k*x*x+bend*u*u*(3.-2.*u)
                if z>=bank:raise ValueError(('inland deck',i,x,z,bank))
                civic.riverhouse(self,p,j)
                skip[j]=1
                continue
            if i in (48,49,51,52,53,80,81,82,83,84,93) and cloth in (13,20) and tag&15==0 and not tag&0x10000 and h<3.8 and z-self.row[2]<43:
                self.house(p,j)
                skip[j]=1
                continue
            if i<97 and not 21<=cloth<=23:continue
            if cloth==23:
                assert (lots[j+1][-1]>>8)&255==21
                self.roundhouse(p)
                skip[j:j+2]=b'\1'*2
                if i==119:skip[j+2]=1
            elif cloth==22 and h<.3:
                self.shelter(p)
                assert w>4 and all((v[-1]&15)==12 for v in lots[j+1:j+8])
                skip[j:j+(8 if i==108 else 2)]=b'\1'*(8 if i==108 else 2)
            elif cloth in (21,22) or (i==117 and cloth in (13,20)):
                self.house(p,j)
                skip[j]=1
            elif i>=97 and tag%16==11 and d<1.4:
                centre=lots[j+1]
                assert len(lots[j:j+3])==3 and all((b[-1]&15)==11 for b in lots[j:j+3])
                self.vessel(centre[0],centre[1],centre[2]/.32,centre[7],i in (98,108,117))
                skip[j:j+3]=b'\1'*3
            elif i>=97 and tag%16==12 and abs(h-.58)<.001:
                self.cairn(p);skip[j]=1
            elif i>=97:self.fittings(p)
        palms={108:[(-49,18,12.2,-3,1),(-32,16,9.4,1.8,.85),(-33.6,18,15.7,3.67,1.17),(-4,21,10.8,-2,.87),(14.2,28,15.8,3.88,1.07),(35.5,16,11.46,-2.7,.98),(51,22,14.3,3.26,1.11)],
               98:[(-43,25,13,-3,1),(-11,18,14.7,2,1.05),(-9,17,9.5,-.8,.76),(17,26,12.5,3,.97),(49,33,13,-2,1)],
               117:[(-54,21,12,2,1),(-28,18,14,-3,1),(10,20,9.6,-1,.86),(51,15,11,2,1)]}
        for args in palms.get(i,[]):
            self.palm(*args)
        # Low fans below the tall crowns fill the space between yards.
        for x,v in {108:[(-50,14),(-32,11),(-15,18),(1,24),(10,21),(37,14),(48,13),(53,25)],
                    98:[(-38,18),(-11,26),(18,12),(35,24),(48,24)],
                    117:[(-52,14),(-26,16),(13,19),(42,22)]}.get(i,[]):
            z=self.row[2]+self.row[3]*x*x+v
            self.origin(x,self.soil(x,z),z)
            for m in range(4):
                u=self.r.uniform(-2.2,2.2)
                for l in range(11):
                    angle=2.4*l+m*.58
                    L=self.r.uniform(.87,2.18)
                    h=self.r.uniform(.41,2.24)
                    a=(u,-.43,0)
                    b=(u+L*.53*cos(angle),h,.53*L*sin(angle))
                    c=(u+L*cos(angle),h*.59,L*sin(angle))
                    col=self.r.choice([0x566425,0x677632,0x3c5d27,0x587230])
                    for sign in (-1,1):
                        off=plus(b,(sign*.37*sin(angle),-.27,-sign*.37*cos(angle)))
                        self.face([a,b,off],col,LEAF,(.43,.97,.74),1,[(0,0),(.5,1),(1,1)],(0,1,0))
                        self.face([b,c,off],col,LEAF,(.96,1.,.82),1,[(.5,1),(.5,2),(1,1)],(0,1,0))
        for args in {108:[(-47,13,-31,11),(-29,20,-15,18),(4,19,12,20),(35,13,47,14),(47,14,51,22)],
                     98:[(-25,27,-6,22),(20,14,32,16)],115:[(-30,26,-24,33),(4,27,16,30)],
                     120:[(8,25,24,14),(27,15,37,28)],103:[(-21,30,-4,29)],105:[(11,24,31,22)],
                     117:[(21,27,41,25)]}.get(i,[]):self.rail(*args)
        civic.build(self,lots)
        return skip

def table(name,fmt):
    return list(struct.iter_unpack(fmt,(ASSETS/name).read_bytes()))
terrain=table('district-ground.bin','<4f')
def bake():
    rows=table('districts.idx','<12f')
    src=table('districts.bin','<8f4I')
    labels=bytearray();replaced=bytearray();data=bytearray();points=bytearray();bases=bytearray()
    for i,row in enumerate(rows):
        a,n=map(int,row[8:10])
        if i>=SITES:replaced.extend(bytes(n));continue      # 会长大的城的低档没有木作细件
        site=Site(i,row)
        flags=site.compose(src[a:a+n])
        bases.extend(struct.pack('<I',len(points)//vertex.size))
        points.extend(site.points)
        at=len(data)//2;counts=[]
        for tier in site.bands:
            data.extend(tier)
            counts.append(len(data)//2-at)
        if n:assert a==len(replaced)
        replaced.extend(flags)
        labels.extend(struct.pack('<4I',at,*counts))
        if counts[-1]:print(i,'replaced',sum(flags),'of',n,'triangles',*[x//3 for x in counts])
    assert len(replaced)==len(src)
    store('joinery.pack',labels+bases+replaced+b'\0'*(-len(replaced)%4)+data+points)
if __name__=='__main__':bake()
