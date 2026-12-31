"""Bake closed sections for the combat hulls. Paired seams are almost coincident at rest.
Every triangle belongs to one rigid piece, including long shell strakes."""
from pathlib import Path
import json,struct,math,random
import numpy as np
root=Path(__file__).resolve().parent
import sys
sys.path.insert(0,str(root))
from interiorC import lining
fmt=struct.Struct('<fffIff')
cut=8.95
def bake(name,combat=None):
 if combat is not None:
  src,idx,rows,hydro,meta,out=combat
  src,idx,rows=lining(name,src,idx,rows,(hydro,meta))
 else:
  base=root/(name+"Open")
  hull=name.split('_')[0]
  near=not name.endswith('_far')
  src=base.with_suffix('.vtx').read_bytes()
  idx=np.fromfile(base.with_suffix('.idx'),'<u4')
  rows=json.loads(base.with_suffix('.json').read_text())
  src,idx,rows=lining(name,src,idx,rows)
 vals=np.frombuffer(src,'<f4').reshape(-1,6)
 new=bytearray(src);indices=[];parts=[];seams={-1:[],1:[]}
 def vertex(pt):
  n=len(new)//24;new.extend(fmt.pack(*pt));return n
 def clip(t,sg,keep,shell):
  # keep is +1 towards an extremity, -1 towards the middle.
  out=[]
  def coord(k):return struct.unpack_from('<f',new,k*24)[0]*sg-cut
  a=t[-1];da=coord(a)
  for b in t:
   db=coord(b)
   if (da*keep>0)!=(db*keep>0):
    l=da/(da-db)
    va=fmt.unpack_from(new,a*24);vb=fmt.unpack_from(new,b*24)
    pos=[aa+(bb-aa)*l for aa,bb in zip(va,vb)]
    pos[0]=sg*(cut+keep*.000012)
    pos[3]=va[3] if l<.5 else vb[3]
    if shell:seams[sg].append(pos[1:3])
    out.append(vertex(pos))
   if db*keep>0:out.append(b)
   a=b;da=db
  return [i for j in range(1,len(out)-1) for i in (out[0],out[j],out[j+1])]
 for tag,bits,start,count,gun in rows:
  first=len(indices);tri=idx[start:start+count].reshape(-1,3)
  # Do not classify "Upper deck" as a topsail. Only rigging, flags
  # and moving mounts use their own pivot for the entire triangle.
  attached=tag.startswith('Caravel Standing gear ') or tag.startswith(('Battery ','Caravel Clad ')) and ('moving' in tag or 'Battery' in tag)
  if attached or (combat is None and any(word in tag for word in ('Truck pennant','Course ','Upper ','Haul '))):
   indices.extend(tri.ravel())
  else:
   x=vals[tri,0];sides=(x>cut).astype(int)-(x< -cut).astype(int)
   mixed=np.flatnonzero(np.ptp(sides,axis=1))
   if combat is not None:
    joints=vals[:,3].view('<u4')>>28
    mixed=mixed[np.isin(joints[tri[mixed,0]],[0,7])&(vals[tri[mixed,0],5]<440)]
   cursor=0
   for j in mixed:
    indices.extend(tri[cursor:j].ravel())
    both=[sg for sg in (-1,1) if np.max(sg*x[j])>cut and np.min(sg*x[j])<=cut]
    todo=[list(tri[j])]
    for sg in both:
     pieces=[]
     for t in todo:
      for keep in (-1,1):
       v=clip(t,sg,keep,'oak shell' in tag)
       pieces.extend(v[i:i+3]for i in range(0,len(v),3))
     todo=pieces
    for t in todo:indices.extend(t)
    cursor=j+1
   indices.extend(tri[cursor:].ravel())
  parts.append([tag,bits,first,len(indices)-first,gun])
 first=len(indices)
 # Hidden interior: stained bulkhead, deck edges and torn longitudinal
 # timbers. The shader hides these faces until the corresponding joint opens.
 rng=random.Random(5124 if combat is None else 5124+meta["slot"]*733)
 def quad(points,tone,part,sg):
  a,b,c,d=[vertex((*v,tone,part,2000+sg))for v in points]
  indices.extend((a,b,c,c,d,a))
 def timber(start,end,width,height,tone,part,sg,split=False):
  corners=[]
  for j,(x,y,z) in enumerate((start,end)):
   w=width*.5*(.4 if split and j else 1)
   h=height*.5*(.22 if split and j else 1)
   corners.extend((x,y+h*dy,z+w*dz)for dy,dz in [(-1,-1),(1,-1),(1,1),(-1,1)])
  for j,face in enumerate([(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]):
   quad([corners[i] for i in face],tone if j in (2,3)else (0xbb8652 if j==1 else 0x53321f),part,sg)
 for sg,points in seams.items():
  if combat is not None:
   # Intersect the closed displacement skin, including ships with port
   # recesses exactly at the fracture plane.
   tr=hydro.reshape(-1,3,3);a=tr.reshape(-1,3);b=np.roll(tr,1,axis=1).reshape(-1,3)
   take=(a[:,0]<sg*cut)!=(b[:,0]<sg*cut)
   a,b=a[take],b[take]
   points=(a+(b-a)*((sg*cut-a[:,0])/(b[:,0]-a[:,0]))[:,None])[:,1:]
  data=np.array(points);lo=data[:,0].min();hi=data[:,0].max()
  levels=np.linspace(lo,hi,26)
  width=np.array([max(abs(z) for y,z in points if abs(y-v)<.36) if any(abs(y-v)<.36 for y,z in points) else 0 for v in levels])
  if combat is None:width=np.maximum.accumulate(width)
  width[0]=.13
  def beam(y):return np.interp(y,levels,width)
  for part in (sg,0):
   sign=sg if not part else -sg
   x=sg*cut-sign*.066
   # Seal the section with rough transverse ceiling planks and a dark hold.
   for i in range(len(levels)-1):
    y,b=levels[i:i+2];w,v=width[i:i+2]*.973
    quad([(x,y,-w),(x,b,-v),(x,b,v),(x,y,w)],(0x371f12,0x25150e,0x301d12)[i%3],part,sg)
   for y in [.62,hi-1.84,hi-.21]:
    timber((x,y,0),(x+.126*sign,y,0),beam(y)*1.93,.185,0x9b6235,part,sg)
   for i in range(-3,4):
    z=width[-1]*.27*i
    timber((x,.65,z),(x+.18*sign,hi-.35,z),.20,.20,0x9d6537,part,sg)
   # Fractured deck planks, wale ends and exposed timber fibres.
   runs=13 if combat is None else max(7,int(width[-1]*3.3)|1)
   for i in range(runs):
    z=(i-6)*width[-1]/7 if combat is None else (i-runs//2)*width[-1]*1.84/runs
    y=hi-.18
    length=rng.uniform(.3,1.65) if combat is None else rng.uniform(.25,1.84)
    timber((x,y,z),(x+length*sign,y+rng.uniform(-.3,.35),z+.18*rng.random()),.48,.185,0x996537,part,sg,True)
   for side in (-1,1):
    # Keep the ends of whole strakes among thin shattered ones. A low
    # oared hull has fewer, broader staves than a high gun deck.
    tiers=12 if combat is None else max(3,int((hi+.34)/.32))
    for y in np.linspace(.42 if combat is None else -.18,hi-.16,tiers):
     z=beam(y)*side*.964
     if combat is None:
      timber((x,y,z),(x+sign*rng.uniform(.3,1.41),y+rng.uniform(-.18,.22),z+side*.08),.23,.26,0xa36b3c,part,sg,True)
      continue
     size=rng.uniform(.42,1.07);length=rng.uniform(.14,1.72)
     timber((x,y,z),(x+sign*length,y+rng.uniform(-.19,.26),z+side*rng.uniform(-.26,.24)),.22,.31*size,rng.choice([0x7e4928,0x9a6136,0x543622,0xb7804c]),part,sg,True)
     if combat and length>1.09:
      timber((x,y+.075,z),(x+sign*(length+.41),y+.11,z-side*.17),.08,.087,0xc08b53,part,sg,True)
    if combat and meta['slot'] in (15,16,17):
     # The raised oar screens and their upper walk are above the loft.
     # Continue only the visible cut rim, keeping the oar gallery open.
     z=(abs(meta['pins'][0][2])-.20)*side
     top={15:4.06,16:4.20,17:4.16}[meta['slot']]
     timber((x,hi-.14,z),(x+.12*sign,top,z),.19,.14,0x62391f,part,sg)
     for y in (hi+.18,top-.37,top-.12):
      timber((x,y,z),(x+sign*rng.uniform(.42,1.14),y+.11,z+.09*side),.22,.17,0x87512a,part,sg,True)
 parts.append(['Splintered floors and frames',31,first,len(indices)-first,-1])
 if combat is None:out=root/(name+'52')
 out.with_suffix('.vtx').write_bytes(new)
 np.array(indices,dtype='<u4').tofile(out.with_suffix('.idx'))
 out.with_suffix('.json').write_text(json.dumps(parts,ensure_ascii=False))
 # Fail the bake if even one triangle can be stretched between chunks.
 xyz=np.frombuffer(new,'<f4').reshape(-1,6)
 for tag,bits,start,count,gun in parts:
  if tag.startswith('Caravel Standing gear ') or (combat is None and any(word in tag for word in ('Truck pennant','Course ','Upper ','Haul '))):continue
  coords=xyz[np.array(indices[start:start+count],int).reshape(-1,3)]
  x=coords[:,:,0];tags=np.where(coords[:,:,5]>1900,coords[:,:,4],(x>cut).astype(int)-(x< -cut).astype(int))
  if combat is not None:
   j=coords[:,:,3].copy().view('u4')>>28
   mat=(coords[:,:,3].copy().view('u4')>>24)&15
   tags=np.where((j>0)&(j<=6),1-((j.astype(int)-1)%3),tags)
   tags=np.where(j==8,1-np.floor(coords[:,:,5]/16),tags)
   tags=np.where((j==0)&(coords[:,:,5]>=440)&(coords[:,:,5]<900),np.rint((coords[:,:,5]-512)/128),tags)
   pocket=(j==12)&(mat!=3)
   tags[pocket]=np.sign(np.array(meta['pins'])[coords[:,:,4][pocket].astype(int),0])* (abs(np.array(meta['pins'])[coords[:,:,4][pocket].astype(int),0])>cut)
  assert np.all(np.ptp(tags,axis=1)==0),(name,tag)
 print(name,len(new)//24,'vertices',len(indices)//3,'triangles',len(new)-len(src),'extra vertex bytes')
if __name__=='__main__':
 for name in ('frigate','frigate_far','line','line_far'):bake(name)

if __name__=="__main__":
 import mouthC
 import clearanceG; clearanceG.generate()
