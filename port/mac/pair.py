#!/usr/bin/env python3
"""两份画面并排比。pair.py 出图.png 宽x高 左.raw 右.raw [第几帧，默认最后]：左苹果芯片版，右 Intel 版；报每点差几级，并排存图。也收两张 png。"""
import sys
import numpy as np
from PIL import Image
def load(f,w,h,k):
    if not f.endswith('.raw'):return np.asarray(Image.open(f).convert('RGB'))
    n=w*h*4;m=np.memmap(f,dtype=np.uint8,mode='r');c=len(m)//n;k=k if k>=0 else c+k;return np.array(m[k*n:(k+1)*n]).reshape(h,w,4)[:,:,2::-1]
def main(out,size,a,b,k='-1'):
    w,h=map(int,size.split('x'));A,B=(load(f,w,h,int(k)) for f in(a,b))
    if A.shape!=B.shape:sys.exit(f'大小不一样 {A.shape} {B.shape}')
    d=np.abs(A.astype(int)-B).max(2);print(f'每点差：中位 {np.median(d):.0f} 级，平均 {d.mean():.2f}，差不到 3 级的占 {(d<3).mean()*100:.1f}%，超过 32 级的占 {(d>32).mean()*100:.2f}%；左右平均亮度 {A.mean():.1f} {B.mean():.1f}')
    Image.fromarray(np.hstack([A,B])).save(out)
main(*sys.argv[1:])
