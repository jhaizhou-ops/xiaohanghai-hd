"""32 Suetsugu. A deep, flared cargo hold on a narrow floor, stepped
trading decks and a projecting timber cutwater. All stations are art
directions for this game. Only the closed oak shell displaces water."""
from loft import slice_mesh
import numpy as np
form=Form('sue')
side,depth=form.side,form.sheer
ink=0x173c40
lacquer=0x40271c
vermilion=0x9c3726
redwood=0x864933
ivory=0xf3e4c7
hinoki=0xc09467
honey=0xdfae53


def level(x):return 4.38 if -14.60<=x<=14.50 else 2.42

def loadBeams():
 # Flush decking extends across the shell lip to the feet of both tate walls.
 start('02 • Load beams and sculling deck')
 for j in range(10):
  x=2*j-9
  a=x-1-(.50 if not j else 0)
  b=x+1+(.50 if j==9 else 0)
  for s in (-1,1):
   def seat(u,z):return (u,1.38+depth(u),s*z)
   quad([seat(a,3.31),seat(b,3.31),seat(b,3.80),seat(a,3.80)],hinoki,1)
   quad([seat(a,3.80),seat(b,3.80),add(seat(b,3.80),(0,-.138,0)),add(seat(a,3.80),(0,-.138,0))],redwood,13)
   box(add(seat(x,3.53),(0,-.114,0)),(.278,.22,.816),lacquer,0)
   if not far:
    rod(side(x,.79,s),add(seat(x,3.78),(0,-.144,0)),.081,redwood,0,4)
    box(add(seat(x,3.91),(0,-.108,0)),(.212,.147,.031),honey,13)
 if far:return
 for x in (-5.727,0,5.727):
  y=1.406+depth(x)
  box((x,y,0),(1.164,.048,.806),ink)
  for i in range(11):
   box((x-.491+i*.0982,y+.028,0),(.045,.042,.779),cedar,1)

def sueApron(end):
 # Seat the gun frames on a vertical plank up to y=1.99. Only above the
 # raised port lids do the heavy shelves fan out under the upper works.
 fore=end>0
 x0=14.50 if fore else 14.60
 stop=18 if fore else 17
 n=4 if far else 8
 knots=[10.50,11.22,12.25,13.34,x0]+[x0+(stop-x0)*i/n for i in range(1,n+1)]
 def edge(x,s,h=2.42):
  t=max(0,(x-x0)/(stop-x0))
  return end*x,h,s*(3.80-(3.064*t**1.37 if fore else .64*t**1.20))
 def knee(x,s):
  return end*x,1.99,side(end*x,form.deck,s)[2]
 def railHeight(x):
  t=(x-x0)/(stop-x0)
  return 2.79+(.17*t*t if fore else .09*t*t)
 for s in (-1,1):
  for i,(a,b) in enumerate(zip(knots,knots[1:])):
   c,d=edge(a,s),edge(b,s)
   lo,hi=knee(a,s),knee(b,s)
   p,q=side(end*a,form.deck,s),side(end*b,form.deck,s)
   quad([p,q,hi,lo],tint(0x61402c,1-.056*(i%3)),1)
   quad([lo,hi,d,c],lacquer,13)
   quad([c,d,edge(b,0),edge(a,0)],tint(hinoki,1-.038*(i%3)),1)
   rod(c,d,.074,ink,0,4)
   rod(add(c,(0,-.095,0)),add(d,(0,-.095,0)),.041,honey,0,4)
   if i<4:
    if not far:rod(lo,add(c,(0,-.061,0)),.102,redwood,0,4)
    continue
   e,f=edge(a,s,railHeight(a)),edge(b,s,railHeight(b))
   quad([c,d,f,e],tint(0x155154,.91+.06*(i%3)),13)
   rod(e,f,.062,ink,0,4)
   if not far:
    rod(add(e,(0,-.093,0)),add(f,(0,-.093,0)),.032,honey,0,4)
    # Tinted post ends over a continuous painted sheer.
    brace=add(c,(0,-.24,s*.034))
    rod(add(c,(0,.18,s*.034)),brace,.046,vermilion,13,5)
    rod(brace,add(brace,(0,0,s*.065)),.053,honey,2,5,cap=True)
   if (i-4)%(n//4)==0:rod(c,add(e,(0,.085,0)),.067,lacquer,0,5)
 for x in (10.50,stop):
  quad([side(end*x,form.deck,-1),side(end*x,form.deck,1),knee(x,1),knee(x,-1)],lacquer,13)
  quad([knee(x,-1),knee(x,1),edge(x,1),edge(x,-1)],lacquer,13)
  if x==stop:
   quad([edge(x,-1),edge(x,1),edge(x,1,railHeight(x)),edge(x,-1,railHeight(x))],redwood,13)
   for h,r,col in ((2.42,.084,ink),(railHeight(x),.062,ink),(railHeight(x)-.095,.029,honey)):
    rod(edge(x,-1,h),edge(x,1,h),r,col,0,5)
   for z in (1,-1):
    rod(edge(x,z),edge(x,z,railHeight(x)+.086),.076,lacquer,0,5)
 # The shutters recess inside the wall; an active chase gun fills its own bay.
 box((end*12.71,3.21,0 if fore else -1.00),(.076,1.012,.94),ink,13)

def shoulders():
 start('05 • Standard shoulder guns')
 for s in (-1,1):
  z=2.02*s
  for d in (-1,1):
   box((13.67,2.565,z+d*.191),(1.16,.29,.118),oak)
   box((13.69,2.871,z+d*.167),(.865,.465,.089),redwood)
   rod((13.69,3.10,z+d*.125),(13.69,3.10,z+d*.249),.062,brass,2)
  a=(13.12,3.043,z)
  b=(15.81,3.167,z)
  rod(a,b,.165,0x534732,2,9,.114,cap=True)
  for t,r in ((.046,.174),(.375,.157),(.948,.137)):
   rod(lerp(a,b,t),lerp(a,b,t+.039),r,brass,2,8)
  rod(b,lerp(a,b,1.009),.094,coal,0,8,cap=True)

def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  shade=0x61412e if h<0 else 0x945935
  col=hinoki if part=='deck' else 0x412f24 if part=='sole' else tint(shade,[1,.96,1.07,.90][i%4])
  quad(q,col,1)
 form.shell(panel,far)
 start('01b • Bottom boards and lapped wales')
 # At distance omit the submerged rubbing strakes and hatch bars.
 band(-17,18,.412,.672,ink,13,.024,ends=True)
 band(-17,18,.353,.425,honey,13,.041,ends=True)
 if far:
  band(-17,18,1.187,1.311,ink,13,.043,ends=True)
 else:
  for h,r,c in [(-.89,.061,lacquer),(.12,.055,ink),(.755,.056,redwood),(1.315,.065,lacquer)]:
   rim(-17,18,h,r,c,13,.029)
  for s in (-1,1):
   path([side(x,-2.27,s,.012) for x in form.stations],.036,tar,0,4)
 path([(form.stem(y)+.013,y,0) for y in form.stem_heights()],.083,ink,0,5)
 loadBeams()
 start('03 • Fore and aft aprons')
 sueApron(1);sueApron(-1)
 build_rudder(form,steer,far=far)
 # Timber snout raked forward beyond the last deck station. The
 # inboard head of each knee bears on a rail stanchion, and the long
 # head timber carries a light gutter and gilded upper moulding.
 rings=[]
 for x,y,z,d in [(17.38,1.048,.108,.13),(18.06,1.772,.163,.26),
                 (18.73,2.304,.206,.37),(19.36,2.649,.18,.35),
                 (19.95,2.994,.152,.31),(20.12,3.144,.14,.26)]:
  rings.append([(x,y,0),(x-.28*d,y,z),(x-d,y,z),(x-d,y,-z),(x-.28*d,y,-z)])
 for k,(a,b) in enumerate(zip(rings,rings[1:])):
  for i in range(5):
   quad([a[i-1],a[i],b[i],b[i-1]],honey if k==4 else redwood if i in (1,4) else ink,13)
 for r in (rings[0],rings[-1]):
  for i in range(1,4):tri([r[0],r[i],r[i+1]],ink,13)
 for s in (-1,1):
  def g(u):return (u,2.79+.17*((u-14.5)/3.5)**2,s*(3.80-3.064*((u-14.5)/3.5)**1.37))
  head=[g(17.56),g(18),(18.68,2.856,.519*s),(19.31,2.901,.324*s),(19.978,3.098,.119*s)]
  base=[(18,2.42,.736*s),(18.68,2.389,.162*s),(19.31,2.70,.165*s)]
  path(head,.088,vermilion,13,5)
  path(base,.057,ink,13,5)
  path([add(k,(0,.063,0)) for k in head],.044,honey,13,5)
  if not far:
   for j in range(2):
    for k in (0,.5):
     rod(lerp(head[j+1],head[j+2],k),lerp(base[j],base[j+1],k),.041,lacquer,0,5)
   box((18.65,2.61,.35*s),(.101,.173,.124),honey,13)
 # A pair of curved cross planks closes the transom beneath the hanging gallery.
 for y,c in ((2.154,redwood),(2.421,honey),(2.612,ink)):
  path([(-17.037-.068*(1-z*z),y,3.16*z)for z in (-1,-.5,0,.5,1)],.065,c,13,5)
 shoulders()
 sueHouse()

def fittings():
 # The composite shell and pierced shields are generated by wasenShop.
 for ix,s in enumerate((1,-1)):
  start('Ports '+str(ix))
  x=13.61*s
  z=0 if s==1 else -1.00
  for d in (-1,1):
   box((x,2.568,z+d*.276),(1.252,.296,.138),lacquer)
   box((x,2.923,z+d*.245),(.987,.566,.112),oak)
   rod((x,3.14,z+d*.159),(x,3.14,z+d*.329),.083,brass,2)
  a=(x-.45*s,3.07,z)
  b=(18.56 if s==1 else -17.93,3.93 if s==1 else 3.69,z)
  rod(a,b,.248,0x4e4738,2,10,.164,cap=True)
  for t,r in [(0,.268),(.12,.257),(.201,.254),(.54,.232),(.929,.189),(.988,.203)]:
   if not far or t==.988:rod(lerp(a,b,t),lerp(a,b,t+.017),r,brass,2,9)
  rod(b,lerp(a,b,1.012),.121,coal,0,10,cap=True)
 start('Ports 2')
 rod((16.88,1.023,0),(19.21,1.38,0),.214,iron,2,7,.126)
 rod((19.10,1.35,0),(19.94,1.48,0),.16,brass,2,7,.012,cap=True)

for module in ('sue_house.py','sue_rig.py'):
 exec(compile((root/module).read_text(),str(root/module),'exec'))
