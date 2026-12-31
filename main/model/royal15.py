"""No.15 • Dawn. Local additions to the loft, in ship coordinates.
Loaded only by caravel.py for the line-of-battle ship, both detail levels."""
blue=0x102e4e
azure=0x215176
leaf=0xf3c269
glint=0xffda87
shade=0xa0622b
rope=0x35241a
tarred=0x241c1a
scarlet=0x942817

def curve(pts,r,col,mat=13,n=12):
 def fetch(t):
  q=pts
  while len(q)>1:q=[lerp(a,b,t)for a,b in zip(q,q[1:])]
  return q[0]
 if far:n=max(3,n//2)
 path([fetch(i/n)for i in range(n+1)],r,col,mat,4)

def royal_sprit(groups):
 start('Beakhead and jibboom')
 a=(14.63,level(14.63)+.33,0)
 b=(24.18,9.99,0); c=(29.35,11.36,0)
 mid=lerp(a,b,.72)
 rod(a,b,.344,0x784629,0,10,.206,cap=True)
 rod(add(mid,(0,.28,0)),c,.184,0xb5793c,0,8,.085,cap=True)
 for u in (.11,.20,.34,.49,.67,.77,.86,.956):
  z=.362-.139*u
  rod(lerp(a,b,u),lerp(a,b,u+.028),z,tarred,0,8)
  rod(lerp(a,b,u),lerp(a,b,u+.007),z+.009,leaf,13,8)
 for i in range(2):
  tip=(24.18+i*5.17,9.99+i*1.37,0)
  rod(add(tip,(0,-.13,0)),add(tip,(0,.13,0)),.19 if i else .274,leaf,13,8,.134,cap=True)
  line((form.stem(2.19+i*.63)-.089,2.19+i*.63,0),lerp(b,c,.18*i),.079-i*.027,rope,3)
 for s in [-1,1]:
  for i in (0,1):
   fair=(18.04,5.02+.22*i,.61*s)
   line(side(14.04,4.52,s,.33),fair,.055-i*.014,rope,2)
   line(fair,lerp(b,c,.21*i),.055-i*.014,rope,3)
 # Curved head rails sweep out of the cheeks, clear of the anchors.
 for s in (-1,1):
  def cheek(k,u):
   pts=[side(14.9,4.63-.59*k,s,.19),(17.8,4.70-.5*k,s*2.21),
        (20.26,5.92-.68*k,s*1.04),(22.7-k*.4,8.14-.31*k,.14*s)]
   while len(pts)>1:pts=[lerp(a,b,u)for a,b in zip(pts,pts[1:])]
   return pts[0]
  for k in range(3):
   path([cheek(k,i/16) for i in range(17)],.103 if k!=1 else .084,leaf if k!=1 else azure,13,5)
  for i in range(7):
   t=.24+.108*i
   path([cheek(2,t),cheek(1,t+.01),cheek(0,t+.02),(17.4+i*.75,6.48+1.30*(i/6)**1.6,s*(.60-.07*i))],.069,shade,13,5)
 # Carved cutwater below the grating.
 for s in (-1,1):
  q=[(16.76,2.33),(17.5,5.88),(21.95,7.63),(22.86,7.92),(21.08,6.18),(18.35,4.14)]
  for i in range(1,len(q)-1):tri([(x,y,.145*s)for x,y in (q[0],q[i],q[i+1])],blue,13)
  curve([(16.76,2.33,s*.156),(19.23,5.39,s*.156),(21.74,5.66,s*.156),(22.86,7.92,s*.156)],.122,leaf)
  for i in range(3):
   curve([(21.6,7.18,s*.27),(20.18,6.13+i*.25,s*.32),(19.75,6.68+i*.25,s*.32)],.067,leaf)
 eagle15()

def rosette():
 # Cast compass in the existing stem shoe. Decorative preview only.
 start('Figure rose')
 x,y=(22.29,level(18)+1.64) if _code in (5,6) else (22.48,level(18)+1.64) if _code==14 else (22.77,8.21)
 r=.58 if _code==14 else .79
 rod((x,y,-.146),(x,y,.146),r,blue,13,16,cap=True)
 for s in (-1,1):
  def pt(i,w,z):return (x+w*r*cos(i*pi/8),y+w*r*sin(i*pi/8),s*z)
  for i in range(16):
   rod(pt(i,1,.153),pt(i+1,1,.153),.047,leaf,13,5)
   tri([pt(i,.92 if i%2==0 else .34,.169),pt(i+1,.34 if i%2==0 else .92,.169),pt(0,0,.33)],leaf if i%2 else shade,13)
  rod(pt(0,0,.24),pt(0,0,.385),.122,glint,13,8,.071,cap=True)
def royal_mast(j,axis,crossAt,top,deck,heel):
 y=crossAt+.47 if j!=2 else (15.60 if _code==14 else 16.96)
 r=((1.03,1.21,.86) if _code==14 else (1.29,1.43,1.04))[j]
 # Fighting tops and trestletrees
 t=add(axis(y),(-.51,0,0))
 rod(add(t,(0,-.48,0)),t,.49,0x483128,0,12,r,cap=True)
 rod(t,add(t,(0,.19,0)),r,blue,13,12,r,cap=True)
 rod(add(t,(0,.17,0)),add(t,(0,.25,0)),r+.034,leaf,13,12,cap=True)
 if not far:
  for k in range(7):
   a=(k/6-.5)*pi*.77
   p=add(t,(-r*cos(a),.16,r*sin(a)))
   rod(p,add(p,(0,.43,0)),.039,tarred,0,4)
   if k:rod(lastD,add(p,(0,.43,0)),.047,oak,0,4)
   lastD=add(p,(0,.43,0))
 for n in range(8):
  a=2*pi*n/8
  rod(add(t,(r*.89*cos(a),.03,r*.89*sin(a))),add(t,(.07,-1.12,0)),.068,rope,0,4)
 for sign in (-1,1):
  if j==2 and sign==1:continue
  if sign==1:start("Standing gear starboard "+str(j))
  mid=heel-3.28 if j!=2 else heel-.87
  if iberian:mid=heel-(4.05 if j!=2 else .87)
  length=2.79 if j!=2 else 1.82
  h=(_upper if j==2 else _main)+depth(mid)-(.08 if _code==14 else .26)
  if iberian:h=level(mid)-.076
  z=abs(side(mid,h-depth(mid),1,.6)[2])
  # Chainwales carry the lower deadeyes. No blocks over the live gun muzzles.
  box((mid,h,sign*(z-.36)),(length+.48,.16,1.08),0x452a1a)
  box((mid,h+.04,sign*(z+.18)),(length+.53,.08,.104),leaf,13)
  n=((5,6,4) if _code==14 else (6,7,4))[j] if not far else 3
  lower=[];upper=[]
  for i in range(n):
   u=i/(n-1);x=mid+length*(u-.5)
   a=(x,h+.55,sign*(z+.05))
   b=add(axis(y-.35),(-.61+.24*u,0,sign*.27))
   lower.append(a);upper.append(b)
   line(a,b,.046 if i in (0,n-1) else .033,tarred,2)
   rod((x,h,sign*z),a,.052,rope,3,4)
   if far:continue
   eye_block((x,a[1],sign*(z+.075)),sign,.137,0x795232,tarred,0xdbb375)
   for dy in (-.28,):
    rod((x,a[1]+dy,sign*(z-.06)),(x,a[1]+dy,sign*(z+.172)),.123,rope,0,7,cap=True)
    rod((x,a[1]+dy,sign*(z+.14)),(x,a[1]+dy,sign*(z+.19)),.073,shade,13,6,cap=True)
   if _code in (5,6,14):
    rod((x,h,sign*z),side(x,h-depth(x)-.19,sign,.06),.044,tarred,2,4)
   elif abs(x)<3.95 or 8<x<12 or x<-8.3:
    rod((x,h-.04,sign*z),side(x,h-depth(x)-1.53,sign,.14),.054,tarred,2,4)
  if not far:
   N=int((y-h-1)/.31)
   for i in range(1,N):
    t0=i/N*.86
    line(lerp(lower[0],upper[0],t0),lerp(lower[-1],upper[-1],t0),.020,0x483020)
  base=add(t,(-.67,.22,sign*r*.67))
  for dx in (0.,.89):
   line(add(base,(dx,0,0)),axis(top-4.42,sign*.13),.041,tarred,2)
  line((mid-length*.61,h+.09,sign*z),axis(top-3.5,sign*.19),.046,rope,3)
  if j!=2:
   line((mid-length*.5,h+.38,sign*z),axis(top-.76,sign*.16),.033,tarred,3)
 start("Standing gear stays "+str(j))
 # Standing stays cross the gap between a masthead and the mast before it.
 if j:
  fore=(10.9,30.58,0) if j==1 else (-.98,27.4,0)
  if iberian:fore=(10.5,29.6,0) if _code==6 and j==1 else (10,27.9,0) if j==1 else (-.92,26.1,0)
  if _code==14:fore=(10.8,29.46,0) if j==1 else (-.22,26.30,0)
  line(axis(top-.45),fore,.056,tarred,3)
  line(axis(top+.19),add(fore,(0,-3.15,0)),.05,tarred,3)
  if j==1:line(axis(top+.18),add(fore,(0,-7.2,0)),.054,rope,4)

def counter15(u):
 t=u*2-1
 return (-19.54+.51*t*t,7.02+.35*t*t,t*3.37)
def crest15(u):
 x,y,z=counter15(u)
 return x-.06,y+1.66-.98*(2*u-1)**2+.09*cos(6*pi*u),z

def royal_stern():
 # Tucked gallery on cantilevered knees. Glass, sash and crown follow
 # the curved transom and side returns; all cells use the cabin-light dye.
 def wall(p,n,sidewall=False):
  def pt(u,v,a=0):
   return p(u,v,a)
  def ribbon(u,w,v,h,o,c):
   quad([pt(u,v,o),pt(w,v,o),pt(w,h,o),pt(u,h,o)],c,13)
  for i in range(n):
   a=i/n;b=(i+1)/n;u=(a+b)*.5
   for y in [0,1]:
    def at(f,v,d):return pt(a+(b-a)*f,y+v,d)
    quad([at(0,0,0),at(1,0,0),at(1,1,0),at(0,1,0)],blue,13)
    for f,h,k,col in [(.062,.108,.034,leaf),(.103,.151,.056,tarred),(.133,.189,.074,0x214753)]:
     quad([at(f,h,k),at(1-f,h,k),at(1-f,1-h,k),at(f,1-h,k)],col,13)
    if not far:
     for v in (.235,.515,.786):
      rod(at(.132,v,.089),at(.868,v,.089),.015,0xc0935b,13,4)
     for u15 in (.317,.683):
      rod(at(u15,.173,.083),at(u15,.827,.083),.016,0xc0935b,13,4)
     for d in (.071,.924):
      rod(at(d,.053,.095),at(d,.953,.095),.028,shade,13,5)
      for h15 in (.10,.84):
       rod(at(d,h15,.087),at(d,h15+.084,.087),.056,leaf,13,6)
     rod(at(.5,.18,.089),at(.5,.82,.089),.026,leaf,13,4)
     curve([at(.09,.826,.095),at(.52,1.027,.118),at(.91,.826,.095)],.032,glint,13,11)
    rod(at(0,0,.058),at(0,1,.058),.067,leaf,13,5,.045)
    if i==n-1:rod(at(1,0,.058),at(1,1,.058),.067,leaf,13,5,.045)
   for v in (0,1,2):
    rod(pt(a,v,.06),pt(b,v,.06),.134,tarred,0,5)
    rod(pt(a,v+.017,.174),pt(b,v+.017,.174),.060,leaf,13,5)
    if not far:rod(pt(a,v-.071,.157),pt(b,v-.071,.157),.025,shade,13,4)
   if sidewall:
    # A concave blue hood above each bay ends in a gilt flute.
    def hood(f,v):
     q=pt(f,2,.04)
     return (q[0],q[1]+.63*v,q[2]*(1.-.217*v))
    quad([hood(a,0),hood(b,0),hood(b,1),hood(a,1)],azure,13)
    rod(hood(a,0),hood(a,1),.057,leaf,13,5)
    rod(hood(a,1),hood(b,1),.067,leaf,13,5)
    t=pt(u,0,.1);end=side(-16.98+u*3.4,2.12+u*.76,sign,.08)
    curve([t,add(t,(.25,-.81,-.08*sign)),add(end,(-.24,.45,0)),end],.115,shade,13,7)
    quad([pt(a,0),pt(b,0),side(-16.95+b*3.31,3.26,sign),side(-16.95+a*3.31,3.26,sign)],blue,13)
 def back(u,v,o=0):
  t=u*2-1
  return (-18.86-.34*v+.51*t*t-o,4.04+1.49*v+.35*t*t,t*(3.56-.095*v))
 wall(back,9)
 galleriesD(back)
 for sign in (-1,1):
  def flank(u,v,o=0):
   outer=back(int(sign==1),v)
   return (outer[0]+(-13.61-outer[0])*u,outer[1]-.84*u+.18*u*u,
           sign*(abs(outer[2])+.45*sin(pi*u)+.37*u+o))
  wall(flank,5,True)
  bays,width,height,bend=outfitD['gallery']['return']
  gallery(flank,bays,width,height,leaf,tarred,blue,0x885939,0x995b25,bend,ends=(1.,))
  return_join(back,flank,sign,outfitD["gallery"]["transom"][1],width,height,leaf,tarred,blue,0x995b25)
  for v in (0,2):
   for i in range(5):
    u=i/5
    quad([flank(u,v),flank(u+.2,v),(-13.61,4.1+v*1.46,0),(-17.02,4.1+v*1.46,0)],_body,1)
  if not far:
   for j in range(5):
    u=(j+.5)/5
    d=flank(u,2,.096)
    q=add(d,(0,.52,-sign*.54))
    rod(d,q,.029,shade,13,5)
    for t in (.21,.63):
     c=lerp(d,q,t)
     rod(c,add(c,(0,.022,.023*sign)),.048,leaf,13,6,cap=True)
  for i in range(4):
   u=.5+sign*(i+.5)/8
   p=back(u,0,.05)
   q=(-16.48,2.47,p[2]*.7)
   curve([p,add(p,(.11,-.79,0)),q],.134,shade)
  # Separate bases for each finial and a rail that returns to the helm.
  path([flank(i/5,2,.03)for i in range(6)],.104,leaf,13)
  p=flank(0,2,.09)
  rod(p,add(p,(0,.93,0)),.128,shade,13,6,.067)

 # Counter under the overhang and the deck above the gallery.
 for i in range(18):
  a=i/18;b=(i+1)/18
  for v,h,c in [(0,2.81,_body),(2,level(-17),_deck)]:
   quad([back(a,v),back(b,v),(-16.9,h,(b*2-1)*2.63),(-16.9,h,(a*2-1)*2.63)],c,1)
  if i not in (3,4,5,12,13,14):
   quad([back(a,2),back(b,2),crest15(b),crest15(a)],blue,13)
   rod(crest15(a),crest15(b),.10,leaf,13,6)
 start('Removable stern crest')
 for i in (3,4,5,12,13,14):
  a=i/18;b=(i+1)/18
  quad([back(a,2),back(b,2),crest15(b),crest15(a)],blue,13)
  rod(crest15(a),crest15(b),.10,leaf,13,6)
 # Compass rose and opposing carved scrolls.
 x=-19.75;y=7.83
 for s in (-1,1):
  for j in range(2):
   curve([(x,y,s*.42),(x+.03,y+.62-j*.96,s*1.35),
          (x+.17,y-.64+j*.76,s*2.15),(x+.40,y+.07,s*3.15)],.054,leaf,13,21)
 start("Fixed compass medallion")
 for i in range(16):
  a=i*pi/8;r=.77 if i%2==0 else .554
  b=(x-.085,y+r*sin(a),r*cos(a))
  for s in (-1,1):
   tri([(x-.17,y,0),b,(x,y+.31*sin(a+s*.19),.31*cos(a+s*.19))],glint if s==1 else shade,13)
 rod((x+.17,y,0),(x-.21,y,0),.265,leaf,13,12,.20,cap=True)
 rod((x-.21,y,0),(x-.25,y,0),.144,scarlet,13,12,cap=True)
 start("Removable stern relief")
 relief15(x,y)
 start("Removable stern fillets")
 # Rolled taffrail mouldings and the stern colours.
 for sign in [-1,1]:
  for j in range(2):
   u=sign*(1.88+j*.81)
   pts=[(-19.66+.039*u*u,7.83+.19*cos(i*pi/6),u+sign*.30*sin(i*pi/6))for i in range(13)]
   path(pts,.032,glint,13,4)
 start("Taffrail staff")
 mast=(-20.91,12.85,0)
 rod((-18.38,7.02,0),(-20.91,10.05,0),.144,oak,0,8,.108,cap=True)
 rod((-20.91,10.05,0),mast,.106,oak,0,8,.074,cap=True)
 rod(mast,add(mast,(0,.28,0)),.184,leaf,13,8,.034,cap=True)
 for sign in [-1,1]:
  cleat=add(crest15(.5+.113*sign),(0,-.05,0))
  line((-20.91,10.05,0),cleat,.044,rope)
  rod(cleat,add(cleat,(-.12,0,0)),.077,shade,13,6,cap=True)
 _light()
 start('Aft ensign')
 n=10 if far else 22
 for i in range(n):
  for j in range(8):
   uv=[((i+a)/n,(j+b)/8)for a,b in ((0,0),(1,0),(1,1),(0,1))]
   quad([add(mast,(-4.88*u,-2.46*v,0))for u,v in uv],scarlet,7,8,uv)

def launch15():
 # Eight metre ship's boat on cradles over the forward hatch, open interior.
 x=4.73; y=level(x)+.52
 for k in (-1,1):
  box((x+k*1.6,y-.26,0),(.183,.51,1.53),oak)
  for s in (-1,1):rod((x+k*1.6,y-.4,s*.71),(x+k*1.6,y+.17,s*.6),.082,umber)
 def rail(i,l,s,off=0):
  t=i/8-1
  w=(1-abs(t)**2.48)**.68
  return (x+2.61*t*(.89+.11*l),y+.81*l+.22*t*t,s*(.04+(.24+.63*l)*w+off))
 for s in (-1,1):
  for i in range(16):
   for j in range(4):
    b=j*.25;h=b+.25
    quad([rail(i,b,s),rail(i+1,b,s),rail(i+1,h,s),rail(i,h,s)],(0x482319,0x753921,0xbc7945,blue)[j],1 if j<3 else 13)
   rod(rail(i,1,s),rail(i+1,1,s),.055,leaf,13,4)
   if i%2==0 and not far:rod(rail(i,.01,s),rail(i,.96,s),.034,oak)
  for t in (-.93,.93):line((x+t,y+.89,0),(x+t,y-.41,s*1.18),.041,rope)
 for i in (3,5,7,9,11,13):
  _,h,w=rail(i,.75,1)
  box((rail(i,.75,1)[0],h,0),(.28,.068,2*w),wood)
 rod(rail(0,0,1),rail(16,0,1),.099,umber)
 for s in (-1,1):
  rod((x-2,y+.75,s*.19),(x+1.97,y+.75,s*.39),.047,oak)
  rod((x+1.45,y+.76,s*.359),(x+2.11,y+.76,s*.396),.092,wood,0,4)

def royal_work():
 start('Barge, bitts and capstan')
 launch15()
 brightwork15()
 wheel_and_bitts()
 fittingD()
 start('15 Rudder')

def wheel_and_bitts():
 # Wheel, brass boss, teak spokes and individually turned handgrips.
 x,h,z=_posts['helm'];h+=.76
 for k in (-1,1):
  box((x+k*.164,h-.33,z),(.148,.96,.165),umber)
 rod((x-.35,h,z),(x+.35,h,z),.14,leaf,13,8,cap=True)
 for i in range(12):
  def spoke(r,a):return (x,h+r*cos(a*pi/6),z+r*sin(a*pi/6))
  rod(spoke(.12,i),spoke(.597,i),.032,oak,0,4)
  rod(spoke(.45,i),spoke(.45,i+1),.048,leaf,13,5)
  rod(spoke(.54,i),spoke(.64,i),.047,umber,0,5)
 for x in (-7.08,8.31):
  y=level(x)
  for h,w,r,c in [(0,.18,.52,tarred),(.18,.67,.339,oak),(.64,.78,.50,leaf),(.78,.87,.43,tarred)]:
   rod((x,y+h,0),(x,y+w,0),r,c,13 if c==leaf else 0,12,cap=True)
  for i in range(6):
   a=i*pi/3
   rod((x+.36*cos(a),y+.66,.36*sin(a)),(x+1.25*cos(a),y+.69,1.25*sin(a)),.047,wood)
 for sign in (-1,1):
  for x in (-12.35,-7.47,2.14,5.29,8.10,11.69):
   y=level(x);z=(deckHalf(x)-.37)*sign
   for d in (-.38,.38):
    box((x+d,y+.47,z),(.163,.94,.176),tarred)
    box((x+d,y+.96,z),(.195,.085,.203),leaf,13)
   box((x,y+.62,z),(.98,.095,.211),oak)
   if not far:
    for i in range(3):
     r=.176+i*.056
     path([(x+r*cos(j*pi/6),y+.074,z-.68*sign+r*sin(j*pi/6))for j in range(13)],.029,0xd6ad6b,0,3)
  if _code==14:continue
  # Weatherdeck breastworks with brass-capped verticals and paired fillets.
  for a,b,h in [(-16.95,_aft,_upper),(_fore,layouts['bow']['railBreak'][0],_fo)]:
   for i,j in zip(_stations(a,b),_stations(a,b)[1:]):
    def p(u,v):return add(side(u,h,sign,.064),(0,v,0))
    quad([p(i,.01),p(j,.01),p(j,.56),p(i,.56)],blue,13)
    for v in (.025,.56):rod(p(i,v),p(j,v),.042,leaf,13,4)
    rod(p(i,0),p(i,.88),.059,shade,13,5)


