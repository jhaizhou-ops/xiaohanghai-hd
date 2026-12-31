"""28 only. Shipwright's upper works follow the original deck and bulkhead stations.
The house sits between the stair and the two steering posts. No transverse
beam spans the hoisting shaft. Axes are longitudinal, up, starboard.
"""
lac=0x862f1e
pine=0x663921
teal=0x154043
edge28=0xd19650
gold28=0xefbd69
tar28=0x30231e
glass=0x193239
rope28=0xbd8e57
def grid28(P,windows=True):
 # Boards, recessed sill, lattice and outer casing all share the same four corners.
 def rect(l,r,b,t,d,c,m=13):
  quad([P(l,b,d),P(r,b,d),P(r,t,d),P(l,t,d)],c,m)
 rect(0,1,0,1,0,pine,1)
 rect(.035,.965,.03,.97,.023,lac)
 rect(.075,.925,.092,.919,.045,tar28)
 rect(.124,.876,.136,.867,.063,glass if windows else jade)
 for h in (.094,.902):rod(P(.07,h,.085),P(.93,h,.085),.034,edge28,13,4)
 for u in (.08,.92):rod(P(u,.11,.085),P(u,.89,.085),.038,pine,0,4)
 for u in (.33,.67):
  rod(P(u,.13,.097),P(u,.87,.097),.024 if not far else .031,edge28,13,4)
 for h in (.30,.71):rod(P(.12,h,.098),P(.88,h,.098),.024,edge28,13,4)
 if not far:
  for u in (.207,.5,.793):
   for h in (.127,.712):rod(P(u,h,.092),P(u,h+.156,.092),.018,edge28,13,4)
  path([P(u,h,.114) for u,h in [(.5,.30),(.663,.51),(.5,.71),(.337,.51),(.5,.30)]],.022,edge28,13,4)
def house28():
 # A timber sill stepped up from the cambered deck. The light canopy is
 # a tied, overlapping cover on laths, not a tiled shore-building roof.
 x0,x1=-13.62,-9.25
 w=2.78
 base=6.99
 for end in range(4):
  s=(-1,1)[end%2]
  def face(u,y,d=0):
   return (x0+(x1-x0)*u,y,(w+d)*s) if end<2 else ((x0 if s<0 else x1)+s*d,y,(2*u-1)*w)
  n=4 if end<2 else 5
  for k in range(n):
   def B(u,h,d=0):return face((k+u)/n,h,d)
   def foot(u):
    p=B(u,0)
    return (p[0],level(p[0])-.035,p[2])
   quad([foot(0),foot(1),B(1,9),B(0,9)],pine,1)
   if end>1 and k==2:
    for i in range(2):
     a=i*.5;b=a+.5
     quad([B(a,base-.58,.07),B(b,base-.58,.07),B(b,8.77,.07),B(a,8.77,.07)],lac,13)
     rod(B(b,base-.53,.09),B(b,8.74,.09),.04,edge28,13,4)
     rod(B(.43+.14*i,7.44,.083),B(.43+.14*i,7.44,.18),.053,brass,2,7,cap=True)
   else:
    grid28(lambda u,v,d:B(u,7.25+v*1.41,d+.024))
    if not far:
     for v in (.22,.5,.77):
      a=lerp(foot(.07),B(.07,7.29),v);b=lerp(foot(.93),B(.93,7.29),v)
      rod(add(a,sub(B(0,0,.045),B(0,0))),add(b,sub(B(0,0,.045),B(0,0))),.04,pine,0,4)
   for u in ([0,1] if k==n-1 else [0]):
    p=B(u,0,.105);a=(p[0],level(p[0]),p[2])
    rod(a,B(u,9.07,.105),.107,lac,13,7,.091)
    for h in [7.19,8.62,8.89]:rod(B(u,h,.109),B(u,h+.081,.109),.124,edge28,13,6)
    rod(B(u,8.52,.133),B(u,9.01,.56),.066,pine,0,4)
  for h,r,c in [(7.21,.071,tar28),(8.69,.08,teal),(8.87,.095,lac),(8.95,.045,edge28)]:
   rod(face(-.031,h,.11),face(1.031,h,.11),r,c,13,5,cap=True)
 mid=(x0+x1)/2
 def cover(u,v,d=0):
  return (mid+u*2.819,9.03+.69*(1-abs(v))**1.45+.148*v**6+(.162+.253*abs(v)**3)*u**6+d,3.467*v)
 n=8 if far else 16
 def row(i):return i*2/n-1
 for i in range(n):
  u,t=row(i),row(i+1)
  for l in range(n):
   v,r=row(l),row(l+1)
   quad([cover(u,v),cover(t,v),cover(t,r),cover(u,r)],tint(teal,[1,.88,.94,1.1][l%4]),13)
   if not far:
    quad([cover(u,v,-.126),cover(t,v,-.126),cover(t,r,-.126),cover(u,r,-.126)],pine,1)
  # Vertical gable panels seal the roof against the lintel.
  for s in (-1,1):
   at=lambda v:cover(s*(x1-x0)/5.638,v*w/3.467)
   a,b=at(u),at(t)
   quad([a,b,(b[0],8.92,b[2]),(a[0],8.92,a[2])],teal,13)
   for E in (lambda k,d:cover(k,s,d),lambda k,d:cover(s,k,d)):
    quad([E(u,0),E(t,0),E(t,-.158),E(u,-.158)],lac,13)
    for d,r,c in [(.01,.042,edge28),(-.15,.052,tar28)]:rod(E(u,d),E(t,d),r,c,13,5)
 for i in range(n+1):
  u=row(i)
  if not far:
   path([cover(u,row(k),.018)for k in range(n+1)],.029,0x426861,13,4)
   if not i%2:path([cover(u,row(k),-.155)for k in range(n+1)],.056,pine,0,4)
  if i%2==0:
   path([cover(row(k),u,.031)for k in range(n+1)],.036 if i!=n//2 else .111,0x294e4d if i!=n//2 else tar28,13,5)
 path([cover(row(k),0,.113)for k in range(n+1)],.049,edge28,13,6)
 for s in (-1,1):
  for t in (-1,1):
   a=cover(s,t,-.083)
   rod(add(a,(-s*.37,-.12,-t*.23)),add(a,(s*.14,.17,t*.106)),.086,lac,13,6,.056,cap=True)
   rod(add(a,(s*.11,.14,t*.08)),add(a,(s*.17,.195,t*.14)),.064,gold28,13,6,cap=True)
 # Boarded entry steps sit between the existing two companionways.
 for i in range(3):box((x1+.07+i*.115,6.55-.214*i,0),(.23,.125,1.29),pine,1)
def lantern28(x,y,z):
 # Wrapped ribs and upper/lower caps around the engine's existing light point.
 for b,t,r,R in [(-.4,-.27,.145,.272),(-.27,0,.272,.317),(0,.27,.317,.272),(.27,.4,.272,.145)]:
  rod((x,y+b,z),(x,y+t,z),r,0xe2ad5d,13,12,R)
  if not far:
   for k in range(10):
    a=k*.2*pi
    rod((x+r*cos(a),y+b,z+r*sin(a)),(x+R*cos(a),y+t,z+R*sin(a)),.018,0xa4361d,13,4)
 for dy in [-.42,.38]:
  rod((x,y+dy,z),(x,y+dy+.069,z),.18,coalwood,0,9,cap=True)
  rod((x,y+dy+.016,z),(x,y+dy+.039,z),.183,edge28,13,9)
 rod((x,y-.64,z),(x,y-.39,z),.072,lac,13,5,.037)
def stern28():
 h=level(-17)
 # A timber counter with a central working gap for the lifting stock.
 for s in (-1,1):
  for i in range(3):
   u=.52+.974*i
   grid28(lambda a,b,d:(-17.024-d,h-1.84+1.37*b,s*(u+a*.974)))
  for z in (.45,1.49,2.47,3.49):
   rod((-17.13,h-.24,s*z),(-17.13,h-1.93,s*z),.102,lac,13,6)
   rod((-17.13,h-1.89,s*z),(-16.96,h-2.45,s*z*.94),.112,tar28,0,5,.053)
  for dy,r,c in [(-.05,.16,tar28),(-.24,.062,edge28),(-.389,.075,jade),(-1.88,.104,lac),(-2.03,.067,edge28)]:
   rod((-17.129,h+dy,0),(-17.129,h+dy,s*3.726),r,c,13,6,cap=True)
  # Follow the actual raked post down to the steering guides.
  for i in range(1,4):
   y=h-2.65-.81*i
   width=3.4-.19*i
   rod((form.stern(y)-.031,y,s*.28),(form.stern(y)-.031,y,s*width),.105,coalwood,0,6,cap=True)
   for z in (.46,width-.11):
    rod((form.stern(y)-.092,y,s*z),(form.stern(y)-.17,y,s*z),.047,iron,2,6,cap=True)
  for z in (.42,2.39):
   path([(form.stern(y)-.032,y,s*z) for y in [3.51,4.42,5.24,6.82]],.061,pine,0,5)
  # Wrap the corner of the narrow transom around the return cabin.
  for a,b,c,d in [(-.04,.04,tar28,.108),(-.27,-.25,teal,.092),(-.58,-.46,edge28,.045),(-1.94,-1.91,lac,.082)]:
   path([(-17.128,h+a,s*3.56),(-17.13,h+a,s*3.813),side(-16.846,poop+b,s,.172)],d,c,13,5)
  rod((-17.077,h-1.96,s*3.764),(-17.077,h+.09,s*3.717),.113,tar28,0,7)
  for a in (-1.93,-.487,-.15):
   rod((-17.077,h+a,s*3.754),(-17.077,h+a+.098,s*3.754),.135,edge28,13,6)

  for z in (1.93,2.74,3.57):
   rod((-17,h,s*z),(-17,h+.948,s*z),.082,pine,0,6)
  for dy in (.42,.935):rod((-17,h+dy,1.91*s),(-17,h+dy,3.66*s),.072,lac,13,6,cap=True)
  x,z=-16.62,s*3.04;y=level(x)
  rod((x,y,z),(x,y+1.072,z),.086,tar28)
  lantern28(x,y+1.48,z)
 for dy in (.09,.74,1.6,2.46,3.32):
  y=h-2.54-dy
  for s in (-1,1):
   for i in range(3):
    z=s*(.92+i*.71)
    rod((form.stern(y)-.027,y,z),(form.stern(y)-.062,y,z),.039,iron,2,5,cap=True)
def eye28():
 # The eye and the two swept strakes lie below the cap rail on both cheeks.
 for s in (-1,1):
  beginEye=len(buf)
  def p(x,y,d=.16):return side(x,y,s,d)
  for k in range(18):
   def f(u,h):
    t=(k+u)/18
    return p(11.9+5.86*t,2.37+.34*cos(5.1*t)-.33*sin(t*5.)+(.082+.59*t)*h,.126)
   quad([f(0,0),f(1,0),f(1,1),f(0,1)],lac,13)
   rod(f(0,0),f(1,0),.046,edge28,13,4)
  for r,c,d in [(1.,tar28,.179),(.903,edge28,.207),(.808,ivory28,.23),(.53,tar28,.261),(.374,0x241811,.28),(.121,ivory28,.30)]:
   cx=16.19+(.127 if r<.6 else 0)+(.13 if r<.2 else 0);cy=2.24+(.113 if r<.2 else 0)
   n=12 if far else 24
   def dot(i):return p(cx+r*.884*cos(i*2*pi/n),cy+r*.746*sin(i*2*pi/n),d)
   for i in range(n):tri([p(cx,cy,d),dot(i),dot(i+1)],c,13)
  path([p(13.06+4.81*t,2.62+.351*t+.217*sin(4.41*t)+.39*t*t,.247)for t in [k/16 for k in range(17)]],.061,tar28,0,5)
  liftOrnament29(beginEye)
  # Solid cheeks and horns, braced into the foredeck.
  a=p(16.56,form.deck);b=(18.185,level(18)+1.15,1.46*s)
  rod(a,b,.141,tar28,0,6)
  rod(lerp(a,b,.72),b,.157,lac,13,6,.114)
  rod(lerp(a,b,.91),b,.128,edge28,13,6,.104,cap=True)
 for k in range(12):
  def beam(i,h): 
   t=(k+i)/6-1
   return (18.01+h*.14,level(18)+h+.247*t*t,t*(1.187+.284*h))
  quad([beam(0,-.07),beam(1,-.07),beam(1,.89),beam(0,.89)],teal,13)
  for h,r,c in [(.01,.096,tar28),(.24,.048,edge28),(.7,.055,lac),(.89,.086,edge28)]:
   rod(beam(0,h),beam(1,h),r,c,13,6)
  if k%2==0:rod(beam(0,.18),beam(0,.86),.037,lac,13,5)
 path([(form.stem(y)+.038,y,0)for y in form.stem_heights()],.142,tar28,0,6)
 rod((form.stern(form.heel_y),form.heel_y,0),(form.stem(form.heel_y),form.heel_y,0),.118,tar28,0,6)
ivory28=0xecce92
def lead28(x):return 2.346 if x<0 else 1.11
def works28():
 for s in (-1,1):
  # Recessed longitudinal shutters, with a projecting weather lip and knees.
  for i in range(6):
   x=-16.96+1.342*i
   def W(u,v,d=0):return side(x+u*1.342,3.797+v*1.298,s,d+.072)
   grid28(W)
   rod(W(0,1,.19),W(1,1,.19),.082,tar28,0,6)
   if not far:
    rod(W(.08,.86,.13),W(.08,1,.39),.05,pine,0,4)
    quad([W(0,1,.06),W(1,1,.06),W(1,.93,.403),W(0,.93,.403)],teal,13)
    rod(W(0,.93,.40),W(1,.93,.40),.033,edge28,13,4)
   rod(W(.014,-.185,.15),W(.014,1.10,.15),.087,lac,13,6)
  for x in (-16.9,-14.22,-11.54,-8.86):
   path([side(x,h,s,.13)for h in (2.89,3.74,4.45,5.55)],.101,pine,0,5)
  for x in (-7.44,-3.72,0,3.72,7.44,11.15):
   # Bulkhead fasteners and timber ends, outside the deck traffic lanes.
   def at(h,d):return side(x,h,s,d)
   for h in ([.68,1.36,3.24] if -4<x<8 else [.68,1.36,2.83,3.24]):
    if not far:
     rod(at(h,.125),at(h,.22),.058,iron,2,6,.041,cap=True)
   rod(at(2.96,.23),at(3.64,.25),.095,tar28,0,6)
   for h in (3.18,3.39):rod(at(h,.25),at(h+.079,.25),.11,rope28,13,6)
  for x in (-7.42,10.41):
   beginFender=len(buf)
   # Coiled rope fenders and lashings.
   def P(t,l=0):return side(x+.34*cos(t),2.49+.462*sin(t),s,.287+.08*l)
   for z in ((0,) if far else (-1,0,1)):
    path([P(i*pi/8,z)for i in range(17)],.084,rope28 if z==1 else 0x926039,0,5)
   for k in (0,8,12):
    rod(P(k*pi/8,-1.51),P(k*pi/8,1.49),.096,coalwood,0,5)
   for u in (-.14,.14):rod(side(x+u,3.61,s,.204),P(pi/2+u),.046,hemp,0,5)
   liftOrnament29(beginFender)
 # Hatches with cross coamings, shallow combs and lifting rings.
 for x in (-5.3,1.1,6.43):
  y=level(x)
  for k in (-1,1):
   box((x+k*1.061,y+.268,0),(.14,.128,1.957),pine,1)
   if not far:
    for z in [-.654,-.215,.215,.654]:
     box((x,y+.314,z),(2.024,.043,.062),0x82532d)
    path([(x+.9*k+.081*cos(i*pi/5),y+.322+.092*sin(i*pi/5),0) for i in range(6)],.025,iron,2,5)
 for x in (-2.2,10.3):
  y=level(x)
  box((x,y+.177,0),(1.44,.35,1.23),pine,1)
  for s in (-1,1):
   rod((x+.59*s,y+.268,0),(x+.289*s,y+1.25,0),.111,tar28,0,5)
  for h in [.4,.55,.68]:rod((x,y+h,0),(x,y+h+.094,0),.377 if x<0 else .321,rope28,0,8)
 # Fixed lead for the multi-part mainsheet at the stern.
 for x in (-15.97,2.44):
  y=level(x)
  head=y+lead28(x)
  rod((x,y,.58),(x,head+.159,.58),.126,pine,0,6,cap=True)
  if x<0:
   for t in (-1,1):
    rod((x,head-.44,.58),(x-.47,y,.58+.75*t),.069,tar28,0,5)
   for a in [-.38,-.29,.079]:
    rod((x,head+a,.58),(x,head+a+.08,.58),.144,rope28,0,7)
  rod((x,head,.32),(x,head,.82),.144,tar28,0,7,cap=True)
  for h in (.71,.84):rod((x,y+h,.58),(x,y+h+.088,.58),.148,rope28,0,7)
