"""30 Sekibune. Flat bottom board, stepped shell, upright shield wall.
The covers over the sculling line and the raised decks do not displace water.
The run of the bulwarks, bow, awning and weapon placements are artistic estimates.
"""
from loft import slice_mesh
import numpy as np
form=Form('seki')
side,depth=form.side,form.sheer
ink=0x23212a
lacquer=0x372b29
vermilion=0xba3724
redwood=0x722719
ivory=0xf3e4c7
hinoki=0xc39159
honey=0xdcb063
tile=0x303740
paper=0xe2c49c
def level(x):return 1.95 if abs(x)>=10.30 else 1.22
def line3(x,h,s,z):return (x,h+1.10+depth(x),s*z)
def shield(a,b,lo,hi,s,col,z=2.81,r=.074):
 # Boards are real double-sided panels. The holes between them remain open.
 p=lambda x,h,d:line3(x,h,s,z+d)
 for d in [-r,r]:quad([p(a,lo,d),p(b,lo,d),p(b,hi,d),p(a,hi,d)],col,13)
 for h in [lo,hi]:quad([p(a,h,-r),p(b,h,-r),p(b,h,r),p(a,h,r)],lacquer,13)
 if not far:
  for x in [a,b]:quad([p(x,lo,-r),p(x,lo,r),p(x,hi,r),p(x,hi,-r)],lacquer,13)
def shields():
 start('02 • Tate-ita and eight open sculling gates')
 for s in [-1,1]:
  for j in range(8):
   x=(j-3.5)*2.40
   a,b=x-1.2,x+1.2
   if j==0:a=-10.30
   if j==7:b=10.30
   # A clear rectangle of width 1.35, height 1.52 under each lintel.
   for left,right in [(a,x-.675),(x+.675,b)]:
    shade=tint(0x634432,.93+.04*(j%2))
    shield(left,right,.04,2.56,s,shade)
    if not far:shield(left,left+.048,.04,2.56,s,ink,2.81,.086)
   shield(x-.675,x+.675,.04,.807,s,ink)
   shield(x-.675,x+.675,2.375,2.56,s,ink)
   for dx in (-.728,.728):
    shield(x+dx-.05,x+dx+.05,.735,2.466,s,redwood,2.81,.094)
   # Pale shoulder boards with black lapped feet, tied in vermilion.
   shield(a,b,.03,.420,s,ink,2.81,.095)
   shield(a,b,2.48,2.61,s,ink,2.81,.095)
   shield(a,b,.370,.436,s,honey,2.81,.097)
   if not far:
    for h in (.60,2.22):
     for d in (-.128,.128):
      if a+d-.064>=-10.30:shield(a+d-.036,a+d+.036,h-.143,h+.143,s,vermilion,2.81,.104)
    for dx in (-.25,.25):
     rod(line3(x+dx,.23,s,2.898),line3(x+dx,.23,s,2.922),.048,brass,2,6,cap=True)
   # Cross beams project under the wall. Outermost surfaces are inboard
   # of the tholes; no face ever spans a gate.
   box((x,1.011+depth(x),2.498*s),(.276,.176,.844),lacquer)
   if not far:
    rod((x,.818+depth(x),2.429*s),(x,1.031+depth(x),2.87*s),.077,redwood,0,4)
   quad([(xx,1.096+depth(xx),s*z) for xx,z in [(a,2.22),(b,2.22),(b,2.89),(a,2.89)]],hinoki,1)
  for x in [-10.24,-9.59,-7.2,-4.8,-2.4,0,2.4,4.8,7.2,9.59,10.24]:
   shield(x-.047,x+.047,.027,2.675,s,ink,2.812,.102)
   if not far:
    for h in (.60,2.22):shield(x-.176,x+.176,h-.041,h+.041,s,vermilion,2.81,.108)
def platform(end):
 # The forward wales rise into the projecting stem rather than a ram.
 n=10 if far else 20
 a=10.30;span=7.70 if end==1 else 6.70
 def edge(f,s):
  w=2.75-2.57*f**1.72 if end==1 else 2.76-.68*f
  return (end*(a+span*f),1.95,w*s)
 def cap(f,s):return add(edge(f,s),(0,.517+(.79*f**4 if end==1 else .051*f),0))
 for i in range(n):
  u,v=i/n,(i+1)/n
  for s in (-1,1):
   p,q=edge(u,s),edge(v,s)
   low=[side(end*(a+span*f),form.deck,s)for f in (u,v)]
   quad([*low[::-1],p,q],lacquer,13)
   quad([p,q,edge(v,0),edge(u,0)],tint(hinoki,1-.042*((i+int(s))%3)),1)
   rod(p,q,.082,ink,0,4)
   c,d=cap(u,s),cap(v,s)
   if abs(p[0])>13.54:
    quad([p,q,d,c],ivory if end==1 else redwood,13)
    rod(c,d,.068,ink,0,5)
    rod(add(c,(0,-.11,0)),add(d,(0,-.11,0)),.033,vermilion,0,4)
    if i%int(n/5)==0:rod(p,add(c,(0,.12,0)),.061,ink,0,5)
 for f in (0,1):
  x=end*(a+span*f)
  quad([side(x,1.10,-1),side(x,1.10,1),edge(f,1),edge(f,-1)],lacquer,13)
 for i in range(3):
  box(((9.42+i*.35)*end,1.26+i*.227,0),(.365,.227,1.06),cedar,1)
def yakata():
 start('04 • Low command shelter')
 for s in (-1,1):
  z=1.81*s
  box((-14.14,2.922,z),(3.08,1.958,.14),ink,13)
  box((-14.14,2.380,z+.078*s),(3.14,.742,.075),redwood,13)
  for x in (-15.64,-14.14,-12.64):
   box((x,3.028,z+.079*s),(.141,2.184,.146),lacquer,0)
  for x in (-14.89,-13.39):
   box((x,3.152,z+.083*s),(1.223,.820,.069),paper,13)
   for y in (2.696,3.607):box((x,y,z+.121*s),(1.38,.091,.088),honey,13)
   if not far:
    for dx in (-.397,-.168,.168,.397):box((x+dx,3.152,z+.139*s),(.044,.848,.043),ink,13)
    box((x,3.152,z+.14*s),(1.23,.042,.056),ink,13)
   for dx in (-.242,0,.242):
    box((x+dx,2.341,z+.132*s),(.114,.341,.048),honey,13)
  for x in [-15.67,-12.61]:
   box((x,2.945,s*1.166),(.145,2.018,1.25),lacquer)
   box((x+.085,3.09,s*1.175),(.035,1.204,1.006),ivory,13)
   for h in (2.34,3.85):box((x,h,s*1.18),(.242,.12,1.31),vermilion,0)
   tri([(x,3.88,0),(x,4.74,0),(x,3.88,z)],ink,13)
  # Timber gabled roof, rising to a narrow spine with capped end shoes.
  def roof(t,w):
   return (-14.14+1.94*t,4.80-1.146*w+.34*w*w+.086*t*t*w,w*s*(2.197+.091*t*t))
  N=4 if far else 8
  for k in range(N):
   a,b=-1+k*2/N,-1+(k+1)*2/N
   for j in range(4):
    l,r=j/4,(j+1)/4
    quad([roof(a,l),roof(a,r),roof(b,r),roof(b,l)],tint(tile,1-.061*(j%2)),13)
   rod(roof(a,1),roof(b,1),.09,ink,0,5)
   rod(add(roof(a,1),(0,-.102,0)),add(roof(b,1),(0,-.102,0)),.06,vermilion,0,5)
  for t in [-1,1]:
   path([roof(t,j/8) for j in range(9)],.08,honey,0,5)
  if not far:
   for j in range(1,16):path([roof(-1+j/8,v/4)for v in range(5)],.034,0x453d36,0,4)
  # Two short post lanterns on the aft shelter.
  rod((-15.71,2.04,z),(-15.74,3.93,z),.08,ink,0,6)
  rod((-15.74,3.57,z),(-15.74,3.90,z),.151,honey,13,8,.158,cap=True)
  for y in (3.56,3.92):rod((-15.74,y,z),(-15.74,y+.069,z),.19,ink,0,8,cap=True)
 box((-14.14,4.821,0),(4.17,.167,.235),ink)
 for x in [-16.18,-12.10]:box((x,4.828,0),(.122,.21,.277),honey,13)
def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  col=hinoki if part=='deck' else 0x452c23 if part=='sole' else tint(0x593e2a if h<0 else 0x95643d,[1,.96,1.07,.90][i%4])
  quad(q,col,1)
 form.shell(panel,far)
 start('01b • Broad bottom boards and black wales')
 for h,r,c in [(-.55,.062,lacquer),(.12,.059,ink),(.36,.072,ink),(.88,.061,honey),(1.1,.087,ink)]:
  rim(-17,18,h,r,c,13,.047)
 band(-17,18,.47,.84,ink,13,.032,ends=True)
 band(-17,18,.80,.865,vermilion,13,.047,ends=True)
 for s in (-1,1):
  path([side(x,-1.29,s,.013) for x in form.stations],.036,tar,0,4)
 path([(form.stem(y)+.01,y,0)for y in form.stem_heights()],.094,ink,0,6)
 start('02a • Boarded centre walk')
 box((0,1.147,0),(20.6,.138,1.13),lacquer)
 for j in range(5):box((0,1.202,(j-2)*.216),(20.57,.04,.208),hinoki,1)
 for s in (-1,1):box((0,1.229,.541*s),(20.60,.065,.058),ink)
 for x in (-2.575,7.725):
  box((x,1.23,0),(1.141,.023,.781),ink)
  for i in range(6 if far else 12):
   box((x-.497+i*.994/(5 if far else 11),1.25,0),(.042,.032,.778),cedar,1)
 shields()
 start('03 • Swept fore platform and open steering deck')
 platform(1);platform(-1)
 build_rudder(form,steer,far=far)
 # Keel-free upright apron and recurved cutwater.
 for s in (-1,1):
  a=[(17.72,1.12,.12*s),(18.83,2.54,.092*s),(19.53,3.997,.071*s),(17.87,3.10,.174*s)]
  quad(a,ink,13)
  rod(a[0],a[1],.126,lacquer,0,7)
  rod(a[1],a[2],.137,lacquer,0,7)
  rod(a[2],a[3],.081,honey,0,5)
  rod(a[3],(16.33,2.71,.871*s),.058,vermilion,0,4)
 for t in (.46,.56,.66):
  p=lerp(a[1],a[2],t)
  box((p[0],p[1],0),(.40,.055,.46),vermilion,13)
 start('05 • Two light bow pieces')
 # Standard two guns represented at the shoulders, with the heavier
 # optional chaser between them clear of the rising triangular nose.
 for s in [-1,1]:
  x,z=14.34,1.36*s
  for d in (-1,1):
   box((x,2.095,z+d*.184),(1.489,.29,.097),cedar)
   box((x,2.425,z+d*.165),(.762,.459,.092),redwood)
   rod((x,2.59,z+d*.121),(x,2.59,z+d*.243),.058,brass,2)
  a=(x-.54,2.571,z-s*.073)
  b=(x+1.488,2.901,z+s*.313)
  sekiEndGun(a,b,.173)
 # Shift the entire cabin as one unit. Leave both recoil trays and
 # the steering post clear, with the standard still over its roof.
 yakata()
 for j in range(0,len(buf),24):
  struct.pack_into('<f',buf,j,struct.unpack_from('<f',buf,j)[0]-1.145)


def fittings():
 # An elevated chase gun above the recurved stem and an aft piece offset
 # from the steering post. The fixed light guns share neither bay.
 for ix,s in enumerate((1,-1)):
  start('Ports '+str(ix))
  x=15.27 if s==1 else -16.47
  z=0. if s==1 else -.765
  lift=.408 if s==1 else 0.
  for d in (-1,1):
   box((x,2.098,z+d*.27),(2.48 if s==1 else 1.29,.298,.148),lacquer)
   box((x,2.423+lift/2,z+d*.226),(1.22,.54+lift,.107),oak)
   rod((x,2.614+lift,z+d*.139),(x,2.614+lift,z+d*.351),.101,brass,2)
  a=(x-.671*s,2.514+lift,z)
  b=(x+(2.96 if s==1 else 2.525)*s,3.534+lift if s==1 else 2.874,z)
  sekiEndGun(a,b,.242)
 start('Ports 2')
 rod((17.57,1.183,0),(19.23,1.55,0),.211,iron,2,7,.126)
 rod((19.11,1.535,0),(19.97,1.64,0),.16,brass,2,7,.012,cap=True)

exec(compile((root/'seki_rig.py').read_text(),str(root/'seki_rig.py'),'exec'))
