"""Continuous water distance in world units. Detail patches are stored in
world axes at 2 units/texel and use identical bilinear filtering for nav and GPU."""
from pathlib import Path
import numpy as np,csv,sys
from scipy.ndimage import map_coordinates
sys.path.insert(0,str(Path(__file__).resolve().parent/'source'))
from sites import SITES
a=Path('assets')
world=np.fromfile(a/'world.bin','<f2').reshape(1250,2500,2).astype('f')
r=list(csv.reader((a/'ports.tsv').open(),delimiter='\t'))
def smooth(a,b,t):
    u=np.clip((t-a)/(b-a),0,1)
    return u*u*(3.-2.*u)
data=[]
with Path('harbours/registry.tsv').open() as f:
    manifest=list(csv.DictReader(f,delimiter='\t'))
ids=[next(index for index,row in enumerate(r) if row[0]==item['id']) for item in manifest]
assert 0<len(ids)<=SITES and len(ids)==len(set(ids))
for k in ids:
    i,name,_,x,y,u,v,ang,_=r[k]
    z,t=np.mgrid[-256:256:2,-256:256:2].astype('f')
    c,s=np.cos(np.deg2rad(float(ang))),np.sin(np.deg2rad(float(ang)))
    X=t*c+z*s;Z=104+t*s-z*c
    d=map_coordinates(world[:,:,0],[float(v)+z/96,float(u)+t/96],order=1)*96
    p=a/'ports'/i
    chart=np.fromfile(p/'tide.bin','<f2').reshape(1024,2048,2)[:,:,0].astype('f')
    gap=map_coordinates(chart,[2*Z,2*(512+X)],order=1,mode='nearest')+np.maximum(-Z,0)
    w=(1-smooth(130,224,abs(X)))*(1-smooth(102,181,abs(Z-104)))*(1-smooth(192,250,np.hypot(t,z)))
    # A coast bend cannot close the narrow shipping channel between two ports.
    # Keep the harbour bank and north–south shipping lanes in one field.
    shore=d+(gap-d)*w
    safe=shore.copy()
    for x,y,l,_ in np.fromfile(p/'berths.bin','f').reshape(-1,4):
        if abs(x)<170:safe=np.minimum(safe,np.hypot(X-x,Z-y)-l*.546)
    if i=='P55':
        # The stone bridge spans the water between the piers.
        along=np.clip((-84-X)*.835+(160.9-Z)*.551,0,210)
        safe=np.minimum(safe,np.hypot(X+84+along*.835,Z-160.9+along*.551)-2.3)
    print(i,'harbour clearance',safe[128,128])
    assert safe[128,128]>21
    data.append(np.stack([shore,safe],axis=-1))
np.array(data,dtype='<f2').tofile(a/'patches.bin')
(a/'patches.ids').write_text(''.join(f'{k}\n' for k in ids))
