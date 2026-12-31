"""Catalogue 04 · Iberian carrack. Side geometry follows the loft and raised
decks. The carved strakes, heraldic quarter badges and glazing are inferred."""
form=Form('carrack')
side,depth=form.side,form.sheer
breakX,quarter,poop=-7.60,6.93,8.93
foreX,foreDeck=9.20,7.45
wine=0x8d2821
vermilion=0xb8462c
honey=0xe5ac49
ivory=0xf0d69b
dark=0x42251c
amber=0x97532b
glaze=0x193239
def level(x):
 return depth(x)+(poop if x< -12.6 else quarter if x<breakX else foreDeck if x>foreX else form.deck)

# At fleet scale, flat strips preserve the colour breaks without paying
# for the hidden circumference of each gilded strake or folded frame.
def castleRim(a,b,h,r,c,m=0,d=.063):
 if far:band(a,b,h-r,h+r,c,m,d)
 else:rim(a,b,h,r,c,m,d)

def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  plankTint=0x9f5d31 if h>=0 else 0x764129
  quad(q,wood if part=='deck' else tint(plankTint,[1,.928,.982,.84,1.069][i%5]),1)
 form.shell(panel,far)

 start('01b • raised forecastle and double sterncastle')
 for a,b,lo,hi in [(-17,breakX,form.deck,quarter),(-17,-12.6,quarter,poop),(foreX,18,form.deck,foreDeck)]:
  band(a,b,lo,hi,amber,1,ends=True)
  plank(a,b,hi)
  # Exterior timbers under each castle. Pin both feet to the sheer.
  for s in [-1,1]:
   for i in range(5 if b-a>7 else 3):
    x=a+.19+(b-a-.38)*i/(4 if b-a>7 else 2)
    rod(side(x,lo,s,.065),side(x,hi-.64,s,.065),.099,dark,0,4)
  castleRim(a,b,lo+.065,.143,dark)
  castleRim(a,b,lo+.23,.052,honey,13,.096)
 # The waist is bounded by wine-red gunwales with paired ribbons.
 start('02 • gilded castle faces')
 for h,r,col in [(.18,.124,tar),(.76,.096,dark),(2.43,.167,dark),(2.66,.048,honey),(4.07,.112,dark)]:
  castleRim(-17,18,h,r,col,13 if col==honey else 0)
 band(-17,18,2.04,2.31,wine,13,.059)
 if not far:rim(-17,18,2.056,.044,brass,13,.076)
 # The middle frieze is continuous below the raised poop.
 spans=[(-17,-12.6,poop),(-17,breakX,quarter),(breakX,foreX,form.deck),(foreX,18,foreDeck)]
 for a,b,h in spans:
  low=h-(.542 if h==form.deck else .629)
  band(a,b,low,h-.055,wine,13,.081)
  castleRim(a,b,low,.056,honey,13,.123)
  castleRim(a,b,h-.069,.113,dark,0,.091)
  for s in (-1,1):
   def applique(x,y,d=.143):return side(x,h+y,s,d)
   # Visual rhythm taken from a repeating late-medieval checker band.
   n=max(2,round((b-a)/1.1))
   step=(b-a)/n
   if h!=form.deck:
    for i in range(n):
     x=a+(i+.5)*step;w=step*.46
     quad([applique(x-w,-.34),applique(x,-.562),applique(x+w,-.34),applique(x,-.124)],ivory if i%2 else honey,13)
     if not far and i%2:
      quad([applique(x-w*.41,-.34,.157),applique(x,-.44,.157),applique(x+w*.41,-.34,.157),applique(x,-.232,.157)],vermilion,13)
   else:
    bandColor=0xc37c32
    path([side(x,h-.312,s,.128) for x in xs(a,b)],.043,bandColor,13,4)
   startX=-12.6 if h==quarter else a
   def railAt(x,y):return add(side(x,h,s,.014),(0,y,0))
   div=max(3,round((b-startX)/(1.59 if far else .827)))
   for k in range(div+1):
    x=startX+(b-startX)*k/div
    rod(railAt(x,0),railAt(x,.85),.079,oak,0,4)
    if not far and k%2==0:rod(railAt(x,.76),railAt(x,.972),.096,honey,13,4)
   for y,r,c in [(.39,.042,oak),(.825,.091,dark),(.91,.042,honey)]:
    if not far or y==.825:path([railAt(x,y) for x in xs(startX,b)],r,c,13 if c==honey else 0,5)
 for s in (-1,1):
  for x in ([-13.37,-9.12,-3.02,3.04,9.39,13.43,16.92] if far else [-15.61,-13.37,-11.15,-9.12,-5.57,-3.02,-.01,3.04,5.55,9.39,11.46,13.43,15.41,16.92]):
   path([side(x,h,s,.051) for h in (.18,.78,1.65,2.36,3.37,4.07)],.086,dark,0,4)
  # Curved diagonal cheeks support the projecting upper castles.
  for x0,dx,h,lo in [(breakX,1,quarter,form.deck),(foreX,-1,foreDeck,form.deck),(-12.6,1,poop,quarter)]:
   path([side(x0+dx*x,lo+(h-lo)*t,s,.119) for x,t in [(0,.97),(.17,.58),(.59,.26),(1.04,.11),(1.56,.045)]],.164,oak,0,5)
   if not far:path([side(x0+dx*x,lo+(h-lo)*t,s,.244) for x,t in [(0,.97),(.17,.58),(.59,.26),(1.04,.11),(1.56,.045)]],.047,honey,13,4)
  # Slate-blue lights, separate jambs and round-headed gilt arches.
  for bays,y in [((-14.5,-12.27,-10.15,-8.39),5.63),((-15.82,-14.53,-13.26),7.743),((10.26,12.24,14.39,15.95),5.96)]:
   for x in bays:
    def light(dx,dy,d):return side(x+dx,y+dy,s,d)
    for w,h,col,d in [(.553,.522,dark,.124),(.478,.452,honey,.15),(.407,.398,glaze,.179)]:
     if far and col==dark:continue
     quad([light(u,v,d)for u,v in [(-w,-h),(-w,h),(w,h),(w,-h)]],col,13)
    if not far:
     rod(light(-.416,.13,.197),light(.416,.13,.197),.033,brass,13,4)
     rod(light(0,-.404,.197),light(0,.41,.197),.039,honey,13,4)
     tri([light(-.567,.435,.19),light(0,.713,.19),light(.567,.435,.19)],brass,13)
 # The square transom has twin galleries, a round gilt compass and two lamps.
 aft=level(-17)
 for h,n in [(quarter,6),(poop,5)]:
  y=depth(-17)+h;w=side(-17,h,1)[2]
  for j in range(n):
   z=(j-(n-1)/2)*.838
   for x,r,l,c in [(-17.068,.91,.816,dark),(-17.137,.793,.744,honey),(-17.19,.672,.616,0x263236)]:
    box((x,y-1.185,z),(.08,r,l),c,13)
   if not far:
    box((-17.24,y-1.185,z),(.032,.653,.048),brass,13)
    box((-17.24,y-1.074,z),(.032,.045,.65),brass,13)
  box((-17.082,y-.342,0),(.19,.556,2*w),wine,13)
  for off in (-1.73,-.619,-.116):box((-17.158,y+off,0),(.221,.078,2*w+.096),honey,13)
  for z in (-w,w):box((-17.125,y-.886,z),(.242,1.8,.19),dark)
 for i in range(9):
  z=side(-17,poop,1)[2]*(i/4-1)
  rod((-17,aft,z),(-17,aft+.82,z),.077,oak,0,5)
 w=side(-17,poop,1)[2]
 rod((-17,aft+.82,-w),(-17,aft+.82,w),.092,dark,0,6)
 for z in (-2.16,2.16):
  rod((-17,aft,z),(-17,aft+1.31,z),.078,dark)
  rod((-17,aft+1.18,z),(-17,aft+1.61,z),.173,0xe2ad5d,13,6,.22)
  rod((-17,aft+1.59,z),(-17,aft+1.942,z),.284,brass,13,6,.036,cap=True)
 # Compass rose at the centre of the upper transom.
 for x,c,r in [(-17.289,honey,.548),(-17.319,wine,.478)]:
  rod((x,aft-.182,0),(x-.052,aft-.182,0),r,c,13,12,cap=True)
 for i in range(8):
  t=i*pi/4;r=.319 if i%2 else .454
  tri([(-17.38,aft-.182+d*sin(a),d*cos(a)) for a,d in [(t-.78,.11),(t,r),(t+.78,.11)]],ivory if i%2 else honey,13)
 build_rudder(form,steer,far=far)
 stem=[(form.stem(y),y,0)for y in form.stem_heights()]
 path(stem,.191,oak,0,8)
 rod((form.stern(form.heel_y),form.heel_y,0),stem[0],.145,oak,0,6)
 rod(stem[-1],(18.46,level(18)+.99,0),.196,oak)
 tip=(23.38,11.82,0)
 rod((15.42,level(15.42)+.16,0),tip,.241,wood,0,8,.125,cap=True)
 for s in (-1,1):
  line((form.stem(1.06),1.06,.118*s),tip,.046,hemp)
  # Place catheads clear of the protected walking strip.
  p=side(15.05,foreDeck,s,.49)
  rod(add(p,(0,.44,-s*1.62)),add(p,(0,.44,s*.15)),.161,dark,0,5,cap=True)
  rod(add(p,(0,.44,0)),add(p,(-.51,-2.32,0)),.106,iron,2,6)
  rod(add(p,(-.85,-.47,0)),add(p,(.66,-.63,0)),.119,oak,0,5)
  path([add(p,q)for q in [(-1.34,-1.69,0),(-.97,-2.12,0),(-.51,-2.32,0),(-.04,-2.12,0),(.32,-1.69,0)]],.103,iron,2)

def fittings():
 start('07 • merchant hatchways, companion ladders and windlass')
 for x0,x1,z,low,high,n in [(-12.6,-9.87,-1.93,quarter,poop,7),(-7.6,-5.12,1.86,form.deck,quarter,7),(9.2,6.35,1.93,form.deck,foreDeck,9)]:
  for i in range(n):
   t=(i+.5)/n
   x=x0+t*(x1-x0)
   box((x,depth(x)+high+(low-high)*t,z),(abs(x1-x0)/n+.043,.158,1.19),wood,1)
  for s in (-1,1):
   a=(x0,high+depth(x0),z+s*.59);b=(x1,low+depth(x1),z+s*.59)
   for p in (a,b):rod(p,add(p,(0,.82,0)),.055,oak)
   rod(add(a,(0,.82,0)),add(b,(0,.82,0)),.059,oak)
 for x in (-5.30,-2.96,2.65,6.48):
  y=level(x)
  box((x,y+.117,0),(2.137,.234,1.99),dark,1)
  count=4 if far else 9
  for k in range(count):box((x+.984*(2*k/(count-1)-1),y+.246,0),(.116,.067,1.954),wood)
  for s in (-1,1):box((x,y+.25,.932*s),(2.138,.117,.103),oak)
 for x,z in ([(-6.54,-2.84),(-5.42,-2.88),(.45,2.67),(7.043,-2.87),(8.11,-2.71)] if far else [(-14.24,-1.72),(-10.58,1.85),(-6.54,-2.84),(-5.42,-2.88),(-4.36,-2.92),(.45,2.67),(.56,-2.67),(5.96,-2.85),(7.043,-2.87),(8.11,-2.71)]):
  p=(x,level(x)-.03,z)
  for y,r,R in [(0,.38,.45),(.56,.45,.38)]:rod(add(p,(0,y,0)),add(p,(0,y+.56,0)),r,chestnut,1,9,R,cap=True)
  for h,r in ([(.582,.477)] if far else [(.147,.418),(.582,.477),(.969,.427)]):rod(add(p,(0,h,0)),add(p,(0,h+.06,0)),r,iron,2,8)
 # The two lookouts exchange duty along the centreline up to x=14.30.
 # Keep the windlass forward and to port, clear of the bowsprit and gun.
 for s in [-1,1]:
  box((15.42,level(15.42)+.378,-1.06+s*.491),(.281,.756,.194),dark)
 rod((15.42,level(15.42)+.614,-1.736),(15.42,level(15.42)+.614,-.384),.206,wood,0,8,cap=True)
 box((-14.26,level(-14.26)+.07,0),(.31,.15,.38),oak)
 start('09 • foredeck safety line')
 z=-1.59
 for x in [10.55,14.44]:
  rod((x,level(x),z),(x,level(x)+1.16,z),.072,oak,0,6)
  rod((x,level(x)+1.02,z),(x,level(x)+1.14,z),.085,brass,0,6)
 path([(x,level(x)+1.075,z)for x in [10.55+3.89*j/8 for j in range(9)]],.042,hemp,0,5)
 for idx,dx in enumerate([1,-1]):
  start('Ports '+str(idx))
  x=15.23 if dx==1 else -15.85
  z=1.04 if dx==1 else 1.19
  y=level(x)
  a=(x-.58*dx,y+1.23,z)
  b=(x+dx*(3.21 if dx==1 else 2.05),y+1.672,z)
  gun34(a,b,.197,(x,y,z))
 start('Ports 2')
 tip=side(18,.5,1)
 rod((tip[0]-.38,tip[1],0),(19.55,tip[1]+.22,0),.325,oak,0,8,.165)
 rod((18.68,tip[1]+.175,0),(20.08,tip[1]+.24,0),.25,iron,2,8,.012,cap=True)
