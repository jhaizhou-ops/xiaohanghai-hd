"""29: wide iron leaves on independent vertical cramps and lacquered rubbing
timbers. The third mast, raised foredeck and rudder follow the original loft.
Both skins have the same coverage. The normal battery clipper saves the cut
pieces for each empty bank, so an unarmed ship has continuous iron again."""
from math import ceil
from functools import lru_cache
def shell29():
 cfg=armourSpec['forged']
 red,green,black,gold=0x842c1b,0x164841,0x241f1c,0xc79751
 steel=0x434442
 fleet=variant!='trader'
 if fleet:red,gold,steel=frameTint,fillet,wash
 levels=cfg['courses']
 if fleetHull:holes=[seat for group in banks34 for seat in group]
 elif not fleet or east:holes=[p for bank in eastRows() for p in bank]
 elif iberian:holes=[p for bank in port_rows(variant) for p in bank]
 else:holes=[(x+a,h) for x,h in _ship['guns'] for a in (-1.10,0,1.10)]
 if _code in (5,14):holes.extend((x,holes[0][1]) for x in (outfit14['closed'] if _code==14 else [-13.04,-11.59,-10.12,-1.23,0,1.23,10.12,11.59,13.04]))

 positions=sorted(set([i*.5 for i in range(-34,37,2 if far and fleet else 1)]+form.stations))
 def bend(x,h):
  # Make the two gun courses level between batteries, then rise with
  # the deck at the ends, leaving the eye and the gallery exposed.
  t=min(1,max(0,(abs(x)-9.5)/5.55))
  if fleet:
   # Keep the active course flat at every battery before the sheer rises.
   fraction=.56 if _code==6 else .10 if east else .22
   return (fraction+(1.-fraction)*t*t*(3.-2.*t))*min(1.,max(0.,(h+.34)/(levels[-1]+.34)))
  return (.18+.82*t*t*(3-2*t))*max(0,min(1,(h+.44)/3.7))
 @lru_cache(None)
 def skin(x,h):
  y=h+depth(x)*bend(x,h)
  # Map back to an unwarped hull station at this height. Near the ends
  # use loft coordinates so the ends follow the forefoot and sternpost.
  a=min(1,max(0,(abs(x)-9.6)/5.75))
  u=x
  for i in range(5):u=x+(u-form.x(u,y))*(1-a)
  L=h
  for i in range(5):L+=y-form.height(u,L)
  X,_,Z=side(u,L,1)
  return X,y,Z
 global traderFace
 traderFace=skin
 def P(x,h,w):
  X,Y,Z=skin(x,h)
  # Narrow the plates at the foot of the bow and below the stern lights.
  taper=max(.44,1.-.11*max(0.,abs(x)-13.1))
  return X,Y,sign*(Z+taper*w)
 def hoop(y,d):
  nonlocal sign
  sign=-1
  pts=[P(x,y,d)for x in positions];bow=pts[-1];stern=pts[0]
  if variant=='coaster':
   pts.extend((bow[0]+.82*d*(1-u**4),bow[1],-u*bow[2]) for u in (-.75,-.5,-.25,0,.25,.5,.75))
  else:pts.append((bow[0]+d*.82,bow[1],0.))
  sign=1
  pts.extend(P(x,y,d)for x in reversed(positions))
  return pts+[(stern[0]-.69*d*(1.-u**4),stern[1],-u*stern[2])for u in (.75,.5,.25,0,-.25,-.5,-.75)]
 def join(a,b,color,mat=2):
  for i in range(len(a)):
   face=[a[i-1],a[i],b[i],b[i-1]]
   if mat==9:quad(face,color,mat,0,[(float(serial),32.+stage)]*4)
   else:quad(face,color,mat)
 def fastening(x,h,w,r=.046):
  p=P(x,h,w)
  rod(add(p,(0,0,-.019*sign)),add(p,(0,0,.027*sign)),r,0xb28a52,2,6,.74*r,cap=True)
 def plank(l,r,b,t,delta):
  nonlocal serial
  serial+=1
  # One panel with a complete back, shoulders and four rounded corners.
  # The pitch of joints is independent of the tessellation at each LOD.
  D=faceD+delta
  n=max(2,ceil((r-l)/(.69 if not far else 1.1)))
  m=2
  def point(u,v,d):
   x=l+u*(r-l);h=b+v*(t-b)
   relief=0. if d==back else (.5-v)*.027+.008*sin(u*pi)*sin(v*pi)
   return P(x,h,d+relief)
  def boxring(g,d):
   u=g/(r-l);v=g/(t-b)
   p=lambda i,j:point(u+i*(1-2*u)/n,v+j*(1-2*v)/m,d)
   return [p(i,0) for i in range(n)]+[p(n,j)for j in range(m)]+[p(n-i,m)for i in range(n)]+[p(0,m-j)for j in range(m)]
  def plan(g,d,front):
   u=g/(r-l);v=g/(t-b)
   pts=[[point(u+i*(1-2*u)/n,v+j*(1-2*v)/m,d) for j in range(m+1)]for i in range(n+1)]
   for i in range(n):
    for j in range(m):
     q=[pts[i][j],pts[i+1][j],pts[i+1][j+1],pts[i][j+1]]
     if front:quad(q,steel,9,0,[(float(serial),32.+stage)]*4)
     else:quad(q[::-1],black,2)
  a=boxring(-.009,back);b0=boxring(.012,D-.035);c=boxring(.041,D)
  join(a,b0,black);join(b0,c,0x646258)
  plan(.041,D,True);plan(-.009,back,False)
  if not far:
   for x in [l+.118,r-.118]:
    for y in [b+.112,t-.112]:
     # Never leave half a bolt inside the aperture or a moving hinge.
     if any(abs(x-px)<.585 and abs(y-py)<.615 for px,py in holes):continue
     if y>.02:fastening(x,y,D+.013,.038)
 def rail(b,t,depth0,depth1,color,mat=13):
  # This profile turns the bow and transom as one continuous course.
  crosspoints=[(b,depth0),(b,depth1-.027),(b+.025,depth1),(t-.025,depth1),(t,depth1-.027),(t,depth0)]
  if fleet and far:crosspoints=[(b,depth0),(b,depth1),(t,depth1),(t,depth0)]
  rows=[hoop(h,w) for h,w in crosspoints]
  for a,z in zip(rows,rows[1:]):join(a,z,color,mat)
 def cramp(x,w,low,high,d):
  # Upright blackened clamps align with bulkhead stations. Each wider
  # foot lands on the lower beam and carries a diamond-shaped washer.
  n=max(3,int((high-low)/.38))
  def section(y):
   return [P(x+k*w,y,z)for k,z in [(-1,d-.09),(-1,d-.019),(-.7,d),(.7,d),(1,d-.019),(1,d-.09)]]
  a=section(low)
  for j in range(n):
   z=section(low+(high-low)*(j+1)/n)
   join(a,z,0x312d27);a=z
  if stage==2 and not far:
   # The cold edge of each cramp has a thinner hammered crest.
   path([P(x,low+(high-low)*j/n,d+.008)for j in range(n+1)],.021,0x535150,2,4)
  for h in (low+.141,high-.141):
   corner=((-1,0),(0,1),(1,0),(0,-1)) if east else ((-1,-.63),(-1,.63),(1,.63),(1,-.63))
   quad([P(x+u*w*1.28,h+v*.119,d+.007)for u,v in corner],0x916437,2)
   fastening(x,h,d+.019,.047)
 sign=-1
 for stage in [1,2]:
  serial=0
  back,bed,faceD=cfg['sheets'][stage-1]
  start('Armor '+str(stage))
  # Continuous closed backing in both fits. Each has an identical upper
  # and lower height at every station, with the second backing outboard.
  count=14 if not far else 11
  a=hoop(levels[0],bed)
  for j in range(1,count+1):
   z=hoop(levels[0]+(levels[-1]-levels[0])*j/count,bed)
   join(a,z,black,9);a=z
  start('Armor %d Plates'%stage)
  for sign in (-1,1):
   for row,(b,t) in enumerate(zip(levels,levels[1:])):
    # Long, hand-laid planks. Two offset runs across an armed port
    # course; never carry a vertical seam through the centre of a port.
    if fleet:
     n=divisions+(1 if stage==2 else 0)+(row%2)
     shift=(.238 if row%2 else -.238)*(1 if stage==1 else -1)
     cuts=[-17]
     for j in range(1,n):
      x=-17+35*(j+shift)/n
      # Route seams between frames, off the middle of moving leaves.
      for px,py in holes:
       if b-.22<py<t+.22 and abs(px-x)<.51:x=px+(.53 if x>px else -.53)
      if cuts[-1]+.68<x<17.32:cuts.append(x)
     cuts.append(18)
    elif row in (2,4):
     cuts=[-17,-14.74,-12.12,-9.48,-5.38,-2.61,.45,3.32,5.38,9.48,12.12,14.74,18] if stage==1 else [-17,-15.76,-13.12,-9.97,-8.045,-5.12,-1.88,1.88,5.12,8.045,9.97,13.12,15.76,18]
    else:
     n=14 if stage==1 else 12
     cuts=[-17]+[-17+35*(i+(.19 if row%2 else -.23)*(1 if stage==1 else -1))/n for i in range(1,n)]+[18]
    for j,(l,r) in enumerate(zip(cuts,cuts[1:])):
     plank(l,r,b,t,.008*sin(7.89*j+row*1.8))
  # Formed shoes at both ends. The counter returns lie inside the rudder
  # guide and align with the actual outer plate at every corner.
  for x in (-17,18):
   def sweep(h,u,w):
    X,Y,Z=skin(x,h)
    taper=max(.44,1.-.11*max(0.,abs(x)-13.1))
    return (X+(-.69 if x<0 else .82)*w*(1.-.926*u**4),Y,u*(Z+taper*w))
   for b,t in zip(levels,levels[1:]):
    for i in range(10):
     u=i/5-1;v=u+.2
     quad([sweep(b,u,faceD),sweep(b,v,faceD),sweep(t,v,faceD),sweep(t,u,faceD)],steel,9,0,[(float(400+i),32.+stage)]*4)
     rod(sweep(b,u,faceD),sweep(b,v,faceD),.042,black,0,5)
     if not i%2:rod(sweep(b,u,faceD),sweep(t,u,faceD),.038,black,0,5)
   for sign in [-1,1]:
    path([sweep(h,sign,faceD)for h in levels],.094,red,13,6)
  start('Armor %d Bindings'%stage)
  if fleet:
   bindFleet(stage,back,faceD,rail,cramp,P,fastening,None)
   for sign in (-1,1):bindFleet(stage,back,faceD,rail,cramp,P,fastening,sign)
   continue
  rail(.119,.261,back,faceD+.059,black,0)
  rail(2.2,2.45,back,faceD+.094,red)
  rail(2.45,2.594,back,faceD+.063,green)
  rail(2.546,2.61,faceD+.016,faceD+.079,gold)
  rail(4.072,4.18,back,faceD+.044,red)
  rail(4.159,4.221,faceD-.042,faceD+.066,gold)
  if stage==2:
   rail(.206,.306,faceD-.036,faceD+.117,0x31271f,0)
   rail(2.154,2.34,faceD-.026,faceD+.198,0x3e2918,0)
   rail(2.248,2.311,faceD+.145,faceD+.219,gold)
  for sign in [-1,1]:
   for x in (cfg['under'] if stage==1 else cfg['outer']):
    d=faceD+(.048 if stage==1 else .095)
    w=.056 if stage==1 else .102
    cramp(x,w,.287,2.18,d)
    cramp(x,w,2.599,4.113,d)
    if stage==2:
     # A vermilion saddle straddles the waist; small gilt corner caps.
     quad([P(x+u,2.38+v,d+.135)for u,v in [(-.123,0),(0,.141),(.123,0),(0,-.141)]],red,13)
     fastening(x,2.38,d+.15,.056)
     for offset in (-.17,.17):
      fasting=P(x+offset,2.275,faceD+.212)
      rod(fasting,add(fasting,(0,0,sign*.036)),.037,0x95734a,2,5,.021,cap=True)
def collars29():
 # Follow the true cut at every corner; omitted ports get their exact
 # curved plate fragments back through the normal shutter path.
 skin=np.frombuffer(next(iter(parts.values())),dtype='6f4')[:,:3].astype(float)
 @lru_cache(None)
 def rib(y):return slice_mesh(skin,y).T
 for stage in (1,2):
  D=armourSpec['forged']['sheets'][stage-1][-1]
  ringsByBank=enumerate(banks34) if fleetHull else enumerate(oceanBanks) if lateenHull else enumerate(eastRows()) if east else [(-1,port_locations)]
  for bank,ports in ringsByBank:
   start(f'Armor {stage} Rim {bank}')
   for x,y in ports:
    for s in (-1,1):
     def P(a,b,d):return (x+a,y+b,s*((flatBeam if fleetHull and sweeper else float(np.interp(x+a,*rib(y+b))))+d))
     def loop(t,d):
      a=W15+t;b=H15+t
      return [P(u*a,v*b,d)for u,v in [(-1,-1),(0,-1),(1,-1),(1,0),(1,1),(0,1),(-1,1),(-1,0)]]
     rings=[loop(0,.00 if stage==1 else .176),loop(0,D+.027),loop(.029,D+.052),loop(.081,D+.052),loop(.097,D-.058)]
     frame=(0x28221a,0xba8942,0x7d2618,0x42281b) if variant=='trader' else (0x211e19,fillet,frameTint,0x33251b)
     for (a,b),c,m in zip(zip(rings,rings[1:]),frame,(2,2,13,2)):
      for i in range(8):quad([a[i-1],a[i],b[i],b[i-1]],c,m)
     for u in (-1,1):
      for v in (-1,1):
       p=P(u*(W15+.054),v*(H15+.051),D+.05)
       rod(p,add(p,(0,0,s*.031)),.043,0xa77737,2,6,.027,cap=True)

def liftOrnament29(start):
 for i in range(start,len(buf),24):
  struct.pack_into('<f',buf,i+20,-92.)
