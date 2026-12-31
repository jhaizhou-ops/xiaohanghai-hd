"""Shared two-stage armour loft. The display bands follow the sealed hull,
share an identical perimeter at the join and are cut by the normal port pass.
Coordinates in each hull's loft units. Loaded inside caravel.py.
"""
armourSpec=json.loads((root/'armor_profiles.json').read_text())[variant]
assert armourSpec['slot']==form.slot
if variant=='line':exec(compile((root/'lamella15.py').read_text(),'lamella15.py','exec'))
if variant=='trader':exec(compile((root/'lamella29.py').read_text(),'lamella29.py','exec'))
def shellArmor():
 if variant=='trader':
  shell29()
  return
 if variant=='line':
  lining15()
  return
 cfg=armourSpec
 height=cfg['height']
 def pigment(k):return int(cfg[k],16)
 d=cfg['offset'];eastStyle=cfg['code']==29
 binding,cap,bolt,bead=map(pigment,('binding','edge','bolt','bead'))
 stations=sorted(set(list(form.stations)+[i/2 for i in range(-34,37,2 if far else 1)]))
 # All course seams share one longitudinal scale at the join. Neither
 # changing the seam count nor the camera may move the fasteners.
 def perimeter(h):
  a=[side(x,h,-1,d)for x in stations]
  stern,bow=a[0],a[-1]
  a.append((bow[0]+cfg['stem'],bow[1],0.))
  a.extend(side(x,h,1,d)for x in reversed(stations))
  a.extend((stern[0]-cfg['stern']*(1-t**4),stern[1],-t*stern[2])for t in (.75,.5,.25,0,-.25,-.5,-.75))
  return a+[a[0]]
 def dist(p,q):return sqrt(sum((a-b)**2 for a,b in zip(p,q)))
 origin=perimeter(height[1])
 lengths=[0.]
 for a,b in zip(origin,origin[1:]):lengths.append(lengths[-1]+dist(a,b))
 scale=round(lengths[-1]/cfg['length'])/lengths[-1]
 U=[s*scale for s in lengths]
 def rail(h,rad,col,mat=2):
  path(perimeter(h),rad,col,mat,5)
 def peg(x,h,s,offset,r):
  # Short mushroom rivet heads resting on the metal rather than floating
  # over the bevel. Faces at the inner end are buried.
  a=side(x,h,s,offset);b=add(a,(0,0,s*.025))
  rod(a,b,r,bolt,2,6,r*.78,cap=True)
 for layer in (1,2):
  start('Armor '+str(layer))
  low,high=height[layer-1:layer+1]
  n=cfg['rowCount'][layer-1]
  tint0=int(cfg['iron'][layer-1],16)
  a=perimeter(low)
  for j in range(n):
   b=perimeter(high if j==n-1 else low+(high-low)*(j+1)/n)
   # Material UVs are continuous around the shell. A course changes
   # plate length by profile, not by the local triangle tessellation.
   for i in range(len(a)-1):
    u,v=U[i:i+2];t=(layer-1)*16+j
    quad([a[i],a[i+1],b[i+1],b[i]],tint0,9,0,[(u,t),(v,t),(v,t+1),(u,t+1)])
   a=b
  # One stepped cap belongs to the lower course; no coincident second
  # lip at the join. Keep a return down to the hull at the outer edges.
  for h in ([low,high] if layer==1 else [high]):
   edge=perimeter(h)
   for a,b in zip(edge,edge[1:]):
    def foot(p):return (p[0]*.984,p[1]-.055 if h>0 else p[1]+.055,p[2]*.96)
    quad([a,b,foot(b),foot(a)],0x36251b,2)
   rail(h,.076 if layer==1 else .057,binding,13)
   rail(h+.041,.031,cap,13)
   if h==high and layer==1:
    # Raised, worn timber rubbing band over a continuous backing plate.
    rail(h-.053,.081,0x3d2419 if eastStyle else 0x172531,0)
    rail(h-.107,.037,0x9b4526 if eastStyle else cap,13)
   if layer==1 and h>0:
    rail(h-.113,.062,bead,0)
    if not far:rail(h-.163,.022,cap)
  if layer==1:
   rail(.106,.106,0x3a2620 if eastStyle else 0x1d2629,0)
   rail(.227,.041,0x906334 if eastStyle else 0xb3804c,13)
  if layer==2:
   if eastStyle:
    rail(low+.274,.092,0x164841,13)
    rail(low+.375,.038,0xbf8a46,13)
   else:
    rail(low+.28,.082,0x182f3b,13)
    rail(low+.408,.034,0xab783e,13)
  for s in (-1,1):
   if layer==2 and eastStyle:paintedWave29(s,d+.062)
   # Narrow overlapping western strakes or heavier upright strapping.
   for x in cfg['strapStations']:
    r=cfg['straps']
    heights=[low+(high-low)*j/n for j in range(n+1)]
    for a,b in zip(heights,heights[1:]):
     def P(dx,y,z):return side(x+dx,y,s,d+z)
     quad([P(-r,a,.034),P(r,a,.034),P(r,b,.034),P(-r,b,.034)],0x36251e if eastStyle else 0x382f29,2)
     for k in (-r,r):
      quad([P(k,a,-.011),P(k,b,-.011),P(k,b,.034),P(k,a,.034)],0x28211d,2)
    if not far:
     for a,b in zip(heights,heights[1:]):
      if b>.04:peg(x,(a+b)*.5,s,d+.033,.045 if eastStyle else .035)
   if not far:
    count=34 if eastStyle else 43
    for i in range(count):
     x=-16.725+(i+.5)*34.35/count
     peg(x,high-.018,s,d+.066,.039)
   # Tapered shoes at the stem and counter.
   for x in (-16.78,17.61):
    path([side(x,low+(high-low)*j/n,s,d+.024)for j in range(n+1)],.081,binding,13,6)
    if not far:
     for j in range(n):peg(x,low+(high-low)*(j+.48)/n,s,d+.095,.046)
def rimArmor():
 if variant=='trader':
  collars29()
  return
 if variant=='line':
  forge15()
  return
 # Extract cut edges directly from the clipped armour, including fragments
 # crossing panel boundaries. On civilian hulls emit a separate rim for
 # each bank. Only an installed bank draws that rim, on the matching layer.
 for layer in (1,2):
  corners=np.frombuffer(parts[f'Armor {layer}'],dtype=[('pos','3f4'),('tag','u4'),('uv','2f4')])
  tris=corners['pos'].reshape(-1,3,3)[corners['tag'][::3]>>24==9]
  A=tris.reshape(-1,3); B=np.roll(tris,1,axis=1).reshape(-1,3)
  valid=(abs(A[:,2])>1.1)&(np.linalg.norm(B-A,axis=1)>.0001)
  order={}
  for i,(x,y) in enumerate(port_locations):
   for axis,q,w,other,h in [(0,x,W15,y,H15),(1,y,H15,x,W15)]:
    for hand in (-1,1):
     t=q+hand*w
     ok=valid&(abs(A[:,axis]-t)<.00001)&(abs(B[:,axis]-t)<.00001)
     ok&=(np.maximum(abs(A[:,1-axis]-other),abs(B[:,1-axis]-other))<h+.00001)
     if not ok.any():continue
     for a,b in zip(A[ok],B[ok]):
      order.setdefault(i//3 if east else -1,[]).append((a,b,axis,hand))
  for k,edges in order.items():
   start(f'Armor {layer} Rim {k}')
   corners={}
   for a,b,axis,hand in edges:
    s=1 if a[2]>0 else -1
    # Two edge directions meeting at a corner share a small hammered
    # gusset. Quantise keys only, keep the original position on the mesh.
    for point in (a,b):
     key=tuple(np.round(point,4))
     if key not in corners:corners[key]=[tuple(map(float,point)),{}]
     corners[key][1][axis]=hand
    def pos(p,r,z):
     v=list(map(float,p));v[axis]+=hand*r;v[2]+=s*z
     return tuple(v)
    for (r,z),(u,t),c,m in [((0,-.137),(0,.005),0x36271d,2),
                              ((0,.005),(.021,.031),int(armourSpec['edge'],16),2),
                              ((.021,.031),(.072,.014),int(armourSpec['binding'],16),13),
                              ((.072,.014),(.079,-.005),0x332720,2)]:
     quad([pos(a,r,z),pos(b,r,z),pos(b,u,t),pos(a,u,t)],c,m)
   for (x,y,z),dirs in corners.values():
    if len(dirs)!=2:continue
    sx,sy=dirs[0],dirs[1];sz=1 if z>0 else -1
    def C(u,v,d):return (x+u*sx,y+v*sy,z+d*sz)
    quad([C(0,0,.014),C(.079,0,.014),C(.079,.079,.014),C(0,.079,.014)],int(armourSpec['binding'],16),13)
    if not far:
     rod(C(.039,.039,-.009),C(.039,.039,.049),.029,int(armourSpec['bolt'],16),2,6,.02,cap=True)
