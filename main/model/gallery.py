"""Crowned stern and strake patterns in the yard's hull coordinates."""
leaf=0xf1be62
shadeGold=0xba7c34
enamel=0x163954
lacquer=0x932e22
glass=0x214753
honey=0xffc875
def moulding(points,r,c=leaf,n=5):
 for a,b in zip(points,points[1:]): rod(a,b,r,c,n,m=13,cap=False)
def gallery():
 # Two bowed window tiers. The knee brackets seat on the existing transom.
 group('12 Crown gallery')
 def point(z,y,depth=0):
  return (-17.51-.44*(1-(z/3.26)**2)-depth,y,z)
 for y,w in [(6.42,3.08),(8.02,3.3),(9.65,3.18)]:
  row=[point(w*i/6,y,.13) for i in range(-6,7)]
  for a,b in zip(row,row[1:]):
   quad(a,b,(-16.96,y,b[2]*.77),(-16.96,y,a[2]*.77),oak)
   quad(a,b,add(b,(0,-.25,0)),add(a,(0,-.25,0)),lacquer,13)
  moulding(row,.086)
  if not far:moulding([add(a,(0,-.24,0)) for a in row],.052,shadeGold)
 for level in range(2):
  y=6.46+1.59*level
  for j in range(-3,4):
   z=j*.866
   def pane(x,h,r=0):return point(z+x,y+h,r)
   def face(x,h,a,b,c,d):
    quad(pane(x,h,d),pane(a,h,d),pane(a,b,d),pane(x,b,d),c,13)
   face(-.435,-.06,.435,1.42,enamel,-.04)
   face(-.338,.127,.338,.97,glass,.025)
   arch=[pane(.34*cos(k*pi/6),.97+.26*sin(k*pi/6),.035) for k in range(7)]
   for a,b in zip(arch,arch[1:]):tri(pane(0,.964,.03),a,b,glass,13)
   moulding([pane(-.387,.01,.07),pane(-.387,1.33,.07)],.061)
   if not far:
    moulding(arch,.063 if level else .052,leaf if level else shadeGold)
    moulding([pane(0,.13,.051),pane(0,1.21,.051)],.026,shadeGold,4)
    moulding([pane(-.34,.64,.06),pane(.34,.64,.06)],.027,leaf,4)
    box(pane(-.387,1.29,.07),(.22,.176,.195),leaf,13)
  for side in (-1,1):
   outer=point(3.04*side,y)
   edge=skin(-15.9,y-sheer(-15.9),side,.22)
   quad(outer,edge,add(edge,(0,1.36,0)),add(outer,(0,1.36,0)),enamel,13)
   moulding([outer,add(outer,(0,1.39,0))],.117)
   moulding([outer,edge],.085)
   if not far:
    for u in [.25,.5,.75]:
     a=interp(outer,edge,u)
     moulding([a,add(a,(0,1.33,0))],.056,shadeGold)
 # Clear both gun axes at z=+/-1.27, y=10.39.
 for s in (-1,1):
  z=s*2.78
  for k in [1.93,2.79]:
   path([(-17.22,5.28,s*k*.8),point(s*k,6.2),point(s*k,9.64)],.127,oak)
  x=point(z,9.64)[0]
  moulding([(x,9.56,z),(x,10.7,z)],.108)
  for y,r,t,h,c in [(10.31,.16,.34,.21,shadeGold),(10.52,.28,.3,.67,honey),(11.19,.38,.11,.29,leaf),(11.48,.106,.021,.27,leaf)]:
   rod((x,y,z),(x,y+h,z),r,c,8,t,13)
  if not far:
   for k in range(6):
    a=k*pi/3
    moulding([(x+.3*cos(a),h,z+.3*sin(a)) for h in (10.5,11.22)],.035,shadeGold,4)
  moulding([point(z,10.19),point(s*2.26,10.06),point(s*1.79,9.89),point(s*.65,9.89)],.128)
  for k in range(4):
   z=s*(1.82+.22*k)
   moulding([point(z,9.58),point(z,9.92+.075*k)],.065)
 # Eight-point wind rose, with alternating facets. No overlapping medallions.
 cy=10.34
 def polar(t,r,depth=0):return (-18.02-depth,cy+r*sin(t),r*cos(t))
 rod((-17.36,cy,0),(-18.0,cy,0),.76,enamel,24,.94,13)
 rod((-18.,cy,0),(-18.06,cy,0),.88,enamel,24,.88,13)
 moulding([polar(i*pi/14,.92,.03)for i in range(29)],.085)
 for j in range(8):
  a=j*pi/4
  tip=polar(a,.85 if j%2==0 else .59,.095)
  for s in (-1,1):tri(polar(0,0,.255),tip,polar(a+s*pi/8,.233,.09),leaf if s>0 else shadeGold,13)
 for s in (-1,1):
  moulding([polar(pi/2+s*t,.91+.44*t)for t in [0,.17,.34,.51,.68]],.073)
 rod((-18.02,11.22,0),(-18.02,11.85,0),.198,leaf,6,.012,13)

 carved_stern(point,polar)

def livery():
 group('13 Painted strakes')
 for start,end,y,n in [(-16.98,-7,5.69,12),(10.71,17.93,5.39,10)]:
  sideband(start,end,y-.248,y+.248,enamel,.174,13)
  for s in [-1,1]:
   def at(i,h,offset=.215):return skin(start+(end-start)*i/n,y+h,s,offset)
   for side in [-1,1]:
    moulding([at(j,.245*side) for j in range(n+1)],.051)
   for j in range(n):
    north,south=at(j+.5,.22),at(j+.5,-.22)
    tri(at(j,0),north,south,leaf,13)
    tri(north,at(j+1,0),south,shadeGold,13)
    if not far:
     quad(at(j+.25,0,.243),at(j+.5,.125,.243),at(j+.75,0,.243),at(j+.5,-.125,.243),lacquer,13)
 for s in (-1,1):
  # Raised curved caps double as supports for the lantern gallery.
  for j in range(4):
   x=-16.4+j*.962
   def side(u,h,w=.36):return skin(x+u,6.83+h,s,w)
   for w,h,c,d in [(.46,.52,leaf,.32),(.38,.431,glass,.38)]:
    quad(side(-w,-h,d),side(w,-h,d),side(w,h,d),side(-w,h,d),c,13)
   if not far:
    for u in [-.128,.128]:moulding([side(u,-.46,.408),side(u,.46,.408)],.027,shadeGold,4)
    moulding([side(-.36,0,.41),side(.36,0,.41)],.037,leaf,4)
  for h in (6.21,7.45):
   moulding([skin(x,h,s,.32)for x in [-17,-16,-14,-12.54]],.09)
  for x in (-16.91,-15.91,-14.95,-13.99,-13.02):
   moulding([skin(x,y,s,.275)for y in [5.99,6.42,7.47,7.66]],.084,shadeGold)
 # The painted ribbon sits above the top battery, even in the armoured outfit.
 sideband(-16.99,17.99,3.95,4.39,enamel,.203,13)
 for s in [-1,1]:
  for h in [3.94,4.395]:moulding([skin(x,h,s,.222) for x in locs],.044)
  for x in [-14.4,-12.2,-9.35,-6.05,-2.75,.52,3.83,7.12,10.4,13.72,15.66]:
   if x in (-14.4,-9.35,-2.75,3.83,10.4,15.66):chased_pin(x,s)
   else:
    c=skin(x,4.17,s,.238)
    rod(c,add(c,(0,0,.087*s)),.142,shadeGold,6,.104,13)
    if not far:rod(add(c,(0,0,.087*s)),add(c,(0,0,.113*s)),.087,leaf,6,.047,13)

def chase(sample, count, thickness, high=leaf, low=shadeGold):
 # Sweep a ridged ribbon in a local surface frame. Edges tuck into the
 # backing timber and the ridge follows the turn of the hand-cut scroll.
 for i in range(count+1):
  u=i/count
  c,out,tangent,radius=sample(u)
  ridge=add(c,mul(out,thickness*radius))
  right=unit(cross(tangent,out))
  left=add(c,mul(right,radius))
  edge=sub(c,mul(right,radius))
  if i:
   quad(old[0],left,ridge,old[1],high,13)
   quad(old[1],ridge,edge,old[2],low,13)
  old=(left,ridge,edge)

def carved_stern(point,polar):
 # A chased collar and a domed bronze hub leave space for the two chasers.
 rod((-18.23,10.34,0),(-18.33,10.34,0),.191,shadeGold,12,.166,13)
 rod((-18.33,10.34,0),(-18.42,10.34,0),.148,leaf,12,.061,13)
 if far:return
 for i in range(8):
  a=i*pi/4+pi/8
  moulding([polar(a,.69,.072),polar(a,.828,.085)],.032,shadeGold,4)
 for side in (-1,1):
  # A curved brace and a gilded spiral beneath the bottom window tier.
  def foot(u):
   z=side*(.22+2.58*u)
   return point(z,5.32+.73*u*u,.042*u-.27*(1.-u))
  def brace(u):
   return foot(u),(-1,0,0),sub(foot(u+.01),foot(u-.01)),.074+.072*sin(pi*u)
  path([add(foot(j/9),(.133,0,0)) for j in range(10)],.154,oak,6)
  chase(brace,14,1.11)
  def swirl(u):
   a=-1.95+5.97*u
   r=.46*(1.-u)+.071
   return point(side*(1.53+r*cos(a)),5.854+r*sin(a),.073)
  def spiral(u):
   return swirl(u),(-1,0,0),sub(swirl(u+.008),swirl(u-.008)),.091-.046*u
  chase(spiral,20,1.27)
  # Pair of raised foliage curls on the crown, above the gun axes.
  for h in range(2):
   def feather(u):
    return polar(pi/2+side*(.23+.82*u),.96+(.396-.133*h)*sin(pi*u)+.13*h,.117+h*.046)
   chase(lambda u:(feather(u),(-1,0,0),sub(feather(u+.008),feather(u-.008)),.009+.086*sin(pi*u)),13,1.25)
  for k in range(2):
   y=6.49+k*1.59
   for z in (.865,1.73,2.59):
    footpoint=point(z*side,y+.18,.077)
    spindle(footpoint,[(0,.111),(.099,.138),(.195,.071),(.36,.061)],brass,6)
 # Return the lower brace into the central boss above the rudder.
 rod((-17.13,5.57,0),(-17.93,5.57,0),.34,enamel,10,.29,13)
 rod((-17.93,5.57,0),(-18.045,5.57,0),.248,leaf,10,.097,13)

def chased_pin(x,side):
 # Lozenge with raised arris; repeat only every other pair of frames.
 def on(dx,h,d=.248):return skin(x+dx,4.17+h,side,d)
 corners=[on(-.32,0),on(0,.172),on(.32,0),on(0,-.172)]
 for k in range(4):
  tri(corners[k],corners[(k+1)%4],on(0,0,.351),leaf if k<2 else shadeGold,13)
 if far:return
 for sign in (-1,1):
  def curl(u):
   return on(sign*(.124+.78*u),.096*sin(5.22*u),.248)
  chase(lambda u:(curl(u),(0,0,side),sub(curl(u+.01),curl(u-.01)),.006+.057*sin(pi*u)),8,1.1)
