"""Find the muzzle crown in each exported gun. Store vertex indices, never a barrel length."""
import numpy as np
from pathlib import Path
root=Path(__file__).parent
indices=[]
for name,count in [('line',24),('frigate',18)]:
 data=np.fromfile(root/(name+'52.vtx'),dtype=[('p','3f4'),('tag','u4'),('uv','2f4')])
 for n in range(28):
  if count<=n<24:indices.extend([0]*50);continue
  axial=2 if n<24 else 0; transverse=[0,1] if n<24 else [2,1]
  keys=np.where(((data['tag']>>28)==12)&(data['uv'][:,0]==n)&(data['uv'][:,1]==10))[0]
  def ring(z):
   chosen=keys[np.isclose(abs(data['p'][keys,axial]),z,atol=6e-5)]
   xy=data['p'][chosen][:,transverse]
   ids=np.unique(xy.round(4),axis=0,return_index=True)[1]
   xy=xy[ids];c=xy.mean(0)
   d=np.linalg.norm(xy-c,axis=1)
   return chosen[ids[d>.92*d.max()]]
  zs=np.unique(abs(data['p'][keys,axial]).round(4))
  # Use the whole annulus, including the seven-sided frigate lip.
  lip=ring(zs[-1]);base=ring(zs[0])
  assert 6<=len(lip)<=24 and 6<=len(base)<=24,(n,zs,len(lip),len(base))
  assert np.linalg.norm(data['p'][lip][:,transverse].mean(0)-data['p'][base][:,transverse].mean(0))<.0001
  for row in (lip,base):indices.extend([len(row),*row,*([0]*(24-len(row)))])
 print(name,count+4,'crown/breech samples',len(lip),len(base))
np.array(indices,dtype='<u4').tofile(root/'crownsC.bin')
