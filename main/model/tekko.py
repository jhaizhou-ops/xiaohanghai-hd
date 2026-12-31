"""33 Tekkōsen. A shallow, broad shiki and a strongly raked bow.
The iron stem shoes and blackened end aprons belong to the standard vessel.
Only the wooden hull contributes hydrostatics. Two optional external belts
follow its full perimeter. All dimensions are project reconstructions.
"""
from loft import slice_mesh
import numpy as np
form=Form('tekko')
side,depth=form.side,form.sheer
ink=0x1f2528
lacquer=0x2a2020
vermilion=0x993129
redwood=0x602e20
ivory=0xf3e4c7
hinoki=0xaa7951
honey=0xc39851


def level(x):return 4.42 if -14.60<=x<=14.50 else 2.36

def loadBeams():
 # Flush decking extends across the shell lip to the feet of both tate walls.
 start('02 • Load beams and sculling deck')
 for j in range(12):
  x=1.70*j-9.35
  a=x-.85-(.30 if not j else 0)
  b=x+.85+(.30 if j==11 else 0)
  for s in (-1,1):
   def seat(u,z):return (u,1.32+depth(u),s*z)
   quad([seat(a,3.31),seat(b,3.31),seat(b,3.90),seat(a,3.90)],hinoki,1)
   quad([seat(a,3.90),seat(b,3.90),add(seat(b,3.90),(0,-.138,0)),add(seat(a,3.90),(0,-.138,0))],redwood,13)
   box(add(seat(x,3.622),(0,-.114,0)),(.278,.22,.816),lacquer,0)
   if not far:
    rod(side(x,.79,s),add(seat(x,3.88),(0,-.144,0)),.081,redwood,0,4)
    box(add(seat(x,4.01),(0,-.108,0)),(.212,.147,.031),honey,13)
 if far:return
 for x in (-4.667,0,4.667):
  y=1.346+depth(x)
  box((x,y,0),(1.164,.048,.806),ink)
  for i in range(11):
   box((x-.491+i*.0982,y+.028,0),(.045,.042,.779),cedar,1)

def tekkoApron(end):
 # Seat the gun frames on a vertical plank up to y=1.96. Only above the
 # raised port lids do the heavy shelves fan out under the upper works.
 fore=end>0
 x0=14.50 if fore else 14.60
 stop=18 if fore else 17
 n=4 if far else 8
 knots=[10.50,11.22,12.25,13.34,x0]+[x0+(stop-x0)*i/n for i in range(1,n+1)]
 def edge(x,s,h=2.36):
  t=max(0,(x-x0)/(stop-x0))
  return end*x,h,s*(3.90-(2.49*t**1.59 if fore else .71*t**1.24))
 def knee(x,s):
  return end*x,1.96,side(end*x,form.deck,s)[2]
 def railHeight(x):
  t=(x-x0)/(stop-x0)
  return 2.78+(.135*t*t if fore else .04*t*t)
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
   quad([c,d,f,e],tint(0x393e43,.91+.06*(i%3)),2)
   rod(e,f,.062,ink,0,4)
   if not far:
    rod(add(e,(0,-.093,0)),add(f,(0,-.093,0)),.032,honey,0,4)
    # Forged knee straps riveted through the lower fascia.
    brace=add(c,(0,-.24,s*.034))
    rod(add(c,(0,.18,s*.034)),brace,.046,iron,2,5)
    rod(brace,add(brace,(0,0,s*.065)),.053,honey,2,5,cap=True)
   if (i-4)%(n//4)==0:rod(c,add(e,(0,.085,0)),.067,lacquer,0,5)
 for x in (10.50,stop):
  quad([side(end*x,form.deck,-1),side(end*x,form.deck,1),knee(x,1),knee(x,-1)],lacquer,13)
  quad([knee(x,-1),knee(x,1),edge(x,1),edge(x,-1)],lacquer,13)
  if x==stop:
   quad([edge(x,-1),edge(x,1),edge(x,1,railHeight(x)),edge(x,-1,railHeight(x))],redwood,13)
   for h,r,col in ((2.36,.084,ink),(railHeight(x),.062,ink),(railHeight(x)-.095,.029,honey)):
    rod(edge(x,-1,h),edge(x,1,h),r,col,0,5)
   for z in (1,-1):
    rod(edge(x,z),edge(x,z,railHeight(x)+.086),.076,lacquer,0,5)
 # The shutters recess inside the wall; an active chase gun fills its own bay.
 box((end*12.71,3.15,0 if fore else -1.00),(.076,1.012,.94),ink,13)

def shoulders():
 start('05 • Standard shoulder guns')
 for s in (-1,1):
  z=2.10*s
  for d in (-1,1):
   box((13.67,2.505,z+d*.191),(1.41,.29,.118),oak)
   box((13.69,2.811,z+d*.167),(.865,.465,.089),redwood)
   rod((13.69,3.04,z+d*.125),(13.69,3.04,z+d*.249),.062,brass,2)
  a=(12.85,2.965,z)
  b=(16.26,3.21,z)
  rod(a,b,.197,0x433d38,2,9,.132,cap=True)
  for t,r in ((.046,.206),(.375,.184),(.948,.149)):
   rod(lerp(a,b,t),lerp(a,b,t+.039),r,brass,2,8)
  rod(b,lerp(a,b,1.009),.098,coal,0,8,cap=True)

def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  shade=0x52392a if h<0 else 0x6a4028
  col=hinoki if part=='deck' else 0x412f24 if part=='sole' else tint(shade,[1,.96,1.07,.90][i%4])
  quad(q,col,1)
 form.shell(panel,far)
 start('01b • Bottom boards and lapped wales')
 # At distance omit the submerged rubbing strakes and hatch bars.
 band(-17,18,.36,.654,ink,2,.024,ends=True)
 band(-17,18,.334,.382,redwood,13,.041,ends=True)
 if far:
  band(-17,18,1.167,1.286,ink,13,.043,ends=True)
 else:
  for h,r,c in [(-.89,.061,lacquer),(.12,.055,ink),(.79,.058,ink),(1.253,.061,ink)]:
   rim(-17,18,h,r,c,13,.029)
  for s in (-1,1):
   path([side(x,-1.63,s,.012) for x in form.stations],.036,tar,0,4)
 path([(form.stem(y)+.013,y,0) for y in form.stem_heights()],.083,ink,0,5)
 loadBeams()
 start('03 • Fore and aft aprons')
 tekkoApron(1);tekkoApron(-1)
 build_rudder(form,steer,far=far)
 # Tapered iron forefoot shoe, twin cheek braces and a gilt waist.
 # Preserve daylight below the chasing piece along its entire traverse.
 rings=[]
 for x,y,z,d in [(17.66,1.16,.156,.27),(18.38,2.07,.216,.39),
                 (18.79,2.65,.252,.49),(18.89,2.88,.278,.51),(18.83,3.01,.256,.44)]:
  rings.append([(x,y,0),(x-.19*d,y,z),(x-d,y,z),(x-d,y,-z),(x-.19*d,y,-z)])
 for k,(a,b) in enumerate(zip(rings,rings[1:])):
  for i in range(5):
   quad([a[i-1],a[i],b[i],b[i-1]],honey if k==2 else 0x424549,2)
 for r in (rings[0],rings[-1]):
  for i in range(1,4):tri([r[0],r[i],r[i+1]],ink,2)
 for s in (-1,1):
  a=(18.56,2.886,.246*s);b=(17.94,2.878,1.40*s);c=(17.21,2.818,2.22*s)
  path([a,b,c],.118,ink,2,5)
  path([add(v,(0,.066,0)) for v in (a,b,c)],.062,honey,2,5)
  if not far:
   for j in (0,1,2):
    p=lerp(a,b,(j+.5)/3)
    rod(add(p,(0,-.08,0)),add(p,(0,.13,0)),.071,honey,2,5,cap=True)
 # Painted iron return around the aft cut face. The helm swings below.
 for y,h,c in [(2.114,.12,iron),(2.361,.066,honey),(2.638,.152,ink)]:
  box((-17.045,y,0),(.102,h,6.26),c,2)
 shoulders()
 tekkoCastle()

def fittings():
 # The composite shell and pierced shields are generated by wasenShop.
 for ix,s in enumerate((1,-1)):
  start('Ports '+str(ix))
  x=13.61*s
  z=0 if s==1 else -1.00
  for d in (-1,1):
   box((x,2.508,z+d*.276),(1.252,.296,.138),lacquer)
   box((x,2.863,z+d*.245),(.987,.566,.112),oak)
   rod((x,3.08,z+d*.159),(x,3.08,z+d*.329),.083,brass,2)
  a=(x-.45*s,3.01,z)
  b=(18.56 if s==1 else -17.93,3.87 if s==1 else 3.63,z)
  rod(a,b,.248,0x4e4738,2,10,.164,cap=True)
  for t,r in [(0,.268),(.12,.257),(.201,.254),(.54,.232),(.929,.189),(.988,.203)]:
   if not far or t==.988:rod(lerp(a,b,t),lerp(a,b,t+.017),r,brass,2,9)
  rod(b,lerp(a,b,1.012),.121,coal,0,10,cap=True)
 start('Ports 2')
 rod((17.58,1.178,0),(19.21,1.54,0),.214,iron,2,7,.126)
 rod((19.10,1.516,0),(19.94,1.621,0),.16,brass,2,7,.012,cap=True)

for module in ('tekko_castle.py','tekko_rig.py'):
 exec(compile((root/module).read_text(),str(root/module),'exec'))
