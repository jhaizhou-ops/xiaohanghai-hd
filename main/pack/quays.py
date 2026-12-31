"""里斯本三张固定镜头（街道、码头、城堡）的人：格子一份，排班各一份。用法：quays.py [--root main目录] [--out main目录]。
要用有 cv2 的 Python（交接/城镇.md 的 P）。人物格子、路线、排班、上色全部取自 towns/rig/paint/lisbon.py，那边改了就重跑这里，约半分钟。
出 towns/ports/crowd/lisbon.pack：图集，格式同别的港（交接/素材格式.md 第三节），角色号是 ROLE 里的次序。
出 towns/host/{street,quay,fort}.pack：1 总帧数、几趟、几步、雾、饱和度  2 趟  3 步  4 遮挡图（1920×1080，两路：落地线除以 4、挡几成；落地线的约定同别的港）  5 底图（只有街道带，取自 art/ridge；另两张直接用 assets/empty、assets/fort，天气也要用它们）。
趟：第一步、步数、从哪帧起、走多少帧、几帧换一步、错开几步。第 n 帧：t=(n-起)%总帧数，t<长 就在场，用第一步+(t/换+错开)%步数。
步：x、y、身高、步态相位（4 字节小数）、角色|朝右镜像<<8|明暗<<16。同一帧里按 y 从小到大画。"""
import argparse,struct,sys,tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np,cv2
sys.path.insert(0,str(Path(__file__).resolve().parent))
import box
A=argparse.ArgumentParser();A.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1]);A.add_argument('--out',type=Path)
W,H=1920,1080
def cover(L,k):
    m=np.zeros((H,W,2),'u1')                               # 挡人的东西的落地线除以 4（254 是谁都挡），挡几成（边缘是柔的）
    for line,z in L.PROP[k]:v=cv2.fillPoly(np.zeros((H,W),'u1'),[np.array(z)*16],255,cv2.LINE_AA,4);n=v>m[...,1];m[n]=np.stack([np.full(n.sum(),round(line/4),'u1'),v[n]],1)
    a,b=L.WALL[k];x=np.arange(W)[None];m[(x<a[:,None])|(x>=b[:,None])]=254,255;return m
def phase(p,n):
    """相位存成 4 字节小数，着色器乘格数再取整。正好踩在换格那一下的会错一格，往回校。"""
    want=int(p%1*n);f=np.float32(p%1)
    while int(np.float32(f*np.float32(n)))!=want:f=np.nextafter(f,np.float32(2 if int(np.float32(f*np.float32(n)))<want else -1))
    return f
def scene(L,k,name):
    walk=L.AWAY+L.FRONT if k in L.WAYS else [];beat=L.BEAT.get(k,())[:4]
    own={'quay':'assets/empty','fort':'assets/fort'}.get(k);plate=np.fromfile(L.HOST.parent/f"{own or 'art/ridge'}.rgba",'u1').reshape(H,W,4)
    grey=cv2.GaussianBlur(plate[...,:3].astype('f4')@np.array([.3,.59,.11],'f4'),(0,0),14)
    ev,trip=L.schedule(k,{r:L.folk(r)[1] for r in walk}) if walk else ((),{});J=[];T=[];have={}
    def add(rows,start,length,div=1,shift=0):T.append((len(J),len(rows),start,length,div,shift));J.extend(rows)
    for w,r,s in ev:                                       # 同一个人走同一条路，步子只存一份
        q,e,_,flip=trip[w,r]
        if (w,r) in have:T.append((have[w,r],len(q),s,len(q),1,0));continue
        have[w,r]=len(J);add([(r,flip,*q[i],e[i]) for i in range(len(q))],s,len(q))
    if beat:add([(r,1,x,y,h,p) for r,x,y,h,p in L.patrol(k)],0,L.N)
    for r,(x,y,*h) in L.STAND[k].items():add([(r,1,x,y,h[0] if h else float(L.tall(k,y)),c/300) for c in range(300)],0,L.N,2,97*r%300)
    out=bytearray()
    cells={r:len(L.folk(r)[0]) for r in {j[0] for j in J}}
    for r,g,x,y,h,p in J:
        lum=grey[min(H-1,max(0,int(y))),min(W-1,max(0,int(x)))];li=float(np.clip(.80+.24*(lum-120)/90,.78,1.04));out+=struct.pack('<4fI',x,y,h,phase(p,cells[r]),name[r]|(g<0)<<8|round(li*32768)<<16)
    part=[(1,0,0,0,0,struct.pack('<3I2f',L.N,len(T),len(J),*L.AIR[k])),(2,0,0,0,0,b''.join(struct.pack('<6I',*t) for t in T),6),(3,0,0,0,0,bytes(out),5),(4,0,0,0,0,cover(L,k).tobytes())]
    return part+([] if own else [(5,0,0,0,0,plate.tobytes())]),J,T
def main():
    o=A.parse_args();sys.argv=sys.argv[:1];sys.path.insert(0,str(o.root/'towns/rig/paint'));import crowd,lisbon as L;out=o.out or o.root
    for k in ('street','quay','fort'):L.warm(k)
    who=[*dict.fromkeys(r for k in L.STAND for r in ([*L.AWAY,*L.FRONT] if k in L.WAYS else [])+[*L.STAND[k],*L.BEAT.get(k,())[:4]])];name={r:i for i,r in enumerate(who)};big={}
    for k in ('street','quay','fort'):
        part,J,T=scene(L,k,name);n=box.write(out/f'towns/host/{k}.pack',box.BYTES,0,0,part);print(f'{k}：{len(T)} 趟 {len(J)} 步，{n/1e6:.2f} MB',flush=True)
        for j in J:big[j[0]]=max(big.get(j[0],0),j[4]/118)
    sheet={}
    for r in big:                                          # 每人按自己最近时的大小留格子，再放六成（只放两成时脸和刀略糊）
        v,m=L.folk(r);ppu=round(max(.5,big[r]*1.6),2);k=ppu/4.3;n,h,w=v.shape[:3];cw,ch=int(np.ceil(w*k)),int(np.ceil(h*k))
        c=np.zeros((n,ch,cw,4),'u1')
        for i,x in enumerate(v):                           # 先按整数倍取平均再细调，不闪
            q=max(1,int(1/k));x=cv2.copyMakeBorder(x,0,-h%q,0,-w%q,cv2.BORDER_CONSTANT) if h%q or w%q else x;y=cv2.resize(x,(x.shape[1]//q,x.shape[0]//q),interpolation=cv2.INTER_AREA) if q>1 else x
            s=k*q;y=cv2.GaussianBlur(y,(0,0),.3/s) if s<.9 else y
            c[i]=cv2.warpAffine(y,np.array([[1/s,0,.5/s-.5],[0,1/s,.5/s-.5]],'f4'),(cw,ch),flags=cv2.INTER_LINEAR|cv2.WARP_INVERSE_MAP,borderMode=cv2.BORDER_CONSTANT)
        c[...,:3]=np.minimum(c[...,:3],c[...,3:]);still=r not in L.AWAY+L.FRONT+[23,50] and not isinstance(r,str)
        sheet[name[r]]=(c,[(21065,18431),0,0,0,(round(ppu*100),0 if still else 100),(round(m['org'][0]*k*16),round(m['org'][1]*k*16)),0])
    n,HH=crowd.convert('lisbon',out=out/'towns/ports/crowd/lisbon.pack',who=sheet);print(f'图集 {len(big)} 人，{n/1e6:.1f} MB，贴图占用 {crowd.WIDTH*HH*16/36/1e6:.0f} MB')
if __name__=='__main__':main()
