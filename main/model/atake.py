"""31 Atakebune. Broad shiki and hard chines below the projecting fighting deck.
Only the first shell enters hydrostatics. The outworks, fittings and dimensions
are design estimates. Additional guns are kept out of the ten sculling bays.
"""
from loft import slice_mesh
import numpy as np
form=Form('atake')
side,depth=form.side,form.sheer
ink=0x23212a
lacquer=0x372b29
vermilion=0xba3724
redwood=0x722719
ivory=0xf3e4c7
hinoki=0xc39159
honey=0xdcb063


def level(x):return 4.28 if -14.60<=x<=14.50 else 2.30

def loadBeams():
 # Flush decking extends across the shell lip to the feet of both tate walls.
 start('02 • Load beams and sculling deck')
 for j in range(10):
  x=2*j-9
  a=x-1-(.50 if not j else 0)
  b=x+1+(.50 if j==9 else 0)
  for s in (-1,1):
   def seat(u,z):return (u,1.30+depth(u),s*z)
   quad([seat(a,3.09),seat(b,3.09),seat(b,3.59),seat(a,3.59)],hinoki,1)
   quad([seat(a,3.59),seat(b,3.59),add(seat(b,3.59),(0,-.138,0)),add(seat(a,3.59),(0,-.138,0))],redwood,13)
   box(add(seat(x,3.316),(0,-.114,0)),(.278,.22,.816),lacquer,0)
   if not far:
    rod(side(x,.79,s),add(seat(x,3.58),(0,-.144,0)),.081,redwood,0,4)
    box(add(seat(x,3.724),(0,-.108,0)),(.212,.147,.031),honey,13)
 if far:return
 for x in (-1.31,1.31,6.56):
  y=1.326+depth(x)
  box((x,y,0),(1.164,.048,.806),ink)
  for i in range(11):
   box((x-.491+i*.0982,y+.028,0),(.045,.042,.779),cedar,1)

def atakeApron(end):
 # Seat the gun frames on a vertical plank up to y=1.90. Only above the
 # raised port lids do the heavy shelves fan out under the upper works.
 fore=end>0
 x0=14.50 if fore else 14.60
 stop=18 if fore else 17
 n=4 if far else 8
 knots=[10.50,11.22,12.25,13.34,x0]+[x0+(stop-x0)*i/n for i in range(1,n+1)]
 def edge(x,s,h=2.30):
  t=max(0,(x-x0)/(stop-x0))
  return end*x,h,s*(3.59-(2.58*t**1.34 if fore else .72*t))
 def knee(x,s):
  return end*x,1.90,side(end*x,form.deck,s)[2]
 def railHeight(x):
  t=(x-x0)/(stop-x0)
  return 2.68+(.144*t*t if fore else .038*t)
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
   quad([c,d,f,e],redwood,13)
   rod(e,f,.062,ink,0,4)
   if not far:rod(add(e,(0,-.093,0)),add(f,(0,-.093,0)),.032,honey,0,4)
   if (i-4)%(n//4)==0:rod(c,add(e,(0,.085,0)),.067,lacquer,0,5)
 for x in (10.50,stop):
  quad([side(end*x,form.deck,-1),side(end*x,form.deck,1),knee(x,1),knee(x,-1)],lacquer,13)
  quad([knee(x,-1),knee(x,1),edge(x,1),edge(x,-1)],lacquer,13)
  if x==stop:
   quad([edge(x,-1),edge(x,1),edge(x,1,railHeight(x)),edge(x,-1,railHeight(x))],redwood,13)
   for h,r,col in ((2.30,.084,ink),(railHeight(x),.062,ink),(railHeight(x)-.095,.029,honey)):
    rod(edge(x,-1,h),edge(x,1,h),r,col,0,5)
   for z in (1,-1):
    rod(edge(x,z),edge(x,z,railHeight(x)+.086),.076,lacquer,0,5)
 # The shutters recess inside the wall; an active chase gun fills its own bay.
 box((end*12.71,3.06,0 if fore else -.92),(.076,1.012,.94),ink,13)

def shoulders():
 start('05 • Standard shoulder guns')
 for s in (-1,1):
  z=2.*s
  for d in (-1,1):
   box((13.67,2.445,z+d*.191),(1.41,.29,.118),oak)
   box((13.69,2.751,z+d*.167),(.865,.465,.089),redwood)
   rod((13.69,2.94,z+d*.125),(13.69,2.94,z+d*.249),.062,brass,2)
  a=(12.934,2.885,z)
  b=(16.171,3.07,z)
  rod(a,b,.175,0x4b4439,2,9,.114,cap=True)
  for t,r in ((.046,.183),(.375,.162),(.948,.132)):
   rod(lerp(a,b,t),lerp(a,b,t+.039),r,brass,2,8)
  rod(b,lerp(a,b,1.009),.084,coal,0,8,cap=True)

def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  shade=0x50372c if h<0 else 0x775037
  col=hinoki if part=='deck' else 0x412f24 if part=='sole' else tint(shade,[1,.96,1.07,.90][i%4])
  quad(q,col,1)
 form.shell(panel,far)
 start('01b • Bottom boards and lapped wales')
 # At distance omit the submerged rubbing strakes and hatch bars.
 band(-17,18,.34,.608,ink,13,.024,ends=True)
 band(-17,18,.318,.374,redwood,13,.041,ends=True)
 if far:
  band(-17,18,1.167,1.286,ink,13,.043,ends=True)
 else:
  for h,r,c in [(-.70,.061,lacquer),(.12,.055,ink),(.69,.058,ink),(1.253,.061,ink)]:
   rim(-17,18,h,r,c,13,.029)
  for s in (-1,1):
   path([side(x,-1.68,s,.012) for x in form.stations],.036,tar,0,4)
 path([(form.stem(y)+.013,y,0) for y in form.stem_heights()],.083,ink,0,5)
 loadBeams()
 start('03 • Fore and aft aprons')
 atakeApron(1);atakeApron(-1)
 build_rudder(form,steer,far=far)
 # Blunt reinforced apron with a pair of cheek pieces and a gilt binding.
 for s in (-1,1):
  a,b,c,d=[(x,y,s*z) for x,y,z in [(17.78,1.17,.15),(18.86,2.68,.214),(18.68,2.95,.25),(17.79,2.71,.38)]]
  quad([a,b,c,d],ink,13)
  rod(a,b,.093,redwood,0,6)
  rod(b,c,.098,honey,0,6)
  rod(c,d,.067,ink,0,5)
  rod(d,(17.09,2.697,1.445*s),.067,lacquer,0,5)
 for p,q,col in [(a,b,lacquer),(b,c,honey),(c,d,redwood)]:
  quad([p,q,(*q[:2],-q[2]),(*p[:2],-p[2])],col,13)
 shoulders()
 atakeCastle()

def fittings():
 # The composite shell and pierced shields are generated by wasenShop.
 for ix,s in enumerate((1,-1)):
  start('Ports '+str(ix))
  x=13.65*s
  z=0 if s==1 else -.92
  for d in (-1,1):
   box((x,2.448,z+d*.276),(1.252,.296,.138),lacquer)
   box((x,2.803,z+d*.245),(.987,.566,.112),oak)
   rod((x,3.02,z+d*.159),(x,3.02,z+d*.329),.083,brass,2)
  a=(x-.536*s,2.948,z)
  b=(18.443 if s==1 else -17.935,3.568 if s==1 else 3.464,z)
  rod(a,b,.248,0x4e4738,2,10,.164,cap=True)
  for t,r in [(0,.268),(.12,.257),(.201,.254),(.54,.232),(.929,.189),(.988,.203)]:
   if not far or t==.988:rod(lerp(a,b,t),lerp(a,b,t+.017),r,brass,2,9)
  rod(b,lerp(a,b,1.012),.121,coal,0,10,cap=True)
 start('Ports 2')
 rod((17.58,1.178,0),(19.21,1.54,0),.214,iron,2,7,.126)
 rod((19.10,1.516,0),(19.94,1.621,0),.16,brass,2,7,.012,cap=True)

for module in ('atake_castle.py','atake_rig.py'):
 exec(compile((root/module).read_text(),str(root/module),'exec'))
