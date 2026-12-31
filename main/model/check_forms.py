"""Geometry gate. A new definition must loft a closed, non-inverted shell
at both LODs. Validate exported meshes against the runtime lookup table."""
from pathlib import Path
import json,sys,re
import numpy as np
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root))
from loft import FORMS,Form,slice_mesh
from collections import Counter
def check_shell(name,pts):
 assert np.all(np.isfinite(pts)),name
 a,b,c=pts.reshape(-1,3,3).transpose(1,0,2)
 assert np.min(np.linalg.norm(np.cross(b-a,c-a),axis=1))>1e-8, name+' collapsed triangle'
 index=np.unique(pts,axis=0,return_inverse=True)[1].reshape(-1,3)
 edges=Counter(map(tuple,np.stack((index,np.roll(index,-1,1)),axis=-1).reshape(-1,2)))
 assert all(n==1 and edges[(b,a)]==1 for (a,b),n in edges.items()),name+' open seam or flipped face'
 volume=np.sum(np.einsum('ij,ij->i',a,np.cross(b,c)))/6
 assert volume>0,(name,volume)
 return volume
def built(stem):
 rows=json.loads((root/(stem+'.json')).read_text())
 assert 'oak' in rows[0][0] and rows[0][2]==0
 return np.fromfile(root/(stem+'.dat'),dtype=[('p','3f4'),('attr','u4'),('uv','2f4')],count=rows[0][3])['p']
def validate(key):
 f=Form(key)
 specs=FORMS[key]
 h=np.linspace(f.heel_y,0,35)
 lens=np.array([f.stem(y)-f.stern(y) for y in h])
 assert np.all(np.diff(lens)>0) and lens[-1]<35 and lens[0]>0,(key,'profile',lens)
 base=specs['meshes']
 for far in (False,True):
  stem=base[int(far)]
  xs,hs=f.grid(far)
  assert all(np.all(np.diff([f.side(x,h,1)[0] for x in xs])>0) for h in hs),key+' folding station'
  verts=[]
  def append(poly,*args):
   verts.extend([poly[i] for i in (0,1,2,2,3,0)])
  f.shell(append,far)
  shell=built(stem)
  assert np.array_equal(np.array(verts,'f4'),shell),stem+' bypasses the hull loft'
  volume=check_shell(stem,shell.astype(float))
  errors=[]
  for j in range(16-int(abs(f.heel_y)*4)+1,16+int(f.deck*4)):
   water=slice_mesh(shell.astype(float),j*.25-4)
   w=lookup[f.slot,j]
   u=np.linspace(w[0],w[1],97)
   errors.append(np.max(abs(np.interp(u,water[:,0],water[:,1])-w[2:])))
   assert abs(water[0,0]-w[0])<.02 and abs(water[-1,0]-w[1])<.025,(stem,j)
  print(stem,len(shell)//3,'triangles. Closed volume',round(volume,3),'max lookup discrepancy',round(max(errors),6),flush=True)
  assert max(errors)<(.12 if far else .001),(stem,max(errors))
raw=(root/'sections.inc').read_text().split('constant float2 postLine')[0].split('constant float deckRows')[0]
lookup=np.array([float(s) for s in re.findall(r'(-?\d+\.\d+)f',raw)]).reshape(len(FORMS),37,99)
for key in FORMS:validate(key)
