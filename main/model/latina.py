"""Catalogue 01. Build in caravel.py's primitive library. Units on the
shared 35 station baseline. Positive X points to the bow."""
form=Form('latina')
side=form.side
depth=form.sheer
breakX=-9.
poop=4.66
wine=0x823627
honey=0xd59a49
ivory=0xf2dfb4
def level(x):return depth(x)+(poop if x<breakX else form.deck)
def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  quad(q,wood if part=='deck' else tint(cedar if h<0 else 0x945431,[1,.92,1.03,.87][i%4]),1)
 form.shell(panel,far)
 start('01b • Upper works')
 band(-17,breakX,form.deck,poop,oak,ends=True)
 plank(-17,breakX,poop)
 start('02 • sheer and quarter rails')
 for h,r,col in [(.12,.088,tar),(1.47,.123,umber),(1.73,.048,honey)]:
  rim(-17,18,h,r,col,13 if col==honey else 0)
 for a,b,h in [(-17,breakX,poop),(breakX,18,form.deck)]:
  band(a,b,h-.52,h-.055,wine,13,.053)
  rim(a,b,h-.525,.055,ivory,13,.087)
  rim(a,b,h-.064,.105,umber)
  for s in (-1,1):
   def at(x,y,d=0):return add(side(x,h,s,d),(0,y,0))
   n=int((b-a)/(1.82 if far else .96))
   for j in range(n+1):
    x=a+j*(b-a)/n
    rod(at(x,0),at(x,.83),.068,oak,0,4)
    if not far:rod(at(x,.74),at(x,.83),.085,honey,13,5)
   for y,r,col in [(.39,.038,oak),(.832,.084,umber),(.88,.036,honey)]:
    if far and y!=.832:continue
    path([at(x,y) for x in xs(a,b)],r,col,0,5)
   # A rhythm of cream lozenges at the quarters, clear amidships.
   for j in range(int(b-a)):
    x=a+j+.5
    if -7<x<12:continue
    quad([at(x-.32,-.295,.107),at(x,-.453,.107),at(x+.32,-.295,.107),at(x,-.129,.107)],ivory,13)
 for s in (-1,1):
  for x in [-15.5,-12.43,-9.64,-5.85,-1.7,2.44,6.3,9.92,13.18,15.12]:
   path([side(x,h,s,.049)for h in [.18,.7,1.23,1.82,2.35]],.067,oak,0,4)
  path([side(x,y,s,.07) for x,y in [(-9.,4.64),(-8.78,3.88),(-8.28,3.22),(-7.25,2.85)]],.121,umber)
  for x in [-15.46,-12.54,-10.46]:
   for w,h,col,d in [(.518,.365,umber,.083),(.461,.311,honey,.129),(.393,.257,0x193239,.17)]:
    quad([side(x+u,3.54+v,s,d)for u,v in [(-w,-h),(-w,h),(w,h),(w,-h)]],col,13)
   if not far:
    for u in [-.126,.126]:rod(side(x+u,3.29,s,.186),side(x+u,3.79,s,.186),.034,oak,0,4)
 deck=level(-17)
 for s in [-1,1]:
  box((-17.07,deck-.89,s*.78),(.139,.552,.953),umber)
  box((-17.153,deck-.89,s*.78),(.054,.37,.766),0x263236,13)
  for z in [.62,.94]:rod((-17.20,deck-1.1,s*z),(-17.20,deck-.66,s*z),.034,honey,0,4)
 for y,col in [(-1.4,umber),(-.26,wine),(-.11,honey),(.825,umber)]:
  box((-17.08,deck+y,0),(.184,.143,3.405),col,13 if col!=umber else 0)
 for z in [-1.61,-.83,0,.83,1.61]:rod((-17,deck,z),(-17,deck+.83,z),.065,oak,0,5)
 # Stern lantern and crossing rails
 rod((-17,deck,0),(-17,deck+1.31,0),.074,umber)
 rod((-17,deck+1.18,0),(-17,deck+1.61,0),.156,0xe2ad5d,13,6,.212)
 rod((-17,deck+1.59,0),(-17,deck+1.87,0),.264,brass,13,6,.043,cap=True)
 build_rudder(form,steer,far=far)
 stem=[(form.stem(y),y,0) for y in form.stem_heights()]
 path(stem,.16,oak,0,8)
 rod((form.stern(form.heel_y),form.heel_y,0),stem[0],.134,oak,0,6)
 rod(stem[-1],(18.52,4.21,0),.168,oak)
 rod((14.61,3.48,0),(20.55,5.4,0),.174,wood,0,9,.104,cap=True)
 for s in [-1,1]:
  line((form.stem(.97),.97,.098*s),(20.42,5.35,0),.038,hemp)
  p=side(13.21,form.deck,s,.43)
  rod(add(p,(0,.36,-s*1.29)),add(p,(0,.36,s*.12)),.146,umber,0,5,cap=True)
  rod(add(p,(0,.36,0)),add(p,(-.51,-1.94,0)),.084,iron,2,6)
  rod(add(p,(-.8,-.41,0)),add(p,(.62,-.57,0)),.107,oak,0,5)
  path([add(p,q) for q in [(-1.23,-1.39,0),(-.96,-1.74,0),(-.51,-1.94,0),(-.08,-1.72,0),(.21,-1.4,0)]],.087,iron,2)
# First, larger sail forward of centre. The smaller after sail has its
# own swept envelope and clears the stern lantern and quarterdeck.
rigs=[(4.42,25.20,(16.52,5.48,.74),(-5.12,30.93,.74),(-6.48,7.02,.74)),
      (-11.42,17.65,(-7.89,7.8,.65),(-17.54,22.61,.65),(-19.83,8.94,.65))]
def fittings():
 start('07 • coamings and deck gear')
 for i in range(6):
  x=breakX+.12+.387*i
  box((x,level(breakX-.01)-.09-i*.31,0),(.438,.174,1.36),wood,1)
 for s in [-1,1]:
  a=(breakX,level(breakX-.01),.68*s);b=(-6.62,level(-6.62),.68*s)
  for p in [a,b]:rod(p,add(p,(0,.76,0)),.06,oak)
  rod(add(a,(0,.76,0)),add(b,(0,.76,0)),.061,oak)
 for x in [7.19,-4.46]:
  box((x,level(x)+.116,0),(2.18,.232,1.86),umber,1)
  for j in range(9 if not far else 5):
   box((x-.92+(j*.23 if not far else j*.46),level(x)+.243,0),(.083,.057,1.69),wood)
  for z in [-.88,.88]:box((x,level(x)+.25,z),(2.2,.095,.113),oak)
 for x,z in [(-14,1.28),(-6.14,-2.08),(-5.9,2.04),(6.95,2.29),(6.7,-2.31),(1.3,2.71)]:
  p=(x,level(x),z)
  for y,r,R in [(0,.38,.45),(.56,.45,.38)]:rod(add(p,(0,y,0)),add(p,(0,y+.56,0)),r,chestnut,1,9,R,cap=True)
  for h,r in [(.147,.418),(.582,.477),(.969,.427)]:rod(add(p,(0,h,0)),add(p,(0,h+.06,0)),r,iron,2,9)
 p=(.68,level(.68),0)
 for y,r,h,col in [(0,.512,.208,umber),(.21,.35,.68,wood),(.89,.48,.19,oak),(1.08,.43,.09,brass)]:
  rod(add(p,(0,y,0)),add(p,(0,y+h,0)),r,col,0,9,cap=True)
 for a in [0,pi/3,2*pi/3]:
  q=(cos(a)*1.14,0,sin(a)*1.14)
  rod(add(p,sub((0,.82,0),q)),add(p,add((0,.82,0),q)),.054,wood,0,5)
 for s in [-1,1]:
  for x,z in [(-3.84,2.42),(5.82,1.84)]:
   if not far:
    for i in range(4):
     r=.159+.06*i
     path([(x+r*cos(j*pi/7),level(x)+.046,z*s+r*sin(j*pi/7))for j in range(15)],.029,0xc99864,0,4)
  box((14.25,level(14.25)+.51,s*.82),(.27,1.02,.226),umber)
  # Two small rail guns, no battery deck.
  p=side(10.72,form.deck,s,-.21)
  rod(p,add(p,(0,1.16,0)),.102,oak,0,6)
  for startZ,endZ,r in [(-.46,.6,.109),(.58,.697,.122),(-.52,-.31,.127)]:
   rod(add(p,(0,1.18,s*startZ)),add(p,(0,1.23,s*endZ)),r,iron,2,8,cap=True)
 rod((14.25,level(14.25)+.91,-1.17),(14.25,level(14.25)+.91,1.17),.245,wood,0,8,cap=True)
 box((-14.26,level(-14.26)+.07,0),(.31,.15,.38),oak)
 # Optional fittings follow the same surface as the wooden hull. Each belt
 # is a closed ring, including the transom and the stem. Model co-ordinates
 # are kept separate from the galleon's gun ports and battery masks.
 for idx,dx in enumerate([1,-1]):
  start('Ports '+str(idx))
  x=15.02 if dx==1 else -15.71
  z=.84 if dx==1 else 1.14
  y=level(x)
  a=(x-.58*dx,y+1.13,z)
  b=(x+dx*(3.21 if dx==1 else 2.05),y+1.53,z)
  gun34(a,b,.197,(x,y,z))
 start('Ports 2')
 tip=side(18,.5,1)
 rod((tip[0]-.38,tip[1],0),(19.55,tip[1]+.22,0),.325,oak,0,8,.165)
 rod((18.68,tip[1]+.175,0),(20.08,tip[1]+.24,0),.25,iron,2,8,.012,cap=True)
