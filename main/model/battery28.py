"""Place three visible stations per bank and side using the room's X span.
The same table drives muzzle clearance and lid travel on the GPU."""
from loft import slice_mesh
import numpy as np
def broadside():
 global fixture
 plan=json.loads((root/(variant+'.plan.json')).read_text())
 cells=[]
 for lo,hi,x0,x1,labels in plan['tiers']:
  for i,label in enumerate(labels):cells.append((x1-(i+.5)*(x1-x0)/len(labels),lo+1.07))
 positions=[]
 xyz=np.frombuffer(next(iter(parts.values())),dtype='6f4')[:,:3].astype(float)
 choices={'carrack':[7,11,15,18],'light':[7,10,8,11]}
 for bank,loc in enumerate(choices[variant]):
  start('Battery '+str(bank))
  x,y=cells[loc]
  rib=slice_mesh(xyz,y)
  for d in [-1.23,0,1.23]:
   u=x+d
   for s in (-1,1):
    idx=len(positions)
    p=(u,y,s*(float(np.interp(u,rib[:,0],rib[:,1]))+.236))
    positions.append(p)
    def at(dy,dz,dx=0):return add(p,(dx,dy,dz*s))
    fixture=(idx,0)
    box(p,(.992,.964,.29),0x4d2c1e)
    box(at(0,.14),(.81,.79,.06),0x110e0b)
    if not far:
     for q in (-1,1):
      box(at(.425*q,.155),(.98,.075,.115),0x94613a)
      box(at(0,.144,.445*q),(.061,.80,.122),oak)
    fixture=(idx,11)
    box(at(.50,.65),(.936,.078,.875),0xa04326 if variant=='carrack' else 0x224458,13)
    if not far:
     for dx in (-.31,.31):box(at(.553,.65,dx),(.074,.033,.805),tar,2)
    fixture=(idx,10)
    rod(at(0,-.19),at(0,1.12),.203,0x50493a,2,9,.138,cap=True)
    rod(at(0,1.05),at(0,1.19),.172,0xa08550,2,9,.18,cap=True)
    rod(at(0,1.18),at(0,1.201),.119,0x131617,2,8,cap=True)
    if not far:
     for d1 in (.28,.45,.88):rod(at(0,d1),at(0,d1+.042),.212-.043*d1,0x967849,2,7)
    fixture=None
 if not far:
  with (root/(variant+'Ports.inc')).open('w')as file:
   print('constant float3 %sMount[]={'%variant,file=file)
   for p in positions:print('float3(%.6f,%.6f,%.6f),'%p,file=file)
   print('};',file=file)
