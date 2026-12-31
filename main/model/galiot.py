"""20 · Galiot. Light, open-ended oared scout, with no raised stern cabin.
Only the continuous hull participates in displacement, not the oar gangway,
gun flats or spur. Dimensions are the project's 35-unit loft coordinates.
"""
from loft import slice_mesh
import numpy as np
form=Form('galiot')
side,depth=form.side,form.sheer
lake=0x12635c
madder=0x9e3721
lining=0xe9d5ad
burnt=0x40281d
gilt=0xdba352
pine=0xb88755
def level(x):return 1.60 if abs(x)>=9.45 else 1.10

def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  c=pine if part=='deck' else tint(0x553723 if h<0 else 0x975832,[1,.935,1.077,.856,1.06,.975][i%6])
  quad(q,c,1)
 form.shell(panel,far)
 start('01b • Scarfed green strakes')
 band(-17,18,.285,.81,lake,13,.023,ends=True)
 band(-17,18,.227,.33,lining,13,.035,ends=True)
 for h,r,c in [(.074,.064,burnt),(.793,.047,gilt),(.909,.077,oak)]:
  if h!=.793 or not far:rim(-17,18,h,r,c,13,.046)
 if not far:
  for s in (-1,1):
   for i in range(9):
    x=2.04*(i-4)
    tri([side(x+a,h,s,.052) for a,h in [(-.366,.795),(.326,.795),(.079,.427)]],lining,13)
    tri([side(x+a,h,s,.066) for a,h in [(-.196,.795),(.18,.795),(.076,.592)]],madder,13)
 path([(form.stem(y)+.029,y,0)for y in form.stem_heights()],.075,tar,0,5)
 rod((form.stern(form.heel_y),form.heel_y,0),(form.stem(form.heel_y),form.heel_y,0),.058,tar,0,6)
 start('02 • Corsia')
 box((0,1.002,0),(18.91,.196,1.04),oak,1)
 for i in range(5):
  box((0,1.088,.20*(i-2)),(18.90,.025,.196),pine if i%2 else 0xb97d49,1)
 for s in (-1,1):box((0,1.12,.50*s),(18.9,.065,.043),burnt)
 for x in (-2.3625,7.0875):
  box((x,1.115,0),(1.169,.018,.767),tar)
  for i in range(6 if far else 12):
   box((x-.521+i*1.042/(5 if far else 11),1.135,0),(.047,.038,.763),oak)
  for s in (-1,1):box((x,1.127,.381*s),(1.16,.047,.049),brass,13)
 start('03 • Flush end platforms')
 for end in (1,-1):
  length=8.55 if end==1 else 7.55
  n=10 if far else 20
  def edge(f,s):
   a=9.45+length*f
   w=(2.274-2.136*f**1.975 if end==1 else 2.298-1.083*f**1.83)
   return (a*end,1.60,s*w)
  for i in range(n):
   f,g=i/n,(i+1)/n
   for s in (-1,1):
    a,b=edge(f,s),edge(g,s)
    u,v=[side(end*(9.45+length*l),form.deck,s)for l in (f,g)]
    quad([u,v,b,a],lining,13)
    quad([a,b,edge(g,0),edge(f,0)],tint(pine,1.-.034*((i+int(s))%3)),1)
    rod(a,b,.075,oak,0,4)
    if not far:rod(add(a,(0,-.106,0)),add(b,(0,-.106,0)),.043,lake,13,4)
    if end==-1 or i<.8*n:
     def height(t):return .354+(.181 if end==-1 else .111)*t*t
     d,c=add(a,(0,height(f),0)),add(b,(0,height(g),0))
     rod(d,c,.054,gilt,13,4)
     if end==1 or f>.599:quad([a,b,c,d],lake,13)
     if i%(n//5)==0:
      rod(a,add(d,(0,.134,0)),.077,oak,0,6)
      rod(add(d,(0,.075,0)),add(d,(0,.155,0)),.082,brass,2,6,.077,cap=True)
  for f in (0,1):
   x=(9.45+length*f)*end
   quad([side(x,.90,-1),side(x,.90,1),edge(f,1),edge(f,-1)],oak,1)
  for i in range(2):
   box(((8.96+i*.33)*end,1.147+i*.166,0),(.335,.236,.96),pine,1)
 start('04 • Raked sternpost')
 build_rudder(form,steer,far=far)
 start('05 • Short beak and twin swivel pieces')
 for s in (-1,1):
  path([(15.21,1.59,1.29*s),(17.67,1.64,.294*s),(18.84,1.81,.11*s),(19.18,1.911,0)],.091,lake,13)
  path([(15.20,1.70,1.29*s),(17.68,1.747,.294*s),(18.84,1.915,.11*s),(19.18,2.01,0)],.034,lining,13)
  quad([(17.1,.36,.04*s),(17.87,1.17,.14*s),(19.18,1.91,0),(18.79,1.58,0)],oak,1)
  # Fixed lightly armed standard fit. These do not consume a broadside bay.
  x,z=13.30,1.38*s
  rod((x,1.60,z),(x,2.19,z),.114,oak,0,7,.088)
  for t in (-1,1):
   rod((x,2.09,z),(x,2.335,z+.126*t),.047,iron,2,5)
  back=(x-.46,2.26,z-s*.11)
  mouth=(x+1.018,2.42,z+.324*s)
  rod(back,mouth,.120,0x4d4941,2,8,.084,cap=True)
  rod(lerp(back,mouth,.93),mouth,.112,brass,2,8,.102,cap=True)
  rod(mouth,lerp(back,mouth,1.014),.068,coal,0,8,cap=True)
  if not far:
   rod(back,(x-.78,2.17,z-.15*s),.048,oak,0,5,.034)
   rod(lerp(back,mouth,.22),lerp(back,mouth,.27),.125,brass,2,8)
 rod((17.,1.37,0),(19.166,1.884,0),.235,oak,0,7,.092,cap=True)
 rod((18.85,1.788,0),(19.38,2.00,0),.124,brass,2,7,.041,cap=True)
 start('06 • Open tiller deck')
 for s in (-1,1):
  # Hinged stowage lockers flank the steering position.
  box((-13.38,1.783,s*1.369),(1.87,.363,.526),burnt)
  box((-13.38,1.998,s*1.369),(1.952,.089,.545),lake,13)
  for x in (-14.03,-12.73):box((x,2.047,s*1.369),(.087,.035,.541),brass,2)
  # Low split taffrail leaves room for the stern chaser.
  a=(-17.,1.60,s*1.209);b=(-17.11,2.25,s*1.289)
  rod(a,b,.082,oak,0,6)
  rod(b,(-16.29,2.031,s*1.331),.087,lake,13,5)
  rod(b,(-17.13,2.396,s*1.306),.106,gilt,13,7,.028,cap=True)
  if not far:
   for i in range(3):
    a=16.17-.422*i
    z=2.298-1.083*((a-9.45)/7.55)**1.83
    rod((-a,1.834,s*(z+.015)),(-a,1.834,s*(z+.076)),.115,lining,13,7,cap=True)

def fittings():
 # Two adjoining continuous skin belts; the aft wrap fits behind the hinge shoes.
 for ix,s in enumerate((1,-1)):
  start('Ports '+str(ix))
  x=15.11 if s==1 else -16.05
  z=0. if s==1 else -.73
  a=(x-.671*s,2.164,z)
  b=(x+(3.12 if s==1 else 2.525)*s,2.524,z)
  gun34(a,b,.225,(x,1.6,z))
 start('Ports 2')
 rod((17.57,1.183,0),(19.23,1.55,0),.211,iron,2,7,.126)
 rod((19.11,1.535,0),(19.97,1.64,0),.16,brass,2,7,.012,cap=True)

def broadside():
 # A short light gun can recoil fully between the ribs even at the fine ends.
 global fixture
 pins=[]
 xyz=np.frombuffer(next(iter(parts.values())),dtype='6f4')[:,:3].astype(float)
 for bank,x in enumerate((11.45,-11.45)):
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
  with (root/'galiotPorts.inc').open('w')as out:
   print('constant float3 galiotMount[]={',file=out)
   for p in pins:print('float3(%.6f,%.6f,%.6f),'%p,file=out)
   print('};',file=out)
exec(compile((root/'familyrig.py').read_text(),str(root/'familyrig.py'),'exec'))
