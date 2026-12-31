"""Project fixed ship fittings into local traverse/elevation bins at build time.
Each slab covers both LOD skins, half-degree cells and the ball radius.
Keep the bare stem, native figure and rose interchangeable at runtime."""
import json, re
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parent
def offsets(ship):
 return [list(map(float,s.split(','))) for s in re.findall(r'float3\((.*?)\)',(root/(ship+'Chase.inc')).read_text())]
def fixed(ship):
 for level in ('Open','_farOpen'):
  fn=root/(ship+level)
  v=np.fromfile(fn.with_suffix('.vtx'),dtype='6f4')
  idx=np.fromfile(fn.with_suffix('.idx'),'u4')
  for name,_,first,count,_ in json.loads(fn.with_suffix('.json').read_text()):
   if name.startswith(('Caravel Removable ','Ports','Battery','Armor','Caravel Cargo','Caravel Standing gear','Caravel Haul','Caravel Course','Caravel Upper','Caravel Truck','Caravel Shutter')):continue
   if not count:continue
   geo=v[idx[first:first+count]].reshape(-1,3,6)
   static=geo[((geo[:,:,3].copy().view('u4')>>28)==0).all(axis=1),:,:3]
   if len(static):yield (1 if 'Figure native' in name else 2 if 'Figure rose' in name else 0),static
def bake(ship):
 chunks=list(fixed(ship))
 results=[]
 for i,m in enumerate(offsets(ship)):
  sign=1 if i<2 else -1
  data=np.zeros((3,65,64),np.uint8)
  for layer,tri in chunks:
   x=(tri[:,:,0]-m[0])*sign
   keep=(x.max(axis=1)>.30)&(tri[:,:,1].max(axis=1)>m[1]-3.5)&(tri[:,:,1].min(axis=1)<m[1]+5)
   if not keep.any():continue
   q=(tri[keep]-m)*[sign,1,-sign]
   # Bound each triangle clipped by thin planes normal to the bore.
   q2=np.roll(q,-1,axis=1)
   for lo in np.arange(.30,12,.18):
    hi=lo+.18
    cross=(q[:,:,0].max(1)>=lo)&(q[:,:,0].min(1)<=hi)
    if not cross.any():continue
    a=q[cross];delta=q2[cross]-a
    pieces=[]
    for cut in [lo,hi]:
     f=np.clip((cut-a[:,:,0])/np.where(abs(delta[:,:,0])>1e-9,delta[:,:,0],1e-9),0,1)
     pieces.append(a+delta*f[:,:,None])
    v=np.concatenate(pieces,axis=1)
    inside=(v[:,:,0]>lo-1.e-5)&(v[:,:,0]<hi+1.e-5)
    # Include bore radius near the hinge and gravity along the initial exit.
    pad=.205 if lo<1. else .108
    n=np.where(inside[:,:,None],v,1e5).min(1)
    p=np.where(inside[:,:,None],v,-1e5).max(1)
    def cell(x):return np.floor(np.degrees(np.arctan(x))*2).astype(int)+32
    left=cell((n[:,2]-pad)/np.where(n[:,2]<pad,lo,hi))
    right=cell((p[:,2]+pad)/np.where(p[:,2]>-pad,lo,hi))
    down=cell((n[:,1]-pad)/np.where(n[:,1]<pad,lo,hi))
    top=cell((p[:,1]+pad+.0022*hi*hi)/np.where(p[:,1]>-pad,lo,hi))
    for l,r,b,t in zip(left,right,down,top):
     if r>=0 and l<64 and b<65 and t>=0:data[layer,max(0,b):t+1,max(0,l):r+1]=1
  for face in range(3):
   table=data[0]|data[face]
   results+=['0x%xULL'%int.from_bytes(row,'little') for row in np.packbits(table,axis=1,bitorder='little')]
   print(ship,i,face,'clear centre',not table[32,32],'blocked',int(table.sum()))
 return results
def generate():
 data=bake('line')+bake('frigate')
 (root/'clearanceG.h').write_text('// Auto-generated from both display skins by clearanceG.py\nstatic constexpr unsigned long long coverG[]={\n'+',\n'.join(','.join(data[i:i+5])for i in range(0,len(data),5))+'};\n')
if __name__=='__main__':generate()
