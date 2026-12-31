"""把一座城排成街：沿岸一条临水街，往里一条条横街，被巷子切成街区；街区两面都是连排的房子，中间是院子。
有运河的城，运河两岸先排。房子跟着岸线和坡走，城边渐渐稀下来。
坐标：x 沿岸，v 是离岸往里的深度，z=shore(x)+v。房子的正面在自己的 -z 方向。"""
from math import sin,cos,pi,atan2,hypot
from random import Random
import numpy as np
import buildkit,elevations as art

GOODS=0x340000                          # 码头上的货和人，也走构件，但不算房子
HOUSE=0x140000                          # districts.bin 里的记号：这一条是构件房，不是盒子
# 每种风格：开间宽、进深、坡度、各层数的比重（临水、城里）、房型和花样、挤不挤、每层高
R=lambda **k:k
recipes={
 1:R(w=(4.6,7),d=(7,9.4),pitch=1.02,front=(0,.1,.6,.3),back=(0,.35,.6,.05),forms=[('eave',(0,1,2,3),.8),('gable',(4,),.2)],packed=.95),
 2:R(w=(4.3,6),d=(8.6,11.5),pitch=1.42,front=(0,0,.45,.55),back=(0,.12,.68,.2),forms=[('gable',(0,1,2,3,1,2),1)],packed=.98),
 3:R(w=(5,7.4),d=(8,11),pitch=1.25,front=(0,.12,.58,.3),back=(0,.45,.5,.05),forms=[('gable',(5,4,0),.6),('eave',(0,1,2,3),.4)],packed=.93),
 4:R(w=(5.2,8),d=(7,9.6),pitch=1.12,front=(0,.08,.6,.32),back=(0,.4,.52,.08),forms=[('eave',(0,1,2,3),1)],packed=.95),
 5:R(w=(5.2,8.6),d=(7,10),pitch=.50,front=(0,.2,.6,.2),back=(.1,.55,.33,.02),forms=[('eave',(4,5,6,7),.92),('hip',(0,1),.08)],packed=.94),
 6:R(w=(5.4,9),d=(7.4,10.4),pitch=.46,front=(0,.05,.55,.4),back=(0,.35,.5,.15),forms=[('eave',(4,5,6,7),.75),('hip',(0,1),.25)],packed=.95),
 7:R(w=(6,9),d=(6.4,8.6),pitch=.48,front=(0,.4,.6),back=(.05,.65,.3),forms=[('otto',(0,1,2,3),1)],packed=.8),
 8:R(w=(6,10),d=(7,10),pitch=.2,front=(.15,.6,.25),back=(.4,.5,.1),forms=[('flat',(0,1,4,5,1,3),1)],packed=.96),
 9:R(w=(6,10.5),d=(7,10),pitch=.2,front=(.15,.55,.3),back=(.45,.45,.1),forms=[('flat',(0,1,2,5,4),1)],packed=.9),
 10:R(w=(6,10),d=(7,10),pitch=.2,front=(.15,.6,.25),back=(.45,.5,.05),forms=[('flat',(2,1,6,5,0),1)],packed=.92),
 11:R(w=(6.4,9.6),d=(6.4,8.8),pitch=.82,front=(.4,.6),back=(.7,.3),forms=[('veranda',(0,1,2,3),.8),('hip',(0,1),.2)],packed=.62),
 12:R(w=(5.6,9),d=(7,9.6),pitch=.6,front=(.1,.9),back=(.5,.5),forms=[('eave',(4,5,6,7),.6),('veranda',(1,3),.4)],packed=.85),
 13:R(w=(6,9.4),d=(6,8.4),pitch=1.02,front=(1,),back=(1,),forms=[('malay',(0,1,2,3),1)],packed=.5),
 14:R(w=(5.4,8.2),d=(8,10.4),pitch=1.02,front=(.1,.75,.15),back=(.4,.6),forms=[('gable',(1,2,4),.5),('eave',(0,1,2,3),.5)],packed=.9),
 15:R(w=(6.2,9.6),d=(6.6,8.8),pitch=.62,front=(.2,.8),back=(.62,.38),forms=[('east',(0,1,2,3,0,1),1)],packed=.94),
 16:R(w=(5,8.4),d=(7.4,10),pitch=.56,front=(.1,.9),back=(.4,.6),forms=[('machiya',(0,2,0,1),.84),('machiya',(3,),.16)],packed=.96),
 17:R(w=(7,10.4),d=(5.6,7.2),pitch=.68,front=(1,),back=(1,),forms=[('korea',(0,1,2),1)],packed=.6),
 18:R(w=(5.4,8.8),d=(7,9.4),pitch=.52,front=(.05,.75,.2),back=(.35,.6,.05),forms=[('eave',(4,5,6,7),.62),('east',(2,3),.38)],packed=.92),
 19:R(w=(6,9.8),d=(7.4,10),pitch=.46,front=(.15,.75,.1),back=(.55,.45),forms=[('eave',(4,5,6,7),.7),('veranda',(0,1),.3)],packed=.88),
 25:R(w=(6.2,9.4),d=(6.6,9),pitch=.56,front=(.9,.1),back=(.97,.03),forms=[('minnan',(0,3,2,1,3,0),1)],packed=.93),
 20:R(w=(5,8),d=(4.8,6.6),pitch=1.,front=(1,),back=(1,),forms=[('hut',(0,1,2,3),1)],packed=.42)}
storey={1:2.75,2:2.75,3:2.75,4:2.85,5:2.8,6:3.,7:2.65,8:2.85,9:2.9,10:2.9,11:2.7,12:2.9,13:2.6,14:2.95,15:2.7,16:2.45,17:2.6,18:2.8,19:2.95,20:2.3,25:3.0}
# 每种格局：横街间距里院子多深、街多宽、巷子隔多远、城边散得多快
patterns={
 'merchant':R(yard=(2.5,4.5),lane=5.0,cross=(30,46),fill=1.,wob=1.2),'slope':R(yard=(2,4),lane=4.2,cross=(26,40),fill=.93,wob=3.),
 'court':R(yard=(1,2.4),lane=3.6,cross=(24,38),fill=.95,wob=2.6),'station':R(yard=(6,11),lane=6.,cross=(30,50),fill=.5,wob=3.4),
 'river':R(yard=(5,9),lane=5.4,cross=(24,40),fill=.72,wob=3.2),'plaza':R(yard=(3,5.5),lane=5.6,cross=(30,38),fill=.92,wob=.5),
 'east':R(yard=(3,6),lane=4.6,cross=(30,42),fill=.94,wob=1.6),'harbour':R(yard=(3,6),lane=5.2,cross=(28,44),fill=.84,wob=2.)}
CELL=.5;OZ=30
class Town:
    def __init__(s,site,facts,group,half,depth,shore,contour,dry,cuts,taken,quay_from=7.9,reach=(300,290),limit=247):
        """dry(x,z,w,d,a)：这块地够不够干；cuts(v)：这一深度上各条水道的 (中线, 半宽)；taken：已占的 (x,z,w,d,角)"""
        s.site,s.half,s.depth=site,half,depth
        s.shore,s.contour,s.dry,s.cuts=shore,contour,dry,cuts
        s.ox,s.limit=reach[0],limit;s.p=patterns[group];s.low=group in ('station','river');s.r=Random(90100+site*733)
        s.busy=np.zeros((int((reach[1]+OZ)/CELL),int(2*reach[0]/CELL)),bool)
        s.homes=[];s.paths=[];s.banks=[];s.first=quay_from;s.quay=None;s.bare=False
        s.main,s.second,s.mix=int(facts['main']),int(facts['secondary']) or int(facts['main']),int(facts['mix'])
        s.tall,s.steep=int(facts['height'])/100,int(facts['roof'])/100
        for x,z,w,d,a in taken:s.mark(x,z,w+1.2,d+1.2,a)
        s.phase=s.r.uniform(-3,3)
    def cells(s,x,z,w,d,a):
        c,q=cos(a),sin(a);r=.5*hypot(w,d)+CELL
        i0,i1=max(0,int((z+OZ-r)/CELL)),min(s.busy.shape[0],int((z+OZ+r)/CELL)+1)
        j0,j1=max(0,int((x+s.ox-r)/CELL)),min(s.busy.shape[1],int((x+s.ox+r)/CELL)+1)
        Z,X=np.ogrid[i0:i1,j0:j1];X=(X+.5)*CELL-s.ox-x;Z=(Z+.5)*CELL-OZ-z
        return np.s_[i0:i1,j0:j1],(abs(X*c+Z*q)<w/2)&(abs(Z*c-X*q)<d/2)
    def mark(s,*box):
        at,m=s.cells(*box);s.busy[at]|=m
    def erase(s,*box):
        at,m=s.cells(box[0],box[1],box[2]+1.4,box[3]+1.4,box[4]);s.busy[at]&=~m
    def free(s,x,z,w,d,a):
        at,m=s.cells(x,z,w-.7,d-.7,a);return not (s.busy[at]&m).any()
    def density(s,x,v):
        t=(abs(x)/s.half)**2.6*.62+(max(0,v)/s.depth)**2*.7
        n=.5+.27*sin(.061*x+.043*v+s.phase)+.23*sin(.037*x-.071*v+1.7*s.phase)
        return s.p['fill']*min(1.,1.5-1.35*t-.34*n)
    def wet(s,x,v,room):return any(abs(x-m)<r+room for m,r in s.cuts(v))
    # ---- 一座房 ----
    def pick(s,front):
        style=s.second if s.r.random()*100<s.mix else s.main
        return style,recipes[style]
    def house(s,ax,az,bx,bz,style,rec,depth,front,flip=1):
        """临街两角在 (ax,az)-(bx,bz)，身子在左手边。返回放成没有"""
        w=hypot(bx-ax,bz-az);a=atan2(bz-az,bx-ax)
        x=(ax+bx)/2-sin(a)*depth/2;z=(az+bz)/2+cos(a)*depth/2
        if z>s.limit or abs(x)>s.half+4 or not s.free(x,z,w,depth,a) or not s.dry(x,z,w,depth,a):return False
        v=z-s.shore(x)
        if v<depth*.3+3.4 or any(s.wet(x+dx*w*.5*cos(a)-dz*depth*.5*sin(a),v+dx*w*.5*sin(a)+dz*depth*.5*cos(a),1.7) for dx in (-1,0,1) for dz in (-1,1)):return False
        s.place(x,z,w+.05,depth,a,style,rec,front);return True
    def place(s,x,z,w,d,a,style,rec,front,form=None,floors=None,wall=None,roof=None,H=None,rise=None,lift=.14,foot=None):
        r=s.r
        if form is None:
            t=r.random();k=0
            for name,kinds,share in rec['forms']:
                k+=share
                if t<=k:break
            form=(name,r.choice(kinds))
        if floors is None:
            t=r.random();k=0
            for floors,share in enumerate(rec['front' if front else 'back'],1):
                k+=share
                if t<=k:break
        name,v=form;top=buildkit.FLOORS[name][-1];floors=min(floors,top)
        if s.low and H is None:floors=min(floors,2 if front else 1)
        if name=='gable' and w>8.2 and H is None:name,v='eave',v%4
        if name in('hip','korea','hut','malay','veranda') and w<d*.98 and v<2 and name!='malay' and H is None:v=v|2 if name in('hip','hut') else v
        h=storey.get(style,3)
        if H is None:
            H=h*(1.08+(floors-1)*(.98 if name!='machiya' else .9))*(.72+.28*s.tall)*r.uniform(.95,1.07)
            if name=='malay':H+=1.5
            if name=='machiya' and v==3:H=4.6*r.uniform(.94,1.1)
        if rise is None:
            half=w/2 if name=='gable' or (name=='machiya' and v==3) or (name in('hip','hut') and v>=2) else d/2
            rise=half*rec['pitch']*(.55+.45*s.steep)*r.uniform(.93,1.08)
        walls,roofs=art.walls[style].split(),art.roofs[style].split()
        tint=lambda c,k:sum(min(255,max(0,round(q*k)))<<j for q,j in zip(bytes.fromhex(c),(16,8,0)))
        i=min(len(walls)-1,int(r.random()**1.35*len(walls)))
        wc=wall if wall is not None else tint(walls[i],r.uniform(.93,1.07));rc=roof if roof is not None else tint(r.choice(roofs),r.uniform(.88,1.12))
        rs,ws=art.roofskin[style],art.wallskin[style]
        if style==17 and rc>>16>0x78:rs=art.THATCH
        if style==16 and rc>>16>0x68 and (rc>>16)-(rc&255)>0x18:rs=art.PLANK
        if style==18 and i in (2,5):ws=art.BRICK
        if style==14 and i in (1,3):ws=art.BRICK
        if name=='flat':rc=tint(roofs[i%len(roofs)],r.uniform(.92,1.04))
        ux,uz=x+sin(a)*d*.5,z-cos(a)*d*.5
        if foot is None:foot=max(s.contour(ux,uz),s.contour(x,z)-.5)+lift
        m=buildkit.module(name,w,floors,v)
        s.homes.append((x,z,w,d,foot,H,rise,a,wc,rc,m<<22|rs<<18|ws<<14|r.getrandbits(14),HOUSE|style<<8|floors<<4))
        s.mark(x,z,w,d,a)
    # ---- 一排 ----
    def row(s,line,x0,x1,stops,face,front,share=1.):
        """沿 line(x)（v 深度）从 x0 走到 x1 排一排。face=1 朝海，-1 朝里"""
        r=s.r;x=x0;put=0;P=lambda x:(x,s.shore(x)+line(x))
        while x<x1-3.6:
            style,rec=s.pick(front);w=r.uniform(*rec['w']);d=r.uniform(*rec['d'])
            hit=None
            for m,hw in stops:
                q=m(line(x))
                if x+w>q-hw and x<q+hw:hit=(q-hw,q+hw);break
            if hit:
                if hit[0]-x>rec['w'][0]*.8:w=hit[0]-x
                else:x=hit[1]+.05;continue
            v=line(x+w/2)
            if r.random()>share or s.density(x+w/2,v)<r.uniform(.02,.62):x+=w*r.uniform(.6,1.3);continue
            a,b=P(x),P(x+w)
            ok=s.house(*a,*b,style,rec,d,front) if face>0 else s.house(*b,*a,style,rec,d,front)
            if not ok:
                x+=1.1;continue
            put+=1;x+=w
            if r.random()>rec['packed']:                      # 隔一条缝：窄巷，或一段院墙
                g=r.uniform(1.2,2.) if rec['packed']>.75 else r.uniform(2.2,6.5)
                if g>2.2 and r.random()<.75:s.fence(P(x+.1),P(x+g-.1),style)
                x+=g
        return put
    def fence(s,a,b,style,h=None):
        w=hypot(b[0]-a[0],b[1]-a[1]);x,z=(a[0]+b[0])/2,(a[1]+b[1])/2;t=atan2(b[1]-a[1],b[0]-a[0])
        if w<.8 or not s.free(x,z,w,.7,t) or not s.dry(x,z,w,.4,t) or s.wet(x,z-s.shore(x),1.5):return
        v={15:1,16:1,17:1,18:1,25:1,13:2,11:2,20:2}.get(style,3 if style in(8,9,10) else 0)
        s.place(x,z,w,.34,t,style,recipes[style],False,('wall',v),1,H=h or s.r.uniform(1.5,2.1),rise=0,lift=0)
    # ---- 整座城 ----
    def build(s):
        r=s.r;p=s.p;L=s.half-4
        lanes=[];x=-L+r.uniform(8,20);cut=s.cuts(20)
        while x<L-8:                                          # 巷子：略斜、略弯
            k,q=r.uniform(-.10,.10),r.uniform(-3,3);amp=r.uniform(.6,1.8)
            lanes.append(((lambda x0,k,q,amp:lambda v:x0+k*v+amp*sin(.05*v+q)-amp*sin(q))(x,k,q,amp),r.uniform(1.5,2.3)));x+=r.uniform(*p['cross'])
        s.lanes=lanes
        # 水道两岸：房子面朝水
        for j in range(len(cut)):
            for hand in (-1,1):
                mid=lambda v:s.cuts(v)[j][0]+hand*(s.cuts(v)[j][1]+3.3)
                v=9.4;end=s.depth*.72
                while v<end:
                    style,rec=s.pick(True);w=r.uniform(*rec['w']);d=r.uniform(*rec['d'])*.92
                    A=lambda v:(mid(v),s.shore(mid(v))+v)
                    a,b=A(v),A(v+w)
                    if hand>0:a,b=b,a
                    if s.density(a[0],v)<r.uniform(.02,.5):v+=w;continue
                    v+=w+(.0 if r.random()<rec['packed'] else 1.5) if s.house(*a,*b,style,rec,d,v<40) else 1.3
                s.banks.append((j,hand,end))
        # 横街
        v0=s.first;k=0
        deep=lambda st:sum(recipes[st]['d'])/2
        while v0<s.depth-5:
            d=deep(s.main);yard=r.uniform(*p['yard']);wob=p['wob'];q=r.uniform(-3,3)
            grow=min(1,v0/30)
            line=lambda x,v0=v0,q=q,g=grow:v0+g*wob*sin(.034*x+q)
            v1=v0+2*d+yard
            back=lambda x,v1=v1,q=q:v1+wob*sin(.034*x+q)
            s.row(line,-L,L,lanes,1,k==0)
            if v1<s.depth+4:s.row(back,-L,L,lanes,-1,False,.94)
            s.paths.append([(x,line(x)-p['lane']/2 if k else 6.25,p['lane'] if k else 5.2) for x in np.arange(-L,L+3,3.4)])
            if not k and not s.bare:s.quay=s.paths[-1]
            v0=v1+p['lane'];k+=1
        for m,hw in lanes:s.paths.append([(m(v),v,2*hw+.2) for v in np.arange(3.6,s.depth,3.2)])
        s.yards();s.shade()
        return s.homes
    def shade(s):
        """四面墙各被对面的房子挡掉多少天光：墙脚两位、檐下两位，塞进两个颜色的高八位"""
        top=np.full(s.busy.shape,-9.,'f')
        for h in s.homes:
            at,m=s.cells(*h[:4],h[7]);top[at]=np.where(m,np.maximum(top[at],h[4]+h[5]+.5*h[6]),top[at])
        for k,h in enumerate(s.homes):
            x,z,w,d,foot,H,_,a=h[:8];c,q=cos(a),sin(a);low=high=0
            for side,(nx,nz) in enumerate(((0,-1),(1,0),(0,1),(-1,0))):
                l=t=0.
                for e in (-.3,.3):
                    for r in (1.2,2.6,5.,9.):
                        u=nx*(w/2+r)+(e*w if nx==0 else 0);v=nz*(d/2+r)+(e*d if nz==0 else 0)
                        i=int((z+q*u+c*v+OZ)/CELL);j=int((x+c*u-q*v+s.ox)/CELL)
                        y=top[i,j] if 0<=i<top.shape[0] and 0<=j<top.shape[1] else -9
                        l=max(l,(y-foot-1)/r);t=max(t,(y-foot-H)/r)
                f=lambda v:min(3,max(0,round(3*v/(v+.9)))) if v>0 else 0
                low|=f(l)<<2*side;high|=f(t)<<2*side
            s.homes[k]=(*h[:8],h[8]|low<<24,h[9]|high<<24,*h[10:])
    def yards(s):
        """院里隔几道墙，日本、荷兰的后院放小仓"""
        r=s.r;made=0
        for h in list(s.homes):
            if made>70:break
            if (h[-1]>>8&255)>20:continue
            x,z,w,d,*_,a,_,_,_,tag=h;style=tag>>8&255
            if r.random()>.4:continue
            u=w/2-.2;A=lambda dx,dz:(x+cos(a)*dx-sin(a)*dz,z+sin(a)*dx+cos(a)*dz)
            n=len(s.homes);s.fence(A(u,d/2+.5),A(u,d/2+r.uniform(2.6,5)),style);made+=len(s.homes)-n
    def ground(s):
        """街面：只铺到有房子的地方，每段三片，两边往下埋；临水那条整条铺满。运河两岸是直立石驳岸加岸上路。
        返回四角和一个记号：0 平铺，其余是立面朝向（一圈分 1000 份再加 1）"""
        quads=[];b=np.pad(s.busy,24)
        near=lambda x,z:b[int((z+OZ-5)/CELL)+24:int((z+OZ+5)/CELL)+25,int((x+s.ox-5)/CELL)+24:int((x+s.ox+5)/CELL)+25].any()
        for k,path in enumerate(s.paths):
            quay=path is s.quay;pts=[]
            for x,v,w in path:
                z=s.shore(x)+v
                ok=abs(x)<s.half and z<s.limit-1 and (s.dry(x,z,1.,1.,0) or quay) and (quay and s.density(x,v)>.1 or near(x,z)) and not s.wet(x,v,.4 if quay else 2.4)
                pts.append((x,z,w) if ok else None)
            i=0
            while i<len(pts):                              # 太短的一截不铺
                j=i
                while j<len(pts) and pts[j]:j+=1
                if 0<j-i<4:pts[i:j]=[None]*(j-i)
                i=max(j,i+1)
            for i in range(len(pts)-1):
                if not(pts[i] and pts[i+1]):continue
                sec=[]
                for j in (i,i+1):
                    x,z,w=pts[j];p,q=pts[max(0,j-1)] or pts[j],pts[min(len(pts)-1,j+1)] or pts[j]
                    n=hypot(q[0]-p[0],q[1]-p[1]) or 1;nx,nz=-(q[1]-p[1])/n,(q[0]-p[0])/n
                    sec.append([(x+nx*o,s.contour(x+nx*o,z+nz*o)+up,z+nz*o) for o,up in ((-w/2-.8,-.5),(-w/2,.16),(w/2,.16),(w/2+.8,-.5))])
                for k in range(3):quads.append((0,sec[0][k],sec[0][k+1],sec[1][k+1],sec[1][k]))
        for j,hand,end in s.banks:
            line=[]
            for v in np.arange(2.,end,2.4):
                m,r=s.cuts(v)[j];a,c=m+hand*(r+.25),m+hand*(r+3.5);z=s.shore(a)+v
                y=s.contour(c,s.shore(c)+v)+.24;line.append((a,c,y,z,s.shore(c)+v) if near(c,z) or v<9 else None)
            for p,q in zip(line,line[1:]):
                if not(p and q):continue
                (a,c,y,z,w),(A,C,Y,Z,U)=p,q;t=atan2(-hand*(Z-z),hand*(A-a));face=1+round((t%(2*pi))/(2*pi)*1000)
                quads.append((0,(a,y,z),(c,y,w),(C,Y,U),(A,Y,Z)))
                quads.append((face,(a,-2.4,z),(A,-2.4,Z),(A,Y,Z),(a,y,z)))
                # 压岸石：高出路面一点的一道边
                e=.34*hand;quads+=[(0,(a-.1*hand,y+.2,z),(a+e,y+.2,z),(A+e,Y+.2,Z),(A-.1*hand,Y+.2,Z)),(face,(a-.1*hand,y-.12,z),(A-.1*hand,Y-.12,Z),(A-.1*hand,Y+.2,Z),(a-.1*hand,y+.2,z))]
        return quads
    # ---- 码头上的货、摊、人 ----
    def quayside(s,quays,busy):
        """quays：码头一段段 (x,z,宽,深,台面高,朝向,栈桥否)。货靠里、人走外沿；赶集的地方摊子连着摆"""
        r=Random(41000+s.site);out=[];st=s.main;east=st in(15,16,17,25);warm=st in(7,8,9,10,11,13,20);phase=r.uniform(-3,3)
        cloth={1:('b9a27c','8a4a3a'),2:('b9a27c','7d3a33'),15:('8f8768','5f7476'),16:('6d6a5c','3f5468'),17:('a89c7c','6d7468')}.get(st,('c9b48a','a05a3c') if warm else ('d2c4a0','6f8279') if not east else ('a89c7c','6a5a4a'))
        coats=('4c5764','6b5a48','39414a','7a6a58','5a4438') if east else ('e0d6b8','b98a5a','8a4a34','5c6f78','d2c09a') if warm else ('6b4433','3f4f66','7a6a4c','8a3f34','4a4a44','96805a')
        legs=('3f4650','6a6254','2f3338') if east else ('d8ccac','a08a68','6a5a48') if warm else ('4a4238','6a5c48','38424e','8a7a60')
        hats=(5,5,2) if east else (4,4,2) if warm else (3,3,2)
        # 欧洲人经营的亚洲、非洲港口：码头上多数是当地人，夹着几个戴毡帽的
        blend={43:((4,4,4,2,3),0),56:((5,5,5,2,3),1),50:((5,4,5,2,3),0),44:((4,4,2,3),0),49:((5,5,2,3),0),29:((2,4,2,3),0),35:((3,3,2,4),0)}.get(s.site)
        if blend:
            hats=blend[0]
            if blend[1]:coats=('4c5764','6b5a48','39414a','7a6a58','6b4433')
            else:coats=('e0d6b8','b98a5a','8a4a34','5c6f78','d2c09a','4a4a44')
        rgb=lambda c:int(c,16)
        def put(name,n,v,x,z,y,a,w,d,c0,c1):
            m=buildkit.INDEX[name,n,1,v];out.append((x,z,w,d,y,60.,1.,a,rgb(c0),rgb(c1),m<<22|art.PLASTER<<18|art.PLASTER<<14|r.getrandbits(14),GOODS|st<<8|16))
        def walker(x,z,y,a,span,v=None):
            v=v if v is not None else r.choice((0,0,1,2));put('person',2 if v==2 and not east and not warm else r.choice(hats),v,x,z,y,a,span,r.uniform(.94,1.05),r.choice(coats),r.choice(legs) if v!=2 else r.choice(('7a4a44','5a6a72','8a7050','4a4a5a')))
        people=cranes=0
        for k,(x,z,w,d,y,a,pier) in enumerate(sorted(quays)):
            at=lambda u,v:(x+cos(a)*u-sin(a)*v,z+sin(a)*u+cos(a)*v)
            if s.density(x,6)<.12:continue
            if pier:
                # 突堤尽头的木吊架，臂伸到外头的水面上，绞盘在后，旁边站个人
                if cranes<(2 if st<5 or busy else 1) and s.site not in(72,74,77,87):
                    cranes+=1;kind=0 if st<5 or st==14 else 2 if east or st==18 else 1
                    put('crane',2,kind,*at(0,1.15-d*.5),y,a+pi/2,1,1,'b9975f','8a4a3a');put('person',r.choice(hats),3,*at(1.35,(3.2 if kind==0 else 2.5)-d*.5),y,a+pi*.9,.0,1.,r.choice(coats),r.choice(legs))
                if r.random()<.75:put('cargo',2,r.choice((0,1,2,3)),*at(-.4,d*.27),y,a+pi/2*(w<3.6),1,1,'b9975f','8a4a3a')
                continue
            market=cos(.075*x+phase)>(.25 if busy else .72)
            if market and w>4.9:put('stall',2,r.randrange(2),*at(0,.35),y,a,1,1,*(cloth if r.random()<.6 else cloth[::-1]))
            elif r.random()<.70:put('cargo',2,r.choice((0,0,1,1,2,3,3,4,4,5 if warm or east else 1,6,7)),*at(r.uniform(-.5,.5),.55),y,a+r.uniform(-.12,.12),1,1,r.choice(('b9975f','c9b48a','8f7a56')),'8a4a3a')
            if people<44 and r.random()<(.75 if busy else .5):walker(*at(0,-1.45),y,a,w*r.uniform(.7,1.6));people+=1
            if market and people<44:walker(*at(r.uniform(-1.6,1.6),-.86),y,a+r.choice((-1,1))*pi/2,.0,3);people+=1
        # 临水街上来往的人：沿着房前走
        n=26 if busy else 13
        for _ in range(n):
            x=r.uniform(-.85,.85)*s.half;v=r.uniform(4.6,6.8);z=s.shore(x)+v
            if s.density(x,v)<.2 or not s.free(x,z,3,1.4,0) or not s.dry(x,z,2,1,0) or s.wet(x,v,3):continue
            a=atan2(s.shore(x+1)-s.shore(x-1),2);walker(x,z,s.contour(x,z)+.17,a,r.uniform(5,12))
        return out
