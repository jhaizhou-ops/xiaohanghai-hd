"""房屋构件：每种房型一块网格，全世界的港共用；每户只记宽、深、高、屋顶高和颜色。
点的位置 = 比例 × 这户的尺寸 + 固定的米数，所以房子变宽，窗、檐、烟囱不会跟着变胖。
坐标：x 沿街，z 向里（临街面在 -z），y 向上。一块网格的点按轻重分三段，离远了只画前一段、前两段。
kit.pack：房型数、角数，每个房型 4 个 u32（从第几个角起、画到第一二三段各是几个角；末一个的高 16 位是它远看那一份在第几行，0 是没有），角表（u32 指向点），点（每个 24 字节）。"""
from pathlib import Path
import struct,sys
import numpy as np
ASSETS=Path(__file__).resolve().parent.parent/'assets'
sys.path.insert(0,str(ASSETS.parents[2]/'pack'));import box
def store(name,data):
    """一段数据写成素材箱：无损压缩，程序里用 pack_bytes 解开"""
    box.write(ASSETS/name,box.BYTES,0,0,[(0,0,0,0,0,data)])
FACADE,ROOF,WALL,TRIM=range(4)
WOOD,OAK,WHITE,STONE,BRICK,BLACK,GREEN,COPE,GREY,GOLD,COPPER,RED,STRAW,CANVAS,LIME,LEAD,BLUE,SKIN,BROWN=range(19)
pack=struct.Struct('<3h4b2B3bB4B2h')
class P:
    """一个点。x=(比例,米) y=(墙高比例,屋顶高比例,米) z=(比例,米)；gx、gz 让屋脊按另一边的半宽缩进。"""
    __slots__=('x','y','z','g','l')
    def __init__(s,x,y,z,g=(0,0),l=None):
        s.l=l                                          # 单独指定这个点归哪一段活动件，不指定就随 Module.limb
        s.x=x if isinstance(x,tuple) else (x,0);s.z=z if isinstance(z,tuple) else (z,0)
        s.y=y if isinstance(y,tuple) else (y,0,0);s.g=g
class Module:
    def __init__(s):s.rank=[[],[],[]];s.limb=0;s.grain=False       # limb：0 不动，1 身子，2、3 两腿，4、5 两臂（人用），6 吊着的货和绳头，慢慢升降
    def tri(s,pts,n,mat,aux=0,r=0,uv=None,ao=1.,slope=0):
        if s.grain and not uv and mat!=ROOF:o=pts[0];uv=[(1+abs(p.x[1]-o.x[1])+abs(p.z[1]-o.z[1]),1+abs(p.y[2]-o.y[2])) for p in pts]
        smooth=isinstance(n[0],(tuple,list,np.ndarray))
        for k,p in enumerate(pts):
            q=lambda v,m,lo,hi:max(lo,min(hi,round(v*m)))
            a=ao[k] if isinstance(ao,(tuple,list)) else ao
            u,v=uv[k] if uv else (0,0)
            s.rank[r].append(pack.pack(*(q(t,256,-32768,32767) for t in (p.x[1],p.y[2],p.z[1])),
                *(q(t,100,-127,127) for t in (p.x[0],p.z[0],*p.g)),q(p.y[0],200,0,255),q(p.y[1],200,0,255),
                *(q(t,100,-127,127) for t in (n[k] if smooth else n)),q(a,255,0,255),mat,aux,slope,s.limb if p.l is None else p.l,q(u,4096,-32768,32767),q(v,4096,-32768,32767)))
    def quad(s,a,b,c,d,n,mat,aux=0,r=0,uv=None,ao=1.,slope=0):
        if s.grain and not uv and mat!=ROOF:
            # 货和木架：纹理坐标记米数，顺着长的一边走。都加一，全零的留给不带坐标的
            v=[np.array((p.x[1],p.y[2],p.z[1])) for p in (a,b,c,d)];e,f=np.linalg.norm(v[1]-v[0]),np.linalg.norm(v[3]-v[0]);uv=[(1,1),(1+e,1),(1+e,1+f),(1,1+f)] if e>=f else [(1,1),(1,1+e),(1+f,1+e),(1+f,1)]
        U=uv or [(0,0)]*4;A=ao if isinstance(ao,(tuple,list)) else (ao,)*4
        smooth=isinstance(n[0],(tuple,list,np.ndarray))
        for i in ((0,1,2),(0,2,3)):s.tri([(a,b,c,d)[k] for k in i],[n[k] for k in i] if smooth else n,mat,aux,r,[U[k] for k in i],[A[k] for k in i],slope)
    def box(s,x0,x1,y0,y1,z0,z1,mat,aux=0,r=1,sides='fblrt',ao=1.,uv=None):
        """六面的盒子。f 前 b 后 l 左 r 右 t 上 d 下"""
        c=lambda x,y,z:P(x,y,z)
        lo=ao*.8
        if 'f' in sides:s.quad(c(x0,y0,z0),c(x1,y0,z0),c(x1,y1,z0),c(x0,y1,z0),(0,0,-1),mat,aux,r,uv,(lo,lo,ao,ao))
        if 'b' in sides:s.quad(c(x0,y0,z1),c(x1,y0,z1),c(x1,y1,z1),c(x0,y1,z1),(0,0,1),mat,aux,r,None,(lo,lo,ao,ao))
        if 'l' in sides:s.quad(c(x0,y0,z0),c(x0,y0,z1),c(x0,y1,z1),c(x0,y1,z0),(-1,0,0),mat,aux,r,None,(lo,lo,ao,ao))
        if 'r' in sides:s.quad(c(x1,y0,z0),c(x1,y0,z1),c(x1,y1,z1),c(x1,y1,z0),(1,0,0),mat,aux,r,None,(lo,lo,ao,ao))
        if 't' in sides:s.quad(c(x0,y1,z0),c(x1,y1,z0),c(x1,y1,z1),c(x0,y1,z1),(0,1,0),mat,aux,r,None,ao)
        if 'd' in sides:s.quad(c(x0,y0,z0),c(x1,y0,z0),c(x1,y0,z1),c(x0,y0,z1),(0,-1,0),mat,aux,r,None,ao*.5)
    # ---- 墙 ----
    def walls(s,n,floors,shop=0,upper=2,top=1.,jetty=0.,base=0.,back=5,rise=None,side=5,open_front=False):
        """四面墙，一层一条。shop 底层用哪张，upper 楼层用哪张，jetty 楼上往外挑几米。"""
        w=[1.12]+[1.]*(floors-1);t=sum(w);at=[top*sum(w[:k])/t for k in range(floors+1)]
        for k in range(floors):
            y0,y1=(at[k],0,base*(1-at[k])),(at[k+1],0,base*(1-at[k+1]))
            role=shop if k==0 else upper if (k%2 or upper!=2) else 3
            z=(-1,-jetty if k else 0);u=.25*((k*2+(shop==1))%4)
            uv=lambda m,q=0.:[(q,1),(q+m/4,1),(q+m/4,0),(q,0)]
            if not(open_front and k==0):s.quad(P(-1,y0,z),P(1,y0,z),P(1,y1,z),P(-1,y1,z),(0,0,-1),FACADE,role,0,uv(n,u))
            s.quad(P(1,y0,1),P(-1,y0,1),P(-1,y1,1),P(1,y1,1),(0,0,1),FACADE,back if k==0 or back!=5 else (5 if k%2 else 2),0,uv(n,.25*k))
            for x in (-1,1):
                a,b=(1,z) if x<0 else (z,1)
                s.quad(P(x,y0,a),P(x,y0,b),P(x,y1,b),P(x,y1,a),(x,0,0),FACADE,side,0,uv(3,.25*(k+(x>0))))
        if jetty and floors>1:
            y=(at[1],0,0);s.quad(P(-1,y,-1),P(1,y,-1),P(1,y,(-1,-jetty)),P(-1,y,(-1,-jetty)),(0,-1,0),TRIM,WOOD,1,None,.45)
            for x in np.linspace(-.9,.9,n+1):s.box((x,-.09),(x,.09),(at[1],0,-.55),(at[1],0,0),(-1,-jetty*.8),-1,TRIM,WOOD,2,'flr')
        # 墙脚往下埋，坡地上不露缝
        for (a,b,c,d,nn) in ((-1,-1,1,-1,(0,0,-1)),(1,-1,1,1,(1,0,0)),(1,1,-1,1,(0,0,1)),(-1,1,-1,-1,(-1,0,0))):
            s.quad(P(a,(0,0,-9),b),P(c,(0,0,-9),d),P(c,(0,0,base),d),P(a,(0,0,base),b),nn,WALL,1,0,None,(.5,.5,.62,.62))
        return at
    def plinth(s,h=.5,out=.09,col=STONE,r=1):
        s.box((-1,-out),(1,out),(0,0,-.6),(0,0,h),(-1,-out),(1,out),TRIM,col,r,'flrt',.9)
    # ---- 屋顶 ----
    def eave(s,z,x0,x1,y,out,mat=TRIM,col=WOOD,th=.2,r=1):
        """檐口：厚度一条，底下一片暗的。z 是 ±1"""
        e=(z,z*out);q=(y[0],y[1],y[2]-th)
        s.quad(P(x0,q,e),P(x1,q,e),P(x1,y,e),P(x0,y,e),(0,0,z),mat,col,r,None,.8)
        s.quad(P(x0,q,e),P(x1,q,e),P(x1,(1,0,-.02),z),P(x0,(1,0,-.02),z),(0,-1,0),TRIM,col,r,None,.42)
    def saddle(s,out=.45,verge=.16,pitch=.6,gable=5,cap=True,cut=(1,1),col=WOOD,kink=False):
        """双坡，屋脊沿街。两头是山墙。kink：东方屋面，檐口处缓、近脊处陡"""
        x0,x1=(-1,-verge),(1,verge);low=(1,0,-out*pitch);top=(1,1,0)
        for z in (-1,1):
            e=(z,z*out)
            if kink:
                m=(1,.40,0);zz=(z*.5,0)
                s.quad(P(x0,low,e),P(x1,low,e),P(x1,m,zz),P(x0,m,zz),(0,1,z*.8),ROOF,0,0,None,1.,1)
                s.quad(P(x0,m,zz),P(x1,m,zz),P(x1,top,0),P(x0,top,0),(0,1,z*1.2),ROOF,0,0,None,1.,1)
            else:s.quad(P(x0,low,e),P(x1,low,e),P(x1,top,0),P(x0,top,0),(0,1,z),ROOF,0,0,None,1.,1)
            s.eave(z,x0,x1,low,out,col=col)
        for x in (-1,1):
            v=[(.13,1),(.87,1),(.5,.05)]
            s.tri([P(x,(1,0,0),-1),P(x,(1,0,0),1),P(x,(1,.98,0),0)],(x,0,0),FACADE,gable,0,v)
            X=(x,x*verge)                            # 封檐板
            for z in (-1,1):
                s.quad(P(X,(low[0],low[1],low[2]-.2),(z,z*out)),P(X,low,(z,z*out)),P(X,top,0),P(X,(1,1,-.24),0),(x,0,0),TRIM,col,1,None,.85)
        if cap:s.ridge(-1,1)
    def ridge(s,x0,x1,h=.16,w=.2,mat=ROOF,aux=1,ends=False):
        a=x0 if isinstance(x0,tuple) else (x0,0);b=x1 if isinstance(x1,tuple) else (x1,0)
        for z in (-1,1):s.quad(P(a,(1,1,-.05),(0,z*w)),P(b,(1,1,-.05),(0,z*w)),P(b,(1,1,h),(0,z*w*.35)),P(a,(1,1,h),(0,z*w*.35)),(0,.6,z*.8),mat,aux,1)
        s.quad(P(a,(1,1,h),(0,-w*.35)),P(b,(1,1,h),(0,-w*.35)),P(b,(1,1,h),(0,w*.35)),P(a,(1,1,h),(0,w*.35)),(0,1,0),mat,aux,1)
        if ends:
            for x,q in ((a,1),(b,-1)):s.box((x[0],x[1]-.12),(x[0],x[1]+.12),(1,1,0),(1,1,h+.42),(0,-.16),(0,.16),TRIM,GREY,1,'fblrt')
    def ridgez(s,z0,z1,h=.16,w=.2):
        for x in (-1,1):s.quad(P((0,x*w),(1,1,-.05),z0),P((0,x*w),(1,1,-.05),z1),P((0,x*w*.3),(1,1,h),z1),P((0,x*w*.3),(1,1,h),z0),(x*.8,.6,0),ROOF,1,1)
    def hip(s,out=.55,pitch=.55,along='x',inset=.9,col=WOOD,cap=True,kink=False,flare=0.):
        """四坡。along：屋脊沿街还是朝里。inset：脊两头缩进多少个半深"""
        low=(1,0,-out*pitch);corner=(1,0,-out*pitch+flare);top=(1,1,0);S=1 if along=='x' else 2
        E=lambda x,z:P((x,x*out),corner if flare else low,(z,z*out))
        R=(lambda t:P((t,0),top,0,(-t*inset,0))) if along=='x' else (lambda t:P(0,top,(t,0),(0,-t*inset)))
        def half(p,e):                                # 折点：高 0.4，平面走一半
            return P(((p.x[0]+e.x[0])/2,(p.x[1]+e.x[1])/2),(1,.40,0),((p.z[0]+e.z[0])/2,(p.z[1]+e.z[1])/2),(p.g[0]/2,p.g[1]/2))
        for k in (-1,1):
            if along=='x':long=[E(-1,k),E(1,k),R(1),R(-1)];n=(0,1,k);end=[E(k,-1),E(k,1),R(k)];m=(k,1,0)
            else:long=[E(k,-1),E(k,1),R(1),R(-1)];n=(k,1,0);end=[E(-1,k),E(1,k),R(k)];m=(0,1,k)
            if kink:
                a,b,c,d=long;h1,h2=half(d,a),half(c,b);l=lambda v,t:tuple(q if i==1 else q*t for i,q in enumerate(v))
                s.quad(a,b,h2,h1,l(n,.8),ROOF,0,0,None,1.,S);s.quad(h1,h2,c,d,l(n,1.2),ROOF,0,0,None,1.,S)
                a,b,c=end;h1,h2=half(c,a),half(c,b)
                s.quad(a,b,h2,h1,l(m,.8),ROOF,0,0,None,1.,S);s.tri([h1,h2,c],l(m,1.2),ROOF,0,0,None,1.,S)
            else:s.quad(*long,n,ROOF,0,0,None,1.,S);s.tri(end,m,ROOF,0,0,None,1.,S)
        for (x0,z0,x1,z1,n) in ((-1,-1,1,-1,(0,0,-1)),(1,-1,1,1,(1,0,0)),(1,1,-1,1,(0,0,1)),(-1,1,-1,-1,(-1,0,0))):
            a,b=E(x0,z0),E(x1,z1);dn=lambda p:P(p.x,(p.y[0],p.y[1],p.y[2]-.2),p.z)
            s.quad(dn(a),dn(b),b,a,n,TRIM,col,1,None,.8)
            s.quad(dn(a),dn(b),P(x1,(1,0,-.02),z1),P(x0,(1,0,-.02),z0),(0,-1,0),TRIM,col,1,None,.4)
        if cap:
            g=inset
            if along=='x':
                for z in (-1,1):s.quad(P(-1,(1,1,-.05),(0,z*.2),(g,0)),P(1,(1,1,-.05),(0,z*.2),(-g,0)),P(1,(1,1,.18),(0,z*.07),(-g,0)),P(-1,(1,1,.18),(0,z*.07),(g,0)),(0,.6,z*.8),ROOF,1,1)
            else:
                for x in (-1,1):s.quad(P((0,x*.2),(1,1,-.05),-1,(0,g)),P((0,x*.2),(1,1,-.05),1,(0,-g)),P((0,x*.07),(1,1,.18),1,(0,-g)),P((0,x*.07),(1,1,.18),-1,(0,g)),(x*.8,.6,0),ROOF,1,1)
            for x in (-1,1):                          # 四条垂脊
                for z in (-1,1):
                    a,b=E(x,z),R(x if along=='x' else z);o=.17
                    lift=lambda p,dx,dz,dy:P((p.x[0],p.x[1]+dx),(p.y[0],p.y[1],p.y[2]+dy),(p.z[0],p.z[1]+dz),p.g)
                    s.quad(lift(a,-x*o,z*o,-.02),lift(a,x*o,-z*o,-.02),lift(b,x*o,-z*o,.13),lift(b,-x*o,z*o,.13),(x*.4,1,z*.4),ROOF,1,2)
    def flat(s,h=.75,t=.3,col=WALL):
        """平顶，四周女儿墙"""
        s.quad(P(-1,(1,0,0),-1),P(1,(1,0,0),-1),P(1,(1,0,0),1),P(-1,(1,0,0),1),(0,1,0),ROOF,0,0,None,.86)
        for (x0,x1,z0,z1,o,i) in ((-1,1,-1,(-1,t),'f','b'),(-1,1,(1,-t),1,'b','f'),(-1,(-1,t),-1,1,'l','r'),((1,-t),1,-1,1,'r','l')):
            s.box(x0,x1,(1,0,-.02),(1,0,h),z0,z1,WALL,0,0,o+i+'t')
        s.box((-1,-.07),(1,.07),(1,0,h),(1,0,h+.13),(-1,-.07),(-1,t+.07),TRIM,COPE,2,'fbt')
        for x in (-1,1):s.box((x,-.07-(t if x>0 else 0)),(x,.07+(t if x<0 else 0)),(1,0,h),(1,0,h+.13),-1,1,TRIM,COPE,2,'lrt')
    # ---- 零件 ----
    def chimney(s,x,z,w=.62,d=.86,up=1.3,col=BRICK,r=1,pots=True,fr=.7):
        s.box((x,-w/2),(x,w/2),(1,fr*.6,0),(1,1,up),(z,-d/2),(z,d/2),TRIM,col,r)
        s.box((x,-w/2-.1),(x,w/2+.1),(1,1,up),(1,1,up+.2),(z,-d/2-.1),(z,d/2+.1),TRIM,COPE if col!=BRICK else BRICK,2)
        if pots:
            for k in (-.2,.2):s.box((x,-.1),(x,.1),(1,1,up+.2),(1,1,up+.55),(z,k-.1),(z,k+.1),TRIM,BRICK,2,'flr')
    def dormer(s,x,w=.95,h=1.25,fz=-.62,fr=.38,role=2,bay=1,r=1,cheek=ROOF,top='gable'):
        """老虎窗，开在临街的坡上，正面借立面图里的一扇窗"""
        y0=(1,fr,-.12);y1=(1,fr,h);z=(fz,-.05);back=(fz*.25,0);u=(bay+.5)/4;du=.075
        s.quad(P((x,-w/2),y0,z),P((x,w/2),y0,z),P((x,w/2),y1,z),P((x,-w/2),y1,z),(0,0,-1),FACADE,role,r,[(u-du,.80),(u+du,.80),(u+du,.16),(u-du,.16)])
        for k in (-1,1):s.quad(P((x,k*w/2),y0,z),P((x,k*w/2),y0,back),P((x,k*w/2),y1,back),P((x,k*w/2),y1,z),(k,0,0),cheek,0,r,None,.8)
        o=.16;pk=(1,fr,h+w*.42);f=(fz,-.24)
        if top=='gable':
            s.tri([P((x,-w/2),y1,z),P((x,w/2),y1,z),P((x,0),pk,z)],(0,0,-1),TRIM,WHITE,r)
            for k in (-1,1):s.quad(P((x,k*(w/2+o)),(1,fr,h-.12),f),P((x,k*(w/2+o)),(1,fr,h-.12),back),P((x,0),pk,back),P((x,0),pk,f),(k*.7,.7,0),ROOF,0,r)
        else:s.quad(P((x,-w/2-o),(1,fr,h-.04),f),P((x,w/2+o),(1,fr,h-.04),f),P((x,w/2+o),(1,fr,h+.5),back),P((x,-w/2-o),(1,fr,h+.5),back),(0,.9,-.4),ROOF,0,r)
    def pent(s,y,depth=1.1,drop=.5,x0=(-1,0),x1=(1,0),mat=ROOF,aux=0,jet=0.,posts=0,r=1,col=WOOD,th=.14):
        """披檐。y 是贴墙那边的高"""
        a=(-1,-jet);e=(-1,-jet-depth);lo=(y[0],y[1],y[2]-drop)
        s.quad(P(x0,lo,e),P(x1,lo,e),P(x1,y,a),P(x0,y,a),(0,.92,-.4),mat,aux,r)
        s.quad(P(x0,(lo[0],lo[1],lo[2]-th),e),P(x1,(lo[0],lo[1],lo[2]-th),e),P(x1,lo,e),P(x0,lo,e),(0,0,-1),TRIM,col,r,None,.85)
        s.quad(P(x0,(lo[0],lo[1],lo[2]-th),e),P(x1,(lo[0],lo[1],lo[2]-th),e),P(x1,(y[0],y[1],y[2]-th),a),P(x0,(y[0],y[1],y[2]-th),a),(0,-1,0),TRIM,col,r,None,.38)
        for k in range(posts):
            t=k/(posts-1);x=(x0[0]+(x1[0]-x0[0])*t,x0[1]+(x1[1]-x0[1])*t)
            s.box((x[0],x[1]-.09),(x[0],x[1]+.09),(0,0,-.6),lo,(-1,-jet-depth+.1),(-1,-jet-depth+.28),TRIM,col,2,'flr')

# ================= 房型 =================
def eave_house(n,f,v):
    """屋脊沿街的联排房：伦敦、法国、伊比利亚、意大利、海外殖民城"""
    m=Module();m.walls(n,f,v&1);m.saddle(.42 if v<4 else .6,.05,.62)
    m.box((-1,0),(1,0),(1,0,-.34),(1,0,-.06),(-1,-.2),-1,TRIM,WHITE if v<4 else COPE,1,'fd')
    if v<4:                                           # 北边：烟囱、老虎窗
        m.chimney((.8 if v&2 else -.8),0,.9,.7,1.05)
        k=max(1,n//2)
        for j in range(min(2,k)):m.dormer((2*j+1)/min(2,k)/1-1,bay=j)
        if v&1:m.pent((0,0,3.05),.75,.34,(-1,.1),(1,-.1),TRIM,WOOD)
    else:
        if v&2:m.chimney((.55 if v&1 else -.55),.35,.6,.6,.35,LIME,1,False)
        m.box((-1,0),(1,0),(1/f if f>1 else .5,0,-.05),(1/f if f>1 else .5,0,.1),(-1,-.12),-1,TRIM,COPE,2,'fd')
    return m
def hip_house(n,f,v):
    """独栋四坡房"""
    m=Module();m.walls(n,f,v&1);m.hip(.6,.55,'x' if v<2 else 'z');m.plinth(.4)
    if v&1:m.chimney(.4,.2,.6,.6,.3,LIME,1,False)
    return m
def gable_house(n,f,v):
    """荷兰、汉萨的窄楼：山墙临街。0 阶梯 1 颈形 2 钟形 3 壶嘴 4 朴素三角 5 汉萨高阶梯"""
    m=Module();m.walls(n,f,v&1);S=2;out=.12;t=(1,1,0);low=(1,0,-.12)
    back='gable'
    for x in (-1,1):
        m.quad(P((x,x*out),low,(-1,.28)),P((x,x*out),low,(1,.05)),P(0,t,(1,.05)),P(0,t,(-1,.28)),(x,1,0),ROOF,0,0,None,1.,S)
        m.quad(P((x,x*out),(1,0,-.3),(-1,.28)),P((x,x*out),(1,0,-.3),1),P((x,x*out),low,1),P((x,x*out),low,(-1,.28)),(x,0,0),TRIM,WHITE if v%2 else WOOD,1)
    m.tri([P(-1,(1,0,0),1),P(1,(1,0,0),1),P(0,(1,.98,0),1)],(0,0,1),FACADE,5,0,[(0,1),(1,1),(.5,0)])
    prof={0:[(1,0),(1,.24),(.76,.24),(.76,.5),(.52,.5),(.52,.76),(.28,.76),(.28,1.12)],
          1:[(1,0),(1,.10),(.5,.34),(.44,.42),(.44,1.02),(.3,1.13)],
          2:[(1,0),(.95,.14),(.72,.36),(.54,.62),(.46,.9),(.32,1.1)],
          3:[(1,0),(.24,.82),(.24,1.12)],4:[(1,0),(.04,1.04)],
          5:[(1,0),(1,.2),(.84,.2),(.84,.4),(.66,.4),(.66,.6),(.48,.6),(.48,.8),(.3,.8),(.3,1.18)]}[v%6]
    z0=(-1,-.04);z1=(-1,.3)
    H=lambda y:(1,y,0)
    for (a,y0),(b,y1) in zip(prof,prof[1:]):
        if y1>y0:
            uv=[(.5-a*.36,1-y0*.82),(.5+a*.36,1-y0*.82),(.5+b*.36,1-y1*.82),(.5-b*.36,1-y1*.82)]
            m.quad(P(-a,H(y0),z0),P(a,H(y0),z0),P(b,H(y1),z0),P(-b,H(y1),z0),(0,0,-1),FACADE,4,0,uv)
            m.quad(P(a,H(y0),z1),P(-a,H(y0),z1),P(-b,H(y1),z1),P(b,H(y1),z1),(0,0,1),WALL,0,1)
        for x in (-1,1):                              # 压顶石：顺着山墙轮廓一条浅边
            p,q=P((x*a,x*.05),(1,y0,.05),(-1,-.14)),P((x*b,x*.05),(1,y1,.05),(-1,-.14))
            P2,Q2=P((x*a,x*.05),(1,y0,.05),z1),P((x*b,x*.05),(1,y1,.05),z1)
            m.quad(p,q,Q2,P2,(x*.6 if y1>y0 else 0,.8,0) if a!=b or y1==y0 else (x,0,0),TRIM,WHITE,0)
            i=lambda r:P((r.x[0],r.x[1]-x*(.17 if y1>y0 else 0)),(r.y[0],r.y[1],r.y[2]-(.0 if y1>y0 and a==b else .19)),r.z)
            m.quad(p,q,i(q),i(p),(0,0,-1),TRIM,WHITE,1)
    a,y=prof[-1]
    m.box((-a,-.1),(a,.1),(1,y,.03),(1,y,.22),(-1,-.2),z1,TRIM,WHITE,1,'fblrt')
    m.box((0,-.08),(0,.08),(1,.8,0),(1,.8,.18),(-1,-1.05),-1,TRIM,WOOD,1,'flrtd')   # 吊货梁
    m.box((0,-.02),(0,.02),(1,.8,-.7),(1,.8,0),(-1,-.95),(-1,-.91),TRIM,BLACK,2,'fl')
    m.ridgez((-1,.28),1);m.chimney(0,.45,.6,.85,.55,BRICK,1,True,.9)
    m.box((-1,0),(1,0),(1,0,-.12),(1,0,.06),(-1,-.16),-1,TRIM,WHITE,2,'ftd')
    if v%3==0:m.pent((0,0,3.1),.8,.3,(-1,.1),(1,-.1),TRIM,WOOD)
    return m
def otto_house(n,f,v):
    """奥斯曼木楼：楼上挑出，宽檐低坡瓦"""
    m=Module();j=.75 if f>1 else 0.;m.walls(n,f,v&1,2+(v&1),jetty=j)
    s=m;out=.95;low=(1,0,-.4)
    # 屋顶连同挑出的部分一起盖住
    E=lambda x,z:P((x,x*out),low,(z,z*out-(j if z<0 else 0)))
    R=lambda t:P(t,(1,1,0),(0,-j/2),(-t*.85,0))
    for k in (-1,1):
        m.quad(E(-1,k),E(1,k),R(1),R(-1),(0,1,k),ROOF,0,0,None,1.,1);m.tri([E(k,-1),E(k,1),R(k)],(k,1,0),ROOF,0,0,None,1.,1)
    for (x0,z0,x1,z1,nn) in ((-1,-1,1,-1,(0,0,-1)),(1,-1,1,1,(1,0,0)),(1,1,-1,1,(0,0,1)),(-1,1,-1,-1,(-1,0,0))):
        a,b=E(x0,z0),E(x1,z1);dn=lambda p:P(p.x,(1,0,p.y[2]-.17),p.z);J=lambda z:(z,-j if z<0 else 0)
        m.quad(dn(a),dn(b),b,a,nn,TRIM,OAK,1,None,.8);m.quad(dn(a),dn(b),P(x1,(1,0,-.02),J(z1)),P(x0,(1,0,-.02),J(z0)),(0,-1,0),TRIM,OAK,1,None,.45)
    if v&2:                                           # 中间再挑一间
        y0,y1=1.12/(f+.12),1.
        x=.42;z=(-1,-j-.65)
        m.quad(P(-x,(y0,0,0),z),P(x,(y0,0,0),z),P(x,(y1,0,-.1),z),P(-x,(y1,0,-.1),z),(0,0,-1),FACADE,3,1,[(0,1),(.5,1),(.5,0),(0,0)])
        for q in (-1,1):m.quad(P(q*x,(y0,0,0),z),P(q*x,(y0,0,0),(-1,-j)),P(q*x,(y1,0,-.1),(-1,-j)),P(q*x,(y1,0,-.1),z),(q,0,0),WALL,0,1,None,.85)
        m.quad(P(-x,(y0,0,0),z),P(x,(y0,0,0),z),P(x,(y0,0,0),(-1,-j)),P(-x,(y0,0,0),(-1,-j)),(0,-1,0),TRIM,WOOD,1,None,.4)
    m.chimney(.5,.3,.7,.7,.7,STONE,1,False);return m
def flat_house(n,f,v):
    """平顶院宅：女儿墙、上人屋面、楼梯间；1 带天井 2 带风塔 3 带小穹顶"""
    m=Module();m.walls(n,f,v&1,2+(v>>1&1));m.flat()
    x=.45 if v&1 else -.45
    m.box((x,-1.),(x,1.),(1,0,0),(1,0,2.0),(.45,-1.),(.45,1.),WALL,0,1);m.box((x,-1.1),(x,1.1),(1,0,2.0),(1,0,2.16),(.45,-1.1),(.45,1.1),TRIM,COPE,2)
    if v%4==1:                                        # 天井：屋面上一个暗口，看得见对面的墙
        a,b=.42,.4;y=(1,0,.03);d=(1,0,-2.2)
        m.quad(P(-a-.2,y,-b),P(a-.2,y,-b),P(a-.2,y,b),P(-a-.2,y,b),(0,1,0),TRIM,BLACK,1,None,.4)
        m.quad(P(-a-.2,(1,0,.04),(b,-.7)),P(a-.2,(1,0,.04),(b,-.7)),P(a-.2,(1,0,.04),b),P(-a-.2,(1,0,.04),b),(0,.6,-.8),WALL,0,1,None,.72)
    if v%4==2:
        m.box((-x,-.75),(-x,.75),(1,0,0),(1,0,3.6),(-.1,-.75),(-.1,.75),WALL,0,1)
        for k in (-.42,0,.42):m.box((-x,k-.13),(-x,k+.13),(1,0,1.7),(1,0,3.2),(-.1,-.79),(-.1,-.7),TRIM,BLACK,2,'f')
        m.box((-x,-.85),(-x,.85),(1,0,3.6),(1,0,3.78),(-.1,-.85),(-.1,.85),TRIM,COPE,2)
    if v%4==3:
        c=(-x,0);z=(.2,0);r=1.35;k=8
        for i in range(k):
            a0,a1=2*np.pi*i/k,2*np.pi*(i+1)/k
            for (e0,e1) in ((0,.8),(.8,1.5708)):
                pt=lambda a,e:P((c[0],r*np.cos(a)*np.cos(e)),(1,0,.1+r*np.sin(e)),(z[0],r*np.sin(a)*np.cos(e)))
                am,em=(a0+a1)/2,(e0+e1)/2
                m.quad(pt(a0,e0),pt(a1,e0),pt(a1,e1),pt(a0,e1),(np.cos(am)*np.cos(em),np.sin(em),np.sin(am)*np.cos(em)),TRIM,LIME,1)
    for q in np.linspace(-.8,.8,n):m.box((q,-.06),(q,.06),(1,0,-.3),(1,0,-.16),(-1,-.42),-1,TRIM,WOOD,2,'flrt')
    if v&1:m.pent((0,0,2.7),1.,.3,(-.8,0),(.2,0),TRIM,CANVAS,0.,0,2)
    return m
def east_house(n,f,v):
    """中式：0–1 马头墙 2–3 硬山 4–5 歇山四坡。底层铺面带披檐"""
    m=Module();a=m.walls(n,f,v&1,2)
    if v<4:m.saddle(.7,.08 if v>1 else 0.,.42,4,True,col=WOOD,kink=True)
    else:m.hip(.85,.42,'x',.55,kink=True,flare=.32)
    if v<4:m.ridge((-1,0),(1,0),.34,.17,TRIM,GREY,True)
    if v<2:
        for x in (-1,1):
            for z0,z1,fr,up in ((-.36,.36,1.,.5),(-.74,-.36,.55,.55),(.36,.74,.55,.55),((-1,-.75),-.74,.12,.6),(.74,(1,.4),.12,.6)):
                m.box((x,-.17),(x,.17),(1,0,-.3),(1,fr,up),z0,z1,TRIM,LIME,0,'fblr')
                e=.3
                A=(z0 if isinstance(z0,tuple) else (z0,0));B=(z1 if isinstance(z1,tuple) else (z1,0))
                m.box((x,-.34),(x,.34),(1,fr,up),(1,fr,up+.2),(A[0],A[1]-e),(B[0],B[1]+e),TRIM,GREY,1,'fblrtd')
    if f>1:m.pent((a[1],0,.1),1.05,.5,(-1,-.1),(1,.1),ROOF,0,0.,0,1)
    elif v&1:m.pent((1,0,-.35),1.3,.42,(-.9,0),(.9,0),TRIM,CANVAS,0.,3,2)
    m.plinth(.25);return m
def minnan(n,f,v):
    """闽南红砖厝：硬山，屋脊两头翘起。0–1 燕尾脊 2 马背山墙 3 临街铺面带布棚"""
    m=Module();a=m.walls(n,f,1 if v==3 else 0,2);xs=(-1,-.55,0,.55,1);bow=lambda x:.42*abs(x)**2.4;out=.6
    for z in (-1,1):
        for x0,x1 in zip(xs,xs[1:]):
            q=lambda x,h,r,zz:P((x,.1*(x>0)-.1*(x<0) if abs(x)==1 else 0),(1,h,r+bow(x)),zz)
            lo,mi,hi=(0,-.24,(z,z*out)),(.42,0,(z*.5,0)),(1,0,(0,0))
            for A,B in ((lo,mi),(mi,hi)):m.quad(q(x0,*A),q(x1,*A),q(x1,*B),q(x0,*B),(0,1,z),ROOF,0,0,None,1.,1)
            e=lambda x,d:P((x,0),(1,0,-.24+bow(x)-d),(z,z*out))
            m.quad(e(x0,.2),e(x1,.2),e(x1,0),e(x0,0),(0,0,z),TRIM,BRICK,1,None,.8);m.quad(e(x0,.2),e(x1,.2),P(x1,(1,0,0),z),P(x0,(1,0,0),z),(0,-1,0),TRIM,WOOD,1,None,.42)
            w=.15;t=lambda x,h,dz:P((x,.25*np.sign(x) if abs(x)==1 else 0),(1,1,bow(x)*1.5+h),(0,dz))
            m.quad(t(x0,-.05,z*w),t(x1,-.05,z*w),t(x1,.42,z*w*.8),t(x0,.42,z*w*.8),(0,.25,z),TRIM,COPE if v!=2 else BRICK,0)
            m.quad(t(x0,.42,-w*.8),t(x1,.42,-w*.8),t(x1,.42,w*.8),t(x0,.42,w*.8),(0,1,0),TRIM,BRICK,1)
    for x in (-1,1):
        m.tri([P(x,(1,0,0),-1),P(x,(1,0,0),1),P(x,(1,1,.4),0)],(x,0,0),FACADE,4,0,[(.1,1),(.9,1),(.5,.05)])
        for z in (-1,1):m.quad(P((x,x*.14),(1,0,.0),(z,z*.5)),P((x,x*.14),(1,0,.34),(z,z*.5)),P((x,x*.14),(1,1,.62),0),P((x,x*.14),(1,1,.22),0),(x,0,0),TRIM,COPE,0)
        if v<2:                                         # 燕尾：脊端分两叉上翘
            for k in (-1,1):m.quad(P((x,x*.2),(1,1,.75),(0,0)),P((x,x*.2),(1,1,1.05),(0,0)),P((x,x*1.05),(1,1,1.6),(0,k*.24)),P((x,x*1.05),(1,1,1.42),(0,k*.24)),(0,.2,k),TRIM,BRICK,0)
        elif v==2:m.box((x,-.2),(x,.2),(1,1,.3),(1,1,.85),(-.14,0),(.14,0),TRIM,COPE,0)
    if v==3:m.pent((0,0,2.75),1.5,.5,(-.92,0),(.92,0),TRIM,CANVAS,0.,3,1)
    m.plinth(.2,.06);return m
def machiya(n,f,v):
    """日本町屋：0–2 屋脊沿街、低二层、通长披檐；3 土藏（白墙山面临街）"""
    m=Module()
    if v==3:
        m.walls(n,f,5,5,back=5);S=2;out=.35
        for x in (-1,1):
            m.quad(P((x,x*out),(1,0,-.2),(-1,-.35)),P((x,x*out),(1,0,-.2),(1,.35)),P(0,(1,1,0),(1,.35)),P(0,(1,1,0),(-1,-.35)),(x,1,0),ROOF,0,0,None,1.,S)
            m.quad(P((x,x*out),(1,0,-.4),(-1,-.35)),P((x,x*out),(1,0,-.4),(1,.35)),P((x,x*out),(1,0,-.2),(1,.35)),P((x,x*out),(1,0,-.2),(-1,-.35)),(x,0,0),TRIM,LIME,1)
            for z in (-1,1):m.quad(P((x,x*out),(1,0,-.42),(z,z*.35)),P((x,x*out),(1,0,-.18),(z,z*.35)),P(0,(1,1,0),(z,z*.35)),P(0,(1,1,-.3),(z,z*.35)),(0,0,z),TRIM,LIME,1)
        for z in (-1,1):m.tri([P(-1,(1,0,0),z),P(1,(1,0,0),z),P(0,(1,.98,0),z)],(0,0,z),FACADE,4,0,[(.1,1),(.9,1),(.5,.1)])
        m.ridgez((-1,-.35),(1,.35),.3,.22);return m
    a=m.walls(n,f,v&1,2 if v!=1 else 3);m.saddle(.75,.3,.4,4,False,col=WOOD);m.ridge((-1,-.3),(1,.3),.3,.18,ROOF,1,True)
    y=(a[1],0,.15) if f>1 else (1,0,-.55)
    if f>1:m.pent(y,1.15,.45,(-1,-.2),(1,.2),ROOF,0)
    if v==2 and f>1:m.box((.86,-.12),(.86,.12),(0,0,2.6),(1,0,0),(-1,-1.0),-1,TRIM,LIME,2,'flrt')   # 卯建（防火侧墙）
    m.box((.55,-.5),(.55,.5),(1,1,0),(1,1,.55),(.1,-.4),(.1,.4),ROOF,1,2)                            # 通烟的小屋顶
    m.plinth(.2);return m
def korea_house(n,f,v):
    """朝鲜、琉球：石台基上的矮屋，四坡瓦或草顶"""
    m=Module();m.walls(n,f,v&1,2);m.hip(1.0,.42,'x',.6 if v<2 else .9,kink=v<2,flare=.35 if v<2 else 0.);m.plinth(.55,.5,STONE);return m
def malay_house(n,f,v):
    """马来木屋：桩上，陡坡草顶，宽檐，前廊和梯子"""
    b=1.5;m=Module();m.walls(n,f,v&1,2+(v&1),base=b,side=0 if v&1 else 5)
    if v<2:m.saddle(.85,.7,.95,4)
    else:m.hip(.95,.8,'x',.75)
    m.quad(P(-1,(0,0,b),-1),P(1,(0,0,b),-1),P(1,(0,0,b),1),P(-1,(0,0,b),1),(0,-1,0),TRIM,WOOD,1,None,.3)
    m.box((-1,-.1),(1,.1),(0,0,b-.12),(0,0,b+.04),(-1,-1.5),-1,TRIM,OAK,1,'flrtd')
    for x in np.linspace(-.96,.96,4):m.box((x,-.1),(x,.1),(0,0,-3),(0,0,b),(-1,-1.45),(-1,-1.25),TRIM,WOOD,1,'flr')
    m.pent((1,0,-.15),1.6,.55,(-1,-.1),(1,.1),ROOF,0,0.,4,1)
    for k in range(4):m.box((-.45,-.5),(-.45,.5),(0,0,.1+.36*k),(0,0,.2+.36*k),(-1,-2.5+.26*k),(-1,-2.26+.26*k),TRIM,OAK,2,'ft')
    return m
def veranda_house(n,f,v):
    """热带廊屋：果阿、卡利卡特、加勒比，前面一道木柱廊或拱廊"""
    m=Module();a=m.walls(n,f,v&1,2+(v&1))
    m.hip(.85,.55,'x',.8) if v&2 else m.saddle(.7,.35,.55)
    m.pent((a[1],0,-.05) if f>1 else (1,0,-.3),1.7,.55,(-1,-.1),(1,.1),ROOF,0,0.,min(5,n+1),1,OAK);m.plinth(.4,.3);return m
def hut(n,f,v):
    """草屋：方的四坡草顶"""
    m=Module();m.walls(n,f,v&1,2);m.hip(.8,.75,'x' if v<2 else 'z',.8,STRAW);return m
def yardwall(n,f,v):
    """院墙。w 是长，d 是厚；1 带瓦顶 2 木栅 3 矮土墙"""
    m=Module();mat=(WALL,0) if v!=2 else (TRIM,OAK)
    m.box(-1,1,(0,0,-6),(1,0,0),-1,1,*mat,0,'fblr')
    if v==1:
        for z in (-1,1):m.quad(P(-1,(1,0,-.06),(z,z*.3)),P(1,(1,0,-.06),(z,z*.3)),P(1,(1,0,.32),0),P(-1,(1,0,.32),0),(0,.8,z*.6),TRIM,GREY,0)
    else:m.box(-1,1,(1,0,0),(1,0,.16),(-1,-.08),(1,.08),TRIM,COPE if v!=2 else WOOD,0,'fbt')
    if v==2:
        for x in np.linspace(-.95,.95,5):m.box((x,-.1),(x,.1),(0,0,-1),(1,0,.35),(-1,-.08),(1,.08),TRIM,WOOD,1,'flrt')
    return m
def ring(m,n,r0,y0,r1,y1,mat,aux,r=0,role=None,at=(0,0),spin=0.,ao=1.):
    """n 边的一圈墙或锥面。r、y 是米（y 是三元组），中心在 at（比例）"""
    for i in range(n):
        a,b=2*np.pi*(i+spin)/n,2*np.pi*(i+1+spin)/n;q=(a+b)/2
        pt=lambda t,rr,y:P((at[0],rr*np.sin(t)),y,(at[1],-rr*np.cos(t)))
        up=(r0-r1)/max(.05,(y1[2]-y0[2])+(y1[1]-y0[1])*12) if r1<r0 else 0.
        nn=(np.sin(q),min(3,up),-np.cos(q));l=hyp(nn);nn=tuple(v/l for v in nn)
        uv=[(0,1),(.25,1),(.25,0),(0,0)] if role is not None else None
        m.quad(pt(a,r0,y0),pt(b,r0,y0),pt(b,r1,y1),pt(a,r1,y1),nn,FACADE if role is not None else mat,role if role is not None else aux,r,uv,ao)
def hyp(v):return float(np.sqrt(sum(t*t for t in v)))
def shaft(m,stages,top=1.):
    """方塔身：stages=[(高到几成, 立面), …]，层间一道石线"""
    y=0
    for h,role in stages:
        for a,b,c,d,n in ((-1,-1,1,-1,(0,0,-1)),(1,-1,1,1,(1,0,0)),(1,1,-1,1,(0,0,1)),(-1,1,-1,-1,(-1,0,0))):
            m.quad(P(a,(y,0,0),b),P(c,(y,0,0),d),P(c,(h,0,0),d),P(a,(h,0,0),b),n,*((FACADE,role) if role is not None else (WALL,0)),0,[(0,1),(1,1),(1,0),(0,0)])
        m.box((-1,-.22),(1,.22),(h,0,-.18),(h,0,.18),(-1,-.22),(1,.22),TRIM,STONE,0,'fblrt');y=h
    for a,b,c,d,n in ((-1,-1,1,-1,(0,0,-1)),(1,-1,1,1,(1,0,0)),(1,1,-1,1,(0,0,1)),(-1,1,-1,-1,(-1,0,0))):
        m.quad(P(a,(0,0,-9),b),P(c,(0,0,-9),d),P(c,(0,0,0),d),P(a,(0,0,0),b),n,WALL,1,0,None,.6)
def tower(n,f,v):
    """钟楼。0 荷兰层叠灯亭加洋葱顶 1 波罗的海高尖顶 2 方尖帽 3 伊比利亚穹顶灯亭 4 英式垛口小尖 5 威尼斯钟楼 6 阿姆斯特丹西教堂的蓝冠"""
    m=Module();shaft(m,[(.36,5),(.62,3),(1.,2)] if v!=5 else [(.8,None),(1.,2)])
    Y=lambda t,o=0.:(1,t,o);C=COPPER if v in (0,1) else LEAD
    if v in (0,6):
        m.box((-1,-.35),(1,.35),Y(0,0),Y(0,.8),(-1,-.35),(1,.35),TRIM,WHITE,0,'fblrt')
        lv=[(.0,2.1,.26),(.33,1.45,.56),(.60,.95,.76)]
        for a,r,b in lv:
            ring(m,8,r,Y(a,.6 if a==0 else 0),r,Y(b),TRIM,WHITE,0,2,spin=.5);ring(m,8,r+.35,Y(b),r+.35,Y(b,.3),TRIM,WHITE,0,spin=.5);ring(m,8,r+.35,Y(b,.3),r*.62,Y(b+.07,.1),TRIM,C if v==0 else LEAD,0,spin=.5)
        if v==0:
            ring(m,8,.55,Y(.83),.85,Y(.87),TRIM,C,0);ring(m,8,.85,Y(.87),.1,Y(.95),TRIM,C,0);ring(m,4,.09,Y(.94),.03,Y(1.),TRIM,GOLD,0)
        else:                                          # 皇冠
            ring(m,8,.9,Y(.80),1.35,Y(.835),TRIM,GOLD,0);ring(m,8,1.3,Y(.835),1.15,Y(.88),TRIM,BLUE,0);ring(m,8,1.15,Y(.88),.2,Y(.925),TRIM,BLUE,0);ring(m,4,.22,Y(.92),.04,Y(1.),TRIM,GOLD,0)
    elif v==1:
        for k in (-1,1):m.tri([P(-1,Y(0),(k,0)),P(1,Y(0),(k,0)),P(0,Y(.14),(k,0))],(0,0,k),WALL,0,0);m.tri([P((k,0),Y(0),-1),P((k,0),Y(0),1),P((k,0),Y(.14),0)],(k,0,0),WALL,0,0)
        ring(m,8,2.7,Y(0,.1),1.5,Y(.16),TRIM,C,0,spin=.5);ring(m,8,1.5,Y(.16),1.0,Y(.45),TRIM,C,0,spin=.5);ring(m,8,1.0,Y(.45),.05,Y(1.),TRIM,C,0,spin=.5)
        for x in (-.86,.86):
            for z in (-.86,.86):ring(m,4,.42,Y(0,.1),.03,Y(.2),TRIM,C,1,at=(x,z),spin=.5)
    elif v in (2,5):
        if v==5:shaft_top=.30;[m.box((-.86,0),(.86,0),Y(0),Y(.3),(-.86,0),(.86,0),FACADE,2,0,'fblr',1.,[(0,1),(1,1),(1,0),(0,0)])];b=.3
        else:b=0
        w=.98 if v==2 else .86
        for a,q,c,d,nn in ((-1,-1,1,-1,(0,.35,-1)),(1,-1,1,1,(1,.35,0)),(1,1,-1,1,(0,.35,1)),(-1,1,-1,-1,(-1,.35,0))):
            m.tri([P((a*w,a*.3),Y(b),(q*w,q*.3)),P((c*w,c*.3),Y(b),(d*w,d*.3)),P(0,Y(1.),0)],tuple(t/1.06 for t in nn),TRIM,C if v==5 else LEAD,0)
        ring(m,4,.12,Y(1.,-.3),.03,Y(1.,1.3),TRIM,GOLD,1)
    elif v==3:
        ring(m,8,2.0,Y(0,.1),2.0,Y(.34),TRIM,WHITE,0,2,spin=.5);ring(m,8,2.3,Y(.34),2.3,Y(.38),TRIM,STONE,0,spin=.5)
        for a,b in ((0,.6),(.6,1.1),(1.1,1.5)):ring(m,8,2.2*np.cos(a),Y(.38+.30*np.sin(a)),2.2*np.cos(b),Y(.38+.30*np.sin(b)),TRIM,RED,0,spin=.5)
        ring(m,8,.6,Y(.66),.6,Y(.82),TRIM,WHITE,0);ring(m,8,.75,Y(.82),.05,Y(1.),TRIM,RED,0)
        for x in (-.86,.86):
            for z in (-.86,.86):ring(m,4,.4,Y(0,.1),.05,Y(.24),TRIM,STONE,1,at=(x,z),spin=.5)
    else:
        for k in np.linspace(-.84,.84,4):
            for q in (-1,1):m.box((k,-.42),(k,.42),Y(0),Y(0,.95),(q,-.15),(q,.15),WALL,0,1);m.box((q,-.15),(q,.15),Y(0),Y(0,.95),(k,-.42),(k,.42),WALL,0,1)
        for x in (-1,1):
            for z in (-1,1):m.box((x,-.4),(x,.4),Y(-0.,-3.),Y(.3),(z,-.4),(z,.4),WALL,0,0);ring(m,4,.52,Y(.3),.03,Y(1.),TRIM,STONE,0,at=(x,z),spin=.5)
        m.quad(P(-1,Y(0,.2),-1),P(1,Y(0,.2),-1),P(1,Y(0,.2),1),P(-1,Y(0,.2),1),(0,1,0),TRIM,LEAD,0)
    return m
def church(n,f,v):
    """教堂正身：屋脊朝里。0 哥特扶壁 1 南欧卷涡山墙，侧廊压低"""
    m=Module();S=2
    for x in (-1,1):
        w=.6;y=(.58,0,0)
        m.quad(P(x,(0,0,-6),-1),P(x,(0,0,-6),1),P(x,y,1),P(x,y,-1),(x,0,0),FACADE,1,0,[(0,1),(1.25,1),(1.25,0),(0,0)])
        m.quad(P((x,x*.35),(.58,0,-.1),-1),P((x,x*.35),(.58,0,-.1),1),P(x*w,(.80,0,0),1),P(x*w,(.80,0,0),-1),(x*.7,.7,0),ROOF,0,0)
        m.quad(P(x*w,(.78,0,0),-1),P(x*w,(.78,0,0),1),P(x*w,1,1),P(x*w,1,-1),(x,0,0),FACADE,5,0,[(0,.6),(1.25,.6),(1.25,0),(0,0)])
        m.quad(P((x*w,x*.4),(1,0,-.3),(-1,-.1)),P((x*w,x*.4),(1,0,-.3),(1,.2)),P(0,(1,1,0),(1,.2)),P(0,(1,1,0),(-1,-.1)),(x*.8,.6,0),ROOF,0,0)
        if v==0:
            for z in np.linspace(-.9,.9,5):m.box((x,min(0,x*.9)),(x,max(0,x*.9)),(0,0,-4),(.50,0,0),(z,-.35),(z,.35),WALL,0,1,'fblrt')
    for z in (-1,1):
        uv=[(0,1),(1,1),(1,0),(0,0)]
        m.quad(P(-1,(0,0,-6),z),P(1,(0,0,-6),z),P(1,(0,0,0),z),P(-1,(0,0,0),z),(0,0,z),WALL,1,0)
        m.quad(P(-1,0,z),P(1,0,z),P(1,(.58,0,0),z),P(-1,(.58,0,0),z),(0,0,z),FACADE,0 if z<0 else 1,0,uv)
        m.quad(P(-.6,(.58,0,0),z),P(.6,(.58,0,0),z),P(.6,1,z),P(-.6,1,z),(0,0,z),FACADE,4,0,[(.12,1),(.88,1),(.88,.02),(.12,.02)])
        m.tri([P(-.6,1,z),P(.6,1,z),P(0,(1,1,0),z)],(0,0,z),WALL,0,0)
        for x in (-1,1):m.tri([P(x,(.58,0,0),z),P(x*.6,(.58,0,0),z),P(x*.6,(.80,0,0),z)],(0,0,z),WALL,0,0)
    if v==1:
        m.box((-.66,0),(.66,0),(1,0,-.2),(1,0,.3),(-1,-.35),(-1,.3),TRIM,STONE,1);m.box((-.36,0),(.36,0),(1,0,.3),(1,.62,0),(-1,-.2),(-1,.2),WALL,0,0)
        m.tri([P(-.42,(1,.62,0),(-1,-.24)),P(.42,(1,.62,0),(-1,-.24)),P(0,(1,1.12,0),(-1,-.24))],(0,0,-1),TRIM,STONE,0)
    m.box((0,-.06),(0,.06),(1,1,0),(1,1,1.5),(-1,-.1),(-1,.02),TRIM,GOLD,2);m.box((0,-.4),(0,.4),(1,1,.8),(1,1,.95),(-1,-.1),(-1,.02),TRIM,GOLD,2)
    m.ridgez(-1,1);return m
def palace(n,f,v):
    """市政厅、商馆：平檐四坡顶，中间一段出头带三角山花；1 顶上加小穹顶 2 底层拱廊"""
    m=Module();m.walls(max(n,4),f,1 if v==2 else 0,2);m.hip(.5,.5,'x',.95,col=STONE)
    x=.30;z=(-1,-.7);t=(1,0,.3)
    for k in range(f):
        a,b=(k/f,0,0),((k+1)/f,0,.3 if k==f-1 else 0);m.quad(P(-x,a,z),P(x,a,z),P(x,b,z),P(-x,b,z),(0,0,-1),FACADE,(1 if v==2 else 0) if k==0 else 2,0,[(0,1),(.75,1),(.75,0),(0,0)])
    for q in (-1,1):m.quad(P(q*x,(0,0,-4),z),P(q*x,(0,0,-4),-1),P(q*x,t,-1),P(q*x,t,z),(q,0,0),WALL,0,0)
    m.tri([P((-x,-.3),t,(-1,-.9)),P((x,.3),t,(-1,-.9)),P(0,(1,.62,.3),(-1,-.9))],(0,0,-1),FACADE,4,0,[(0,1),(1,1),(.5,.1)])
    for q in (-1,1):m.quad(P((q*x,q*.4),t,(-1,-1.)),P((q*x,q*.4),t,(-.2,0)),P(0,(1,.66,.3),(-.2,0)),P(0,(1,.66,.3),(-1,-1.)),(q*.5,.86,0),ROOF,0,0)
    if v==1:
        ring(m,8,2.4,(1,.4,0),2.4,(1,1,2.6),TRIM,WHITE,0,1,spin=.5);ring(m,8,2.75,(1,1,2.6),2.75,(1,1,2.95),TRIM,STONE,0,spin=.5)
        for a,b in ((0,.55),(.55,1.05),(1.05,1.45)):ring(m,8,2.5*np.cos(a),(1,1,2.95+2.6*np.sin(a)),2.5*np.cos(b),(1,1,2.95+2.6*np.sin(b)),TRIM,COPPER,0,spin=.5)
        ring(m,6,.45,(1,1,5.4),.45,(1,1,6.5),TRIM,WHITE,0);ring(m,6,.6,(1,1,6.5),.03,(1,1,8.),TRIM,COPPER,0)
    for q in (-.62,.62):m.chimney(q,.0,.8,1.1,.5,BRICK,1,False)
    return m
def yagura(n,f,v):
    """日本城楼：斜面石垣上的白壁楼，一层比一层收，腰檐四坡；顶层歇山。f 是层数"""
    m=Module();tiers=f;b=3.4 if v&1 else 0.;edge=1.5
    if b:
        for a,q,c,d,nn in ((-1,-1,1,-1,(0,.35,-1)),(1,-1,1,1,(1,.35,0)),(1,1,-1,1,(0,.35,1)),(-1,1,-1,-1,(-1,.35,0))):
            k=(.18+edge);m.quad(P((a,a*(k+2)),(0,0,-6),(q,q*(k+2))),P((c,c*(k+2)),(0,0,-6),(d,d*(k+2))),P((c,c*.18),(0,0,b),(d,d*.18)),P((a,a*.18),(0,0,b),(q,q*.18)),tuple(t/1.06 for t in nn),TRIM,STONE,0,None,(.7,.7,1,1))
    for k in range(tiers):
        s=1-.24*k;y0=(k/tiers,0,b*(1-k/tiers));y1=((k+1)/tiers,0,b*(1-(k+1)/tiers));last=k==tiers-1
        cut=lambda y:(y[0],y[1],y[2])
        wall_top=(y1[0]-.36/tiers,0,y1[2]) if not last else y1
        for a,q,c,d,nn in ((-1,-1,1,-1,(0,0,-1)),(1,-1,1,1,(1,0,0)),(1,1,-1,1,(0,0,1)),(-1,1,-1,-1,(-1,0,0))):
            m.quad(P(a*s,y0,q*s),P(c*s,y0,d*s),P(c*s,wall_top,d*s),P(a*s,wall_top,q*s),nn,FACADE,3 if k==0 else 2,0,[(0,1),(1,1),(1,0),(0,0)])
            if last:continue
            o=1.5;s2=s-.24;lo=(wall_top[0],0,wall_top[2]-.55)
            m.quad(P((a*s,a*o),lo,(q*s,q*o)),P((c*s,c*o),lo,(d*s,d*o)),P(c*s2,y1,d*s2),P(a*s2,y1,q*s2),(nn[0]*.5,.86,nn[2]*.5),ROOF,0,0)
            lw=(lo[0],0,lo[2]-.22);m.quad(P((a*s,a*o),lw,(q*s,q*o)),P((c*s,c*o),lw,(d*s,d*o)),P((c*s,c*o),lo,(d*s,d*o)),P((a*s,a*o),lo,(q*s,q*o)),nn,TRIM,LIME,1)
            m.quad(P((a*s,a*o),lw,(q*s,q*o)),P((c*s,c*o),lw,(d*s,d*o)),P(c*s,wall_top,d*s),P(a*s,wall_top,q*s),(0,-1,0),TRIM,LIME,1,None,.5)
    s=1-.24*(tiers-1);o=1.6;lo=(1,0,-.45);mid=(1,.34,0);gx=s*.72
    for q in (-1,1):                                   # 歇山：下半四坡，上半双坡，三角是白灰的破风
        m.quad(P((-s,-o),lo,(q*s,q*o)),P((s,o),lo,(q*s,q*o)),P(gx,mid,q*s*.5),P(-gx,mid,q*s*.5),(0,.86,q*.5),ROOF,0,0)
        m.quad(P((-gx,-.35),mid,q*s*.5),P((gx,.35),mid,q*s*.5),P((gx,.35),(1,1,0),0),P((-gx,-.35),(1,1,0),0),(0,.7,q*.7),ROOF,0,0)
        m.quad(P((q*s,q*o),lo,(-s,-o)),P((q*s,q*o),lo,(s,o)),P(q*gx,mid,s*.5),P(q*gx,mid,-s*.5),(q*.5,.86,0),ROOF,0,0)
        m.tri([P(q*gx,mid,-s*.5),P(q*gx,mid,s*.5),P(q*gx,(1,.95,0),0)],(q,0,0),FACADE,4,0,[(.2,1),(.8,1),(.5,.2)])
        for a in (-1,1):m.quad(P((q*gx,q*.35),(1,.28,0),a*s*.5),P((q*gx,q*.35),(1,.40,0),a*s*.5),P((q*gx,q*.35),(1,1.04,0),0),P((q*gx,q*.35),(1,.88,0),0),(q,0,0),TRIM,LIME,1)
        m.quad(P((-s,-o),(1,0,-.55),(q*s,q*o)),P((s,o),(1,0,-.55),(q*s,q*o)),P((s,o),lo,(q*s,q*o)),P((-s,-o),lo,(q*s,q*o)),(0,0,q),TRIM,LIME,1);m.quad(P((q*s,q*o),(1,0,-.55),(-s,-o)),P((q*s,q*o),(1,0,-.55),(s,o)),P((q*s,q*o),lo,(s,o)),P((q*s,q*o),lo,(-s,-o)),(q,0,0),TRIM,LIME,1)
        m.quad(P((-s,-o),(1,0,-.55),(q*s,q*o)),P((s,o),(1,0,-.55),(q*s,q*o)),P(s,1,q*s),P(-s,1,q*s),(0,-1,0),TRIM,LIME,1,None,.5)
        m.box((q*gx,q*.35-.18),(q*gx,q*.35+.18),(1,1,0),(1,1,.95),(0,-.16),(0,.16),TRIM,GREY if v<2 else GOLD,1)
    m.box((-gx,-.35),(gx,.35),(1,1,-.05),(1,1,.38),(0,-.18),(0,.18),TRIM,GREY,0,'fblrt');return m
def temple(n,f,v):
    """东方殿堂：石台、红柱、歇山大屋顶；f=2 是重檐"""
    m=Module();n=max(3,n);b=.9
    m.box((-1,-1.4),(1,1.4),(0,0,-5),(0,0,b),(-1,-1.4),(1,1.4),TRIM,STONE,0,'fblrt',.9);m.box((0,-1.8),(0,1.8),(0,0,-3),(0,0,b*.5),(-1,-2.6),(-1,-1.4),TRIM,STONE,1,'flrt')
    low=.62 if f>1 else 1.
    for a,q,c,d,nn in ((-1,-1,1,-1,(0,0,-1)),(1,-1,1,1,(1,0,0)),(1,1,-1,1,(0,0,1)),(-1,1,-1,-1,(-1,0,0))):
        fr=nn[2]!=0;u=n/4 if fr else .75
        m.quad(P(a,(0,0,b),q),P(c,(0,0,b),d),P(c,(low,0,0),d),P(a,(low,0,0),q),nn,FACADE,2 if fr else 3,0,[(0,1),(u,1),(u,0),(0,0)])
        if f>1:
            t=.74;o=1.5;e=(low,0,-.35);hi=(low,0,1.1)
            m.quad(P((a,a*o),e,(q,q*o)),P((c,c*o),e,(d,d*o)),P(c*t,hi,d*t),P(a*t,hi,q*t),(nn[0]*.45,.9,nn[2]*.45),ROOF,0,0)
            m.quad(P((a,a*o),(low,0,-.6),(q,q*o)),P((c,c*o),(low,0,-.6),(d,d*o)),P(c,(low,0,-.1),d),P(a,(low,0,-.1),q),(0,-1,0),TRIM,RED,1,None,.5)
            m.quad(P((a,a*o),(low,0,-.6),(q,q*o)),P((c,c*o),(low,0,-.6),(d,d*o)),P((c,c*o),e,(d,d*o)),P((a,a*o),e,(q,q*o)),nn,TRIM,GREY,1)
            m.quad(P(a*t,hi,q*t),P(c*t,hi,d*t),P(c*t,1,d*t),P(a*t,1,q*t),nn,FACADE,3,0,[(0,.5),(u,.5),(u,0),(0,0)])
    s=.74 if f>1 else 1.;o=1.5;lo=(1,0,-.4);co=(1,0,.15);mid=(1,.30,0);gx=s*.70;k=.55
    E=lambda x,z:P((x*s,x*o),co,(z*s,z*o))
    for q in (-1,1):
        for g0,g1 in ((-1,0),(0,1)):                   # 檐角起翘：中间低两头高
            A=E(g0,q) if g0 else P(0,lo,(q*s,q*o));B=E(g1,q) if g1 else P(0,lo,(q*s,q*o))
            m.quad(A,B,P(gx*g1,mid,q*s*k),P(gx*g0,mid,q*s*k),(0,.9,q*.45),ROOF,0,0)
            C=lambda p:P(p.x,(p.y[0],p.y[1],p.y[2]-.28),p.z)
            m.quad(C(A),C(B),B,A,(0,0,q),TRIM,GREY,1);m.quad(C(A),C(B),P(s*g1,(1,0,-.1),q*s),P(s*g0,(1,0,-.1),q*s),(0,-1,0),TRIM,RED,1,None,.5)
            A=P((q*s,q*o),co if g0 else lo,(g0*s,g0*o));B=P((q*s,q*o),co if g1 else lo,(g1*s,g1*o))
            m.quad(A,B,P(q*gx,mid,g1*s*k),P(q*gx,mid,g0*s*k),(q*.45,.9,0),ROOF,0,0);m.quad(C(A),C(B),B,A,(q,0,0),TRIM,GREY,1)
        m.quad(P((-gx,-.3),mid,q*s*k),P((gx,.3),mid,q*s*k),P((gx,.3),(1,1,0),0),P((-gx,-.3),(1,1,0),0),(0,.75,q*.65),ROOF,0,0)
        m.tri([P(q*gx,mid,-s*k),P(q*gx,mid,s*k),P(q*gx,(1,.96,0),0)],(q,0,0),WALL,0,0,None,.7)
        for a in (-1,1):m.quad(P((q*gx,q*.32),(1,.22,0),a*s*k),P((q*gx,q*.32),(1,.36,0),a*s*k),P((q*gx,q*.32),(1,1.04,0),0),P((q*gx,q*.32),(1,.90,0),0),(q,0,0),TRIM,COPE,1)
        m.box((q*gx,q*.2-.22),(q*gx,q*.2+.22),(1,1,0),(1,1,1.15),(0,-.2),(0,.2),TRIM,GREY,0)
    m.box((-gx,-.2),(gx,.2),(1,1,-.05),(1,1,.5),(0,-.2),(0,.2),TRIM,GREY,0,'fblrt');return m
def pagoda(n,f,v):
    """楼阁式塔：七层八角，层层腰檐平座"""
    m=Module();T=5 if v else 7
    ring=lambda q,k,*a,**b:globals()['ring'](q,4 if v and k==8 else k,*a,**b)          # 日本的塔是方的
    ring(m,8,5.6,(0,0,-6),5.2,(0,0,.9),TRIM,STONE,0,spin=.5);ring(m,8,5.2,(0,0,.9),.1,(0,0,.95),TRIM,STONE,0,spin=.5)
    for k in range(T):
        r=4.1-.34*k*(7/T);y=lambda t,o=0.:(k/T+t/T,0,o+.9*(1-k/T))
        ring(m,8,r,y(0),r,y(.70),FACADE,0,0,1 if v==0 else 2,spin=.5);ring(m,8,r+1.25,y(.66),r-.2,y(1.02),ROOF,0,0,spin=.5);ring(m,8,r+1.25,y(.66,-.2),r+1.25,y(.66),TRIM,GREY,1,spin=.5);ring(m,8,r,y(.70),r+1.25,y(.66,-.2),TRIM,RED,1,spin=.5,ao=.5)
        if k:ring(m,8,r+.55,y(.04),r+.55,y(.20),TRIM,RED,1,spin=.5)
    r=4.1-.34*(T-1)*(7/T);ring(m,8,r*.9,(1,0,0),.3,(1,.45,0),ROOF,0,0,spin=.5);ring(m,6,.32,(1,.42,0),.05,(1,1,0),TRIM,GOLD,0);[ring(m,6,.62,(1,.52+.1*j,0),.62,(1,.55+.1*j,0),TRIM,GOLD,1) for j in range(3)]
    return m
# ================= 码头上的货和人 =================
FAR=False                                               # 正在捏远看的那一份，见 bake
def cone(m,x,z,y0,a0,b0,y1,a1,b1,mat,aux,r=1,n=8,ao=1.,cap=False,spin=.5):
    """椭圆截面的一段：从 y0（半径 a0×b0）到 y1（半径 a1×b1），全是米"""
    up=((a0+b0)-(a1+b1))/2/max(.02,y1-y0)
    if FAR:                                                # 远看的一份：少几棱，粗细按截面积补回来；细的不封口
        r_=max(a0,b0,a1,b1);n=3 if r_<.12 else 4 if n<=6 else 5;cap=cap and r_>=.12;k_=(2*np.pi/n/np.sin(2*np.pi/n))**.5;a0,b0,a1,b1=a0*k_,b0*k_,a1*k_,b1*k_
    for i in range(n):
        p,q=2*np.pi*(i+spin)/n,2*np.pi*(i+1+spin)/n;c=(p+q)/2;l=hyp((1,up))
        pt=lambda t,a,b,y:P((0,x+a*np.cos(t)),(0,0,y),(0,z+b*np.sin(t)))
        m.quad(pt(p,a0,b0,y0),pt(q,a0,b0,y0),pt(q,a1,b1,y1),pt(p,a1,b1,y1),(np.cos(c)/l,max(-1,min(1,up/l)),np.sin(c)/l),mat,aux,r,None,(ao*.8,ao*.8,ao,ao))
        if cap:m.tri([pt(p,a1,b1,y1),pt(q,a1,b1,y1),P((0,x),(0,0,y1),(0,z))],(0,1,0),mat,aux,r,None,ao)
def block(m,x,z,y,w,d,h,mat,aux,r=1,sides='fblrt'):
    m.box((0,x-w/2),(0,x+w/2),(0,0,y),(0,0,y+h),(0,z-d/2),(0,z+d/2),mat,aux,r,sides)
def crate(m,x,z,y,w,d,h,r=1):
    """板条箱：箱身加四边的压条"""
    block(m,x,z,y,w,d,h,TRIM,OAK,r);e=.07
    for k in (y+.01,y+h-.11):block(m,x,z,k,w+.06,d+.06,.10,TRIM,WOOD,2,'fblr')
    for u in (-1,1):block(m,x+u*(w/2-e/2),z,y,e+.02,d+.06,h,TRIM,WOOD,2,'fb')
def barrel(m,x,z,y,r=.36,h=.95,rank=1):
    """立着的桶：中间鼓，两道铁箍"""
    ys=(0,.28,.5,.72,1);rs=(.80,.97,1.,.97,.80)
    for a,b,p,q in zip(ys,ys[1:],rs,rs[1:]):cone(m,x,z,y+a*h,r*p,r*p,y+b*h,r*q,r*q,TRIM,OAK,rank,8)
    cone(m,x,z,y+h*.94,r*.72,r*.72,y+h*.95,.01,.01,TRIM,WOOD,rank,8)
    for k in (.24,.72):cone(m,x,z,y+k*h,r*1.0,r*1.0,y+k*h+.06,r*1.0,r*1.0,TRIM,BLACK,2,8)
def cask(m,x,z,y,r=.36,h=.95):
    """横躺的桶，轴朝海"""
    n=8;zs=(-.5,-.2,.2,.5);rs=(.80,1.,1.,.80)
    for a,b,p,q in zip(zs,zs[1:],rs,rs[1:]):
        for i in range(n):
            t0,t1=2*np.pi*i/n,2*np.pi*(i+1)/n;t=(t0+t1)/2;pt=lambda t,k,u:P((0,x+r*k*np.cos(t)),(0,0,y+r+r*k*np.sin(t)),(0,z+u*h))
            m.quad(pt(t0,p,a),pt(t1,p,a),pt(t1,q,b),pt(t0,q,b),(np.cos(t),np.sin(t),0),TRIM,OAK,1,None,.6+.4*max(0,np.sin(t)))
    for i in range(n):
        t0,t1=2*np.pi*i/n,2*np.pi*(i+1)/n;pt=lambda t:P((0,x+r*.8*np.cos(t)),(0,0,y+r+r*.8*np.sin(t)),(0,z-.47*h));m.tri([pt(t0),pt(t1),P((0,x),(0,0,y+r),(0,z-.47*h))],(0,0,-1),TRIM,WOOD,1)
def sack(m,x,z,y,a=.42,b=.28,h=.30,col=CANVAS):
    cone(m,x,z,y,a*.86,b*.86,y+h*.45,a,b,TRIM,col,1,8,.85);cone(m,x,z,y+h*.45,a,b,y+h,a*.45,b*.45,TRIM,col,1,8,1.,True)
def bale(m,x,z,y,w,d,h):
    block(m,x,z,y,w,d,h,WALL,0,1)
    for u in (-.27,.27):block(m,x+u*w,z,y-.01,.07,d+.05,h+.04,TRIM,WOOD,2,'fbt')
    block(m,x,z,y+h*.47,w+.05,d+.05,.07,TRIM,WOOD,2,'fblr')
def jar(m,x,z,y,r=.24,h=.72):
    for (a,p),(b,q) in zip(((0,.5),(.35,1.),(.62,.95),(.84,.42)),((.35,1.),(.62,.95),(.84,.42),(1.,.55))):cone(m,x,z,y+a*h,r*p,r*p,y+b*h,r*q,r*q,TRIM,BRICK,1,8)
def cargo(n,f,v):
    """一堆货。0 板条箱 1 桶 2 麻袋 3 杂货 4 捆包 5 陶瓮 6 木料 7 手推车"""
    m=Module();m.grain=True
    if v==0:
        crate(m,-.78,.1,0,1.05,.95,.92,0);crate(m,.38,.16,0,1.15,1.0,.80,0);crate(m,-.35,.14,.92,.95,.82,.70);crate(m,1.28,-.18,0,.62,.62,.52)
    elif v==1:
        for x in (-1.0,-.24,.52):cask(m,x,.1,0)
        for x in (-.62,.14):cask(m,x,.1,.64)
        barrel(m,1.32,-.1,0);barrel(m,1.36,.68,0)
    elif v==2:
        for x,z,y in ((-1.,.1,0),(-.2,.05,0),(.6,.12,0),(1.3,0,0),(-.62,.62,0),(.2,.66,0),(-.6,.12,.27),(.2,.1,.27),(.92,.2,.27),(-.2,.16,.54),(.5,.2,.54)):sack(m,x,z,y)
    elif v==3:
        crate(m,-.9,.2,0,.98,.9,.84,0);barrel(m,.02,.3,0);barrel(m,.76,.1,0);sack(m,1.35,.2,0);sack(m,-.9,.1,.84);cone(m,.4,-.5,0,.34,.34,.18,.30,.30,TRIM,STRAW,1,8,.9,True);cone(m,.4,-.5,.18,.24,.24,.30,.20,.20,TRIM,STRAW,2,8,.9,True)
    elif v==4:
        bale(m,-.82,.1,0,1.05,.8,.72);bale(m,.32,.14,0,1.05,.8,.72);bale(m,-.25,.12,.73,1.05,.78,.68);bale(m,1.36,-.05,0,.8,.7,.6)
    elif v==5:
        for x,z in ((-1.1,.1),(-.55,.3),(0,.05),(.52,.32),(1.05,.05),(-.8,.72),(.25,.7)):jar(m,x,z,0)
        crate(m,1.42,.55,0,.6,.6,.5)
    elif v==6:
        for j in range(3):
            for k in range(4-j):block(m,0,-.45+.30*k+.15*j,.22*j,3.1,.27,.2,TRIM,OAK if (j+k)%2 else WOOD,1,'fblrt')
        for x in (-1.1,1.1):block(m,x,0,-.0,.16,1.3,.05,TRIM,WOOD,2)
    else:
        block(m,0,.1,.62,1.9,1.0,.10,TRIM,OAK,1,'fblrtd');[block(m,0,.1+z,.72,1.9,.06,.34,TRIM,WOOD,1) for z in (-.48,.48)]
        for z in (-.62,.82):
            for i in range(10):
                a,b=2*np.pi*i/10,2*np.pi*(i+1)/10;pt=lambda t,r:P((0,.1+r*np.cos(t)),(0,0,.55+r*np.sin(t)),(0,z));m.quad(pt(a,.55),pt(b,.55),pt(b,.44),pt(a,.44),(0,0,-1 if z<0 else 1),TRIM,WOOD,1)
                if i%2==0:m.quad(pt(a-.05,.44),pt(a+.05,.44),pt(a+.3,.05),pt(a-.3,.05),(0,0,-1 if z<0 else 1),TRIM,OAK,2)
        for z in (-.3,.5):m.box((0,-2.1),(0,-.9),(0,0,.58),(0,0,.66),(0,z-.04),(0,z+.04),TRIM,OAK,1)
        for x,z,y in ((-.5,.1,.72),(.2,.15,.72),(-.15,.1,.98)):sack(m,x,z,y)
    return m
def beam(m,A,B,w,aux,r=1,d=None,lo=None,hi=None,mat=TRIM,cap=True):
    """一根斜的方料，从 A 到 B，全是米。lo、hi：两头各归哪一段活动件"""
    A,B=np.array(A,float),np.array(B,float);v=(B-A)/np.linalg.norm(B-A);a=np.cross(v,(0,0,1.) if abs(v[2])<.9 else (1.,0,0));a/=np.linalg.norm(a);b=np.cross(v,a);d=d or w
    C=[(x*a*w+y*b*d)/2 for x,y in ((-1,-1),(1,-1),(1,1),(-1,1))];pt=lambda q,l:P((0,q[0]),(0,0,q[1]),(0,q[2]),l=l)
    for i in range(4):
        p,q=C[i],C[(i+1)%4];n=p+q;n=n/np.linalg.norm(n);L=min(6.9,np.linalg.norm(B-A));e=np.linalg.norm(p-q);m.quad(pt(A+p,lo),pt(A+q,lo),pt(B+q,hi),pt(B+p,hi),n,mat,aux,r,[(1,-1-i*.3),(1,-1-i*.3-e),(1+L,-1-i*.3-e),(1+L,-1-i*.3)] if m.grain else None,(.8,.8,1,1))
    if cap and w>.12:
        for e,l,s in ((A,lo,-1),(B,hi,1)):m.quad(*(pt(e+c,l) for c in C),v*s,mat,aux,r,None,.85)
def wheel(m,x,y,z,r,w,aux,spokes=0,rank=1,n=10,hub=.06):
    """立着的轮子或滚筒，轴朝 z：滑轮、绞盘、踏轮都用它"""
    for i in range(n):
        p,q=2*np.pi*i/n,2*np.pi*(i+1)/n;c=(p+q)/2;pt=lambda t,k,s:P((0,x+k*np.cos(t)),(0,0,y+k*np.sin(t)),(0,z+s*w/2))
        m.quad(pt(p,r,-1),pt(q,r,-1),pt(q,r,1),pt(p,r,1),(np.cos(c),np.sin(c),0),TRIM,aux,rank)
        for s in (-1,1):
            if spokes:m.quad(pt(p,r,s),pt(q,r,s),pt(q,r*.86,s),pt(p,r*.86,s),(0,0,s),TRIM,aux,rank)
            else:m.tri([pt(p,r,s),pt(q,r,s),P((0,x),(0,0,y),(0,z+s*w/2))],(0,0,s),TRIM,aux,rank)
        if spokes:m.quad(pt(p,r*.86,1),pt(q,r*.86,1),pt(q,r*.86,-1),pt(p,r*.86,-1),(-np.cos(c),-np.sin(c),0),TRIM,aux,rank,None,.6)
    for k in range(spokes):
        t=2*np.pi*k/spokes
        for s in (-1,1):beam(m,(x,y,z+s*w*.42),(x+r*.92*np.cos(t),y+r*.92*np.sin(t),z+s*w*.42),hub,aux,rank,cap=False)
def windlass(m,x,z,y=.72,w=1.25):
    """绞盘：两片木架夹一根横滚筒，绕着绳子，两头插着扳棍"""
    for s in (-1,1):
        q=z+s*w/2;block(m,x,q,0,.85,.16,.14,TRIM,OAK);beam(m,(x-.34,.1,q),(x,y+.22,q),.15,OAK);beam(m,(x+.34,.1,q),(x,y+.22,q),.15,OAK)
        for k in range(4):
            t=np.pi*k/2+.5;beam(m,(x,y,z+s*(w/2+.17)),(x+.62*np.cos(t),y+.62*np.sin(t),z+s*(w/2+.17)),.06,WOOD,2)
    wheel(m,x,y,z,.13,w+.5,WOOD,n=8);wheel(m,x,y,z,.19,w*.55,CANVAS,n=8)
def hung(m,x,y,z,v):
    """钩子吊着的一捆货：绳从滑轮垂下来，绳头和货一起升降"""
    for e in (-.05,.05):beam(m,(x,y,z+e),(x,1.95,z+e),.045,CANVAS,1,hi=6,cap=False)
    m.limb=6;wheel(m,x,1.92,z,.13,.10,OAK,n=8);beam(m,(x,1.80,z),(x,1.55,z),.05,BLACK,1,cap=False)
    if v==0:
        crate(m,x,z,.30,1.0,.9,.82);T=1.12
    elif v==1:bale(m,x,z,.30,1.15,.82,.72);T=1.02
    else:
        for u,q in ((-.27,-.2),(.27,-.18),(0,.27)):jar(m,x+u,z+q,.30)
        block(m,x,z,.22,1.15,1.05,.08,TRIM,WOOD);T=1.02
    for u in (-1,1):
        for q in (-1,1):beam(m,(x+u*.50,T if v<2 else .3,z+q*.42),(x,1.58,z),.04,CANVAS,2,cap=False)
    m.limb=0
def crane(n,f,v):
    """突堤上的吊架，臂朝 -x 伸到水面上。0 北方：转柱加斜臂，绞盘上搭个小棚；1 南方：人字架；2 东方：斜桅，两边拉绳。都有滑轮、绞盘、一捆正在吊的货"""
    m=Module();m.grain=True
    if v==0:
        post=1.05
        for a,b in (((-.2,0,0),(2.35,0,0)),((post,0,-1.35),(post,0,1.35))):beam(m,(a[0],.13,a[2]),(b[0],.13,b[2]),.30,OAK)
        beam(m,(post,0,0),(post,5.7,0),.40,OAK,0)
        for s in (-1,1):beam(m,(post,.2,s*1.2),(post,1.9,s*.12),.20,OAK)
        beam(m,(post+1.2,.2,0),(post+.1,1.95,0),.20,OAK);tip=(-2.55,6.15,0);foot=(post-.15,2.15,0)
        for s in (-1,1):beam(m,(foot[0],foot[1],s*.17),(tip[0],tip[1],s*.15),.20,WOOD,0)
        for t in (.3,.62,.95):q=[a+(b-a)*t for a,b in zip(foot,tip)];block(m,q[0],0,q[1]-.08,.16,.44,.16,TRIM,OAK)
        beam(m,(post-.1,4.2,0),(-.72,4.30,0),.18,OAK)                                                  # 横撑
        for s in (-1,1):beam(m,(post,5.55,s*.12),(tip[0]+.2,tip[1],s*.12),.05,CANVAS,1,cap=False)
        wheel(m,tip[0],tip[1]+.02,0,.24,.13,OAK);wheel(m,post,5.62,0,.20,.13,OAK);block(m,post,0,5.7,.5,.5,.10,TRIM,BLACK);x=post+1.55;windlass(m,x,0)
        beam(m,(tip[0]+.05,tip[1]+.24,0),(post,5.82,0),.045,CANVAS,1,cap=False);beam(m,(post+.18,5.65,0),(x+.12,.80,0),.045,CANVAS,1,cap=False)
        for a in (-.85,.85):
            for b in (-1.05,1.05):beam(m,(x+a,0,b),(x+a,2.15,b),.12,WOOD)
        for s in (-1,1):m.quad(P((0,x+s*1.15),(0,0,2.02),(0,-1.35)),P((0,x+s*1.15),(0,0,2.02),(0,1.35)),P((0,x),(0,0,2.75),(0,1.35)),P((0,x),(0,0,2.75),(0,-1.35)),(s*.53,.85,0),TRIM,WOOD,1);m.quad(P((0,x+s*1.15),(0,0,1.97),(0,-1.35)),P((0,x+s*1.15),(0,0,1.97),(0,1.35)),P((0,x),(0,0,2.70),(0,1.35)),P((0,x),(0,0,2.70),(0,-1.35)),(-s*.5,-.85,0),TRIM,OAK,1,None,.45)
        hung(m,tip[0]-.24,6.15,0,0)
    elif v==1:
        tip=(-2.35,5.35,0)
        for s in (-1,1):beam(m,(-.55,0,s*1.25),(tip[0],tip[1]+.12,s*.10),.24,OAK,0);block(m,-.55,s*1.25,0,.55,.42,.14,TRIM,OAK)
        for t in (.34,.68):
            q=[(-.55)+(tip[0]+.55)*t,tip[1]*t];e=1.25*(1-t)+.1*t+.18;beam(m,(q[0],q[1],-e),(q[0],q[1],e),.15,WOOD)
        for k in range(3):cone(m,tip[0],0,tip[1]-.16+.1*k,.20,.24,tip[1]-.08+.1*k,.20,.24,TRIM,CANVAS,2,8)
        beam(m,(2.05,0,0),(2.05,1.35,0),.30,OAK);beam(m,(2.05,1.2,0),(tip[0],tip[1]+.05,0),.06,CANVAS,1,cap=False)                # 后拉绳
        for s in (-1,1):beam(m,(1.5,.1,s*1.5),(tip[0],tip[1],0),.04,CANVAS,2,cap=False)
        wheel(m,tip[0]-.05,tip[1]-.42,0,.20,.12,OAK);beam(m,(tip[0]-.05,tip[1]-.38,0),(tip[0]-.05,tip[1]+.05,0),.06,BLACK,1,cap=False);windlass(m,.95,0)
        beam(m,(tip[0]+.12,tip[1]-.42,0),(1.02,.85,0),.045,CANVAS,1,cap=False);hung(m,tip[0]-.23,tip[1]-.42,0,1)
    else:
        tip=(-2.55,5.6,0);cone(m,.15,0,0,.42,.42,.36,.34,.34,TRIM,STONE,1,8,1.,True);beam(m,(.15,.2,0),tip,.22,WOOD,0)
        for t in np.linspace(.12,.9,6):q=[.15+(tip[0]-.15)*t,.2+(tip[1]-.2)*t];block(m,q[0],0,q[1]-.04,.25,.25,.08,TRIM,STRAW,2)
        for s in (-1,1):
            beam(m,(1.9,0,s*1.45),(1.9,.75,s*1.45),.20,OAK);beam(m,(1.9,.62,s*1.45),(tip[0]+.12,tip[1]-.2,0),.055,STRAW,1,cap=False)
            beam(m,(.55,.0,s*.85),(-.55,1.75,0),.13,WOOD)
        wheel(m,tip[0],tip[1]-.38,0,.20,.12,OAK);beam(m,(tip[0],tip[1]-.35,0),(tip[0],tip[1],0),.06,STRAW,1,cap=False);windlass(m,1.05,0,.66,1.1)
        beam(m,(tip[0]+.14,tip[1]-.38,0),(1.1,.78,0),.045,STRAW,1,cap=False);hung(m,tip[0]-.2,tip[1]-.38,0,2)
    return m
def stall(n,f,v):
    """货摊：布棚中间塌、边上垂齿，桌上果蔬鱼布，桌下筐。0 斜棚 1 双坡棚；布色用墙色和瓦色相间"""
    m=Module();W,D=2.5,1.25;posts=((-W+.1,-D),(W-.1,-D),(-W+.1,D),(W-.1,D));hi=lambda x,z:(2.55+.28*(z>0) if v==0 else 2.35)-.0
    for x,z in posts:m.box((0,x-.05),(0,x+.05),(0,0,0),(0,0,hi(x,z)),(0,z-.05),(0,z+.05),TRIM,WOOD,1,'fblr')
    N=8
    def cloth(x,t):                                       # t：0 前檐，1 后檐
        sag=.16*np.sin(np.pi*t)*(.6+.4*np.sin(np.pi*(x/W+1)/2))+.05*np.cos(x*3.4)*np.sin(np.pi*t)
        y=2.45+.36*t-sag if v==0 else 2.32+.62*(1-abs(2*t-1))-.5*sag
        return P((0,x*1.05),(0,0,y),(0,-D-.28+t*(2*D+.5)))
    for i in range(N):
        x0,x1=-W+2*W*i/N,-W+2*W*(i+1)/N;mat=(WALL,0) if i%2 else (ROOF,1)
        for a,b in ((0,.5),(.5,1)):
            ny=1.;nz=(-.15 if v==0 else (-.5 if a==0 else .5));m.quad(cloth(x0,a),cloth(x1,a),cloth(x1,b),cloth(x0,b),(0,ny,nz),*mat,0 if False else 1)
        lo=cloth(x0,0),cloth(x1,0);dn=lambda p,k:P(p.x,(0,0,p.y[2]-k),p.z);mid=P((0,(x0+x1)/2*1.05),(0,0,lo[0].y[2]-.34),lo[0].z)
        m.quad(lo[0],lo[1],dn(lo[1],.18),dn(lo[0],.18),(0,.1,-1),*mat,1,None,.92);m.tri([dn(lo[0],.18),dn(lo[1],.18),mid],(0,.1,-1),*mat,2,None,.92)
    block(m,0,-.25,.72,4.5,1.15,.07,TRIM,OAK,1,'fblrtd')
    for x in (-2.1,-.7,.7,2.1):block(m,x,-.7,0,.09,.09,.72,TRIM,WOOD,1,'flr')
    m.quad(P((0,-2.2),(0,0,.1),(0,.2)),P((0,2.2),(0,0,.1),(0,.2)),P((0,2.2),(0,0,.72),(0,.2)),P((0,-2.2),(0,0,.72),(0,.2)),(0,0,-1),TRIM,BLACK,1,None,.5)
    heap=((-1.85,RED),(-1.1,STRAW),(-.36,GREEN),(.38,CANVAS),(1.12,BRICK),(1.86,GOLD))
    for x,c in heap:
        block(m,x,-.28,.79,.66,.9,.10,TRIM,WOOD,2,'fblr');cone(m,x,-.28,.82,.30,.40,1.08,.10,.14,TRIM,c,1,6,1.,True)
        for u,w in ((-.12,-.5),(.12,-.42),(0,-.2)):cone(m,x+u,w,.86,.09,.09,1.0,.03,.03,TRIM,c,2,5,1.,True)
    for x in (-1.6,-.2,1.3):cone(m,x,-.72,0,.24,.24,.34,.31,.31,TRIM,STRAW,1,8,.8);cone(m,x,-.72,.34,.31,.31,.42,.12,.12,TRIM,(BRICK,GREEN,CANVAS)[int(x)%3],2,8,1.,True)
    return m
def person(n,f,v):
    """人，约 1.7 米，脸朝 +x。0 空手 1 扛货 2 女子提篮 3 站着；n 是头上：2 露发 3 宽檐毡帽 4 缠头 5 斗笠"""
    m=Module();skirt=v==2;L=.92
    if FAR:                                                # 二十来个像素高的人：一样的个头、衣色、步子，三角少到四分之一
        for k,z in ((2,-.10),(3,.10)):m.limb=k;cone(m,0,z,.10,.078,.07,L,.10,.095,ROOF,1,1,6);cone(m,.05,z,0,.13,.06,.11,.08,.055,TRIM,BLACK,1,6)
        m.limb=1
        if skirt:cone(m,0,0,.10,.36,.34,.98,.17,.16,ROOF,1,1,8)
        else:cone(m,0,0,.66,.23,.25,1.0,.16,.18,WALL,0,1,8)
        cone(m,0,0,.98,.158,.19,1.46,.115,.165,WALL,0,1,8,1.,True);cone(m,.01,0,1.50,.075,.07,1.74,.095,.085,TRIM,SKIN if n!=2 else (WOOD if v!=2 else BLACK),1,8)
        if n==3:cone(m,0,0,1.67,.23,.21,1.71,.20,.18,TRIM,BLACK,1,8,1.,True);cone(m,0,0,1.70,.115,.12,1.83,.095,.09,TRIM,BLACK,1,8)
        if n==4:cone(m,0,0,1.66,.13,.125,1.80,.10,.10,TRIM,LIME,1,8,1.,True)
        if n==5:cone(m,0,0,1.68,.27,.27,1.86,.02,.02,TRIM,STRAW,1,8)
        for k,z in ((4,-.235),(5,.235)):
            m.limb=k if not(v==1 and k==4) else 1
            if v==1 and k==4:cone(m,.02,z,1.36,.06,.055,1.68,.045,.045,WALL,0,1,6)
            else:cone(m,.02,z,1.02,.045,.045,1.40,.062,.06,WALL,0,1,6);cone(m,.03,z,.80,.04,.035,1.02,.042,.04,TRIM,SKIN,1,6)
        m.limb=1
        if v==1:sack(m,-.02,-.17,1.50,.36,.20,.30)
        if v==2:cone(m,.05,.33,.66,.15,.12,.90,.17,.13,TRIM,STRAW,1,8,1.,True)
        m.limb=0;return m
    for k,z in ((2,-.10),(3,.10)):
        m.limb=k;cone(m,0,z,.10,.075,.07,L,.105,.10,ROOF,1,1,6);cone(m,.05,z,0,.15,.065,.12,.08,.06,TRIM,BLACK,1,6,1.,True)
    m.limb=1
    if skirt:cone(m,0,0,.10,.36,.34,.98,.17,.16,ROOF,1,1,8);cone(m,.05,0,.42,.30,.24,.96,.17,.16,TRIM,CANVAS,2,8)
    else:cone(m,0,0,.66,.23,.25,1.0,.16,.18,WALL,0,1,8)
    cone(m,0,0,.98,.155,.18,1.18,.165,.21,WALL,0,1,8);cone(m,0,0,1.18,.165,.21,1.42,.13,.20,WALL,0,1,8);cone(m,0,0,1.42,.13,.20,1.50,.05,.06,WALL,0,1,8,1.,True)
    cone(m,0,0,.96,.17,.19,1.02,.17,.19,TRIM,WOOD,2,8)
    cone(m,0,0,1.46,.05,.05,1.54,.055,.055,TRIM,SKIN,2,6)
    for (a,p),(b,q) in zip(((1.52,.055),(1.58,.095),(1.68,.105)),((1.58,.095),(1.68,.105),(1.76,.05))):cone(m,.01,0,a,p,p*.9,b,q,q*.9,TRIM,SKIN,1,8,1.,b>1.75)
    if n==2:cone(m,-.025,0,1.60,.105,.105,1.73,.105,.10,TRIM,WOOD if v!=2 else BLACK,1,8);cone(m,-.02,0,1.73,.105,.10,1.79,.04,.04,TRIM,WOOD if v!=2 else BLACK,1,8,1.,True)
    if n==3:cone(m,0,0,1.68,.23,.21,1.705,.20,.18,TRIM,BLACK,1,8,1.,True);cone(m,0,0,1.70,.115,.11,1.83,.095,.09,TRIM,BLACK,1,8,1.,True)
    if n==4:cone(m,0,0,1.66,.13,.125,1.74,.145,.14,TRIM,LIME,1,8);cone(m,0,0,1.74,.145,.14,1.82,.06,.06,TRIM,LIME,1,8,1.,True)
    if n==5:cone(m,0,0,1.68,.27,.27,1.86,.02,.02,TRIM,STRAW,1,10)
    for k,z in ((4,-.235),(5,.235)):
        m.limb=k if not(v==1 and k==4) else 1
        if v==1 and k==4:cone(m,.02,z,1.36,.06,.055,1.68,.045,.045,WALL,0,1,6);continue
        cone(m,.02,z,1.02,.045,.045,1.40,.062,.06,WALL,0,1,6);cone(m,.03,z,.80,.04,.035,1.02,.042,.04,TRIM,SKIN,1,6)
    m.limb=1
    if v==1:sack(m,-.02,-.17,1.50,.36,.20,.30)
    if v==2:cone(m,.05,.33,.66,.15,.12,.84,.19,.15,TRIM,STRAW,1,8);cone(m,.05,.33,.84,.18,.14,.92,.06,.05,TRIM,GREEN,2,8,1.,True)
    m.limb=0;return m
def rampart(n,f,v):
    """城墙一段，w 是长。0 日本石垣加白壁瓦顶长屋 1 中式砖城带垛口 2 西式石墙"""
    m=Module();b=.60 if v==0 else 1.;s=1.5 if v==0 else .5
    for z in (-1,1):
        m.quad(P((-1,-s if v==0 else 0),(0,0,-6),(z,z*(s+1.6))),P((1,s if v==0 else 0),(0,0,-6),(z,z*(s+1.6))),P(1,(b,0,0),(z,z*.5)),P(-1,(b,0,0),(z,z*.5)),(0,.3,z),WALL,1 if v==0 else 0,0,None,(.62,.62,1,1))
    for x in (-1,1):m.quad(P((x,x*s),(0,0,-6),(-1,-s-1.6)),P((x,x*s),(0,0,-6),(1,s+1.6)),P(x,(b,0,0),(1,.5)),P(x,(b,0,0),(-1,-.5)),(x,.3,0),WALL,1 if v==0 else 0,0)
    if v==0:
        for z in (-1,1):
            m.quad(P(-1,(b,0,0),z),P(1,(b,0,0),z),P(1,1,z),P(-1,1,z),(0,0,z),FACADE,0,0,[(0,1),(2,1),(2,0),(0,0)])
            m.quad(P((-1,-.4),(1,0,-.2),(z,z*.8)),P((1,.4),(1,0,-.2),(z,z*.8)),P((1,.4),(1,0,1.7),0),P((-1,-.4),(1,0,1.7),0),(0,.8,z*.6),ROOF,0,0)
            m.quad(P((-1,-.4),(1,0,-.42),(z,z*.8)),P((1,.4),(1,0,-.42),(z,z*.8)),P((1,.4),(1,0,-.2),(z,z*.8)),P((-1,-.4),(1,0,-.2),(z,z*.8)),(0,0,z),TRIM,LIME,1)
        for x in (-1,1):m.quad(P(x,(b,0,0),-1),P(x,(b,0,0),1),P(x,1,1),P(x,1,-1),(x,0,0),FACADE,5,0,[(0,1),(.4,1),(.4,0),(0,0)]);m.tri([P((x,x*.3),1,(-1,-.6)),P((x,x*.3),1,(1,.6)),P((x,x*.3),(1,0,1.65),0)],(x,0,0),TRIM,LIME,0)
        m.box((-1,-.4),(1,.4),(1,0,1.65),(1,0,1.95),(0,-.16),(0,.16),TRIM,GREY,1,'fblrt')
    else:
        m.quad(P(-1,1,(-1,-.5)),P(1,1,(-1,-.5)),P(1,1,(1,.5)),P(-1,1,(1,.5)),(0,1,0),TRIM,COPE,0)
        for t in np.linspace(-.9,.9,10):
            for z in (-1,1):m.box((t,-.05),(t+.1,.05),1,(1,0,.95),(z,-.2),(z,.2),WALL,0,1)
        m.box(-1,1,1,(1,0,.35),(-1,-.6),(-1,-.2),WALL,0,0,'fbt')
    return m
# ---- 城防 ----
# 旧城防是一块块光面盒子，monuments.fortify 按原位置、原尺寸换成下面这几样。料在 harbour_matter.metal.inc 的 fortMatter：
# WALL 是墙石，TRIM 里 STONE 是凿光的包角、线脚，COPE 是铺地石板，LEAD 是黑洞洞的射孔，木和铁照旧。
lamp=lambda *k:[((hash(k)%997+1)/250,0)]*4                 # 一扇窗一个号，夜里照号亮灯
FOOT,SKIRT=.85,1.35                                    # 墙脚往外撇多少米，埋进地里再撇多少
def gun(m,c,y=.78,back=1.9,out=.55):
    """一门炮从炮眼里探出来，炮口朝 -z。c 是横向的比例位置，高度从墙顶算"""
    rings=[(back,.20),(.55,.17),(-out+.12,.125),(-out+.06,.165),(-out,.165)];pt=lambda t,k:P((c,rings[k][1]*np.cos(t)),(1,0,y+rings[k][1]*np.sin(t)),(-1,rings[k][0]))
    for k in range(4):
        for i in range(7):
            a,b=2*np.pi*i/7,2*np.pi*(i+1)/7;q=lambda t:(np.cos(t),np.sin(t),0);m.quad(pt(a,k),pt(b,k),pt(b,k+1),pt(a,k+1),[q(a),q(b),q(b),q(a)],TRIM,BLACK,1 if k in(0,1) else 2)
    for i in range(7):
        a,b=2*np.pi*i/7,2*np.pi*(i+1)/7;m.tri([pt(a,4),pt(b,4),P(c,(1,0,y),(-1,-out))],(0,0,-1),TRIM,BLACK,2,None,.25);m.tri([pt(a,0),pt(b,0),P(c,(1,0,y),(-1,back+.12))],(0,0,1),TRIM,BLACK,2)
    for s in (-1,1):m.box((c,s*.27-.05),(c,s*.27+.05),(1,0,.14),(1,0,y-.02),(-1,.75),(-1,back+.05),TRIM,WOOD,2,'fblrt')
def teeth(m,cuts,low,high,thick,inner,z=0.,slant=0.,peak=0.,r=0):
    """墙顶一排垛子。cuts：每个垛子 (左边比例,左外,左内,右边比例,右外,右内)，外沿和内沿的米数不同，炮眼就是喇叭口"""
    Y=lambda v:(1,0,v)
    for a,ao,ai,b,bo,bi in cuts:
        f0,f1=P((a,ao),Y(low),(-1,z)),P((b,bo),Y(low),(-1,z));g0,g1=P((a,ao),Y(high-slant),(-1,z)),P((b,bo),Y(high-slant),(-1,z))
        h0,h1=P((a,ai),Y(low),(-1,z+thick)),P((b,bi),Y(low),(-1,z+thick));k0,k1=P((a,ai),Y(high),(-1,z+thick)),P((b,bi),Y(high),(-1,z+thick))
        m.quad(f0,f1,g1,g0,(0,0,-1),WALL,0,r);m.quad(h0,h1,k1,k0,(0,0,1),WALL,0,r,None,.8);m.quad(f0,h0,k0,g0,(-1,0,0),WALL,0,r,None,.8);m.quad(f1,h1,k1,g1,(1,0,0),WALL,0,r,None,.8)
        if peak:
            c=((a+b)/2,(ao+bo)/2);t0,t1=P(c,Y(high+peak),(-1,z)),P(c,Y(high+peak),(-1,z+thick))
            m.tri([g0,g1,t0],(0,0,-1),WALL,0,r);m.tri([k0,k1,t1],(0,0,1),WALL,0,r);m.quad(g0,k0,t1,t0,(-.6,.8,0),TRIM,STONE,r);m.quad(g1,k1,t1,t0,(.6,.8,0),TRIM,STONE,r)
        else:m.quad(g0,g1,k1,k0,(0,1,-.15),TRIM,STONE,r)
def curtain(n,f,v):
    """一面城墙，外面朝 -z，w 是长，墙高到走道。f=1 是大台子的一面，两头和邻面的斜脚对上；f=2 是单独立着的一道墙，两面都砌。
    v：0 炮垛，喇叭口里架炮 1 方垛 2 尖垛 3 朝里那面的矮胸墙。n 是几个炮眼"""
    m=Module();e=1 if f==1 else 0;Y=lambda o:(1,0,o);both=(-1,1) if f==2 else (-1,)
    for s in both:
        z=lambda o:(s,s*o);m.quad(P((-1,-SKIRT*e),(0,0,-6),z(SKIRT)),P((1,SKIRT*e),(0,0,-6),z(SKIRT)),P((1,FOOT*e),0,z(FOOT)),P((-1,-FOOT*e),0,z(FOOT)),(0,.1,s),WALL,1,0,None,(.5,.5,.72,.72))
        # 斜脚收到七成高，上头近乎直；两段，侧影有一道折
        k=.68;o=.16;m.quad(P((-1,-FOOT*e),0,z(FOOT)),P((1,FOOT*e),0,z(FOOT)),P((1,o*e),(k,0,0),z(o)),P((-1,-o*e),(k,0,0),z(o)),(0,.13,s),WALL,0,0,None,(.72,.72,1,1))
        m.quad(P((-1,-o*e),(k,0,0),z(o)),P((1,o*e),(k,0,0),z(o)),P(1,Y(-.2),z(0)),P(-1,Y(-.2),z(0)),(0,.05,s),WALL,0,0,None,(1,1,.72,.72))
        q=.17;w=q*e                                    # 腰线：半圆的一道石箍
        for (a,ya),(b,yb),nn in (((0,-.24),(q,-.13),-.6),((q,-.13),(q,.01),0),((q,.01),(0,.09),.8)):m.quad(P((-1,-a*e),Y(ya),z(a)),P((1,a*e),Y(ya),z(a)),P((1,b*e),Y(yb),z(b)),P((-1,-b*e),Y(yb),z(b)),(0,nn,s),TRIM,STONE,0,None,.62 if nn<0 else 1.)
    if f==2:
        for s in (-1,1):m.quad(P(s,(0,0,-6),(-1,-SKIRT)),P(s,(0,0,-6),(1,SKIRT)),P(s,1,1),P(s,1,-1),(s,0,0),WALL,0,0,None,.8)
        m.quad(P(-1,1,-1),P(1,1,-1),P(1,1,1),P(-1,1,1),(0,1,0),TRIM,COPE,0,None,.85)
    # 包角石：一长一短
    if e:
        c=9
        for s in (-1,1):
            for j in range(c):
                t0,t1=j/c+.006,(j+1)/c-.006;l=1.05 if j%2 else .62;g=lambda t:(FOOT+(.16-FOOT)*t/.68 if t<.68 else .16*(1-(t-.68)/.32))+.04;y=lambda t:(t,0,-.2*t)
                m.quad(P((s,s*g(t0)),y(t0),(-1,-g(t0))),P((s,s*(g(t0)-l)),y(t0),(-1,-g(t0))),P((s,s*(g(t1)-l)),y(t1),(-1,-g(t1))),P((s,s*g(t1)),y(t1),(-1,-g(t1))),(0,.13,-1),TRIM,STONE,1)
                m.quad(P((s,s*(g(t0)-l)),y(t0),(-1,-g(t0))),P((s,s*(g(t0)-l)),y(t0),(-1,-g(t0)+.05)),P((s,s*(g(t1)-l)),y(t1),(-1,-g(t1)+.05)),P((s,s*(g(t1)-l)),y(t1),(-1,-g(t1))),(-s,0,0),TRIM,STONE,2,None,.6)
    at=[-1+(2*k+1)/n for k in range(n)]
    def strip(h,t,z=0.):                              # 垛子底下连着的一条矮墙
        m.quad(P(-1,Y(.05),(-1,z)),P(1,Y(.05),(-1,z)),P(1,Y(h),(-1,z)),P(-1,Y(h),(-1,z)),(0,0,-1),WALL,0,0);m.quad(P(-1,1,(-1,z+t)),P(1,1,(-1,z+t)),P(1,Y(h),(-1,z+t)),P(-1,Y(h),(-1,z+t)),(0,0,1),WALL,0,0,None,(.5,.5,.85,.85))
        m.quad(P(-1,Y(h),(-1,z)),P(1,Y(h),(-1,z)),P(1,Y(h),(-1,z+t)),P(-1,Y(h),(-1,z+t)),(0,1,0),TRIM,STONE,0,None,.7)
    if v==0:
        strip(.44,1.75);L=[(-1,0,0)]+[(c,.66,.36) for c in at];R=[(c,-.66,-.36) for c in at]+[(1,0,0)];teeth(m,[(*a,*b) for a,b in zip(L,R)],.44,1.36,1.75,0,slant=.2)
        for c in at:gun(m,c)
    elif v in (1,2):
        k=n*2;at2=[-1+(2*j+1)/k for j in range(k)];L=[(-1,0,0)]+[(c,.30,.30) for c in at2];R=[(c,-.30,-.30) for c in at2]+[(1,0,0)]
        strip(.72,.62);teeth(m,[(*a,*b) for a,b in zip(L,R)],.72,1.62,.62,0,peak=.42 if v==2 else 0)
        for j in range(k-1):
            c=(at2[j]+at2[j+1])/2;m.box((c,-.055),(c,.055),Y(.80),Y(1.32),(-1,-.02),(-1,.02),TRIM,LEAD,2,'f',1.,lamp(j,n,v))
        if f==2:
            m.quad(P(-1,1,(1,-.3)),P(1,1,(1,-.3)),P(1,Y(.5),(1,-.3)),P(-1,Y(.5),(1,-.3)),(0,0,-1),WALL,0,1,None,.8);m.quad(P(-1,1,1),P(1,1,1),P(1,Y(.5),1),P(-1,Y(.5),1),(0,0,1),WALL,0,1);m.quad(P(-1,Y(.5),(1,-.3)),P(1,Y(.5),(1,-.3)),P(1,Y(.5),1),P(-1,Y(.5),1),(0,1,0),TRIM,STONE,1)
    else:
        teeth(m,[(-1,0,0,1,0,0)],.05,1.02,.8,0,slant=.12)
    return m
def drum(n,f,v):
    """圆塔。0 炮塔，矮垛带炮眼 1 中世纪的高塔，顶上往外挑，一圈托石 2 尖垛"""
    m=Module();N=20;T=[2*np.pi*i/N for i in range(N+1)];Y=lambda t,o=0.:(t,0,o)
    pt=lambda t,o,y:P((np.sin(t),o*np.sin(t)),y,(-np.cos(t),-o*np.cos(t)));nr=lambda t,u=0.:(np.sin(t),u,-np.cos(t))
    def band(o0,y0,o1,y1,u=0.,mat=WALL,aux=0,r=0,ao=1.,inside=False):
        g=-1 if inside else 1
        for a,b in zip(T,T[1:]):
            A,B=(tuple(g*q if j!=1 else q for j,q in enumerate(nr(t,u))) for t in (a,b));m.quad(pt(a,o0,y0),pt(b,o0,y0),pt(b,o1,y1),pt(a,o1,y1),[A,B,B,A],mat,aux,r,[(a/np.pi,-8),(b/np.pi,-8),(b/np.pi,-8),(a/np.pi,-8)],ao)
    J=.5 if v==1 else 0.;top=Y(1,-1.25) if v==1 else Y(1,-.24)
    band(SKIRT,Y(0,-6),FOOT,0,.1,ao=(.5,.5,.72,.72));band(FOOT,0,.16,Y(.45),.12,ao=(.72,.72,1,1));band(.16,Y(.45),0,top,.03,ao=(1,1,.7,.7))
    if v==1:
        band(0,top,J,Y(1,-.55),-.7,TRIM,STONE,0,.55);band(J,Y(1,-.55),J,Y(1,.62))
        for i in range(N):                             # 托石
            t=T[i];ct,st=np.cos(t),np.sin(t);w=.13
            q=lambda o,s,y:P((st,o*st+s*w*ct),y,(-ct,-o*ct+s*w*st))
            for s in (-1,1):m.quad(q(-.05,s,Y(1,-1.5)),q(J+.03,s,Y(1,-.62)),q(J+.03,s,Y(1,-.5)),q(-.05,s,Y(1,-.5)),(s*ct,0,s*st),TRIM,STONE,1,None,.7)
            m.quad(q(-.02,-1,Y(1,-1.5)),q(-.02,1,Y(1,-1.5)),q(J+.03,1,Y(1,-.62)),q(J+.03,-1,Y(1,-.62)),(st,-.5,-ct),TRIM,STONE,1,None,.8)
        band(J,Y(1,.62),J+.09,Y(1,.68),0,TRIM,STONE,1);band(J+.09,Y(1,.68),J+.09,Y(1,.80),0,TRIM,STONE,1);base=.80
    else:
        for (a,ya),(b,yb),u in (((0,-.24),(.17,-.13),-.6),((.17,-.13),(.17,.01),0),((.17,.01),(0,.09),.8)):band(a,Y(1,ya),b,Y(1,yb),u,TRIM,STONE,0,.65 if u<0 else 1.)
        base=.44 if v==0 else .72;band(0,Y(1,.05),0,Y(1,base))
    th=1.5 if v==0 else .55;hi=1.36 if v==0 else base+.9
    band(J-th,1,J-th,Y(1,base),0,ao=.7,inside=True);band(J,Y(1,base),J-th,Y(1,base),3,TRIM,STONE,0,.7)
    step=2 if v==0 else 1;gap=.24
    for i in range(0,N,step):
        g=step*2*np.pi/N;a,b=T[i]+g*gap*.75,T[i]+g*(1-gap*.75);c=(a+b)/2;lo,h0,h1=Y(1,base),Y(1,hi-(.18 if v==0 else 0)),Y(1,hi)
        ts=[a,c,b] if v==0 else [a,b]
        for p,q in zip(ts,ts[1:]):
            m.quad(pt(p,J,lo),pt(q,J,lo),pt(q,J,h0),pt(p,J,h0),[nr(p),nr(q),nr(q),nr(p)],WALL,0,0,[(p/np.pi,-8),(q/np.pi,-8),(q/np.pi,-8),(p/np.pi,-8)]);m.quad(pt(p,J-th,lo),pt(q,J-th,lo),pt(q,J-th,h1),pt(p,J-th,h1),tuple(-x for x in nr(c)),WALL,0,0,None,.8)
            if v!=2:m.quad(pt(p,J,h0),pt(q,J,h0),pt(q,J-th,h1),pt(p,J-th,h1),(0,1,0),TRIM,STONE,0)
        for t,s in ((a,-1),(b,1)):m.quad(pt(t,J,lo),pt(t,J-th,lo),pt(t,J-th,h1),pt(t,J,h0),(s*np.cos(t),0,s*np.sin(t)),WALL,0,0,None,.75)
        if v==2:
            tip=Y(1,hi+.42);m.tri([pt(a,J,h0),pt(b,J,h0),pt(c,J,tip)],nr(c),WALL,0,0);m.tri([pt(a,J-th,h0),pt(b,J-th,h0),pt(c,J-th,tip)],tuple(-x for x in nr(c)),WALL,0,0)
            for t in (a,b):m.quad(pt(t,J,h0),pt(t,J-th,h0),pt(c,J-th,tip),pt(c,J,tip),(0,1,0),TRIM,STONE,0)
    for a,b in zip(T,T[1:]):m.tri([pt(a,J-th,1),pt(b,J-th,1),P(0,1,0)],(0,1,0),TRIM,COPE,0,None,.85)
    # 射孔：窄缝，石头镶边
    for i,h in [(k,.36) for k in range(1,N,5)]+[(k,.66) for k in range(3,N,5)]:
        c=(T[i]+T[i+1])/2;ct,st=np.cos(c),np.sin(c);o=.20+(FOOT-.16)*max(0,1-h/.45)
        q=lambda s,y,e:P((.995*st,(o+e)*st+s*ct),(h,0,y),(-.995*ct,-(o+e)*ct+s*st))
        m.quad(q(-.09,-.55,.03),q(.09,-.55,.03),q(.09,.55,.03),q(-.09,.55,.03),nr(c),TRIM,LEAD,1,lamp(i,v))
        for x0,x1,y0,y1 in ((-.34,-.09,-.72,.72),(.09,.34,-.72,.72),(-.09,.09,.55,.72),(-.09,.09,-.72,-.55)):m.quad(q(x0,y0,.03),q(x1,y0,.03),q(x1,y1,.03),q(x0,y1,.03),nr(c),TRIM,STONE,1)
    return m
def bartizan(n,f,v):
    """墙角挑出去的岗亭，全用米：0 圆顶 1 尖锥顶 2 方亭"""
    m=Module();k=4 if v==2 else 10;sp=.5
    for y0,a,y1,b in ((-2.1,.10,-1.2,.55),(-1.2,.62,-.85,.62),(-.85,.72,-.35,.98),(-.35,1.06,-.12,1.06)):cone(m,0,0,y0,a,a,y1,b,b,TRIM,STONE,0,k,.75,False,sp)
    cone(m,0,0,-.12,.94,.94,2.15,.90,.90,WALL,0,0,k,1.,False,sp);cone(m,0,0,2.15,1.10,1.10,2.36,1.10,1.10,TRIM,STONE,0,k,1.,True,sp)
    if v==0:
        for a,b in ((0,.55),(.55,1.05),(1.05,1.5)):cone(m,0,0,2.36+.95*np.sin(a),1.0*np.cos(a),1.0*np.cos(a),2.36+.95*np.sin(b),1.0*np.cos(b),1.0*np.cos(b),WALL,0,0,k,1.,False,sp)
        y=3.28
    else:cone(m,0,0,2.36,1.08,1.08,4.0,.07,.07,TRIM,STONE,0,k,1.,False,sp);y=3.95
    cone(m,0,0,y,.10,.10,y+.18,.17,.17,TRIM,STONE,1,6);cone(m,0,0,y+.18,.17,.17,y+.42,.03,.03,TRIM,STONE,1,6)
    for i in range(3 if v!=2 else 4):
        t=2*np.pi*((i+.5)/k*(3 if v!=2 else 1)+sp/k)+np.pi if v!=2 else np.pi/2*i;ct,st=np.cos(t),np.sin(t);o=.93 if v!=2 else .68
        q=lambda s,y:P((0,o*ct-s*st),(0,0,y),(0,o*st+s*ct));m.quad(q(-.09,.75),q(.09,.75),q(.09,1.6),q(-.09,1.6),(ct,0,st),TRIM,LEAD,1,lamp(i,v,9))
    return m
def deck(n,f,v):
    """大台子的顶面：石板地。1 当中多一道往下的石阶口、几堆炮弹"""
    m=Module();m.quad(P(-1,1,-1),P(1,1,-1),P(1,1,1),P(-1,1,1),(0,1,0),TRIM,COPE,0,None,.92)
    if v:
        for x,z in ((-.42,-.5),(.44,-.48),(.1,.55)):
            for l,(k,q) in enumerate(((3,3),(2,2),(1,1))):
                for i in range(k):
                    for j in range(q):
                        a,b=(i-(k-1)/2)*.26,(j-(q-1)/2)*.26;y=.12+l*.2
                        for y0,r0,y1,r1 in ((-.12,.05,0,.13),(0,.13,.12,.05)):
                            for t in range(5):
                                p,w=2*np.pi*t/5,2*np.pi*(t+1)/5;pt=lambda u,rr,yy:P((x,a+rr*np.cos(u)),(1,0,y+yy),(z,b+rr*np.sin(u)));m.quad(pt(p,r0,y0),pt(w,r0,y0),pt(w,r1,y1),pt(p,r1,y1),(np.cos((p+w)/2),-.6 if y0<0 else .6,np.sin((p+w)/2)),TRIM,BLACK,2)
    return m
def ensign(n,f,v):
    """城堡上的旗：杆子一根，旗面朝 +x 飘（顶点着色器里摆），花样在 skyline.metal.inc 的 portFlag"""
    m=Module();cone(m,0,0,0,.13,.13,.9,.12,.12,TRIM,WOOD,0,6);cone(m,0,0,.9,.10,.10,9.6,.055,.055,TRIM,WOOD,0,6);cone(m,0,0,9.6,.12,.12,9.8,.05,.05,TRIM,GOLD,1,6);m.limb=7;K=8
    for i in range(K):
        a,b=i/K,(i+1)/K;p=lambda t,y:P((0,.06+4.2*t),(0,0,y),0)
        for s in (-1,1):m.quad(p(a,6.7),p(b,6.7),p(b,9.4),p(a,9.4),(0,0,s),TRIM,CANVAS,0,[(a+.001,1),(b+.001,1),(b+.001,.001),(a+.001,.001)])
    m.limb=0;return m
def gateway(n,f,v):
    """城门：凿光的石拱，木门扇，门前一座吊桥。w、d 是门框，高是门框高，朝 -z"""
    m=Module();R=1.32;S=1.95;T=[np.pi-np.pi*i/10 for i in range(11)];Z=(-1,.75);arc=lambda t,k=1.:((0,R*k*np.cos(t)),(0,0,S+R*k*np.sin(t)))
    for s in (-1,1):
        m.quad(P(s,(0,0,-3),-1),P((0,s*R),(0,0,-3),-1),P((0,s*R),(0,0,S),-1),P(s,(0,0,S),-1),(0,0,-1),TRIM,STONE,0,None,(.7,.7,1,1));m.quad(P(s,(0,0,-3),-1),P(s,(0,0,-3),1),P(s,1,1),P(s,1,-1),(s,0,0),TRIM,STONE,0,None,.85)
        m.quad(P((0,s*R),(0,0,-3),-1),P((0,s*R),(0,0,-3),Z),P((0,s*R),(0,0,S),Z),P((0,s*R),(0,0,S),-1),(-s,0,0),TRIM,STONE,0,None,.45)
        m.quad(P(s,(0,0,S),-1),P((0,s*R),(0,0,S),-1),P((0,s*R),1,-1),P(s,1,-1),(0,0,-1),TRIM,STONE,0)
        m.box((s*.86,-.24),(s*.86,.24),(0,0,-.5),(1,0,-.1),(-1,-.16),(-1,.05),TRIM,STONE,1,'flr')                 # 两边的扁柱
        for j in range(6):m.box((0,s*.66-.62),(0,s*.66+.62),(0,0,.25+j*.42),(0,0,.31+j*.42),(-1,.70),(-1,.76),TRIM,BLACK,2,'f')
    for a,b in zip(T,T[1:]):
        (xa,ya),(xb,yb)=arc(a),arc(b);m.quad(P(xa,ya,-1),P(xb,yb,-1),P(xb,1,-1),P(xa,1,-1),(0,0,-1),TRIM,STONE,0);m.quad(P(xa,ya,-1),P(xb,yb,-1),P(xb,yb,Z),P(xa,ya,Z),(-np.cos((a+b)/2),-np.sin((a+b)/2),0),TRIM,STONE,0,None,.4)
        i=T.index(a);k=1.34 if i%2 else 1.22;(xc,yc),(xd,yd)=arc(a-.02,k),arc(b+.02,k);(xa,ya),(xb,yb)=arc(a-.02,1.),arc(b+.02,1.);q=(-1,-.09);m.quad(P(xa,ya,q),P(xb,yb,q),P(xd,yd,q),P(xc,yc,q),(0,0,-1),TRIM,COPE,1)       # 拱石
        m.tri([P(xa,ya,Z),P(xb,yb,Z),P(0,(0,0,S),Z)],(0,0,-1),TRIM,WOOD,0,None,.5)
    m.quad(P((0,-R),(0,0,-3),Z),P((0,R),(0,0,-3),Z),P((0,R),(0,0,S),Z),P((0,-R),(0,0,S),Z),(0,0,-1),TRIM,WOOD,0,None,.6);m.box((0,-.04),(0,.04),(0,0,-.5),(0,0,3.2),(-1,.68),(-1,.74),TRIM,BLACK,2,'f')
    m.box((-1,-.22),(1,.22),(1,0,-.10),(1,0,.16),(-1,-.30),1,TRIM,STONE,0,'fblrt')
    a,b,c=P((-1,-.1),(1,0,.16),(-1,-.2)),P((1,.1),(1,0,.16),(-1,-.2)),P(0,(1,0,1.35),(-1,-.2));m.tri([a,b,c],(0,0,-1),TRIM,STONE,0)              # 山花和盾徽
    for p,q,nn in ((a,c,(-.4,.9,0)),(b,c,(.4,.9,0))):m.quad(p,q,P(q.x,q.y,1),P(p.x,p.y,1),nn,TRIM,STONE,0)
    y=(1,0,.30);m.quad(P((0,-.36),y,(-1,-.28)),P((0,.36),y,(-1,-.28)),P((0,.36),(1,0,.85),(-1,-.28)),P((0,-.36),(1,0,.85),(-1,-.28)),(0,0,-1),TRIM,GOLD,1);m.quad(P((0,-.27),(1,0,.38),(-1,-.31)),P((0,.27),(1,0,.38),(-1,-.31)),P((0,.27),(1,0,.78),(-1,-.31)),P((0,-.27),(1,0,.78),(-1,-.31)),(0,0,-1),TRIM,RED,2)
    m.box((0,-1.25),(0,1.25),(0,0,.02),(0,0,.20),(-1,-2.7),(-1,.1),TRIM,OAK,1,'flrt')
    for s in (-1,1):m.box((0,s*1.18-.09),(0,s*1.18+.09),(0,0,.20),(0,0,.34),(-1,-2.7),(-1,.1),TRIM,WOOD,2,'flrt')
    return m
def lights(n,f,v):
    """高台子墙上的窗，两排，圆拱石框，贴在 curtain 外头。w 是墙长，n 是每排几扇"""
    m=Module()
    for k in range(n):
        c=-1+(2*k+1)/n
        for h,o in ((.34,.60),(.66,.22)):
            z=(-1,-o);q=lambda x,y,e=0:P((c,x),(h,0,y),(-1,-o-e));T=[np.pi-np.pi*i/6 for i in range(7)];A=[(.42*np.cos(t),.55+.42*np.sin(t)) for t in T];B=[(.70*np.cos(t),.55+.70*np.sin(t)) for t in T]
            m.quad(q(-.42,-.8,.02),q(.42,-.8,.02),q(.42,.55,.02),q(-.42,.55,.02),(0,0,-1),TRIM,LEAD,0,lamp(k,n,int(h*100)))
            for s in (-1,1):m.quad(q(s*.70,-.8,.06),q(s*.42,-.8,.06),q(s*.42,.55,.06),q(s*.70,.55,.06),(0,0,-1),TRIM,STONE,0)
            for a,b,d,e in zip(A,A[1:],B,B[1:]):m.tri([q(*a,.02),q(*b,.02),q(0,.55,.02)],(0,0,-1),TRIM,LEAD,0,lamp(k,n,int(h*100))[:3]);m.quad(q(*a,.06),q(*b,.06),q(*e,.06),q(*d,.06),(0,0,-1),TRIM,STONE,0)
            m.box((c,-.85),(c,.85),(h,0,-.98),(h,0,-.8),(-1,-o-.16),(-1,-o+.3),TRIM,STONE,1,'flrt')
    return m
# ---- 正在长的城：工地和荒滩上的东西（growth.py 摆） ----
def stick(m,A,B,t,ax,aux=WOOD,r=0):
    """两点之间一根方料。点写成 (x比例,x米, 墙高比例,屋顶高比例,y米, z比例,z米)；ax 是它大致的走向"""
    u,v={'x':((0,1,0),(0,0,1)),'y':((1,0,0),(0,0,1)),'z':((1,0,0),(0,1,0))}[ax];h=t/2
    pt=lambda q,i,j:P((q[0],q[1]+h*(i*u[0]+j*v[0])),(q[2],q[3],q[4]+h*(i*u[1]+j*v[1])),(q[5],q[6]+h*(i*u[2]+j*v[2])))
    for (a,b),(c,d),n in (((-1,-1),(1,-1),[-k for k in v]),((1,-1),(1,1),u),((1,1),(-1,1),v),((-1,1),(-1,-1),[-k for k in u])):m.quad(pt(A,a,b),pt(A,c,d),pt(B,c,d),pt(B,a,b),n,TRIM,aux,r)
def frame(n,f,v):
    """盖到一半的房子，占将来那座房子的地、长到将来那么高。0 只立了架 1 上了半截墙板和半边草顶，外头搭着脚手架 2 只有脚手架（围着石头工程）"""
    m=Module();X=np.linspace(-1,1,n+1);q=lambda x,y,z,xm=0,ym=0,zm=0,r=0:(x,xm,y,r,ym,z,zm)
    if v<2:
        for x in X:
            for z in (-1,1):stick(m,q(x,0,z,ym=-1.5),q(x,1,z),.20,'y')
            stick(m,q(x,1,0),q(x,1,0,r=1),.16,'y');stick(m,q(x,1,-1),q(x,1,1),.17,'z')
            for z in (-1,1):stick(m,q(x,1,z,zm=z*.35,ym=-.15),q(x,1,0,r=1),.13,'z',OAK)
        for z in (-1,1):
            stick(m,q(-1,1,z,xm=-.3),q(1,1,z,xm=.3),.19,'x');stick(m,q(-1,.5,z),q(1,.5,z),.13,'x',OAK,1)
            for a,b in zip(X,X[1:]):stick(m,q(a,.05,z),q(b,.48,z),.09,'x',OAK,2)
        stick(m,q(-1,1,0,xm=-.3,r=1),q(1,1,0,xm=.3,r=1),.18,'x')
        for x in (X[:-1]+X[1:])/2:                     # 椽子
            for z in (-1,1):stick(m,q(x,1,z,zm=z*.4,ym=-.1),q(x,1,0,r=1),.09,'z',OAK,1)
    if v==1:
        for a,b in list(zip(X,X[1:]))[::2]:m.box((a,.1),(b,-.1),(0,0,0),(.5,0,0),(-1,-.04),(-1,.05),TRIM,OAK,0,'fbt')
        for z in (-1,1):m.box((z,-.05),(z,.05),(0,0,0),(.5,0,0),-1,.2,TRIM,OAK,0,'lrt')
        a,b=(-1,-.35),(X[n//2+1] if n>1 else 0,0)
        m.quad(P(a,(1,0,-.2),(1,.5)),P(b,(1,0,-.2),(1,.5)),P(b,(1,1,.1),0),P(a,(1,1,.1),0),(0,.8,.6),TRIM,STRAW,0);m.quad(P(a,(1,.35,0),-.65),P(b,(1,.35,0),-.65),P(b,(1,1,.1),0),P(a,(1,1,.1),0),(0,.8,-.6),TRIM,STRAW,0)
    if v:                                              # 脚手架：竹竿、横档、踏板
        o=1.15;top=1.25 if v==2 else 1.05;G=np.linspace(-1,1,n+2)
        for z in ((-1,) if v==1 else (-1,1)):
            for x in G:stick(m,q(x,0,z,zm=z*o,ym=-1.5),q(x,top,z,zm=z*o,ym=.9),.10,'y',CANVAS)
            for y in (.34,.68,1.):
                stick(m,q(-1,y,z,xm=-.5,zm=z*o),q(1,y,z,xm=.5,zm=z*o),.085,'x',CANVAS);m.box((-1,-.2),(1,.2),(y,0,.04),(y,0,.10),(z,z*o if z<0 else .12),(z,-.12 if z<0 else z*o),TRIM,OAK,0,'fblrtd')
            for a,b in zip(G,G[1:]):stick(m,q(a,0,z,zm=z*(o+.08)),q(b,top,z,zm=z*(o+.08)),.07,'x',CANVAS,1)
        if v==2:
            for x in (-1,1):
                for z in np.linspace(-1,1,n+1):stick(m,q(x,0,z,xm=x*o,ym=-1.5),q(x,top,z,xm=x*o,ym=.9),.10,'y',CANVAS)
                for y in (.34,.68,1.):stick(m,q(x,y,-1,xm=x*o,zm=-.5),q(x,y,1,xm=x*o,zm=.5),.085,'z',CANVAS);m.box((x,x*o if x<0 else .12),(x,-.12 if x<0 else x*o),(y,0,.04),(y,0,.10),(-1,-.2),(1,.2),TRIM,OAK,0,'fblrtd')
    return m
def jetty(n,f,v):
    """木栈桥，伸向 -z，台面在 0。长 4n 米、宽 2.6 米，全用米。0 完工 1 还在往外接：最外两跨只有桩和梁"""
    m=Module();m.grain=True;L=4.*n;deck=L-(7. if v else 0)
    for z in np.arange(0,deck-.1,.42):block(m,.05*np.sin(z*5.1),-z-.21,-.10,2.6+.16*np.sin(z*3.3),.37,.10,TRIM,OAK if int(z*7)%3 else WOOD,0 if z%.84<.4 else 1,'fblrt')
    for z in np.arange(1.,L+.1,2.4):
        for x in (-1.15,1.15):cone(m,x,-z,-5.5,.15,.15,.55 if int(z)%2 else .25,.13,.13,TRIM,WOOD,0,6,1.,True)
        block(m,0,-z,-.34,2.7,.2,.2,TRIM,WOOD,0,'fblrd');beam(m,(-1.1,-2.2,-z),(1.1,-.4,-z),.10,WOOD,1)
    for x in (-1.,1.):
        for z in np.arange(0,L-.1,5.):block(m,x,-min(z+2.5,L-1),-.28,.18,5.,.18,TRIM,WOOD,1,'fblrd')
    return m
def piler(n,f,v):
    """打桩架：三根杉木搭成高架，滑轮吊着石锤，一起一落；底下是打了一半的桩，旁边躺着几根"""
    m=Module();m.grain=True;T=(0,6.4,0)
    for a in (.5,2.6,4.7):beam(m,(2.1*np.cos(a),-1.2,2.1*np.sin(a)),T,.17,WOOD,0)
    for a,b in ((.5,2.6),(2.6,4.7),(4.7,6.78)):beam(m,(1.55*np.cos(a),1.2,1.55*np.sin(a)),(1.55*np.cos(b),1.2,1.55*np.sin(b)),.10,OAK,1)
    wheel(m,0,6.0,0,.24,.14,OAK,n=8);cone(m,0,0,-3.,.17,.17,1.35,.16,.15,TRIM,OAK,0,8,1.,True)
    beam(m,(.2,6.0,0),(2.9,.9,.5),.05,CANVAS,1,cap=False);beam(m,(.2,6.0,.05),(2.7,.9,1.3),.05,CANVAS,2,cap=False)
    m.limb=6;block(m,0,0,1.5,.62,.62,.8,TRIM,GREY,0);beam(m,(0,2.3,0),(0,4.0,0),.06,CANVAS,1,cap=False);m.limb=0
    for k in range(3):beam(m,(-3.4,.16+.05*k,-1.2+.42*k),(-.6,.16,-1.5+.45*k),.28,WOOD,1)
    return m
def skiff(n,f,v):
    """拖上滩的小船，侧着一点；1 旁边支着晾网的架子"""
    m=Module();m.grain=True;S=[(-2.6,.10,.62),(-1.7,.48,.30),(-.5,.66,.18),(.8,.62,.20),(1.9,.40,.36),(2.6,.06,.72)];tilt=.16
    R=lambda x,y,z:P((0,x),(0,0,y*np.cos(tilt)+z*np.sin(tilt)+.12),(0,z*np.cos(tilt)-y*np.sin(tilt)))
    for (a,w0,k0),(b,w1,k1) in zip(S,S[1:]):
        for s in (-1,1):
            m.quad(R(a,k0-.18,0),R(b,k1-.18,0),R(b,k1+.42,s*w1),R(a,k0+.42,s*w0),(0,-.4,s),TRIM,WOOD,0);m.quad(R(a,k0-.14,0),R(b,k1-.14,0),R(b,k1+.40,s*w1*.92),R(a,k0+.40,s*w0*.92),(0,.5,-s),TRIM,OAK,0,None,.55);m.quad(R(a,k0+.42,s*w0),R(b,k1+.42,s*w1),R(b,k1+.42,s*(w1-.07)),R(a,k0+.42,s*(w0-.07)),(0,1,0),TRIM,OAK,1)
    for x in (-1.1,.5):m.quad(R(x,.55,-.55),R(x+.24,.55,-.55),R(x+.24,.55,.55),R(x,.55,.55),(0,1,0),TRIM,OAK,1)
    if v:
        for x in (-2.4,0,2.4):
            for s in (-1,1):beam(m,(x,-.6,2.6+s*.7),(x,1.95,2.6),.08,WOOD,0)
        beam(m,(-2.7,1.9,2.6),(2.7,1.9,2.6),.08,WOOD,0)
        for i in range(8):
            a,b=-2.4+.6*i,-1.8+.6*i;d=lambda x:.75+.22*np.sin(2.6*x+1);m.quad(P((0,a),(0,0,d(a)),(0,2.30)),P((0,b),(0,0,d(b)),(0,2.30)),P((0,b),(0,0,1.9),(0,2.58)),P((0,a),(0,0,1.9),(0,2.58)),(0,.2,-1),TRIM,CANVAS,0,None,.7)
    return m
FORMS={'eave':(eave_house,8),'hip':(hip_house,4),'gable':(gable_house,6),'otto':(otto_house,4),'flat':(flat_house,8),'east':(east_house,6),
 'machiya':(machiya,4),'minnan':(minnan,4),'korea':(korea_house,4),'malay':(malay_house,4),'veranda':(veranda_house,4),'hut':(hut,4),'wall':(yardwall,4),
 'tower':(tower,7),'church':(church,2),'palace':(palace,3),'yagura':(yagura,4),'temple':(temple,1),'pagoda':(pagoda,2),'rampart':(rampart,3),'cargo':(cargo,8),'stall':(stall,2),'person':(person,4),'crane':(crane,3),'curtain':(curtain,4),'drum':(drum,3),'bartizan':(bartizan,3),'deck':(deck,2),'ensign':(ensign,1),'gateway':(gateway,1),'lights':(lights,1),'frame':(frame,3),'jetty':(jetty,2),'piler':(piler,1),'skiff':(skiff,2)}
FLOORS={'eave':(1,2,3,4),'hip':(1,2,3),'gable':(1,2,3,4),'otto':(1,2,3),'flat':(1,2,3),'east':(1,2),'machiya':(1,2),'minnan':(1,2),'korea':(1,),'malay':(1,2),'veranda':(1,2),'hut':(1,),'wall':(1,),'tower':(1,),'church':(1,),'palace':(2,3),'yagura':(1,2,3),'temple':(1,2),'pagoda':(1,),'rampart':(1,),'cargo':(1,),'stall':(1,),'person':(1,),'crane':(1,),'curtain':(1,2),'drum':(1,),'bartizan':(1,),'deck':(1,),'ensign':(1,),'gateway':(1,),'lights':(1,),'frame':(1,),'jetty':(1,),'piler':(1,),'skiff':(1,)}
BAYS={'wall':(2,),'tower':(2,),'church':(2,),'yagura':(2,),'pagoda':(2,),'rampart':(2,),'cargo':(2,),'stall':(2,),'person':(2,3,4,5),'palace':(4,5),'temple':(3,4,5),'crane':(2,),'curtain':(1,2,3,4,5,6,8,10),'drum':(2,),'bartizan':(2,),'deck':(2,),'ensign':(2,),'gateway':(2,),'lights':(1,2,3,4),'frame':(1,2,3,4),'jetty':(3,4,5,6),'piler':(2,),'skiff':(2,)}
INDEX={}
for name,(make,count) in FORMS.items():
    for f in FLOORS[name]:
        for n in BAYS.get(name,(2,3,4,5)):
            for v in range(count):INDEX[name,n,f,v]=len(INDEX)
def module(name,width,floors,v):
    """按宽度挑开间数"""
    ns=BAYS.get(name,(2,3,4,5));n=max(ns[0],min(ns[-1],round(width/2.15)));return INDEX[name,n,min(floors,FLOORS[name][-1]),v%FORMS[name][1]]
FARS=('person','stall','cargo','crane')                 # 码头上的这几样另有远看的一份，排在表尾；原来那行第四个数的高 16 位记着它是第几行
def bake():
    global FAR
    table,index,points=[],[],bytearray();size=0;normal=len(INDEX)
    for (name,n,f,v),FAR in [(k,False) for k in INDEX]+[(k,True) for k in INDEX if k[0] in FARS]:
        m=FORMS[name][0](n,f,v).rank;seen={};first=len(index);cum=[]
        for part in m:
            for q in part:
                if q not in seen:seen[q]=size;size+=1;points+=q
                index.append(seen[q])
            cum.append(len(index)-first)
        assert cum[2]<65536;table.append((first,*cum))
        if FAR:q=INDEX[name,n,f,v];table[q]=(*table[q][:3],table[q][3]|len(table)-1<<16)
    FAR=False
    print('房型',normal,'另远看',len(table)-normal,'点',size,'角',len(index),'平均',[round(sum(t[k]&65535 for t in table)/len(table)) for k in (1,2,3)],'%.1f MB'%((len(points)+4*len(index))/1e6))
    store('kit.pack',struct.pack('<2I',len(table),len(index))+np.array(table,'<u4').tobytes()+np.array(index,'<u4').tobytes()+points)
if __name__=='__main__':bake()
