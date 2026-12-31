"""Applied, individually formed armour plates for the two-decker.
The backing, the plate layer and the moulded window throat are distinct
surfaces. u is longitudinal and h vertical, except on the counter return.
"""
from functools import lru_cache
from math import ceil
import re
def lining15():
 # One foundation for the full side. The lower and upper courses share a ring.
 global surface15,surface15_section
 skin=np.frombuffer(next(iter(parts.values())),dtype='6f4')[:,:3].astype(float)
 @lru_cache(None)
 def offsets(y):
  return slice_mesh(skin,y).T
 @lru_cache(None)
 def surface(u,h):
  # Keep the aperture centres and corners in true gun coordinates.
  # Fan the short end plates into the actual stem and the sternpost.
  end=max(0,(u-13.86)/4.14,(-13.86-u)/3.14)
  rise=depth(u)*end
  if h>4.041:rise+=depth(u)*(1.-end)*min(1,(h-4.041)/.077)
  y=h+rise*max(0,min(1,(h+1.2)/3.25))
  # Beyond deck height only the quarter or beak remains in a section.
  X,Z=offsets(round(min(y,form.deck-.004),4))
  x=u if not end else ((1-end)*13.86+X[-1]*end if u>0 else -(1-end)*13.86+X[0]*end)
  z=float(np.interp(x,X,Z))
  return (x,y,z)
 surface15_section=offsets
 surface15=surface
 H=armourSpec['height']
 for layer in (1,2):
  start('Armor 1 Bed '+str(layer))
  def ring(h):
   U=sorted(set([i/2 for i in range(-34,37)]+[-13.86,13.86]))
   half=[surface(x,h)for x in U]
   stern=half[0];nose=half[-1]
   return ([(x,y,-z-.096)for x,y,z in half]+[(nose[0]+.16,nose[1],0)]+
     [(x,y,z+.096) for x,y,z in reversed(half)]+
     [(stern[0]-.128*(1.-t**4),stern[1],(stern[2]+.096)*t) for t in (.75,.5,.25,0,-.25,-.5,-.75)])
  count=armourSpec['rowCount'][layer-1]
  lo,hi=H[layer-1:layer+1]
  a=ring(lo)
  for j in range(count):
   b=ring(lo+(hi-lo)*(j+1)/count if j+1<count else hi)
   for k in range(len(a)):quad([a[k-1],a[k],b[k],b[k-1]],0x201a16,9,0,[(0.,1.)]*4)
   a=b

def forge15():
 global buf
 spec=armourSpec['forged']
 outboard=spec["face"]
 black=0x201c18
 brass=0xb38a51
 timber=0x4e301e
 ink=0x15242e
 rim=0x453427
 steel=0x494a43
 heights=armourSpec['height']
 points15=surface15
 plateID=0
 def node(u,h,w):
  x,y,z=points15(u,h)
  return x,y,s*(z+w)
 def stud(p,R,bright=False):
  # A cold-headed fastener: foot, truncated head and domed crown.
  x,y,z=p
  colour=brass if bright else steel
  N=6 if not far else 4
  def q(k,t,r):
   angle=2*pi*k/N
   return x+R*r*cos(angle),y+R*r*sin(angle),z+s*t*R
  for i in range(N):
   a=q(i,-.24,1.1);b=q(i+1,-.24,1.1)
   c=q(i+1,.4,.78);d=q(i,.4,.78)
   if not far:quad([a,b,c,d],colour,2)
   tri([d,c,(x,y,z+s*R*.72)] if not far else [a,b,(x,y,z+s*R*.72)],colour,2)
 def rect(l,r,b,t):
  return [(l,b),((l+r)*.5,b),(r,b),(r,(b+t)*.5),(r,t),((l+r)*.5,t),(l,t),(l,(b+t)*.5)]
 def join(a,b,col,mat,flip=False):
  for i in range(len(a)):
   face=[a[i-1],a[i],b[i],b[i-1]]
   if flip:face.reverse()
   if mat==9:
    # UV carries a fixed plate serial and layer, never a painted seam.
    quad(face,col,mat,0,[(plateID+1.,32.+stage)]*4)
   else:quad(face,col,mat)
 def slab(l,r,low,high,D,port=None):
  nonlocal plateID
  plateID+=1
  # Shallow overlap: recessed heels extend past both face margins, with
  # the bottom edge standing proud of the upper lap below it.
  split=.012
  slope=.029 if not port else .012
  backZ=.064 if stage==1 else outboard[layer-1]-.014
  def thickness(h):return D+slope*(.5-(h-low)/(high-low))
  def outer(inset,step,back=False):
   return [node(x,h,backZ if back else thickness(h)+step)
     for x,h in rect(l+inset,r-inset,low+inset,high-inset)]
  sole=outer(-.014,0,True)
  apron=outer(split,-.039)
  crown=outer(.047,0)
  color=int(armourSpec['iron'][stage-1],16)
  join(sole,apron,black,2)
  join(apron,crown,0x696b66 if stage==1 else 0x81827c,2)
  if port:
   x,y=port
   def hollow(gap,d,back=False):
    return [node(u,h,backZ if back else thickness(h)+d)
      for u,h in rect(x-W15-gap,x+W15+gap,y-H15-gap,y+H15+gap)]
   throat=hollow(.008,-.038);edge=hollow(.037,0);inner=hollow(.008,0,True)
   join(crown,edge,color,9)
   join(edge,throat,brass,2)
   join(throat,inner,black,2)
   join(inner,sole,black,2)
  else:
   cx=(l+r)*.5;cy=(low+high)*.5
   centre=node(cx,cy,D+.008)
   heel=node(cx,cy,backZ)
   for v in range(8):
    tri([crown[v-1],crown[v],centre],color,9,0,[(plateID+1.,32.+stage)]*3)
    tri([sole[v],sole[v-1],heel],black,2)
  if port:
   # The corner dogs fasten the liner. These larger peened bolts carry
   # the plate itself, in the lands between adjacent ports.
   for edge,sg in ((l,1),(r,-1)):
    u=edge+sg*.087
    if abs(u-x)<.57:continue
    for delta in ((-.295,.295) if not far else (0.,)):
     stud(node(u,y+delta,thickness(y+delta)+.012),.046,True)
   return
  for u in (l+.124,r-.124):
   for h in (low+.124,high-.123):
    if far and (h>low+.2 or low<0):continue
    stud(node(u,h,thickness(h)+.007),.041 if not far else .053,layer==2)
 def run(l,r,b,t,offset,depth0,color,mat=2,bevel=.025):
  # Closed bevelled cross section swept through the same curvature as the shell.
  N=max(1,ceil((r-l)/(.48 if not far else .75)))
  def section(u):
   return [node(u,y,z)for y,z in [(b,offset),(b,depth0-bevel),(b+bevel,depth0),(t-bevel,depth0),(t,depth0-bevel),(t,offset)]]
  for j in range(N+1):
   a=section(l+(r-l)*j/N)
   if j:join(last,a,color,mat)
   if j==0 or j==N:
    for k in range(1,5):tri([a[0],a[k],a[k+1]],color,mat)
   last=a
 def collar(x,y,d):
  # Throat returns, stepped sill, header and four corner dogs. The innermost
  # contour is identical to the gun-shop cut, down to its projection axes.
  def loop(w,t):
   return [node(X,Y,t)for X,Y in rect(x-W15-w,x+W15+w,y-H15-w,y+H15+w)]
  profile=[(0.,-.032 if stage==1 else spec["face"][layer-1]), (0.,d+.018),(.026,d+.051),(.071,d+.051),(.093,d+.024),(.093,d-.058)]
  for (a,b),(u,v),col in zip(profile,profile[1:],(0x36271b,brass,ink,0x816242,black)):
   join(loop(a,b),loop(u,v),col,2)
  if not far:
   for sx in (-1,1):
    for sy in (-1,1):
     # A forged L fastens each frame independently of the panel joints.
     for w in (0,1):
      def bracket(u):
       return node(x+sx*(W15+(.047 if w==0 else .048-u)),y+sy*(H15+(.048-u if w==0 else .047)),d+.058)
      rod(bracket(0),bracket(.15),.025,brass,2,4)
     stud(node(x+sx*(W15+.052),y+sy*(H15+.052),d+.067),.037,True)
 def edges(a,b,span,phase):
  n=max(1,round((b-a)/span))
  return [a]+[a+(b-a)*(i+phase)/n for i in range(1,n)]+[b]
 def field(a,b,lo,hi,D,span=1.93,phase=0):
  cuts=edges(a,b,span,phase)
  for j,(u,t) in enumerate(zip(cuts,cuts[1:])):
   slab(u,t,lo,hi,D+.009*sin(7.22*j+1.13*a))
 def bank(x,height):
  # A solid bored cassette around each opening. Fill the remaining spans
  # with short blanks so seams never continue through a shutter or hinge.
  centers=sorted(a for a,b in port_locations if b==height)
  bottom,top=(.927,2.103) if layer==1 else (3.046,heights[2])
  cursor=-13.86
  for i,a in enumerate(centers):
   left=a-.596 if (i==0 or a-centers[i-1]>2.21) else .5*(centers[i-1]+a)
   right=a+.596 if i==len(centers)-1 or centers[i+1]-a>2.21 else .5*(a+centers[i+1])
   if left-cursor>.29:field(cursor,left,bottom,top,x)
   else:left=cursor
   if i==len(centers)-1 and 13.86-right<.37:right=13.86
   # The second plate spans the same hole but its lands bridge the
   # first seam. Keep a minimum width at the closely spaced stern ports.
   if stage==2 and i+1<len(centers):
    available=min(centers[i+1]-right,right-a)-.548
    right+=(-1 if i%2 else 1)*max(0,min(.125,available))
   slab(left,right,bottom,top,x,(a,height))
   cursor=right
  if 13.86-cursor>.29:field(cursor,13.86,bottom,top,x)
 def tier(surface):
  # Two vertical runs form one complete tier. The outer tier carries
  # heavier ties and a projecting wale at the height of the parting seam.
  if stage==1:
   if layer==1:
    run(-17,18,2.106,2.384,.057,.274,ink,2,.031)
    run(-17,18,2.21,2.274,.259,.293,steel,2,.013)
    run(-17,18,.095,.212,.084,.241,ink,2,.021)
    for k in range(-13,14):stud(node(k*1.221,2.24,.30),.047)
   else:
    run(-17,18,2.961,3.039,.079,.233,ink,2,.012)
    run(-17,18,4.092,4.172,.083,.238,ink,2,.018)
  elif layer==1:
   run(-17,18,2.09,2.355,.264,.511,timber,0,.044)
   run(-17,18,2.142,2.301,.479,.541,ink,2,.026)
   run(-17,18,2.304,2.346,.474,.536,brass,2,.009)
   run(-17,18,2.345,2.392,.047,.43,0x875536,0,.011)
   run(-17,18,.038,.243,.083,.398,ink,2,.036)
   run(-17,18,.258,.302,.087,.351,brass,2,.012)
   for k in range(-11,12):
    x=k*1.48
    run(x-.074,x+.074,2.108,2.343,.42,.57,steel,2,.019)
    stud(node(x,2.22,.58),.046,True)
    if not far:stud(node(x+.73,2.224,.541),.039)
  else:
   run(-17,18,2.36,2.51,.191,.445,ink,2,.027)
   run(-17,18,2.94,3.04,.19,.427,ink,2,.025)
   run(-17,18,2.982,3.025,.395,.443,brass,2,.011)
   run(-17,18,4.097,4.181,.19,.425,ink,2,.02)
  if s==1:return
  for end in (-17,18):
   # Scarfed cap across the cutwater and counter, including the broad wale.
   sign=1 if end==18 else -1
   def crossend(h,w,k):
    x,y,z=points15(end,h)
    w*=.684 if stage==1 else 1.31
    return x+sign*w*(1-.59*k**4),y,k*(z+w)
   lo,hi=heights[layer-1:layer+1]
   for j in range(5 if layer==1 else 3):
    n=5 if layer==1 else 3
    b=lo+(hi-lo)*j/n;t=lo+(hi-lo)*(j+1)/n
    for k in range(8):
     def P(i,h,width):return crossend(h,width,i/4-1)
     quad([P(k,b,.266),P(k+1,b,.266),P(k+1,t,.266),P(k,t,.266)],surface,9,0,[(j+67.,32.+stage)]*4)
     rod(P(k,b,.27),P(k+1,b,.27),.039,ink,2,4)
     if k%2==0:rod(P(k,b,.27),P(k,t,.27),.051,ink,2,4)
   # The counter and the cutwater wrap back onto the last side plate.
   for hand in (-1,1):
    for j in range(12):
     b=lo+(hi-lo)*j/12;t=lo+(hi-lo)*(j+1)/12
     def corner(y):
      x,y,z=points15(end,y)
      return (x-sign*.092,y,hand*(z+(.147 if stage==1 else .31)))
     quad([corner(b),corner(t),crossend(t,.266,hand),crossend(b,.266,hand)],ink,2)
   for h,r,w,c in ([(2.217,.143,.403,ink),(2.33,.038,.413,brass),(.121,.095,.314,ink)] if layer==1 else [(4.124,.067,.284,brass)]):
    path([crossend(h,w,j/6) for j in range(-6,7)],r,c,2,6)
   for j in (-1,1):
    for b,h in ([(lo,.15),(.15,2.23)] if layer==1 else [(2.23,hi)]):
     path([crossend(b+(h-b)*k/5,.287,j)for k in range(6)],.103,ink,2,6)
 for stage,depths in enumerate((outboard,spec['reinforcement']),1):
  # Both installations cover the whole working side, including both rows
  # of guns. The inner set remains installed under the extra iron.
  start(f'Armor {stage} Plates')
  for layer,D in enumerate(depths,1):
   first=stage==1
   for s in (-1,1):
    if layer==1:
     field(-17,18,heights[0],-.89 if first else -.72,D-.029,2.31 if first else 1.92)
     field(-17,18,-.89 if first else -.72,.096 if first else .143,D-.018,2.16 if first else 1.87,.34 if first else -.27)
     field(-17,18,.096 if first else .143,.927,D+.009,1.84 if first else 2.23,-.13 if first else .25)
    else:
     field(-17,18,2.367,3.046,D-.005,2.137 if first else 1.86,.27 if first else -.17)
    b,h=(.927,2.103) if layer==1 else (3.046,heights[2])
    field(-17,-13.86,b,h,D,1.26 if first else 1.05)
    field(13.86,18,b,h,D,1.26 if first else .99)
    bank(D,1.51 if layer==1 else 3.62)
  start(f'Armor {stage} Walings')
  for layer in (1,2):
   for s in (-1,1):
    tier(int(armourSpec['iron'][stage-1],16))
    if stage==2:
     # Tie plates, splayed feet and iron dogs bind the two courses.
     if layer==2:
      for i in range(-10,11):
       x=1.52*i+.37
       run(x-.062,x+.062,2.46,2.97,.31,.412,steel,2,.021)
       for h in (2.548,2.88):stud(node(x,h,.414),.046,True)
     else:
      for i in range(-10,11):
       x=1.52*i-.31
       run(x-.058,x+.058,.147,.906,.316,.431,steel,2,.026)
       for h in (.337,.797):stud(node(x,h,.433),.048,True)
  if not far:
   start(f'Armor {stage} Fairleads')
   for x,y,z in np.array([list(map(float,row.split(','))) for row in re.findall(r'float3\((.*?)\)',(root/'linePorts.inc').read_text())]):
    if y<2.5:continue
    sideSign=1 if z>0 else -1
    xx,zz=surface15_section(y+.828)
    for dx in (-.324,.324):
     p=(x+dx,y+.828,sideSign*float(np.interp(x+dx,xx,zz)))
     rod(add(p,(0,0,sideSign*(0 if stage==1 else .145))),add(p,(0,0,sideSign*(.16 if stage==1 else .323))),.057,black,2,6,.075,cap=True)
  start(f'Armor {stage} Rim -1')
  for s in (-1,1):
   for x,y in port_locations:collar(x,y,depths[0 if y<2.5 else 1])
