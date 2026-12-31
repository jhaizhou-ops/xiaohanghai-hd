"""Measure the combat rig's tagged standing timbers for non-atlas masts."""
from pathlib import Path
import numpy as np,json
folder=Path(__file__).resolve().parent/'naval34'
tops=np.zeros((18,3))
for path in folder.glob('*.stats'):
 meta=json.loads(path.read_text())
 h=meta['slot']
 if h>=18 or h in (0,5):continue
 a=np.fromfile(path.with_suffix('.vtx'),dtype=[('p','3f4'),('tag','u4'),('uv','2f4')])
 for k,x in enumerate(meta['steps']):
  keep=(a['tag']>>28==0)&(abs(a['uv'][:,1]-(512+128*k))<63)&(abs(a['p'][:,0]-x)<2.2)
  tops[h,k]=max(a['p'][keep,1]);assert 7<tops[h,k]<60
assert (tops.max(1)>0).sum()==15
(folder.parent/'heights81.inc').write_text('// Generated from the signed mast tags by heights81.py.\nconstant float3 tops81[18]={\n'+',\n'.join(' float3('+','.join(f'{v:.3f}'for v in row)+')'for row in tops)+'};\n')
