#!/usr/bin/env python3
"""两头倒出来的贴图、缓冲逐件比（PROBE=目录 跑出来的）。pairs.py <Mac 目录> <Windows 目录>：按差得多少排，头几个就是该查的"""
import sys,re,numpy as np
from pathlib import Path
A,B=[{p.name[:4]:p for p in Path(d).iterdir()} for d in sys.argv[1:3]];R=[]
KIND={10:('u1',1),20:('u2',1),25:('f2',1),30:('u1',2),53:('u4',1),55:('f4',1),65:('f2',2),70:('u1',4),80:('u1',4),105:('f4',2),115:('f2',4),125:('f4',4),250:('u2',1),252:('f4',1)}
for k in sorted(set(A)|set(B)):
    a,b=A.get(k),B.get(k)
    if not a or not b:R.append((9e9,k,(a or b).name,'只有一头有'));continue
    if a.name!=b.name:R.append((9e9,k,a.name,'对不上 '+b.name));continue
    x,y=a.read_bytes(),b.read_bytes();m=re.match(r'\d+-t(\d+)-',a.name)
    if x==y:R.append((0,k,a.name,'全同'));continue
    t=KIND[int(m[1])][0] if m else 'f4';n=min(len(x),len(y))//np.dtype(t).itemsize;p,q=[np.frombuffer(z,t,n).astype('f8') for z in(x,y)]
    ok=np.isfinite(p)&np.isfinite(q)&(np.abs(p)<1e12)&(np.abs(q)<1e12);bad=int((np.isfinite(p)!=np.isfinite(q)).sum());p,q=p[ok],q[ok];s=np.sqrt((p**2).mean())+1e-9 if len(p) else 1;d=np.abs(p-q)
    R.append((float(np.sqrt((d**2).mean())/s),k,a.name,f'均方差比 {np.sqrt((d**2).mean())/s:.4f} 差过千分之一的 {100*(d>1e-3*s).mean():.1f}% 一头不是数的 {bad}'))
print(len(R),'件，全同',sum(r[0]==0 for r in R));[print(f'{k} {n} {t}') for e,k,n,t in sorted(R,reverse=True)[:int(sys.argv[3]) if len(sys.argv)>3 else 40]]
