"""会长大的城：荒滩 0、工地 1、小镇 2、成城 3。
低档都从成城那份里减出来，不另画一座：小镇是同一批房子只留码头跟前的；工地的木架立在将来那几座房子的地上；
荒滩的草棚占的也是其中几块地。所以换档以后位置对得上，看得出是同一座城在长。
0 没开港；1、2 看发展度；3 照原版城里换第二张底图的规矩，发展度和武装度都过 2500。门槛在 growth.inc。
数据：districts.* 等文件里正本（sites.h 那么多处）之后接着放低档的条目，district-grown.bin 记第几条是哪座城的哪一档（底数 ×4 + 档）。
第 3 档也占一条，内容和正本一样：程序把选中的那档抄到这座城的位置，升到成城要能抄回来。"""
from math import sin,cos,pi,hypot
from random import Random
import buildkit
from sites import SITES
CITIES=(87,88,89,90,92,94,95,96)            # 剧情里从荒港建起来的八座；以后再加六处荒停靠点
# 草棚的样子：(房型, 墙高, 顶高, 墙色, 顶色)；人：(戴什么 2 光头 3 毡帽 4 缠头 5 斗笠, 上衣, 下装)
EAST=(5,5,2),(0x4c5764,0x6b5a48,0x39414a,0x7a6a58,0x5a4438),(0x3f4650,0x6a6254,0x2f3338)
WEST=(3,3,2),(0x6b4433,0x3f4f66,0x7a6a4c,0x8a3f34,0x4a4a44),(0x4a4238,0x6a5c48,0x38424e)
MOOR=(4,4,2),(0xe0d6b8,0xb98a5a,0x8a4a34,0xd2c09a),(0xd8ccac,0xa08a68)
FOLK={87:MOOR,88:WEST,90:WEST,92:MOOR,96:WEST}
MUD=('flat',2.5,.5,0xb99b70,0xa88c64);REED=('hut',2.0,1.9,0x8a6846,0xa28f62)
SHACK={92:MUD,88:('hut',2.0,2.2,0x7a6248,0x8a7a56),90:('hut',2.1,2.3,0x8d8676,0x8a7a56),87:('hut',2.1,1.7,0x75573d,0x7d6a4a)}
STAGES=[(c,s) for c in CITIES for s in range(4)]
HOUSE,GOODS=0x140000,0x340000
FRAME=44                                    # 木构件的记号，走城防那条着色路
def entry(v):
    """第 v 条是哪座城、哪一档"""
    return (v,3) if v<SITES else STAGES[v-SITES]
def grow(site,stage,batch,quads,half,shore,contour,creek):
    """从成城的条目里减出这一档。返回 (条目, 街面, 要清掉草木的地：x, z, 宽, 深, 角)。creek(x,v)：是不是在城里的水道上"""
    r=Random(6100+site*7+stage);names={v:k for k,v in buildkit.INDEX.items()}
    def sort(b):
        t=b[-1]
        if t&GOODS==GOODS:return 'goods'
        form=names[b[10]>>22][0] if t&HOUSE==HOUSE else ''
        if t&HOUSE==HOUSE:return 'castle' if (t>>8&255)>=40 else 'wall' if form=='wall' else 'other' if form in ('tower','church','palace','yagura','temple','pagoda','rampart') else 'home'
        return 'quay' if t&15==4 else 'other'
    pile={k:[b for b in batch if sort(b)==k] for k in ('goods','castle','wall','home','quay','other')}
    depth=lambda b:b[1]-shore(b[0])
    heart=min(pile['quay'],key=lambda b:abs(b[0]))[0]*.5 if pile['quay'] else 0.
    far=lambda b:hypot((b[0]-heart)/half,depth(b)*1.15/half)+.10*sin(b[0]*.9+b[1]*.7)       # 离码头中段多远
    homes=sorted(pile['home'],key=far);out=[]
    def kit(form,n,v,x,z,a,y=None,w=1.,d=1.,c0=0xb9975f,c1=0x8a4a3a,st=20):
        y=contour(x,z)+.1 if y is None else y
        out.append((x,z,w,d,y,60.,1.,a,c0,c1,buildkit.INDEX[form,n,1,v]<<22|8<<18|8<<14|r.getrandbits(14),GOODS|st<<8|16))
    def hut(b,k=.72):
        x,z,w,d,_,_,_,a=b[:8];w,d=min(w,8.4)*k,min(d,7.)*k
        form,H,R,wall,roof=SHACK.get(site,REED);out.append((x,z,w,d,contour(x,z)-.05,H,R,a+r.uniform(-.25,.25),wall,roof,buildkit.module(form,w,1,r.randrange(2) if w>=d else 2+r.randrange(2))<<22|(11 if form=='flat' else 5)<<18|11<<14|r.getrandbits(14),HOUSE|(9 if form=='flat' else 20)<<8|16))
    def frame(b,v):
        x,z,w,d,foot,H,R,a=b[:8]
        if SHACK.get(site) is MUD and v<2:             # 土坯城不立木架：墙砌到半截，四面搭脚手架
            form,n_,f,k=names[b[10]>>22];out.append((*b[:5],H*(.62 if v else .4),*b[6:10],buildkit.INDEX[form,n_,1,k]<<22|b[10]&0x3fffff,b[11]&~0xf0|16));w,d,v=w+.6,d+.6,2
        out.append((x,z,w,d,foot,H,max(R,.8),a,0x9c7a52,0x9c7a52,buildkit.INDEX['frame',max(1,min(4,round(w/2.6))),1,v]<<22|r.getrandbits(14),HOUSE|FRAME<<8|16))
    def man(x,z,a,span=0.,v=None,y=None):
        v=r.choice((0,0,2)) if v is None else v
        hats,coats,legs=FOLK.get(site,EAST);kit('person',r.choice(hats),v,x,z,a,y,span,r.uniform(.94,1.05),r.choice(coats),r.choice(legs))
    at=lambda b,u,v:(b[0]+cos(b[7])*u-sin(b[7])*v,b[1]+sin(b[7])*u+cos(b[7])*v)
    def beach(x,v):                                    # 滩上一个位置，碰上水道往旁边让
        while creek(x,v):x+=1.5
        return x,shore(x)+v
    room=lambda b,q,gap:hypot(b[0]-q[0],b[1]-q[1])>gap+.43*(max(b[2],b[3])+max(q[2],q[3]))
    if stage==3:return batch,quads,[]
    front=lambda reach:[(b[0],b[1],b[2]+1,9.,b[7]) for b in pile['quay'] if b[3]<=5.8 and abs(b[0]-heart)<reach]
    if stage==0:                                       # 荒滩：四五间草棚，搁滩的船，晾着的网
        spots=[b for b in homes if depth(b)<34];keep=[]
        for b in spots:
            if len(keep)<5 and all(hypot(b[0]-q[0],b[1]-q[1])>13 for q in keep):keep.append(b)
        for b in keep:hut(b,r.uniform(.58,.74))
        x=keep[0][0];kit('skiff',2,1,*beach(x+9,4.6),.12);kit('skiff',2,0,*beach(x-7,4.0),-.5);kit('skiff',2,0,*beach(x+19,4.3),.75)
        kit('cargo',2,5,*beach(x+2,8.6),.3);kit('cargo',2,6,*beach(x-14,9.5),1.1)
        man(*beach(x+5,6.4),.1,7.);man(*beach(x-3,7.4),2.2,0.,3);man(*at(keep[1],1.,-6.),1.,0.,0)
        return out,[],front(24)
    if stage==1:                                       # 工地：木栈桥，几座立了架的房子，料堆，打桩
        spots=homes[:30];done=[];frames=[]
        for k,b in enumerate(spots):
            near=depth(b)<30
            if len(frames)<9 and (near or k%3==0) and all(room(b,q,-1.5) for q in frames):frames.append(b)
            elif len(done)<9 and all(room(b,q,-.5) for q in done+frames):done.append(b)
        for b in done:hut(b,r.uniform(.66,.88))
        for k,b in enumerate(frames):
            frame(b,1 if k%2 else 0);kit('cargo',2,6,*at(b,r.uniform(-1.5,1.5),-b[3]/2-2.6),b[7]+r.uniform(-.3,.3));man(*at(b,r.uniform(-2,2),-b[3]/2-1.5),b[7]+pi*r.random(),0.,3)
            if k%3==0:man(*at(b,0,-b[3]/2-4.4),b[7],b[2]*1.5,2)
        x=heart;jx=x-6.;y=1.62
        kit('jetty',5,1,jx,shore(jx)+6.0,.06,y);kit('piler',2,0,jx-1.,shore(jx)-15.4,.4,y-.4);man(jx+.5,shore(jx)-6.,pi/2,9.,2,y+.02);man(jx-.6,shore(jx)-11.6,0.,0.,3,y+.02)
        kit('jetty',3,0,jx+27,shore(jx+27)+5.2,-.05,y-.1);kit('cargo',2,6,jx+.2,shore(jx)+2.4,.1,y)
        kit('piler',2,0,*beach(x+13,2.2),1.2)          # 将来的石码头，桩先打上
        for k in range(9):u=x-27+k*7.6+r.uniform(-1,1);kit('cargo',2,(6,6,0,2,6,7,6,1,6)[k],*beach(u,r.uniform(7.2,9.6)),r.uniform(-.4,.4))
        for k in range(7):man(*beach(x-25+k*8.,r.uniform(5.4,7.4)),r.uniform(-.2,.2),r.uniform(5,11))
        path=[q for q in quads if any(hypot(q[1][0]-b[0],q[1][2]-b[1])<11 for b in done+frames)]
        return out,path,front(48)
    # 小镇：码头中段和跟前的房子已经在了，几座还在盖；石头工程砌到一半
    n=min(36,max(18,round(len(homes)*.46))) if site==89 else min(30,max(16,round(len(homes)*.34)));town=homes[:n];new=homes[n:n+5]
    def low(b):                                        # 三四层的楼，头几年先少盖一两层
        form,n_,f,v=names[b[10]>>22]
        if f<3:return b
        g=2 if f==3 or r.random()<.6 else 3;return (*b[:5],b[5]*(g+.12)/(f+.12),*b[6:10],buildkit.INDEX[form,n_,g,v]<<22|b[10]&0x3fffff,b[11]&~0xf0|g<<4)
    town=[low(b) for b in town];new=[low(b) for b in new]
    first=pile['home'][0][-1]>>8&255;out+=sorted(town,key=lambda b:(b[-1]>>8&255)!=first)      # 路面用什么料看头一座房子，和成城一致
    for b in pile['wall']:
        if any(hypot(b[0]-q[0],b[1]-q[1])<8 for q in town):out.append(b)
    for k,b in enumerate(new):frame(b,(k+1)%2);kit('cargo',2,6,*at(b,0,-b[3]/2-2.2),b[7]+.1)
    line=sorted((b for b in pile['quay'] if b[3]<=5.8),key=lambda b:abs(b[0]-heart));kept=line[:max(4,round(len(line)*.55))]
    reach=max(abs(b[0]-heart) for b in kept)+3;out+=kept+[b for b in pile['quay'] if b[3]>5.8 and abs(b[0]-heart)<reach+6]
    for b in pile['goods']:
        if abs(b[0]-heart)<reach and r.random()<.75:out.append(b)
    for b in pile['castle']:                           # 石堡：墙砌到六成，没垛口、没旗，四面搭着架子
        form,n_,f,v=names[b[10]>>22]
        if form in ('curtain','drum') and not b[-1]&0x10000:out.append((*b[:5],b[5]*.6,*b[6:10],(buildkit.INDEX[form,n_,f,3 if form=='curtain' else v]<<22)|(b[10]&0x3fffff),b[11]))
    decks=[b for b in pile['castle'] if names[b[10]>>22][0]=='deck'];main=max(decks,key=lambda b:b[2]*b[3],default=None)
    if main:frame((*main[:2],main[2]+1.6,main[3]+1.6,main[4],main[5]*.6+1.2,0.,main[7]),2)
    quads=[q for q in quads if any(hypot(q[1][0]-b[0],q[1][2]-b[1])<12 for b in town+new+kept)]
    return out,quads,front(60)
