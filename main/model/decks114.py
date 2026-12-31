"""船舷边哪儿能站人：34 型战船逐站量舷边甲板多高、站到多靠外、船舷顶多高。混战时两边的水手按它站。
输出 model/decks114.inc，单位是船模单位的百分之一；站不了人的地方三个数都是 0。船模换了要重跑。"""
import json,re
from pathlib import Path
import numpy as np
M=Path(__file__).resolve().parent;R=.125;X0,X1,Z1=-18.,18.,9.
SKIP=re.compile(r'Standing gear|Course|Haul|Upper \d|pennant|ensign|Figure|HoldC|Armor|Battery|Clad|Shutter|Rebates|Ports|Rudder|jib|staff|Rim|Gun deck|crest|31|sail|Sail|yard|Yard|Mast|mast|halyard|Oar|oar|Roofs|Watchtower|crane|awning|Awning',0)
def top(name):
    v=np.fromfile(M/f'naval34/{name}.vtx',np.dtype([('p','<f4',3),('s','<u4'),('uv','<f4',2)]))['p'];ix=np.fromfile(M/f'naval34/{name}.idx','<u4')
    nx,nz=int((X1-X0)/R),int(2*Z1/R);H=np.full((nx,nz),-99.)
    for tag,_,a,n,*_ in json.loads((M/f'naval34/{name}.json').read_text()):
        if SKIP.search(tag):continue
        for t in v[ix[a:a+n]].reshape(-1,3,3):
            if t[:,1].max()<1.0:continue
            x=(t[:,0]-X0)/R-.5;z=(t[:,2]+Z1)/R-.5;d=(x[1]-x[0])*(z[2]-z[0])-(x[2]-x[0])*(z[1]-z[0])
            if abs(d)<1e-9:continue
            i0,i1=max(0,int(np.ceil(x.min()))),min(nx-1,int(np.floor(x.max())));j0,j1=max(0,int(np.ceil(z.min()))),min(nz-1,int(np.floor(z.max())))
            if i1<i0 or j1<j0:continue
            I,J=np.meshgrid(np.arange(i0,i1+1),np.arange(j0,j1+1),indexing='ij')
            u=((x[1]-I)*(z[2]-J)-(x[2]-I)*(z[1]-J))/d;w=((x[2]-I)*(z[0]-J)-(x[0]-I)*(z[2]-J))/d;q=1-u-w;ok=(u>=-1e-6)&(w>=-1e-6)&(q>=-1e-6)
            y=u*t[0,1]+w*t[1,1]+q*t[2,1];h=H[i0:i1+1,j0:j1+1];h[ok]=np.maximum(h[ok],y[ok])
    return H
def stations(H):
    """每一站取最靠舷的那一整段平面：一米半以上宽、起伏不到一掌。桨帆船当中没有甲板，就站中间那条走道。"""
    out=[]
    for i in range(37):
        c=(i-18-X0)/R;a=H[max(0,int(c-3)):int(c+3)];y=np.median(np.concatenate([a,a[:,::-1]]),0)[int(Z1/R):]      # 两舷、前后六列一起取中位，细索和只在一边的东西不算
        runs=[];k=0
        while k<len(y):
            e=k
            while e+1<len(y) and y[k]>1. and abs(y[e+1]-y[e])<.06 and abs(y[e+1]-y[k])<.16:e+=1
            if y[k]>1.:runs.append((k,e))
            k=e+1
        wide=[r for r in runs if r[1]-r[0]>=7] or [r for r in runs if r[0]==0 and r[1]>=2]
        if not wide:out.append((0,0,0));continue
        low=min(np.median(y[a:b+1]) for a,b in wide);wide=[r for r in wide if np.median(y[r[0]:r[1]+1])<low+2.6]         # 屋顶不站人
        k,e=wide[-1];deck=float(np.median(y[k:e+1]));wall=y[e+1:e+7];rail=max([deck]+[h for h in wall if h<deck+2.6]);out.append((deck,(e+.5)*R,rail))
    for i in range(1,36):                                                        # 外沿只在一站上突出去的不算；单独一站断开的补上
        a,b,c=out[i-1],out[i],out[i+1]
        if not b[0] and a[0] and c[0] and abs(a[0]-c[0])<.3:out[i]=((a[0]+c[0])/2,min(a[1],c[1])-.05,max(a[2],c[2]))
    return [(a[0],min(a[1],max(out[max(0,i-1)][1],out[min(36,i+1)][1])),a[2]) for i,a in enumerate(out)]
if __name__=='__main__':
    t=(M/'naval34/fleet.h').read_text();N=re.findall(r'"([^"]+)"',t[t.index('models34'):])[:34];rows=[]
    for code,n in enumerate(N):
        s=stations(top(n))
        if 20<=code<24:mid=np.median([q[0] for q in s if q[0]]);s=[q if q[0]<mid+1.3 else (0,0,0) for q in s]     # 桨帆船船尾是凉棚
        if code>=24:mid=np.median([q[0] for q in s if q[0]]);s=[q if q[0]<mid+2.6 else (0,0,0) for q in s]      # 阿拉伯、东方的船尾舱是屋顶，不站人
        rows.append(s);print(n,sum(a[0]>0 for a in s),' '.join('%.1f/%.1f/%.1f'%a if a[0] else '-' for a in s[4:33:4]),flush=True)
    (M/'decks114.inc').write_text('// model/decks114.py 生成。船头朝 +x，每型 37 站（x 从 -18 到 18），每站：甲板高、能站到多靠外、船舷顶高，单位百分之一；0 是站不了人\ninline constexpr short decks114[34][37][3]={\n'+',\n'.join('{'+','.join('{%d,%d,%d}'%tuple(round(100*q) for q in a) for a in s)+'}' for s in rows)+'};\n')
