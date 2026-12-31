"""29 · Fujian offshore merchantman. Designer's reconstruction on a 35-unit loft.
The 3 masts and steerage skids leave the elevated aft companionways open.
Only the continuous timber shell contributes to the displacement table.
"""
form=Form('trader')
side,depth=form.side,form.sheer
breakX,quarter,sternX,poop,foreX,foreDeck=-7.8,6.68,-12.6,8.72,9.8,6.08
coalwood=0x342521
laquer=0x78231d
vermilion=0xbd3e21
ochre=0xd9a859
pale=0xf6dea3
pine=0xa56c37
sea=0x123f46
jade=0x206460
window=0x193239
def level(x):
 return depth(x)+(poop if x<sternX else quarter if x<breakX else foreDeck if x>foreX else form.deck)
def hinge():
 # The stock slides vertically on the transom, with the rudder blade
 # extending below the keel in offshore use. Two rectangular apertures.
 x=-18.45
 top=level(-17)+.54
 rod((x,-4.53,0),(x,top,0),.20,oak,0,9,.174,j=7,cap=True)
 def leaf(u,v,l,h):
  box((x-(u+v)*.5,(l+h)*.5,0),(v-u,h-l,.232),0x66412b,1,j=7)
 leaf(.1,.56,-5.02,1.30)
 leaf(.56,2.95,-5.02,-3.12)
 leaf(.56,2.95,-2.31,-1.94)
 leaf(.56,2.95,-1.13,-.63)
 for a,b in [(-3.12,-2.31),(-1.94,-1.13)]:
  leaf(.56,.99,a,b)
  leaf(2.20,2.95,a,b)
 for s in [-1,1]:
  def p(dx,y,z=.115):return(x-dx,y,z*s)
  a=[p(.10,-.63),p(2.95,-.63),p(2.12,.68),p(.10,1.3)]
  quad(a,oak,1,7)
  for h in [-3.81,-2.12,-.68]:
   box(p(1.51,h,.139),(2.92,.102,.06),iron,2,j=7)
  rod(p(.26,-5.08,.15),p(.26,1.24,.15),.069,iron,2,5,j=7)
 box((x-1.52,-5.085,0),(2.79,.13,.27),iron,2,j=7)
 # Cap the bevel along the blade rather than cantilevering past the tip.
 rod((x-.10,1.27,0),(x-2.12,.66,0),.105,oak,0,6,j=7,cap=True)
 rod((x-2.12,.66,0),(x-2.91,-.63,0),.105,oak,0,6,j=7,cap=True)
 for s in [-1,1]:
  rod((x-.1,1.19,s*.16),(x-1.54,.83,s*.16),.061,brass,2,5,j=7)
 # The guide and the windlass remain fixed. The bore radius clears
 # the stock at every helm angle, including the raised position.
 for y in (4.06,level(-17)-.54):
  for s in (-1,1):rod((x,y,.46*s),(-16.31,y,1.31*s),.118,coalwood,0,6)
  path([(x+.38*cos(2*pi*k/12),y,.46*sin(2*pi*k/12))for k in range(13)],.083,iron,2,5)
 for dy in (0,.57):rod((x,top-.13+dy,0),(x,top+.006+dy,0),.216,brass,13,7,j=7,cap=True)
 rod((x,top,0),(x,top+.57,0),.16,oak,0,7,j=7)
 for s in [-1,1]:
  rod((-17.06,level(-17)-.19,.8*s),(-17.74,top+.67,.8*s),.126,oak)
 rod((-17.74,top+.41,-1.13),(-17.74,top+.41,1.13),.17,wood,0,9,cap=True)
 for s in (-1,1):
  rod((-17.74,top+.41,s*.37),(-17.74,top+.41,s*.61),.201,hemp,0,9,cap=True)

exec(compile((root/'junkworks.py').read_text(),'junkworks.py','exec'))
def paintedCheeks():
 # Hammered brass eye in a cloud-shaped escutcheon, red wash and long brows.
 for s in (-1,1):
  firstEye=len(buf)
  def eye(a,b,d):return side(16.03+a,3.73+b,s,d)
  for radius,colour,d in [(1.04,laquer,.14),(.916,ochre,.17),(.82,coalwood,.19),(.727,pale,.212),(.468,jade,.240),(.357,coalwood,.253),(.139,pale,.283)]:
   n=14 if far else 26
   x0=.091 if radius<.5 else 0
   y0=.093 if radius<.15 else 0
   def pt(i):
    t=i*2*pi/n
    return eye(x0+.929*radius*cos(t),y0+radius*sin(t),d)
   for i in range(n):tri([eye(x0,y0,d),pt(i),pt(i+1)],colour,13)
  path([eye(u,v,.208) for u,v in [(-3.14,.25),(-2.44,.65),(-1.51,.89),(-.001,1.027),(.885,.93),(1.75,.45)]],.091,vermilion,13,6)
  path([eye(u,v,.17) for u,v in [(-2.48,.41),(-1.32,.57),(-1.02,.21),(-1.42,-.12),(-1.73,.24)]],.051,ochre,13,5)
  liftOrnament29(firstEye)
  a=side(16.97,foreDeck,s);b=(18.67,level(18)+1.43,1.88*s)
  rod(a,b,.145,laquer,13,6)
  rod(lerp(a,b,.90),add(b,(.1,.21,.068*s)),.172,ochre,13,6,.052)
 for h,c,r in [(0,coalwood,.16),(.54,vermilion,.13),(.99,ochre,.094)]:
  path([(18.11,level(18)+h+.33*u**4,1.86*u)for u in (-1,-.5,0,.5,1)],r,c,13,5)
 path([(form.stem(y)+.047,y,0)for y in (form.stem_heights()[::3] if far else form.stem_heights())],.155,coalwood,0,6)
 rod((form.stern(form.heel_y),form.heel_y,0),(form.stem(form.heel_y),form.heel_y,0),.171,coalwood,0,6)

def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  quad(q,wood if part=='deck' else tint(0x533827 if h<0 else 0x683e29,[.956,1.023,.897,.996,.974][i%5]),1)
 form.shell(panel,far)
 start('01b • Upper works')
 for a,b,lo,h in [(-17,breakX,form.deck,quarter),(-17,sternX,quarter,poop),(foreX,18,form.deck,foreDeck)]:
  band(a,b,lo,h,laquer,13,.011,ends=True)
  plank(a,b,h)
 # Each applied belt replaces the rubbing strips under it. Retain the
 # unmodified wooden strips at the exposed level including the bare fit.
 for levelNo,rows in [(1,[(.11,.162,coalwood),(.38,.062,ochre)]),
                      (2,[(2.18,.147,coalwood),(2.41,.105,sea),(2.56,.05,ochre)])]:
  start('02 Unplated 1 '+str(levelNo))
  for h,r,c in rows:
   if far and h in (.38,2.41,2.56):continue
   rim(-17,18,h,r,c,13 if c in (ochre,sea)else 0)
 start('02 • gilded rubbing bands and rails')
 for a,b,h in [(-17,sternX,poop),(sternX,breakX,quarter),(breakX,foreX,form.deck),(foreX,18.,foreDeck)]:
  band(a,b,h-.645,h-.063,sea,13,.092)
  for s in (-1,1):
   def pt(x,t,d=.119):return add(side(x,h,s,d),(0,t,0))
   for dy,r,c in [(-.64,.047,ochre),(-.092,.065,ochre),(.03,.114,coalwood),(.42,.048,laquer),(.902,.081,laquer),(.973,.054,ochre)]:
    if far and dy not in (.902,):continue
    path([pt(x,dy)for x in xs(a,b)],r,c,13,5)
   n=max(3,int((b-a)/1.156))
   for i in range(n+1):
    x=a+(b-a)*i/n
    if not far or i%3==0 or i==n:
     rod(pt(x,0),pt(x,.94),.069,laquer,13,4)
     if not far and i%3==0:rod(pt(x,.91),pt(x,1.112),.092,ochre,13,6,.061)
    if i==n or (far and i%2):continue
    x+=(b-a)*.5/n
    quad([pt(x+u,t,.157)for u,t in [(-.494,-.477),(-.189,-.222),(.494,-.222),(.189,-.477)]],ochre,13)
    if not far:
     quad([pt(x+u,t,.177)for u,t in [(-.265,-.427),(-.12,-.274),(.265,-.274),(.12,-.427)]],vermilion,13)
 for s in (-1,1):
  for x in (-16.67,-15.01,-13.35,-11.6,-9.54,-5.27,-3.71,-1.88,0,1.88,3.71,5.54,8.043,9.88,12.35,14.11):
   if far:continue
   path([side(x,h,s,.072)for h in (.12,.86,1.79,2.73,3.65,4.1)],.057,coalwood,0,4)
 start('03 • perforated sliding rudder')
 hinge()
 start('04 • two-storey gallery')
 gallery29()
 helm29()
 start('05 • painted eyes and crossed prow')
 paintedCheeks()

def fittings():
 decks29()
 start('07 • bulkheads, grilles and windlass')
 for x in (-7.8,-3.71,0,3.71,7.45,9.8):
  w=side(x,form.deck,1)[2]
  rod((x,form.deck+depth(x),-w),(x,form.deck+depth(x),w),.068,oak,0,5)
  for s in (-1,1):
   p=side(x,form.deck,s)
   rod(add(p,(0,-.21,0)),add(p,(0,.41,0)),.153,oak,0,5)
 for x in (-4.92,-2.10,2.70,6.55):
  y=level(x)
  box((x,y+.118,0),(2.32,.236,2.24),coalwood,1)
  for i in range(5 if far else 11):
   q=(i/(4 if far else 10)-.5)*2.05
   box((x+q,y+.245,0),(.09,.067,2.17),pine)
  for s in (-1,1):box((x,y+.272,s*1.123),(2.37,.11,.106),ochre,13)
 for x,z in [(-7.05,4.06),(-5.61,3.97),(-4.73,-4.42),(-.49,-4.02),(.52,4.29),(6.21,3.79),(7.35,-3.41),(1.05,-3.86)]:
  y=level(x)
  for lo,hi,r,R in [(0,.5,.37,.45),(.50,1.05,.45,.36)]:
   rod((x,y+lo,z),(x,y+hi,z),r,cedar,1,8,R,cap=True)
  if not far:
   for h in (.15,.87):rod((x,y+h,z),(x,y+h+.056,z),.44,iron,2,8)
 for x0,x1,h0,n,z in [(breakX,-5.99,quarter,7,-2.31),(sternX,-10.15,poop,7,2.63),(foreX,8.24,foreDeck,5,2.47)]:
  for i in range(n):
   u=(i+.5)/n;x=x0+(x1-x0)*u
   box((x,depth(x)+h0-.08+(level(x1)-depth(x1)-h0)*u,z),(.42,.136,1.17),wood)
  for c in (-.59,.59):
   a=(x0,depth(x0)+h0+.77,z+c);b=(x1,level(x1)+.77,z+c)
   rod(a,b,.059,laquer,13,6)
   for p in [a,b]:rod(p,add(p,(0,-.84,0)),.06,oak,0,5)
 for s in (-1,1):
  p=side(13.72,foreDeck,s,.68)
  rod(add(p,(0,.34,-s*.96)),add(p,(0,.34,s*.27)),.153,oak,0,6)
  rod(add(p,(0,.38,0)),add(p,(-.62,-2.,0)),.119,iron,2,6)
  rod(add(p,(-.81,-.47,0)),add(p,(.41,-.57,0)),.145,coalwood,0,5)
  path([add(p,u)for u in [(-1.42,-1.34,0),(-1.14,-1.74,0),(-.62,-2.,0),(.31,-1.66,0),(.51,-1.43,0)]],.118,iron,2,5)
 box((-14.26,level(-14.26)+.065,0),(.36,.138,.44),oak)
 for x in (11.15,14.62):rod((x,level(x),-1.59),(x,level(x)+1.16,-1.59),.072,oak,0,6)
 path([(x,level(x)+1.075,-1.59)for x in [11.15+.43375*i for i in range(9)]],.043,hemp,0,5)
 shellArmor()
 start('Ports 2')
 tip=side(18,.5,1)
 rod((tip[0]-.4,tip[1],0),(19.28,tip[1]+.17,0),.331,oak,0,8,.16)
 rod((18.96,tip[1]+.146,0),(20.32,tip[1]+.228,0),.239,iron,2,8,.016,cap=True)
