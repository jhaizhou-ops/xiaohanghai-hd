"""21 • Mediterranean galley. Immersed timbers only in the displacement mesh.
The two firing platforms, tent, corsia, seats and outrigger are topside loads.
All dimensions use the game's common 35-unit station baseline."""
from loft import slice_mesh
import numpy as np
form=Form('galley')
side,depth=form.side,form.sheer
lake=0x134653
madder=0x993324
lining=0xe9cea0
burnt=0x402821
gilt=0xe1af56
def level(x):return 1.60 if abs(x)>=10.7 else 1.10 if abs(x)<10.7 else form.deck+depth(x)

def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  c=0xb68150 if part=='deck' else tint(0x563926 if h<0 else 0x7e442c,[1,.94,1.073,.875,.99][i%5])
  quad(q,c,1)
 form.shell(panel,far)
 start('01b • Low waterway and wales')
 for h,r,c in [(.06,.068,burnt),(.31,.034,gilt),(.775,.051,gilt),(.91,.076,burnt)]:
  if not far or h in (.06,.91):rim(-17,18,h,r,c,13,.052)
 band(-17,18,.275,.787,lake,13,.033,ends=True)
 if not far:
  # A copper quatrefoil between the tholes breaks the long navy stripe.
  for s in (-1,1):
   for j in range(13):
    x=(j-6)*1.72
    for w,c,d in ((.241,gilt,.045),(.138,madder,.063)):
     quad([side(x+a,.535+b,s,d)for a,b in [(-w,0),(0,-.76*w),(w,0),(0,.76*w)]],c,13)
 path([(form.stem(y)+.033,y,0)for y in form.stem_heights()],.088,tar,0,5)
 rod((form.stern(form.heel_y),form.heel_y,0),(form.stem(form.heel_y),form.heel_y,0),.078,tar,0,6)
 start('02 • Corsia')
 box((0,1.003,0),(21.4,.19,.897),oak,1)
 for i in range(5):
  box((0,1.083,.173*(i-2)),(21.43,.035,.167),wood if i%2 else 0xbe8e58,1)
 for s in (-1,1):
  box((0,1.117,.436*s),(21.4,.082,.053),burnt)
  if not far:box((0,1.16,.436*s),(21.4,.011,.034),gilt,13)
 for x in [-5.35,5.35]:
  box((x,1.108,0),(1.125,.014,.734),tar)
  for i in range(6 if far else 12):
   box((x-.521+i*1.042/(5 if far else 11),1.127,0),(.047,.033,.733),oak)
  for s in (-1,1):box((x,1.12,.361*s),(1.17,.041,.038),gilt,13)
 start('03 • Raised gun flats')
 # Horizontal platforms stand on the sheer, not on the waterline. An open centreline
 # above the fore chaser avoids a false wall through the gun bore.
 for end in (1,-1):
  length=7.3 if end==1 else 6.3
  n=10 if far else 20
  def edge(f,s):
   a=10.7+length*f
   w=(2.255-2.092*f**2.57 if end==1 else 2.25-.598*f**1.64)
   return (a*end,1.60,s*w)
  for i in range(n):
   f,g=i/n,(i+1)/n
   for s in (-1,1):
    a,b=edge(f,s),edge(g,s)
    u,v=[side(end*(10.7+length*l),form.deck,s)for l in (f,g)]
    quad([u,v,b,a],madder,13)
    quad([a,b,edge(g,0),edge(f,0)],wood,1)
    rod(a,b,.073,burnt,0,4)
    if not far:rod(add(a,(0,-.098,0)),add(b,(0,-.098,0)),.03,gilt,13,4)
    if end==-1 or i<.7*n:
     rod(add(a,(0,.48,0)),add(b,(0,.48,0)),.05,gilt,13,4)
     quad([a,b,add(b,(0,.46,0)),add(a,(0,.46,0))],lake,13)
     if i%(n//5)==0:
      rod(a,add(a,(0,.64,0)),.06,burnt,0,5)
      rod(add(a,(0,.58,0)),add(a,(0,.73,0)),.079,gilt,13,5,.025)
  for f in (0,1):
   x=(10.7+length*f)*end
   quad([side(x,.90,-1),side(x,.90,1),edge(f,1),edge(f,-1)],oak,1)
  for i in range(2):
   box(((10.205+i*.342)*end,1.147+i*.166,0),(.348,.236,.784),wood,1)
 start('04 • Raked sternpost')
 build_rudder(form,steer,far=far)
 start('05 • Boarding spur and gilded cheeks')
 for s in (-1,1):
  path([(15.79,1.60,1.38*s),(17.90,1.69,.355*s),(19.39,1.75,.15*s),(20.22,1.89,0)],.103,madder,13)
  path([(15.78,1.714,1.38*s),(17.90,1.802,.355*s),(19.39,1.865,.15*s),(20.22,1.994,0)],.037,gilt,13)
  quad([(17.19,.37,0),(17.83,1.13,.11*s),(20.22,1.89,0),(19.55,1.64,0)],oak,1)
 rod((17.,1.35,0),(20.25,1.86,0),.27,oak,0,7,.107,cap=True)
 rod((19.86,1.79,0),(20.47,1.95,0),.142,brass,2,7,.026,cap=True)
 sternTent()

def sternTent():
 start('06 • Striped stern pavilion')
 # Crown the fabric at each rib. The stitched hem follows the unsupported edge.
 def roof(t,z):
  return (-16.58+3.86*t,3.521+.292*(1.-z*z)-.065*sin(3*pi*t)**2,(1.646+.159*t)*z)
 for i in range(4):
  t=i/3
  for s in (-1,1):
   v=roof(t,s)
   rod((v[0],1.60,.95*v[2]),v,.062,burnt,0,6)
   rod(add(v,(0,-.04,0)),add(v,(0,.19,0)),.086,gilt,13,6,.023,cap=True)
   if not far:rod(add(v,(0,-.42,0)),add(v,(0,-.064,0)),.078,madder,13,6)
  path([add(roof(t,z/4),(0,-.04,0)) for z in range(-4,5)],.038,gilt,13,4)
 n=9 if far else 18
 for j in range(n):
  t,u=j/n,(j+1)/n
  hue=madder if (j*9//n)%2==0 else lining
  for k in range(-4,4):
   a,b=k/4,(k+1)/4
   quad([roof(t,a),roof(u,a),roof(u,b),roof(t,b)],hue,13)
  for s in (-1,1):
   a,b=roof(t,s),roof(u,s)
   l,r=add(a,(0,-.179,0)),add(b,(0,-.179,0))
   p=add(lerp(l,r,.5),(0,-.127,0))
   quad([a,b,r,l],hue,13)
   tri([l,r,p],hue,13)
   if not far:path([l,p,r],.018,gilt,13,4)
 for t in [0,1]:path([roof(t,z/4)for z in range(-4,5)],.053,gilt,13,5)
 for s in (-1,1):
  # Wooden stern gallery and stepped gilded balusters.
  rod((-17,1.72,s*1.62),(-15.05,1.91,s*1.76),.092,madder,13,6)
  for z in [.28,.73,1.17,1.59]:
   rod((-17,1.60,s*z),(-17,2.11,s*z),.064,gilt,13,4)
  rod((-17,2.11,0),(-17,2.11,s*1.64),.067,burnt)
  if not far:
   for j in range(8):
    x=-16.63+j*.568
    w=2.25-.598*((-x-10.7)/6.30)**1.64
    for u in (-1,1):
     rod((x-.23*u,1.658,s*(w+.069)),(x+.23*u,2.00,s*(w+.025)),.022,gilt,13,4)

def fittings():
 # Two adjoining continuous skin belts; the aft wrap fits behind the hinge shoes.
 for ix,s in enumerate((1,-1)):
  start('Ports '+str(ix))
  x=14.96 if s==1 else -16.05
  z=0. if s==1 else -.804
  a=(x-.671*s,2.164,z)
  b=(x+(3.59 if s==1 else 2.525)*s,2.524,z)
  gun34(a,b,.225,(x,1.6,z))
 start('Ports 2')
 rod((17.57,1.183,0),(20.74,1.55,0),.211,iron,2,7,.126)
 rod((20.63,1.535,0),(21.61,1.64,0),.16,brass,2,7,.012,cap=True)

def broadside():
 # A short light gun can recoil fully between the ribs even at the fine ends.
 global fixture
 pins=[]
 xyz=np.frombuffer(next(iter(parts.values())),dtype='6f4')[:,:3].astype(float)
 for bank,x in enumerate((12.55,-12.55)):
  start('Battery '+str(bank))
  y=.85
  rib=slice_mesh(xyz,y)
  for u in (x-1,x,x+1):
   for s in (-1,1):
    pin=u,y,s*(float(np.interp(u,rib[:,0],rib[:,1]))+.236)
    idx=len(pins);pins.append(pin)
    def at(dy,dz,dx=0):return add(pin,(dx,dy,dz*s))
    fixture=idx,0
    box(pin,(.865,.942,.31),oak)
    box(at(0,.158),(.705,.79,.04),0x190f0b)
    if not far:
     for d in (-1,1):
      box(at(.412*d,.161),(.865,.069,.058),brass)
      box(at(0,.161,.383*d),(.061,.79,.058),burnt)
    fixture=idx,11
    box(at(.50,.639),(.81,.066,.859),madder,13)
    if not far:
     for dx in (-.244,.244):box(at(.546,.64,dx),(.055,.034,.784),iron,2)
    fixture=idx,10
    rod(at(0,.061),at(0,.939),.176,0x514938,2,8,.134,cap=True)
    rod(at(0,.875),at(0,.968),.153,brass,2,8,.151,cap=True)
    rod(at(0,.959),at(0,.981),.109,0x161719,2,8,cap=True)
    fixture=None
 if not far:
  with (root/'galleyPorts.inc').open('w')as out:
   print('constant float3 galleyMount[]={',file=out)
   for p in pins:print('float3(%.6f,%.6f,%.6f),'%p,file=out)
   print('};',file=out)
exec(compile((root/'galley_rig.py').read_text(),str(root/'galley_rig.py'),'exec'))
