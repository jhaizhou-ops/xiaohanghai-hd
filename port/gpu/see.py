#!/usr/bin/env python3
"""看图、比图。see.py 看 <原始画面> 宽x高 <出png> [第几帧]；see.py 比 <甲> <乙> 宽x高 [出png]：逐帧报平均差、九九分位、最大，并排图（甲、乙、差的十倍）"""
import sys,numpy as np
from PIL import Image
def load(p,z):w,h=map(int,z.split('x'));return np.fromfile(p,'u1').reshape(-1,h,w,4)[...,[2,1,0]]
if sys.argv[1]=='看':a=load(sys.argv[2],sys.argv[3]);Image.fromarray(a[int(sys.argv[5]) if len(sys.argv)>5 else -1]).save(sys.argv[4])
else:
    a,b=load(sys.argv[2],sys.argv[4]),load(sys.argv[3],sys.argv[4])
    for i,(x,y) in enumerate(zip(a,b)):
        d=np.abs(x.astype(int)-y);m=((x.astype(float)-y)**2).mean();print(f'第 {i} 帧 平均差 {d.mean():.3f} 九九分位 {np.percentile(d,99):.0f} 最大 {d.max()} 差超过 8 的像素 {100*(d.max(-1)>8).mean():.2f}% 信噪比 {10*np.log10(65025/max(m,1e-9)):.1f} dB')
    if len(sys.argv)>5:Image.fromarray(np.concatenate([a[-1],b[-1],np.clip(np.abs(a[-1].astype(int)-b[-1])*10,0,255).astype('u1')],1)).save(sys.argv[5])
