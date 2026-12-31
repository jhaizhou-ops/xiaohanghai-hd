"""Bucket the remaining index streams in the same chart as the opaque tiles."""
import numpy as np
from pathlib import Path
d=Path(__file__).resolve().parent
p=np.fromfile(d/'cape.vtx','f').reshape(-1,10)[:,:3]
for kind in ('casters','trees','mirror'):
    f=d/(kind+'.idx')
    idx=np.fromfile(f,'u4').reshape(-1,3)
    xyz=p[idx]
    tile=np.floor(xyz.mean(1)[:,[0,2]]/64).astype('i')
    _,key,cnt=np.unique(tile,axis=0,return_inverse=True,return_counts=True)
    order=np.argsort(key,kind='stable')
    lim=np.r_[0,np.cumsum(cnt)]
    bounds=[]
    for a,b in zip(lim,lim[1:]):
        t=xyz[order[a:b]]
        bounds.append([a*3,3*(b-a),*t.min((0,1)),*t.max((0,1))])
    np.asarray(bounds,dtype='f').tofile(d/(kind+'.tiles'))
    idx[order].tofile(f)
    print(kind,len(bounds),len(idx))
