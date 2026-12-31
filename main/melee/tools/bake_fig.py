"""人物贴图的取料：把 light.py 里只跟素材有关的前半段（抠边、磨锯齿、法线平滑、皮肤遮罩、大块遮挡）先做好，显卡只剩“按光照方向算光”。
装箱、编码在 main/pack/fighter.py，它从这里取 prep 和 soles。"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import binary_dilation,binary_erosion,distance_transform_edt,gaussian_filter
FRAY=Path(__file__).resolve().parents[2]/'qa/boarding/solo/fray'
if str(FRAY) not in sys.path:sys.path.insert(0,str(FRAY))
import light
def prep(im,nm,fix):
    """light.relight 的前半段，一行行照搬，到算光之前为止。返回两倍图的颜色、轮廓、法线、皮肤、身形，和取的那一块。"""
    disk=light.disk;b=im.getbbox();b=(max(0,b[0]-12),max(0,b[1]-12),min(im.width,b[2]+12),min(im.height,b[3]+12));size=((b[2]-b[0])*2,(b[3]-b[1])*2)
    src=np.asarray(im.crop(b)).astype(np.float32)/255;big=lambda v:np.asarray(Image.fromarray(v.astype(np.float32)).resize(size,Image.BICUBIC))
    a0=big(src[...,3]);rgb=np.stack([big(src[...,i]*src[...,3]) for i in range(3)],2)/np.maximum(a0,.02)[...,None];rgb=np.clip(rgb,0,1)
    fat=binary_dilation(binary_erosion(a0>.5,disk(9)),disk(10));t=gaussian_filter(1-fat.astype(np.float32),2)
    al=np.clip((gaussian_filter(a0,1.8)*(1-t)+gaussian_filter(a0,3.)*t-.42+.05*t)/.40,0,1)
    al=al*al*(3-2*al);rgb=light.clean_edge(rgb,al);sat=np.clip(((rgb[...,0]-rgb[...,2])/np.maximum(rgb[...,0],.05)-.12)/.13,0,1)
    rgb[...,1]=rgb[...,1]*(1-sat)+np.minimum(rgb[...,1],np.maximum(rgb[...,0]*.88,rgb[...,2]))*sat
    lum=rgb.mean(2);w=gaussian_filter(al,3.)+1e-3;rgb=np.clip(lum[...,None]+np.stack([gaussian_filter((rgb[...,i]-lum)*al,3.)/w for i in range(3)],2),0,1);rgb=np.clip(rgb+(.55*(1-t)*(lum-gaussian_filter(lum,1.6)))[...,None],0,1)
    n=np.stack([big(np.asarray(nm.crop(b)).astype(np.float32)[...,i]) for i in range(3)],2)/127.5-1
    inner=binary_erosion(al>.94,disk(2));_,i=distance_transform_edt(~inner,return_indices=True);n=n[i[0],i[1]] if inner.any() else n
    n=gaussian_filter(n,(1.4,1.4,0));n/=np.maximum(np.linalg.norm(n,axis=2,keepdims=True),1e-4)
    n=n+np.asarray(fix,np.float32);n/=np.maximum(np.linalg.norm(n,axis=2,keepdims=True),1e-4)
    r_,g_,b_=(rgb[...,i] for i in range(3));skin=np.clip((r_-b_-.06)/.10,0,1)*np.clip((.42-(r_-b_))/.10,0,1)*np.clip((g_-b_+.02)/.05,0,1)*np.clip((r_-.38)/.15,0,1);skin=gaussian_filter(skin,3.)
    _,i=distance_transform_edt(al<.02,return_indices=True);rgb=rgb[i[0],i[1]]
    return rgb,al,n,skin,gaussian_filter(al,18),b
def soles(al,foot=469):
    """1 倍图的轮廓：脚附近每一列最低到第几行。"""
    s=al[foot-20:foot+8]>.5;c=np.nonzero(s.any(0))[0];return [(int(q),foot-20+int(np.nonzero(s[:,q])[0].max())+1) for q in c]
