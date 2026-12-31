"""港里的船：二十种，按地区分。船身坐标 +X 是船头，y 向上，水线在 0，一米一格。
每种一块网格，分三段：大形、栏杆人货、绳索五金，远了只画前一段、前两段，零件收到自己的中线上再撤。
帆的点另记一个“收起来”的位置，靠泊时收、离泊时放，同一块网格。
圆的东西给圆的朝向，方的棱角分明；每个点再烘一遍周围挡住多少天光。木头一律压成旧木色。
桨、橹和划船的人用 SWING、SCULL 两种料：贴图坐标改记摆幅，船一走就跟着划。别的人用 FOLK；空船不画这三种。"""
import struct
from concurrent.futures import ProcessPoolExecutor
from math import sin,cos,pi,hypot
from types import SimpleNamespace as S
import numpy as np
from scipy.ndimage import gaussian_filter
from strand import Site,ASSETS,unit,plus,diff,mul,cross,tone
from buildkit import store

PLANK,CLOTH,OAR,SPAR,DECK,CANE,LINE,FLAG,IRON,SKIN,BATTENED,SWING,SCULL,FOLK,SACK,STAVE,GLASS=range(17)
oak=0x8a5533;tar=0x30221b;rope=0x4b3829;flax=0x927e60;brass=0xd5a359;cream=0xe3cba0;straw=0xc6a566;reed=0x9d8252
sides=(-1,1);up=(0,1,0)
# 各种船的尺寸（长、宽、舷高）。reach：连外架在内的总宽。wake：借哪一种船身算兴波。oars：靠桨橹走。
# bow、stern：艏艉多宽、翘多高、前后倾多少；full：船身多丰满；deck：甲板比船舷低多少；section：五道横剖面收多少。
round_=(.49,.78,.984,1,.994,.965);flat_=(.80,.93,1,1,1,.985);sharp=(.24,.62,.93,1,.995,.96);log=(.42,.80,.98,1,.97,.93)
def K(name,L,B,H,wake,oars=0,reach=None,bow=(.035,.8,.13),stern=(.58,1.13,.13),full=2.65,deck=.38,low=.84,section=round_,
      wood=0x7a4a2c,paint=0xa5542c,cap=0xd19c5d,bottom=0x443529,cells=11,curve=3.25,rail=.47,ribs=True):
    return S(**locals())
CRAFT=[
 K('三桅商船',19.6,5.85,2.12,6,stern=(.58,1.55,.13),wood=0x6e4a34,paint=0x2a4450,cap=0xa98557),
 K('平底帆船',14.4,4.7,1.30,8,bow=(.46,.95,.10),stern=(.50,.85,.08),full=3.6,section=flat_,wood=0x6f4a2e,paint=0x2f4a3c,cap=0xb98a52,rail=0),
 K('双桨小艇',8.8,1.9,.60,11,1,bow=(.05,.40,.13),stern=(.40,.30,.1),full=2.1,deck=.28,low=.41,cells=8,wood=0x74492d,paint=0x89422b),
 K('平底驳船',10.6,3.3,.92,8,1,bow=(.62,.42,.22),stern=(.62,.36,.18),full=3.4,deck=.46,low=.55,section=flat_,wood=0x6a4d3a,paint=0x5f5344,cap=0x94744f,rail=0,cells=9),
 K('渔船',9.8,3.0,.86,3,bow=(.05,.75,.10),stern=(.34,.5,.09),full=2.5,deck=.42,low=.62,wood=0x5f4836,paint=0x2d5360,cap=0xb98f5b,rail=0,cells=9),
 K('单桅三角帆船',13.7,3.86,1.34,3,wood=0x8b5130,paint=0xa5542c),
 K('双桅三角帆船',17.1,4.91,1.79,2,bow=(.03,1.0,.2),stern=(.5,1.2,.05),wood=0x6d4326,paint=0x2a5f62),
 K('贡多拉',9.6,1.44,.50,11,1,bow=(.04,1.05,.05),stern=(.05,.95,.05),full=1.9,deck=.19,low=.32,curve=3.6,wood=0x26221f,paint=0x17181a,cap=0x3d342b,bottom=0x1c1a19,cells=8),
 K('尖艏桨艇',9.8,1.76,.54,11,1,bow=(.03,.66,.22),stern=(.10,.52,.12),full=1.8,deck=.23,low=.38,curve=2.7,wood=0xa67a4a,paint=0x8c2f28,cap=0xd8b271,cells=8),
 K('阿拉伯三角帆船',17.4,5.0,1.58,2,bow=(.03,1.35,.36),stern=(.55,1.75,.10),full=2.3,curve=2.6,section=sharp,wood=0x7b5231,paint=0x9b6a3c,cap=0xc49b63,bottom=0x9d9078),
 K('小三角帆渔船',9.4,2.45,.62,3,bow=(.03,.72,.30),stern=(.16,.62,.16),full=2.0,deck=.36,low=.55,curve=2.6,section=sharp,wood=0x7a5232,paint=0xa87848,rail=0,cells=9),
 K('独木舟',9.2,1.16,.49,11,1,bow=(.05,.42,.18),stern=(.07,.34,.16),full=2.6,deck=.18,low=.30,curve=3.4,section=log,wood=0x5e4029,paint=0x6b4a30,cap=0x74512f,bottom=0x46301f,cells=7,ribs=False),
 K('外架独木舟',9.6,1.14,.52,11,0,4.9,bow=(.05,.62,.2),stern=(.05,.55,.2),full=2.3,deck=.20,low=.34,curve=3.,section=log,wood=0x6b472a,paint=0xb08a55,cap=0xc49b62,cells=7,ribs=False),
 K('马来帆船',14.6,4.1,1.22,7,bow=(.04,1.25,.22),stern=(.22,1.35,.16),full=2.2,curve=2.5,section=sharp,wood=0x74502f,paint=0x3b2a20,cap=0xbf9658),
 K('棕篷小船',8.8,1.95,.62,11,1,bow=(.05,.62,.2),stern=(.12,.62,.18),full=2.1,deck=.29,low=.42,curve=2.7,wood=0x6b482c,paint=0x8f6a3e,cells=8),
 K('福船',16.25,4.75,1.62,7,bow=(.42,1.35,.16),stern=(.52,1.85,.06),full=2.7,curve=2.5,wood=0x7b4527,paint=0x9b3526,cap=0xc99653,bottom=0xb7ab95),
 K('乌篷船',8.7,2.1,.62,11,1,bow=(.34,.52,.2),stern=(.42,.46,.14),full=2.5,deck=.29,low=.36,section=flat_,wood=0x3d3029,paint=0x2a2522,cap=0x6d573f,bottom=0x2b2421,cells=8),
 K('弁才船',16.4,5.2,1.55,7,bow=(.10,1.75,.30),stern=(.66,1.05,.04),full=3.0,curve=2.6,section=flat_,wood=0x8f6c42,paint=0x9c794a,cap=0xbb9862,bottom=0x5d4a34),
 K('茶船',8.5,2.05,.60,11,1,bow=(.12,.62,.26),stern=(.62,.30,.06),full=2.8,deck=.27,low=.36,section=flat_,wood=0x87653f,paint=0x927045,cap=0xb3915e,bottom=0x59452f,cells=8),
 K('朝鲜帆船',14.2,4.6,1.32,8,bow=(.66,1.05,.16),stern=(.62,1.0,.04),full=3.4,curve=2.6,section=flat_,wood=0x745539,paint=0x80613a,cap=0xa17f50,bottom=0x4f3d2a),
]
def aged(col,keep=.42,dim=.90):
    """日晒雨淋过的旧木：去掉大半黄气，压暗一点。越亮的压得越多，不让栏杆、压条跳出来"""
    r,g,b=(col>>16)/255,(col>>8&255)/255,(col&255)/255;l=.34*r+.52*g+.14*b;w=(1.035,1.,.93)
    dim*=1-.42*max(0,l-.36);return sum(round(255*min(1,max(0,(l*w[i]*(1-keep)+c*keep)*dim)))<<(16-8*i) for i,c in enumerate((r,g,b)))
WORN={PLANK:(.42,.90),OAR:(.42,.90),SPAR:(.42,.90),DECK:(.44,.92),LINE:(.5,.9),STAVE:(.60,.98),CANE:(.74,.98),SACK:(.72,.98),FOLK:(.66,.92),SWING:(.66,.92),SCULL:(.66,.92)}
def cover(points,bands,vox=.09,reach=3.6,skip=()):
    """每个点周围被挡掉多少天光，写回颜色的第四格。把实心的东西撒进小格子，再朝四面走过去看"""
    V=np.frombuffer(points,np.dtype([('p','<3f4'),('uv','<2e'),('n','i1',4),('c','u1',4),('s','<4e')])).copy()
    I=np.concatenate([np.frombuffer(bytes(b),'<u2') for b in bands]).reshape(-1,3).astype(int);I=I[~np.isin(V['n'][I[:,0],3],skip)]
    P=V['p'].astype('f8');lo=P.min(0)-3*vox;size=np.ceil((P.max(0)+3*vox-lo)/vox).astype(int)+1;grid=np.zeros(size,bool)
    A,B,C=P[I[:,0]],P[I[:,1]],P[I[:,2]];n=np.ceil(np.maximum(np.linalg.norm(B-A,axis=1),np.maximum(np.linalg.norm(C-A,axis=1),np.linalg.norm(C-B,axis=1)))/(.7*vox)).astype(int)+1
    for k in np.unique(n):
        m=n==k;a,b=np.meshgrid(np.arange(k+1)/k,np.arange(k+1)/k);w=(a+b)<=1.0001;a,b=a[w],b[w]
        q=A[m,None]*(1-a-b)[None,:,None]+B[m,None]*a[None,:,None]+C[m,None]*b[None,:,None];g=((q.reshape(-1,3)-lo)/vox).astype(int);grid[g[:,0],g[:,1],g[:,2]]=True
    j=np.arange(56)+.5;h=1-2*j/56;t=j*pi*(1+5**.5);D=np.stack((np.sqrt(1-h*h)*np.cos(t),h,np.sqrt(1-h*h)*np.sin(t)),1)
    N=V['n'][:,:3]/127.;N/=np.maximum(1e-6,np.linalg.norm(N,axis=1))[:,None];W=np.maximum(0,N@D.T)*np.where(D[:,1]<-.05,.45,1.);start=P+N*vox*1.75;shut=np.zeros(W.shape,'f4');open_=np.ones(W.shape,bool)
    for d in np.arange(.4*vox,reach,vox*.95):
        q=((start[:,None]+D[None]*d-lo)/vox).astype(int);ok=((q>=0)&(q<size)).all(-1);q[~ok]=0;hit=grid[q[...,0],q[...,1],q[...,2]]&ok&open_;shut[hit]=1-.75*d/reach;open_&=~hit
    ao=1-(shut*W).sum(1)/np.maximum(1e-6,W.sum(1));keep=~np.isin(V['n'][:,3],[*skip,FOLK,SWING,SCULL])   # 人太小，格子分不清，只挡别人不算自己
    V['c'][:,3]=np.where(keep,np.clip(V['c'][:,3]*(.10+.90*ao),0,255),V['c'][:,3]);return bytearray(V.tobytes())
class Boat(Site):
    def __init__(self,model):
        super().__init__(model,None)
        self.shift=0.
        k=self.k=CRAFT[model];self.L,self.B,self.H=k.L,k.B,k.H
        self.hull();BUILD[k.name](self)
        self.points=cover(self.points,self.bands,skip=(CLOTH,BATTENED,FLAG,LINE))
    def face(self,pts,color,mat=PLANK,*a,**k):super().face(pts,aged(color,*WORN[mat]) if mat in WORN else color,mat,*a,**k)
    # ---- 零件
    def rod(self,A,B,w,col=oak,tier=1,mat=SPAR,round_=True):
        if w<=.05 and mat==SPAR:self.cord(A,B,w,tier,col)
        elif not round_:self.pole(A,B,w,col,tier,mat=mat)
        else:self.tube([A,B],[w*.54]*2,col,tier,mat,4 if w<.14 else 6 if w<.2 else 8)
    def mesh(self,G,col,mat,tier=0,uv=None,hint=None,crease=.55,loop=False,core=None,ao=1.):
        """一张网：G[i][j] 是点。棱角比 crease 平的地方顺成圆的。hint 是朝外的方向，或者给一个面中点就回朝外方向的函数"""
        n,m=len(G)-1,len(G[0])-1;F=[[None]*m for _ in range(n)]
        for i in range(n):
            for j in range(m):
                a,b,c,d=G[i][j],G[i+1][j],G[i+1][j+1],G[i][j+1];v=unit(cross(diff(c,a),diff(d,b)))
                if hint:
                    h=hint(mul(plus(plus(a,b),plus(c,d)),.25)) if callable(hint) else hint
                    if sum(x*y for x,y in zip(v,h))<0:v=mul(v,-1)
                F[i][j]=v
        for i in range(n):
            for j in range(m):
                own=F[i][j];N=[];K=[(i,j),(i+1,j),(i+1,j+1),(i,j+1)]
                for a,b in K:
                    t=(0,0,0)
                    for x in (a-1,a):
                        for y in (b-1,b):
                            if loop:y%=m
                            if 0<=x<n and 0<=y<m and sum(p*q for p,q in zip(F[x][y],own))>crease:t=plus(t,F[x][y])
                    N.append(unit(t) if hypot(*t)>.01 else own)
                pts=[G[a][b] for a,b in K]
                if hypot(*diff(pts[0],pts[1]))<1e-5:pts,N,K=pts[1:],N[1:],K[1:]
                elif hypot(*diff(pts[2],pts[3]))<1e-5 or hypot(*diff(pts[0],pts[3]))<1e-5:pts,N,K=pts[:3],N[:3],K[:3]
                elif hypot(*diff(pts[1],pts[2]))<1e-5:pts,N,K=[pts[k] for k in (0,1,3)],[N[k] for k in (0,1,3)],[K[k] for k in (0,1,3)]
                self.face(pts,col(i,j) if callable(col) else col,mat,ao if isinstance(ao,(int,float)) else [ao(*q) for q in K],tier,hint=own,normals=N,
                          uv=[uv(a,b,G[a][b]) for a,b in K] if uv else [(b*.1,a*.1) for a,b in K],collapse=[core(a,b,G[a][b]) for a,b in K] if core else None)
    def tube(self,path,radii,col,tier=1,mat=SPAR,N=8,sway=None,caps=True,flat=1.):
        """沿一串点走的圆管，粗细随点变。纹理顺着长度走"""
        G=[];run=[0.]
        for a,b in zip(path,path[1:]):run.append(run[-1]+hypot(*diff(b,a)))
        for i,(c,r) in enumerate(zip(path,radii)):
            v=unit(diff(path[min(i+1,len(path)-1)],path[max(0,i-1)]));a=unit(cross(v,(0,0,1) if abs(v[2])<.93 else (1,0,0)));b=cross(a,v)
            G.append([plus(c,plus(mul(a,r*cos(2*pi*l/N)),mul(b,r*flat*sin(2*pi*l/N)))) for l in range(N+1)])
        mid=lambda q:diff(q,min(((hypot(*diff(q,plus(a,mul(diff(b,a),t)))),plus(a,mul(diff(b,a),t))) for a,b in zip(path,path[1:]) for t in (0,.5,1)))[1])
        self.mesh(G,col,mat,tier,loop=True,hint=mid,crease=.2,core=lambda i,j,p:path[i],uv=(lambda i,j,p:sway(p)) if sway else lambda i,j,p:(2*pi*radii[i]*j/N,run[i]))
        if caps and radii[0]>.04:
            for i,d in ((0,-1),(-1,1)):
                if radii[i]>.02:
                    v=mul(unit(diff(path[-1] if i else path[1],path[-2] if i else path[0])),d if i else -1)
                    for l in range(1,N-1):self.face([G[i][0],G[i][l],G[i][l+1]],col,mat,.9,tier,hint=v,uv=[sway(p) for p in (G[i][0],G[i][l],G[i][l+1])] if sway else None)
    def cord(self,a,b,w=.041,tier=1,col=rope):
        # 两片交叉的窄带，正对着看也还在；撤之前先收到中线上
        axis=unit(diff(b,a));v=unit(cross(axis,up if abs(axis[1])<.91 else (1,0,0)))
        for n in (v,cross(axis,v)):
            r=mul(n,w*.5);self.face([diff(a,r),plus(a,r),plus(b,r),diff(b,r)],col,LINE,1.,tier,collapse=(a,a,b,b))
    def box(self,x,y,z,w,h,d,col,tier=1,mat=SPAR):self.block(x,z,w,d,y,y+h,col,mat,tier)
    def ring(self,x,y,z,r,depth,levels,colors,tier=1,N=10,mat=SPAR,sway=None,sharp=False):
        """车出来的圆东西：一层层（高，胖瘦）"""
        G=[[(x+r*m*cos(2*pi*l/N),y+h,z+depth*m*sin(2*pi*l/N)) for l in range(N+1)] for h,m in levels];ys=[h for h,_ in levels]
        self.mesh(G,lambda i,j:colors[min(i,len(colors)-1)],mat,tier,loop=True,hint=lambda c:(c[0]-x,1e-3,c[2]-z),crease=.72 if sharp else .3,
                  core=lambda i,j,p:(x,p[1],z),uv=(lambda i,j,p:sway(p)) if sway else lambda i,j,p:(2*pi*max(r,depth)*j/N,ys[i]))
        if mat==IRON:return
        rim=G[-1]
        for l in range(1,N-1):
            pts=[rim[0],rim[l],rim[l+1]];self.face(pts,colors[-1],mat,.99,tier,hint=up,uv=[sway(p) for p in pts] if sway else [(p[0]-x,p[2]-z) for p in pts])
    def swing(self,A,B,w,col,a,b,mat=SWING,tier=0,flat=1.):
        """一根会摆的杆：两头各有（摆幅，抬多高）"""
        v=unit(diff(B,A));n=unit(cross(v,up));m=cross(n,v);n=mul(n,w*.5);m=mul(m,w*.5*flat)
        R=[plus(mul(n,x),mul(m,y)) for x,y in ((-1,-1),(1,-1),(1,1),(-1,1))]
        for j,o in enumerate(R):
            q=R[(j+1)%4];self.face([plus(A,o),plus(A,q),plus(B,q),plus(B,o)],col,mat,.95,tier,uv=[a,a,b,b],hint=plus(o,q),collapse=(A,A,B,B),normals=[unit(o),unit(q),unit(q),unit(o)] if flat>.5 else None)
    def barrel(self,x,y,z,r):
        wood=tone(0x8c6a45,self.r.uniform(.82,1.12));self.ring(x,y,z,r,r,[(0,.82),(r*.55,.95),(r*1.17,1),(r*1.8,.95),(r*2.37,.82)],[wood],1,12,STAVE)
        self.ring(x,y+r*2.30,z,r*.74,r*.74,[(-.02,1),(.0,1)],[tone(wood,.72)],2,12,DECK)
        for h in (.16,.62,1.72,2.18):
            q=r*(.835+.18*(1-((h-1.185)/1.185)**2));self.ring(x,y+h*r,z,q,q,[(0,1),(.058,1)],[0x34302d],2,12,IRON)
    def sack(self,x,y,z,s=1.,col=cream):
        """躺着的麻袋：两头扎口，中间鼓，上面压塌"""
        a=self.r.uniform(-.35,.35);c,q=cos(a),sin(a);col=tone(col,self.r.uniform(.70,.92));out=lambda p:diff(diff(p,(x,y+R*.78,z)),mul((c,0,q),(p[0]-x)*c+(p[2]-z)*q));L,R=.44*s,.25*s;G=[]
        for u,w in ((-1,.22),(-.86,.30),(-.74,.72),(-.35,1.02),(0,.94),(.35,1.03),(.74,.74),(.90,.34),(1,.18)):
            row=[]
            for l in range(11):
                t=2*pi*l/10;h=sin(t);k=1+.06*sin(3*t+u*5);v=R*w*cos(t)*1.12*k;row.append((x+u*L*c-v*q,y+max(.0,R*.78+R*w*.80*h*k),z+u*L*q+v*c))
            G.append(row)
        self.mesh(G,col,SACK,1,loop=True,hint=out,crease=.2,core=lambda i,j,p:(x,y+R*.5,z),uv=lambda i,j,p:(i*.12*s,j*.15*s))
        for u in (-.86,.90):self.ring_line((x+u*L*c,y+R*.78,z+u*L*q),(c,0,q),R*.34,2)
    def ring_line(self,o,axis,r,tier=2,w=.03,col=rope,N=8):
        """绕一圈的绳"""
        a=unit(cross(axis,up if abs(axis[1])<.9 else (1,0,0)));b=cross(a,axis);P=[plus(o,plus(mul(a,r*cos(2*pi*l/N)),mul(b,r*sin(2*pi*l/N)))) for l in range(N+1)]
        for p,q in zip(P,P[1:]):self.cord(p,q,w,tier,col)
    def jar(self,x,y,z,s=1.,col=0x74462f):
        self.ring(x,y,z,.24*s,.24*s,[(0,.52),(.14*s,.80),(.34*s,1),(.48*s,.9),(.56*s,.58),(.60*s,.46),(.64*s,.52)],[col,tone(col,1.05),tone(col,1.12),tone(col,1.05),tone(col,.8),tone(col,.9)],1,12,SKIN)
        self.ring(x,y+.62*s,z,.13*s,.13*s,[(0,1),(.05*s,.9)],[0xa0927a],2,10,SACK)
    def bale(self,x,y,z,w,h,d,col=0xa89068):
        """草席包：边角塌圆的方货，捆三道绳"""
        col=tone(col,self.r.uniform(.8,1.06));G=[]
        for u,k in ((-1,.80),(-.93,.97),(0,1.),(.93,.97),(1,.80)):
            row=[]
            for l in range(17):
                t=2*pi*l/16;a,b=cos(t),sin(t);e=max(abs(a),abs(b))**.80;row.append((x+u*w*.5,y+h*.5+h*.5*b/e*k,z+d*.5*a/e*k))
            G.append(row)
        self.mesh(G,col,CANE,1,loop=True,hint=lambda p:(0,p[1]-y-h*.5,p[2]-z),crease=.5,core=lambda i,j,p:(x,y+h*.4,z),uv=lambda i,j,p:(p[0],j*(h+d)/8))
        for t in sides:
            row=G[0 if t<0 else -1]
            for l in range(1,15):self.face([row[0],row[l],row[l+1]],tone(col,.86),CANE,.95,1,hint=(t,0,0))
        for u in (-.62,0,.62):
            q=[(x+u*w*.5,y+h*.5+(p[1]-y-h*.5)*1.03,z+(p[2]-z)*1.03) for p in G[2]]
            for a,b in zip(q,q[1:]):self.cord(a,b,.042,2,0x5a4a38)
    def crate(self,x,y,z,w,h,d,col=0x927252):
        """板条箱：四角立柱、上下横档"""
        col=tone(col,self.r.uniform(.78,1.08));self.box(x,y,z,w,h,d,col,1,DECK);e=.055
        for a in sides:
            for b in sides:self.box(x+a*(w*.5-.03),y,z+b*(d*.5-.03),e*1.6,h+.012,e*1.6,tone(col,.78),2,DECK)
            for v in (.02,h-.10):self.box(x,v+y,z+a*d*.5,w,.085,e,tone(col,.84),2,DECK);self.box(x+a*w*.5,v+y,z,e,.085,d,tone(col,.84),2,DECK)
            self.rod((x-w*.42,y+.12,z+a*(d*.5+.012)),(x+w*.42,y+h-.12,z+a*(d*.5+.012)),.055,tone(col,.8),2,DECK,False)
    def coil(self,x,y,z,r=.26,col=0x8b7a5e):
        """盘在甲板上的缆"""
        for i,(R,h) in enumerate(((r,.035),(r*.76,.045),(r*.96,.10))):
            P=[(x+R*cos(a*pi/5),y+h,z+R*sin(a*pi/5)) for a in range(11)];self.tube(P,[.036]*11,col,2 if i else 1,LINE,4,caps=False)
    def tawara(self,x,y,z,n,col=0xa8905e):
        """横躺的圆草包，垒成塔：下 n 个，往上一层少一个。两头扎口，身上三道绳"""
        r=.25
        for row in range(n):
            for j in range(n-row):
                c=z+(j-(n-row-1)*.5)*2*r;h=y+r+row*r*1.72;t=tone(col,.80+.09*((j*2+row)%4));o=(x,h,c)
                G=[[(x+u*.47,h+r*k*sin(a*pi/5),c+r*k*cos(a*pi/5)) for a in range(11)] for u,k in ((-1.05,.30),(-1,.80),(-.9,1),(.9,1),(1,.80),(1.05,.30))]
                self.mesh(G,t,CANE,1,loop=True,hint=lambda p,o=o:(.0,p[1]-o[1],p[2]-o[2]),crease=.3,core=lambda i,j,p,o=o:(p[0],o[1],o[2]),uv=lambda i,j,p:(p[0],j*.157))
                for u in (-.55,0,.55) if j in (0,n-row-1) else ():self.ring_line((x+u*.47,h,c),(1,0,0),r*1.03,2,.03,0x6b5838)
    def basket(self,x,y,z,s=1.,load=0x8b9aa0):
        """箩筐，东西堆得冒尖"""
        r=self.r;w=tone(0x9a7e52,r.uniform(.85,1.1));self.ring(x,y,z,.3*s,.3*s,[(0,.72),(.15*s,.90),(.30*s,1.0)],[w],1,12,CANE);self.ring(x,y+.29*s,z,.3*s,.3*s,[(0,1.0),(.045*s,1.09),(.075*s,1.0)],[tone(w,.8)],1,12,CANE)
        self.ring(x,y+.30*s,z,.3*s,.3*s,[(0,.97),(.07*s,.80),(.13*s,.42)],[tone(load,.72)],1,10,CANE)
        for j in range(9):
            a=j*2.4;d=.24*s*(j/9)**.5;q=r.uniform(.05,.075)*s;self.ring(x+d*cos(a),y+(.40-.35*d/s)*s,z+d*sin(a),q,q,[(-q*.8,.5),(0,1),(q*.8,.6)],[tone(load,r.uniform(.8,1.15))],2,6,SKIN)
        for t in sides:self.tube([(x+t*.28*s,y+.30*s,z),(x+t*.30*s,y+.44*s,z),(x+t*.20*s,y+.50*s,z)],[.018]*3,rope,2,LINE,4,caps=False)
    def net(self,x,y,z,w,d):
        """堆着的渔网：一褶一褶塌下来，搭着浮子和绳"""
        r=self.r;ph=[r.random()*6 for _ in range(5)];H=lambda u,v:max(0,(1-u*u-v*v))**.6*(.34+.07*sin(9*u+4*v+ph[0])+.06*sin(5*u-11*v+ph[1])+.05*sin(15*v+ph[2]))
        G=[[(x+.5*w*k*cos(a*pi/9)*(1+.10*sin(a*1.4+ph[3])),y+H(k*cos(a*pi/9),k*sin(a*pi/9)),z+.5*d*k*sin(a*pi/9)*(1+.10*cos(a*1.7+ph[4]))) for a in range(19)] for k in (1,.86,.66,.45,.24,.0)]
        self.mesh(G,0x5b574a,SACK,1,loop=True,hint=up,crease=.1,core=lambda i,j,p:(x,y,z),uv=lambda i,j,p:(p[0]*2,p[2]*2))
        for j in range(8):
            a=j*.8;k=.30+.12*(j%3);X,Z_=x+w*k*cos(a),z+d*k*sin(a);self.ring(X,y+H(2*k*cos(a),2*k*sin(a))+.02,Z_,.07,.07,[(0,.7),(.04,1),(.09,1),(.12,.6)],[0xa98352],2,8,SPAR)
        P=[(x+.40*w*cos(a*.5),y+H(.8*cos(a*.5),.8*sin(a*.5))+.03,z+.40*d*sin(a*.5)) for a in range(14)];self.tube(P,[.022]*14,0x8b7a5e,2,LINE,4,caps=False)
    # ---- 船上的零碎
    def bucket(self,x,y,z,r=.15):
        self.ring(x,y,z,r,r,[(0,.80),(r*1.9,1)],[0x7a624a],1,10,STAVE);self.ring(x,y+r*1.55,z,r*1.0,r*1.0,[(0,.96),(.03,.98)],[0x34302d],2,10,IRON);self.ring(x,y+r*1.7,z,r*.86,r*.86,[(0,1),(.004,.99)],[0x1b2324],1,10,GLASS)
        self.tube([(x-r,y+r*1.9,z),(x-r*.6,y+r*2.7,z),(x+r*.6,y+r*2.7,z),(x+r,y+r*1.9,z)],[.012]*4,rope,2,LINE,4,caps=False)
    def fender(self,x,s,col=0x6d5c43):
        """舷外的草绳碰垫"""
        p=self.edge(2*x/self.L,s,-.28*min(1,self.H),.09);self.tube([plus(p,(0,-.20,0)),plus(p,(0,-.04,0)),plus(p,(0,.14,0))],[.055,.095,.05],col,1,LINE,7);self.cord(plus(p,(0,.13,0)),self.edge(2*x/self.L,s,.03),.035,2)
    def small_gear(self,coil=None,bucket=None,spare=None,fenders=()):
        """小船里的缆、桶、备用桨和碰垫"""
        f=self.H-self.k.deck+.05
        if coil:self.coil(coil[0],f+self.rise(2*coil[0]/self.L)*.36,coil[1],.19)
        if bucket:self.bucket(bucket[0],f+self.rise(2*bucket[0]/self.L)*.36,bucket[1],.13)
        if spare:
            x0,x1,z=spare;y=lambda x:self.H-.10+self.rise(2*x/self.L)*.5;self.tube([(x0,y(x0),z),(x1,y(x1),z)],[.032,.028],0x8a6f4c,1,OAR,6);self.box(x0+.35,y(x0)-.02,z,.75,.04,.16,0x7f6644,1,OAR)
        for x in fenders:
            for s in sides:self.fender(x,s)
    def deck_gear(self,windlass=None,coils=(),bucket=None,fenders=(),lamp=None,spar=None):
        """有甲板的船：绞盘、缆、桶、艉灯、备用桁"""
        y=lambda x:self.floorY(2*x/self.L)+.06
        if windlass:
            x,w=windlass;q=y(x);self.tube([(x,q+.36,-w),(x,q+.36,w)],[.15,.15],0x6f5740,1,SPAR,8)
            for z in sides:self.box(x,q-.03,z*(w+.06),.22,.62,.13,0x5a4634,1,PLANK)
            for j in range(4):a=j*pi/2+.5;self.rod((x,q+.36,w*.4),(x+.55*cos(a),q+.36+.55*sin(a),w*.4),.05,0x8a7050,2,OAR)
            self.ring_line((x,q+.36,-w*.35),(1e-3,0,1),.18,2,.05);self.ring_line((x,q+.36,-w*.25),(1e-3,0,1),.18,2,.05)
        for x,z in coils:self.coil(x,y(x),z,.25)
        if bucket:self.bucket(bucket[0],y(bucket[0]),bucket[1],.17)
        for x in fenders:
            for s in sides:self.fender(x,s)
        if lamp:lantern(self,*lamp)
        if spar:
            x0,x1,z=spar;self.tube([(x0,y(x0)+.42,z),((x0+x1)/2,y((x0+x1)/2)+.42,z),(x1,y(x1)+.42,z)],[.07,.085,.06],0x86694a,1,SPAR,7)
            for x in (x0+.6,x1-.6):self.box(x,y(x),z,.14,.36,.3,0x5a4634,2,PLANK)
    # ---- 人。turn 是面朝哪边（0 朝船头），pose：站、坐、扛、划（坐着双桨）、桨（短桨）、橹（站着摇）
    def man(self,x,y,z,dress,hat='帽',pose='站',turn=0,skin=0xa87552,legs=0x3c3330,side=1,bare=False):
        c,s=cos(turn),sin(turn);P=lambda f,h,w:(x+f*c-w*s,y+h,z+f*s+w*c)
        low=pose in('坐','划','桨');hip=.30 if low else .80;top=tone(dress,.86) if not bare else skin
        # 划船时上身跟着桨前后晃，胯不动
        lean=.17 if pose=='划' else .10 if pose=='桨' else 0
        move=(lambda p:(-lean*max(0,p[1]-y-hip)/.85*(1 if pose=='划' else -1),0)) if lean else None;mat=SWING if lean else FOLK
        shoe=0x2a211c if not bare else skin
        for u in sides:
            if low:leg=[P(.0,hip-.04,u*.10),P(.34,hip+.12,u*.13),P(.52,.05,u*.12)]
            else:leg=[P(-.01,hip+.02,u*.085),P(.03+.03*u,.42,u*.105),P(-.01+.05*u,.06,u*.115)]
            self.tube(leg,[.092,.070,.052],legs if not bare else skin,1,FOLK,6,caps=False);foot=leg[-1];self.tube([plus(foot,mul((c,0,s),-.05)),plus(foot,mul((c,0,s),.16))],[.055,.040],shoe,1,FOLK,5)
        def body(levels,cols,N=8,f=0.,tier=1,crease=.2):
            """躯干、头、帽子：一层层（高，左右，前后，往前探）"""
            G=[[P(f+k+b*cos(2*pi*l/N),h,a*sin(2*pi*l/N)) for l in range(N+1)] for h,a,b,k in levels]
            self.mesh(G,lambda i,j:cols[min(i,len(cols)-1)](j) if callable(cols[min(i,len(cols)-1)]) else cols[min(i,len(cols)-1)],mat,tier,loop=True,hint=lambda q:(q[0]-x-f*c,1e-3,q[2]-z-f*s),crease=crease,core=lambda i,j,p:(x,p[1],z),uv=(lambda i,j,p:move(p)) if move else lambda i,j,p:(j*.12,levels[i][0]))
            rim=G[-1]
            for l in range(1,N-1):q=[rim[0],rim[l],rim[l+1]];self.face(q,cols[-1] if not callable(cols[-1]) else skin,mat,1.,tier,hint=up,uv=[move(p) for p in q] if move else None)
        h=hip;coat=top;dark=tone(top,.62)
        if bare:body([(h-.06,.15,.12,0),(h+.10,.165,.125,0),(h+.12,.150,.110,0),(h+.30,.170,.120,.01),(h+.46,.200,.125,.01),(h+.55,.150,.090,0),(h+.60,.062,.062,.0)],[0xb8ab92,0xb8ab92,top])
        else:body([(h-(.20 if not low else .02),.195,.165,0),(h+.0,.165,.135,0),(h+.14,.150,.120,0),(h+.18,.152,.122,0),(h+.34,.182,.135,.01),(h+.48,.205,.130,.01),(h+.56,.150,.095,0),(h+.62,.068,.068,.01)],[coat,coat,dark,coat,coat,coat,tone(0xd6cab0,.95)])
        # 头：下巴、脸颊、眉、顶；后脑和两鬓是头发
        hair=0x2a1f19;face=lambda j:skin if j in (0,1,6,7) else hair;H=h+.62;low_=lambda j:skin
        body([(H-.02,.055,.055,.005),(H+.05,.060,.070,.02),(H+.10,.078,.092,.02),(H+.17,.086,.100,.012),(H+.23,.080,.092,.005),(H+.28,.045,.050,.0)],[low_,low_,face,face,hair],f=.01)
        self.face([P(.115,H+.155,-.014),P(.115,H+.155,.014),P(.150,H+.105,.016),P(.150,H+.105,-.016)],tone(skin,1.12),mat,1.,2,hint=(c,.3,s),uv=[move(P(0,H,0))]*4 if move else None)
        kinds={'帽':([(H+.19,.225,.235,0),(H+.205,.23,.24,0),(H+.215,.105,.115,0),(H+.30,.095,.105,0),(H+.325,.06,.07,0)],[0x2c241f,0x352b24,0x40342b,0x463930]),
               '巾':([(H+.15,.094,.108,-.005),(H+.21,.098,.112,-.01),(H+.27,.075,.085,-.02),(H+.305,.03,.035,-.03)],[0xb9ad95,0xc3b79f,0xc8bda6]),
               '缠头':([(H+.16,.115,.128,0),(H+.205,.140,.150,0),(H+.255,.135,.145,0),(H+.30,.085,.095,0),(H+.32,.04,.05,0)],[0xbfb39a,0xcabfa8,0xbdb198,0xc6bba4]),
               '笠':([(H+.17,.33,.33,0),(H+.18,.335,.335,0),(H+.27,.15,.15,0),(H+.34,.03,.03,0)],[0x7c6a4a,0xa18c65,0xaa9670]),
               '红帽':([(H+.17,.096,.110,0),(H+.20,.100,.114,0),(H+.28,.085,.095,-.01),(H+.335,.045,.05,-.04)],[0x6a2620,0x7f2f27,0x86352c]),
               '布':([(H+.17,.094,.108,0),(H+.215,.094,.106,0),(H+.225,.07,.08,0)],[0xb9b09c,0xc0b7a3])}
        if hat in kinds:body(*kinds[hat],N=12 if hat in('帽','笠') else 8)
        def arm(u,hand,grab=None,m=None):
            sh=P(.01,hip+.50,.205*u);a=(move(sh) if move else (0,0));b=grab or a;mid=plus(mul(plus(sh,hand),.5),(-.03*c,-.075,-.03*s));e=((a[0]+b[0])/2,b[1]/2)
            if move or grab:
                self.swing(sh,mid,.115,top,a,e,m or SWING,1);self.swing(mid,hand,.085,skin if bare else top,e,b,m or SWING,1)
            else:
                self.tube([plus(sh,(0,.02,0)),mid],[.066,.054],top,1,FOLK,6);self.tube([mid,plus(mid,mul(diff(hand,mid),.82))],[.054,.043],top if not bare else skin,1,FOLK,6);self.tube([plus(mid,mul(diff(hand,mid),.80)),hand],[.030,.036],skin,1,FOLK,5)
        if pose=='划':
            # 两支长桨架在舷上：手在里、叶在外，绕舷边转
            for u in sides:
                w=self.breadth(2*(x+.1)/self.L)+.04;lock=(x+.62,self.H+self.rise(2*x/self.L)+.07,u*w)
                grip=(x+.46,y+hip+.34,u*.13);v=diff(lock,grip);tip=plus(lock,mul(v,1.75));tip=(tip[0]+.15,-.10,tip[2])
                g,t=(-.24,0),(.62,.50);self.swing(grip,lock,.075,flax,g,(0,0));self.swing(lock,tip,.07,flax,(0,0),t)
                q=plus(lock,mul(diff(tip,lock),.66));self.swing(q,tip,.22,0x86694a,(.41,.33),t,flat=.25);arm(u,grip,g)
        elif pose=='桨':
            w=(self.breadth(2*x/self.L)+.12)*side;a=P(.32,hip+.62,0);top_=(a[0],a[1],side*.16);tip=(x+.42,-.34,w+side*.1)
            g,t=(.05,0),(-.52,.55);self.swing(top_,tip,.06,flax,g,t);q=plus(top_,mul(diff(tip,top_),.62));self.swing(q,tip,.21,0x8a6136,(-.30,.34),t,flat=.2)
            arm(-side,top_,g);arm(side,plus(top_,mul(diff(tip,top_),.34)),(-.14,.18))
        elif pose=='橹':
            # 摇橹：橹架在船尾，手在里头横着推拉
            pivot=(-self.L*.475,self.H+self.rise(-.95)+.12,.10);grip=(x-.30,y+hip+.38,z+.05);v=diff(pivot,grip);tip=plus(pivot,mul(unit(v),2.7));tip=(tip[0],-.42,tip[2])
            g,t=(.26,0),(-.42,0);self.swing(grip,pivot,.085,0x9a7242,g,(0,0),SCULL);self.swing(pivot,tip,.09,0x9a7242,(0,0),t,SCULL)
            q=plus(pivot,mul(diff(tip,pivot),.4));self.swing(q,tip,.24,0x7f5c33,(-.17,0),t,SCULL,flat=.3)
            for u in sides:arm(u,plus(grip,(0,.03*u,.08*u)),g,SCULL)
        elif pose=='扛':
            for u in sides:arm(u,P(.05,hip+.92,.18*u))
            self.sack(x,y+hip+.93,z,.95)
        elif pose=='坐':
            for u in sides:arm(u,P(.34,hip+.10,.12*u))
        else:
            arm(-1,P(.12,hip+.02,-.24));arm(1,P(.34,hip+.24,.17))
    # ---- 船身
    def breadth(self,t):
        # 尖头的船，艏部收得匀一些，不要到最后才急着拐
        end=self.k.bow[0] if t>=0 else self.k.stern[0];return self.B*.5*(1-(1-end)*min(1,abs(t))**(min(self.k.full,1.95) if end<.13 else self.k.full))
    def rise(self,t):return (self.k.bow[1] if t>=0 else self.k.stern[1])*abs(t)**self.k.curve
    def floorY(self,t):return self.H-self.k.deck+self.rise(t)*.36
    def edge(self,t,s,h=0,d=0):return self.L*.5*t,self.H+self.rise(t)+h,s*(self.breadth(t)+d)
    def shell(self,t,s,j):
        k=self.k;f=(0,.29,.59,.77,.91,1)[j];y=f*(self.H+self.rise(t)+k.low)-k.low;rake=k.bow[2] if t>=0 else k.stern[2]
        return self.L*.5*t*(1-rake*abs(t)*(1-f)),y,s*self.breadth(t)*k.section[j]
    def hull(self):
        L,B,H,k=self.L,self.B,self.H,self.k;small=k.cells<11;cap=.071 if small else .112;cells=k.cells*(1 if small else 2)
        at=lambda j:.55*j/cells+.45*sin(j/cells*pi/2);T=[at(j) for j in range(-cells,cells+1)]                      # 两头分得密，弯才圆
        run=lambda i,j,p:(p[0],p[1]-.84*self.rise(2*p[0]/L));step=1 if small else 2
        # 舱底跟着艏艉的斜度往里收，不然会从船壳里戳出来
        def inner(t,s,w=.82,h=0.):
            y=self.floorY(t);f=(y+k.low)/(H+self.rise(t)+k.low);rake=k.bow[2] if t>=0 else k.stern[2];return L*.5*t*(1-rake*abs(t)*(1-f)),y+h,s*self.breadth(t)*w
        for s in sides:
            shell=[[self.shell(t,s,j) for j in range(6)] for t in T];skin=[k.bottom,tone(k.wood,.72),k.wood,k.paint,k.wood]
            self.mesh(shell,lambda i,j:skin[j],PLANK,0,uv=run,hint=(0,0,s),crease=.72)
            self.mesh([[inner(t,s),self.shell(t,s,5)] for t in T],tone(k.wood,.86),PLANK,0,uv=run,hint=(0,0,-s))
            deck=[[inner(t,s,.82*f,.044*(1-f)+(.05*(1-f*f) if not small else 0)) for f in (1,.75,.5,.25,0)] for t in T]
            self.mesh(deck,0x8f7a5e if not small else tone(k.wood,1.12),DECK,0,uv=lambda i,j,p:(p[0],p[2]),hint=up)
            for j in range(0,2*cells,step):
                a,b=T[j],T[j+step]
                for l in range(j,j+step):self.rod(self.edge(T[l],s),self.edge(T[l+1],s),cap*1.25,k.cap,0,round_=False)
                if k.ribs:
                    for level,color,r,tier in [(3,tar,cap,1),(4,k.cap,cap*.61,1),(2,0x39261c,cap*.88,2)]:
                        for l in range(j,j+step):self.rod(self.shell(T[l],s,level),self.shell(T[l+1],s,level),r,color,tier,round_=False)
                    if (j//step)%2==0:self.rod(inner(a,s),self.edge(a,s),cap*.83,oak,1,round_=False)
                if k.rail and not small and -.66<=a and b<=.74:
                    for l in range(j,j+step):self.rod(self.edge(T[l],s,k.rail),self.edge(T[l+1],s,k.rail),.09,k.cap,1,round_=False)
                    for v in [a,(a+b)*.5]:self.rod(self.edge(v,s),self.edge(v,s,k.rail+.02),.069,oak,1 if v==a else 2)
        for t in sides:
            for j in range(5):self.face([self.shell(t,-1,j),self.shell(t,1,j),self.shell(t,1,j+1),self.shell(t,-1,j+1)],k.paint if j==3 else k.wood,PLANK,.84,hint=(t,0,0))
            self.rod(self.edge(t,-1),self.edge(t,1),cap,k.cap,0,round_=False)
            if not small:
                for s in sides:
                    pts=[self.edge(t*u,d*s) for u,d in ((.75,0),(1,0),(1,1),(.75,1))];self.face(pts,0x8f7a5e,DECK,.92,uv=[(x,z) for x,y,z in pts],hint=up)
        for s in sides:self.rod(self.shell(1,s,1),self.edge(1,s,.10),cap*1.3,tar,0)
        if small:return
        # 舵：一块包铁的板，挂在艉柱上
        y1=H+self.rise(-1)*.16;self.rod((-.456*L,-.49,0),(-.505*L,H+self.rise(-1),0),.22,tar,0,round_=False)
        G=[[(-.459*L-.049*L*f-d,-.55+(y1+.55)*f,z) for d,z in ((0,.055),(.62-.40*f,.045),(.62-.40*f,-.045),(0,-.055))] for f in (0,.35,.7,1)]
        self.mesh(G,tone(k.wood,.7),PLANK,0,hint=lambda p:(-.2,0,p[2]),uv=lambda i,j,p:(p[1],p[0]),crease=.8)
        for f in (.25,.55,.85):
            p=(-.459*L-.049*L*f,-.55+(y1+.55)*f,0)
            for z in sides:self.rod(plus(p,(.12,0,z*.075)),plus(p,(-.5+.25*f,0,z*.065)),.05,0x2c2a29,2,IRON,False)
        for s in sides:
            for t in (-.61,.61):self.rod(self.edge(t,s,0,-.11),self.edge(t,s,.6,-.11),.16,tar,1,round_=False)
            # 锚：杆、横木、两只爪，吊在艏侧
            o=self.edge(.60,s,-.02,.20);foot=plus(o,(-.12,-1.25,-.02*s));self.rod(o,foot,.10,0x282927,1,IRON);self.rod(plus(o,(-.46,-.10,.03*s)),plus(o,(.46,-.10,.03*s)),.13,0x4a3a2c,1,round_=False)
            for d in sides:
                a=plus(foot,(d*.24,.07,0));b=plus(foot,(d*.42,.32,0));self.tube([foot,a,b],[.055,.05,.028],0x282927,1,IRON,5);self.face([plus(b,(-.10*d,-.12,-.09)),plus(b,(-.10*d,-.12,.09)),plus(b,(.03*d,.10,0))],0x2f302e,IRON,1.,2,hint=(-d,.4,0))
            self.ring_line(plus(o,(0,.09,0)),(0,0,1),.09,2,.04,0x2b2a28);self.cord(plus(o,(0,.16,0)),self.edge(.69,s,.45),.07,1,0x6d5c45)
    def thwarts(self,xs,col=0xa87c4c):
        for x in xs:self.box(x,self.H-.19,0,.28,.08,self.breadth(2*x/self.L)*1.86,col,0,DECK)
    def hoop(self,x,span,r,h,col,mat=CANE,lift=.45,tier=0,post=True):
        """拱形的篷：竹席一幅压一幅搭在竹骨上，两头开着，里头是暗的"""
        H=self.H;m=12;c=lambda u,j,d=0.:(x+u*span*.5,H+lift+(h+d)*sin(j*pi/m),(r+d)*cos(j*pi/m));n=max(2,round(span/.95));out=lambda p:(0,p[1]-H-lift+.01,p[2])
        for i in range(n):
            a,b=-1+2*i/n-.02,-1+2*(i+1)/n+.03;d=.016*(i%2);self.mesh([[c(u,j,d) for j in range(m+1)] for u in (a,b)],tone(col,.90+.13*((i*5)%3)/2),mat,tier,uv=lambda i,j,p:(p[0],j*.26*(r+h)/2),hint=out,crease=.4)
            self.tube([c(b,j,.03) for j in range(m+1)],[.022]*(m+1),tone(col,.55),1,CANE,4,caps=False)
        self.mesh([[c(u,j,-.035) for j in range(m+1)] for u in (-1,1)],tone(col,.40),mat,1,uv=lambda i,j,p:(p[0],j*.2),hint=lambda p:mul(out(p),-1),crease=.4)
        for u in (-1,1):self.tube([c(u,j,.02) for j in range(m+1)],[.034]*(m+1),tone(col,.62),0,CANE,5,caps=False)
        for j in (3,6,9):self.tube([c(-1,j,.04),c(1,j,.04)],[.020,.020],tone(col,.6),2,CANE,4)
        if post:
            for u in sides:
                for j in (0,m):a=c(u,j);self.rod(a,(a[0],H-.05,a[2]),.07,tar,0)
    def cabin(self,x0,x1,h,w,wall,roof,mat=CANE,crown=.3,window=True,over=.22):
        """艉楼或舱棚：四面板墙一圈暗窗，微拱的顶"""
        y=self.H-.10;mid=(x0+x1)*.5
        for s in sides:
            for f,g,c in ((-.2,.36,wall),(.36,.74,0x29302f if window else wall),(.74,1.,wall)):
                self.face([(x0,y+f*h,s*w),(x1,y+f*h,s*w),(x1,y+g*h,s*w),(x0,y+g*h,s*w)],c,PLANK,(.7,.7,.95,.95),hint=(0,0,s))
            n=max(3,round((x1-x0)/.75))
            for j in range(n+1):self.rod((x0+(x1-x0)*j/n,y-.1,s*(w+.03)),(x0+(x1-x0)*j/n,y+h,s*(w+.03)),.10,tone(wall,.7),1)
            for f in (.36,.74):self.rod((x0,y+f*h,s*(w+.03)),(x1,y+f*h,s*(w+.03)),.085,self.k.cap,1)
        for x,d in ((x0,-1),(x1,1)):
            for f,g,c in ((-.2,.30,wall),(.30,.78,0x262b2a),(.78,1.,wall)):self.face([(x,y+f*h,-w),(x,y+f*h,w),(x,y+g*h,w),(x,y+g*h,-w)],c,PLANK,.9,hint=(d,0,0))
            for u in (-1,-.33,.33,1):self.rod((x+d*.02,y,u*w),(x+d*.02,y+h,u*w),.10,tone(wall,.7),1)
        if window and h>.7:
            self.box(x1+.03,y+.02,0,.05,h*.92,min(.78,w*.9),tone(wall,.62),1,PLANK);self.box(x1+.06,y+h*.45,min(.28,w*.3),.03,.05,.05,0x2c2a28,2,IRON)
            for s in sides:
                k=max(4,round((x1-x0)/.22))
                for j in range(k+1):self.rod((x0+(x1-x0)*j/k,y+.36*h,s*(w+.015)),(x0+(x1-x0)*j/k,y+.74*h,s*(w+.015)),.026,tone(wall,.8),2)
        top=lambda u,v:(mid+u*((x1-x0)*.5+over),y+h+crown*(1-v*v)+.05,v*(w+over))
        self.mesh([[top(u,-1+j/5) for j in range(11)] for u in (-1,-.5,0,.5,1)],roof,mat,0,uv=lambda i,j,p:(p[0],p[2]*1.02),hint=up,crease=.3)
        for v in sides:self.rod(top(-1,v),top(1,v),.11,tone(roof,.6),0)
        for u in sides:
            for v0,v1 in ((-1,-.5),(-.5,0),(0,.5),(.5,1)):self.rod(top(u,v0),top(u,v1),.10,tone(roof,.6),1)
        return y+h+crown
    # ---- 帆。每种帆给一个面函数和一个收帆的位移
    def stow(self,start,fold):
        for j in range(start,len(self.points),32):
            x,y,z,u,v=struct.unpack_from('<3f2e',self.points,j);struct.pack_into('<3e',self.points,j+24,*fold((x,y,z),u,v))
    def sheet(self,a,b,deltaA,deltaB=(0,0,0),width=.052):
        start=len(self.points);self.cord(a,b,width,0);self.stow(start,lambda q,u,v:deltaA if hypot(*diff(q,a))<hypot(*diff(q,b)) else deltaB)
    def sail(self,surface,n,m,col,mat=CLOTH,fold=None,cols=None):
        """帆面。纹理坐标是米（旗子除外），撩上去时整张跟着走"""
        start=len(self.points);long=lambda f:sum(hypot(*diff(f((k+1)/4),f(k/4))) for k in range(4));Lu,Lv=(1.,1.) if mat==FLAG else (max(.1,max(long(lambda t:surface(t,.04)),long(lambda t:surface(t,.9)))),max(.1,long(lambda t:surface(.3,t))))
        G=[[surface(i/n,j/m) for j in range(m+1)] for i in range(n+1)]
        self.mesh(G,lambda i,j:tone(cols[i*len(cols)*2//n%len(cols)] if cols else col,.97+.03*sin(i*4.8)),mat,uv=lambda i,j,p:(i/n*Lu,j/m*Lv),crease=.2,ao=lambda i,j:(.84+.16*sin(pi*i/n)**.52)*(.93+.07*sin(pi*j/m)))
        if fold:self.stow(start,lambda q,u,v:fold(u/Lu,v/Lv))
    def rolled(self,Y,knots,r=.2,turns=1.15):
        """卷在桁上的帆：扎绳的地方勒细，中间鼓出来、略往下坠"""
        d=unit(diff(Y(1),Y(0)));a=unit(cross(d,up));b=cross(a,d)
        if b[1]<0:b=mul(b,-1)
        def at(u,v):
            w=abs(sin(pi*u*knots))**.6;R=r*(.50+.50*w)*(.45+.55*min(1,7*min(u,1-u)))*(1+.10*sin(9*u+7*v)*w);t=2*pi*turns*v+1.2
            return plus(Y(u),plus((0,-r*.72-.10*r*w-.03,0),plus(mul(a,R*cos(t)),mul(b,R*.92*sin(t)))))
        return at
    def furl(self,Y,knots,r=.2):
        """扎帆的绳，绕着桁一道道"""
        d=unit(diff(Y(1),Y(0)))
        for i in range(1,knots):self.ring_line(plus(Y(i/knots),(0,-r*.55,0)),d,r*.62+.02,2 if i%2 else 1,.045,0x7d6b50)
    def mast(self,x,h,banner=None,shrouds=True,w=.227,lean=0.):
        L,H=self.L,self.H;at=lambda y:x+lean*(y-H)
        self.tube([(x,H-.38,0),(at(h*.4),h*.4,0),(at(h*.728),h*.728,0)],[w*.55,w*.52,w*.44],0x7a5f45,0,SPAR,8);self.tube([(at(h*.70),h*.70,0),(at(h),h,0)],[w*.36,w*.22],0x8a6c4c,0,SPAR,6)
        for f in (.20,.32,.44,.56,.70,.735):
            y=max(H+.44,h*f);q=w*(.585 if f<.6 else .60);self.tube([(at(y),y,0),(at(y+.11),y+.11,0)],[q,q],tar if f>.6 else 0x4a3c30,1 if f>.6 else 2,LINE,8)
        if shrouds:
            for s in sides:
                def shroud(v,u):
                    t=2*x/L+.155*(v-.68);a,b=self.edge(t,s,.134,.013),(at(h*.751),h*.751,.069*s);return plus(a,mul(diff(b,a),u))
                for i in range(5):self.cord(shroud(i*.25,0),shroud(i*.25,1),.054 if i%4==0 else .033,0 if i%4==0 else 1,tar)
                for i in range(2,17):self.cord(shroud(0,i*.051),shroud(1,i*.051),.029,2)
        if banner:
            X=at(h);self.sail(lambda u,v:(X-u*1.96,h+.051-.467*v+.183*u*(v-.51)-.098*sin(pi*u),-.148*u+.13*u*sin(8*u)),7,2,banner,FLAG)
    def bundle(self,a,b,r,col=0xd8cbb0):
        """一直卷着不放的帆"""
        Y=lambda u:plus(a,mul(diff(b,a),u));F=self.rolled(Y,6,r*1.05);self.mesh([[F(i/24,j/9) for j in range(10)] for i in range(25)],col,CLOTH,uv=lambda i,j,p:(i*.2,j*.17),crease=.2,hint=lambda p:diff(p,plus(Y(max(0,min(1,sum(x*y for x,y in zip(diff(p,a),diff(b,a)))/sum(x*x for x in diff(b,a))))),(0,-r*.8,0))));self.furl(Y,6,r)
    def lateen(self,x,h,r,col,mast=True,banner=0xa03924,lean=0.,cols=None,steep=1.):
        """三角帆：一根斜桁吊在桅顶，帆脚收到船尾一侧"""
        if mast:self.mast(x,h,banner,lean=lean,shrouds=r>.62)
        X=x+lean*(h-self.H);a=(X-4.61*r,h+.54*r,-.69*r);b=(X+3.41*r,h-4.24*r*steep,.63*r);k=2/self.L
        self.rod(a,b,.10+.07*r,oak,0);self.cord(a,(X,h-.34,0),.05,0);self.cord(b,self.edge(min(.9,b[0]*k+.1),1),.041);self.cord((X,h-.44,0),self.edge(.86 if x>0 else -.09,-1),.054,0)
        drop=max(.6,min(4.96*r,a[1]-self.H-1.0))
        def P(u,v):
            q=plus(a,mul(diff(b,a),.016+.96*u));return plus(q,(v*r*(1-u)*.91,-.083-v*(drop*(1-u)+.29*r),r*(v*.52*sin(pi*u)+.84*sin(pi*v)*sin(pi*(.14+.86*u)))))
        Q=lambda u:plus(a,mul(diff(b,a),.016+.96*u));F=self.rolled(Q,8,.12+.09*r);G=lambda u,v:diff(F(u,v),P(u,v));self.sail(P,32,9,col,fold=G,cols=cols);self.furl(Q,8,.12+.09*r);self.sheet(P(0,1),self.edge(-.72 if x>-2 else -.94,-1),G(0,1))
    def batten(self,x,h,w,drop,col,lines=7,gap=8,ink=0x563924,fan=.3,banner=0xb12c21):
        """硬帆：一道道竹帆骨撑着，收帆时一层层落下来"""
        self.mast(x,h,banner)
        P=lambda u,v:(x+w*(u-.63)*(.91-fan*v*v)-.57*v,h-.85-(1-v)*drop+u*.46*(1+fan)+.24*v,.34*sin(pi*v)+u*.35+.18*sin(pi*u))
        G=lambda u,v:(0,-v*.71*(P(0,1)[1]-P(0,0)[1]),0);self.sail(P,6,lines,col,BATTENED,fold=G)
        for j in range(gap):
            v=j/(gap-1);start=len(self.points)
            for i in range(3):self.rod(P(i/3,v),P((i+1)/3,v),.096 if j in (0,gap-1) else .062,ink,0)
            self.stow(start,lambda p,a,b:G(0,v))
            if j%2==0:self.sheet(P(0,v),self.edge(-.81,1,.74),G(0,v),width=.038)
        for u in (0,1):self.sheet(P(u,1),(x,h,0),G(u,1))
    def square(self,x,h,w,drop,col,cols=None,yaw=.72,belly=.9,mast=True,banner=None):
        """横帆：一根横桁，帆往下兜风，收起来卷在桁上"""
        if mast:self.mast(x,h,banner)
        c,s=cos(yaw),sin(yaw);Y=lambda t:(x+w*t*s,h*.93,w*t*c);self.rod(Y(-1),Y(1),.17,oak,0)
        for t in sides:self.cord(Y(t),(x,h-.1,0),.046,0);self.cord(Y(t),self.edge(-.8,t,.3),.04,1)
        def P(u,v):
            q=Y((2*u-1)*.965);b=belly*sin(pi*u)*sin(pi*v*.9);return plus(q,(c*b+.05,-.08-v*drop,-s*b))
        Q=lambda u:Y((2*u-1)*.965);F=self.rolled(Q,8,.24);G=lambda u,v:diff(F(u,v),P(u,v));self.sail(P,32,9,col,fold=G,cols=cols);self.furl(Q,8,.24)
        for u in (0,1):self.sheet(P(u,1),self.edge(.3 if u else -.5,1 if u else -1,.2),G(u,1))
    def tanja(self,x,h,w,drop,col,cols=None,tripod=True,small=False):
        """斜挂的长方帆：上下两根桁，前低后高，收帆时卷到上桁"""
        r=.09 if small else .15
        for u in ((-1,0),(1,0),(0,1)) if tripod else ((0,0),):
            f=(x-.5+1.3*u[1],self.floorY(2*x/self.L),u[0]*.62) if tripod else (x,self.floorY(2*x/self.L),0);self.rod(f,(x,h,0),r,0xb08a52,0)
        t=.42;c,s=cos(t),sin(t);z=.42 if not small else .25
        P=lambda u,v:(x+.25+(u-.44)*w*c-v*drop*s*.55+.12*sin(pi*v),h-.25-(u-.44)*w*s-v*drop*c,z*(.6-.9*u)+.55*sin(pi*u)*sin(pi*v))
        for v in (0,1):
            start=len(self.points);self.rod(plus(P(0,v),(0,.04,0)),plus(P(1,v),(0,.04,0)),r*.8,0x9a7442,0)
            if v:G1=lambda p,a,b:diff(plus(P(.5,.08),(0,-.30,0)),P(.5,1));self.stow(start,G1)
        Q=lambda u:P(u,0);F=self.rolled(Q,7,.12 if small else .20);G=lambda u,v:diff(F(u,v),P(u,v));self.sail(P,28,9,col,fold=G,cols=cols);self.furl(Q,7,.12 if small else .20);self.sheet(P(0,1),self.edge(-.8,1),diff(P(.5,.08),P(.5,1)))
    # ---- 货舱：一口舱盖，留出走道，按给的几种货往两舷排
    def hatch(self,x,w=2.5,d=.45):
        """舱口：一圈高围板，里头是黑的，上面架格栅，掀开一角"""
        y=self.floorY(2*x/self.L)+.04;B=self.B*d;self.box(x,y,0,w-.1,.05,B-.1,0x0b0a09,0,SPAR)
        for s in sides:
            self.box(x,y,s*B*.5,w+.12,.34,.11,0x5f4a38,0,PLANK);self.box(x+s*w*.5,y,0,.11,.34,B+.12,0x5f4a38,0,PLANK)
        n=max(5,round(w/.24));m=max(4,round(B/.24));open_=w*.30
        for i in range(n+1):
            X=x-w*.5+w*i/n
            if X<x+w*.5-open_+.01:self.box(X,y+.30,0,.075,.055,B-.06,0x84694c,0 if i%2 else 1,OAR)
        for j in range(m+1):self.box(x-open_*.5,y+.325,-B*.5+B*j/m,w-open_,.045,.06,0x8e7354,1,OAR)
    def goods(self,x0,x1,kinds,d=.29):
        n=max(1,int((x1-x0)/1.15));j=0
        for s in sides:
            for i in range(n):
                x=x0+(i+.5)*(x1-x0)/n;y=self.floorY(2*x/self.L)+.03;z=s*self.B*d;q=kinds[j%len(kinds)];j+=1;r=self.r.uniform
                if q=='包':self.bale(x,y,z,.95,r(.5,.85),self.B*.17)
                elif q=='箱':self.crate(x,y,z,r(.75,1.),r(.5,.8),self.B*.17)
                elif q=='桶':self.barrel(x-.27,y,z,.29);self.barrel(x+.33,y,z,.29)
                elif q=='袋':
                    for a,b,h in ((-.3,0,0),(.34,.05,0),(0,0,.33)):self.sack(x+a,y+h,z+b)
                elif q=='瓮':
                    for a,b in ((-.32,-.05),(.2,.1),(.62,-.08)):self.jar(x+a,y,z+b,1.2)
    def rail_house(self,u):
        """垣立：弁才船两舷的一排细格子"""
        for s in sides:
            for j in range(-12,13):
                t=j/12*.52;self.rod(self.edge(t,s),self.edge(t,s,.62),.07 if j%3 else .11,0xc7a066,1 if j%3 else 0)
            for h in (.2,.41,.63):
                for j in range(-4,4):self.rod(self.edge(j*.13,s,h),self.edge((j+1)*.13,s,h),.07,0xcfaa70,0 if h>.6 else 1)
# ==== 二十种船 ====
def west_house(b,h=1.03,wall=None,roof=0x8f7a5e,k0=.458,k1=.184):
    x0,x1=-k0*b.L,-k1*b.L;top=b.cabin(x0,x1,h,b.B*.335,wall or b.k.wood,roof,DECK,.14);k=b.k
    for s in sides:
        for j in range(7):x=x0+(x1-x0)*j/6;b.tube([(x,top-.12,s*b.B*.35),(x,top+.06,s*b.B*.35),(x,top+.16,s*b.B*.35),(x,top+.32,s*b.B*.35)],[.035,.05,.032,.04],oak,1,SPAR,6,caps=False)
        b.rod((x0,top+.32,s*b.B*.35),(x1,top+.32,s*b.B*.35),.10,k.cap,round_=False)
    return top
def lantern(b,x,y,z,s=1.):
    """艉灯：六面玻璃，铁顶"""
    b.ring(x,y,z,.16*s,.16*s,[(0,.5),(.06*s,.8),(.08*s,.8)],[0x3a332b],1,6,IRON);b.ring(x,y+.08*s,z,.16*s,.16*s,[(0,.82),(.34*s,1.05)],[0xc9b98c],1,6,GLASS,sharp=True);b.ring(x,y+.42*s,z,.16*s,.16*s,[(0,1.2),(.10*s,.7),(.20*s,.12)],[0x3a332b],1,6,SPAR,sharp=True)
def bowsprit(b,out=.61,lift=.15):
    H,L=b.H,b.L;tip=(L*out,H+lift*L,0);b.rod((.325*L,H-.21,0),tip,.2,oak,0)
    for s in sides:b.cord(b.edge(.73,s),tip,.071,0)
    return tip
def ship3(b):
    L,B,H,k=b.L,b.B,b.H,b.k;top=west_house(b,1.75);y=top-.06
    # 艉楼上头：矮舱、后栏、舵轮前的小罩
    b.box(-.425*L,y,0,L*.055,.46,B*.52,k.paint,0,PLANK);b.box(-.425*L,y+.46,0,L*.062,.06,B*.56,k.cap,0,DECK)
    # 艉封板：一排窗，窗框、檐板、两侧的托柱，上头两盏灯
    def aft(Y,z,d=0.):
        r=H+k.stern[1];f=(Y+k.low)/(r+k.low);return -L*.5*(1-k.stern[2]*(1-f))-d,Y,z
    W=B*.5*k.stern[0];gilt=0xa3834f;y0,y1=H+.42,H+1.06
    for a,c,d,col in ((H+.02,H+.20,.10,k.cap),(H+.32,H+.40,.07,gilt),(H+1.10,H+1.20,.09,gilt),(H+1.38,H+1.50,.13,k.cap)):
        p=[aft(a,-W,d),aft(a,W,d),aft(c,W,d),aft(c,-W,d)];b.face(p,col,PLANK,1.,0,hint=(-1,0,0));q=[aft(c,-W,d),aft(c,W,d),aft(c,W),aft(c,-W)];b.face(q,col,PLANK,1.,1,hint=up);q=[aft(a,-W,d),aft(a,W,d),aft(a,W),aft(a,-W)];b.face(q,tone(col,.6),PLANK,.6,1,hint=(0,-1,0))
    n=5;w=2*W*.94/n
    for i in range(n):
        z=-W*.94+w*(i+.5);g=w*.36;b.face([aft(y0,z-g,.02),aft(y0,z+g,.02),aft(y1,z+g,.02),aft(y1,z-g,.02)],0x2b3a40,GLASS,1.,0,hint=(-1,0,0),uv=[(0,0),(.5,0),(.5,.6),(0,.6)])
        for u in (-1,0,1):b.rod(aft(y0,z+u*g,.05),aft(y1,z+u*g,.05),.045 if u==0 else .07,gilt,2 if u==0 else 1,round_=False)
        for v in (0,.5,1):b.rod(aft(y0+(y1-y0)*v,z-g,.05),aft(y0+(y1-y0)*v,z+g,.05),.05 if v==.5 else .07,gilt,2 if v==.5 else 1,round_=False)
    for i in range(n+1):z=-W*.94+w*i;b.tube([aft(y0-.06,z,.06),aft(y0+.12,z,.09),aft(y1-.1,z,.05),aft(y1+.05,z,.09)],[.055,.07,.045,.065],k.cap,1,SPAR,6)
    for z in sides:lantern(b,-.512*L,H+k.stern[1]+.12,z*W*.55,1.15);b.rod((-.495*L,H+k.stern[1]-.1,z*W*.55),(-.512*L,H+k.stern[1]+.14,z*W*.55),.05,0x33302d,1,IRON)
    # 舷侧：关着的炮门，舷梯踏板
    for s_ in sides:
        for t in (-.36,-.12,.12,.36):
            def out(dt,v,d=.03):
                q=[b.shell(t+dt,s_,j) for j in (2,3)];p=plus(q[0],mul(diff(q[1],q[0]),v));return p[0],p[1],p[2]+s_*d
            b.face([out(-.024,.10,.05),out(.024,.10,.05),out(.024,.92,.05),out(-.024,.92,.05)],tone(k.wood,.8),PLANK,1.,1,hint=(0,0,s_))
            for a,c in (((-.027,.04),(.027,.04)),((.027,.04),(.027,.98)),((.027,.98),(-.027,.98)),((-.027,.98),(-.027,.04))):b.rod(out(*a,.05),out(*c,.05),.06,tone(k.wood,.55),2,round_=False)
            for u in (-.013,.013):b.rod(out(u,.15,.075),out(u,.95,.075),.045,0x2b2a29,2,IRON,False)
        for i in range(7):p=b.shell(.02,s_,2);q=b.shell(.02,s_,5);r=plus(p,mul(diff(q,p),i/6.5));b.box(r[0],r[1],r[2]+s_*.07,.5,.06,.15,k.cap,2,OAR)
    b.hatch(1.7);b.goods(-1.7,.6,'箱包');b.goods(3.,6.,'桶袋');tip=bowsprit(b);prev=None
    # 甲板上的家什：绞盘、水泵、盘着的缆、系缆桩
    y=b.floorY(.36)+.07;b.tube([(3.55,y+.34,-.95),(3.55,y+.34,.95)],[.17,.17],0x6f5740,1,SPAR,8)
    for z in (-1,0,1):b.box(3.55,y-.03,z*1.02,.24,.62,.14,0x5a4634,1,PLANK)
    for j in range(4):a=j*pi/2+.4;b.rod((3.55,y+.34,.5),(3.55+.62*cos(a),y+.34+.62*sin(a),.5),.05,0x8a7050,2,OAR)
    b.rod((-1.75,b.floorY(-.17),.55),(-1.75,b.floorY(-.17)+.95,.55),.20,0x5d4937,1);b.rod((-1.95,b.floorY(-.17)+.88,.55),(-1.1,b.floorY(-.17)+1.18,.55),.055,0x33302d,1,IRON)
    for x,z in ((-2.5,.9),(2.95,-1.95),(6.6,.55),(6.4,-.7)):b.coil(x,b.floorY(2*x/L)+.07,z,.27)
    for x in (-.35,5.2):
        for z in (-.62,.62):b.rod((x,b.floorY(2*x/L),z),(x,b.floorY(2*x/L)+.85,z),.13,0x5d4937,1,round_=False)
        b.rod((x,b.floorY(2*x/L)+.70,-.85),(x,b.floorY(2*x/L)+.70,.85),.11,0x6b543e,1,round_=False)
    for x,h,w in [(-5.96,12.1,2.88),(-.87,16.7,5.45),(5.65,14.15,4.05)]:
        b.mast(x,h,0x9d3122)
        if prev:b.cord(prev,(x,h-.73,0),.059,0)
        prev=(x,h-.73,0);b.ring(x,h*.700,0,.60,.56,[(0,.42),(.20,.92),(.24,1),(.31,1)],[0x5b4837,0x5b4837,0x4a3b2e],0,12,sharp=True)
        for j in range(10):a=j*pi/5;b.rod((x+.56*cos(a),h*.700+.3,.52*sin(a)),(x+.58*cos(a),h*.700+.62,.54*sin(a)),.045,oak,2)
        b.ring_line((x,h*.700+.62,0),(0,1,0),.56,1,.05,0x6d5842,12)
        for y,r in [(h*.622,w),(h*.851,w*.68)]:
            Y=lambda t:(x+r*.725*t,y,r*.69*t);b.rod(Y(-1),Y(1),.174,oak,0)
            for t in sides:b.cord(Y(t),(x,h-.58,0),.048,0);b.cord(Y(t),b.edge(2*x/L-.18,t,.55),.043,1)
            if x>-4:
                deep=h*(.20 if y>h*.7 else .27)
                def P(u,v):
                    q=Y((2*u-1)*(.963+(.123 if y>h*.7 else .02)*v));bow=.94*sin(pi*u)*sin(pi*v*.92);return plus(q,(bow*.69,-.071-v*(deep-.4*sin(pi*u)),.725*-bow))
                R=.24 if y<h*.7 else .19;Q=lambda u:Y((2*u-1)*.963);F=b.rolled(Q,7,R);G=lambda u,v:diff(F(u,v),P(u,v));b.sail(P,28,9,0xd8cbb0,fold=G);b.furl(Q,7,R)
                if y>h*.7:
                    for u in (0,1):b.sheet(P(u,1),(x+w*.69*(2*u-1),h*.62,w*.65*(2*u-1)),G(u,1))
            else:b.bundle(Y(-.96),Y(.96),.2)
    b.cord(prev,tip,.068,0)
    f=b.floorY(0);b.man(-2.3,f+.05,-1.55,0x53636b);b.man(4.4,b.floorY(.45)+.05,.9,cream,'巾',turn=2.4);b.man(2.9,f+.05,-1.9,0xad462b,'红帽','扛',1.5);b.man(-6.3,top+.03,.75,0x3c4a5c)
def kaag(b):
    L,B,H=b.L,b.B,b.H;top=b.cabin(-.40*L,-.21*L,.78,B*.30,0x3d5a49,0x4b4f4c,DECK,.12)
    # 两舷各挂一块披水板，靠泊时吊着
    for s in sides:
        n=18;c=(.4,H-.42,s*(B*.5+.11));rim=[(c[0]+1.25*cos(2*pi*j/n)*(1 if cos(2*pi*j/n)<0 else .8),c[1]+.62*sin(2*pi*j/n),c[2]) for j in range(n)]
        for j in range(n):
            for d in sides:b.face([(c[0],c[1],c[2]+d*.05),(*rim[j-1][:2],c[2]+d*.05),(*rim[j][:2],c[2]+d*.05)],0x4a3324,PLANK,.9,hint=(0,0,d))
            b.rod(rim[j-1],rim[j],.10,0x8a6238,1)
        b.cord((c[0]-1,c[1]+.5,c[2]),b.edge(-.3,s,.1),.06)
        for a in (-.35,.0,.35):b.rod((c[0]+.95*cos(a),c[1]+.62*.9*sin(a),c[2]+s*.07),(c[0]-1.05*cos(a),c[1]+.62*.9*sin(a),c[2]+s*.07),.045,0x2c2a28,2,IRON,False)
    b.deck_gear((4.7,.75),((-2.0,-.9),(5.3,-.7)),(2.2,1.1),(-3.6,3.6),(-6.6,H+1.0,-.9,.85),(-2.4,4.2,-1.55))
    x,h=1.9,9.2;b.mast(x,h,0xc9552d,w=.24);hoist=H+.9
    a=(x-.12,h*.80,0);t=(x-.12,hoist,0);p=(x-5.5,h*1.10,.9);c=(x-5.9,hoist+.25,1.5)
    def P(u,v):
        q=plus(mul(plus(a,mul(diff(p,a),u)),1-v),mul(plus(t,mul(diff(c,t),u)),v));return plus(q,(0,0,.75*sin(pi*u)*sin(pi*min(1,v*.85+.1))))
    G=lambda u,v:diff((x-.24-.30*(.45+.55*abs(sin(pi*v*5))**.6)*(.5-.5*cos(2*pi*u*1.4)),h*.80-(h*.80-hoist)*v+.1*u,.26*(.45+.55*abs(sin(pi*v*5))**.6)*sin(2*pi*u*1.4)),P(u,v))
    b.sail(P,10,20,0xb0633c,fold=G,cols=(0xb0633c,0xa95c37,0xba6c42));start=len(b.points);b.rod((x-.2,hoist+.3,.1),p,.13,oak,0);b.stow(start,lambda q,u,v:diff((x-.45,h*.92,.22),p) if q[1]>h*.7 else (0,0,0))
    b.sheet(c,(-.44*L,H+.5,.5),G(1,1));tip=(L*.5,H+.95,0)
    J=lambda u,v:plus(mul((x,h*.78,0),1-v),mul(plus(mul((x+.5,H+.8,.55),1-u),mul(tip,u)),v));JG=lambda u,v:diff((x+.2+.1*u,h*.78-v*2.6,.1),J(u,v));b.sail(J,5,5,0xd9c19a,fold=JG);b.cord((x,h*.8,0),tip,.06,0)
    b.hatch(-.2,2.6,.42);b.goods(-1.6,1.,'桶箱',.30);b.goods(3.,4.6,'袋',.22)
    b.rod((-.5*L-.1,H+.9,0),(-.36*L,H+1.15,.18),.12,0xc9572e,0);b.man(-.44*L,H+b.rise(-.88)+.03,.55,0x3f5568,turn=.2);b.man(2.8,b.floorY(.4)+.04,-1.0,0x7a4a34,'红帽',turn=2.2);b.man(.9,b.floorY(.1)+.04,1.6,0xc9b48c,'帽','扛',-1.6)
def wherry(b):
    H=b.H;b.thwarts((-3.2,-2.3,-.65,.95,2.3));f=b.H-b.k.deck+.04
    b.man(-.75,f+.02,0,0xd6c6a2,'帽','划');b.man(.95,f+.02,0,0x5d6d78,'红帽','划');b.man(-2.35,f+.02,.32,0x7c2f2a,'帽','坐');b.man(-2.4,f+.02,-.36,0x8d7f9c,'巾','坐');b.crate(2.6,f,.0,.62,.42,.5);b.sack(3.05,f,.1,.8)
    b.rod((-4.35,H-.2,0),(-4.4,H+.55,0),.12,tar);b.cord(b.edge(.95,0,.05),(3.1,H-.1,.1),.05,1,flax)
    b.small_gear((-3.4,.25),(1.9,.35),(-3.0,.6,-.62),(-2.2,1.4))
    for x in (-.75+.62+.1,.95+.62+.1):
        for s in sides:b.box(x,H+b.rise(2*x/b.L)+.02,s*(b.breadth(2*x/b.L)+.02),.34,.06,.10,0x5a4634,1,PLANK)
def barge(b):
    H,L,B=b.H,b.L,b.B;f=b.H-b.k.deck+.09
    # 舱两边的走道板、横梁、船头船尾的铺板
    for s in sides:
        for i in range(8):x0=-3.3+.83*i;b.box(x0+.41,H-.13,s*B*.435,.80,.055,.40,tone(0x8f7a5e,b.r.uniform(.8,1.08)),0,DECK)
        b.box(0,f-.06,s*B*.345,6.7,H-f-.02,.07,0x5a4736,0,PLANK)
    for x in (-3.35,3.35):b.box(x,H-.36,0,.14,.30,B*.80,0x4f3e30,0,PLANK)
    b.barrel(-1.75,f,.72,.31);b.barrel(-1.05,f,.74,.31);b.barrel(-1.42,f,.10,.31);b.barrel(-2.15,f,.06,.31)
    b.crate(-1.55,f,-.66,1.05,.72,.72);b.crate(-1.65,f+.735,-.62,.74,.46,.56,0x86684a);b.crate(-2.75,f,-.45,.86,.62,.82)
    b.bale(-.05,f,.62,1.10,.60,.74);b.bale(.02,f,-.62,1.12,.62,.78);b.bale(-.02,f+.60,.06,1.08,.56,.80);b.bale(-2.9,f,.62,.82,.55,.7,0x96835e)
    for x,z,h in ((1.05,.62,0),(1.75,.66,0),(1.1,.12,0),(1.85,.14,0),(1.40,.42,.33),(1.55,-.02,.32),(1.02,-.45,0),(1.80,-.42,0)):b.sack(x,f+h,z,.98,(0xc9b592,0xbba67f,0xd2c2a2)[int(x*7+z*9)%3])
    # 盖在后半截货上的油布：四角垂下来，拿绳扎着
    G=[[(1.72+1.40*(i/9),f+.60-.05*sin(pi*i/9*3)**2-.60*max(0,abs(j/12*2-1)-.62)**.8*1.25*(1+.12*sin(i*2.3))-.10*abs(i/9*2-1)**4,-1.02+2.04*j/12) for j in range(13)] for i in range(10)]
    b.mesh(G,0x6d6a5c,SACK,0,hint=up,uv=lambda i,j,p:(p[0],p[2]),crease=.2);b.box(2.42,f,0,1.1,.50,1.45,0x6d543c,0,PLANK)
    for i in (2,5,7):
        for p,q in zip(G[i],G[i][1:]):b.cord(plus(p,(0,.025,0)),plus(q,(0,.025,0)),.035,2)
    for x,z in ((-4.05,.62),(4.15,-.55)):b.coil(x,H+b.rise(2*x/L)*.36-.36,z,.24)
    b.box(3.9,H-.16,0,.75,.06,B*.66,0x877055,0,DECK);b.box(-4.0,H-.16,0,.95,.06,B*.66,0x877055,0,DECK)
    # 撑篙的在船头，掌长桨的在船尾
    b.man(3.85,H-.09,.45,0xa3947a,'帽',turn=-.4);b.swing((3.60,H+2.5,.72),(4.5,-.5,1.95),.07,flax,(0,0),(0,0));b.man(-3.75,H-.09,.05,0x4d5d66,'帽','橹')
    for s in sides:
        for x in (4.55,-4.6):q=H+b.rise(2*x/L);b.box(x,q-.10,s*.8,.15,.36,.15,0x4a3b2e,0,PLANK);b.rod((x-.24,q+.16,s*.8),(x+.24,q+.16,s*.8),.09,0x4a3b2e,1)
        # 舷外的草绳碰垫
        for x in (-2.4,0,2.4):
            p=b.edge(2*x/L,s,-.30,.10);b.tube([plus(p,(0,-.24,0)),plus(p,(0,-.05,0)),plus(p,(0,.18,0))],[.07,.115,.06],0x6d5c43,1,LINE,8);b.cord(plus(p,(0,.16,0)),b.edge(2*x/L,s,.03),.04,2)
def smack(b):
    H,L=b.H,b.L;f=b.H-b.k.deck+.04;x,h=.9,6.9;b.mast(x,h,None,w=.19)
    # 四角帆：斜桁吊在桅上，前短后长
    a=(x+1.25,h*.80,-.35);p=(x-2.7,h*1.03,.35);t=(x+1.4,H+.75,-.3);c=(x-3.2,H+.95,.85);b.rod(a,p,.12,oak,0)
    P=lambda u,v:plus(plus(mul(plus(a,mul(diff(p,a),u)),1-v),mul(plus(t,mul(diff(c,t),u)),v)),(0,-.06,.6*sin(pi*u)*sin(pi*v*.9)));Q=lambda u:P(u,0);F=b.rolled(Q,6,.17);G=lambda u,v:diff(F(u,v),P(u,v));b.furl(Q,6,.17)
    b.sail(P,24,9,0x9f5a3c,fold=G,cols=(0xa86244,0x9b5638,0xb06b4a));b.sheet(P(1,1),b.edge(-.8,1),G(1,1));b.sheet(P(0,1),b.edge(.62,-1),G(0,1))
    b.thwarts((-2.6,-.6,2.3));b.net(-1.7,f,.35,1.5,1.3);b.basket(-.1,f,-.75);b.basket(.45,f,.75);b.basket(-.35,f,.95,.9,0xa9b4b6);b.barrel(2.9,f,.3,.27)
    b.man(-3.4,f,.05,0x3d5a6c,'红帽','坐');b.man(-1.2,f,-.8,0xc4b38d,'帽',turn=1.4);b.man(1.9,f,-.35,0x6d4a35,'巾',turn=3.)
    b.small_gear((3.6,-.2),(-2.9,.55),(-3.4,.2,-1.05),(-2.2,1.6));b.coil(-2.35,f,-.75,.2)
def tartane(b):
    west_house(b,.95);b.hatch(.35,2.);b.goods(-1.6,.8,'桶瓮');b.goods(2.4,4.,'包');bowsprit(b,.60,.10);b.lateen(1.75,9.6,1.,0xe0c39a)
    f=b.floorY(0)+.04;b.man(-1.75,f,-.95,0x53636b,'红帽');b.man(2.9,b.floorY(.4)+.04,.35,cream,'巾',turn=2.);b.man(.9,f,1.35,0xa9763d,'帽','扛',-1.2)
    b.deck_gear((4.7,.7),((-2.6,.95),(5.0,-.55)),(3.4,-1.1),(-3.2,3.0),(-.505*b.L,b.H+b.k.stern[1]+.05,0,.9),(-2.6,3.6,1.5))
def xebec(b):
    top=west_house(b,1.25,0x7a5230,0x9a7748);b.hatch(.9,2.4);b.goods(-1.9,.5,'袋桶');b.goods(3.6,5.6,'箱瓮');bowsprit(b,.66,.06)
    b.lateen(.7,12.2,1.12,0xe4cda2);b.lateen(-4.9,9.4,.74,0xdcc498,banner=0xc49a51);f=b.floorY(0)+.04
    b.man(-2.1,f,-1.3,0x2f6266,'缠头');b.man(3.1,f,1.2,cream,'红帽',turn=2.6);b.man(1.9,f,-1.65,0xad462b,'缠头','扛',1.5);b.man(-5.8,top+.35,.5,0x7b3d63,'缠头')
    b.deck_gear((6.0,.8),((-3.0,1.2),(6.6,.5)),(2.6,-1.6),(-4.0,3.6),(-.505*b.L,b.H+b.k.stern[1]+.05,0,1.0),(-2.8,4.8,1.95))
def gondola(b):
    H,L=b.H,b.L;b.thwarts((-1.0,1.1),0x4a2a22);f=b.H-b.k.deck+.04;b.hoop(-.1,1.9,.60,.85,0x25211f,CANE,.32)
    b.box(-.75,f,0,.55,.34,.85,0x7d2430,0)
    for j in range(6):b.rod((L*.492,H+1.0+j*.10,0),(L*.525,H+1.0+j*.10,0),.05,0xd0d0c8,2,IRON)
    b.rod((L*.485,H+.6,0),(L*.50,H+1.65,0),.12,0xcfd0ca,0,IRON);b.rod((L*.50,H+1.62,0),(L*.47,H+1.72,0),.12,0xcfd0ca,1,IRON)
    # 站着摇单桨的船夫
    b.man(-3.35,f+.16,.12,0xe6dcc6,'帽','站',.25,legs=0x2c3440);g,t=(.20,0),(-.55,.35);grip=(-2.98,H+1.0,.32);lock=(-2.75,H+.55,.74);tip=(-4.1,-.35,2.1)
    b.swing(grip,lock,.07,flax,g,(0,0));b.swing(lock,tip,.075,flax,(0,0),t);b.swing(plus(lock,mul(diff(tip,lock),.7)),tip,.2,0xa97b45,(-.38,.24),t,flat=.25);b.rod((-2.75,H-.02,.60),lock,.09,tar)
    b.man(.95,f,.1,0x8c3a4a,'帽','坐',pi)
    for s in sides:b.sail(lambda u,v,s=s:(-.95+.03*sin(9*u),H+.95-v*.75,s*(.10+.42*u)),4,2,0x5a1f26,CLOTH)
    b.small_gear((-2.4,-.2),None,(-1.6,2.6,.52));b.tube([(-2.75,H+.02,.58),(-2.78,H+.32,.70),(-2.68,H+.56,.74),(-2.86,H+.62,.70)],[.05,.045,.05,.03],0x5a4030,1,OAR,6)
    for x in (-1.9,1.9):
        for s in sides:b.ring(x,H+.02,s*(b.breadth(2*x/L)),.07,.07,[(0,.6),(.08,1),(.16,.5)],[0xb8954a],1,8,SKIN)
def caique(b):
    H=b.H;b.thwarts((-2.2,-.75,.7,2.1),0xc49a62);f=b.H-b.k.deck+.04
    for x,c in ((-.85,0xf0e8d6),(.6,0xe6ddc8),(2.0,0xf0e8d6)):b.man(x,f,0,c,'红帽','划')
    b.box(-2.85,f,0,1.25,.09,1.05,0x8d2b2b,0,CANE);b.box(-3.3,f+.08,0,.3,.3,.95,0xb1433a,1);b.man(-2.75,f+.08,.0,0x2f5d63,'缠头','坐',0)
    for s in sides:b.rod(b.edge(.72,s,.02),b.edge(.96,0,.12),.07,0xd9ac52)
    b.small_gear((3.2,.0),(-1.5,.38),None,(-2.4,1.8));b.tube([b.edge(.93,0,.06),b.edge(.99,0,.30),b.edge(1.0,0,.52)],[.07,.05,.02],0xb8954a,1,SKIN,8)
    for j in range(5):b.rod((-3.42+.27*j,f+.10,-.46),(-3.42+.27*j,f+.10,.46),.035,0xb89a50 if j%2 else 0x2f4a55,2,CANE,False)
def dhow(b):
    H,L,B=b.H,b.L,b.B;top=b.cabin(-.455*L,-.24*L,1.25,B*.32,0x7b5231,0xb1905e,CANE,.16)
    for s in sides:
        for j in range(6):b.rod((-.50*L+j*.62,top+.1,s*B*.33),(-.50*L+j*.62,top+.62,s*B*.33),.07,0xb98b52)
        b.rod((-.50*L,top+.62,s*B*.33),(-.29*L,top+.62,s*B*.33),.10,0xc79a5e,0)
    for j in range(5):b.rod((-.497*L,H+.55+j*.33,-B*.24),(-.497*L,H+.55+j*.33,B*.24),.07,0xd1a96b if j%2 else 0x4f6d63,1)
    b.rod(b.edge(1,0,-.1),(L*.545,H+1.95,0),.24,0x6a452a,0);b.lateen(1.1,11.6,1.24,0xe7d6b2,lean=.085,banner=0xa8322a);b.lateen(-5.1,8.0,.60,0xddcaa4,banner=None)
    b.goods(-2.2,.4,'瓮包');b.goods(2.4,5.,'袋包');b.hatch(1.,2.2,.36);b.hoop(-2.9,1.7,1.35,.62,0xb59768,CANE,.75)
    f=b.floorY(0)+.04;b.man(-1.6,f,1.5,0xe9e0cc,'缠头',turn=.8,skin=0x8b5a38,legs=0xe9e0cc);b.man(3.7,b.floorY(.45)+.04,-.9,0x8b2f2b,'布',turn=2.4,skin=0x7a4c2f,bare=True);b.man(.2,f,-1.75,0xd8ccb2,'缠头','扛',1.4,skin=0x8b5a38);b.man(-6.5,top+.1,.2,0x31586b,'缠头',skin=0x8b5a38)
    b.deck_gear((5.7,.75),((-3.6,1.2),(6.2,-.4)),(3.0,1.2),(-4.2,3.4),None,(-1.8,5.0,-1.95));b.jar(5.0,b.floorY(.57)+.05,1.0,1.4,0x8a6a48)
    for s in sides:
        for j in range(9):b.ring(-.505*L+.02,H+.62+(j%2)*.20,s*(.10+.20*j)*.62,.07,.07,[(0,.5),(.07,1),(.14,.5)],[0xb08d54],2,6,SKIN)
def machwa(b):
    f=b.H-b.k.deck+.04;b.thwarts((-2.5,-.4,2.2));b.lateen(.7,6.1,.62,0xe2cfa8,lean=.09,banner=None);b.net(-1.5,f,.2,1.35,1.1);b.basket(.1,f,.55,.9);b.basket(1.5,f,-.35,.9,0xa9b4b6);b.jar(2.7,f,.2,1.1)
    b.man(-3.2,f,.05,0xe6dcc6,'缠头','坐',0,skin=0x85563a);b.man(-.4,f,-.55,0x6f8a5c,'缠头',turn=1.5,skin=0x7a4c2f,bare=True);b.man(1.9,f,.3,0xa3542e,'布',turn=2.8,skin=0x7a4c2f,bare=True)
    b.small_gear((3.3,-.25),(-2.7,.4),(-3.2,.4,.80),(-1.8,1.6))
def dugout(b):
    f=b.H-b.k.deck+.04
    for i,x in enumerate((-3.1,-1.9,1.1,2.2,3.2)):b.man(x,f,0,(0xb04a2c,0xd8c39a,0x2f5a73,0xc88f3a,0x8d3b2c)[i],('布','光','巾','光','布')[i],'桨',0,0x573723,0x573723,1 if i%2 else -1,True)
    b.basket(-.75,f,.05,.95,0xc87b2e);b.basket(-.1,f,-.05,.95,0x7f9a4a);b.sack(.45,f,0,.85)
    b.small_gear(None,None,(-1.5,1.9,.38));b.basket(.95,f,.05,.55,0xa98a3c)
def outrigger(b):
    H=b.H;f=b.H-b.k.deck+.04
    for s in sides:
        z=s*2.25
        for x in (-1.7,1.6):b.rod((x,H+.12,0),(x,H+.22,s*1.35),.10,0xb58a50,0);b.rod((x,H+.22,s*1.35),(x,.10,z),.09,0xb58a50,0)
        for j in range(4):
            q=lambda t:(-3.1+6.2*t,.03+.34*max(0,2*abs(t-.5)-.55),z);b.rod(q(j/4),q((j+1)/4),.19,0xc4a062,0)
    b.tanja(.7,5.3,3.7,3.1,0xcbb078,small=True,tripod=False);b.man(-3.1,f,0,0xa3542e,'笠','坐',0,0x8a5a38,0x8a5a38,bare=True);b.man(-1.0,f,0,0x3d6a6c,'布','坐',0,0x8a5a38,0x8a5a38,bare=True);b.basket(2.1,f,0,.85);b.basket(-2.1,f,0,.8,0xa9b4b6)
    b.small_gear((3.2,.0),(-.2,.0),(-2.6,.8,.40))
    for s in sides:
        for x in (-1.7,1.6):b.ring_line((x,.16,s*2.25),(1,0,0),.14,1,.05);b.ring_line((x,H+.16,s*.55),(0,0,1),.09,1,.045)
def perahu(b):
    H,L,B=b.H,b.L,b.B;b.cabin(-.30*L,.02*L,.82,B*.36,0x8d6a3e,0xa58a55,CANE,.62,True,.3)
    for s in sides:
        # 船尾两舷各一支舵，上头架一圈平台
        b.rod((-.41*L,H+1.0,s*(B*.36)),(-.47*L,-.7,s*(B*.42)),.13,oak,0);b.box(-.462*L,-.75,s*B*.42,.55,1.0,.08,0x5b3f28,0);b.rod(b.edge(-.72,s,.45),b.edge(-.98,s,.2),.09,0xc49b62)
        b.rod(b.edge(.70,s,.42),b.edge(.96,0,.35),.10,0xc49b62)
    b.box(-.43*L,H+.52,0,1.7,.09,B*.62,0xb18a55,0,DECK);b.rod(b.edge(1,0),(L*.565,H+1.75,0),.17,0x4a3423,0);b.tanja(1.5,9.4,8.4,5.3,0,cols=(0xdcc79c,0xcfb689,0xe2cfa6))
    b.goods(2.2,4.3,'袋瓮',.24);b.man(-.44*L,H+.62,.4,0x7a2f3a,'布',turn=.1,skin=0x93623e);b.man(3.1,b.floorY(.4)+.04,-.3,0x2f5a5e,'笠',turn=2.5,skin=0x93623e,bare=True);b.man(4.7,b.floorY(.62)+.04,.2,0xc79a4a,'布','坐',0,0x93623e)
    b.deck_gear(None,((5.2,.5),(2.9,-1.2)),(3.7,1.1),(-3.6,2.8),None,(1.6,5.0,-1.5));b.jar(5.4,b.floorY(.74)+.05,-.45,1.2)
def attap(b):
    f=b.H-b.k.deck+.04;b.thwarts((-2.4,1.9,3.0));b.hoop(-.3,2.9,.92,.62,0xa58a55,CANE,.50);b.man(-3.0,f,0,0x3d6a6c,'笠','桨',0,0x93623e,0x5b4a3a,1);b.man(2.1,f,0,0xb0532f,'布','桨',0,0x93623e,0x93623e,-1,True)
    b.basket(-.9,f,.1,.95,0xc87b2e);b.basket(-.1,f,-.2,.95,0x7f9a4a);b.jar(.55,f,.2,1.1);b.basket(3.0,f,.05,.8,0xd9b34a)
    b.small_gear((3.6,-.1),(1.3,.4),(-2.2,1.6,-.62),(-2.0,1.8))
def junk(b):
    H,L,B=b.H,b.L,b.B;top=b.cabin(-.47*L,-.20*L,1.45,B*.36,0x7b3a26,0x5a5146,CANE,.26);b.box(-.43*L,top-.02,0,1.7,.62,B*.52,0x8a3d28,0,PLANK);b.box(-.43*L,top+.6,0,2.1,.1,B*.62,0x4d463d,0,CANE)
    # 船头一对船眼，艉封板一道彩
    for s in sides:
        q=b.shell(.80,s,4);n=(q[0],q[1]-.12,q[2]+s*.06)
        for r,c,d in ((.30,0xece2c8,0),(.15,0x1c1a19,.02)):
            rim=[(n[0]+r*1.25*cos(2*pi*j/9)-.0,n[1]+r*.8*sin(2*pi*j/9),n[2]+s*(d-.10*cos(2*pi*j/9)*r*3.2)) for j in range(9)]
            for j in range(9):b.face([(n[0],n[1],n[2]+s*(d+.01)),rim[j-1],rim[j]],c,SKIN,1.,1,hint=(0,0,s))
    b.batten(1.25,11.7,6.8,5.7,0xd9ab76);b.batten(-L*.27,8.9,4.1,3.7,0xc89c6b);b.batten(L*.36,8.2,3.3,3.5,0xd2a672,6,7,banner=None);b.goods(-2.2,.3,'瓮箱');b.goods(2.4,4.4,'包袋');b.hatch(1.2,2.,.4)
    f=b.floorY(0)+.04;b.man(-1.9,f,-1.2,0x2f4f6d,'笠');b.man(3.3,f+.1,1.0,0x6b7f8a,'笠',turn=2.5);b.man(.1,f,1.7,0x8a6b45,'笠','扛',-1.4);b.man(-6.4,top+.68,.3,0x4a2f38,'帽')
    b.deck_gear((5.9,.95),((-2.9,1.3),(4.9,-.8),(6.5,.7)),(2.5,-1.5),(-4.2,0,3.8),(-.50*L,top+.55,-.9,1.1),(-1.6,4.6,1.95))
    # 艉封板的彩绘、水柜、小神龛
    for z,c in ((-.9,0x9a4a34),(0,0x9c8246),(.9,0x3c6458)):b.ring(-.505*L-.06,H+.75,z,.05,.34,[(0,.35),(.14,.85),(.34,1),(.54,.85),(.68,.35)],[c],1,12,SKIN)
    b.barrel(-3.0,f,-1.35,.36);b.box(-3.25,f,.2,.5,.8,.6,0x7c3428,1,PLANK);b.box(-3.25,f+.8,.2,.7,.10,.8,0x4d463d,1,PLANK)
def sampan(b):
    f=b.H-b.k.deck+.04;b.thwarts((-1.9,2.3));b.hoop(-.35,1.35,.93,.72,0x2e2a27,CANE,.44);b.hoop(.95,1.35,.86,.66,0x37322d,CANE,.42);b.man(-3.1,f+.05,.02,0x2f4a66,'笠','橹')
    b.man(2.75,f,.15,0x8a7a5e,'笠','坐',pi);b.basket(2.0,f,-.35,.95,0x7f9a4a);b.basket(3.3,f,-.2,.8,0xc87b2e);b.jar(1.85,f,.4,1.)
    b.small_gear((-2.2,.45),(3.0,.35),(-1.9,2.2,-.70),(-1.6,2.0));b.jar(1.5,f,.1,.8,0x4a4238)
def bezaisen(b):
    H,L,B=b.H,b.L,b.B;b.rail_house(0);b.cabin(-.43*L,-.24*L,.95,B*.34,0x8f6c42,0x84704c,CANE,.35)
    b.rod(b.edge(1,0,-.2),(L*.55,H+2.45,0),.34,0xb08a55,0);b.ring(L*.55,H+1.95,0,.26,.26,[(0,1.1),(.45,.8),(.6,.4)],[0x1f1c1a,0x1f1c1a],1,8)      # 船首柱上挂黑穗
    b.rod((-.46*L,H+2.2,0),(-.53*L,-.35,0),.30,0x9b7646,0);b.box(-.535*L,-.55,0,1.15,1.55,.14,0xa07a48,0,PLANK)                                      # 大舵板
    for i,x in enumerate((-2.6,-1.5,-.4,1.6,2.7,3.7)):b.tawara(x,b.floorY(2*x/L)+.03,0,6 if i in (1,2,3) else 5)
    b.square(.65,11.6,4.3,7.4,0xe9ddc0,cols=(0xece1c6,0xe2d5b5),yaw=.38,belly=1.1);b.cord((.65,11.2,0),(L*.55,H+2.3,0),.06,0);b.cord((.65,11.2,0),b.edge(-.95,0,.6),.05,0)
    f=b.floorY(-.5);b.man(-3.4,f+.1,1.55,0x33475e,'布',turn=.4);b.man(5.3,b.floorY(.66)+.05,.35,0x5b6b4c,'笠',turn=2.8);b.man(-6.9,H+.75,.5,0x2b3a52,'布')
    b.deck_gear((6.0,1.0),((-4.2,-1.0),(6.6,-.6)),(5.0,-1.2),(-4.6,0,4.4),(-.47*L,H+1.25,-1.1,1.0))
    for s in sides:b.tube([(5.6,b.floorY(.68)+.3,s*1.5),(6.9,b.floorY(.84)+.55,s*1.1)],[.05,.05],0x33302d,1,IRON,6)
def tenma(b):
    f=b.H-b.k.deck+.04;b.thwarts((-2.1,2.9))
    for x in (-1.1,-.15,.8,1.75):b.tawara(x,f+.03,0,3)
    b.man(-3.1,f+.05,.02,0x34506e,'布','橹',legs=0xc79a72);b.man(3.05,f,.1,0x7a6a52,'笠','坐',0)
    b.small_gear((-2.35,-.35),(2.5,.4),(-1.8,2.4,.78),(-1.6,1.6))
def korean(b):
    H,L,B=b.H,b.L,b.B;b.cabin(-.40*L,-.20*L,.95,B*.32,0x745539,0x8f7a50,CANE,.4)
    for s in sides:
        for j in range(-5,6):t=j*.11;b.rod(b.edge(t,s),b.edge(t,s,.6),.09,0x9a7748)
    b.rod((-.46*L,H+1.7,0),(-.53*L,-.4,0),.26,0x7d5c38,0);b.batten(2.6,9.2,4.7,5.4,0xbda277,5,6,0x7c5f3a,.08,None);b.batten(-1.8,10.2,5.,6.,0xc3a87c,5,6,0x7c5f3a,.08,0x35606b)
    b.goods(-.9,1.6,'包瓮',.27);b.goods(3.4,5.,'袋',.25);b.hatch(.5,2.,.36);f=b.floorY(0)+.04;b.man(-.8,f,-1.35,0xeae3d2,'帽',turn=.6,legs=0xe5dcc8);b.man(4.3,b.floorY(.6)+.04,.3,0xe5dcc8,'布',turn=2.6,legs=0xe5dcc8);b.man(-5.9,H+b.rise(-.83)+.03,.9,0xe9e2d0,'笠',legs=0xe5dcc8)
    b.deck_gear((5.4,.9),((-1.6,1.3),(6.0,-.6)),(2.9,1.4),(-3.8,0,3.6),(-.47*L,H+1.45,0,1.0),(-.6,4.4,-1.85));b.jar(5.2,b.floorY(.73)+.05,1.1,1.5,0x4f3527);b.jar(4.7,b.floorY(.66)+.05,1.25,1.2,0x4f3527)
BUILD=dict(zip([k.name for k in CRAFT],[ship3,kaag,wherry,barge,smack,tartane,xebec,gondola,caique,dhow,machwa,dugout,outrigger,perahu,attap,junk,sampan,bezaisen,tenma,korean]))

def swatch(k):
    """Tileable grain/caulking, relief, diffuse variation and worn fibres."""
    rng=np.random.default_rng(5317+k)
    y,x=(np.indices((256,256))+.5)/256
    def noise(h,w):
        a=gaussian_filter(rng.standard_normal(x.shape),(h,w),mode='wrap')
        return a/a.std()
    def seam(t,r):
        return np.exp(-(((t+.5)%1-.5)/r)**2)
    stain=noise(18,19)
    grain=noise(.84,13)
    fine=noise(.49,.49)
    if k in (PLANK,DECK):
        v=y*8+.031*noise(6,41)
        row=np.floor(v)%8
        join=x+row*.381
        gap=seam(v,.048)+seam(join,.006)
        pegs=seam(x*4+.12,.035)*seam(v+.23,.082)
        h=.14*grain-.26*gap-.127*pegs
        l=1.035+.105*stain+.107*grain+.092*np.cos(2*pi*row*.625)-.54*gap-.28*pegs
    elif k==CLOTH:
        v=x*9+.049*noise(31,7)
        h=.089*np.cos(v*2*pi)-.18*seam(v,.057)+.12*noise(28,5)
        l=1.+.35*h-.21*seam(v,.082)-.164*seam(4*y,.029)+.053*stain
        l-=.171*np.exp(-32*np.minimum(y,1-y))
    elif k==CANE:
        a,b=(x+y)*17,(x-y)*17
        h=.174*np.cos(2*pi*np.where((np.floor(a)+np.floor(b))%2==0,a,b))
        l=1+.093*stain+h+.081*grain
    else:
        h=.143*noise(18,.93)+.043*grain
        l=1+.65*h+.11*stain
    def slope(i):return .5+.6*(np.roll(h,1,i)-np.roll(h,-1,i))
    rgba=np.stack(((l+.038*fine)/1.6,.5+.13*stain,slope(1),slope(0)),-1)
    return np.rint(255*np.clip(rgba,0,1)).astype('u1').tobytes()

RIM=64                                                         # 水线一圈取多少点
def rim(pts,n=RIM):
    """一圈折线匀成 n 个点：原来的角都留着，剩下的点按长短分给各边"""
    L=[hypot(b[0]-a[0],b[1]-a[1]) for a,b in zip(pts,pts[1:]+pts[:1])]
    while len(pts)>n:j=min(range(len(L)),key=L.__getitem__);pts=pts[:j]+pts[j+1:];L=[hypot(b[0]-a[0],b[1]-a[1]) for a,b in zip(pts,pts[1:]+pts[:1])]
    cut=[1]*len(pts)
    for _ in range(n-len(pts)):j=max(range(len(L)),key=lambda j:L[j]/cut[j]);cut[j]+=1
    out=[(a[0]+(b[0]-a[0])*k/c,a[1]+(b[1]-a[1])*k/c) for a,b,c in zip(pts,pts[1:]+pts[:1],cut) for k in range(c)]
    area=sum(a[0]*b[1]-b[0]*a[1] for a,b in zip(out,out[1:]+out[:1]));return out if area>0 else out[::-1]
def waterline(b):
    """船壳在水面上切出来的一圈"""
    def cut(t,s):
        q=[b.shell(t,s,j) for j in range(6)]
        for u,v in zip(q,q[1:]):
            if u[1]<=0<=v[1]:f=-u[1]/max(1e-6,v[1]-u[1]);return u[0]+(v[0]-u[0])*f,u[2]+(v[2]-u[2])*f
        return q[0][0],q[0][2]
    T=[-1+2*k/26 for k in range(27)];return rim([cut(t,1) for t in T]+[cut(t,-1) for t in reversed(T)])
def one(k):boat=Boat(k);return boat.bands,boat.points,waterline(boat)
def bake():
    meta=bytearray();lines=bytearray();indices=bytearray();points=bytearray()
    with ProcessPoolExecutor(6) as e:built=list(e.map(one,range(len(CRAFT))))
    for k,(c,(bands,dots,line)) in enumerate(zip(CRAFT,built)):
        lines.extend(struct.pack(f'<{2*RIM}f',*(v for q in line for v in q)))
        counts=np.cumsum([len(data)//2 for data in bands])
        # 每种船 9 个数：第一个角、第一个点、三段各到第几个角；长、总宽、借谁的兴波、是不是靠桨走
        meta.extend(struct.pack('<5I4f',len(indices)//2,len(points)//32,*counts,c.L,c.reach or c.B,c.wake,c.oars))
        indices.extend(b''.join(bands));points.extend(dots)
        if __name__=='__main__':print(k,c.name,'三角',*(counts//3),'点',len(dots)//32)
    if len(indices)%4:indices.extend(b'\0\0')
    store('craft.pack',struct.pack('<2I',len(CRAFT),len(indices)//2)+bytes(meta+lines+indices+points))
    store('craftskin.pack',b''.join(swatch(i) for i in range(6)))
if __name__=='__main__':bake()
