"""Index-only proxy for the animated shadow pass. Preserve a closed arch."""
import numpy as np
from pathlib import Path
folder=Path(__file__).resolve().parent
vertices=np.fromfile(folder/'cape.vtx','f').reshape(-1,10)
tri=np.fromfile(folder/'cape.idx','u4').reshape(-1,3)
tri=np.vstack([tri,np.fromfile(folder/'talus.idx','u4').reshape(-1,3)])
start,count,_=np.loadtxt(folder/'arch.range',dtype=int)
pts=vertices[tri]
region=(pts[:,:,0].max(1)>-423)&(pts[:,:,0].min(1)<502)&(pts[:,:,2].min(1)<421)
tri=tri[region&(pts[:,0,9]!=2)&(pts[:,:,1].max(1)>.12)]
# Use the full topology at the opening and preserve discontinuities at
# material boundaries. Never connect the cave ceiling to the sand beneath.
bridge=(tri[:,0]>=start)&(tri[:,0]<start+count)
cell=np.floor(vertices[:,:3]/[1.62,1.29,1.62])
key=np.c_[cell,vertices[:,9]]
_,anchor,remap=np.unique(key,axis=0,return_index=True,return_inverse=True)
t=anchor[remap[tri[~bridge]]]
j=np.sort(t,axis=1)
keep=(j[:,0]!=j[:,1])&(j[:,1]!=j[:,2])
_,first=np.unique(j[keep],axis=0,return_index=True)
coarse=t[keep][np.sort(first)]
out=np.vstack([coarse,tri[bridge]]).astype('u4')
assert len(out)<len(tri) and np.all(vertices[out,9]!=9)
assert np.max(out)<len(vertices)
out.tofile(folder/'casters.idx')
print('opaque shadow casters',len(out),'full arch',bridge.sum(),'coarse',len(coarse))
