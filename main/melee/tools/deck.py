"""甲板各层整理成播放器用的样子：deck.py 船型 …，从 qa/boarding/solo/fray/decks/long/ 取，写进 melee/deck/。
原画按单挑的镜头裁过顶，桅杆、支索到画面上沿就没了；镜头退后抬高（全员一对一）会看到更高处。这里把够到顶的几层往上接长：
桅杆和绳索逐根顺着自己的斜度延长，船头船尾的隔墙照最上一行接。每层两张：单挑用原大，全员一对一用小一号的（文件名带 _wide）。都压成箱子。"""
import json,sys
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter
HERE=Path(__file__).resolve().parent;MELEE=HERE.parent;sys.path.insert(0,str(MELEE.parent/'pack'));import box
SRC=MELEE.parent/'qa/boarding/solo/fray/decks/long'
FAR=((8.6,3.6,1600,203),(13.7,5.1,1600,188))                 # 群战最近、最远两个镜头：退后几米、眼高、焦距、地平线在第几行。和 melee/show.mm 的 wide 一致
MARGIN=70                                                    # 船身摇晃、船尾抬起时再多露出来的，屏幕像素
def reach(l):
    """这一层要画到原镜头地平线以上多少（甲板图的像素）。"""
    if l['kind']!='stand':return 204.15+160
    return max(((h+MARGIN)*(1593/l['rate']+back)/f+eye-2.05)*l['rate'] for back,eye,f,h in FAR)
def lines(m):
    """最上面这些行里从头通到尾的直线：回 [顶上在哪一列, 往下每行挪几列, 多粗]。桅杆这种宽的只回一条正中线。"""
    K,W=m.shape;M=np.array(sorted(np.arange(-2.6,2.601,.01),key=abs));best=np.zeros((len(M),W),np.float32);x=np.arange(W)
    for q,s in enumerate(M):
        for r in range(0,K,3):c=np.round(x+s*r).astype(int);best[q]+=m[r,np.clip(c,0,W-1)]*((c>=0)&(c<W))
    best/=len(range(0,K,3));got=[];top=best.max(0);left=m[0:K:3].copy()
    for c in np.argsort(-top,kind='stable'):
        if top[c]<.93:break
        s=M[best[:,c].argmax()];r=np.arange(0,K,3);on=np.array([left[i,np.clip(round(c+s*y),0,W-1)] for i,y in enumerate(r)])
        if on.mean()<.85:continue                            # 这条线上的东西已经归别的线了
        L=R=0
        while c-L-1>=0 and np.mean([left[i,np.clip(round(c+s*y)-L-1,0,W-1)] for i,y in enumerate(r)])>.8:L+=1
        while c+R+1<W and np.mean([left[i,np.clip(round(c+s*y)+R+1,0,W-1)] for i,y in enumerate(r)])>.8:R+=1
        if L+R>30:                                           # 粗的哪个斜率都通得过，改照左右两边的正中定
            mid,wide,x=[],[],c+(R-L)/2
            for y in r:
                k=np.nonzero(~m[y])[0];lo=max(k[k<x],default=-1);hi=min(k[k>x],default=W)
                if not m[y,int(np.clip(round(x),0,W-1))]:break
                mid.append((lo+hi)/2);wide.append(hi-lo-1);x=mid[-1]
            mid,wide=np.array(mid),np.array(wide);k=np.abs(wide-np.median(wide))<.12*np.median(wide)
            if k.sum()>8:s,c=np.polyfit(r[:len(mid)][k],mid[k],1);w=float(np.median(wide));L=R=int(w/2)
        elif L+R<30:                                         # 细绳也照每一行的正中重拟一次，不然接高的地方有个折
            y_=r[:len(r)*2//3];p_=c+(R-L)/2+s*y_;m_=[(lambda k:k.mean()+q-5 if len(k) else np.nan)(np.nonzero(m[y,max(0,int(q)-5):int(q)+6])[0]) for y,q in zip(y_,p_)];m_=np.array(m_);k=np.isfinite(m_)
            near=k&(y_<50);k=near if near.sum()>20 else k            # 斜拉的绳是弯的，照最顶上那截的斜度接
            if k.sum()>8:s,c=np.polyfit(y_[k],m_[k],1);R=L=(L+R)//2
        got.append((c+(R-L)/2,s,L+R+1))
        for i,y in enumerate(r):left[i,max(0,round(c+s*y)-L-5):max(0,round(c+s*y)+R+6)]=0
    return sorted(got)
def grow(a,h):
    """往上接 h 行：每根绳、每根桅杆顺着自己的斜度延长，支索网的横绳照间距补上去。a 是预乘过的 0–1 贴图。没有通到顶的就不接。"""
    K=min(200,a.shape[0]//3);W=a.shape[1];m=a[:K,:,3]>.5;L=lines(m)
    if not L:return None
    o=np.zeros((h,W,4),np.float32);X=np.arange(W)
    def over(r,x0,x1,v):x0,x1=max(0,x0),min(W,x1);v=v[:x1-x0] if x1>x0 else v[:0];o[r,x0:x0+len(v)]=v+o[r,x0:x0+len(v)]*(1-v[:,3:])
    def cut(row,at,half,n):g=at+np.linspace(-half,half,n);return np.stack([np.interp(g,X,row[:,i],0,0) for i in range(4)],1)
    webs=[];g=[L[0]]                                         # 挨着的几根细绳、中间有横绳连着的，是一张支索网
    for q in L[1:]+[(1e9,0,1)]:
        c=g[-1];tie=[r for r in range(2,K-2) if q[0]<1e8 and q[2]<40 and c[2]<40 and q[0]-c[0]<260 and m[r,int(c[0]+c[1]*r):int(q[0]+q[1]*r)].mean()>.8]
        if tie:g.append(q)
        else:webs.append(g);g=[q]
    for g in webs:
        if len(g)<3:continue
        A,B=g[0],g[-1];at=lambda q,y:q[0]+q[1]*y
        def ties(u,v):q=[r for r in range(K) if m[r,max(0,int(at(u,r)+6)):max(1,int(at(v,r)-6))].mean()>.9];return [float(np.mean(z)) for z in np.split(q,np.nonzero(np.diff(q)>3)[0]+1) if len(z)]
        l,r_=ties(g[0],g[1]),ties(g[-2],g[-1])               # 横绳两头各在哪几行：画里的横绳是斜的
        if min(len(l),len(r_))<3:continue
        d=float(np.median(np.diff(l)));tilt=min((q-l[1] for q in r_),key=abs);y=l[0]-d;x0,x1=at(A,l[1]),at(B,l[1]+tilt);n=int(x1-x0);u=np.linspace(0,1,n);thick=[np.stack([a[np.clip(np.round(l[1]+tilt*u+k).astype(int),0,len(a)-1),np.clip(np.round(x0+u*(x1-x0)).astype(int),0,W-1),i] for i in range(4)],1) for k in range(-3,4)]
        while y>-h+8:
            xa,xb=at(A,y),at(B,y+tilt)
            if xb-xa>14:
                X_=np.arange(max(0,int(xa)),min(W,int(xb)));u=(X_-xa)/(xb-xa);R=np.round(h+y+tilt*u).astype(int);e=np.clip((u*(n-1)).round().astype(int),0,n-1)
                for k,v in zip(range(-3,4),thick):q=np.clip(R+k,0,h-1);o[q,X_]=v[e]+o[q,X_]*(1-v[e][:,3:])
            y-=d
    for c,s,w in L:
        s=s if w<250 else 0.;half=w/2+1.5;                   # 船楼那种宽墙竖直往上接
        n=int(round(2*half))+1;from_=[b for b in range(K-4) if m[b,max(0,int(c+s*b-half+3)):max(1,int(c+s*b+half-3))].all() and (w<30 or a[b,[int(np.clip(c+s*b-half-6,0,W-1)),int(np.clip(c+s*b+half+6,0,W-1))],3].max()<.2)]      # 有东西搭在桅杆上的那几行不取，接上去会成一串碎点
        if w>=30 and max(map(len,np.split(from_,np.nonzero(np.diff(from_)>1)[0]+1)))<60:      # 绳子斜压在桅杆上，没有连着六十行干净的：整根里找上下最匀的六十行
            v=np.stack([cut(a[b],c+s*b,half,n)[:,:3] for b in range(max(61,len(a)*2//3))]);b=min(range(len(v)-60),key=lambda b:v[b:b+60].std(0).mean());from_=list(range(b,b+60))
        if w>=250:from_=list(range(min(40,K-4)))                # 船楼：下面几层样子不同，只照最顶上那几行接
        if w<40 and abs(s)>.5:half+=8;n=int(round(2*half))+1    # 斜拉的绳横着量比看上去粗，两边多抄几个像素，不然接上去细一圈
        for r in range(h):
            t=h-r;N=len(from_);b=(t-1)%(2*N);b=from_[b if b<N else 2*N-1-b];x=c-s*t;over(r,int(round(x-half)),int(round(x-half))+n,cut(a[b],c+s*b,half,n))      # 来回照着取，接头看不出来
    return np.vstack([o,a])
def even(im,l,k):
    """近处木板的大块明暗横向抹匀：画里小艇的影子在这里有一道直边，全景把近处接长以后会成一道竖线。"""
    a=np.asarray(im).astype(np.float32)/255;z=1593*2.05/((np.arange(a.shape[0])+.5)/k+l['y']-204.15);g=a[...,:3].mean(-1)+.02
    w=np.clip((11.2-z)/1.6,0,1)[:,None];a[...,:3]*=(1+w*(gaussian_filter(g,(15,1400))/gaussian_filter(g,(15,36))-1))[...,None];return Image.fromarray((a.clip(0,1)*255+.5).astype(np.uint8))
def store(a,out,k=1.):
    """预乘过的 0–1 贴图压成显卡直接用的箱子（ASTC 6×6：单挑近景、群战都和 4×4 逐帧比过，看不出差别，小一半）。k：缩到几成。"""
    h,w=a.shape[:2]
    if k!=1:w,h=round(w*k),round(h*k);a=np.stack([np.asarray(Image.fromarray(a[...,i]).resize((w,h),Image.LANCZOS)) for i in range(4)],2);a=np.clip(a,0,1);a[...,:3]=np.minimum(a[...,:3],a[...,3:])
    v=np.pad((a.clip(0,1)*255+.5).astype(np.uint8),((0,-h%6),(0,-w%6),(0,0)),'edge');return box.write(out,box.ASTC6,w,h,[(0,0,0,w,h,box.astc(v,6))])
SMALL=.65                                                    # 全员一对一镜头退远，人和甲板只有单挑的五六成大；图也小一号，省显存，也不闪
def make(ship):
    src=SRC/f'{ship:02}';out=MELEE/f'deck/{ship:02}';out.mkdir(parents=True,exist_ok=True);[q.unlink() for q in out.glob('*.pack')];d=json.loads((src/'deck.json').read_text());size=0
    def tall(l,file,y,w,h):                                    # 读进来，够到顶的接高（楼梯扶手本来就到头，接了会冒出一截悬空的杆）；回图、新的顶和高
        im=Image.open(src/file).convert('RGBA');k=im.width/w;more=round((reach(l)-(204.15-y))*k) if y<=25 and not file.startswith('ladder') else 0;a=np.asarray(im).astype(np.float32)/255;a[...,:3]*=a[...,3:];crown=src/'rail_top.png'
        if more>0 and file.startswith('rail') and crown.exists():      # 远舷上面那一截真画过的（fray/hull.py top）：先叠上，还不够高再照绳子接
            t=np.asarray(Image.open(crown).convert('RGBA')).astype(np.float32)/255;t[...,:3]*=t[...,3:];x0=0 if file=='rail_wide.png' else round((l['x']-l['wx'])*k);t=t[:,x0:x0+a.shape[1]];up=round(y*k);g=np.zeros((up,*a.shape[1:]),np.float32) if up>0 else a[:0];a=np.vstack([t,g,a]);y-=(len(t)+up)/k;h+=(len(t)+up)/k;more-=len(t)+up
        o=None if more<=0 else grow(a,more) if l['kind']=='stand' else np.vstack([np.repeat(a[:1],more,0),a])
        return (a,y,h) if o is None else (o,y-more/k,h+more/k)
    for l in d['layers']:
        name=l['file'].partition('.')[0];a,y,h=tall(l,l['file'],l['y'],l['w'],l['h_']);b=a
        if l['kind']=='flat' and 'wide' in l:b=np.asarray(Image.open(src/l['wide']).convert('RGBA')).astype(np.float32)/255;b[...,:3]*=b[...,3:]
        elif l['kind']=='flat' and not l['h']:im=Image.open(src/l['file']).convert('RGBA');b=np.asarray(even(im,l,im.width/l['w'])).astype(np.float32)/255;b[...,:3]*=b[...,3:]
        elif 'wide' in l:b,l['wy'],l['wh']=tall(l,l['wide'],l['wy'],l['ww'],l['wh'])
        l.update(file=f'{name}.pack',wide=f'{name}_wide.pack',y=y,h_=h);size+=store(a,out/l['file'])+store(b,out/l['wide'],SMALL)
    (out/'deck.json').write_text(json.dumps(d,ensure_ascii=False,indent=1));print(ship,len(d['layers']),f'层 {size/1e6:.1f} MB')
if __name__=='__main__':[make(int(s)) for s in sys.argv[1:]]
