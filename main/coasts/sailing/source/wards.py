"""四座专属场景（里斯本、休达、塞维利亚、泉州）的民居换成构件房。
从场景网格里认出普通民居，连同影子、倒影里的那一份抽掉；地标、码头、广场原样不动。
里斯本按原位一换一，构图不变；其余三座照 streets.py 排成街。场景的一个单位约合 1.8 米。"""
from math import sin,cos,pi,hypot,atan2,remainder
from pathlib import Path
import csv,struct
import numpy as np
from scipy.ndimage import binary_dilation,map_coordinates
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
import streets
K=.56                                   # 构件房的 1 米在场景里是几个单位
Z0=90.                                  # 场景里这条线当作构件房坐标的 z=0
SOLID=(20,21,22,23,24,27,32,33,34,39)
GROUP={12:'slope',13:'harbour',55:'east'}
def pieces(v,tri):
    """按坐标重合把三角形分成一件一件，返回每个三角形的件号"""
    ids=np.unique(tri);_,same=np.unique(np.rint(v['xyz'][ids]*20).astype(np.int64),axis=0,return_inverse=True);same=same.ravel()
    at=np.zeros(len(v),np.int64);at[ids]=same;a=at[tri];n=same.max()+1
    return connected_components(coo_matrix((np.ones(2*len(a)),(np.r_[a[:,0],a[:,1]],np.r_[a[:,1],a[:,2]])),shape=(n,n)),directed=False)[1][a[:,0]]
def bounds(v,tri,lab):
    n=lab.max()+1;lo=np.full((n,3),1e9);hi=-lo
    for j in range(3):np.minimum.at(lo,lab,v['xyz'][tri[:,j]]);np.maximum.at(hi,lab,v['xyz'][tri[:,j]])
    return lo,hi
class Ward:
    def __init__(s,port,v,lists,tide):
        """lists：{'cape','casters','mirror','trees'} → 三角表"""
        s.port,s.v,s.lists=port,v,lists
        s.D=tide[:,:,0].astype('f');s.H=tide[:,:,1].astype('f')
        inland=s.D<=0;first=np.argmax(inland,0)/2.;x=(np.arange(2048)+.5)/2-512
        s.bank=lambda u:float(np.interp(u,x,first))
        s.at=lambda u,w:float(map_coordinates(s.H,[[w*2],[(u+512)*2]],order=1,mode='nearest')[0])
        # 正面看，城下是港口自己的地面；镜头一转开，整片换成世界地形（land.metal.inc 里 town 那段），往山里每走 1 高出 .067。
        # 房子和街按两层里高的那层站，墙脚往下埋得深，正面看也不悬空。里斯本是定稿，不动
        def seen(u,w):return max(s.at(u,w),.89+.067*max(0.,w-160))
        s.floor=s.at if port==11 else seen
    def find(s):
        """民居：带门窗的墙、占地不大的一件；贴着它的屋顶、窗台、烟囱也算它的"""
        v=s.v;mat=v['d'][:,3];tri=np.concatenate([s.lists[k] for k in ('cape','casters','mirror')])
        tri=np.unique(tri[np.isin(mat[tri[:,0]],SOLID)],axis=0);lab=pieces(v,tri);lo,hi=bounds(v,tri,lab);size=hi-lo
        front=np.isin(mat[tri[:,0]],(20,));has=np.zeros(len(lo),bool);has[lab[front]]=True
        wide=np.maximum(size[:,0],size[:,2]);home=has&(wide<13)&(size[:,1]<13.5)&(lo[:,2]>s.bank(0)-60)
        s.lots=[];s.paint=[]                             # paint：原来那面墙的颜色
        first=tri[front&home[lab]];flab=lab[front&home[lab]]
        order=np.argsort(flab,kind='stable');first,flab=first[order],flab[order]
        for g in np.split(np.arange(len(first)),np.flatnonzero(np.diff(flab))+1):
            k=np.unique(first[g]);p=v['xyz'][k];n=v['n'][k]
            t=np.array([remainder(a,2*pi) for a in n[:,2]]);seaward=np.abs(t)<.8
            r=float(np.median(t[seaward])) if seaward.any() else 0.
            c,q=cos(r),sin(r);u=p[:,0]*c+p[:,2]*q;w=p[:,2]*c-p[:,0]*q
            U,W=(u.min()+u.max())/2,(w.min()+w.max())/2
            floors=int(np.clip(round(float((n[:,1]%64).max()-8)),1,4))
            s.lots.append((U*c-W*q,W*c+U*q,u.max()-u.min(),w.max()-w.min(),r,float(p[:,1].max()),floors))
            s.paint.append(np.percentile(v['d'][k,:3].astype('f'),85,0))
        # 里斯本河边几座商馆，墙身是普通盒子，外面挂着几百片柱廊、招牌、栏杆：那是地标，留下
        if s.port==11:
            full=s.lists['cape'];c=v['xyz'][full[np.isin(mat[full[:,0]],SOLID+(30,37,45,46,53,54,57,58,59))]].mean(1);keep=[]
            for x,z,W,E,r,top,f in s.lots:
                X,Z=c[:,0]-x,c[:,2]-z;k,q=cos(r),sin(r);keep.append(((abs(X*k+Z*q)<W/2+.6)&(abs(Z*k-X*q)<E/2+1.6)&(c[:,1]<top+4)).sum()>420)
            home[np.unique(flab)[keep]]=False;s.lots,s.paint=([x for x,k in zip(l,keep) if not k] for l in (s.lots,s.paint))
        L=np.array(s.lots);mid=(lo+hi)/2;gone=home.copy()
        small=~home&(wide<13)
        for j in np.flatnonzero(small):
            d=L[(abs(L[:,0]-mid[j,0])<9)&(abs(L[:,1]-mid[j,2])<9)]
            if not len(d):continue
            x=mid[j,0]-d[:,0];z=mid[j,2]-d[:,1];c,q=np.cos(d[:,4]),np.sin(d[:,4])
            if ((abs(x*c+z*q)<d[:,2]/2+.75)&(abs(z*c-x*q)<d[:,3]/2+.95)&(lo[j,1]<d[:,5]+3.2)).any():gone[j]=True
        s.dead=np.zeros(len(v),bool);s.dead[np.unique(tri[gone[lab]])]=True
        s.dead[np.unique(tri[~gone[lab]])]=False
        for k in ('cape','casters','mirror'):
            t=s.lists[k];s.lists[k]=np.where(s.dead[t].all(1)[:,None],-1,t)          # -1：这一条作废，分块表靠它数数
        s.rest=tri[~gone[lab]]
        return len(s.lots)
    def blocked(s,shape,ox):
        """剩下的地标、货摊、台阶占的地，画在排街用的格子上"""
        p=s.v['xyz'][s.rest];a=[]
        for i in range(7):
            for j in range(7-i):a.append((p[:,0]*i+p[:,1]*j+p[:,2]*(6-i-j))/6)
        q=np.concatenate(a);high=q[:,1]>map_coordinates(s.H,[q[:,2]*2,(q[:,0]+512)*2],order=1,mode='nearest')+.35;q=q[high]
        m=np.zeros(shape,bool);i=(((q[:,2]-Z0)/K+streets.OZ)/streets.CELL).astype(int);j=((q[:,0]/K+ox)/streets.CELL).astype(int)
        ok=(i>=0)&(i<shape[0])&(j>=0)&(j<shape[1]);m[i[ok],j[ok]]=True
        return binary_dilation(m,iterations=2)
    def settle(s):
        facts=next(r for r in csv.DictReader(open(Path(__file__).with_name('ports1700.tsv')),delimiter='\t') if int(r['id'])==s.port)
        L=np.array(s.lots);shore=lambda x:(s.bank(x*K)-Z0)/K
        depth=[(z-d/2-s.bank(x))/K for x,z,w,d,*_ in s.lots]
        town=streets.Town(s.port,facts,GROUP.get(s.port,'slope'),float(np.percentile(abs(L[:,0]),99))/K,float(np.percentile(depth,99))+8,
            shore,lambda x,z:s.floor(x*K,z*K+Z0)/K,lambda x,z,w,d,a:s.D[min(1023,int((z*K+Z0)*2)),max(0,min(2047,int((x*K+512)*2)))]*1.<-1.2,lambda v:(),[],
            quay_from=max(8.,float(np.percentile(depth,1))),reach=(int(abs(L[:,0]).max()/K)+40,int((L[:,1].max()-Z0)/K)+40),limit=float(L[:,1].max()-Z0)/K+4)
        town.busy|=s.blocked(town.busy.shape,town.ox);town.bare=True
        # 只在原来有民居的地方排：城门前、广场、码头的空地照旧空着
        lot=np.zeros_like(town.busy)
        for x,z,w,d,a,*_ in s.lots:
            e=22 if z-s.bank(x)>24 else 7                  # 城里放宽，连得成片；临水收紧
            at,m=town.cells(x/K,(z-Z0)/K,w/K+e,d/K+e,a);lot[at]|=m
        if s.port!=11:town.busy|=~lot
        if s.port==11:
            rec=streets.recipes[5];r=town.r
            for (x,z,w,d,a,top,f),paint in zip(s.lots,s.paint):
                tone=np.clip(paint*(.80/max(.2,float(paint@np.array([.3,.59,.11])))),0,.96);tone=int(tone[0]*255)<<16|int(tone[1]*255)<<8|int(tone[2]*255)
                foot=s.at(x,z);H=(top-foot)/K
                if min(w,d)<2 or H<1.8:continue
                w,d=w/K,d/K;name,v=('hip',0 if w>=d else 2) if r.random()<.35 else ('eave',r.choice((4,5,6,7)))
                form=(name,v+(name=='hip' and r.random()<.4 and v%2==0));f=max(1,min(4 if name=='eave' else 3,round(H/2.9)))
                town.place(x/K,(z-Z0)/K,w,d,a,5 if r.random()<.86 else 6,rec,True,form,f,tone,None,H,min(w,d)*.5*r.uniform(.42,.56),foot=foot/K+.1)
            town.shade()
        else:town.build()
        s.homes=town.homes;s.town=town
        own=np.zeros_like(town.busy)
        for h in s.homes:at,m=town.cells(h[0],h[1],h[2]+1.2,h[3]+1.2,h[7]);own[at]|=m
        town.busy=own;s.ways=town.ground() if s.port!=11 else []
        # 长在新房子里的树拔掉
        t=s.lists['trees'];lab=pieces(s.v,t);lo,hi=bounds(s.v,t,lab);cx=(lo[:,0]+hi[:,0])/2;cz=(lo[:,2]+hi[:,2])/2
        i=np.clip(((cz-Z0)/K+streets.OZ)/streets.CELL,0,town.busy.shape[0]-1).astype(int);j=np.clip((cx/K+town.ox)/streets.CELL,0,town.busy.shape[1]-1).astype(int)
        cut=own[i,j] if s.port!=11 else np.zeros(len(lo),bool)
        s.lists['trees']=np.where(cut[lab][:,None],-1,t);return len(s.homes),int(cut.sum())
    def shells(s,dtype):
        """影子和倒影用的简化房形：四面墙加两坡顶"""
        pts,tri=[],[]
        def quad(p,n,c,k):
            j=len(pts);pts.extend((q,n,(*c,k)) for q in p);tri.extend((j,j+i-1,j+i) for i in range(2,len(p)))
        rgb=lambda c:tuple((c>>b&255)/255 for b in (16,8,0))
        for x,z,w,d,foot,H,R,a,wall,roof,*_ in s.homes:
            c,q=cos(a),sin(a);P=lambda u,y,t:((x+c*u-q*t)*K,(foot+y)*K,(z+q*u+c*t)*K+Z0);N=lambda u,y,t:(c*u-q*t,y,q*u+c*t)
            W,E=w/2,d/2
            for u0,t0,u1,t1,n in ((-W,-E,W,-E,(0,0,-1)),(W,-E,W,E,(1,0,0)),(W,E,-W,E,(0,0,1)),(-W,E,-W,-E,(-1,0,0))):quad([P(u0,-1.5,t0),P(u0,H,t0),P(u1,H,t1),P(u1,-1.5,t1)],N(*n),rgb(wall),23)
            if R<1.:quad([P(-W,H,-E),P(-W,H,E),P(W,H,E),P(W,H,-E)],(0,1,0),rgb(roof),24);continue
            for t in (-1,1):
                l=hypot(R,E);quad([P(-W,H,t*E),P(-W,H+R,0),P(W,H+R,0),P(W,H,t*E)][::1 if t<0 else -1],N(0,E/l,t*R/l),rgb(roof),24)
            for u in (-W,W):quad([P(u,H,-E),P(u,H+R,0),P(u,H,E)],N(1 if u>0 else -1,0,0),rgb(wall),23)
        return np.array(pts,dtype=dtype),np.array(tri,'<u4')
