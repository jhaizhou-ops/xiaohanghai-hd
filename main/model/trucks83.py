"""Derive real masthead heights from the same standing batches as loadMesh."""
from pathlib import Path
import numpy as np,json,re
root=Path(__file__).resolve().parent
tops=np.zeros((35,3))
count=0
for f in (root/'naval34').glob('*.stats'):
 m=json.loads(f.read_text());s=m['slot']
 if s<18 and s not in (0,5):continue
 a=np.fromfile(f.with_suffix('.vtx'),dtype=[('p','3f4'),('tag','u4'),('uv','2f4')])
 idx=np.fromfile(f.with_suffix('.idx'),'<u4')
 for tag,_,i,n,_ in json.loads(f.with_suffix('.json').read_text()):
  match=re.fullmatch(r'Caravel Standing gear (\d+)',tag)
  if not match:continue
  j=int(match[1])
  tops[s,j]=a['p'][idx[i:i+n],1].max()
 assert (tops[s]>7).sum()==len(m['steps']),(s,tops[s],m['steps'])
 count+=1
assert count==19
(root/'trucks83.inc').write_text('// Measured in combat mesh order by trucks83.py\nconstant float3 trucks83[35]={\n'+',\n'.join(' float3('+','.join(f'{x:.3f}'for x in row)+')'for row in tops)+'};\n')
