"""22 · Mediterranean two-mast flagship. Only the continuous wood shell
enters the hydrostatic table. The upper gallery and spur are structural loads."""
from loft import slice_mesh
import numpy as np
form=Form('real')
side,depth=form.side,form.sheer
wine=0x7f2026
madder=0xb42f22
ink=0x192d3d
lining=0xe8c886
burnt=0x3e201d
gilt=0xe3af50
honey=0xbd7b22
gunmetal=0x343331
def level(x):return 1.85 if abs(x)>=11.35 else 1.10
def edge(end,f,s):
 w=2.285-1.981*f**3.27 if end==1 else 2.32-.413*f**1.84
 return ((11.35+(6.65 if end==1 else 5.65)*f)*end,1.85,w*s)

def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  c=0xa5724a if part=='deck' else tint(0x503327 if h<0 else 0x88462b,[1,.94,1.073,.875,.99][i%5])
  quad(q,c,1)
 form.shell(panel,far)
 start('01b • Lacquered wales')
 band(-17,18,.26,.848,wine,13,.033,ends=True)
 for h,r,c in [(.055,.091,burnt),(.308,.041,gilt),(.551,.053,ink),(.796,.051,gilt),(.91,.076,burnt)]:
  if not far or h in (.055,.91):rim(-17,18,h,r,c,13,.052)
 if not far:
  for s in (-1,1):
   for j in range(17):
    x=(j-8)*1.34
    for w,c,d in ((.24,gilt,.129),(.128,ink,.142)):
     quad([side(x+a,.55+b,s,d)for a,b in [(-w,0),(0,-.76*w),(w,0),(0,.76*w)]],c,13)
 path([(form.stem(y)+.033,y,0)for y in form.stem_heights()],.088,tar,0,5)
 rod((form.stern(form.heel_y),form.heel_y,0),(form.stem(form.heel_y),form.heel_y,0),.078,tar,0,6)
 start('02 • Raised corsia')
 box((0,1.003,0),(22.7,.19,.92),oak,1)
 for i in range(5):
  box((0,1.083,.178*(i-2)),(22.7,.035,.172),wood if i%2 else 0xbf8854,1)
 for s in (-1,1):
  box((0,1.117,.455*s),(22.70,.082,.053),burnt)
  if not far:box((0,1.16,.455*s),(22.70,.011,.034),gilt,13)
 for x in [-4.26,4.26]:
  box((x,1.108,0),(1.125,.014,.734),tar)
  for i in range(6 if far else 12):
   box((x-.521+i*1.042/(5 if far else 11),1.127,0),(.047,.033,.733),oak)
  for s in (-1,1):box((x,1.12,.361*s),(1.17,.041,.038),gilt,13)
 start('03 • Fighting platforms')
 for end in (1,-1):
  length=6.65 if end==1 else 5.65
  n=10 if far else 20
  for i in range(n):
   f,g=i/n,(i+1)/n
   for s in (-1,1):
    a,b=edge(end,f,s),edge(end,g,s)
    u,v=[side(end*(11.35+length*l),form.deck,s)for l in (f,g)]
    quad([u,v,b,a],wine,13)
    quad([a,b,edge(end,g,0),edge(end,f,0)],tint(wood,1-.06*(i%3)),1)
    rod(a,b,.064,burnt,0,4)
    if not far:rod(add(a,(0,-.098,0)),add(b,(0,-.098,0)),.033,gilt,13,4)
    if end==-1 or i<.6*n:
     rail=.58 if end==1 else .49
     rod(add(a,(0,rail,0)),add(b,(0,rail,0)),.058,gilt,13,4)
     quad([a,b,add(b,(0,rail,0)),add(a,(0,rail,0))],ink,13)
     if i%(n//5)==0:
      rod(a,add(a,(0,.65,0)),.06,burnt,0,5)
      rod(add(a,(0,.58,0)),add(a,(0,.77,0)),.079,gilt,13,5,.025)
     if not far:
      mid=add(lerp(a,b,.5),(0,.10,s*.08))
      tri([add(mid,(-.144,.29,0)),add(mid,(.144,.29,0)),mid],gilt,13)
  for f in (0,1):
   x=(11.35+length*f)*end
   quad([side(x,.90,-1),side(x,.90,1),edge(end,f,1),edge(end,f,-1)],oak,1)
  for i in range(3):
   box(((10.47+i*.353)*end,1.20+i*.216,0),(.352,.229,.773),wood,1)
 start('04 • Raked sternpost')
 build_rudder(form,steer,far=far)
 start('05 • Boarding spur and gilded beak')
 # A boxed, tapered ram below the centreline chaser.
 beam=[(16.46,1.14,.664,.49),(17.56,1.30,.49,.418),(19.28,1.61,.34,.296),(21.85,1.95,.204,.189),(22.73,2.10,.072,.084)]
 for s in (-1,1):
  for j,((x,y,w,h),(a,b,r,q))in enumerate(zip(beam,beam[1:])):
   l0,l1=(x,y-h,w*s),(x,y+h,w*s)
   r0,r1=(a,b-q,r*s),(a,b+q,r*s)
   quad([l0,l1,r1,r0],wine if j<3 else honey,13)
   quad([l1,(x,y+h,0),(a,b+q,0),r1],wood,1)
   quad([l0,(x,y-h,0),(a,b-q,0),r0],oak,1)
   rod(l1,r1,.059,gilt,13,5)
   if not far:rod(l0,r0,.059,burnt,13,5)
  path([(15.57,1.82,1.49*s),(17.61,1.848,.58*s),(19.32,1.82,.355*s),(21.87,2.11,.22*s)],.086,madder,13)
  if not far:
   for i in range(8):
    w=i/8
    x,y,z=(18.07+3.47*w,1.427+.486*w,(.51-.265*w)*s)
    rod((x,y-.156,z),(x+.143,y+.18,z),.036,gilt,13,4)
 rod((22.48,2.06,0),(22.86,2.139,0),.156,brass,2,7,.024,cap=True)
 sternTent()

def sternTent():
 start('06 • Crimson command awning and carved gallery')
 # Five gilded transverse ribs. Scarlet silk droops between them.
 def roof(t,z):
  return (-16.55+4.68*t,3.518+.407*(1.-z*z)-.064*sin(4*pi*t)**2,(1.81+.29*t)*z)
 for i in range(5):
  t=i/4
  for s in (-1,1):
   v=roof(t,s)
   rod((v[0],1.85,.968*v[2]),v,.064,honey,0,6)
   rod(add(v,(0,-.035,0)),add(v,(0,.211,0)),.097,gilt,13,6,.025,cap=True)
   if not far:
    rod(add(v,(0,-.55,0)),add(v,(0,-.13,0)),.082,wine,13,6)
    for d in [-.63,-.18]:rod(add(v,(0,d,0)),add(v,(0,d+.079,0)),.099,gilt,13,6)
  path([add(roof(t,z/4),(0,.013,0)) for z in range(-4,5)],.041,gilt,13,4)
 n=8 if far else 24
 for j in range(n):
  t,v=j/n,(j+1)/n
  for k in range(-4,4):
   a,b=k/4,(k+1)/4
   hue=madder if k in (-2,-1,0,1) else wine
   quad([roof(t,a),roof(v,a),roof(v,b),roof(t,b)],hue,13)
  for s in (-1,1):
   a,b=roof(t,s),roof(v,s)
   lo,hi=add(a,(0,-.22,0)),add(b,(0,-.22,0))
   quad([a,b,hi,lo],wine,13)
   rod(lo,hi,.031,gilt,13,4)
   if not far:
    tip=add(lerp(lo,hi,.5),(0,-.147,0))
    tri([lo,hi,tip],gilt if j%3==1 else madder,13)
    rod(a,b,.037,honey,13,4)
 for s in (-1,1):
  path([add(roof(i/8,.55*s),(0,.023,0))for i in range(9)],.026,lining,13)
  # Distinct lit gallery with curved supports, side shields and pendants.
  for j in range(5):
   f=(j+.4)/5
   c=(-16.77+4.48*f,2.16,s*(1.989+.403*f))
   rod(add(c,(0,0,-.146*s)),c,.29,gilt,13,8,cap=True)
   rod(c,add(c,(0,0,.055*s)),.225,madder if j%2 else ink,13,8,cap=True)
   if not far:
    for q in (-1,1):rod(add(c,(0,0,s*.06)),add(c,(.139*q,.116,s*.06)),.044,gilt,13,4)
    path([add(c,(.048,.18,0)),add(c,(-.303,-.155,0)),add(c,(-.143,-.408,0))],.061,honey,13,4)
  rod((-16.57,1.85,s*1.48),(-16.57,3.06,s*1.48),.082,burnt,0,6)
  for y in [2.755,3.074]:rod((-16.57,y,s*1.48),(-16.57,y+.051,s*1.48),.162,gilt,13,6,cap=True)
  rod((-16.57,2.805,s*1.48),(-16.57,3.074,s*1.48),.132,lining,13,6)
  # Leave the stern gun port open in the centre-left portion.
  for z in [.21,1.34,1.75]:
   rod((-17,1.85,s*z),(-17,2.44,s*z),.057,gilt,13,4)
  rod((-17,2.44,s*1.34),(-17,2.44,s*1.88),.078,burnt,0,5)
  rod((-17,1.819,s*.147),(-17,1.819,s*1.87),.06,gilt,13,5)

def fittings():
 # Two adjoining continuous skin belts; the aft wrap fits behind the hinge shoes.
 def chaser(x,y,z,length,radius,d):
  off=radius*1.07
  for h in (-1,1):
   box((x,2.0,z+off*h),(min(2.09,length*.56),.286,.129),burnt,1)
   box((x,y-.14,z+off*h),(1.29,.304,.104),oak,1)
   rod((x,y-.097,z+.77*off*h),(x,y-.097,z+1.44*off*h),.086,brass,2)
  a=(x-.67*d,y,z)
  b=(x+length*d,y+.24,z)
  gun34(a,b,radius)
 start('Ports 0')
 chaser(14.20,2.425,0,4.386,.301,1)
 for s in (-1,1):chaser(13.85,2.314,s*.915,2.95,.181,1)
 start('Ports 1')
 chaser(-15.86,2.316,-.79,2.55,.194,-1)
 start('Ports 2')
 rod((17.92,.887,0),(21.69,1.587,0),.188,iron,2,7,.126)
 rod((21.57,1.57,0),(23.15,1.956,0),.164,brass,2,7,.021,cap=True)

def broadside():
 # A short light gun can recoil fully between the ribs even at the fine ends.
 global fixture
 pins=[]
 xyz=np.frombuffer(next(iter(parts.values())),dtype='6f4')[:,:3].astype(float)
 for bank,x in enumerate((13.025,-13.025)):
  start('Battery '+str(bank))
  y=1.11
  rib=slice_mesh(xyz,.899)
  for u in (x-.976,x,x+.976):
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
  with (root/'realPorts.inc').open('w')as out:
   print('constant float3 realMount[]={',file=out)
   for p in pins:print('float3(%.6f,%.6f,%.6f),'%p,file=out)
   print('};',file=out)
exec(compile((root/'familyrig.py').read_text(),str(root/'familyrig.py'),'exec'))
