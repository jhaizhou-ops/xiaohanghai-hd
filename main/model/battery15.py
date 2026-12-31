"""Rebated ports and through-cut display skins. Executed in caravel's mesh scope.
Separate sealed displacement mesh remains the source of the water tables."""
from functools import lru_cache
import struct
port_trim=0x462818
hoop=0x312b24
ox=0x753724
if not east:ochre=0xb07942
port_locations=[]
# Clearance in the X/Y projection, common to the timber and both armour skins.
W15,H15=.443,.387
def bore15(stem):
 # Intersect every exposed triangle with the complement of the rectangular
 # apertures. Interpolate UVs and reuse vertices along the cut edges.
 def split(poly,axis,limit,sign):
  inside=[];outside=[];a=poly[-1]
  for b in poly:
   sa=(a[axis]-limit)*sign;sb=(b[axis]-limit)*sign
   if (sa<0)!=(sb<0):
    r=sa/(sa-sb)
    v=[i+r*(j-i) for i,j in zip(a,b)]
    v[axis]=limit;v[3]=a[3]
    inside.append(v);outside.append(v)
   (inside if sb>=0 else outside).append(b);a=b
  return inside,outside
 # For a civilian fit retain the exact pieces of the planking, trim and
 # plating cut from the display skin. Each off bank draws its pieces in
 # place of the recess, carriage and hinged lid. No second layer of wood.
 replacements={}
 def emit(result,q):
  for k in range(1,len(q)-1):
   a,b,c=q[0],q[k],q[k+1]
   v=cross(sub(b[:3],a[:3]),sub(c[:3],a[:3]))
   if sum(z*z for z in v)>1e-15:
    for t in [a,b,c]:result.extend(pack.pack(*t))
 def clip(data,tag):
  result=bytearray()
  for i in range(0,len(data),72):
   pts=[pack.unpack_from(data,i+k) for k in [0,24,48]]
   x,y,z=zip(*[p[:3]for p in pts])
   if (wasenHull and max(map(abs,z))<jpWall-.22) or min(y)>4.25 or max(y)<(.31 if fleetHull else .73 if lateenHull else .85 if east else 1.11) or max(map(abs,z))<1.1:
    result.extend(data[i:i+72]);continue
   cuts=[(u,h)for u,h in port_locations if min(x)<u+W15 and max(x)>u-W15 and min(y)<h+H15 and max(y)>h-H15]
   if not cuts:result.extend(data[i:i+72]);continue
   todo=[pts]
   for u,h in cuts:
    left=[]
    for poly in todo:
     for ax,bound,s in [(0,u-W15,1),(0,u+W15,-1),(1,h-H15,1),(1,h+H15,-1)]:
      poly,remainder=split(poly,ax,bound,s)
      if len(remainder)>=3:left.append(remainder)
      if len(poly)<3:break
     if (east or wasenHull or lateenHull or fleetHull) and len(poly)>=3:
      bank=port_locations.index((u,h))//3
      layer=int(tag.split()[1]) if tag.startswith('Armor ') else 0
      emit(replacements.setdefault((bank,layer),bytearray()),poly)
    todo=left
   for q in todo:emit(result,q)
  return result
 assert len(set(port_locations))==(3*len(banks34) if fleetHull else {5:21,6:28,14:21,15:37,27:6,28:12,29:12,24:6,25:12,26:12,30:6,31:6,32:6,33:6}[_code])
 for tag in list(parts):
  trim=east and tag.startswith(('Caravel 02 ', 'Caravel Stem and working gear', 'Caravel Screen walls and load paths','Caravel 04 • woven bamboo hood','Caravel 07 '))
  if wasenHull:
   if tag.startswith(('Caravel Castle 01 ','Armor ')):parts[tag]=clip(parts[tag],tag)
   continue
  if fleetHull:
   if tag.startswith(('Armor ','Caravel Flank ','Caravel 01 ','Caravel 01b ','Caravel 02 ','Caravel 03 • Raised','Caravel 03 • Fighting','Caravel 03 • Flush','Caravel 06 • Closed')):
    parts[tag]=clip(parts[tag],tag)
   continue
  if (lateenHull and tag.startswith('Caravel Flank ')) or trim or 'oak shell' in tag or 'gun strakes' in tag or tag.startswith('Armor '):parts[tag]=clip(parts[tag],tag)
 for (bank,layer),piece in replacements.items():
  if piece:parts[f'Caravel Shutter {bank} {layer}']=piece
 if wasenHull:
  jpCollars()
  return
 rimArmor()
 write(stem+'Open')

def ironpiece(c,r,n=8,col=hoop):
 # Small domed bolt on wood. Axis parallel to the outward normal.
 x,y,z=c;s=1 if z>0 else -1
 rod((x,y,z-.007*s),(x,y,z+.023*s),r,col,2,n,r*.68,cap=True)

def batteries15():
 global fixture
 port_locations.clear()
 skin=np.frombuffer(next(iter(parts.values())),dtype='6f4')[:,:3].astype(float)
 @lru_cache(None)
 def rib(h):return slice_mesh(skin,h).T
 def breadth(x,y):return jpWall if wasenHull else flatBeam if fleetHull and sweeper else float(np.interp(x,*rib(round(float(y),6))))
 def plate(pt,l,r,b,t,z1,z2,c,m,inner=None):
  a=[pt(dx,dy,z1)for dx,dy in ((l,b),(r,b),(r,t),(l,t))]
  q=[pt(dx,dy,z2)for dx,dy in ((l,b),(r,b),(r,t),(l,t))]
  quad(q,c,m);quad(a,inner if inner else c,m)
  for j in range(4):quad([a[j-1],a[j],q[j],q[j-1]],port_trim if m==11 else c,m)
 def jamb(x,h,s):
  def pos(dx,dy,dist=0):
   return (x+dx,h+dy,s*(breadth(x+dx,h+dy)+dist))
  # A narrow arris at the outer face, oil-dark oak in the reveal.
  def frame(w,b,d):
   return [pos(k*w,j*b,d) for k,j in ((-1,-1),(1,-1),(1,1),(-1,1))]
  rings=[frame(W15+.022,H15+.019,.008),frame(W15+.005,H15+.005,.016),
         frame(W15-.012,H15-.016,.018),frame(W15-.012,H15-.016,-.37)]
  for i,(a,b) in enumerate(zip(rings,rings[1:])):
   for k in range(4):
    quad([a[k-1],a[k],b[k],b[k-1]],(0x976744,0x77472a,0x442416)[i] if k!=1 else (0x92613b,0x784629,0x623421)[i],12)
  return pos
 knuckle=.445 if fleetHull else .433 if lateenHull else .418 if east else .402 if iberian else .375
 def ironFace(x,h,s,pos,bank,moving):
  # The face is a closed shallow-pressed iron skin over the wooden core.
  # The second course adds its own overlapping face and edge straps.
  global buf
  original=buf
  try:
   for stage in (1,2):
    family='moving' if moving else 'blank' if bank>=0 else 'fixed'
    buf=parts.setdefault(f'Caravel Clad {stage} {family} {bank}',bytearray())
    first=len(buf)
    low,high=(.0105,.045) if stage==1 else (.044,.081)
    def loop(w,H,d):
     return [pos(u*w,v*H,d) for u,v in ((-1,-1),(0,-1),(1,-1),(1,0),(1,1),(0,1),(-1,1),(-1,0))]
    inner=loop(.426,.358,low)
    bevel=loop(.426,.358,high-.019)
    face=loop(.402,.334,high)
    for i in range(8):
     for a,b in [(inner,bevel),(bevel,face)]:quad([a[i-1],a[i],b[i],b[i-1]],0x424a4e,9)
     tri([face[i-1],face[i],pos(0,0,high+.004)],0x465057,9)
     tri([inner[i],inner[i-1],pos(0,0,low)],0x25292a,9)
    for sideSign in (-1,1):
     if stage==2:
      y=.276*sideSign
      if east:
       dx=.29*sideSign
       plate(pos,dx-.036,dx+.036,-.33,.325,high-.004,high+.027,0x31251a,9)
      else:plate(pos,-.399,.399,y-.026,y+.026,high-.004,high+.023,0x303435,9)
     if not far:
      for j in (-1,1):
       a=pos(sideSign*.348,.276*j,high+.013*(stage-1))
       rod(a,add(a,(0,0,s*.028)),.029 if stage==1 else .037,0x797a72,9,6,.016,cap=True)
    if not moving:
     for off in range(first,len(buf),24):struct.pack_into('<f',buf,off+20,-71. if h<2.5 else -72.)
  finally:buf=original
 def lid(x,h,s,pos,moving=False,bank=-1):
  beginLeaf=len(buf)
  # The same leaf is used in an empty bay and on a live hinge.
  for j in range(3):
   y=-.359+j*.238
   tone=([0xcaae7e,0xd2b884,0xc4a578] if _code in (5,14) else [0xb7824a,0xc59052,0xb78045])[j]
   if fleetHull:tone=tint(door34,(.935,1.01,.967)[j])
   if lateenHull:tone=tint(_body,(.984,1.051,.912)[j])
   if wasenHull:tone=tint(jpLid,(.89,.98,.93)[j])
   if east:tone=tint(eastWood,(.97,1.035,.98)[j])
   plate(pos,-.426,.426,y,y+.234,-.075,.010,tone,11,tint(eastWood,.84) if east else 0x733525)
  for k in (-1,1):
   dx=.265*k
   plate(pos,dx-.020,dx+.020,-.260,.363,.013,.042,hoop,2)
   rod(pos(dx-.076,knuckle,.052),pos(dx+.076,knuckle,.052),.037,0x2b231c,2,6,cap=True)
   if not far:
    for dy in (-.21,.09,.278):ironpiece(pos(dx,dy,.046),.022,5,0x665844)
    plate(pos,dx-.048,dx+.048,-.34,.34,-.113,-.074,0x562819,12)
  if not far:
   # Handle, washers and hinge knuckles are carried by the planked leaf.
   ironpiece(pos(0,-.21,.024),.047,7,0x463a29)
   path([pos(.046*cos(i*pi/5),-.258+.053*sin(i*pi/5),.062+.016*cos(i*pi/5)) for i in range(11)],.011,0x645238,2,4)
   for k in [-1,1]:
    for u in [-.043,.043]:
     rod(pos(.265*k+u-.012,knuckle,.052),pos(.265*k+u+.012,knuckle,.052),.044,0x6b5641,2,7)
    for dy in (-.306,.306):
     ironpiece(pos(.369*k,dy,.013),.014,5,0x634522)
  if not east and not moving:
   # Pre-cut, stationary shutters also need to meet a deep armour frame.
   # The row identifier travels with the leaf, including its ironwork.
   for off in range(beginLeaf,len(buf),24):
    _,py,_,mat,_,_=pack.unpack_from(buf,off)
    tag=-71. if h<2.5 else -72.
    if (mat>>24)==2 and py-h>.315:tag-=4.
    struct.pack_into('<f',buf,off+20,tag)
  if not east or moving:ironFace(x,h,s,pos,bank,moving)
 def recess(x,h,s,pos):
  if fleetHull and sweeper:
   tray34(x,h,s,pos)
   return
  if _code==30:
   sekiTray(x,h,s,pos)
   return
  # Cut lining, stop, sill and header. Interior is a shallow 3D bay.
  z=breadth(x,h)
  def inside(dx,dy,w):return (x+dx,h+dy,s*(z+w))
  for i in [-1,1]:
   a=[pos(.431*i,y,-.368)for y in [-.371,.371]]
   b=[inside(.575*i,y,-2.36)for y in [-.694,.71]]
   quad([*a,*reversed(b)],0x271712,12)
   c=[pos(dx,i*.371,-.368)for dx in [-.431,.431]]
   d=[inside(dx,.704*i,-2.36)for dx in [-.575,.575]]
   quad([*c,*reversed(d)],0x382219 if i<0 else 0x241711,12)
  box(inside(0,0,-2.35),(1.20,1.47,.065),0x0c0a09,12)
  if not far:
   for sign in [-1,1]:
    box(inside(sign*.294,-.273,-.84),(.108,.419,1.03),0x682f1c,12)
    for w in (-.54,-1.17):
     rod(inside(.276*sign,-.404,w),inside(.428*sign,-.404,w),.149,0x422a19,12,8,cap=True)
    curve([inside(.42*sign,-.11,-.20),inside(.48*sign,-.68,-.89),
           inside(.35*sign,-.09,-1.35),inside(0,.024,-1.23)],.028,0x967048,0,6)
  box(inside(0,-.369,-.84),(.616,.082,1.04),0x603523,12)
  if not far:
   for j in (-1,1):
    rod(pos(j*.394,-.394,.015),pos(j*.394,.371,.017),.018,0x8a5332,12,4)
    for v in (-.335,.328):ironpiece(pos(j*.414,v,.019),.019,6,0x59412a)
   rod(pos(-.415,-.382,.025),pos(.415,-.382,.025),.033,0x8c522d,12,5)
   rod(inside(-.361,.012,-.53),inside(.361,.012,-.53),.087,0x342b25,2,10,cap=True)
 def lanyard(x,h,s,pos,idx):
  # A hauling line has two endpoints with different transforms. Attach
  # its free end to the rotating leaf, the other to a fixed fairlead.
  global fixture
  for sign in (-1,1):
   u=sign*.324
   a=pos(u,-.286,.056);b=pos(u,.828,.104)
   fixture=idx,0
   rod(pos(u,.828,-.04),b,.048,hoop,2,7,cap=True)
   rod(pos(u-.027,.828,.093),pos(u+.027,.828,.093),.069,0x574029,0,8,cap=True)
   for j in (-1,1):
    rod(pos(u+.026*j,.828,.093),pos(u+.038*j,.828,.093),.071,0x302c26,2,8,cap=True)
   fixture=idx,11
   rod(pos(u,-.286,.01),a,.04,0x493820,2,6,cap=True)
   fixture=None
   for j in range(5):
    def at(c,k):return add(c,(.014*cos(2*pi*k/5),0,.014*sin(2*pi*k/5)))
    quad([at(a,j),at(a,j+1),at(b,j+1),at(b,j)],0x836344,0,12,[(idx,11),(idx,11),(idx,0),(idx,0)])
 # All optional deck positions use the same axis-aware fixture as the broadside.
 if wasenHull or fleetHull:pass
 elif lateenHull:fitLateenEnds()
 elif east:fitEasternEnds()
 else:fit_deck_pairs()
 start('Gun deck • oak reveals')
 unused=[(-13.1,-11.67,-10.24,-8.81,-3.21,-1.60,0.,1.60,3.21,8.81,10.24,11.67,13.10),
         (-12.52,-10.93,-9.58,-8.48,-2.98,-1.,1.,2.98,8.48,9.58,10.93,12.52)]
 heights=[1.51,3.62]
 if _code==14:unused=[outfit14["closed"]]; heights=[_ship["guns"][0][1]]
 if _code==5:unused=[[-13.04,-11.59,-10.12,-1.23,0,1.23,10.12,11.59,13.04]];heights=[2.65]
 if _code==6 or east or wasenHull or lateenHull or fleetHull:unused=[]
 for xs,h in zip(unused,heights):
  for x in xs:
   port_locations.append((x,h))
   for s in [-1,1]:
    pos=jamb(x,h,s);lid(x,h,s,pos)
    plate(pos,-.448,.448,-.386,.386,-.20,-.17,0x170f0b,12)
 # Mounts are shared by the game, muzzle flashes and both mesh scales.
 mounts=[];pivots=[]
 tableKey=prefix+('Open' if iberian else '')
 if far:
  import re
  exact=[tuple(map(float,q.split(','))) for q in re.findall(r'float3\(([^)]+)\)',(root/(tableKey+'Ports.inc')).read_text())]
 if fleetHull:banks=banks34
 elif lateenHull:banks=oceanBanks
 elif wasenHull:banks=jpBanks
 elif east:banks=eastRows()
 elif iberian:banks=port_rows(variant)
 else:
  pitch=1.10 if _code==14 else 1.24
  banks=[[(x-pitch,h),(x,h),(x+pitch,h)]for x,h in _ship['guns']]
 for bank,seats in enumerate(banks):
  start('Rebates '+str(bank))
  for x,h in seats:
   port_locations.append((x,h))
   for s in [-1,1]:
    pos=jamb(x,h,s);recess(x,h,s,pos)
  if not (east or wasenHull or lateenHull or fleetHull):
   start('Shutter '+str(bank))
   for x,h in seats:
    for s in [-1,1]:
     def pos(dx,dy,d):return (x+dx,h+dy,s*(breadth(x+dx,h+dy)+d))
     lid(x,h,s,pos,False,bank)
  start('Battery '+str(bank))
  for x,h in seats:
   for s in [-1,1]:
    z=breadth(x,h)
    def pos(dx,dy,d):return (x+dx,h+dy,s*(breadth(x+dx,h+dy)+d))
    index=len(mounts);mounts.append((x,h,z*s));pivots.append(pos(0,knuckle+.008,.055))
    fixture=index,11
    lid(x,h,s,pos,True,bank)
    fit_gun(index,exact[index] if far else mounts[-1],(0,0,s))
    if not far:lanyard(x,h,s,pos,index)
 if not far:
  if not (wasenHull or fleetHull):write_table('Runner',slide)
  for file,name,data in [(tableKey+'Ports.inc',tableKey+'Mount',mounts),(f'hinge{_code}.inc',f'hinge{_code}',pivots)]:
   with (root/file).open('w') as out:
    print('constant float3 '+name+'[]={',file=out)
    for v in data:print('float3(%.6f,%.6f,%.6f),'%v,file=out)
    print('};',file=out)
