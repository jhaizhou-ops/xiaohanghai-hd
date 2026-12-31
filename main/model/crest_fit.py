"""玩家纹章在每张帆、每面旗上放哪、放多大：全从船模的网格算，一处手填的都没有。出 model/crest_fit.inc，船模改过就重跑。
帆：在帆面上找能放下的最大的圆，圆外留一圈边；圆心、半径连同 uv 到帆面的换算，拟成十二个数（竹骨硬帆两边是弧的，所以带平方项）。旗：靠旗杆那头，圆的直径是旗的窄边。"""
import json,sys
from pathlib import Path
import numpy as np
from scipy import ndimage
H=Path(__file__).resolve().parent;sys.path.insert(0,str(H))
from atlas_stations import RIGS
import sails34
点=np.dtype([('p','<3f4'),('s','<u4'),('t','<2f4')])
名={0:'hull',5:'light',**{v[0]:n for n,v in sails34.老.items()},**{18+i:n for i,n in enumerate(RIGS)}}      # 船型在着色器里的号
SAIL,FLAG=.80,.86                                          # 圆占到能放下的几成，剩下的是边
竹={7:(8,6),8:(7,),9:(10,8,6),17:(0,8)}                      # 竹骨硬帆一根桅几格，同 batten.inc 的 panelCount
def 帆(号,v):
    料,节=(v['s']>>24)&15,v['s']>>28;出={}
    for j in(1,2,3,9,10):
        a=v[(节==j)&(料==5)]
        if not len(a):continue
        t=a['t'].astype(float);k=np.zeros(len(a),int);新=t[:,1]>50;t[新,1]-=64
        if 号>=18 or 号 in(0,5):k=np.floor((t[:,1]+2.5)/8).astype(int)
        else:k[新]=np.floor((t[新,1]+2.5)/8).astype(int)
        t[:,1]-=8*k
        for c in np.unique(k):
            for 后接 in(0,1):                                 # 老船自带的和补上的分开：补上的走 atlasRig，号从 21 起
                w=(k==c)&(新==bool(后接));格=竹.get(号,())[j-1:j] if not 后接 and j<4 else ()
                u=t[w].copy()
                if 格 and 格[0]:u[:,1]/=格[0]
                好=(u[:,1]>-.001)&(u[:,1]<1.001)&(u[:,0]>-.001)&(u[:,0]<1.001);u=u[好];p=a['p'][w][好].astype(float)
                if len(u)<9:continue
                出[(21+(j-1)*7+c if 后接 else (j-1 if j<4 else j-6)*7+c) if 号<18 and 号 not in(0,5) else (j-1)*7+c]=(u,p)
    return 出
def 放(u,p):
    横=np.ptp(p[:,2])>np.ptp(p[:,0]);X=p[:,2] if 横 else p[:,0];Y=-p[:,1];q=np.c_[X,Y]
    B=lambda t:np.c_[np.ones(len(t)),t,t[:,0]*t[:,1],t[:,1]**2,t[:,0]*t[:,1]**2] if len(np.unique(u[:,1].round(3)))>2 else np.c_[np.ones(len(t)),t,t[:,0]*t[:,1],t*0];w=np.linalg.lstsq(B(u),q,rcond=None)[0]            # uv → 帆面
    n=160;g=np.stack(np.meshgrid(np.linspace(0,1,n),np.linspace(0,1,n)),-1).reshape(-1,2);s=B(g)@w;lo,hi=s.min(0),s.max(0);e=(hi-lo).max()/200;m=np.zeros(tuple(((hi-lo)/e).astype(int)[::-1]+9),bool);i=((s-lo)/e+4).astype(int);m[i[:,1],i[:,0]]=1
    m=ndimage.binary_fill_holes(ndimage.binary_closing(m,iterations=2));d=ndimage.distance_transform_edt(m);y,x=np.nonzero(d>=.965*d.max());z=np.argwhere(m).mean(0);b=np.argmin((y-z[0])**2+(x-z[1])**2)
    心=(np.array([x[b],y[b]])-3.5)*e+lo;r=d[y[b],x[b]]*e*SAIL
    近=np.exp(-((q-心)**2).sum(1)/(1.6*r)**2)[:,None]**.5+.02;w=np.linalg.lstsq(B(u)*近,q*近,rcond=None)[0];w[0]-=心;err=np.abs((B(u)@w-(q-心))*近).max()/r                # 圆里面要准，边角差一点没关系
    中=np.argmin(((q-心)**2).sum(1));return (w/r).T,横,r,err,float(p[中,0])
def 旗(v):
    料,节=(v['s']>>24)&15,v['s']>>28;出={}
    for i,m in enumerate((7,8)):
        a=v[(节==8)&(料==m)]
        if not len(a):continue
        t=a['t'];杆=a['p'][(t[:,0]==0)&(t[:,1]==0)][0];距=lambda c:np.linalg.norm(a['p'][c]-杆,axis=1).min()
        U,V=距((t[:,0]==1)&(t[:,1]==0)),距((t[:,0]==0)&(t[:,1]==1));r=min(U,V)/2*FLAG;长=(U>=V);c=(r*1.22,V/2) if 长 else (U/2,r*1.22)
        出[i]=(float(杆[0]),np.array([[-c[0],U,0,0,0,0],[-c[1],0,V,0,0,0]])/r,r)
    return 出
def main():
    大=[[0.]*44 for _ in range(35)];N=44;行=[['{}']*N for _ in range(35)];横位=[[0.]*N for _ in range(35)];f=lambda w:'{'+','.join('float4('+','.join('%.4f'%x for x in q)+')' for q in (w[0][:4],w[1][:4],[*w[0][4:],*w[1][4:]]))+'}'
    for 号,n in sorted(名.items()):
        路=H/f'{n}Open.vtx';v=np.fromfile(路 if 路.exists() else H/f'{n}.vtx',点);记=[]
        for id,(u,p) in sorted(帆(号,v).items()):
            w,横,r,err,x=放(u,p);行[号][id]=f(w);横位[号][id]=x+100*横;大[号][id]=r+100*横;记.append('%d%s%.1f'%(id,'横' if 横 else '纵',r));assert err<.08,(n,id,err)
        for i,(x,w,r) in 旗(v).items():行[号][42+i]=f(w);横位[号][42+i]=x;记.append('旗%.2f'%r)
        print(号,n,' '.join(记))
    (H/'crest_fit.inc').write_text('// model/crest_fit.py 写的，别手改。每型船每张帆：uv 换成以圆心为原点、半径为 1 的帆面坐标（往下是正）。0–20 自带的帆，21–41 老船补上的，42 43 主旗和别的旗\nstruct CrestFit {float4 x,y,bow;};\nconstant CrestFit crestFit[35][44]={\n'+',\n'.join('{'+','.join(r)+'}' for r in 行)+'};\n// 每张帆在船上前后哪里；横帆另加 100\nconstant float crestAt[35][44]={'+','.join('{'+','.join('%.2f'%x for x in a)+'}' for a in 横位)+'};\n')
    (H/'crest_size.h').write_text('// model/crest_fit.py 写的，别手改。每张帆上那枚圆的半径（船身坐标的单位），横帆另加 100；号同 crest_fit.inc\nconstexpr float crestSize[35][44]={\n'+',\n'.join('{'+','.join('%.2ff'%x for x in a)+'}' for a in 大)+'};\n')
if __name__=='__main__':main()
