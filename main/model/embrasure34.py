"""Cut the Japanese end screens only at occupied sockets.
Store the removed triangles as an infill part for the unequipped view."""
import numpy as np
def sockets(data,idx,rows,m):
 extra=[];parts=[];pool=[];holes={}
 def at(i):return data[i] if i<len(data) else pool[i-len(data)]
 def split(face,axis,value,sign):
  inside=[];outside=[]
  def distance(i):return (at(i)['p'][axis]-value)*sign
  i=face[-1];a=distance(i)
  for j in face:
   b=distance(j)
   if (a<0)!=(b<0):
    t=a/(a-b);v,w=at(i),at(j);u=v.copy()
    for key in ('p','uv'):u[key]=v[key]+t*(w[key]-v[key])
    u['p'][axis]=value
    inside.append(len(data)+len(pool));outside.append(inside[-1]);pool.append(u)
   (outside if b<0 else inside).append(j)
   a=b;i=j
  return inside,outside
 def fan(f):return [v for i in range(1,len(f)-1)for v in (f[0],f[i],f[i+1])]
 for name,bits,start,count,gun in rows:
  mesh=idx[start:start+count].reshape(-1,3);pts=data['p'][mesh]
  fixed=((data['tag'][mesh]>>28)==0).all(1)
  mask=np.zeros(len(mesh),bool)
  if name.startswith(('Battery','Ports','Caravel Clad ','Caravel Shutter','Caravel Rebates')):fixed[:]=False
  front=len(extra)
  for end,pin in enumerate(m['pins'][m['side']:]):
   direction=1-2*end
   low=np.array(pin)+[.19 if not end else -6.,-.365,-.385]
   high=np.array(pin)+[7. if not end else -.19,.58,.385]
   sel=fixed&(pts.max(1)>low).all(1)&(pts.min(1)<high).all(1)
   if not sel.any():continue
   mask|=sel;patch=[]
   for f in mesh[sel]:
    for j,sg in ((0,direction),(2,1),(2,-1),(1,1),(1,-1)):
     if not len(f):break
     f,g=split(f,j,(low if sg>0 else high)[j],sg)
     extra.extend(fan(g))
    patch.extend(fan(f))
   if patch:holes[name,bits,gun,end]=patch
  extra.extend(mesh[~mask].ravel())
  parts.append([name,bits,front,len(extra)-front,gun])
 for (name,bits,gun,end),patch in holes.items():
  parts.append([name+' Infill34 '+str(end),bits,len(extra),len(patch),gun]);extra.extend(patch)
 return np.concatenate([data,np.array(pool,dtype=data.dtype)]),np.asarray(extra,'u4'),parts
