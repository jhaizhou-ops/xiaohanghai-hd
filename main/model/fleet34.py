"""Family-specific visual rebuilds, running inside the indexed loft exporter.
The catalogue supplies room and mast count. This file never changes the
sealed pressure surface, consumes a cargo compartment or grants a fitting."""
import numpy as np
from loft import slice_mesh
S34=(-1,1)
types34={0:'cog',1:'latina',2:'redonda',3:'nao',4:'carrack',7:'fluyt',8:'pinas',9:'sloop',10:'ketch',11:'brigantine',12:'brig',13:'corvette',16:'schooner',17:'barquentine',18:'barque',19:'ship',20:'galiot',21:'galley',22:'real',23:'galleass'}
_code=next(i for i,name in types34.items() if name==prefix)
sweeper=20<=_code<=23
iber34=1<=_code<=4
# timber, waist, moulding, contrasting paint, main plates per strake,
# principal structural detail. Colours are artistic choices, not heraldry.
looks34={
 0:(0x845537,0x4f3622,0xc89e54,0x78271c,10,'clinker'),
 1:(0xa46738,0x79251c,0xe0bd79,0x29504e,13,'lateen'),
 2:(0x975632,0x164757,0xffc974,0xf2dbab,14,'redonda'),
 3:(0x884d32,0x963527,0xe2a458,0x273c3f,14,'nao'),
 4:(0x754025,0x74221b,0xdeaf56,0x1c3947,16,'castle'),
 7:(0xa16a3e,0x185451,0xdeba6c,0x83331b,13,'pear'),
 8:(0x77432a,0x162b42,0xe7b958,0x862b19,17,'pinas'),
 9:(0x9b653c,0x153544,0xe4c593,0x654431,14,'cutter'),
 10:(0x83512d,0x21554c,0xddbc74,0x662d19,13,'ketch'),
 11:(0x8b5538,0x8e3924,0xeaaf58,0x273745,16,'hybrid'),
 12:(0x734733,0x1b384c,0xd9b06a,0xe0c493,17,'brig'),
 13:(0x664125,0x192831,0xe2b462,0x842e20,19,'escort'),
 16:(0x6f4831,0x153e39,0xe8ce99,0x4c2319,16,'foreaft'),
 17:(0x794324,0x842828,0xe3b375,0x273032,15,'forecourse'),
 18:(0x74492e,0x263b52,0xc29a55,0xe3d8b2,14,'barque'),
 19:(0x73482a,0x202425,0xdbad5a,0xa53b23,18,'ship'),
 20:(0x945530,0x1f5a49,0xddb566,0x7a241b,13,'galiot'),
 21:(0x744729,0x164859,0xe6b158,0x9a241a,15,'galley'),
 22:(0x713622,0x9b2318,0xe3ae45,0x1c354e,17,'royal'),
 23:(0x62341f,0x2a3641,0xcfa044,0x891a1c,17,'galleass')}
door34,frameTint,fillet,accent34,divisions,style34=looks34[_code]
wash=0x44484a
umber34=0x382319
tar34=0x211b16
lead34=0x35373a
copper34=0xb38144
tan34=0xbb9158
paper34=0xe5cda4
if sweeper:
 # Rails and moving sweeps live outboard of the waterway. Flat timber
 # returns are cut at both ends, outside the last occupied bench.
 x34,h34,flatBeam,apronBase,apronTop={
 20:(11.65,1.147,2.384,9.45,1.6),
 21:(12.654,1.147,2.404,10.70,1.6),
 22:(13.247,1.332,2.485,11.35,1.85),
 23:(12.775,1.745,3.298,10.65,2.32)}[_code]
 centers34=[(x34,h34),(-x34,h34)]
elif iber34:
 centers34={1:[(6.0,1.55),(-6.,1.55)],2:[(5.86,1.62),(-5.86,1.62)],
            3:[(7.,2.34),(-7.,2.34),(3.41,2.34),(-3.41,2.34)],
            4:[(7.428571,1.53),(-7.428571,1.53),(3.714286,3.61),(-7.428571,3.61)]}[_code]
else:centers34=_ship['guns']
pitch34=1.23 if _code==4 else 1.06 if sweeper else 1.10
banks34=[[(x+a,h)for a in (-pitch34,0,pitch34)]for x,h in centers34]
h34=centers34[0][1]
if not sweeper:
 bottom34=max(-1.72,form.heel_y*.432)
 crown34=form.deck-.409
 steps34=[bottom34,-.208,h34-.543,h34+.513,crown34]
 if crown34-h34<.61:steps34.pop(-2)
 if h34>1.68:steps34.insert(2,.417)
 if _code==4:steps34=[bottom34,-.71,.131,.926,2.122,3.037,crown34]
 steps34=[v for i,v in enumerate(steps34) if not i or v-steps34[i-1]>.11]
else:
 bottom34=-.76 if _code!=23 else -1.18
 crown34=form.deck-.102
 steps34=[bottom34,-.02,.406,crown34]
armourSpec={'forged':{'courses':steps34,'sheets':[[.056,.084,.197],[.187,.215,.352]]}}
def rimArmor():collars29()
def bar34(p,q,w,c,m=0,n=5):rod(p,q,w,c,m,n,cap=True)
def peg34(p,s,r=.049):
 rod(p,add(p,(0,0,s*.039)),r,copper34,2,6,.64*r,cap=True)
def curve(pts,r,col,mat=13,n=10):
 def sample(t):
  a=pts
  while len(a)>1:a=[lerp(x,y,t)for x,y in zip(a,a[1:])]
  return a[0]
 path([sample(i/n)for i in range(n+1)],r,col,mat,4)
def gun34(a,b,r,seat=None):
 """Bored, ringed iron deck piece, preserving the model's original aim."""
 axis=norm(sub(b,a));v=norm(cross(axis,(0,1,0)));up=norm(cross(v,axis))
 def P(t,d,u):return add(lerp(a,b,t),add(mul(v,r*d*cos(u)),mul(up,r*d*sin(u))))
 n=8 if far else 14
 prof=[(0,.44),(.038,.924),(.12,1.05),(.149,1.05),(.165,.941),(.385,.861),(.401,.973),(.436,.966),(.451,.789),(.78,.648),(.837,.703),(.93,.704),(.951,.832),(.991,.842),(1,.622),(1,.441),(.965,.431),(.835,.424)]
 for j,((t,d),(u,e)) in enumerate(zip(prof,prof[1:])):
  col=0x130f0c if j>=15 else copper34 if j in (2,6,12) else 0x393636
  for k in range(n):
   A=2*pi*k/n;B=A+2*pi/n
   quad([P(t,d,A),P(t,d,B),P(u,e,B),P(u,e,A)],col,2)
 for t,d in (prof[0],prof[-1]):
  for k in range(n):tri([P(t,0,0),P(t,d,2*pi*k/n),P(t,d,2*pi*(k+1)/n)],0x14100c,0)
 if seat:
  p=lerp(a,b,.201);q=(p[0],seat[1],p[2])
  for t in [-1,1]:
   L=(0,0,t*r*1.21)
   bar34(add(q,L),add(p,L),r*.492,lead34,2,6)
   bar34(add(add(q,L),(-.475,.034,0)),add(add(q,L),(.476,.034,0)),.064,lead34,2,6)
  bar34(add(p,(0,0,-.365)),add(p,(0,0,.365)),.097,copper34,2,8)
  rod(add(q,(0,-.044,0)),add(p,(0,-r*.91,0)),.336,lead34,2,8,.233,cap=True)
  bar34(q,add(q,(0,.071,0)),.363,copper34,2,8)
def tray34(x,h,s,pos):
 # Galley recesses are shallow so the end gunners retain the central path.
 for k in (-1,1):
  box(pos(k*.461,0,-.864),(.055,.882,.988),umber34)
  box(pos(0,k*.418,-.864),(.976,.074,.996),umber34)
  bar34(pos(k*.269,-.28,-.366),pos(k*.269,-.28,-1.24),.106,door34)
 box(pos(0,0,-1.351),(.978,.914,.046),tar34)
def bindFleet(stage,back,D,rail,cramp,P,rivet,sideSign):
 # Wale and cramps are measured relative to the sill of each local battery.
 top=h34-.523
 if sweeper:top=crown34-.061
 trim=frameTint
 if sideSign is None:
  rail(top-.154,top-.012,back,D+.087,trim)
  rail(top-.083,top-.016,D+.071,D+.121,fillet,2)
  rail(crown34-.039,crown34+.069,back,D+.065,umber34,0)
  if not sweeper:rail(crown34-.078,crown34-.022,D-.022,D+.079,fillet,2)
  if stage==2:
   y=top*.495
   rail(y-.111,y+.063,D-.048,D+.138,tar34,0)
   rail(y-.061,y+.019,D+.093,D+.165,accent34)
   rail(y+.017,y+.076,D+.081,D+.159,copper34,2)
   if _code==4:rail(2.581,2.774,D-.091,D+.131,frameTint)
   if not sweeper:rail(.023,.118,back,D+.065,lead34,2)
  return
 if stage!=2:return
 n=11 if style34 in ('clinker','pear','lateen','galiot') else 15 if style34 in ('castle','escort','royal','ship','galleass') else 13
 for i in range(n):
  x=-15.25+30.5*i/(n-1)
  if sweeper and abs(x)>apronBase-.14:continue
  y=top*.495
  if top>.98:cramp(x,.072,.147,top-.138,D+.068)
  else:bar34(P(x,.061,D+.072),P(x,top-.101,D+.072),.081,lead34,2,4)
  for k in S34:rivet(x+.083*k,y,D+.165,.046)
def dress34():
 shell29()
 if sweeper:galleyDress()
 else:sailDress()
exec(compile((root/('arsenal34.py' if sweeper else 'merchant34.py')).read_text(),'wardrobe34','exec'))

# Small-profile fittings shared across the fleet. They are attached to
# the local rails and exposed beams, never to a fixed world position.
def coil34(x,y,z,r):
 if far:return
 for j in range(4):
  w=r*(.49+.156*j)
  path([(x+w*cos(i*pi/8),y+.032+j*.006,z+w*sin(i*pi/8))for i in range(17)],.025,tan34,0,4)
def badge34(p,s,r,c,petals=6):
 def at(t,w,d):return add(p,(w*r*cos(t),w*r*sin(t),s*d))
 n=8 if far else 14
 rod(p,at(0,0,.052),r,fillet,2,n,r*.95,cap=True)
 rod(at(0,0,.05),at(0,0,.075),r*.844,c,13,n,cap=True)
 for j in range(petals):
  t=j*2*pi/petals
  quad([at(t-.236,.299,.08),at(t,.751,.081),at(t+.236,.299,.08),at(t,.081,.084)],fillet,13)
 peg34(at(0,0,.084),s,r*.19)
def striped34(x0,x1,y0,y1,w0,w1,bow,col,alt,n,drop):
 def R(u,v):
  y=y0+u*(y1-y0)+bow*(1-v*v)-.082*sin(u*pi*3)**2
  return x0+(x1-x0)*u,y,v*(w0+(w1-w0)*u)
 for i in range(n):
  a=i/n;b=(i+1)/n
  tone=tint(col if i%4 else alt,.948+.025*(i%3))
  for j in range(8):
   l=j/4-1;h=(j+1)/4-1
   quad([R(a,l),R(b,l),R(b,h),R(a,h)],tone,13)
  for s in S34:
   A=R(a,s);B=R(b,s)
   C=add(A,(0,-drop,0));D=add(B,(0,-drop,0))
   quad([A,B,D,C],tone,13)
   tri([C,add(lerp(C,D,.5),(0,-.107,0)),D],tone,13)
   bar34(C,D,.032,fillet,13)
   bar34(A,B,.049,umber34)
 for j in range(4):
  path([R(j/3,k/6) for k in range(-6,7)],.041,fillet if j in (0,3) else umber34,13,5)
def finial34(p,sc=1.):
 for a,b,r,R,c in [(0,.081,.128,.106,tar34),(.081,.24,.073,.068,copper34),(.24,.36,.069,.125,fillet),(.36,.536,.125,.021,fillet)]:
  rod(add(p,(0,a*sc,0)),add(p,(0,b*sc,0)),r*sc,c,2,6,R*sc,cap=True)
def tackle34(a,b):
 for p in (a,b):
  rod(add(p,(0,0,-.068)),add(p,(0,0,.068)),.145,umber34,0,8,.14,cap=True)
  for s in S34:peg34(add(p,(0,0,s*.068)),s,.034)
 for dx in (-.087,.00,.087):
  bar34(add(a,(dx,0,0)),add(b,(dx,0,0)),.025,tan34,0,4)
