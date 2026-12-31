"""Closed inboard ceiling, decks, frames and knees inside both combat hulls.
All surfaces are baked in ship space and pass through the same keel cuts as
the outside. 14 = sacrificial wood laminates, 15 = protected structural timber.
UV.y in the latter group identifies the joinery for the cutaway lighting pass.
"""
import numpy as np, json, struct, random
from pathlib import Path
from functools import lru_cache
from loft import slice_mesh
root=Path(__file__).parent
def lining(name,src,idx,rows,combat=None):
 near='far' not in name
 heavy=name.startswith('line')
 if combat is not None:hydro,meta=combat
 else:
  count=json.loads((root/(name+'.json')).read_text())[0][3]
  hydro=np.fromfile(root/(name+'.dat'),dtype='6f4',count=count)[:,:3].astype(float)
 hull=hydro.reshape(-1,3,3)
 skin=np.frombuffer(src,'6f4')[idx[:rows[0][3]],:3].reshape(-1,3,3)
 fmt=struct.Struct('<fffIff')
 buf=bytearray();ii=[];pool={};off=len(src)//24;first=len(idx)
 def v(pt,col,key,mat=15):
  a=fmt.pack(*pt,(mat<<24)|col,0,key)
  j=pool.get(a)
  if j is None:
   j=pool[a]=off+len(pool);buf.extend(a)
  ii.append(j)
 def quad(q,c,key):
  for k in [0,1,2,2,3,0]:v(q[k],c,key)
 def finish(label):
  nonlocal first
  rows.append(['HoldC '+label,31,first,len(idx)+len(ii)-first,-1])
  first=len(idx)+len(ii)
 # The final inner wall is a closed, independent 3D shell. Even a hit on
 # a previously open window has a solid hull behind it.
 centre=meta['deck']*.29 if combat else 1.4
 for tri in hull:
  for x,y,z in tri:v((x*.963,centre+(y-centre)*.91,z*.613),0x674026,1)
 if combat and meta['top']>meta['deck']:
  # Raised bow/stern casemates on oared hulls sit above the sheer.
  for x,y,z in meta['pins'][:meta['side']]:
   if y+.34<meta['deck']:continue
   s=np.sign(z);back=z-s*1.26
   a,b=x-.54,x+.54;lo,hi=y-.5,y+.44
   quad([(a,lo,back),(b,lo,back),(b,hi,back),(a,hi,back)],0x4d2d1d,1)
   for xx in (a,b):
    quad([(xx,lo,back),(xx,lo,z-.32*s),(xx,hi,z-.32*s),(xx,hi,back)],0x835033,4)
   for h in (lo,hi):
    quad([(a,h,back),(a,h,z-.32*s),(b,h,z-.32*s),(b,h,back)],0x775131,2)
 finish('ceiling')
 for j in range(1,4 if near else 3):
  for tri in skin:
   if abs(tri[:,2].mean())<1.1 or tri[:,1].max()<-.85 or np.ptp(tri[:,2])>2:continue
   for x,y,z in tri:v((x,y,z-np.sign(z)*(.061*j)),[0,0xc58e55,0x986035,0x75492b][j],j,14)
 finish('splintered planking')
 @lru_cache(None)
 def section(y):return slice_mesh(hydro,y).T
 def width(x,y):return max(.32,float(np.interp(x,*section(y))))
 def spar(a,b,w,d,color,key):
  a,b=np.array(a),np.array(b);axis=b-a;axis/=np.linalg.norm(axis)
  ref=[1,0,0] if abs(axis[0])<.83 else [0,1,0]
  u=np.cross(axis,ref);u=u/np.linalg.norm(u)*w*.5
  v=np.cross(axis,u);v=v/np.linalg.norm(v)*d*.5
  ring=[pt+u*i+v*j for pt in (a,b) for i,j in ((1,1),(-1,1),(-1,-1),(1,-1))]
  for f in [(0,1,2,3),(4,7,6,5),(0,4,5,1),(1,5,6,2),(2,6,7,3),(3,7,4,0)]:
   quad([ring[k]for k in f],color,key)
 rng=random.Random(2125)
 decks=[.44,2.55,4.57] if heavy else [-.37,1.41,3.26]
 if combat:
  top=meta['deck']-.17
  decks=np.linspace(max(-.59,top-4.2),top,max(2,1+round((top+.59)/1.92))).tolist()
  if name=='line':decks=[.44,2.55,4.34]
  if name=='frigate':decks=[-.37,1.41,top]
 # Full transversal deck floors, continuous from side to side.
 for level in decks:
  xs=np.linspace(-14.35,14.24,51)
  for l,r in zip(xs,xs[1:]):
   wl=width(l,level)-.225;wr=width(r,level)-.225
   for h in [level,level-.117]:
    quad([(l,h,-wl),(r,h,-wr),(r,h,wr),(l,h,wl)],0x92613b,2)
   for s in [-1,1]:
    quad([(l,level,s*wl),(r,level,s*wr),(r,level-.117,s*wr),(l,level-.117,s*wl)],0xd7934b,3)
 for i in range(-19,20):
  x=.741*i+.163
  for s in [-1,1]:
   def frame(y,d=.365):return (x,y,s*(width(x,y)-d))
   for lo,hi in zip([-.64]+decks[:-1],decks):
    if hi-lo<.18:continue
    mid=(lo+hi)*.5
    for a,b in [(lo,mid),(mid,hi)]:
     spar(frame(a),frame(b),.236,.146,0xa76c39 if i%2 else 0x99603a,4)
    if near:
     spar(frame(hi-.65,.44),frame(hi-.178,.935),.129,.126,0xd38e4f,5)
     if i%2==0:
      spar(frame(lo+.15,.826),frame(hi-.27,.81),.133,.151,0x89502e,5)
   for h in decks:
    if s>0:
     spar(frame(h-.22), (x,h-.22,-frame(h-.22)[2]),.183,.184,0xbb814d,3)
   if near:
    for h in ([(a+b)*.5 for a,b in zip(decks,decks[1:])] if combat else [.93,1.97,3.12] if heavy else [.84,2.5]):
     xx=x+.74
     spar(frame(h,.64),(xx,h,s*(width(xx,h)-.64)),.119,.129,0x875531,6)
     if i%3==1:
      spar(frame(h-.45,.67),(xx,h+.24,s*(width(xx,h+.24)-.67)),.084,.113,0x9f7246,5)
  if i%4==0:
   for lev,above in zip(decks,decks[1:]):
    w=width(x,lev)-.58
    for side in (-1,1):
     spar((x,lev+.104,w*side),(x,above-.18,.54*w*side),.14,.174,0x855633,5)
 finish('ribs decks knees')
 print(name,'hold vertices',len(pool),'triangles',len(ii)//3)
 return src+buf,np.concatenate((idx,np.asarray(ii,'<u4'))),rows
