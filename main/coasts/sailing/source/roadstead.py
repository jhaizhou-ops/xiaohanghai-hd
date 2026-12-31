"""港里停着哪些船、哪些船在走。坐标是港口本地的：u 沿岸，v 朝陆地，0 点是玩家的锚地。
先照 calls.py 排好每港一两条进出港的大船和接它的小船（航线、班次一条不动，只把船换成当地的），
再排三种差事：驳船在码头和锚着的商船之间运货，渔船去渔场下网再回来，渡船沿岸两个码头来回；
最后把剩下的水面停满：大船贴着码头，小船三两条并排或头朝岸。
四座专属场景（里斯本、休达、塞维利亚、泉州）的城是按约六成比例做的，船也跟着小，水面和码头线从场景自己的海深和网格里量。
每条走动的船把自己扫过的水面整个占下来，别的船不进去，所以谁也不会穿谁；码头、陆地、玩家的航道同样占着。
炮台的位置是定死的（batteries.tsv），船绕着它停、绕着它走。
traffic.pack：船种数、船数、航线数；每种船从第几条起共几条；每条船 12 个数；礁石让路表；每条航线 512 点。"""
from math import sin,cos,pi,hypot,ceil
from random import Random
from multiprocessing import Pool
import json,struct
import numpy as np
from PIL import Image,ImageDraw
from scipy.ndimage import distance_transform_edt,gaussian_filter1d,map_coordinates,median_filter
import sys;from pathlib import Path;sys.path.insert(0,str(Path(__file__).resolve().parents[1]));import straits
import calls
import buildkit,growth
from harbour_craft import ASSETS,CRAFT,store
COUNT=calls.COUNT
# calls.py 排班次时认的十三种外形（长、宽、舷高），换成当地的船时不超出它
ENVELOPE=[(19.6,5.85,2.12),(13.7,3.86,1.34),(8.2,1.42,.37),(8.8,1.73,.55),(17.1,4.91,1.79),(16.25,4.31,1.54),(8.61,2.24,.69),(10.64,3.31,.91),(12.1,3.58,1.28),(12.7,3.76,1.19),
          (19.6,5.85,2.12),(16.25,4.31,1.54),(17.1,4.91,1.79)]
商,平,艇,驳,渔,单,双,贡,尖,阿,小,独,外,马,棕,福,乌,弁,茶,朝=range(20)
def F(ships,tender,quay,small,lighter,ferry,fisher):return dict(ships=ships,tender=tender,quay=quay,small=small,lighter=lighter,ferry=ferry,fisher=fisher)
北欧=F([商,平],艇,[平,商],[艇,驳,渔,艇],驳,艇,渔);低地=F([商,平],艇,[平,平,商],[驳,艇,渔,驳],驳,艇,平)
地中海=F([双,单,商],艇,[单,双],[艇,小,驳],驳,艇,小);威尼斯=F([双,商],贡,[单,双],[贡,贡,驳,贡],驳,贡,小);土耳其=F([双,单,阿],尖,[双,单],[尖,小,尖,驳],驳,尖,小)
北非=F([双,单],尖,[双,单],[小,尖,小],尖,尖,小);东非=F([阿,阿],独,[阿,小],[独,外,小],独,独,外);阿拉伯=F([阿,阿],独,[阿],[小,独,小],小,独,小)
印度=F([阿,商],独,[阿],[独,小,独],棕,独,小);葡印=F([商,阿],独,[阿,单],[独,小,棕],棕,独,小);南洋=F([马,福],棕,[马],[棕,外,独],棕,棕,外)
中国=F([福,福],乌,[福],[乌,乌,茶],乌,乌,乌);日本=F([弁,弁],茶,[弁],[茶,茶,乌],茶,茶,茶);朝鲜=F([朝,朝],茶,[朝],[茶,乌,茶],茶,茶,茶)
西美=F([商,单],艇,[单,商],[艇,独,驳],驳,独,渔);西非=F([商],独,[单],[独,独],独,独,独)
STYLE={0:北欧,1:北欧,2:低地,3:低地,4:北欧,5:地中海,6:威尼斯,7:土耳其,8:北非,9:东非,10:阿拉伯,11:印度,12:葡印,13:南洋,14:北欧,15:中国,16:日本,17:朝鲜,18:中国,19:西美,20:西非,25:中国}
def also(f,**k):return {**f,**k}
PLACE={11:also(地中海,ships=[商,单,双],quay=[单,双]),12:also(地中海,ships=[双,单],small=[艇,小,尖]),29:西非,35:also(北欧,small=[艇,驳]),44:also(印度,fisher=外,small=[外,独,小]),50:also(南洋,ships=[商,马,福],quay=[马,商],small=[棕,艇,外]),49:also(南洋,ships=[商,福,马],quay=[福,马]),
       58:also(日本,ships=[弁,商,福]),56:also(中国,ships=[商,福]),60:also(中国,ships=[福,弁],small=[茶,乌],tender=茶),74:also(东非,ships=[阿,商]),69:also(葡印,ships=[商,单],quay=[单],lighter=驳,ferry=独),45:also(印度,small=[棕,独,小])}
GRID=2                                                   # 水面图一米两格
W,H,U0,V0=384*GRID,288*GRID,192,176
def rect(u,v,a,h,k):
    c,s=cos(a),sin(a);return [((u+c*x-s*y+U0)*GRID,(v+s*x+c*y+V0)*GRID) for x,y in ((-h,-k),(h,-k),(h,k),(-h,k))]
CITY={11,12,13,55};SMALL=.6                             # 专属场景和那里的船的大小
def battery(i,axis):
    """炮台在港口坐标里的位置和朝向；连四角的棱堡一起，约 46 × 37 米"""
    l=next(l.split('\t') for l in (ASSETS.parent/'source/batteries.tsv').read_text().splitlines()[1:] if int(l.split('\t')[0])==i)
    x,y,ox,oy=map(float,l[2:]);c,q=axis;turn=lambda a,b:(a*c+b*q,a*q-b*c);u,v=turn(x,y);a,b=turn(oy,-ox);return u,v,np.arctan2(b,a),25.,20.5
def survey(i,sea,road,axis):
    """专属场景的水面：城前面取场景自己的海深，再抠掉栈桥、台阶这些踩在水里的东西；远处取世界海图。码头沿岸一段段给出来"""
    root=ASSETS/f'ports/P{i}';D=np.fromfile(root/'tide.bin','<f2').reshape(1024,2048,2)[:,:,0].astype('f')
    v,u=np.mgrid[0:H,0:W]/GRID;u=u-U0+.25;v=v-V0+.25;z=v+104;c,q=axis
    far=96*map_coordinates(sea,[road[1]+(u*q-v*c)/96,road[0]+(u*c+v*q)/96],order=1,mode='grid-wrap')>5
    inside=(z>0)&(z<511);near=np.zeros((H,W),bool);near[inside]=D[(z[inside]*2).astype(int),((u[inside]+512)*2).astype(int)]>0
    wet=np.where((abs(u)<128)&(z>60),near,near&far|(z<=0)&far);im=Image.fromarray(wet.astype('u1'));d=ImageDraw.Draw(im)
    mesh=np.fromfile(root/'cape.p32',np.dtype([('p','<f4',3),('n','<f4',3),('d','<f2',4)]));tri=np.fromfile(root/'cape.idx','<u4').reshape(-1,3);kind=mesh['d'][tri[:,0],3]
    t=mesh['p'][tri[(kind>=20)&(kind<64)]];t=t[(t[:,:,1].min(1)<2.6)&(t[:,:,1].max(1)>-.4)&(t[:,:,2].min(1)<235)&(abs(t[:,0,0])<192)]
    for a in t:d.polygon([((x+U0)*GRID,(w-104+V0)*GRID) for x,_,w in a],outline=0,fill=0)
    # 码头线：每一列最靠岸的那格水，拿中位数抹掉栈桥和台阶
    m=np.asarray(im).astype(bool);x=np.arange(-142,143,.5);last=(V0+84)*GRID
    edge=np.array([last-1-np.argmax(m[:last,int((a+U0)*GRID)][::-1]) for a in x])/GRID-V0+.5;edge=gaussian_filter1d(median_filter(edge,39),3);front=[]
    for a in np.arange(-122,122.1,3.4):
        k=int(round((a+142)*2));lo,hi=max(0,k-5),min(len(x)-1,k+5);t=np.arctan2(edge[hi]-edge[lo],x[hi]-x[lo]);front.append((a-sin(t)*.5,edge[k]+cos(t)*.5,3.4/cos(t)+.1,1.,0,0,0,t,0,0,0,0))
    front=np.array(front,'<f4');front[:,11]=np.array([4],'<u4').view('<f4')[0];return np.asarray(im).astype(bool),front
class Water:
    def __init__(s,i,wet,quays,lanes,fort):
        im=Image.fromarray(wet.astype('u1'));d=ImageDraw.Draw(im)
        for q in quays:d.polygon(rect(q[0],q[1],q[7],q[2]*.5+.05,q[3]*.5),fill=0)
        d.polygon(rect(*fort),fill=0)
        s.shore=distance_transform_edt(np.asarray(im))/GRID                      # 离岸、离码头多远
        lane=np.ones((H,W),bool);u,v=np.rint((np.vstack(([0,0],lanes))+[U0,V0])*GRID).astype(int).T;ok=(u>=0)&(u<W)&(v>=0)&(v<H);lane[v[ok],u[ok]]=0
        s.lane=distance_transform_edt(lane)/GRID;free=np.asarray(im).astype(bool)&(s.lane>=21);free[[0,-1]]=0;free[:,[0,-1]]=0
        s.im=Image.fromarray(free.astype('u1'));s.d=ImageDraw.Draw(s.im)
    def fits(s,u,v,a,h,k):
        n,m=max(3,ceil(h*2)),max(3,ceil(k*2.5));x,y=np.meshgrid(np.linspace(-h,h,n),np.linspace(-k,k,m));c,t=cos(a),sin(a)
        p=((u+c*x-t*y+U0)*GRID).astype(int).ravel();q=((v+t*x+c*y+V0)*GRID).astype(int).ravel()
        return p.min()>=0 and q.min()>=0 and p.max()<W and q.max()<H and np.asarray(s.im)[q,p].all()
    def take(s,u,v,a,h,k,room=.55):s.d.polygon(rect(u,v,a,h+room,k+room),fill=0)
    def swept(s,xy,yaw,h,k):
        """整条航线扫过的水面，一格一格的坐标"""
        im=Image.new('1',(W,H));d=ImageDraw.Draw(im)
        for (u,v),a in zip(xy[::3],yaw[::3]):d.polygon(rect(u,v,a,h,k),fill=1)
        return np.asarray(im)
    def clear(s,path,h,k):
        xy=path[:,:2]
        if (abs(xy[:,0]).max()>U0-h-2) or xy[:,1].min()<-V0+h+2 or xy[:,1].max()>112-h-2:return False
        p=((xy+[U0,V0])*GRID).astype(int)
        if not np.asarray(s.im)[p[:,1],p[:,0]].all():return False                # 先看中线，省得细算
        return not (s.swept(xy,np.arctan2(path[:,3],path[:,2]),h,k)&~np.asarray(s.im).astype(bool)).any()
    def claim(s,path,h,k):
        m=s.swept(path[:,:2],np.arctan2(path[:,3],path[:,2]),h+.9,k+.9);a=np.asarray(s.im).copy();a[m]=0;s.im=Image.fromarray(a);s.d=ImageDraw.Draw(s.im)
def ease(u,ramp=.18):
    """起步、收速各占一段，中间匀速。返回走了几成、此刻多快（相对平均）"""
    v=np.minimum(1,np.minimum(u,1-u)/ramp);w=np.minimum(u,1-u);d=np.where(w<ramp,w*w/(2*ramp),w-ramp/2)/(1-ramp);return np.where(u<.5,d,1-d),v/(1-ramp)
def coast(A,a,S,r,hand,speed,rest):
    """渡船：沿岸从 A 直走 S 到 B，停一会，朝外掉头，从外边回来"""
    e=np.array([cos(a),sin(a)])*hand;n=np.array([sin(a),-cos(a)]);back=S+2*pi*r;t1,t2=max(6,S/speed),max(8,back/speed);T=t1+t2+2*rest;t=np.arange(COUNT)*T/COUNT
    u,v=ease(np.clip((t-rest)/t1,0,1));u2,v2=ease(np.clip((t-2*rest-t1)/t2,0,1),.12);s=np.where(t<2*rest+t1,0,u2*back)
    x=u*S;y=np.zeros(COUNT);th=np.zeros(COUNT)
    turn=np.clip(s/(pi*r),0,1);home=np.clip((s-pi*r)/S,0,1);end=np.clip((s-pi*r-S)/(pi*r),0,1)
    x=x+r*np.sin(turn*pi)-home*S-r*np.sin(end*pi);y=r*(1-np.cos(turn*pi))-r*(1-np.cos(end*pi));th=turn*pi+end*pi
    return np.c_[A+np.outer(x,e)+np.outer(y,n),(np.outer(np.cos(th),e)+np.outer(np.sin(th),n))*(1+np.where(t<2*rest+t1,v*S/t1,v2*back/t2))[:,None]],T
def errand(origin,a,length,r,hand,speed,rest,stay):
    """出去、停一会、再回来。出去和回来各走一边"""
    run=(length+(pi-2)*r)/speed;T=2*run+rest+stay;t=np.arange(COUNT)*T/COUNT;return calls.sample(t,rest,run,stay,length,r,hand,origin,calls.basis(a)).astype('f8'),T
def port(job):
    i,style,row,lots,lanes,wet,wide,size0,fort=job;rng=Random(1700+i*31);U=rng.uniform;f=PLACE.get(i,STYLE[style]);city=i in CITY;Q=SMALL if city else 1.
    quays=lots[lots[:,11].copy().view('<u4')%16==4];front=[q for q in quays if q[3]<=5.8];piers=[q for q in quays if q[3]>5.8]
    tracks,sites=[],[];coarse=wet.reshape(288,GRID,384,GRID).all((1,3)) if city else wet
    if city:
        m=Image.fromarray(coarse.astype('u1'));ImageDraw.Draw(m).polygon([(x/GRID,y/GRID) for x,y in rect(*fort)],fill=0);coarse=np.asarray(m).astype(bool)
    else:wet=np.kron(wet,np.ones((GRID,GRID),bool))
    try:given=calls.arrange(i,row,lots,lanes,coarse,[tuple(x*Q for x in e) for e in ENVELOPE],[],tracks,sites,wide)
    except ValueError:given=[];tracks.clear();sites.clear()                     # 雷利史塔特：炮台和航道夹着，大船班次排不下，别的照排
    water=Water(i,wet,quays,lanes,fort);out=[]
    def add(kind,u,v,a,s,track=0,rate=0,phase=0,outer=False,bound=None):
        # 停着的船，rate 记船上有没有人：大船总有人，小船多半空着
        if not track:rate=1. if CRAFT[kind].L>11 or rng.random()<.35 else 0
        c=CRAFT[kind];w=(c.reach or c.B)*s*.5;shade=U(.86,1.13);out.append((u,v,a,s,phase if track else U(0,2*pi),track,rate,w,-shade if outer else shade,i,kind,bound or c.L*s*.5))
    def go(path,T,kind,s,phase=None):
        c=CRAFT[kind];water.claim(path,c.L*s*.5,(c.reach or c.B)*s*.5);tracks.append(path.astype('<f4'));xy=path[:,:2];m=(xy.min(0)+xy.max(0))/2
        add(kind,*m,0,s,len(tracks),1/T,rng.random(),False,float(np.linalg.norm(xy-m,axis=1).max()+.6*c.L*s+1))
    # 进出港的大船和接它的小船：班次照旧，船换成当地的，不超出原来占的水面
    for n,b in enumerate(given):
        path=np.asarray(tracks[b[5]-1]);kind=f['tender'] if n%2 else f['ships'][n//2%len(f['ships'])];c=CRAFT[kind];L,B=(x*Q for x in ENVELOPE[b[10]][:2]);s=min(1.12*Q,L*b[3]/c.L,B*b[3]*1.06/c.B)
        water.claim(path,c.L*s*.5,c.B*s*.5);out.append((*b[:3],s,b[4],b[5],b[6],c.B*s*.5,b[8],i,kind,b[11]))
    big=size0;size=2 if city else 3 if big>520 else 2 if big>330 else 1 if big>190 else 0
    walls=sorted(front,key=lambda q:abs(q[0]));normal=lambda q:np.array([sin(q[7]),-cos(q[7])]);along=lambda q:np.array([cos(q[7]),sin(q[7])])
    done=[]
    def near(p,r):return any(hypot(p[0]-x,p[1]-y)<r for x,y in done)
    def lighter():
        """货船锚在外头，驳船贴着码头装满了划过去，靠上船舷卸了再回来"""
        k,t=f['lighter'],f['ships'][rng.randrange(len(f['ships']))];c,g=CRAFT[k],CRAFT[t];s,z=Q*U(.9,1.),Q*U(.92,1.08)
        for q in rng.sample(front,len(front) if city else min(26,len(front))):
            o=np.array(q[:2])+normal(q)*(q[3]*.5+c.B*s*.5+1.)
            if near(o,30*Q):continue
            for a in (q[7],q[7]+.25,q[7]-.25,q[7]+.5,q[7]-.5):
                for length in (66,52,40,30) if not city else (48,38,30,23,18):
                    r=c.L*s*1.25;path,T=errand(o,a,length,r,rng.choice((-1,1)),2.1*Q**.5,U(9,15),U(11,18));ship=o+calls.basis(a)[1]*(length+(c.B*s+g.B*z)*.5+1.)
                    if not water.fits(*ship,a,g.L*z*.56,g.B*z*.5+.4) or not water.clear(path,c.L*s*.5,c.B*s*.5):continue
                    water.take(*ship,a,g.L*z*.53,g.B*z*.5);go(path,T,k,s);add(t,*ship,a+pi*rng.randrange(2),z,outer=True);done.append(o);return True
    def fisher():
        k=f['fisher'];c=CRAFT[k];w=c.reach or c.B;s=Q*U(.92,1.04)
        for q in rng.sample(front,len(front) if city else min(26,len(front))):
            o=np.array(q[:2])+normal(q)*(q[3]*.5+w*s*.5+1.)
            if near(o,26*Q):continue
            for a in (q[7]+U(-.7,.7) for _ in range(6)):
                for length in (96,74,55,40) if not city else (80,60,44,32,24):
                    path,T=errand(o,a,length,c.L*s*1.25,rng.choice((-1,1)),(2. if c.oars else 3.1)*Q**.5,U(14,24),U(24,40))
                    if water.clear(path,c.L*s*.5,w*s*.5):go(path,T,k,s);done.append(o);return True
    def ferry():
        k=f['ferry'];c=CRAFT[k];s=Q*U(.94,1.04)
        for q in rng.sample(front,min(30,len(front))):
            for S in (x*(1+Q)/2 for x in (U(38,56),U(26,36),U(16,24))):
                r=c.L*s*U(.78,.95);way=rng.choice((-1,1));o=np.array(q[:2])+normal(q)*(q[3]*.5+c.B*s*.5+1.3)-along(q)*S*.5*way
                if near(o,24*Q):continue
                path,T=coast(o,q[7],S,r,way,2.*Q**.5,U(6,11))
                if water.clear(path,c.L*s*.5,c.B*s*.5):go(path,T,k,s);done.append(o);return True
    plan=[lighter,ferry] if size==0 else [lighter,fisher,ferry] if size==1 else [lighter,fisher,ferry,lighter] if size==2 else [lighter,fisher,ferry,lighter,fisher]
    done_=''
    for job_ in plan:
        if job_():done_+=job_.__name__[0]
        elif job_ is not ferry and ferry():done_+='F'
    # 泉州、雷利史塔特：航道和大船班次（或隔壁的炮台）把水面切成窄条，上面几种走法一件也排不下。小船掉头本来就紧，按紧的再排一轮：
    # 驳船贴岸来回，渔船不靠码头，就在空着的水面上兜圈下网，里头一条、外海两条
    def tight(name,starts,most,sizes,speed,rest,apart):
        k=f[name];c=CRAFT[k];s=Q*U(.9,1.);w=(c.reach or c.B)*s*.5;r=c.L*s*.62
        for o,a in starts:
            if most<=0:return
            if near(o,apart):continue
            for size_ in sizes:
                path,T=errand(np.array(o),a+U(-.5,.5),size_,r*U(1,1.6),rng.choice((-1,1)),speed*Q**.5,U(*rest),U(*rest))
                if water.clear(path,c.L*s*.5,w):go(path,T,k,s);done.append(np.array(o));most-=1;break
    if (city or i==88) and not done_:
        w=CRAFT[f['lighter']].B*Q*.5+1.;tight('lighter',[(np.array(q[:2])+normal(q)*(q[3]*.5+w),q[7]+t) for q in rng.sample(front,len(front)) for t in (-1.1,1.1,-.7,.7,0)],2,(34,26,20,15,12),1.7,(8,15),24)
        sea=lambda lo,hi:[((U(-150,60 if city else 150),U(lo,hi)),U(0,2*pi)) for _ in range(400)]
        tight('fisher',sea(-12,50),1,(36,28,22,17),1.8,(14,28),24);tight('fisher',sea(-150,-60),2,(60,46,36),1.9,(18,34),40);done_='t'*len(done)
    # 锚在外面等货的大船
    z,x=np.mgrid[-168:30:5.,-182:183:5.];p=np.c_[x.ravel(),z.ravel()];g=((p+[U0,V0])*GRID).astype(int);r=np.hypot(*p.T)
    p=p[(water.shore[g[:,1],g[:,0]]>16)&(water.lane[g[:,1],g[:,0]]>31)&(r>62)];rng_=np.random.default_rng(i+90);rng_.shuffle(p)
    want=(1,2,4,7)[size]
    for u,v in p[:900]:
        if not want:break
        k=rng.choice(f['ships']);c=CRAFT[k];s=Q*U(.95,1.14);a=U(-.5,.5)+pi*rng.randrange(2);u+=U(-2,2);v+=U(-2,2)
        if any(b[8]<0 and not b[5] and hypot(u-b[0],v-b[1])<30 for b in out):continue
        if water.fits(u,v,a,c.L*s*.62,c.B*s*.5+2):water.take(u,v,a,c.L*s*.56,c.B*s*.5,2);add(k,u,v,a,s,outer=True);want-=1
    # 靠码头的：先大船后小船
    def lie(kind,q,off,shift,a,s,gap=.45):
        c=CRAFT[kind];w=(c.reach or c.B)*s*.5;h=c.L*s*.5;side=abs(sin(a-q[7]))*h+abs(cos(a-q[7]))*w
        u,v=np.array(q[:2])+normal(q)*(q[3]*.5+off+side+gap)+along(q)*shift
        if not water.fits(u,v,a,h+.15,w+.1):return 0
        water.take(u,v,a,h,w);add(kind,u,v,a,s);return 2*side+gap
    want=(1,2,4,7)[size]
    for q in rng.sample(front,len(front)):
        if not want:break
        if abs(q[0])<17:continue                                                 # 锚地正对的一段不放高桅杆，挡城
        if lie(rng.choice(f['quay']),q,0,U(-1,1),q[7]+pi*rng.randrange(2),Q*U(.88,1.)):want-=1
    for q in piers:                                                              # 突堤两侧
        for s in (-1,1):
            if rng.random()<.25:continue
            k=rng.choice(f['small']);c=CRAFT[k];w=(c.reach or c.B)*.5;u,v=np.array(q[:2])+along(q)*s*(q[2]*.5+w+.4)+normal(q)*max(0,q[3]*.5-c.L*.5)
            if water.fits(u,v,q[7]+pi/2,c.L*.5,w):water.take(u,v,q[7]+pi/2,c.L*.5,w);add(k,u,v,q[7]+pi/2+pi*rng.randrange(2),1.)
    want=min(40-len(out),(5,8,13,19)[size])
    for q in rng.sample(front,len(front)):
        if want<=0:break
        k=rng.choice(f['small']);c=CRAFT[k];w=(c.reach or c.B);way=rng.random()
        if way<.45:                                                              # 顺着码头，有时外面再并一条
            d=lie(k,q,0,U(-1,1),q[7]+pi*rng.randrange(2)+U(-.05,.05),Q*U(.92,1.04));want-=d>0
            if d and want>0 and rng.random()<.5:want-=lie(rng.choice(f['small']),q,d,U(-1.5,1.5),q[7]+pi*rng.randrange(2)+U(-.09,.09),Q*U(.92,1.04))>0
        else:                                                                    # 头朝岸，两三条一排
            for j in range(min(want,rng.choice((1,2,3)))):
                want-=lie(k if rng.random()<.6 else rng.choice(f['small']),q,0,j*(max(2.2,w)+.75)*Q,q[7]+pi/2+U(-.16,.16),Q*U(.92,1.04))>0
    return i,out[:40],tracks,sites,done_
PIER={buildkit.INDEX['jetty',n,1,v]:n for n in buildkit.BAYS['jetty'] for v in (0,1)}
def openwater(i,idx):
    """水面图里空着的港，拿世界海深现算：够 1.5 深、在岸线外头。和别的港早年测的那份比，从不把陆地算成水"""
    c,q,f,k,span,_,_,_,_,_,bend,shift=idx[i];v,u=np.mgrid[0:288,0:384];u=u-191.5;v=v-175.5;m=np.clip(1-abs(u-shift)/(.51*span),0,1);r=(ASSETS/'ports.tsv').read_text().splitlines()[i].split('\t')
    sea=straits.opened().astype('f');deep=96*map_coordinates(sea,[float(r[6])+(u*q-v*c)/96,float(r[5])+(u*c+v*q)/96],order=1,mode='grid-wrap')
    if i==84:deep=np.where((abs(u)<.66*span)&(v>f-14),9,deep)      # 泗水的码头在凹进去的那一段里，画的是水，世界海图上还是岸
    return (deep>1.5)&(v<f+k*np.minimum(abs(u),span)**2+bend*m*m*(3-2*m))
def bake():
    idx=np.fromfile(ASSETS/'districts.idx','<f4').reshape(-1,12);blocks=np.fromfile(ASSETS/'districts.bin','<f4').reshape(-1,12)
    paths=np.fromfile(ASSETS.parent/'build/fairways.bin','f').reshape(-1,3);wet=np.load(ASSETS/'berth-water.npz')['wet']
    style={int(l.split('\t')[0]):int(l.split('\t')[2]) for l in (ASSETS.parent/'source/ports1700.tsv').read_text().splitlines()[1:]}
    wet=wet.copy();wet[88]=openwater(88,idx);wet[84]=openwater(84,idx)      # 那份水面图是早年测的：当时没给雷利史塔特留水；泗水后来挪了泊位
    wings=np.fromfile(ASSETS/'district-wings.bin','<f4').reshape(-1,4);sizes=np.fromfile(ASSETS/'district-size.bin','<u4')
    jobs=[(int(i),style[int(i)],idx[i],blocks[int(idx[i,8]):int(idx[i,8]+idx[i,9])],paths[paths[:,0]==i,1:],wet[i],bool(wings[i,0]),int(sizes[i])) for i in np.flatnonzero(idx[:97,9])]
    # districts.idx 里的起点已经切到各港自己的那段，calls 再按行首取一次，行首改成 0
    for j in jobs:j[2][8]=0
    ports=[l.split('\t') for l in (ASSETS/'ports.tsv').read_text().splitlines()];sea=np.fromfile(ASSETS/'world.bin','<f2').reshape(1250,2500,2)[:,:,0].astype('f')
    for i in sorted(CITY):
        a=float(ports[i][7])*pi/180;axis=cos(a),sin(a);mask,front=survey(i,sea,(float(ports[i][5]),float(ports[i][6])),axis)
        jobs.append((i,style[i],np.array([*axis,0,0,0,0,0,0,0,len(front),0,0],'f'),front,paths[paths[:,0]==i,1:],mask,True,len(front)))
    jobs=[(*j,battery(j[0],j[2][:2])) for j in sorted(jobs,key=lambda j:j[0])]
    # 会长大的城，工地和小镇各有自己的一份船：荒滩没船，成城就用正本。港号写成正本以后的条目号
    grown=[];cast=np.zeros((1,12),'<f4');cast[0,11:12]=np.array([4],'<u4').view('<f4')
    for v,(c,s) in enumerate(growth.STAGES,growth.SITES):
        if s not in (1,2):continue
        lots=blocks[int(idx[v,8]):int(idx[v,8]+idx[v,9])];tag=lots[:,11].copy().view('<u4');mod=lots[:,10].copy().view('<u4')>>22
        if s==1:                                          # 栈桥当突堤用：台面往海里伸 4n 米
            piers=[]
            for q,t,m in zip(lots,tag,mod):
                n=PIER.get(int(m)) if t&0x340000==0x340000 else None
                if n:e=cast[0].copy();e[:4]=q[0]+sin(q[7])*2*n,q[1]-cos(q[7])*2*n,2.8,4.*n;e[7]=q[7];piers.append(e)
            lots=np.array(piers,'<f4')
        row=idx[v].copy();row[8]=0;row[9]=len(lots);j=next(j for j in jobs if j[0]==c);grown.append((v,(c,j[1],row,lots,*j[4:6],False,60 if s==1 else 200,j[8])))
    boats=[];tracks=[];report=[]
    with Pool(6) as pool:
        for at,(i,out,own,sites,duty) in zip([j[0] for j in jobs]+[v for v,_ in grown],pool.imap(port,jobs+[j for _,j in grown])):
            print(at,len(out),len(own),duty,end=' | ');out=[(*b[:9],at,*b[10:]) for b in out]
            base=len(tracks);tracks.extend(own);boats.extend([(*b[:5],b[5]+base if b[5] else 0,*b[6:]) for b in out])
            for s in sites:report.append({**s,'ship':s['ship']+base,'tender':s['tender']+base})
    (ASSETS.parent/'build/services.json').write_text(json.dumps(report,indent=2))
    boats.sort(key=lambda b:(b[10],b[9],b[0]));kinds=[b[10] for b in boats]
    room=calls.rock_room([(*b[:9],growth.entry(b[9])[0],*b[10:]) for b in boats],tracks,[(c.L,c.reach or c.B,c.H) for c in CRAFT])
    # 位置收到 1/256 米、方向收到 1/2048，看不出来，压得小一半
    way=np.array(tracks);way[:,:,:2]=np.rint(way[:,:,:2]*256)/256;way[:,:,2:]=np.rint(way[:,:,2:]*2048)/2048
    data=struct.pack('<3I',len(CRAFT),len(boats),len(tracks))+np.array([(kinds.index(k) if k in kinds else 0,kinds.count(k)) for k in range(len(CRAFT))],'<u4').tobytes()+np.array(boats,'<f4').tobytes()+room+way.astype('<f4').tobytes()
    store('traffic.pack',data)
    print(len(boats),'条船',len(tracks),'条在走')
if __name__=='__main__':bake()
