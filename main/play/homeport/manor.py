"""船长自己的家：六城都在栈桥头、临海第一排，下船第一眼就是。跟着城长：荒滩一顶帐篷，渔村一间小屋，集镇正式的宅子（能推门进去），港城添院子花园（婚礼在这儿办），名城是全城最好的宅子。
全城照旧排完以后才来：先把这块地清出来（clear），别处一间不挪；随机数也用自己的一套，不带动别处。"""
from plan import *
import plan,manor_parts
from random import Random
r=Random(77)
def clear(x0,x1,v0,v1,keep=()):
    """这块地上原来的房子、零碎、脚手架、灯、树都撤掉。船、旗、码头上的不动"""
    inside=lambda x,z,m=0.:x0-m<x<x1+m and v0-m<z-shore(x)<v1+m;gone=0
    def hit(h,w):
        if w[2]-OWN in(FLAG,SHIP) or h[1]-shore(h[0])<2.5:return False
        if h[5]>59 or w[2]<OWN and w[2]!=HOUSE:return inside(h[0],h[1],.4)
        return x0<h[0]+h[2]/2 and h[0]-h[2]/2<x1 and v0<h[1]-shore(h[0])+h[3]/2 and h[1]-shore(h[0])-h[3]/2<v1
    bad=[i for i,(h,w) in enumerate(zip(homes,when)) if hit(h,w)];big=[homes[i] for i in bad if homes[i][5]<59 and homes[i][2]>3]
    for i in reversed(bad):del homes[i],when[i]
    foot=lambda x,z:any(abs(x-b[0])<b[2]/2+2.2 and abs(z-b[1])<b[3]/2+2.2 for b in big)
    sticks[:]=[s for s in sticks if not((inside(s[0],s[2]) and inside(s[4],s[6])) or (foot(s[0],s[2]) and foot(s[4],s[6])))];lamps[:]=[l for l in lamps if not(inside(l[0],l[2],.5) or foot(l[0],l[2]))];trees[:]=[t for t in trees if not inside(t[0],t[1],1.2)]
    rects[:]=[q for q in rects if not(x0<q[0]<x1 and v0<q[1]<v1 and q[2]>1.5)];return [(round(b[0]),round(b[1]-shore(b[0]))) for b in big]
def piece(form,k,x,v,t0,a=0.,w=1.,gone=1e6,wc=0xcfc3a8,rc=0x8a7050,y=None,dur=1.2,skin=None,wall=None):own(YARD,module(form,4,1,k),x,v,w,1.,along(x)+a,60.,1.,t0,dur,wc,rc,skin,wall=wall,gone=gone,y=soil(x,v)+.03 if y is None else y)
def glow(x,v,up,t0,size=.8,gone=1e6,fire=0):lamps.append((x,soil(x,v)+up,shore(x)+v,size,t0,gone,r.random(),fire))
def camp(x,v):                                                             # 1 荒滩
    piece('tent',0,x,v+1.5,-3.6,.06,1.3,gone=1.4,dur=1.8);piece('tent',1,x+4.6,v-1.5,-2.6,.3,gone=1.2);glow(x+6.4,v-2.1,.3,-2.,.8,1.2,1)
def lodge(form,x,v,w,d,H,rise,wc,rc,skin,wall,look=0,style=16,n=1):         # 2 渔村
    a=along(x);own(HOUSE,module(form,w,n,look),x,v,w,d,a,H,rise,2.,7.6,wc,rc,skin,floors=n,wall=wall,style=style,gone=21.4);rects.append((x,v,w,d,a,2.,7.,1.4));glow(x,v-d/2-.5,1.9,10.,.8,21.)
def big(form,x,v,w,d,H,rise,wc,rc,skin,wall,look=0,n=1,style=16,t0=22.4,dur=11.6,y=None,poles=None,scaffold=True,a=None):       # 3 集镇起
    a=along(x) if a is None else a;own(HOUSE,module(form,w,n,look),x,v,w,d,a,H,rise,t0,dur,wc,rc,skin,floors=n,wall=wall,style=style,y=y);rects.append((x,v,w,d,a,t0,dur,1.3));marks(x,shore(x)+v,w,d,a,t0)
    if scaffold:frame_out(x,shore(x)+v,w,d,a,homes[-1][4],poles or H+.4*rise,t0,dur)
    for q in(-1.6,1.6):X,Z=spot(x,v,a,q,-d/2-.6);lamps.append((X,homes[-1][4]+2.3,Z,.9,t0+dur+.3,1e6,r.random(),0))
def garden(x,v,arch,beds,t0=43.,bunting=None,seats=((-2.6,1.6),(2.6,1.6))):  # 4 港城：花园。arch 花拱门的花色
    piece('flowers',arch,x,v,t0+8.);glow(x,v,2.6,t0+9.5,.7)
    for k,(X,V,w) in enumerate(beds):piece('flowers',3+(arch+k)%3,X,V,t0+5+k*.4)
    for X,V in seats:piece('flowers',7,x+X,v+V,t0+8.6)
    if bunting:piece('flowers',8,x,bunting,t0+9.6)
def wall(form,k,x0,v0,x1,v1,t0,wc,rc,skin,mat,step=3.6,gap=None,style=16):
    n=max(1,round(hypot(x1-x0,v1-v0)/step))
    for i in range(n):
        p,q=(x0+(x1-x0)*i/n,v0+(v1-v0)*i/n),(x0+(x1-x0)*(i+1)/n,v0+(v1-v0)*(i+1)/n);mx,mv=(p[0]+q[0])/2,(p[1]+q[1])/2
        if gap and hypot(mx-gap[0],mv-gap[1])<gap[2]:continue
        z0,z1=shore(p[0])+p[1],shore(q[0])+q[1];own(YARD,module(form,8.,1,k),mx,(z0+z1)/2-shore(mx),hypot(q[0]-p[0],z1-z0),1.,atan2(z1-z0,q[0]-p[0]),60.,1.,t0+i*.3,2.2,wc,rc,skin,wall=mat,style=style,y=min(soil(*p),soil(*q),soil(mx,mv))+.03)

# ---------- 手绘图集的那一套（manse.py、manses.py）。海南的排在 hainan.py 里 ----------
A_=dict(style=1,art=True)
def put_(form,x,v,w,d,H,rise,t0,dur,look=0,kind=YARD,n=1,y=None,a=0.,wc=0xb8b2a4,rc=0x6a6258,gw=4,wall=PLASTER,skin=TILE):own(kind,module(form,gw,n,look),x,v,w,d,along(x)+a,H,rise,t0,dur,wc,rc,skin,y=soil(x,v)+.03 if y is None else y,floors=n,wall=wall,**A_)
def paved(x0,x1,v0,v1,t0):                                    # 铺地：两米一块，贴着地势
    nx,nv=max(1,round((x1-x0)/2.)),max(1,round((v1-v0)/2.));sx,sv=(x1-x0)/nx,(v1-v0)/nv
    for i in range(nx):
        for k in range(nv):x,v=x0+(i+.5)*sx,v0+(k+.5)*sv;put_('bloom',x,v,sx,sv,60.,1.,t0+.12*(i+k),1.2,5,y=max(soil(x+q*sx/2,v+p*sv/2) for q in(-1,1) for p in(-1,1))+.13)
def fenced(pts,t0,h,look,gap=None):                           # 一圈院墙：图上一段是 2.53 倍宽
    n0=0
    for (x0,v0),(x1,v1) in zip(pts,pts[1:]):
        k=max(1,round(hypot(x1-x0,v1-v0)/(h*2.53)))
        for i in range(k):
            p,q=(x0+(x1-x0)*i/k,v0+(v1-v0)*i/k),(x0+(x1-x0)*(i+1)/k,v0+(v1-v0)*(i+1)/k);mx,mv=(p[0]+q[0])/2,(p[1]+q[1])/2
            if gap and hypot(mx-gap[0],mv-gap[1])<gap[2]:continue
            z0,z1=shore(p[0])+p[1],shore(q[0])+q[1];own(YARD,module('fence',8.,1,look),mx,(z0+z1)/2-shore(mx),hypot(q[0]-p[0],z1-z0)+.02,1.,atan2(z1-z0,q[0]-p[0]),h,.2,t0+n0*.3,2.,0xb8b2a4,0x6a6258,TILE,wall=PLASTER,y=min(soil(*p),soil(*q),soil(mx,mv))+.03,**A_);n0+=1
def estate(HX,HV,GX_,x0,x1,back,house,tower,wall,s,trees_=None,front=10.4,TV=22.6,arch=14.6,lift_=1.1):
    """集镇盖正宅，港城添院子花园，名城起望海塔。house=(房型, 宽, 深, 墙高, 顶高, 花样)；tower=(房型, 宽, 深, 高, 顶, 花样)；wall=(高, 花样)"""
    s3,s4,s5=s;f,w,d,H,rise,k=house;own(HOUSE,module(f,w,2,k),HX,HV,w,d,along(HX),H,rise,s3+2.4,11.6,0xb8b2a4,0x6a6258,TILE,wall=PLASTER,floors=2,y=soil(HX,HV-d/2)+lift_,**A_);Y=homes[-1][4];rects.append((HX,HV,w,d,0,s3+2.4,11.6,1.3));marks(HX,shore(HX)+HV,w,d,along(HX),s3+2.4);frame_out(HX,shore(HX)+HV,w,d,along(HX),Y,H+.4*rise,s3+2.4,11.6)
    for q in(-1.8,1.8):lamps.append((HX+q,Y+2.6,shore(HX)+HV-d/2-.7,.9,s3+14.4,1e6,r.random(),0))
    F=HV-d/2;gate=2.3;paved(HX-1.9,HX+1.9,front+.4,F-1.9,s3+13.)
    fenced(((x0,front),(HX-gate,front)),s4+3.2,*wall);fenced(((HX+gate,front),(x1,front),(x1,back)),s4+3.8,*wall);fenced(((x0,front),(x0,front+6.6)),s4+4.6,*wall)
    paved(HX+1.9,GX_+3.,front+.9,front+2.7,s4+6.);paved(GX_-2.5,GX_+2.5,front+2.7,arch+2.,s4+6.6)
    put_('bloom',GX_,arch,1.,1.,60.,1.,s4+9.,2.,0);[glow(GX_+q,arch-.2,2.6,s4+11.,.6) for q in(-1.1,1.1)]
    wide=min(4.2,x1-GX_-1.2)
    for i,(x,v,a) in enumerate(((GX_-3.6,arch+1.4,.3),(GX_+min(3.6,wide),arch+1.4,-.3),(GX_+min(3.9,wide),arch-1.8,-.4),(HX-5.,F-1.5,.0),(HX+5.,F-1.5,.0),(HX-4.6,front+1.2,0.),(HX+5.,front+3.9,0.))):
        if x0+1.2<x<x1-1.2:put_('bloom',x,v,1.,1.,60.,1.,s4+7+i*.35,1.6,1+i%2,a=a)
    for i,(x,v) in enumerate(((HX-2.7,F-2.3),(HX+2.7,F-2.3),(HX-2.7,front+1.4),(HX+2.7,front+3.2),(GX_-2.6,front+3.2),(GX_+2.6,front+3.2))):put_('bloom',x,v,1.,1.,60.,1.,s4+8+i*.2,1.4,4 if i<2 else 3)
    f,w,d,H,rise,k=tower;own(KEEP,module(f,4,1,k),GX_,TV,w,d,along(GX_),H,rise,s5+1.4,13.,0xb8b2a4,0x6a6258,TILE,wall=PLASTER,**A_);rects.append((GX_,TV,w+1.,d+1.,0,s5+1.4,8.,1.2));frame_out(GX_,shore(GX_)+TV,w+1.6,d+1.6,along(GX_),homes[-1][4],min(H,13.)+1.,s5+1.4,12.6)
