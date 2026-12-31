"""Separate workings for a single-mast coastal carrier and a three-mast trader.
Only hardware and joinery are shared. The original sections carry the load.
"""
rope28=0xb5894e
pitchJ=0x30231c
elmJ=0x744328
giltJ=0xe2ae60
darkJ=0x133b3e
redJ=0x82241b
greenJ=0x194b49
# Positions shared by fixed leads and moving sheet spans in rig29.py.
def sheetLead(m):
 x=(-8.82,4.48,-16.57)[m] if large else -15.97
 y=(level(x)+1.14 if m!=2 else 14.08) if large else 7.02
 return (x,y,.58)
def leads():
 start('Sheet lead posts')
 for j in range(3 if large else 1):
  x,y,z=sheetLead(j);h=level(x)
  rod((x,h,z),(x,y+.204,z),.143,elmJ,0,7,.11,cap=True)
  rod((x,y,z-.29),(x,y,z+.29),.149,pitchJ,0,8,cap=True)
  for v in (-.54,-.425,-.31,.112):rod((x,y+v,z),(x,y+v+.073,z),.141,rope28,13,6,cap=True)
  if y-h>2:
   for s in [-1,1]:
    xx=x-.28
    rod((xx,level(xx),z+s*.904),(x,y-.63,z),.064,elmJ,0,5)
 for x in ([0.,11.5,-11.5] if large else [2.8]):
  y=level(x)
  box((x,y+.117,0),(1.21,.235,1.17),elmJ,1)
  for s in (-1,1):
   rod((x+s*.55,y+.236,0),(x+s*.241,y+.99,0),.097,pitchJ,0,5)
  for v in (.34,.453,.57):
   rod((x,y+v,0),(x,y+v+.092,0),.39 if x in (0,2.8) else .302,rope28,13,9)
def fender(x,s,h,r):
 # Knotted fibre rings with a pair of seizings on the rail.
 def P(t,b=0):return side(x+r*cos(t),h-.828+r*1.27*sin(t),s,.24+b)
 n=10 if far else 18
 for d in ([.04] if far else [-.053,.035,.123]):
  path([P(2*pi*i/n,d)for i in range(n+1)],.092 if far else .069,rope28 if d>0 else elmJ,13,5)
 for a in (0,pi,1.5*pi):rod(P(a,-.136),P(a,.19),.091,pitchJ,0,6)
 for k in (-1,1):rod(P(pi/2+k*.39),side(x-.168*k,h+.056,s,.13),.043,hemp,0,5)
def lanternJ(center,r):
 x,y,z=center
 for a,b,q,t in [(-1.49,-.98,.52,.887),(-.98,0,.887,1.),(0,.98,1.,.887),(.98,1.49,.887,.52)]:
  rod((x,y+r*a,z),(x,y+r*b,z),r*q,0xe2ad5d,13,12,r*t)
  if not far:
   for j in range(10):
    u=pi*j/5
    rod((x+r*q*cos(u),y+r*a,z+r*q*sin(u)),(x+r*t*cos(u),y+r*b,z+r*t*sin(u)),.016,redJ,13,4)
 for a in (-1.54,1.39):
  rod((x,y+a*r,z),(x,y+(a+.22)*r,z),.727*r,pitchJ,0,9,cap=True)
  rod((x,y+(a+.05)*r,z),(x,y+(a+.14)*r,z),.738*r,giltJ,13,9)
def basket(x,z,r):
 y=level(x)
 def point(u,t):
  a=2*pi*u;d=r*(.79+.21*t)
  return (x+d*cos(a),y+1.31*r*t,z+d*sin(a))
 N=8 if far else 14
 for j in range(N):
  a=j/N;b=(j+1)/N
  quad([point(a,0),point(a,1),point(b,1),point(b,0)],0x996436 if j%2 else 0xb48547,13)
  tri([point(a,1),point(b,1),(x,y+r*1.48,z)],0xd1a15d,13)
  if not far:
   rod(point(a,0),point(a,1),.026,elmJ,0,4)
   if not j%2:rod(point(a,1),(x,y+r*1.48,z),.022,rope28,0,4)
 for t in ([1.] if far else [.12,.28,.44,.60,.76,.981]):
  path([point(i/N,t) for i in range(N+1)],.023 if t<.9 else .04,0x775028 if t<.9 else pitchJ,0,4)
def coastal():
 start('04 • woven bamboo hood')
 lo,hi=-12.15,-7.85
 # Three overlapping lengths of woven matting over flexible hoops.
 def hood(x,v,d=0):
  return (x,level(x)+1.46+(1.32+d)*cos(v),(3.132+d)*sin(v))
 for i in range(3):
  a=lo-.46+1.756*i
  b=a+1.879
  n=12 if far else 30
  for j in range(n):
   u=pi*(j/n-.5);v=u+pi/n
   p=lambda x,t:hood(x,t,(2-i)*.038)
   quad([p(a,u),p(b,u),p(b,v),p(a,v)],tint(0xbf9756,[.94,1,.965][(i+j)%3]),13)
   if not far:
    rod(p(a,u),p(b,u),.021,0xceaa69 if j%2 else 0x926438,13,4)
   if i in [0,2]:
    x=a if i==0 else b
    quad([p(x,u),p(x,v),hood(x,v,-.11),hood(x,u,-.11)],elmJ,0)
  for k in [0,1,2]:
   x=a+.07+k*.849
   path([hood(x,pi*(j/n-.5),.103-.028*i)for j in range(n+1)],.064 if k!=1 else .042,pitchJ if k!=1 else elmJ,0,6)
   if not far:
    for j in (-5,-2,0,2,5):
     t=j*pi/12
     path([hood(x,t+l*.021,.165-.029*i) for l in (-1,0,1)],.066,rope28,13,5)
  for s in (-1,1):
   x=lo+i*(hi-lo)/3
   def wall(u,t,d=.0):
    a=x+u*(hi-lo)/3
    return (a,level(a)+t,s*(2.968+d))
   quad([wall(0,.014),wall(1,.014),wall(1,1.52),wall(0,1.52)],elmJ,1)
   quad([wall(.046,.55,.043),wall(.954,.55,.043),wall(.954,1.41,.043),wall(.046,1.41,.043)],0x263236,13)
   for t in [.071,.53,1.45]:rod(wall(0,t,.062),wall(1,t,.062),.074,pitchJ,0,5)
   for u in ([0,1] if i==2 else [0]):rod(wall(u,0,.076),wall(u,1.53,.076),.088,elmJ,0,6)
   for k in range(1,6):rod(wall(k/6,.55,.078),wall(k/6,1.43,.078),.027,rope28,13,4)
   rod(wall(.031,.979,.08),wall(.969,.979,.08),.043,elmJ,0,4)
   rod(wall(-.03,1.32,.16),wall(1.03,1.32,.16),.125,0xa87939,13,8,cap=True)
   for u in (.215,.772):rod(wall(u,1.32,.16),wall(u+.077,1.32,.16),.138,pitchJ,0,6)
 for s in (-1,1):
  for v in (1.56,.714):
   path([hood(lo-.46+.443*i,v*s,.116)for i in range(13)],.068 if v>1 else .039,0x59432b,0,6)
  x=lo if s<0 else hi
  def end(z,h,d=.0):return (x+s*d,level(x)+h,z)
  for j in range(16):
   a=pi*(j/16-.5);b=a+pi/16
   tri([end(0,1.411),hood(x,a),hood(x,b)],0x88582e,1)
  for z in (-1,1):
   box(end(1.887*z,.739),(.131,1.486,2.275),elmJ,1)
   rod(end(.775*z,0,.074),end(.775*z,1.84,.074),.099,pitchJ,0,5)
   rod(end(.76*z,1.82,.083),end(2.777*z,1.82,.083),.076,pitchJ,0,5)
  box(end(0,.987,-.25),(.084,1.98,1.73),0x211b14,13)
  for j in range(6):rod(end(-.764,1.557-.074*j,.083),end(.764,1.557-.074*j,.083),.046,rope28,13,5)
  rod(end(-.812,1.16,.084),end(.812,1.16,.084),.119,0xc49144,13,8,cap=True)
  for z in (-.56,.56):rod(end(z,1.16,.09),end(z+.088,1.16,.09),.131,pitchJ,0,6)
  firstWarp=len(buf)
  for x0 in (-11.9,-5.58,10.42):fender(x0,s,2.87,.344)
  liftOrnament29(firstWarp)
  # Long steering sweeps lashed along the outer bulwarks, out of the gangway.
  for k in range(2):
   def oar(x):return side(x,2.22+.286*k,s,.259)
   path([oar(x)for x in (-5.9,-3,-1,1,3,5.37)],.053,0xa5773e,0,6)
   for x in (-3.73,1.81,4.07):rod(oar(x),oar(x+.193),.079,pitchJ,0,6)
   rod(oar(-5.9),oar(-7.39),.104,elmJ,0,5,.133,cap=True)
  for i in range(5):
   x=-11.9+i*.943
   rod(side(x,2.88,s,.061),(x,level(x)+1.48,s*3.2),.042,hemp,3,4)
 # Lower transom cleats seat the two steering braces.
 for y in [1.31,2.13,3.31]:
  for s in (-1,1):
   rod((form.stern(y)-.04,y,s*.531),(form.stern(y)-.04,y,s*(1.93+y*.319)),.092,pitchJ,0,6)
   if y!=3.31:continue
   a=side(-17,2.84,s)
   rod((a[0],a[1],a[2]),(form.stern(1.3),1.3,s*2.39),.101,elmJ,0,5)
 start('Tied cargo and deck fittings')
 for x,z,r in [(-5.37,3.34,.519),(-4.39,3.45,.414),(-2.22,-3.62,.453),(8.22,-3.21,.405),(8.15,3.24,.395)]:basket(x,z,r)
 for x in (-3.38,6.2):
  for z in (-.887,.887):
   box((x,level(x)+.316,z),(2.46,.072,.093),pitchJ)
   for k in (-.886,.886):
    rod((x+k,level(x)+.315,z),(x+k,level(x)+.379,z),.047,iron,2,6,cap=True)
 leads()

def gallery29():
 # Two distinct receding stories. Verticals land on the sill underneath;
 # each return, including the outside lip, is mitred round the transom.
 def wall(face,n,upper):
  for i in range(n):
   def P(u,h,d=0):return face((i+u)/n,h,d)
   def plate(l,r,b,t,z,c,material=13):
    quad([P(l,b,z),P(r,b,z),P(r,t,z),P(l,t,z)],c,material)
   plate(0,1,0,1.91,.034,0x58301e,1)
   plate(.036,.964,.161,1.528,.084,redJ)
   plate(.091,.909,.24,1.457,.112,pitchJ)
   plate(.135,.865,.322,1.388,.145,0x193239)
   for u in (.118,.882):rod(P(u,.272,.17),P(u,1.427,.17),.036,giltJ,13,4)
   for t in (.284,1.426):rod(P(.103,t,.17),P(.897,t,.17),.037,giltJ,13,4)
   for v in (.55,1.19):
    rod(P(.105,v,.182),P(.889,v,.182),.022,0xce9144,13,4)
   if upper:
    path([P(u,h,.18)for u,h in [(.5,1.19),(.755,.87),(.5,.55),(.245,.87),(.5,1.19)]],.031,giltJ,13,4)
    if not far:
     path([P(u,h,.191)for u,h in [(.5,1.063),(.65,.87),(.5,.676),(.35,.87),(.5,1.063)]],.018,giltJ,13,4)
   else:
    for u in (.387,.613):rod(P(u,.29,.18),P(u,1.417,.18),.023,giltJ,13,4)
   if not far:
    for u in (.255,.5,.745):
     for lo,hi in ((.306,.54),(1.192,1.417)):rod(P(u,lo,.186),P(u,hi,.186),.019,giltJ,13,4)
   for u in ([0,1] if i==n-1 else [0]):
    rod(P(u,.035,.114),P(u,1.758,.114),.091,redJ,13,6,.076)
    for h in (.108,1.382):rod(P(u,h,.141),P(u,h+.093,.141),.109,giltJ,13,6)
    rod(P(u,1.135,.173),P(u,1.524,.493),.065,elmJ,0,5)
    rod(P(u,.038,.239),P(u,-.461,-.025),.077,elmJ,0,5,.108)
   for t,d,r,c in [(.036,.151,.119,pitchJ),(.142,.219,.035,giltJ),(1.54,.161,.079,redJ),
                    (1.764,.164,.072,darkJ),(1.87,.156,.051,giltJ)]:
    rod(P(0,t,d),P(1,t,d),r,c,13,5)
   rows=1 if far else 4
   for l in range(rows):
    a=l/rows;b=(l+1)/rows
    quad([P(a,1.839,.12),P(b,1.839,.12),P(b,1.57,.564),P(a,1.57,.564)],greenJ,13)
    rod(P(a,1.839,.12),P(a,1.57,.564),.027,0x497365,13,4)
   rod(P(0,1.555,.517),P(1,1.555,.517),.081,redJ,13,5)
   rod(P(0,1.581,.592),P(1,1.581,.592),.034,giltJ,13,5)
 for j,(end,h,count) in enumerate([(breakX,form.deck,6),(sternX,quarter,3)]):
  def trans(u,t,d=0):
   _,y,z=side(-17,h+t,1)
   return (-17-d,y,(2*u-1)*z)
  wall(trans,7 if j else 8,j)
  for s in (-1,1):
   def flank(u,t,d=0):return side(-17+(17+end)*u,h+t,s,d)
   wall(flank,count,j)
   for high,d,r,c in [(.04,.165,.105,pitchJ),(.147,.21,.042,giltJ),(1.54,.518,.078,redJ),(1.58,.59,.046,giltJ),(1.866,.17,.056,giltJ)]:
    def arc(u):return add(flank(0,high),( -d*cos(u*pi/2),.13*sin(pi*u) if high>1.5 else 0,s*d*sin(u*pi/2)))
    path([arc(i/6)for i in range(7)],r,c,13,5)
   for i in range(6):
    def corner(k,d,y):return add(flank(0,y),(-d*cos(pi*k/12),.13*sin(pi*k/6),s*d*sin(pi*k/12)))
    quad([corner(i,.131,1.84),corner(i+1,.131,1.84),corner(i+1,.57,1.57),corner(i,.57,1.57)],greenJ,13)
   rod(add(flank(0,.03),(-.063,0,s*.061)),add(flank(0,1.79),(-.063,0,s*.061)),.173,redJ,13,8,.132)
 # The transom is braced between the stern framing and the two guides.
 for s in (-1,1):
  for i in range(4):
   y=2.41+i*1.19
   rod((form.stern(y)-.027,y,.38*s),(form.stern(y)-.027,y,(2.65+i*.411)*s),.129,pitchJ,0,6)
  for z in (.698,1.88,2.95,3.97):
   path([(form.stern(q)-.05,q,s*z*min(1,.74+q*.048)) for q in (2.43,3.6,4.8,5.94,6.71)],.104,elmJ,0,6)
   for q in (3.60,4.8,5.94):
    a=(form.stern(q)-.103,q,s*z*min(1,.74+q*.048))
    rod(a,add(a,(-.092,0,0)),.049,iron,2,6,cap=True)
 y=level(-17)
 for s in (-1,1):
  # The two narrow stern balconies stop short of the moving rudder stock.
  box((-17.251,y-.089,s*2.643),(.64,.178,3.986),elmJ,1)
  for i in range(8):
   z=1.96+.374*i
   rod((-17.484,y,z*s),(-17.484,y+.922,z*s),.059,redJ,13,6)
   rod((-17.484,y+.377,z*s),(-17.484,y+.694,z*s),.088,pitchJ,0,5,.047)
   if i%2==1:rod((-17.468,y-.104,z*s),(-16.85,y-.708,(z-.23)*s),.093,elmJ,0,5)
  for h,c,r in [(.038,pitchJ,.108),(.318,giltJ,.037),(.874,redJ,.092),(.94,giltJ,.037)]:
   path([(-17.484,y+h,s*1.96),(-17.484,y+h,s*4.57),(-17.082,y+h,s*4.56),add(side(-16.56,poop,s,.123),(0,h,0))],r,c,13,6)
  x,z=-17.24,3.86*s
  rod((x,y,z),(x,y+1.24,z),.118,redJ,13,6)
  lanternJ((x,y+1.56,z),.361)
  rod((x,y+2.1,z),(x,y+2.34,z),.247,darkJ,13,9,.033,cap=True)
def helm29():
 # Open-sided steering shelter, standing aft of the third mast. Outside
 # galleries are below it. The helmsman and quarterdeck steps stay inside.
 start('Pilot canopy 29')
 x0,x1=-16.03,-13.11
 w=3.14
 for s in (-1,1):
  for i in range(4):
   x=x0+(x1-x0)*i/3
   z=s*w;h=level(x)
   rod((x,h,z),(x,11.953,z),.104,redJ,13,8,.081)
   for v in [h+.044,h+.17,11.626,11.817]:rod((x,v,z),(x,v+.086,z),.131,giltJ,13,6)
   rod((x,11.475,z),(x,11.978,z+.605*s),.076,elmJ,0,4)
   if i==3:continue
   b=x+(x1-x0)/3
   def pt(u,v,d=0):return (x+(b-x)*u,v,z+s*d)
   quad([pt(0,h),pt(1,level(b)),pt(1,10.881),pt(0,10.881)],redJ,13)
   for dy,r,c in [(10.64,.037,giltJ),(10.882,.071,darkJ),(11.694,.055,elmJ),(11.91,.082,giltJ)]:
    rod(pt(0,dy),pt(1,dy),r,c,13,5)
   if not far:
    for u in (.27,.5,.73):rod(pt(u,10.9),pt(u,11.72),.024,elmJ,0,5)
  for x in (x0,x1):
   rod((x,11.91,-w),(x,11.91,w),.104,pitchJ,0,6)
   rod((x,11.721,s*w),(x,11.721,s*2.2),.081,redJ,13,6)
   rod((x,11.332,s*w),(x,11.755,s*2.47),.076,elmJ,0,5)
 # Transverse ridge, deep overhang, raised hip corners and a double fascia.
 def roof(u,v,d=0):
  return (-14.57+u*2.002,12.02+.758*(1-abs(u))**1.53+.103*u**6+.29*v**6+.111*u**4*v**4+d,v*(3.976-.586*(1-abs(u))**1.48))
 n=12 if far else 24
 for j in range(n):
  a=j*2/n-1;b=(j+1)*2/n-1
  for i in range(12):
   u=i/6-1;t=(i+1)/6-1
   quad([roof(u,a),roof(t,a),roof(t,b),roof(u,b)],tint(darkJ,[1,1.12,1.18,.971][j%4]),13)
   quad([roof(u,a,-.141),roof(t,a,-.141),roof(t,b,-.141),roof(u,b,-.141)],elmJ,1)
  if not far:path([roof(k/6,a,.017) for k in range(-6,7)],.034,0x416457,13,5)
  for s in (-1,1):
   for E in (lambda q,d:roof(s,q,d),lambda q,d:roof(q,s,d)):
    quad([E(a,0),E(b,0),E(b,-.191),E(a,-.191)],redJ,13)
    for d,r,c in [(.012,.055,giltJ),(-.17,.058,pitchJ)]:rod(E(a,d),E(b,d),r,c,13,6)
   if not far and not j%2:rod(roof(s,a,-.183),roof(s*.618,a,-.191),.047,elmJ,0,4)
 for d,r,c in [(.049,.124,greenJ),(.156,.043,giltJ)]:path([roof(0,j/8,d)for j in range(-8,9)],r,c,13,6)
 for s in (-1,1):
  for k in (-1,1):
   p=roof(s,k)
   rod(add(p,(-.4*s,-.188,-.37*k)),add(p,(.18*s,.146,.148*k)),.095,redJ,13,6,.069)
   rod(add(p,(.158*s,.124,.134*k)),add(p,(.242*s,.228,.243*k)),.079,giltJ,13,5,.037,cap=True)
def decks29():
 start('Screen walls and load paths')
 for x,h,H,s in [(breakX,form.deck,quarter,1),(sternX,quarter,poop,1),(foreX,form.deck,foreDeck,-1)]:
  w=side(x,H,1)[2]
  def P(z,u,d=0):return (x+s*d,h+depth(x)+u,z)
  high=H-h
  quad([P(-w,0,.031),P(w,0,.031),P(w,high,.031),P(-w,high,.031)],elmJ,1)
  for y,r,c in [(.13,.091,pitchJ),(high-.18,.098,darkJ),(high-.067,.057,giltJ)]:
   rod(P(-w,y,.11),P(w,y,.11),r,c,13,5)
  for k in [-1,1]:
   for z in [.937,3.176,w-.13]:
    rod(P(k*z,.021,.098),P(k*z,high,.098),.126,redJ,13,6)
   for z in (.446,):
    box(P(k*z,.494*high,.076),(.112,.903*high,.832),redJ,13)
    box(P(k*z,.648*high,.142),(.046,.362*high,.689),0x193239,13)
    for dz in (-.199,0,.199):rod(P(k*z+dz,.457*high,.189),P(k*z+dz,.85*high,.189),.021,giltJ,13,4)
    rod(P(k*.119,.349*high,.124),P(k*.119,.349*high,.281),.064,giltJ,13,7,cap=True)
   for i in range(2):
    z=k*(3.23+(.5+i)*(w-3.27)/2)
    a=.392*(w-3.27)/2
    box(P(z,.548*high,.103),(.109,.516*high,2*a),0x263236,13)
    for dz in (-a,0,a):rod(P(z+dz,.266*high,.171),P(z+dz,.834*high,.171),.037,giltJ,13,4)
    for t in (.274,.52,.831):rod(P(z-a,t*high,.171),P(z+a,t*high,.171),.036,giltJ,13,4)
 for s in [-1,1]:
  # Cross braces and short strakes define the raised bow and stern.
  for x in (-16.67,-14.2,-11.6,-9.54,-5.27,-3.71,-1.88,0,1.88,3.71,5.54,8.043,9.88,12.35,14.11):
   for t in (1.06,1.92,3.88):
    if not far:rod(side(x,t,s,.097),side(x,t,s,.164),.061,iron,2,6,.039,cap=True)
  firstFender=len(buf)
  for x in (-10.46,.0,11.04):fender(x,s,4.57,.292)
  liftOrnament29(firstFender)
  for x in [10.1,11.37,12.7,14.,15.3,16.49,17.41]:
   rod(side(x,4.428,s,.071),side(x,5.57,s,.16),.088,redJ,13,6)
   rod(side(x,5.546,s,.16),side(x,5.623,s,.159),.093,giltJ,13,5)
  firstWave=len(buf)
  paintedWave29(s,.109)
  liftOrnament29(firstWave)
  for h,r,c in [(4.74,.086,pitchJ),(4.88,.042,giltJ)]:path([side(x,h,s,.117)for x in xs(9.81,18.)],r,c,13,6)
  for x in [9.89,-7.848,-12.713]:
   h=level(x)
   rod(side(x,h-depth(x)-1.66,s,.147),side(x,h-depth(x),s,.147),.131,pitchJ,0,6)
   rod(side(x,h-depth(x)-.77,s,.147),side(x,h-depth(x)-.66,s,.147),.156,giltJ,13,6)
 # A low wave band follows the transom-like face of the raised bow.
 for i in range(24):
  def tide(u,b):
   t=(i+u)/12-1
   y=.35+.103*cos(t*pi*3)+.181*t*t+.18*b
   return (18.092,level(18)-1.29+y,t*1.291)
  quad([tide(0,0),tide(1,0),tide(1,1),tide(0,1)],darkJ,13)
  for b in (0,1):rod(tide(0,b),tide(1,b),.027,giltJ,13,5)
 for s in (-1,1):
  p=side(18,foreDeck,s)
  rod(add(p,(.047,-1.431,0)),add(p,(.047,.11,0)),.109,pitchJ,0,6)
 # Box in the high bow with overlapping boards. The beak is hollow above
 # its beam, reserving the original forward gun lane.
 for i in range(16):
  def lip(a,b):
   t=(i+a)/8-1
   return (18.032+.124*b,level(18)+b+.306*t**4,t*(1.31+.478*b))
  quad([lip(0,0),lip(1,0),lip(1,.982),lip(0,.982)],darkJ,13)
  for h,r,c in [(.01,.094,pitchJ),(.241,.041,giltJ),(.537,.053,redJ),(.986,.063,giltJ)]:
   rod(lip(0,h),lip(1,h),r,c,13,6)
  if i%2==0:rod(lip(0,.058),lip(0,.96),.047,redJ,13,5)
 for x in (-4.92,-2.1,2.7,6.55):
  y=level(x)
  for t in [-1,1]:
   box((x+t*1.124,y+.263,0),(.135,.13,2.32),elmJ)
   if not far:
    for z in (-.691,-.229,.229,.691):box((x,y+.292,z),(2.14,.063,.049),0x633f24)
    path([(x+t*.985+.082*cos(i*pi/6),y+.32+.091*sin(i*pi/6),0) for i in range(7)],.026,iron,2,5)
 for x,z in [(-4.21,4.15),(2.25,4.23),(3.46,-4.02),(4.57,-4.01)]:
  basket(x,z,.453)
 # Horizontal windlass forward of the foremast and crew walk.
 x=15.26;y=level(x)
 for s in (-1,1):
  box((x,y+.433,s*.942),(.21,.923,.198),elmJ)
  rod((x,y+.918,s*1.08),(x,y+.918,s*1.211),.247,pitchJ,0,7,cap=True)
  rod((x+.386,y+.414,s*1.121),(x-.386,y+1.422,s*1.121),.057,elmJ,0,5)
 rod((x,y+.918,-1.24),(x,y+.918,1.24),.189,elmJ,0,9,cap=True)
 for j in range(9):
  rod((x,y+.918,-.54+j*.117),(x,y+.918,-.437+j*.117),.226,rope28,13,8)
 leads()


# Same ornament at the timber and the outer plated surface.
def paintedWave29(s,offset):
  # Tied racks beneath the projecting catheads and a swept red cheek.
  for k in range(22):
   def p(u,v):
    t=(k+u)/22
    return side(11.07+6.76*t,3.02+.36*cos(t*6.2)+.057*t+.433*t*t+v*(.061+.576*t),s,offset)
   quad([p(0,0),p(1,0),p(1,1),p(0,1)],redJ,13)
   rod(p(0,0),p(1,0),.036,giltJ,13,5)
