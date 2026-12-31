"""大本营：怎么排一座城。每样东西带上自己哪一刻动工、干多久，最后写成 <地名>.bin 给 home.inc 读。
坐标同 streets.py：x 沿岸，v 离岸往里，z=shore(x)+v，正面朝 -z；时刻是“工期秒”，1 倍速放就是真秒。
四段工程各从 START 起：渔村 0、集镇 20、港城 40、名城 60；每段 19 秒多，天上正好走完一天一夜（home.inc 的 hourOf）。
用法：每座城一个脚本，先 begin(停靠点编号, 地名)，再 from plan import *，一样样摆，最后 finish。"""
import sys,struct
from pathlib import Path
from math import sin,cos,pi,atan2,hypot
from random import Random
HERE=Path(__file__).resolve().parent;SRC=HERE.parents[1]/'coasts/sailing/source';sys.path[:0]=[str(HERE),str(SRC)]
import os;os.chdir(SRC)
import numpy as np,buildkit,streets,strand,kit
sys.path.append(str(HERE.parents[1]/'pack'));import box
def boxed(name,blob):
    """一座城装成一个箱子（<地名>.pack）：按段压，每段挑压得小的那种摆法，一个字节不丢。段的次序和大小同 home.inc 的 loadHome；读取端一次解成原样"""
    h=struct.unpack_from('<16I',blob);at=0;parts=[]
    for raw,row in ((64,0),(h[0]*48,12),(h[0]*16,4),(h[1]*48,12),(h[2]*16,4),(h[2]*8192,4),(h[3]*40,10),(h[4]*16,4),(h[5]*4,1),(h[6]*24,6),(h[7]*32,8),(h[8]*48,12),(-1,0)):
        b=blob[at:] if raw<0 else blob[at:at+raw];at+=len(b)
        if b:parts.append((0,0,0,0,0,b,row if row and len(box.squeeze(box.sift(b,row)))<len(box.squeeze(b)) else 0))
    size=box.write(HERE/(name+'.pack'),box.BYTES,0,0,parts);assert b''.join(p[5] for p in box.read(HERE/(name+'.pack'))[3])==blob;return size
from scipy.ndimage import gaussian_filter
from kit import module
SITE=ROW=ground=NAME=None;BEACH=None;DRY=0.;CARDS=12                            # 树画几个角：12 是树和身后一棵陪衬，18 再带脚下的矮丛
def begin(site,name,seed=1700,cards=12,dry=0.):                # dry：空地上长的是青草 0 还是干草 1
    global SITE,ROW,ground,NAME,CARDS,DRY;SITE,NAME,CARDS,DRY=site,name,cards,dry;ROW=strand.table('districts.idx','<12f')[site];ground=strand.Site(site,ROW);R.seed(seed)
shore=lambda x:ROW[2]+ROW[3]*max(-95,min(95,x))**2
soil=lambda x,v:ground.soil(x,shore(x)+v)
R=Random(1700)
homes,when=[],[];sticks=[];rects=[];lanes=[];lamps=[];trees=[];signs=[]
TRADE,YARDS,TAVERN,INN,HOME,LANDMARK=1,2,4,8,16,32                                       # 门脸：1 交易所 2 造船厂 4 酒馆 8 旅馆，同原程序；16 自己家 32 地标：只在第五级动工前借它挂“动工”，盖好了不挂牌
def door(kind,x,v,up,t0):signs.append((x,shore(x)+v,soil(x,v)+up,float(kind),t0))      # 牌子挂在哪栋上、离地多高、盖好的时刻
HOUSE_TAG=streets.HOUSE;HOUSE,TOWER,GOODS,FOLK,FLAG,KEEP,PAGODA,YARD,SHIP=range(1,10);OWN=16;START={2:0.,3:20.,4:40.,5:60.}
def tone(c):return int(c,16)
def along(x):return atan2(shore(x+1)-shore(x-1),2)
def spot(x,v,a,u,w):z=shore(x)+v;return x+cos(a)*u-sin(a)*w,z+sin(a)*u+cos(a)*w
def lift(x,v,w,d,a):return max(ground.soil(*spot(x,v,a,i*w/2,j*d/2)) for i in(-1,1) for j in(-1,1))+.10
PANTILE,PLAIN,SLATE,BARREL,TILE,THATCH,PLANK,RUBBLE,PLASTER,COBBLE,BRICKS,EARTH=range(12)      # 屋面和墙的料，次序同 elevations.py
def tint(c,k):return sum(min(255,max(0,round((c>>j&255)*k)))<<j for j in(16,8,0))
def own(kind,m,x,v,w,d,a,H,rise,t0,dur,wc=0xe9e2d0,rc=0x4c4e50,skin=None,y=None,floors=1,gone=1e6,wall=None,style=16,art=False):
    z=shore(x)+v;homes.append((x,z,w,d,lift(x,v,w,d,a) if y is None else y,H,rise,a,wc,rc,m<<22|(TILE if skin is None else skin)<<18|(PLASTER if wall is None else wall)<<14|R.getrandbits(14),HOUSE_TAG|style<<8|floors<<4));when.append((t0,dur,kind+OWN+(32 if art else 0),gone))
def clash(x,v,w,d,a,m=.0):
    P=[spot(x,v,a,i*(w/2+m),j*(d/2+m)) for i in(-1,0,1) for j in(-1,0,1)]
    for X,V,W,D,A,*_ in rects:
        if hypot(x-X,shore(x)+v-shore(X)-V)>.5*(hypot(w,d)+hypot(W,D)):continue
        for px,pz in P:
            dx,dz=px-X,pz-shore(X)-V
            if abs(dx*cos(A)+dz*sin(A))<W/2 and abs(dz*cos(A)-dx*sin(A))<D/2:return True
    return False
def yard(v_,x,v,a,t0,w=1.,room=1.2,must=False,form='yard',gone=1e6):
    if not must and clash(x,v,room*2,room*2,a):return False
    own(YARD,module(form,4,1,v_),x,v,w,1.,a,60.,1.,t0,1.2,y=ground.soil(*spot(x,v,a,0,0))+.04,gone=gone);return True
def lampost(x,v,t0,kind=10,form='yard',up=2.35):
    if yard(kind,x,v,R.uniform(-.1,.1),t0,room=.4,form=form):lamps.append((x,soil(x,v)+(up if kind!=5 else 1.58),shore(x)+v,1. if kind!=5 else .7,t0+1.3,1e6,R.random(),0))
def fence(x0,v0,x1,v1,t0,kind='bamboo'):
    a=atan2(shore(x1)+v1-shore(x0)-v0,x1-x0);w=hypot(x1-x0,shore(x1)+v1-shore(x0)-v0);x,v=(x0+x1)/2,(shore(x0)+v0+shore(x1)+v1)/2-shore((x0+x1)/2)
    if kind=='bamboo':
        if w>1.2:own(YARD,module('yard',4,1,8),x,v,w,1.,a,60.,1.,t0,1.,y=min(soil(x0,v0),soil(x1,v1))+.02)
    else:own(YARD,module('wallrun',w),x,v,w,1.,a,60.,1.,t0,3.,0xece6d8,0x4a4844,y=min(soil(x0,v0),soil(x1,v1),soil(x,v))+.05)
def tree(x,v,t0,h=None,pine=None,room=1.,kinds=None):
    if clash(x,v,room*2,room*2,0) or any(near(L,x,v)<L[4]/2+.7 for L in lanes):return
    pine=R.random()<.55 if pine is None else pine;k=R.choice(kinds or ((12,13,14,15) if pine else (4,5,6,7,8,9,10,11)));g=R.uniform(.75,1.15);c=(.070,.115,.066) if pine else R.choice(((.13,.18,.07),(.17,.20,.08),(.10,.16,.07)))
    trees.append((x,shore(x)+v,soil(x,v),(R.uniform(5.,8.5) if pine else R.uniform(3.4,5.8)) if h is None else h,*(q*g for q in c),k,R.uniform(.9,1.2) if pine else R.uniform(1.05,1.45),R.random(),.5,t0))
def near(L,x,v):
    x0,v0,x1,v1,*_=L;d2=(x1-x0)**2+(v1-v0)**2;k=max(0,min(1,((x-x0)*(x1-x0)+(v-v0)*(v1-v0))/d2));return hypot(x-x0-k*(x1-x0),v-v0-k*(v1-v0))
def lane(x0,v0,x1,v1,w,t0,dur=6.):lanes.append((x0,v0,x1,v1,w,t0,dur))
DUSK=lambda t:max(g for g in START.values() if g<=t)+10.4
DAWN=lambda t:max(g for g in START.values() if g<=t)+17.6
def marks(x,z,w,d,a,t0):
    """放样：动工前先打木桩、拉白绳，把地块圈出来"""
    s=max(g for g in START.values() if g<=t0);at=lambda u,v:(x+cos(a)*u*w/2-sin(a)*v*d/2,z+sin(a)*u*w/2+cos(a)*v*d/2);up=s-2.2+R.uniform(0,.8)
    C=[at(*c) for c in((-1,-1),(1,-1),(1,1),(-1,1))];Y=[ground.soil(*c) for c in C]
    for k in range(4):
        (p,q),y=C[k],Y[k];(m,n),l=C[(k+1)%4],Y[(k+1)%4];stick((p,y-.3,q),(p,y+1.25,q),.17,.17,up+k*.12,.3,t0+.2,1)
        stick((p,y+.95,q),(m,l+.95,n),.07,.07,up+.35+k*.12,.35,t0+.1,5)
def frame_out(x,z,w,d,a,y,H,t0,dur):
    """竹脚手架：立杆、横杆、斜撑，先于墙立，完工时拆"""
    o=.95;at=lambda u,v:(x+cos(a)*u-sin(a)*v,z+sin(a)*u+cos(a)*v);W,D=w/2+o,d/2+o;up=t0+dur*.10;gone=t0+dur*.97
    for face in range(3):                              # 朝海一面和两侧，背面看不见
        A,B=((-W,-D),(W,-D)) if face==0 else ((W,-D),(W,D)) if face==1 else ((-W,D),(-W,-D))
        L=hypot(B[0]-A[0],B[1]-A[1]);n=max(2,round(L/2.3));top=H+.9
        pts=[(A[0]+(B[0]-A[0])*k/n,A[1]+(B[1]-A[1])*k/n) for k in range(n+1)]
        for k,p in enumerate(pts):
            q=at(*p);h=top+R.uniform(-.3,.7);stick((q[0],y-.8,q[1]),(q[0]+R.uniform(-.08,.08),y+h,q[1]+R.uniform(-.08,.08)),.085,.085,up+R.uniform(0,dur*.12),dur*.06,gone+R.uniform(-.06,.02)*dur,1)
        for lv in np.arange(1.7,top,1.75):
            p,q=at(*A),at(*B);j=R.uniform(-.06,.06);stick((p[0],y+lv+j,p[1]),(q[0],y+lv-j,q[1]),.075,.075,up+dur*.10+lv*.02*dur,dur*.05,gone-R.uniform(0,.08)*dur,1)
            if face==0:                                # 踏板
                p,q=at(A[0],A[1]+.42),at(B[0],B[1]+.42);stick((p[0],y+lv+.07,p[1]),(q[0],y+lv+.07,q[1]),.62,.05,up+dur*.15+lv*.02*dur,dur*.05,gone-R.uniform(.02,.1)*dur,4)
        if face==0:
            for k in range(1,n,2):q=at(*pts[k]);lamps.append((q[0],y+min(H,3.6)+.2,q[1]-.25,.8,max(t0+dur*.2,DUSK(t0)),min(t0+dur*.96,DAWN(t0)),R.random(),0))
        for k in range(0,n,2):
            p,q=at(*pts[k]),at(*pts[k+1]);stick((p[0],y,p[1]),(q[0],y+min(top,3.4),q[1]),.07,.07,up+dur*.16,dur*.05,gone-R.uniform(0,.06)*dur,1)
def stick(a,b,w,h,t0,dur,gone,kind,shadeof=None):sticks.append((*a,w,*b,h,t0,dur,gone,kind+(R.random()*.98 if shadeof is None else shadeof)))
def thing(name,n,v,x,vv,a,t0,gone=1e6,w=1,d=1,c0='b9975f',c1='8a4a3a',y=None,kind=GOODS,dur=.5):
    m=buildkit.INDEX[name,n,1,v];z=shore(x)+vv;y=soil(x,vv)+.1 if y is None else y
    homes.append((x,z,w,d,y,60.,1.,a,tone(c0),tone(c1),m<<22|streets.art.PLASTER<<18|streets.art.PLASTER<<14|R.getrandbits(14),streets.GOODS|16<<8|16));when.append((t0,dur,kind,gone))
COATS=('4c5764','6b5a48','39414a','7a6a58','5a4438','6b4038');LEGS=('3f4650','6a6254','2f3338')
def walker(x,v,a,span,t0,gone=1e6,load=None,y=None):thing('person',R.choice((5,5,2)),R.choice((0,1,1,2)) if load is None else load,x,v,a,t0,gone,span,R.uniform(.95,1.05),R.choice(COATS),R.choice(LEGS),y,FOLK,.6)
# ---- 栈桥：先打桩，再架梁，一块一块铺板往外伸 ----
def pier(x,v0,v1,w,t0,dur,y=2.35):
    n=round((v0-v1)/2.6);z=lambda v:shore(x)+v
    for k in range(n+1):
        v=v0+(v1-v0)*k/n;t=t0+dur*.62*k/n
        for s in(-1,1):stick((x+s*w*.44,y+.75,z(v)),(x+s*w*.46,-4.2,z(v)),.34,.34,t,dur*.07,1e6,0)
        stick((x-w*.56,y-.22,z(v)),(x+w*.56,y-.22,z(v)),.3,.3,t+dur*.07,dur*.05,1e6,0)
    for s in(-1,0,1):
        for k in range(n):v=v0+(v1-v0)*k/n;q=v0+(v1-v0)*(k+1)/n;stick((x+s*w*.4,y-.02,z(v)),(x+s*w*.4,y-.02,z(q)),.22,.24,t0+dur*(.14+.62*k/n),dur*.05,1e6,0)
    m=round((v0-v1)/.42)
    for k in range(m):v=v0+(v1-v0)*(k+.5)/m;j=R.uniform(-.12,.12);stick((x-w*.52+j,y+.14,z(v)),(x+w*.52+j,y+.14,z(v)),.38,.09,t0+dur*(.22+.72*k/m),dur*.03,1e6,4)
    return y+.19
# ---- 石岸：一层层砌条石 ----
def quay(x0,x1,v,t0,dur,top=2.75):
    rows=5;h=.78;L=1.75
    for j in range(rows):
        y=top-h*(rows-j-.5);n=round((x1-x0)/L)
        for k in range(-(j&1),n):
            a=x0+(k+.5*(j&1))*L;b=min(x1,a+L*R.uniform(.90,.975));a=max(x0,a)
            if b-a<.4:continue
            f=(a-x0)/(x1-x0);t=t0+dur*(.80*(.72*f+.28*j/rows)+R.uniform(0,.05));o=(rows-1-j)*.15+R.uniform(-.05,.05)
            stick((a,y,shore(a)+v-o),(b,y,shore(b)+v-o),1.5+R.uniform(-.12,.12),h*R.uniform(.90,.965),t,dur*.035,1e6,3)
    for j,(o,w) in enumerate(((-.25,1.3),(1.05,1.25),(2.3,1.2),(3.45,1.1))):      # 面石，错缝铺四行
        n=round((x1-x0)/2.1)
        for k in range(-(j&1),n):
            a=max(x0,x0+(k+.5*(j&1))*2.1);b=min(x1,x0+(k+1+.5*(j&1))*2.1-.05)
            if b-a>.4:stick((a,top+.02,shore(a)+v+o),(b,top+.02,shore(b)+v+o),w-.04,.24,t0+dur*(.28+.66*(a-x0)/(x1-x0)+.02*j),dur*.03,1e6,3)
# ---- 木码头：打桩、架梁，再顺着离岸的方向一块块铺板 ----
def wharf(x0,x1,v0,v1,t0,dur,y=2.92):
    n=round((x1-x0)/3.1)
    for k in range(n+1):
        x=x0+(x1-x0)*k/n;t=t0+dur*.62*k/n;z=shore(x)
        for v in(v0+.4,(v0+v1)/2):stick((x,y+(.55 if v<v0+1 else -.2),z+v),(x+R.uniform(-.1,.1),-5.,z+v),.40,.40,t,dur*.06,1e6,0)
        stick((x,y-.30,z+v0),(x,y-.30,z+v1),.30,.34,t+dur*.07,dur*.05,1e6,0)
        if k<n:
            q=x0+(x1-x0)*(k+1)/n;w=shore(q)
            for v in(v0+.15,(v0+v1)/2):stick((x,y-.12,z+v),(q,y-.12,w+v),.26,.26,t+dur*.11,dur*.05,1e6,0)
            stick((x,y-.5,z+v0+.2),(q,y-2.4,w+v0+.2),.16,.20,t+dur*.12,dur*.05,1e6,0)
    m=round((x1-x0)/.52)
    for k in range(m):x=x0+(x1-x0)*(k+.5)/m;z=shore(x);stick((x,y,z+v0-R.uniform(-.1,.25)),(x,y+R.uniform(-.015,.015),z+v1),.485,.10,t0+dur*(.24+.70*k/m),dur*.03,1e6,4)
# ---- 船厂：船台一头搭岸一头下水，A 是船头朝岸里偏多少 ----
def shipyard(s,YX,YV,A,y0,shed=None,timber=0xb98a55):
    own(YARD,module('slip'),YX,YV,1.,1.,A,60.,1.,s+.8,4.2,y=y0)
    own(SHIP,module('hull'),YX,YV,1.,1.,A,60.,1.,s+3.2,12.4,timber,0x6a4a30,y=y0+.55,wall=PLANK)
    if shed:shed()
    sx,sz=spot(YX,YV,A,0,5.2);own(YARD,module('shears'),sx,sz-shore(sx),1.,.5,A,60.,1.,s+2.2,2.6,y=y0+5.2*kit.SLOPE+.1)
    for q in(-1,1):                                                          # 船边的架子和踏板
        for k in range(7):
            u,w=q*4.4,-9.+k*2.9;g=y0+w*kit.SLOPE;x,z=spot(YX,YV,A,u,w);x1,z1=spot(YX,YV,A,u,w+2.9);t=s+4.6+k*.16
            stick((x,g-1.2 if w>-1 else -4.,z),(x,g+5.2,z),.15,.15,t,.5,1e6,1)
            if k<6:
                for h in(2.1,3.9):stick((x,g+h,z),(x1,g+h+2.9*kit.SLOPE,z1),.62,.07,t+.7,.35,1e6,4)
                stick((x,g+5.,z),(x1,g+5.+2.9*kit.SLOPE,z1),.08,.08,t+.6,.35,1e6,1)
    for u,w in((-4.4,-3.),(4.4,1.4),(4.4,-5.6),(-4.4,4.)):x,z=spot(YX,YV,A,u,w);thing('person',5,3,x,z-shore(x),A+(pi if u>0 else 0),s+7+R.uniform(0,2),1e6,0.,1.,R.choice(COATS),R.choice(LEGS),y0+w*kit.SLOPE+3.97,FOLK,.6)
def shiplamps(s,YX,YV,A,y0):
    for u,w in((-4.4,-6.4),(4.4,-.6),(-4.4,2.2)):x,z=spot(YX,YV,A,u,w);lamps.append((x,y0+w*kit.SLOPE+5.0,z,.95,s+10.4,s+18.2,R.random(),0))
# ---- 工地上的人、料、篝火。street：每一段工程，人走在离岸多远的几条道上 ----
def crew(streets_):
    for g,(a0,b0,lo,hi) in {2:(0,17,-74,76),3:(20,37.4,-74,76),4:(40,57.4,-88,88),5:(60,78,-94,94)}.items():
        street=streets_[g]
        for k in range(26 if g<4 else 44):x=R.uniform(lo,hi);walker(x,R.choice(street),R.choice((0,pi))+along(x),R.uniform(7,18),a0+R.uniform(0,2.4),b0+R.uniform(-1.,.8))
        for k in range(9 if g<4 else 16):x=R.uniform(lo,hi);thing('cargo',2,R.choice((0,3,4,5,1)),x,R.choice(street)+R.choice((-1.6,1.6)),R.uniform(-.3,.3),a0+R.uniform(0,3),b0-R.uniform(.4,3))
        for k in range(6):
            x=R.uniform(lo+8,hi-8);v=R.choice(street)+1.5          # 原木堆
            for j in range(7):q=j if j<4 else j-3.5;y=soil(x,v)+.22+(.0 if j<4 else .32);stick((x-3,y,shore(x)+v+q*.36),(x+3,y,shore(x)+v+q*.36),.32,.32,a0+R.uniform(0,2.6),.35,b0-R.uniform(2.6,6),0)
        for k in range(6 if g<4 else 11):
            x=lo+6+(hi-lo-12)*(k+R.uniform(.2,.8))/(6 if g<4 else 11);v=R.choice(street)+R.choice((-1.9,1.9)) if g>2 else R.uniform(4.2,9.4)
            lamps.append((x,soil(x,v)+.25,shore(x)+v,R.uniform(.75,1.05),a0+10.+R.uniform(0,1.2),a0+17.4+R.uniform(0,.8),R.random(),1))
            for q in range(4):b=q*pi/4+R.uniform(-.2,.2);stick((x-cos(b)*.7,soil(x,v)+.12,shore(x)+v-sin(b)*.7),(x+cos(b)*.7,soil(x,v)+.3,shore(x)+v+sin(b)*.7),.14,.14,a0+9.2,.4,a0+18.4,0)
def track(pts,stops):
    """闭合航线，512 格。pts：(x,v) 依次经过；stops：到第几个点停几份。速度两头慢中间快"""
    P=np.array(pts,float);n=len(P);t=np.linspace(0,n,4096,endpoint=False);i=t.astype(int);f=(t-i)[:,None];g=lambda k:P[(i+k)%n]
    c=.5*(2*g(0)+(g(1)-g(-1))*f+(2*g(-1)-5*g(0)+4*g(1)-g(2))*f*f+(3*g(0)-g(-1)-3*g(1)+g(2))*f**3)
    seg=np.r_[0,np.cumsum(np.hypot(*np.diff(np.r_[c,c[:1]],axis=0).T))];L=seg[-1];at=lambda k:seg[round(k/n*4096)%4096]
    keys=[];stop=sorted(stops);total=sum(stops.values());free=1-total;now=0.;K=[(0.,0.)]
    # 每段从停处到停处，按路长分时间，起步收步放缓
    marks=[at(k) for k in stop]+[L+at(stop[0])];u=[];s0=at(stop[0]);tt=0.;out=[]
    for a,k in enumerate(stop):
        d=marks[a+1]-marks[a];out.append((tt,stops[k],marks[a],0));tt+=stops[k];out.append((tt,free*d/L,marks[a],d));tt+=free*d/L
    res=[]
    for q in np.arange(512)/512:
        for t0,dt,s1,d in out:
            if t0<=q<t0+dt+1e-9:e=(q-t0)/dt if dt else 0;e=e*e*(3-2*e) if d else 0;s=(s1+d*e)%L;v=d*6*((q-t0)/dt)*(1-(q-t0)/dt)/dt if d else 0;break
        k=np.searchsorted(seg,s,side='right')-1;x,y=c[k%4096];b=c[(k+6)%4096];w=c[(k-6)%4096];h=(b-w)/max(1e-6,hypot(*(b-w)));res.append((x,y,h[0],h[1],v))
    return res
def sail(kind,scale,pts,stops,period,phase,PIER):
    r=track(pts,stops);return kind,scale,period,phase,[(x,shore(PIER)+v,hx*(1+q/period),hv*(1+q/period)) for x,v,hx,hv,q in r]
# ======== 踩实的地面：房前屋后和路，2.2 米一格 ========
def unblock():
    """行人来回走的路上不许有矮树：树冠碰到的往旁边挪，挪不开的拿掉。高树走在底下没事，只让开树干"""
    paths=[(h[0]-cos(h[7])*h[2]/2,h[1]-sin(h[7])*h[2]/2,h[0]+cos(h[7])*h[2]/2,h[1]+sin(h[7])*h[2]/2,w[0],w[3]) for h,w in zip(homes,when) if w[2]==FOLK and h[2]>.5]
    def off(x,z,t0):                                       # 离得最近的那条路有多远、往哪边让
        best=(1e9,0,0)
        for x0,z0,x1,z1,a,b in paths:
            if b<t0:continue
            d=(x1-x0)**2+(z1-z0)**2;k=max(0,min(1,((x-x0)*(x1-x0)+(z-z0)*(z1-z0))/d));dx,dz=x-x0-k*(x1-x0),z-z0-k*(z1-z0);best=min(best,(hypot(dx,dz),dx,dz))
        return best
    moved=gone=0;out=[]
    for t in trees:
        x,z,y,h=t[:4];need=.4+(.38*t[8]*h if h<6.2 else .10*h);t0=t[11];d,dx,dz=off(x,z,t0)
        if d>=need:out.append(t);continue
        for far in(1.,1.4,-1.,-1.4):
            u=hypot(dx,dz) or 1.;X,Z=x+dx/u*(far*need-(d if far>0 else -d)),z+dz/u*(far*need-(d if far>0 else -d));V=Z-shore(X)
            if off(X,Z,t0)[0]>=need-.01 and not clash(X,V,1.6,1.6,0) and not any(near(L,X,V)<L[4]/2+.5 for L in lanes):out.append((X,Z,soil(X,V),*t[3:]));moved+=1;break
        else:gone+=1
    trees[:]=out;print('挡路的树：挪开',moved,'拿掉',gone)
def finish(boats,FX,FV):
    unblock()
    FY=soil(FX,FV)
    STEP=2.2;gx=np.arange(-120,120.1,STEP);gv=np.arange(2.6,121,STEP);X,V=np.meshgrid(gx,gv,indexing='ij');sh=np.vectorize(shore);SX=sh(X);Y=np.array([[soil(x,v) for v in gv] for x in gx]);Z=SX+V;soils=[]
    soft=lambda d,w:np.clip(1-d/w,0,1)
    bare=1. if BEACH is None else np.clip((V-np.vectorize(BEACH)(X))/4.5,0,1)         # BEACH(x)：沙滩留到离岸多远，那儿铺白沙，不铺草和土
    covered=np.zeros(X.shape);was=[np.zeros(X.shape) for _ in range(3)];marks_=[]         # was：上一段工程完了以后，地面铺没铺、踩得多实、离墙多近
    for g,(lo,hi) in enumerate(((-9,0),(0,20),(20,40),(40,60),(60,90))):              # 一段工程一层，各长各的
        fade=np.zeros(X.shape);near=np.zeros(X.shape);tread=np.zeros(X.shape);born=np.full(X.shape,1e6)
        def lay(f,t,t0):
            nonlocal fade,tread,born
            born=np.where(f>.02,np.minimum(born,t0+2.5*(1-f)),born);fade=np.maximum(fade,f);tread=np.maximum(tread,t)
        for x,v,w,d,a,t0,dur,skirt in rects:
            if lo<=t0<hi:
                dx,dz=X-x,SX+V-shore(x)-v;u,q=dx*cos(a)+dz*sin(a),dz*cos(a)-dx*sin(a);f=soft(np.hypot(np.maximum(np.abs(u)-w/2-1.1,0),np.maximum(np.abs(q)-d/2-1.1,0)),5.2);lay(f,.28*np.clip(f*1.3-.2,0,1),t0);near=np.maximum(near,np.clip(1-np.hypot(np.maximum(np.abs(u)-w/2,0),np.maximum(np.abs(q)-d/2,0))/2.6,0,1) if skirt>0 else 0)      # 墙根底下背光
        for x0,v0,x1,v1,w,t0,dur in lanes:
            if lo<=t0<hi:
                d2=(x1-x0)**2+(v1-v0)**2;k=np.clip(((X-x0)*(x1-x0)+(V-v0)*(v1-v0))/d2,0,1);d=np.hypot(X-x0-k*(x1-x0),V-v0-k*(v1-v0));lay(soft(np.maximum(d-w/2+.3,0),3.2),soft(np.maximum(d-w/2+.9,0),1.7),t0+dur*k)
        if g:                                                        # 城里没踩实的空地铺成草，不露底下的山石
            trod=np.maximum(covered,fade);wide,deep=((84,30),(88,46),(100,84),(108,116))[g-1];lay(np.clip((wide-np.abs(X))/7,0,1)*np.clip((deep-V)/7,0,1)*.80*np.clip((.62-trod)/.2,0,1),0.,lo+3+4*np.clip(V/deep,0,1))
        covered=np.maximum(covered,fade)
        # 一段工程一张地面，每个点从上一段的样子变到这一段的样子，不叠两层；踩实的程度往外晕开，草才稀得下去
        top=np.clip((fade-.3)/.4,0,1);now=[np.maximum(was[0],fade),gaussian_filter(was[1]*(1-top)+tread*top,.9),was[2]*(1-top)+near*top]
        if BEACH is not None and g:sand=(1-bare)*np.clip((wide+16-np.abs(X))/9,0,1);now=[np.maximum(now[0],sand),now[1]*(1-sand)+sand,np.where(sand>0,np.maximum(0,now[2])*(1-sand)-sand,now[2])]                   # near 记成负的就是沙
        at=len(soils)
        for i in range(len(gx)-1):
            for j in range(len(gv)-1):
                c=((i,j),(i+1,j),(i+1,j+1),(i,j+1))
                if max(now[0][p] for p in c)<=.02:continue
                t=min(born[p] for p in c)
                for p in(c[0],c[1],c[2],c[0],c[2],c[3]):soils.append((X[p],Y[p]+.085,Z[p],now[0][p],now[1][p],min(born[p],t+2),now[2][p],was[0][p],was[1][p],was[2][p]))
        marks_+=[at,len(soils)-at];was=now
    table,index,points,nt,ni=kit.bake()
    blob=struct.pack('<16I',len(homes),len(sticks),len(boats),len(soils),nt,ni,len(points)//24,len(lamps),len(trees),SITE,CARDS,round(DRY*100),len(signs),*[0]*3)
    for h in homes:blob+=struct.pack('<8f4I',*h)
    blob+=np.array(when,'<f4').tobytes()+np.array(sticks,'<f4').tobytes()
    for kind,scale,period,phase,r in boats:blob+=struct.pack('<4f',kind,scale,period,phase)
    for b in boats:blob+=np.array(b[4],'<f4').tobytes()
    blob+=np.array(soils,'<f4').tobytes()+table+index+points+np.array(lamps,'<f4').tobytes()+np.array(trees,'<f4').tobytes()+struct.pack('<4f',FX,FY,shore(FX)+FV,-5.2)+struct.pack('<10I',*marks_)+np.array(signs,'<f4').tobytes()
    assert len(homes)<1<<14
    boxed(NAME,blob);print(NAME,'房和物',len(homes),'杆板石',len(sticks),'船',len(boats),'地面角',len(soils),'灯火',len(lamps),'树',len(trees),len(blob)//1024,'KB')
