"""23 · Galeazza. Closed water-displacing loft, raised upper works, two
gun platforms and a round battery. Escutcheons and colours are illustrative."""
import numpy as np
from loft import slice_mesh
form=Form('galleass')
depth,side=form.sheer,form.side
wine=0x742120
madder=0xae3228
ink=0x192c42
slate=0x263e50
burnt=0x322420
gilt=0xd7a456
honey=0xac783c
lining=0xf3dca3
gunmetal=0x344246
lightglass=0xa78348
darkglass=0x101f28
def level(x):return 1.78 if abs(x)<10.65 else 4.16 if x<-12.47 else 2.32

def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  tone=0xaf774c if part=='deck' else (0x573927 if h<0 else 0x6a3f2c)
  quad(q,tint(tone,[1,.94,1.06,.915,.99][i%5]),1)
 form.shell(panel,far)
 start('01b • Indigo topsides and rubbing strakes')
 band(-17,18,.41,1.569,ink,13,.034,ends=True)
 band(-17,18,.21,.37,wine,13,.043,ends=True)
 band(-17,18,1.24,1.43,madder,13,.059,ends=True)
 for h,r,c in [(.105,.093,burnt),(.398,.045,honey),(.61,.076,burnt),(1.226,.046,gilt),(1.44,.04,gilt),(1.56,.078,burnt)]:
  if not far or h in (.105,.61,1.44):rim(-17,18,h,r,c,13,.11)
 if not far:
  for s in (-1,1):
   for j in range(21):
    x=(j-10)*.98
    for r,c,d in [(.241,honey,.094),(.163,wine,.10)]:
     quad([side(x+a,.917+b,s,d)for a,b in [(-r,0),(0,-r),(r,0),(0,r)]],c,13)
    if j%2==0:
     path([side(x+.48,h,s,.122)for h in (.52,.94,1.38)],.053,oak,0,4)
 path([(form.stem(y)+.04,y,0)for y in form.stem_heights()],.106,burnt,0,5)
 rod((form.stern(form.heel_y),form.heel_y,0),(form.stem(form.heel_y),form.heel_y,0),.085,tar,0,6)
 start('02 • Raised central gangway')
 box((0,1.677,0),(21.3,.194,.90),oak,1)
 for i in range(5):box((0,1.764,.178*(i-2)),(21.3,.032,.172),tint(wood,1+.09*(i%2)),1)
 for s in [-1,1]:
  box((0,1.778,s*.445),(21.3,.086,.064),burnt)
  box((0,1.825,s*.445),(21.3,.015,.049),honey,13)
  for i in range(2):
   x=10.14+.338*i
   box((s*x,1.857+.175*i,0),(.349,.18,.79),wood,1)
 for x in (-3.30,4.50):
  box((x,1.791,0),(1.06,.019,.766),tar,1)
  n=6 if far else 10
  for i in range(n):box((x+.494-i*.988/(n-1),1.818,0),(.046,.048,.722),oak)
  for s in (-1,1):box((x,1.815,s*.367),(1.124,.063,.040),gilt,13)
 start('03 • Raised flats with flared knees')
 for end in (-1,1):
  length=7.35 if end==1 else 6.35
  def edge(f,s):
   # The inboard shoulders leave room for the last sweep to be secured.
   w0=2.55 if end<0 else 2.82
   w=w0+.45*sin(pi*f)-(1.68 if end>0 else .41)*f**3
   return (end*(10.65+length*f),2.32,s*w)
  n=12 if far else 22
  for s in (-1,1):
   for i in range(n):
    f,g=i/n,(i+1)/n
    a,b=edge(f,s),edge(g,s)
    l,r=[side(end*(10.65+length*t),1.58,s)for t in (f,g)]
    quad([l,r,b,a],wine,13)
    quad([edge(f,0),edge(g,0),b,a],tint(wood,[1,.93,1.06][i%3]),1)
    rod(a,b,.075,ink,13,4)
    rod(add(a,(0,-.122,0)),add(b,(0,-.122,0)),.044,gilt,13,4)
    if not far and i%3==2:rod(l,a,.061,burnt,0,4)
    if i<.23*n:
     rod(a,add(a,(0,.5,0)),.043,honey,13,4)
     rod(add(a,(0,.5,0)),add(b,(0,.5,0)),.05,gilt,13,4)
  for t in [0,1]:
   x=end*(10.65+length*t)
   quad([side(x,1.58,-1),side(x,1.58,1),edge(t,1),edge(t,-1)],burnt,1)
 start('04 • Raked sternpost')
 build_rudder(form,steer,far=far)
 start('05 • Stem and beak')
 for s in [-1,1]:
  q=[(16.53,2.165,1.57*s),(17.84,1.44,.47*s),(19.29,1.99,.205*s),(20.31,2.35,0)]
  path(q,.088,gilt,13,5)
  for a,b in zip(q,q[1:]):
   quad([a,b,add(b,(0,-.221,0)),add(a,(0,-.221,0))],madder,13)
  path([(p[0],p[1]-.235,p[2]) for p in q],.056,burnt)
 roundhouse()
 sterncastle()

def roundhouse():
 start('06 • Rounded forward barbette')
 # Continuous half-ellipse with five embrasures. Eased shoulders leave
 # passage from the upper deck into the working area of the chasers.
 def at(a,y,d=0):return (14.15+(3.78+d)*cos(a),y,(2.75+d)*sin(a))
 def cheek(a,b,low,high,c,d=0):
  quad([at(a,low,d),at(a,high,d),at(b,high,d),at(b,low,d)],c,13)
 n=30 if far else 60
 for i in range(n):
  a,b=(i/n-.5)*pi,((i+1)/n-.5)*pi
  mid=(a+b)/2
  gap=min(abs(mid-k*pi/5)for k in range(-2,3))<.13
  hi=2.455 if gap else 3.078
  p,t=at(a,2.321),at(b,2.321)
  tri([(14.15,2.321,0),p,t],tint(wood,1+.037*(i%2)),1)
  cheek(a,b,2.205,hi,ink)
  cheek(a,b,2.20,2.337,madder,.026)
  rod(at(a,hi),at(b,hi),.062,gilt,13,4)
  if not gap:
   if not far:
    cheek(a,b,2.585,2.93,madder,.018)
    rod(at(a,2.55,.03),at(b,2.55,.03),.038,honey,13,4)
   if i%(n//10)==0:
    rod(at(a,2.354,.04),at(a,3.178,.04),.056,gilt,13,5)
    rod(at(a,3.155,.04),at(a,3.317,.04),.092,honey,13,6,.02,cap=True)
  if not far and i%3==1:
   x,y,z=at(a,2.20)
   rod((x-.42*cos(a),1.76,z*.84),at(a,2.20),.078,burnt,0,5)
 for s in (-1,1):
  for y,r,c in [(2.26,.092,burnt),(2.957,.058,gilt)]:
   rod((12.38,y,s*2.59),(14.16,y,s*2.75),r,c,13)
  quad([(12.38,2.32,2.59*s),(14.16,2.32,s*2.75),(14.16,2.96,s*2.75),(12.38,2.96,s*2.59)],ink,13)
  for j in range(4):
   x=12.6+.436*j;z=s*(2.66+.038*j)
   rod((x,2.37,z),(x,2.996,z),.048,honey,13,5)
   if not far:rod((x,2.75,z),(x,2.75,z+s*.065),.145,gilt if j%2 else wine,13,7,cap=True)

 # Capstan behind the radial slides, port and starboard tackle chests.
 x=13.77
 for low,high,ra,rb,c in [(2.319,2.43,.46,.444,burnt),(2.43,2.792,.358,.271,oak),
      (2.792,2.928,.401,.401,madder),(2.928,2.976,.413,.413,gilt),(2.976,3.084,.31,.16,burnt)]:
  rod((x,low,0),(x,high,0),ra,c,13,10,rb,cap=True)
 if not far:
  for h in (2.51,2.58,2.65,2.72):
   r=.403-(h-2.32)*.20
   rod((x,h,0),(x,h+.046,0),r,hemp,0,10)
  for k in range(6):
   a=k*pi/3
   rod((x+.37*cos(a),2.861,.37*sin(a)),(x+.41*cos(a),2.861,.41*sin(a)),.046,tar,0,5,cap=True)
 for s in (-1,1):
  cx=12.979;cz=1.81*s
  box((cx,2.518,cz),(.942,.389,.59),oak,1)
  box((cx,2.726,cz),(.989,.122,.654),wine,13)
  for h in [-1,1]:
   box((cx+h*.319,2.593,cz),(.063,.424,.678),honey,13)
  box((13.967,2.378,cz),(.591,.113,.524),tar,1)
  if not far:
   for dx in [-.169,0,.169]:
    for dz in [-.105,.105]:
     rod((13.967+dx,2.422,cz+dz),(13.967+dx,2.52,cz+dz),.072,gunmetal,2,6,.052,cap=True)
   for h in (-1,1):
    rod((12.34+h*.053,2.336,1.754*s),(12.34+h*.053,2.349,2.381*s),.045,wood,0,6)
  for h in (-1,1):
   rod((13.83,2.339,.626*s+h*.078),(14.89,2.372,.833*s+h*.078),.064,honey,13,4)
   rod((13.83,2.367,.626*s+h*.078),(14.89,2.397,.833*s+h*.078),.039,oak,0,4)

def sterncastle():
 start('07 • High stern lodges with carved arcades')
 # A planked lookout deck with a central skylight and hatch drips.
 for t in range(9):
  box((-14.584,4.182,(t-4)*.466),(4.175,.024,.459),tint(wood,[.85,.97,1.03][t%3]),1)
 box((-13.562,4.229,0),(1.422,.107,1.073),burnt,1)
 box((-13.562,4.289,0),(1.262,.014,.948),darkglass,13)
 for t in range(5 if far else 11):
  box((-14.147+t*1.17/(4 if far else 10),4.316,0),(.054,.047,.954),honey,13)
 for h in (-1,1):
  box((-13.562,4.299,.501*h),(1.396,.079,.079),gilt,13)
  box((-13.562,4.312,.213*h),(1.249,.066,.051),oak,1)
  for x in (-13.72,-15.68):
   box((x,4.29,1.795*h),(1.185,.20,.31),burnt,1)
   box((x,4.425,1.795*h),(1.256,.081,.363),wine,13)
 # Thick lintel above a recessed, arched open gallery on three sides.
 box((-14.59,2.465,0),(4.19,.26,4.16),ink,13)
 box((-14.59,4.017,0),(4.36,.277,4.53),wine,13)
 for y,col,w in [(2.532,gilt,4.45),(3.90,honey,4.589),(4.145,burnt,4.61)]:
  box((-14.59,y,0),(4.47,.083,w),col,13)
 for s in (-1,1):
  for j in range(5):
   x=-16.438+j*.887
   rod((x,2.56,s*2.093),(x,3.891,s*2.093),.071,gilt,13,6)
   if not far:
    for y in [2.707,3.498]:
     rod((x,y,s*2.093),(x,y+.066,s*2.093),.115,brass,2,6)
   if j==4:continue
   if not far:rod((x+.28,2.24,s*2.53),(x,2.57,s*2.132),.076,burnt,0,4)
   mid=x+.4435
   box((mid,3.171,1.974*s),(.906,1.287,.054),darkglass,13)
   def arch(k,z):
    return (mid-.444*cos(k*pi),3.416+.42*sin(k*pi),s*z)
   n=4 if far else 8
   for l in range(n):
    a,b=arch(l/n,2.091),arch((l+1)/n,2.091)
    quad([a,b,(b[0],3.91,b[2]),(a[0],3.91,a[2])],slate,13)
    rod(a,b,.051,honey,13,4)
   if not far:
    for k in [-2,-1,0,1,2]:
     z=mid+.135*k
     rod((z,2.595,2.024*s),(z,3.378,2.024*s),.021,brass,2,4)
    for dz in (-1,1):
     rod((mid-.27,2.84+.25*dz,2.034*s),(mid+.27,2.84-.25*dz,2.034*s),.024,lightglass,13,4)
  # Uppermost deck and carved gold-red balustrade.
  for y,c in ((4.204,ink),(4.637,gilt)):
   rod((-16.69,y,s*2.165),(-12.5,y,s*2.165),.073,c,13)
  for j in range(11):
   x=-16.57+j*.396
   rod((x,4.16,s*2.158),(x,4.643,s*2.158),.047 if j%2 else .079,honey,13,5)
   if j%2==0 and not far:rod((x,4.42,2.159*s),(x,4.42,2.25*s),.161,wine,13,7,cap=True)
  rod((-16.62,4.161,s*1.89),(-16.62,4.674,s*1.89),.083,burnt,0,6)
  for y in [4.55,4.84]:rod((-16.62,y,s*1.89),(-16.62,y+.048,s*1.89),.16,gilt,13,6,cap=True)
  rod((-16.62,4.596,s*1.89),(-16.62,4.84,s*1.89),.131,lining,13,7)
  box((-14.56,4.174,1.524*s),(4.04,.054,.84),wood,1)
 for end in [-1,1]:
  x=-16.72 if end<0 else -12.481
  box((x,3.18,0),(.087,1.407,4.232),ink,13)
  for s in [-1,1]:
   for i in range(3):
    z=s*(.29+i*.61)
    box((x+.052*end,3.261,z),(.046,.82,.494),darkglass,13)
    if not far:
     for dx in (0,.391,-.391):box((x+.103*end,3.26+dx,z),(.037,.04,.53),honey,13)
     for offset in (-.242,.242,0):box((x+.103*end,3.26,z+offset),(.037,.824,.035),honey,13)
   rod((x,4.16,s*2.17),(x,4.59,s*2.17),.087,brass,2,6)
   if end<0:
    for z0,z1 in ((0,.47),(1.21,2.17)):
     rod((x,4.59,s*z0),(x,4.59,s*z1),.056,gilt,13,5)
    rod((x,4.252,s*.47),(x,4.252,s*1.21),.044,wine,13,5)
   else:rod((x,4.59,0),(x,4.59,s*2.17),.056,gilt,13,5)
   for z in ([.465,1.217,1.698] if end<0 else [.4,.87,1.29,1.74]):rod((x,4.167,z*s),(x,4.59,z*s),.041,wine,13,4)
 if not far:
  # Lozenge panels below the transom and a prominent central boss.
  for s in (-1,1):
   for t in (2.643,3.846):
    rod((-16.85,t,0),(-16.85,t,2.067*s),.052,gilt,13,5)
  rod((-16.83,3.26,0),(-16.99,3.26,0),.40,honey,13,10,cap=True)
  rod((-16.99,3.26,0),(-17.01,3.26,0),.33,wine,13,10,cap=True)
  for rot in range(8):
   a=pi*rot/4
   rod((-17.02,3.26,0),(-17.02,3.26+.274*sin(a),.274*cos(a)),.051,lining,13,4,.012,cap=True)

def fittings():
 # Two adjoining continuous skin belts; the aft wrap fits behind the hinge shoes.
 def piece(origin,direction,L,R):
  n=(-direction[2],0,direction[0])
  a=origin;b=add(add(a,mul(direction,L)),(0,.106,0))
  for h in (-1,1):
   skid=add((a[0],4.292 if direction[0]<0 else 2.422,a[2]),mul(n,R*1.032*h))
   rod(skid,add(skid,mul(direction,L*.70)),.104,burnt,0,5)
   rod(add(skid,(0,.105,0)),add(add(skid,(0,.105,0)),mul(direction,L*.511)),.082,wine,13,5)
   rod(add(a,mul(direction,.303)),add(add(a,mul(direction,.303)),mul(n,R*h*1.44)),.074,gilt,2)
  gun34(a,b,R)
 start('Ports 0')
 for k in range(-2,3):
  angle=k*pi/5
  end=(14.15+3.78*cos(angle),2.733,2.75*sin(angle))
  direction=norm((3.78*cos(angle),0,2.75*sin(angle)))
  length=2.61 if k==0 else 1.79
  piece(sub(end,mul(direction,length*.706)),direction,length,.247 if k==0 else .189)
  # Recoil tackle led through a pair of deck eyes on each side.
  if not far:
   n=(-direction[2],0,direction[0])
   for hand in [-1,1]:
    point=add(add(end,mul(direction,-length*.579)),mul(n,.238*hand))
    eye=add(add(end,mul(direction,-length*.853)),mul(n,.303*hand))
    eye=(eye[0],2.386,eye[2])
    rod(point,eye,.031,hemp,0,4)
    rod(eye,add(eye,(0,-.081,0)),.053,brass,2,6,cap=True)
 start('Ports 1')
 for h in (-1,1):piece((-15.41,4.554,h*.837),(-1,0,0),2.94,.151)
 start('Ports 2')
 rod((17.51,1.455,0),(20.83,2.36,0),.219,iron,2,7,.126)
 rod((20.74,2.348,0),(21.93,2.578,0),.146,brass,2,7,.026,cap=True)

def broadside():
 # A short light gun can recoil fully between the ribs even at the fine ends.
 global fixture
 pins=[]
 xyz=np.frombuffer(next(iter(parts.values())),dtype='6f4')[:,:3].astype(float)
 for bank,x in enumerate((12.775,-12.775)):
  start('Battery '+str(bank))
  y=1.19
  rib=slice_mesh(xyz,1.19)
  for u in (x-1.139,x,x+1.139):
   for s in (-1,1):
    pin=u,y,s*(float(np.interp(u,rib[:,0],rib[:,1]))+.236)
    idx=len(pins);pins.append(pin)
    def at(dy,dz,dx=0):return add(pin,(dx,dy,dz*s))
    fixture=idx,0
    box(pin,(.90,.942,.31),oak)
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
    rod(at(0,.061),at(0,.939),.203,gunmetal,2,8,.162,cap=True)
    rod(at(0,.875),at(0,.968),.173,brass,2,8,.176,cap=True)
    rod(at(0,.959),at(0,.981),.126,0x161719,2,8,cap=True)
    fixture=None
 if not far:
  with (root/'galleassPorts.inc').open('w')as out:
   print('constant float3 galleassMount[]={',file=out)
   for p in pins:print('float3(%.6f,%.6f,%.6f),'%p,file=out)
   print('};',file=out)
exec(compile((root/'galleass_rig.py').read_text(),str(root/'galleass_rig.py'),'exec'))
