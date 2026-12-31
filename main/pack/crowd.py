"""行人图集 → 素材箱。用法：crowd.py north [soukPlaza …]，不写名字就是全部。
读 towns/ports/crowd/<名>.rgba（制作原稿，rig/paint/pack.py 出的），写同目录 <名>.pack。
每人一段，标签是角色号；每格按压缩块对齐，人和人、格和格不共用压缩块。参数表是标签 1000 那段，用同色块原值存，不经有损压缩；
第 r 行第 i 项固定在像素 (i*8, r*8)，换档位不变，着色器不用知道压的是哪一档。"""
import sys,time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
import box
DIR=Path(__file__).resolve().parents[1]/'towns/ports/crowd';WIDTH=8192;ROLES=64;TABLE=1000;PITCH=8
def sheet(name):
    f=DIR/f'{name}.rgba';A=np.memmap(f,np.uint8,'r');A=A.reshape(-1,WIDTH,4);who={}
    for r in range(ROLES):
        v=A[r,:7].astype(int)
        if tuple(v[0])!=(82,73,71,255):continue
        t=[(int(p[0]*256+p[1]),int(p[2]*256+p[3])) for p in v];(x,y),(cw,ch),(cols,n),(w,h)=t[1],t[2],t[3],t[6]
        who[r]=(np.array([A[y+i//cols*ch:y+i//cols*ch+h,x+i%cols*cw:x+i%cols*cw+w] for i in range(n)]),t)
    return who
def plan(who,b):
    """摆位：高的先放，一行放得下几个人就放几个。返回 角色→(x,y,格宽,格高,列数,行数) 和总高。"""
    up=lambda v:-(-v//b)*b;x=row=0;y=up(ROLES*PITCH);out={}
    for r in sorted(who,key=lambda r:(-who[r][0].shape[1],r)):
        n,h,w=who[r][0].shape[:3];cw,ch=up(w),up(h)
        if n*cw>WIDTH-x:
            y+=row;x=row=0
        cols=min(n,WIDTH//cw);rows=-(-n//cols);out[r]=(x,y,cw,ch,cols,rows);x+=cols*cw;row=max(row,rows*ch)
        if rows>1:y+=row;x=row=0
    return out,y+row
def convert(name,fmt=box.ASTC6,out=None,who=None):
    b=box.BLOCK[fmt];who=who or sheet(name);at,H=plan(who,b);assert H<=16384,(name,H)
    tw,th=-(-7*PITCH//b),-(-ROLES*PITCH//b);grid=[[box.flat((0,0,0,0))]*tw for _ in range(th)]
    def one(r):
        cells,t=who[r];x,y,cw,ch,cols,rows=at[r];n,h,w=cells.shape[:3];a=np.zeros((rows*ch,cols*cw,4),np.uint8)
        for i in range(n):a[i//cols*ch:i//cols*ch+h,i%cols*cw:i%cols*cw+w]=cells[i]
        for i,(u,v) in enumerate([t[0],(x,y),(cw,ch),(cols,n),t[4],t[5],(w,h)]):grid[r*PITCH//b][i*PITCH//b]=box.flat((u>>8,u&255,v>>8,v&255))
        return r,x,y,cols*cw,rows*ch,box.astc(a,b)
    with ThreadPoolExecutor(3) as p:parts=list(p.map(one,who))          # 编码器自己也开多线程，三个一起正好用满
    parts.insert(0,(TABLE,0,0,tw*b,th*b,b''.join(b''.join(g) for g in grid)))
    return box.write(out or DIR/f'{name}.pack',fmt,WIDTH,H,parts),H
def check(name,file=None):
    """解开箱子和原稿对：参数表一个字不差，返回可见像素误差（PSNR，越高越好）。"""
    fmt,_,_,parts=box.read(file or DIR/f'{name}.pack');b=box.BLOCK[fmt];who=sheet(name);e=k=0
    T=(np.frombuffer(parts[0][5],'<u2').reshape(parts[0][4]//b,parts[0][3]//b,8)[np.arange(ROLES)*PITCH//b][:,np.arange(7)*PITCH//b,4:]&255).astype(int);T=np.stack([T[...,0]*256+T[...,1],T[...,2]*256+T[...,3]],-1)
    assert {p[0] for p in parts[1:]}==set(who)=={r for r in range(ROLES) if T[r,0,0]}
    for r,x,y,pw,ph,z in parts[1:]:
        c,t=who[r];n,h,w=c.shape[:3];(cw,ch),(cols,m)=T[r,2],T[r,3];d=box.unastc(z,pw,ph,b)
        assert tuple(T[r,1])==(x,y) and tuple(T[r,6])==(w,h) and m==n and all(tuple(T[r,i])==t[i] for i in (0,4,5)),(name,r)
        for i in range(n):q=i//cols*ch,i%cols*cw;v=c[i][...,3]>0;g=d[q[0]:q[0]+h,q[1]:q[1]+w].astype(int)-c[i];e+=(g[v]**2).sum();k+=v.sum()*4
    return len(who),10*np.log10(255**2/(e/k))
if __name__=='__main__':
    for n in sys.argv[1:] or sorted(p.stem for p in DIR.glob('*.rgba')):
        s=time.time();z,H=convert(n);k,q=check(n);o=(DIR/f'{n}.rgba').stat().st_size
        print(f'{n}: {k} 人，误差 {q:.1f} dB，{o/1e6:.0f} MB → {z/1e6:.1f} MB（{z/o:.1%}），贴图占用 {WIDTH*H*16/box.BLOCK[box.ASTC6]**2/1e6:.0f} MB，{time.time()-s:.0f} 秒',flush=True)
