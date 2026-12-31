"""27: one-mast inshore carrier. The shallow floor, hard turn at the bilge,
wide transom, raked cheeks and woven awning are artist's reconstructions.
The rudder stock, independent of the sloping transom, is joint 7.
"""
form=Form('coaster')
side,depth=form.side,form.sheer
def level(x):return form.deck+depth(x)
pine=0x835332
lacquer=0x902d21
jade=0x135151
olive=0x456350
rice=0xf2d295
bamboo=0xd69b53
char=0x3b241c

def coaster_rudder():
 start('03 • sliding stock and broad blade')
 x=-17.90
 # Three fixed shores support each of the two bands framing the stock.
 # The blade clears the lower guide even when raised by 1.1 units.
 for y in (2.71,4.08):
  for s in (-1,1):
   rod((form.stern(y)+.035,y,s*.56),(x-.27,y,s*.32),.096,char,0,6)
  for dx in (-.31,.31):
   rod((x+dx,y,-.32),(x+dx,y,.32),.087,brass,2,7)
 rod((x,-2.82,0),(x,6.09,0),.171,oak,0,9,.152,j=7,cap=True)
 for y in (1.12,4.68,5.54,6.01):
  rod((x,y-.066,0),(x,y+.066,0),.206,brass if y>2 else iron,2,8,j=7,cap=True)
 # The kicked-up shoulder of the blade leaves the head clear at full lift.
 rings=[]
 for y,a,b in [(-2.87,.09,1.55),(-2.52,-.084,1.97),(-.32,-.096,1.76),(.69,-.08,1.21),(1.31,-.065,.27)]:
  ring=[(x-u,y,v) for u,v in [(a,-.132),(a,.132),(b,.132),(b,-.132)]]
  if rings:
   last=rings[-1]
   for i in range(4):
    quad([last[i-1],last[i],ring[i],ring[i-1]],0x774322,1,7)
  rings.append(ring)
 for arr in (rings[0][::-1],rings[-1]):quad(arr,oak,1,7)
 for s in (-1,1):
  for y,l in [(-2.47,1.88),(-.55,1.69),(.38,1.25)]:
   box((x-.5*l,y,.144*s),(l,.109,.056),iron,2,7)
   if not far:
    for t in (.18,.85):rod((x-l*t,y,s*.16),(x-l*t,y,s*.197),.039,brass,2,5,j=7,cap=True)
 # Windlass behind the transom with paired lifting tackles.
 for s in (-1,1):
  box((-16.83,level(-16.83)+.48,.68*s),(.213,.96,.284),char)
  line((-16.83,level(-16.83)+.98,s*.64),(x,6.55,.29*s),.047,hemp)
 for s in (-1,1):rod((x,6.54,.27*s),(x,6.54,.50*s),.098,oak,0,6,cap=True)
 rod((-16.83,level(-16.83)+.95,-.98),(-16.83,level(-16.83)+.95,.98),.168,pine,0,8,cap=True)
 for s in (-1,1):
  rod((-16.86,level(-16.86)+.72,s*.67),(x,6.54,.32*s),.07,oak,0,5)

def coaster_eye(s):
 # Shell-mounted almond inlay with a separate iris, pin and swept brow.
 def pt(x,y,l):return side(x,y,s,l)
 def disk(u,v,w,h,l,color):
  n=10 if far else 18
  q=[pt(u+w*cos(i*2*pi/n),v+h*sin(i*2*pi/n),l)for i in range(n)]
  for i in range(n):tri([pt(u,v,l),q[i-1],q[i]],color,13)
 disk(16.47,1.48,.799,.538,.194,char)
 disk(16.47,1.48,.689,.464,.213,rice)
 disk(16.61,1.48,.359,.331,.235,0x18211c)
 disk(16.72,1.60,.068,.068,.251,0xffe6a3)
 path([pt(u,v,.212) for u,v in [(14.52,1.43),(15.29,1.95),(16.53,2.11),(17.63,1.82)]],.049,bamboo,13,5)

def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  tone=0x60402c if h<0 else pine
  quad(q,wood if part=='deck' else tint(tone,[.94,1.,.87,1.02][i%4]),1)
 form.shell(panel,far)
 start('02 • flared sides and lacquered cheeks')
 band(-17,18,1.99,2.76,jade,13,.047)
 band(14.44,18,.71,2.,lacquer,13,.087)
 for h,r,c in ((.03,.114,char),(.34,.059,bamboo),(.68,.14,oak),(1.95,.118,char),(2.11,.038,bamboo),(2.72,.069,lacquer),(2.84,.127,char)):
  rim(-17,18,h,r,c,13 if c in (lacquer,bamboo) else 0,.105)
 for s in (-1,1):
  def rail(u,h):return add(side(u,form.deck,s),(0,h,0))
  for i in range(27):
   u=-17+35*i/26
   if not far or i%2==0:
    rod(rail(u,0),rail(u,.856),.069,oak,0,5)
    if not far:rod(rail(u,.75),rail(u,.93),.076,lacquer,13,6)
  for h,r,c in ((.389,.05,wood),(.818,.087,lacquer)):
   path([rail(x,h)for x in xs(-17,18)],r,c,13,5)
  # Long rubbing strakes with exposed frame ends and double lozenges.
  for u in [-14.8,-11.9,-8.7,-5.6,-4.18,.68,3.96,8.56,10.42,13.61]:
   path([side(u,h,s,.095) for h in [.047,.71,1.39,1.86]],.084,char,0,4)
   for d in (-.26,.26):
    x=u+d
    quad([side(x+dx,2.406+dh,s,.11) for dx,dh in ((-.239,0),(0,.17),(.239,0),(0,-.17))],rice if d<0 else bamboo,13)
  begin=len(buf);coaster_eye(s);liftOrnament29(begin)
  # A boarding anchor with a wooden stock kept outside the starboard rail.
  if s<0:
   p=side(12.49,form.deck,s,.54)
   rod(add(p,(0,.37,-s*.8)),add(p,(0,.37,s*.3)),.143,char,0,5)
   line(add(p,(0,.42,0)),p,.053)
   rod(p,add(p,(-.53,-1.84,0)),.078,iron,2,6)
   rod(add(p,(-.72,-.22,0)),add(p,(.64,-.53,0)),.133,wood,0,5)
   path([add(p,v) for v in [(-1.28,-1.31,0),(-.97,-1.72,0),(-.53,-1.84,0),(-.06,-1.76,0),(.22,-1.45,0)]],.095,iron,2,5)
 # A broadband transom and short bow boards projecting just outside the rails.
 for u,sign in ((-17,-1),(18,1)):
  h=level(u)
  w=side(u,form.deck,1)[2]
  box((u,h+.34,0),(.202,.7,2*w+.14),jade,13)
  for ht,r,c in ((.028,.113,char),(.195,.049,bamboo),(.651,.053,rice),(.749,.109,lacquer)):
   rod((u,h+ht,-w-.21),(u,h+ht,w+.21),r,c,13,6,cap=True)
  for z in (-.78,-.33,.33,.78):
   box((u+.106*sign,h+.43,z*w),(.104,.48,.102),bamboo,13)
  for s in (-1,1):
   rod((u,h-.18,s*w),(u+sign*.17,h+1.13,s*(w+.085)),.134,char,0,7,.082,cap=True)
   rod((u+sign*.17,h+1.04,s*(w+.085)),(u+sign*.19,h+1.27,s*(w+.085)),.111,brass,13,6,.083,cap=True)
 for s in (-1,1):
  # Twin shuttered lamps, clear of the central steering tackle.
  q=(-16.84,level(-16.84),s*2.63)
  rod(q,add(q,(0,1.29,0)),.082,oak,0,7)
  lanternJ(add(q,(0,1.6,0)),.226)
 coaster_rudder()

exec(compile((root/'junkworks.py').read_text(),'junkworks.py','exec'))

def fittings():
 coastal()
 start('07 • tea chests, mooring gear and cargo access')
 # Field of view and the hauling stations remain clear.
 for x in [-3.38,6.20]:
  y=level(x)
  box((x,y+.126,0),(2.42,.25,2.21),char,0)
  count=4 if far else 10
  for i in range(count):
   t=(i+.5)/count
   box((x+2.24*(t-.5),y+.257,0),(2.16/count,.057,2.09),wood)
  for s in (-1,1):box((x,y+.251,s*1.032),(2.42,.092,.124),oak)
 for x,z in [(-6.58,-2.8),(-6.58,2.86),(5.39,2.64),(6.77,2.64),(6.09,-2.68),(-.42,-3.03)]:
  y=level(x)
  box((x,y+.486,z),(1.14,.972,1.06),0xaa7843,1)
  for s in (-1,1):
   box((x+s*.349,y+.49,z),(.087,.99,1.106),olive,13)
   if not far:box((x,y+.49,z+s*.353),(1.18,1.01,.081),hemp,13)
 # Forward hauling windlass and emergency handline.
 yy=level(14.34)
 for s in (-1,1):box((14.34,yy+.54,.95*s),(.286,1.08,.224),char)
 rod((14.34,yy+.71,-1.39),(14.34,yy+.71,1.39),.27,pine,0,10,cap=True)
 for i in [-1,1]:
  rod((14.34,yy+.71,i*1.31),(14.34,yy+.71,i*1.41),.32,brass,13,7,cap=True)
  rod((14.04,yy+.16,1.31*i),(14.64,yy+1.26,1.31*i),.071,char)
 for x in (9.,12.6):
  rod((x,level(x),-1.57),(x,level(x)+1.16,-1.57),.07,oak,0,5)
  rod((x,level(x)+1.01,-1.57),(x,level(x)+1.14,-1.57),.088,brass,13,6)
 path([(x,level(x)+1.075,-1.57)for x in [9+.45*i for i in range(9)]],.042,hemp,0,5)
 box((-14.26,level(-14.26)+.07,0),(.32,.14,.38),oak)
 for s in (-1,1):
  for x in (-15.38,8.7,13.4):
   q=side(x,form.deck,s,-.12)
   rod(q,add(q,(0,.68,0)),.136,char,0,7)
   rod(add(q,(0,.6,0)),add(q,(0,.72,0)),.169,brass,13,7,cap=True)
  if not far:
   # Coiled plant-fibre warp next to a cargo hatch.
   for k in range(3):
    r=.21+k*.072
    path([(8.03+r*cos(j*pi/8),level(8.03)+.06,s*2.38+r*sin(j*pi/8))for j in range(17)],.036,bamboo,0,4)
 shellArmor()
 start('Ports 2')
 q=side(18,.4,1)
 rod((q[0]-.3,q[1],0),(19.42,q[1]+.22,0),.313,char,0,8,.152)
 rod((18.61,q[1]+.18,0),(20.16,q[1]+.26,0),.292,iron,2,8,.014)
