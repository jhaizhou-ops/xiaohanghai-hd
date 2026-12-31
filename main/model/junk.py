"""28 · Two-masted Fujian trading vessel, on the common 35-station loft.
The waterline, timber framing and colours are a design reconstruction.
A transverse seam and a pair of exposed frame heads mark each bulkhead.
"""
form=Form('junk')
side,depth=form.side,form.sheer
breakX,poop=-8.8,5.74
coalwood=0x362322
laquer=0x8d2e20
cinnabar=0xc04929
jade=0x174947
roof=0x254747
ochre=0xcd9045
pale=0xf9e3ad
def level(x):return depth(x)+(poop if x<breakX else form.deck)

def hinge():
 # The stock slides vertically on the transom, with the rudder blade
 # extending below the keel in offshore use. Two rectangular apertures.
 x=-17.96
 top=level(-17)+.61
 rod((x,-3.66,0),(x,top,0),.20,oak,0,9,.174,j=7,cap=True)
 def leaf(u,v,l,h):
  box((x-(u+v)*.5,(l+h)*.5,0),(v-u,h-l,.232),0x66412b,1,j=7)
 leaf(.1,.56,-4.21,1.30)
 leaf(.56,2.47,-4.21,-3.12)
 leaf(.56,2.47,-2.31,-1.94)
 leaf(.56,2.47,-1.13,-.47)
 for a,b in [(-3.12,-2.31),(-1.94,-1.13)]:
  leaf(.56,.99,a,b)
  leaf(1.88,2.47,a,b)
 for s in [-1,1]:
  def p(dx,y,z=.115):return(x-dx,y,z*s)
  a=[p(.10,-.47),p(2.47,-.47),p(2.12,.68),p(.10,1.3)]
  quad(a,oak,1,7)
  for h in [-3.81,-2.12,-.68]:
   box(p(1.29,h,.139),(2.50,.102,.06),iron,2,j=7)
  rod(p(.26,-4.24,.15),p(.26,1.24,.15),.069,iron,2,5,j=7)
 for a,b,c in [(-4.21,-4.33,iron),(1.14,1.30,oak)]:
  box((x-1.27,.5*(a+b),0),(2.35,abs(b-a),.27),c,2 if c==iron else 0,j=7)
 for s in [-1,1]:
  rod((x-.1,1.19,s*.16),(x-1.54,.83,s*.16),.061,brass,2,5,j=7)
 # The guide and the windlass remain fixed. The bore radius clears
 # the stock at every helm angle, including the raised position.
 for y in (3.74,level(-17)-.28):
  for s in (-1,1):rod((x,y,.38*s),(-16.31,y,1.31*s),.118,coalwood,0,6)
  path([(x+.337*cos(2*pi*k/12),y,.337*sin(2*pi*k/12))for k in range(13)],.083,iron,2,5)
 for dy in (0,.57):rod((x,top-.13+dy,0),(x,top+.006+dy,0),.216,brass,13,7,j=7,cap=True)
 rod((x,top,0),(x,top+.57,0),.16,oak,0,7,j=7)
 for s in [-1,1]:
  rod((-17.02,level(-17)-.19,.8*s),(-17.32,top+.67,.8*s),.126,oak)
 rod((-17.32,top+.41,-1.13),(-17.32,top+.41,1.13),.17,wood,0,9,cap=True)
 for s in (-1,1):
  rod((-17.32,top+.41,s*.37),(-17.32,top+.41,s*.61),.201,hemp,0,9,cap=True)

exec(compile((root/'fuchuan.py').read_text(),'fuchuan.py','exec'))
def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  quad(q,wood if part=='deck' else tint(0x623b29 if h<0 else 0x805033,[.91,1.04,.94,1.01,.86][i%5]),1)
 form.shell(panel,far)
 start('01b • Upper works')
 band(-17,breakX,form.deck,poop,0x58321f,1,ends=True)
 plank(-17,breakX,poop)
 start('02 • raised bulwarks and painted wales')
 for h,r,c in [(.08,.12,coalwood),(.32,.072,ochre),(1.44,.145,coalwood),(1.77,.076,cinnabar),(1.94,.04,ochre)]:
  if h<1.:rim(-17,18,h,r,c,13 if c in (ochre,cinnabar) else 0)
  else:
   # Carry the top of the painted wale just under the sill. A local
   # flattening keeps the forward sweep clear of all three leaves.
   for s in (-1,1):
    def wale(x):
     ease=max(0,min(1,(12.-x)/3.))
     return side(x,h-max(0.,depth(x)-.036)*ease if x>0 else h,s,.063)
    path([wale(-17+i*.5) for i in range(71)],r,c,13 if c in (ochre,cinnabar) else 0)
 for a,b,h in [(-17,breakX,poop),(breakX,18.,form.deck)]:
  band(a,b,h-.61,h-.07,jade,13,.07)
  for s in (-1,1):
   def at(x,t,d=.086):return add(side(x,h,s,d),(0,t,0))
   for y0,r,c in [(-.59,.057,ochre),(-.063,.108,laquer),(.465,.045,coalwood),(.89,.083,laquer),(.93,.045,ochre)]:
    if far and y0 in (-.063,.465):continue
    path([at(x,y0)for x in xs(a,b)],r,c,13,5)
   n=int((b-a)/1.15)
   for i in range(n+1):
    x=a+(b-a)*i/n
    if not far or not i%2 or i==n:rod(at(x,0),at(x,.94),.065,railwood,0,4)
    if i==n or (far and i%2):continue
    x+=(b-a)/n*.5
    quad([at(x+u,y,.136)for u,y in [(-.33,-.30),(0,-.46),(.33,-.30),(0,-.14)]],ochre,13)
    if not far:quad([at(x+u,y,.15)for u,y in [(-.19,-.30),(0,-.393),(.19,-.30),(0,-.207)]],laquer,13)
 for s in (-1,1):
  for x in (-16.32,-14.9,-13.05,-11.28,-9.47,-7.45,-5.98,-1.86,1.86,5.56,9.62,11.15,13.01,14.46):
   path([side(x,h,s,.072)for h in (.15,.94,1.58,2.34,2.96)],.052,0x503120,0,4)
 start('03 • elevated stern and sliding rudder')
 hinge()
 stern28()
 start('04 • deckhouse and seagoing eyes')
 start("Fuchuan canopy")
 house28()
 start("Stem and working gear")
 eye28()
 works28()
railwood=0x5e3022
def fittings():
 start('07 • transverse bulkheads, lashing points and cargo gear')
 for x in (-8.49,-3.72,0,3.72,7.44,11.15):
  half=side(x,form.deck,1)[2]
  rod((x,level(x)+.018,-half),(x,level(x)+.018,half),.058,coalwood,0,5)
  for s in (-1,1):
   p=side(x,form.deck,s)
   rod(add(p,(0,-.19,0)),add(p,(0,.46,0)),.131,railwood,0,5)
 for x in (-5.30,1.10,6.43):
  y=level(x)
  box((x,y+.13,0),(2.17,.26,1.87),coalwood,1)
  for i in range(6 if far else 10):
   u=i/(5 if far else 9)
   box((x-.931+1.862*u,y+.265,0),(.086,.056,1.73),wood)
  for s in [-1,1]:box((x,y+.264,s*.914),(2.20,.117,.118),ochre,13)
 for x,z in [(-7.39,3.44),(-6.77,-3.28),(2.42,3.94),(.27,4.02),(.94,-3.67),(7.38,2.77)]:
  y=level(x)
  for u,v,r,q in [(0,.40,.307,.385),(.40,.84,.385,.317)]:
   rod((x,y+u,z),(x,y+v,z),r,cedar,1,8,q,cap=True)
  if not far:
   for ht in [.14,.69]:rod((x,y+ht,z),(x,y+ht+.044,z),.373,iron,2,7)
 # Two boarding ladders frame the companionway to the quarterdeck.
 for s in [-1,1]:
  for i in range(7):
   x=breakX+.16+.354*i
   box((x,depth(x)+poop-.15-.31*i,2.05*s),(.39,.121,1.08),wood)
  for z in [1.51*s,2.59*s]:
   a=(breakX,depth(breakX)+poop+.73,z)
   b=(breakX+2.38,level(breakX+2.38)+.73,z)
   rod(a,b,.061,railwood)
   rod(a,add(a,(0,-.83,0)),.059,railwood)
   rod(b,add(b,(0,-.83,0)),.059,railwood)
  # Bow anchors hung outside the crew path.
  p=side(12.78,form.deck,s,.64)
  rod(add(p,(0,.37,-s*.88)),add(p,(0,.37,s*.22)),.141,oak,0,5)
  rod(add(p,(0,.38,0)),add(p,(-.53,-1.75,0)),.109,iron,2,5)
  rod(add(p,(-.89,-.41,0)),add(p,(.44,-.51,0)),.133,coalwood,0,5)
  path([add(p,u)for u in [(-1.40,-1.19,0),(-1.10,-1.47,0),(-.53,-1.75,0),(.275,-1.5,0),(.51,-1.19,0)]],.105,iron,2,5)
 box((-14.26,level(-14.26)+.06,0),(.37,.13,.39),oak)
 for x in (11.15,14.62):rod((x,level(x),-1.59),(x,level(x)+1.13,-1.59),.073,coalwood,0,6)
 path([(x,level(x)+1.075,-1.59)for x in [11.15+.43375*i for i in range(9)]],.044,hemp,0,5)
 shellArmor()
 start('Ports 2')
 tip=side(18,.5,1)
 rod((tip[0]-.4,tip[1],0),(19.28,tip[1]+.17,0),.331,oak,0,8,.16)
 rod((18.96,tip[1]+.146,0),(20.32,tip[1]+.228,0),.239,iron,2,8,.016,cap=True)
