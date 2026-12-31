"""Bake a local occluder volume per preset for the fixed timbers and fittings.
A continuous 3-D field avoids dark borders across adjacent plate meshes."""
import numpy as np,json
from scipy.ndimage import gaussian_filter
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from atlas41 import NEW
base=Path(__file__).resolve().parent
variant=next((key for key in ('latina','redonda','nao','light','carrack','junk','coaster','trader','galley','galiot','real','galleass','seki','atake','tekko','sue')+tuple(NEW) if key in sys.argv),None)
twin=bool(variant)
small='caravel' in sys.argv or twin
stem=variant if twin else 'caravel' if small else 'hull'
if twin and variant not in ('seki','atake','sue','tekko','light'):stem+='Open'
if '--iberia' in sys.argv:
 stem='lightOpen' if variant=='light' else 'hullOpen'

verts=np.fromfile(base/(stem+'.dat'),dtype=[('pos','f4',3),('mat','u4'),('uv','f4',2)])
parts=json.loads((base/(stem+'.json')).read_text())
presets=json.loads((base/'rig.json').read_text())['presets']
# Local X,Y,Z. Cell size 0.1875. x within [-22,26], height [-4,20].
indices={}
for name,bits,start,n,g in parts:
 if name.startswith('Caravel Removable '):continue
 if (variant in ('frigate','line') or '--iberia' in sys.argv) and name.startswith(('Caravel Figure ','Caravel Upper ','Caravel Course ','Caravel Haul ','Caravel Standing gear starboard','Ports ')):continue
 if (twin or '--iberia' in sys.argv) and name.startswith(('Armor ','Ports ','Caravel Clad ')):continue
 # Removable iron plugs share the armour switch. They must never darken
 # the timber or cast a permanent shadow over an open gunport.
 if twin and name.startswith('Caravel Shutter ') and len(name.split())==4 and name.endswith((' 1',' 2')):continue
 v=verts[start:start+n:1].reshape(-1,3)
 v=v[((v['mat'][:,0]>>28)==0) & ((v['mat'][:,0]>>24)!=3)]
 if not v.size:continue
 points=(v['pos']+[22,4,9])/.1875
 points=points[points.min(1)[:,1]<128]
 if not len(points):continue
 edges=np.linalg.norm(points-np.roll(points,1,axis=1),axis=2).max(axis=1)
 soup=[]
 for m in [1,2,4,8,16,32,64,128,256]:
  cells=points[(edges<=m)&(edges>m/2 if m>1 else edges>=0)]
  if not len(cells):continue
  lo,hi=np.triu_indices(m+1);w=np.stack([lo,hi-lo,m-hi],axis=1)/m
  for chunk in np.array_split(cells,max(1,int(len(w)*len(cells)/100000))):
   p=np.floor(w@chunk).reshape(-1,3).astype(int)
   ok=((p>=0)&(p<[256,128,96])).all(axis=1)
   soup.append(np.unique((p[ok]@[1,256,256*128])))
 if soup:indices[name]=np.unique(np.concatenate(soup))
smallAO=dict(latina=6,redonda=7,nao=8,light=9,carrack=10,junk=11,coaster=12,trader=13,galley=14,galiot=15,real=16,galleass=17,seki=18,atake=19,tekko=20,sue=21).get(variant)
if variant in NEW:smallAO=22+NEW.index(variant)
for i,rig in enumerate(presets[:1] if small else presets):
 a=np.zeros((96,128,256),np.float32)
 for name,bits,_,_,g in parts:
  if name in indices and bits>>i&1 and g in (-1,rig['gun']):a.flat[indices[name]]=1.
 near=gaussian_filter(a,1.19)
 soft=gaussian_filter(a,3.8)
 # Measure shelter above and around the shading point.
 shelter=np.roll(near,-1,axis=1)*.62+np.roll(soft,-2,axis=1)*.67
 np.rint(np.clip(shelter*1.38,0,1)*255).astype('uint8').tofile(base/f'ao{smallAO if twin else 5 if small else i}.vol')
