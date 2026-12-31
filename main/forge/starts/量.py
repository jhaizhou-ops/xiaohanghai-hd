# 从显卡摆好的原船（qa/捏船/量船.py 导出，在 LIANG 那个夹子）量出骨架：船长、七道肋骨、吃水、桅、船楼
import numpy as np,os
from pathlib import Path
L=Path(os.environ.get('LIANG','/tmp/liang'));T=np.dtype([('p','<f4',3),('s','<u4'),('u','<f4'),('v','<f4')])
def load(n):
    a=np.fromfile(L/f'{n}.bin',T);m=float(open(L/f'{n}.txt').readline());idx=np.fromfile(L/f'{n}.idx','<u4');parts=[tuple(map(int,l.split())) for l in open(L/f'{n}.txt').read().split('\n')[1:] if l]
    I=np.concatenate([idx[s:s+c] for s,c in parts]);t=a[I].reshape(-1,3);ok=np.isfinite(t['p'][:,:,0]).all(1)&((t['s'][:,0]>>28)!=12);t=t[ok];P=t['p']*m
    return P,t['s'][:,0]>>28,t['s'][:,0]>>24&15,t['s'][:,0]&0xffffff,m
def fit(n):
    P,J,K,C,m=load(n);mid=P.mean(1);A=np.linalg.norm(np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]),axis=1)/2
    q=(J==0)&(K!=3)&~((K>=4)&(K<=8));V=P[q].reshape(-1,3);W=np.repeat(A[q],3)
    B=np.abs(V[(V[:,1]<4*m)&(V[:,1]>-1)][:,2]).max();side=np.abs(V[:,2])>.25*B
    xs=np.linspace(V[side][:,0].min(),V[side][:,0].max(),200)
    # 船身多长：离中线四分之一宽以外、低处的点两头
    lo=V[side&(V[:,1]<3.2*m)&(V[:,1]>.3)];x0,x1=np.percentile(lo[:,0],[.2,99.8]);
    # 每一段最外头的一圈点：最宽多少、顶在哪
    edge=np.linspace(x0,x1,61);cx=(edge[1:]+edge[:-1])/2;half=np.zeros(60);top=np.zeros(60)
    for i in range(60):
        s=(V[:,0]>=edge[i]-.3)&(V[:,0]<=edge[i+1]+.3);v=V[s];
        if len(v)<8:continue
        body=v[(v[:,1]>-.5)&(v[:,1]<9*m)];z=np.abs(body[:,2]);half[i]=np.percentile(z,99);out=body[z>half[i]*.72];top[i]=np.percentile(out[:,1],99)
    mids=slice(18,42);waist=np.percentile(top[mids],25);L_=x1-x0+1.0
    base=np.minimum(top,waist+L_*.012+L_*.075*np.abs(np.linspace(-1,1,60))**2.2)
    at=lambda a,t:float(np.interp(t*60,np.arange(60)+.5,a))
    h=[max(at(half,t),.12) for t in(.02,.17,.33,.5,.67,.83,.985)];h[6]=min(h[6],L_*.05);tp=[at(base,t) for t in(.01,.17,.33,.5,.67,.83,.99)]
    keel=V[(np.abs(V[:,2])<.6)&(np.abs(V[:,0]-(x0+x1)/2)<L_*.25)];dep=-np.percentile(keel[:,1],.3)
    low=V[(V[:,1]<-.35*dep)];bx=x1-low[:,0].max();sx=low[:,0].min()-x0
    ms=(np.abs(V[:,0]-(x0+x1)/2)<L_*.12)&(V[:,1]>-dep)&(V[:,1]<waist);v=V[ms];w=lambda a,b:np.percentile(np.abs(v[(v[:,1]>a)&(v[:,1]<b)][:,2]),97) if ((v[:,1]>a)&(v[:,1]<b)).sum()>4 else at(half,.5)
    full=np.clip((w(-dep*.75,-dep*.45)/max(half[30],.1)-.35)/.6,.05,.95);tum=np.clip(1-w(waist*.8,waist*1.02)/max(half[30],.1),0,.5)
    # 船楼：顶比舷弧高出来的
    cab=[];over=top-base
    def castle(a,b,rev):
        r=range(a,b) if not rev else range(b-1,a-1,-1);k=[i for i in r if over[i]>.9]
        if len(k)<4:return
        lo_,hi_=min(k),max(k);H=float(np.percentile(over[lo_:hi_+1],80));lv=max(1,min(4,round(H/2.1)));cab.append((0 if lo_<6 else lo_/60,1 if hi_>54 else (hi_+1)/60,np.clip(H/lv,1.5,3.4),lv))
    castle(0,26,False);castle(38,60,True)
    # 桅：中线上高过舷三米、细的一柱
    st=P[((J==0)|(J>8))&~((K>=3)&(K<=8))].reshape(-1,3);hi=st[(np.abs(st[:,2])<.6)&(st[:,1]>waist+4.5)&(st[:,0]<x1+.5)&(st[:,0]>x0-.5)];mast=[]
    if len(hi):
        s=np.sort(hi[:,0]);g=np.split(s,np.where(np.diff(s)>1.1)[0]+1)
        for c in g:
            p=hi[(hi[:,0]>=c[0])&(hi[:,0]<=c[-1])];H=p[:,1].max()
            if H>waist+L_*.18 and len(p)>5:
                a,b=p[p[:,1]<=np.percentile(p[:,1],30)][:,0].mean(),p[p[:,1]>=np.percentile(p[:,1],80)][:,0].mean();mast.append([a,H,np.degrees(np.arctan2(a-b,(np.percentile(p[:,1],90)-np.percentile(p[:,1],15))+.1))])
    merged=[]
    for a in sorted(mast):
        if merged and a[0]-merged[-1][0]<L_*.085:
            if a[1]>merged[-1][1]:merged[-1]=a
        else:merged.append(a)
    mast=merged
    # 帆：一张张分开（关节、第几张），看横的还是顺的
    cl=(K>=4)&(K<=6)&(J!=4)&(J!=5)&(J!=6)&(J!=0);sails=[]
    if cl.any():
        Pc=P[cl];key=J[cl].astype(int)*1000+np.round(np.zeros(cl.sum())).astype(int)
        # 连着的三角归一张：按顶点位置并
        ids=np.unique(np.round(Pc.reshape(-1,3),2),axis=0,return_inverse=True)[1].reshape(-1,3);par=list(range(ids.max()+1))
        def f(x):
            while par[x]!=x:par[x]=par[par[x]];x=par[x]
            return x
        for a,b,c in ids:
            a,b,c=f(a),f(b),f(c);par[b]=a;par[f(c)]=a
        lab=np.array([f(i) for i in ids[:,0]])
        for l in np.unique(lab):
            v=Pc[lab==l].reshape(-1,3);d=np.ptp(v,0)
            if d[1]<1.2 or max(d[0],d[2])<1.2:continue
            sails.append((v.mean(0),v.min(0),v.max(0),d,float(np.linalg.norm(np.cross(Pc[lab==l][:,1]-Pc[lab==l][:,0],Pc[lab==l][:,2]-Pc[lab==l][:,0]),axis=1).sum()/2/max(1,max(d[0],d[2])*d[1]))))
    out=[]
    for x,H,rake in mast:
        near=[s for s in sails if min(mast,key=lambda q:abs(q[0]-s[0][0]+(-1.5 if s[3][2]<s[3][0] else 0)))[0]==x and s[0][0]<x1+L_*.02]
        deck=waist*.75;hm=np.clip(H-deck,L_*.22,L_*1.02);sq=[s for s in near if s[3][2]>s[3][0]*1.2];fa=[s for s in near if not s[3][2]>s[3][0]*1.2];t=np.clip((x-x0)/L_,.05,.93)
        bam=(K==11).any() and n.split('_')[0] in('29','30','31','32','33','28','27') ;big=max(sq,key=lambda s:s[3][2]*s[3][1],default=None);bf=max(fa,key=lambda s:s[3][0]*s[3][1],default=None)
        if big is not None and (bf is None or big[3][2]*big[3][1]>.6*bf[3][0]*bf[3][1]):
            sq.sort(key=lambda s:s[0][1]);lay=[sq[0]];[lay.append(s) for s in sq if s[0][1]-lay[-1][0][1]>1.5];ti=min(4,len(lay));w0=max(s[3][2] for s in lay)/2;tap=np.clip((lay[-1][3][2]/2/w0)**(1/max(1,ti-1)),.4,1.25) if ti>1 else .9;out.append((t,hm,rake,np.clip(w0/(hm*.30),.45,1.6),0,ti,tap))
        elif bf is not None:
            硬=bf[4]/(2 if bf[4]>1.05 else 1)>.60;out.append((t,hm,rake,np.clip(bf[3][0]/(hm*(.52 if 硬 else .56*1.55)),.45,1.6),2 if 硬 else 1,1,.76))
        else:out.append((t,hm,rake,.8,1,1,.76))
    fore=st[(st[:,0]>x1+.8)&(np.abs(st[:,2])<.5)&(st[:,1]>waist*.6)];sprit=(0,24,0)
    if len(fore):
        e=fore[np.argmax(fore[:,0])];dx,dy=e[0]-x1,e[1]-tp[6];ln=np.hypot(dx,max(dy,0))
        if ln>2:sprit=(min(ln*1.25,L_*.42),np.clip(np.degrees(np.arctan2(dy,dx)),2,48),min(3,sum(1 for s in sails if s[0][0]>x1-L_*.12 and s[3][0]>s[3][2]*1.2)))
    return dict(L=L_,h=h,tp=tp,dep=dep,bow=max(bx,0),stern=max(sx,0),full=full,tum=tum,mast=out,cab=cab,sprit=sprit,waist=waist)
if __name__=='__main__':                                    # 量.py：四十七条全量一遍，写成旁边的 量.json。造.py、配拍.py 都读它，原船没换过就不用再量
    import json
    def one(n):
        a=np.fromfile(L/f'{n}.bin','<f4').reshape(-1,6);a=a[np.isfinite(a[:,0])];m=float(open(L/f'{n}.txt').readline());f=fit(n);f['占']=[float((np.percentile(a[:,0],99.5)-np.percentile(a[:,0],.5))*m),float(a[:,1].max()*m)]
        return json.loads(json.dumps(f,default=lambda v:v.tolist() if hasattr(v,'tolist') else float(v)),parse_float=lambda x:round(float(x),3))
    N=sorted((p.stem for p in L.glob('*.bin')),key=lambda n:tuple(map(int,n.split('_'))));Path(__file__).with_name('量.json').write_text('{'+',\n'.join(f'"{n}":'+json.dumps(one(n),ensure_ascii=False,separators=(',',':')) for n in N)+'}\n');print(len(N),'条')
