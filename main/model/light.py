"""05 · Light galleon. Built with the caravel yard's common primitives.
Coordinates are model stations, x toward the bow. The hull proper and
the attachment surfaces share an independent loft at both distances.
"""
form=Form('light')
side,depth=form.side,form.sheer
breakX,poop=-8.,5.65
foreX,foreDeck=10.7,4.52
navy=0x123958
aqua=0x3C8893
bone=0xF2DBA4
gilt=0xD79E44
rail=0x492E21

def level(x):
 return depth(x)+(poop if x<breakX else foreDeck if x>foreX else form.deck)

def quarter_lights():
 # Short, square gallery stepped out on brackets behind the rudderpost.
 y=level(-17)
 box((-17.22,y-.94,0),(.56,1.62,4.48),navy,13)
 for h,r,c in [(-1.74,.135,rail),(-1.60,.07,gilt),(-.40,.085,gilt),(-.09,.19,rail),(.04,.065,bone)]:
  box((-17.27,y+h,0),(.72,r,4.66),c,13)
 for z in [-1.75,-.89,0,.89,1.75]:
  box((-17.54,y-1.01,z),(.104,.92,.74),gilt,13)
  box((-17.60,y-1.01,z),(.058,.78,.618),0x214753,13)
  if not far:
   box((-17.642,y-1.01,z),(.039,.80,.048),oak)
   box((-17.642,y-.98,z),(.039,.045,.64),oak)
  # No central bracket in the stock's working path.
  if abs(z)>.2:rod((-17.43,y-1.74,z),(-16.82,y-2.54,z),.098,oak,0,5,.158)
 for s in (-1,1):
  for h,r,c in [(0,.098,oak),(.76,.081,rail),(.83,.043,gilt)]:
   rod((-17.40,y+h,2.13*s),(-17,y+h,2.13*s),r,c,13,5)
  x,z=-17.4,s*1.87
  rod((x,y,z),(x,y+1.23,z),.075,rail,0,6)
  rod((x,y+1.10,z),(x,y+1.18,z),.203,brass,13,7,.171,cap=True)
  rod((x,y+1.18,z),(x,y+1.52,z),.151,0xe2ad5d,13,7,.196)
  rod((x,y+1.52,z),(x,y+1.82,z),.243,gilt,13,7,.029,cap=True)
 for i in range(9):
  z=2.14*(i*.25-1.)
  rod((-17.4,y,z),(-17.4,y+.76,z),.061,oak,0,5)
 for dy,r,c in [(.78,.09,rail),(.84,.042,gilt)]:
  rod((-17.4,y+dy,-2.15),(-17.4,y+dy,2.15),r,c,13,6)

def balustrade(a,b,h):
 # The long indigo upper strake carries interlocking light and dark
 # chevrons, larger at the castles to keep their value at fleet scale.
 band(a,b,h-.53,h-.06,navy,13,.066)
 rim(a,b,h-.51,.042,gilt,13,.099)
 rim(a,b,h-.065,.108,rail)
 for s in (-1,1):
  def at(x,y,d=0):return add(side(x,h,s,d),(0,y,0))
  n=max(2,round((b-a)/1.19))
  pos=[a+(b-a)*k/n for k in range(n+1)]
  for i,x in enumerate(pos):
   if far and i%2 and i<n:continue
   rod(at(x,0),at(x,.87),.072,oak,0,4)
   if not far:rod(at(x,.76),at(x,.9),.08,gilt,13,5)
  for y,r,c in [(.42,.036,oak),(.81,.076,rail),(.875,.038,bone)]:
   if far and y!=.81:continue
   path([at(x,y) for x in xs(a,b)],r,c,13 if c==bone else 0,5)
  for u,v in zip(pos,pos[1:]):
   def ornament(x,y):return at(u+(v-u)*x,y,.119)
   if h!=form.deck:
    quad([ornament(0,-.14),ornament(.5,-.405),ornament(1,-.14),ornament(.5,-.295)],bone,13)
    tri([ornament(.33,-.14),ornament(.67,-.14),ornament(.5,-.245)],gilt,13)
   else:
    quad([ornament(.03,-.41),ornament(.42,-.17),ornament(.91,-.17),ornament(.52,-.41)],aqua,13)

def beakhead():
 # Swept knee and thin head rails project well forward of the waterline.
 ys=form.stem_heights()
 path([(form.stem(y),y,0)for y in ys],.155,rail,0,8)
 rod((form.stern(form.heel_y),form.heel_y,0),(form.stem(ys[0]),ys[0],0),.11,rail,0,6)
 heel=(15.77,level(15.77)+.14,0)
 tip=(24.34,8.21,0)
 rod(heel,tip,.248,wood,0,9,.117,cap=True)
 for t in (.21,.28,.46,.73,.92):
  rod(lerp(heel,tip,t),lerp(heel,tip,t+.024),.30-.132*t,tar,0,7)
 for s in (-1,1):
  # A swept head rail on each cheek. Centreline clear for optional ram.
  lower=[side(17.2,1.20,s,.054),(18.4,2.79,s*.43),(20.14,4.51,s*.31),(21.43,6.49,s*.19)]
  upper=[side(15.55,4.10,s,.076),(18.46,4.86,s*1.27),(20.26,5.51,s*.78),lower[-1]]
  path(lower,.111,oak,0,6);path(upper,.105,gilt,13,6)
  for i in (1,2):
   rod(lower[i],upper[i],.079,rail,0,5)
  path([lerp(u,v,.35) for u,v in zip(lower,upper)],.058,bone,13,4)
  line((form.stem(.97),.97,.12*s),tip,.038,hemp)
  # Catheads and flukes remain outboard of the forward watch.
  p=side(12.89,foreDeck,s,.51)
  rod(add(p,(0,.36,-s*.77)),add(p,(0,.36,s*.22)),.138,rail,0,6,cap=True)
  line(add(p,(0,.45,0)),add(p,(0,-.38,0)),.072,tar)
  rod(add(p,(0,.30,0)),add(p,(-.58,-1.95,0)),.084,iron,2,6)
  rod(add(p,(-.79,-.29,0)),add(p,(.47,-.5,0)),.122,oak,0,5)
  path([add(p,v) for v in [(-1.27,-1.26,0),(-1.07,-1.78,0),(-.58,-1.95,0),(-.14,-1.8,0),(.08,-1.36,0)]],.101,iron,2,5)
 # A gilded swept fin on the knee.
 rod((20.79,5.84,0),(21.52,6.75,0),.258,gilt,13,7,.149,cap=True)
 rod((21.48,6.68,0),(21.89,6.68,0),.188,bone,13,7,.036,cap=True)

def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  plankTint=0x8e5331 if h>=0 else 0x68402e
  quad(q,wood if part=='deck' else tint(plankTint,[1,.93,1.035,.89,.97][i%5]),1)
 form.shell(panel,far)
 start('01b • Upper works')
 for a,b,h in [(-17,breakX,poop),(foreX,18,foreDeck)]:
  band(a,b,form.deck,h,oak,ends=True)
  plank(a,b,h)
 start('02 • waterlines and carved gallery')
 for h,r,col in [(.035,.106,tar),(1.19,.134,rail),(1.39,.041,gilt),(1.72,.102,rail),(1.83,.036,bone)]:
  rim(-17,18,h,r,col,13 if col in (bone,gilt) else 0)
 band(-17,18,1.38,1.71,navy,13,.049)
 for a,b,h in [(-17,breakX,poop),(breakX,foreX,form.deck),(foreX,18,foreDeck)]:
  balustrade(a,b,h)
 for s in (-1,1):
  for x in (-16.34,-14.85,-13.24,-11.78,-10.,-8.8,-6.02,-4.94,-2.2,.38,2.34,5.22,8.91,10.37,13.54,15.38):
   path([side(x,h,s,.065) for h in (.17,.89,1.47,2.3,3.04)],.057,rail,0,4)
  for x in (-16.24,-15.09,-13.94,-12.79):
   for w,h,c,d in [(.512,.431,rail,.061),(.466,.392,gilt,.102),(.391,.318,0x214753,.143)]:
    quad([side(x+u,4.40+v,s,d)for u,v in [(-w,-h),(-w,h),(w,h),(w,-h)]],c,13)
   if not far:
    for off in (-.113,.113):
     rod(side(x+off,4.078,s,.172),side(x+off,4.718,s,.172),.026,oak,0,4)
  for h,c in ((3.87,gilt),(4.91,bone)):
   rimPath=[side(x,h,s,.16) for x in [-17,-16,-15,-14,-13,-12.15]]
   path(rimPath,.061,c,13,5)
  for x in [-11.22,-9.44]:
   p=side(x,4.40,s,.096)
   rod(p,add(p,(0,0,.124*s)),.238,gilt,13,8,cap=True)
   rod(add(p,(0,0,.124*s)),add(p,(0,0,.14*s)),.166,0x263236,13,8,cap=True)
  path([side(x,y,s,.105) for x,y in [(-8.14,5.6),(-7.87,4.96),(-7.37,4.31),(-6.47,3.64)]],.1,rail,0,5)
 quarter_lights()
 build_rudder(form,steer,far=far)
 beakhead()

def fittings():
 start('07 • service platforms and weather deck')
 def companion(a,b,z,h,n):
  for i in range(n):
   t=(i+.5)/n
   x=a+(b-a)*t
   box((x,depth(x)+h+(form.deck-h)*t,z),(abs(a-b)/n+.038,.147,1.13),wood,1)
  for s in [-1,1]:
   upper=(a,h+depth(a),z+s*.56);lower=(b,form.deck+depth(b),z+s*.56)
   for p in (upper,lower):rod(p,add(p,(0,.78,0)),.061,rail)
   rod(add(lower,(0,.78,0)),add(upper,(0,.78,0)),.062,gilt,13,5)
 companion(breakX,-5.94,0.,poop,7)
 companion(foreX,9.42,1.37,foreDeck,4)
 for x in (-4.7,3.,6.8):
  y=level(x)
  box((x,y+.118,0),(2.16,.236,1.92),rail,1)
  n=5 if far else 10
  for i in range(n):box((x-.93+1.86*i/(n-1),y+.25,0),(.085,.069,1.77),wood)
  for s in [-1,1]:box((x,y+.249,.904*s),(2.19,.113,.118),brass,13)
 for x,z in ((-13.11,1.49),(-6.78,-2.61),(-6.26,2.64),(4.70,2.48),(5.71,2.60),(.44,-2.87)):
  p=(x,level(x),z)
  for y,r,R in [(0,.332,.412),(.54,.412,.332)]:rod(add(p,(0,y,0)),add(p,(0,y+.54,0)),r,wood,1,8,R,cap=True)
  if not far:
   for h,r in [(.19,.393),(.55,.441),(.935,.381)]:rod(add(p,(0,h,0)),add(p,(0,h+.05,0)),r,iron,2,8)
 box((-14.26,level(-14.26)+.07,0),(.31,.15,.38),oak)
 # Handline for the two forecastle lookouts.
 for x in (11.15,14.62):
  rod((x,level(x),-1.59),(x,level(x)+1.16,-1.59),.068,rail,0,6)
  rod((x,level(x)+1.03,-1.59),(x,level(x)+1.14,-1.59),.084,brass,13,6)
 path([(x,level(x)+1.075,-1.59) for x in [11.15+.43375*i for i in range(9)]],.044,hemp,0,5)
 for s in [-1,1]:
  box((15.09,level(15.09)+.36,s*.67),(.24,.72,.185),rail)
 rod((15.09,level(15.09)+.63,-.93),(15.09,level(15.09)+.63,.93),.183,wood,0,8,cap=True)
 for layer,lo,hi,n in [(1,-1.29,1.34,8),(2,1.34,3.05,5)]:
  start('Armor '+str(layer))
  def belt(h):
   edge=[side(x,h,-1,.126)for x in range(-17,19)]
   bow=edge[-1];stern=edge[0]
   edge.append((bow[0]+.196,bow[1],0))
   edge.extend(side(x,h,1,.126)for x in range(18,-18,-1))
   for u in [.66,.33,0,-.33,-.66]:
    edge.append((stern[0]-.154*(1-u**4),stern[1],-stern[2]*u))
   return edge+[edge[0]]
  for j in range(n):
   a=belt(lo+(hi-lo)*j/n);b=belt(lo+(hi-lo)*(j+1)/n)
   for i in range(len(a)-1):
    quad([a[i],a[i+1],b[i+1],b[i]],tint(0x4a5760,.91+.031*((i*2+j)%7)),9)
   if not far and (j==0 or j==n-1):path(a if not j else b,.046,iron,2,4)
 for idx,dx in enumerate([1,-1]):
  start('Ports '+str(idx))
  x=16.12 if dx==1 else -15.81
  z=.65 if dx==1 else -.86
  y=level(x)
  box((x,y+.37,z),(1.23,.65,.54),oak)
  for s in (-1,1):
   box((x,y+.893,z+s*.21),(.916,.57,.112),umber)
   rod((x,y+1.117,z+s*.145),(x,y+1.117,z+s*.29),.103,brass,2,6)
  a=(x-.57*dx,y+1.16,z)
  b=(x+dx*(3.48 if dx==1 else 2.63),y+1.75,z)
  rod(a,b,.214,iron,2,9,.144,cap=True)
  rod(lerp(a,b,.934),b,.177,brass,2,9,.163)
  rod(b,lerp(a,b,1.012),.107,coal,0,9,cap=True)
 start('Ports 2')
 tip=side(18,.5,1)
 rod((tip[0]-.4,tip[1],0),(19.28,tip[1]+.17,0),.331,oak,0,8,.16)
 rod((18.96,tip[1]+.146,0),(20.32,tip[1]+.228,0),.239,iron,2,8,.016,cap=True)
