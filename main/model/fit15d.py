"""Fittings and the lighting plan specific to the two-decker. No gameplay stats."""
outfitD=json.loads((root/(variant+'.outfit.json')).read_text())
assert (outfitD['slot'],outfitD['code'],outfitD['key'])==(form.slot,_code,variant)
for x,z,dx,dz in outfitD['skylights']:
 assert abs(z)+dz+.1<min(deckHalf(x+dx),deckHalf(x-dx))
 for X0,y,Z0,a in _posts['watch']:
  assert max(abs(x-X0)-dx,abs(z-Z0)-dz)>outfitD['watchClearance']
(root/'lanternD.inc').write_text('constant float3 cornerLampD=float3('+','.join(map(str,outfitD['lantern']))+');\n')
def galleriesD(back):
 # Recess the sides of the balcony at its two returns, clear of the flagstaff.
 gallery(back,*outfitD["gallery"]["transom"],leaf,tarred,blue,0x93623c,0x995b25,ends=())
 for s in (-1,1):
  origin=back(0 if s<0 else 1,2,.055)
  # A copper-capped quarter lantern. The mast and its stay remain visible.
  x,y,z=outfitD['lantern'];z*=s
  rod(origin,(x,y-.36,z),.106,0x59371e,0,7)
  for a,b,r,R,c in [(-.43,-.30,.079,.24,shade),(-.30,-.235,.251,.257,leaf),
                     (-.235,.241,.20,.27,0xffc875),(.241,.30,.313,.29,leaf),
                     (.30,.51,.304,.086,0x23424a),(.51,.663,.115,.025,leaf)]:
   rod((x,y+a,z),(x,y+b,z),r,c,13,8,R,cap=True)
  if not far:
   for j in range(8):
    t=j*pi/4+.12
    rod((x+.205*cos(t),y-.25,z+.205*sin(t)),(x+.273*cos(t),y+.26,z+.273*sin(t)),.025,tarred,0,4)
   rod((x,y,z),(x,y+.034,z),.244,shade,13,8)
 # Projecting lower cornice, scalloped apron, cantilevered oak brackets.
 for i in range(9):
  a=i/9;b=(i+1)/9
  for h,d,r,c in [(-.10,.20,.075,leaf),(-.17,.16,.101,blue),(-.27,.115,.035,glint)]:
   rod(add(back(a,0,d),(0,h,0)),add(back(b,0,d),(0,h,0)),r,c,13,6)
  if not far:
   curve([add(back(a,0,.158),(0,-.23,0)),add(back((a+b)/2,0,.18),(0,-.56,0)),
          add(back(b,0,.158),(0,-.23,0))],.031,shade,13,6)
  for t in [a]:
   q=add(back(t,0,.06),(0,-.21,0))
   v=(-16.91,2.56,q[2]*.75)
   curve([q,add(q,(.49,-.58,0)),add(v,(-.34,.47,0)),v],.090,0x533423,0,6)
def fittingD():
 start('Quarterdeck and companionways')
 for x,z,dx,dz in outfitD['skylights']:
  decklight(x,z,dx,dz,level(x),0x77452b,0xd09646,tarred)
 for s in (-1,1):
  # The two timber gangboards leave the central grate, boat and watch free.
  def at(x,k,h):
   return (x,level(x)+h,s*(deckHalf(x)-k))
  for a,b in outfitD['gangways']:
   n=round((b-a)/.61)
   for i in range(n):
    u=a+(b-a)*i/n;v=a+(b-a)*(i+1)/n
    quad([at(u,.16,.285),at(v,.16,.285),at(v,.74,.285),at(u,.74,.285)],0x875738,1)
    quad([at(u,.74,.11),at(v,.74,.11),at(v,.74,.285),at(u,.74,.285)],0x443022,0)
    rod(at(u,.73,.295),at(v,.73,.295),.043,wood,0,5)
    rod(at(u,.211,.028),at(u,.727,.227),.065,oak,0,4)
    if not i%2:
     rod(at(u,.695,.295),at(u,.695,.79),.034,tarred)
     rod(at(u,.695,.75),at(u,.695,.83),.048,brass,2,5)
   rod(at(b,.695,.295),at(b,.695,.79),.036,tarred)
   line(at(a,.695,.79),at(b,.695,.79),.027,hemp,4)
  # Replace the row of studs with a recessed inset frieze.
  def band(x,h,d):return side(x,h,s,d)
  for j in range(5):
   x=-13.31+j*.94
   for h in [4.89,5.90]:
    rod(band(x-.48,h,.173),band(x+.48,h,.173),.05,leaf,13,5)
   for dx in [-.43,.43]:
    rod(band(x+dx,4.89,.14),band(x+dx,5.90,.14),.068,shade,13,5)
   quad([band(x-.42,4.94,.14),band(x+.42,4.94,.14),band(x+.42,5.84,.14),band(x-.42,5.84,.14)],blue,13)
   curve([band(x+.38,5.15,.175),band(x,6.07,.23),band(x-.38,5.15,.175)],.038,leaf,13,8)
   p=band(x,5.24,.19)
   rod(p,add(p,(0,0,s*.094)),.123,leaf,13,8,.074,cap=True)
  # Close the forward head with a slatted beakhead and visible curved knees.
  def lattice(t,v):
   x=17.34+t*4.62
   return (x,6.46+t*t*1.52+v*.11,s*(.779-.522*t)*v)
  for i in range(12):
   u=i/12;v=(i+1)/12
   rod(lattice(u,1),lattice(v,1),.069,tarred,0,6)
   rod(lattice(u,.0),lattice(u,1.),.058,0x75452b,0,4)
   if not far:
    for j in [.32,.68]:rod(lattice(u,j),lattice(v,j),.031,oak,0,4)
   if not i%2:
    rod(lattice(u,1),add(lattice(u,1),(0,.54,0)),.045,shade,13,5)
  curve([add(lattice(0,1),(0,.55,0)),(18.85,6.74,.64*s),(20.52,7.62,.41*s),(21.94,8.26,.31*s)],.074,leaf,13)
 # Actual gratings, dark coamings and built-up companionway doors.
 for sign in (-1,1):
  x=-8.39; y=level(-8.36)+.04; z=sign*1.86
  box((x+.039,y+.672,z),(.16,1.341,1.16),0x281913)
  for i in range(5):
   box((x+.13,y+.67,z+(i-2)*.19),(.067,1.21,.177),0x71482d,1)
  for k in (-1,1):
   box((x+.145,y+.662,z+.536*k),(.16,1.393,.106),blue,13)
   box((x+.2,y+.66+.422*k,z),(.057,.082,.99),0x362d24)
  box((x+.07,y+1.36,z),(.225,.141,1.27),leaf,13)
  rod((x+.16,y+.62,z+.32),(x+.288,y+.62,z+.32),.064,leaf,13,7,cap=True)
