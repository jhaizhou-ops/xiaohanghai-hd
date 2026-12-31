"""02 and 03, built in caravel.py's primitive library. The loft carries
both load-bearing timber and the two continuous optional plating rings."""
form=Form(variant)
side,depth=form.side,form.sheer
nao=variant=='nao'
breakX,poop=(-8.4,6.35) if nao else (-9.,4.66)
foreX,foreDeck=(12.85,5.15) if nao else (18.,form.deck)
frieze=0x873827 if nao else 0x1E5256
gilt=0xd6a14d if nao else 0xDFB575
rail=0x41291f
def level(x):
 return depth(x)+(poop if x<breakX else foreDeck if x>foreX else form.deck)

def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  plankTint=(0x84512F if nao else 0x9B603A) if h>=0 else cedar
  quad(q,wood if part=='deck' else tint(plankTint,[1,.937,1.035,.921,.88][i%5]),1)
 form.shell(panel,far)
 start('01b • Upper works')
 band(-17,breakX,form.deck,poop,oak,ends=True);plank(-17,breakX,poop)
 if nao:
  band(foreX,18,form.deck,foreDeck,oak,ends=True);plank(foreX,18,foreDeck)
 start('02 • quarter lights and wales')
 for h,r,col in [(.17,.102,tar),(1.26,.112,rail),(1.47,.052,gilt),(form.deck-.71,.102,umber)]:
  rim(-17,18,h,r,col,13 if col==gilt else 0)
 if nao:
  band(-17,18,2.13,2.42,frieze,13,.043)
  rim(-17,18,2.394,.044,gilt,13,.071)
  rim(-17,18,2.14,.077,rail)
 # A continuous cap rail and a thinner golden inlay, with vertical
 # frames on the cargo hull and alternating lozenges on the caravel.
 spans=[(-17.,breakX,poop),(breakX,foreX,form.deck)]
 if nao:spans.append((foreX,18.,foreDeck))
 for a,b,h in spans:
  band(a,b,h-.53,h-.063,frieze,13,.064)
  rim(a,b,h-.546,.049,gilt,13,.093)
  rim(a,b,h-.043,.111,rail)
  for s in (-1,1):
   def at(x,y,d=0):return add(side(x,h,s,d),(0,y,0))
   n=max(2,int((b-a)/(1.71 if far else .92)))
   for i in range(n+1):
    x=a+(b-a)*i/n
    rod(at(x,0),at(x,.86),.07,oak,0,4)
   for y,r,col in [(.405,.041,oak),(.85,.086,rail),(.921,.037,gilt)]:
    if far and y!=.85:continue
    path([at(x,y) for x in xs(a,b)],r,col,13 if col==gilt else 0,4)
   for j in range(int(b-a)):
    x=a+j+.48
    if nao:
     if breakX<x<foreX: continue
     tri([at(x-.395,-.117,.125),at(x+.395,-.117,.125),at(x,-.449,.125)],gilt,13)
    elif j%2==0 or x<breakX:
     quad([at(x-.338,-.294,.12),at(x,-.465,.12),at(x+.338,-.294,.12),at(x,-.126,.12)],cream,13)
 for s in (-1,1):
  for x in [-15.81,-13.2,-10.3,-7.43,-4.28,-1.76,2.86,6.24,9.31,12.6,15.15]:
   path([side(x,h,s,.049)for h in [.16,.81,1.44,2.03,form.deck-.62]],.074,oak,0,4)
  path([side(breakX+u,form.deck+t*(poop-form.deck),s,.09)for u,t in [(0,1),(.15,.56),(.75,.19),(1.63,0)]],.124,rail)
  if nao:
   for x in (-15.42,-13.94,-12.46,-10.98,-9.50):
    path([side(x,h,s,.097) for h in (.15,1.3,2.4,3.85,poop-.59)],.09,rail,0,4)
   for x in (13.1,14.35,15.6,16.85):
    path([side(x,h,s,.08) for h in (2.4,3.85,foreDeck-.48)],.075,wood,0,4)
  height=form.deck+(.91 if nao else .574)
  for x in ([-14.68,-13.2,-11.72,-10.24] if nao else [-15.46,-12.54,-10.46]):
   for w,h,col,d in [(.574,.425,rail,.083),(.494,.371,gilt,.132),(.434,.307,0x193239,.17)]:
    quad([side(x+u,height+v,s,d)for u,v in [(-w,-h),(-w,h),(w,h),(w,-h)]],col,13)
   if not far:
    for u in [-.147,.147]:rod(side(x+u,height-.315,s,.186),side(x+u,height+.315,s,.186),.032,gilt,13,4)
 deck=level(-17)
 radius=side(-17,poop,1)[2]
 bays=5 if nao else 3
 for i in range(bays):
  z=(i-(bays-1)/2)*.892
  box((-17.069,deck-.971,z),(.118,.68,.787),rail)
  box((-17.14,deck-.971,z),(.052,.543,.653),gilt,13)
  box((-17.19,deck-.971,z),(.051,.471,.557),0x263236,13)
  if not far:box((-17.228,deck-.971,z),(.027,.488,.046),oak)
 for y,col in [(-1.395,rail),(-.3,frieze),(-.16,gilt),(.85,rail)]:
  box((-17.071,deck+y,0),(.178,.149,2*radius),col,13 if col!=rail else 0)
 for j in range(bays+2):
  z=radius*(2*j/(bays+1)-1)
  rod((-17,deck,z),(-17,deck+.85,z),.066,oak,0,5)
 for z in ((-1.93,1.93) if nao else (0.,)):
  rod((-17,deck, z),(-17,deck+1.31,z),.078,rail)
  rod((-17,deck+1.18,z),(-17,deck+1.61,z),.169,0xe2ad5d,13,6,.223)
  rod((-17,deck+1.59,z),(-17,deck+1.867,z),.274,brass,13,6,.046,cap=True)
 build_rudder(form,steer,far=far)
 stem=[(form.stem(y),y,0)for y in form.stem_heights()]
 path(stem,.16,oak,0,8)
 rod((form.stern(form.heel_y),form.heel_y,0),stem[0],.134,oak,0,6)
 tip=(22.54,8.33,0) if nao else (21.41,5.73,0)
 rod(stem[-1],(18.63,level(18)+.83,0),.17,oak)
 rod((14.83,level(14.83)+.12,0),tip,.208,wood,0,8,.117,cap=True)
 for s in (-1,1):
  line((form.stem(1.06),1.06,.098*s),tip,.044,hemp)
  p=side(13.71,foreDeck,s,.54)
  rod(add(p,(0,.405,-s*1.48)),add(p,(0,.405,s*.15)),.147,rail,0,6,cap=True)
  rod(add(p,(0,.405,0)),add(p,(-.51,-1.94,0)),.091,iron,2,6)
  rod(add(p,(-.8,-.41,0)),add(p,(.62,-.57,0)),.114,oak,0,5)
  path([add(p,q)for q in [(-1.23,-1.39,0),(-.96,-1.74,0),(-.51,-1.94,0),(-.08,-1.72,0),(.21,-1.4,0)]],.091,iron,2)

def fittings():
 start('07 • cargo and deck gear')
 # Both stairway runs avoid the haulers and the foredeck grab line.
 def steps(x0,x1,z,h,n):
  for i in range(n):
   x=x0+(x1-x0)*(i+.5)/n
   y=depth(x)+h+(form.deck-h)*(i+.5)/n
   box((x,y,z),(abs(x1-x0)/n+.049,.163,1.23),wood,1)
  for s in (-1,1):
   a=(x0,h+depth(x0),z+s*.611);b=(x1,form.deck+depth(x1),z+s*.611)
   for p in (a,b):rod(p,add(p,(0,.79,0)),.057,oak)
   rod(add(a,(0,.79,0)),add(b,(0,.79,0)),.061,oak)
 steps(breakX,breakX+(2.78 if nao else 2.31),0.,poop,8 if nao else 6)
 if nao:steps(foreX,11.23,1.712,foreDeck,5)
 for x,l,w in ([(6.67,2.67,2.35),(-3.41,3.02,2.65),(.61,2.04,2.18)] if nao else [(7.19,2.15,1.86),(-4.46,2.18,1.86)]):
  y=level(x)
  box((x,y+.116,0),(l,.232,w),umber,1)
  count=5 if far else 11
  for j in range(count):
   box((x+l*((j+.5)/count-.5),y+.247,0),(.09,.064,w-.15),wood)
  for s in (-1,1):box((x,y+.25,s*(w-.093)/2),(l,.121,.118),oak)
 for x,z in ([(-14,1.77),(-6.86,2.86),(-5.91,2.74),(-6.24,-2.71),(6.89,-2.91),(6.82,2.93),(7.96,2.9)] if nao else [(-13.44,1.22),(-6.14,-2.08),(-5.9,2.04),(6.95,2.29),(6.7,-2.31)]):
  p=(x,level(x)-.03,z)
  for y,r,R in [(0,.38,.45),(.56,.45,.38)]:rod(add(p,(0,y,0)),add(p,(0,y+.56,0)),r,chestnut,1,8,R,cap=True)
  for h,r in [(.147,.418),(.582,.477),(.969,.427)]:rod(add(p,(0,h,0)),add(p,(0,h+.06,0)),r,iron,2,8)
 if not nao:
  p=(.68,level(.68),0)
  for y,r,h,col in [(0,.512,.208,umber),(.21,.35,.68,wood),(.89,.48,.19,oak),(1.08,.43,.09,brass)]:
   rod(add(p,(0,y,0)),add(p,(0,y+h,0)),r,col,0,9,cap=True)
  for a in [0,pi/3,2*pi/3]:
   q=(cos(a)*1.14,0,sin(a)*1.14)
   rod(add(p,sub((0,.82,0),q)),add(p,add((0,.82,0),q)),.054,wood,0,5)
 # Windlass. The optional bow chase gun sits clear of the spindle.
 for s in (-1,1):
  box((14.11,level(14.11)+.36,s*.83),(.27,.72,.225),umber)
 rod((14.11,level(14.11)+.583,-1.17),(14.11,level(14.11)+.583,1.17),.194,wood,0,8,cap=True)
 box((-14.26,level(-14.26)+.07,0),(.31,.15,.38),oak)
 for idx,dx in enumerate([1,-1]):
  start('Ports '+str(idx))
  x=15.05 if dx==1 else -15.85
  z=.88 if dx==1 else -.76
  y=level(x)
  a=(x-.58*dx,y+1.23,z)
  b=(x+dx*(3.21 if dx==1 else 2.05),y+1.672,z)
  gun34(a,b,.197,(x,y,z))
 start('Ports 2')
 tip=side(18,.5,1)
 rod((tip[0]-.38,tip[1],0),(19.55,tip[1]+.22,0),.325,oak,0,8,.165)
 rod((18.68,tip[1]+.175,0),(20.08,tip[1]+.24,0),.25,iron,2,8,.012,cap=True)
