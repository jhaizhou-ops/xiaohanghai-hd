"""Independent three-masted lateen caravel. Units match the navigation waterline.

High and fleet LODs share all rigging axes, sail corners and hull stations.
Joint and UV interpretation lives in ../caravel.inc. No atlas dependency.
"""
from pathlib import Path
from array import array
import json, struct
from math import pi, cos, sin, sqrt
root=Path(__file__).resolve().parent
import sys
sys.path.insert(0,str(root))
from loft import Form
from atlas41 import NEW
from roll import roll_faces
from steering import build_rudder
variant=next((name for name in ('redonda','nao','light','carrack','junk','coaster','trader','galley','galiot','real','galleass','seki','atake','tekko','sue')+tuple(NEW) if name in sys.argv),None)
iberian='--iberia' in sys.argv
if iberian:variant=next(k for k in ['light','galleon']if k in sys.argv)
fleetHull=variant in ('galiot', 'galley', 'real', 'galleass', 'redonda', 'nao', 'carrack', 'cog', 'fluyt', 'pinas', 'sloop', 'ketch', 'brigantine', 'brig', 'corvette', 'schooner', 'barquentine', 'barque', 'ship') or 'latina' in sys.argv
lateenHull=variant in ('dhow','sambuk','xebec')
wasenHull=variant in ('seki','atake','sue','tekko')
east=variant in ('junk','coaster','trader')
triple=variant in ('light','carrack')
twin=bool(variant) or 'latina' in sys.argv
form=Form('caravel')
pack=struct.Struct('<3fI2f')
X=(1,0,0);Y=(0,1,0);Z=(0,0,1)
oak=0x71412b; chestnut=0x955e39; umber=0x432618; tar=0x271b17
wood=0xb38352; cedar=0x693525; gold=0xdcad65; brass=0xa17943
teal=0x16554c; green=0x286e63; red=0x8c3926; iron=0x40494a; cream=0xece0bf
hemp=0x59412b; coal=0x292422
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def mul(a,n):return tuple(x*n for x in a)
def lerp(a,b,t):return add(a,mul(sub(b,a),t))
def cross(a,b):return a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]
def norm(a):return mul(a,1/max(1e-9,sqrt(sum(x*x for x in a))))
def tint(c,k):return sum(min(255,int(((c>>i)&255)*k))<<i for i in [0,8,16])
def start(name):
 global buf
 buf=bytearray()
 parts[name if name.startswith(('Ports ','Armor ','Battery ')) else 'Caravel '+name]=buf
fixture=None
def put(p,c,m,j,t):
 if fixture is not None:j,t=12,fixture
 buf.extend(pack.pack(*p,(j<<28)|(m<<24)|c,*t))
def tri(q,c,m=0,j=0,uv=((0,0),(1,0),(1,1))):
 for a,t in zip(q,uv):put(a,c,m,j,t)
def quad(q,c,m=0,j=0,uv=((0,0),(1,0),(1,1),(0,1))):
 for k in (0,1,2,2,3,0):put(q[k],c,m,j,uv[k])
def box(p,size,c,m=0,j=0):
 u,v,w=[mul(a,r*.5) for a,r in zip((X,Y,Z),size)]
 for x,y,z in [(u,v,w),(w,u,v),(v,w,u)]:
  for s in [-1,1]:
   q=add(p,mul(z,s))
   quad([sub(sub(q,x),y),add(sub(q,y),x),add(add(q,x),y),add(sub(q,x),y)],c,m,j)
def rod(a,b,r,c,m=0,n=6,R=None,j=0,uv=None,cap=False):
 if R is None:R=r
 if far:n=min(n,4)
 axis=norm(sub(b,a));d=norm(cross(axis,Z if abs(axis[2])<.85 else X));e=cross(axis,d)
 for k in range(n+1):
  z=add(mul(d,cos(2*pi*k/n)),mul(e,sin(2*pi*k/n)))
  q,t=add(a,mul(z,r)),add(b,mul(z,R))
  if k:
   quad([p,q,t,v],c,m,j,(uv[0],uv[0],uv[1],uv[1]) if uv else ((0,0),(1,0),(1,1),(0,1)))
   if cap:
    if uv is not None and east:
     # A bamboo cap is pinned to the same rib as the end of its sleeve.
     tri([p,q,a],c,m,j,(uv[0],)*3);tri([t,v,b],c,m,j,(uv[1],)*3)
    else:tri([p,q,a],c,m,j);tri([t,v,b],c,m,j)
  p,v=q,t
def line(a,b,r=.038,c=hemp,n=1,j=0,pin=0):
 for k in range(n):
  t=k/n;u=(k+1)/n
  rod(lerp(a,b,t),lerp(a,b,u),r,c,3,3,j=j,uv=((t,pin),(u,pin)))
def path(q,r,c,m=0,n=5):
 for a,b in zip(q,q[1:]):rod(a,b,r,c,m,n)
depth=form.sheer
def level(x):return depth(x)+(5.55 if x<-8 else form.deck)
side=form.side
def steer(a,b,c,col,mat,moving):tri((a,b,c),col,mat,7 if moving else 0)
def xs(a,b):return [a]+[i for i in [-16,-15,-14,-13,-12,-10,-9,-8,-7,-5,-3,0,2,4,7,10,12,14,15,16,17] if a<i<b]+[b]
def pairs(a,b):
 x=xs(a,b)
 return zip(x,x[1:])
def band(x0,x1,y0,y1,c,m=1,d=0,ends=False):
 for a,b in pairs(x0,x1):
  for s in [-1,1]:
   quad([side(a,y0,s,d),side(b,y0,s,d),side(b,y1,s,d),side(a,y1,s,d)],c,m)
 if ends:
  for x in (x0,x1):quad([side(x,y0,-1),side(x,y0,1),side(x,y1,1),side(x,y1,-1)],c,m)
def plank(a,b,h):
 for x,z in pairs(a,b):quad([side(x,h,-1),side(x,h,1),side(z,h,1),side(z,h,-1)],wood,1)
def rim(a,b,h,r,c,m=0,d=.063):
 for s in [-1,1]:path([side(x,h,s,d) for x in xs(a,b)],r,c,m)
def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  c=wood if part=='deck' else tint(cedar if h<0 else chestnut,[1,.94,1.023,.894][i%4])
  quad(q,c,1)
 form.shell(panel,far)
 start('01b • Upper works')
 band(-17,-8,3.15,5.55,oak,ends=True);plank(-17,-8,5.55)
 for a,b,y in [(-17,-8,5.55),(-8,18,3.15)]:
  rim(a,b,y,.162,umber)
  band(a,b,y-.53,y-.07,teal,13,.066)
  rim(a,b,y-.49,.046,gold,13,.11)
  rim(a,b,y+.065,.050,brass,13,.106)
 for y,r,c in [(.12,.12,tar),(.38,.061,brass),(1.76,.144,umber),(2.10,.059,oak)]:
  rim(-17,18,y,r,c,13 if c==brass else 0)
 band(-17,18,1.84,2.07,red,13,.048)
 for x in [-15.5,-12.2,-9.14,-4.55,-1.86,2.44,5.64,8.8,12.1,14.7]:
  for s in [-1,1]:path([side(x,h,s,.061)for h in [.15,.55,1.02,1.52,2.1,2.56]],.071,oak,0,4)
 start('02 • high quarter and bulwarks')
 for a,b,h in [(-17,-8,5.55),(-8,18,3.15)]:
  for s in (-1,1):
   def at(x,y,d=0):return add(side(x,h,s,d),(0,y,0))
   for j in range(1+int((b-a)/(.8 if not far else 1.9))):
    x=a+(b-a)*j/int((b-a)/(.8 if not far else 1.9))
    rod(at(x,.02),at(x,.92),.076,oak,0,4)
   for y,r,col in [(.46,.044,oak),(.94,.09,teal),(.997,.046,wood)]:
    if far and y<.9:continue
    path([at(x,y)for x in xs(a,b)],r,col,13 if col==teal else 0,4)
   if not far:
    for j in range(int(b-a)):
     x=a+j+.44
     quad([at(x-.22,-.286,.12),at(x,-.437,.12),at(x+.22,-.286,.12),at(x,-.146,.12)],gold,13)
 # Swept brackets at the aft break and triangular waist below the tiller.
 for s in (-1,1):
  path([side(-8,5.55,s,.054),side(-7.67,4.81,s,.04),side(-6.98,3.72,s,.074),side(-6.03,3.16,s,.084)],.135,umber)
  for j in range(5):
   x=-16.18+1.71*j
   def port(u,v,d):return side(x+u,4.17+v,s,d)
   for w,h,col,d in [(.581,.53,teal,.08),(.477,.436,brass,.141),(.411,.371,0x214753,.17)]:
    quad([port(-w,-h,d),port(-w,h,d),port(w,h,d),port(w,-h,d)],col,13)
   if not far:
    for u in [-.15,.15]:rod(port(u,-.37,.194),port(u,.37,.194),.035,wood,0,4)
    rod(port(-.42,.056,.19),port(.42,.056,.19),.043,wood,0,4)
   path([port(-.65,.56,.105),port(.0,.79,.147),port(.65,.56,.105)],.07,gold,13)
 deck=level(-17)
 box((-17.06,deck-1.37,0),(.38,2.35,4.08),teal,13)
 for y in [-2.55,-2.34,-.47,-.19,.81]:
  box((-17.25,deck+y,0),(.35,.133,4.61),brass if y in (-2.34,-.47) else umber,13 if y in (-2.34,-.47) else 0)
 for k in range(-3,4):
  z=k*.588
  box((-17.4,deck-1.39,z),(.19,1.334,.544),brass,13)
  box((-17.51,deck-1.39,z),(.075,1.114,.425),0x214753,13)
  if not far:box((-17.58,deck-1.39,z),(.041,.069,.474),wood)
  rod((-17.13,deck,z),(-17.13,deck+.83,z),.069,oak,0,4)
 for s in (-1,1):
  a=(-17.1,deck+.87,s*1.83)
  rod(a,add(a,(0,.64,0)),.172,0xffc875,13,6,.25)
  rod(add(a,(0,.64,0)),add(a,(0,.99,0)),.31,brass,13,6,.045,cap=True)
 build_rudder(form,steer,far=far)
 stem=[(form.stem(y),y,0) for y in form.stem_heights()]
 path(stem,.174,oak,0,8)
 path([stem[-1],(18.47,4.88,0),(19.9,5.66,0)],.197,oak)
 rod((form.stern(form.heel_y),form.heel_y,0),stem[0],.142,oak,0,6)
 rod((13.4,3.76,0),(23.47,6.83,0),.235,wood,0,9,.128,cap=True)
 for s in (-1,1):
  line((form.stem(1.28),1.28,s*.111),(23.37,6.78,0),.056)
  p=side(12.8,3.15,s,.63)
  rod(add(p,(0,.47,-s*1.98)),add(p,(0,.47,s*.18)),.19,umber,0,4,cap=True)
  rod(add(p,(0,.45,0)),add(p,(-.53,-2.36,0)),.104,iron,2,6)
  rod(add(p,(-.94,-.43,0)),add(p,(.76,-.64,0)),.14,oak,0,4)
  path([add(p,q) for q in [(-1.36,-1.67,0),(-1.06,-2.13,0),(-.53,-2.36,0),(.01,-2.23,0),(.44,-1.68,0)]],.098,iron,2)

# Lateen yard ends A/B and pulled-down clew C in the resting rig basis.
rigs=[(11.7,23.1,(19.8,6.1,.68),(6.55,26.8,.68),(6.65,6.75,.68)),
      (-.45,30.74,(5.85,6.8,.74),(-6.70,33.5,.74),(-8.35,8.72,.74)),
      (-13.28,18.,(-9.15,9.25,.6),(-19.8,23.1,.6),(-21.8,11.20,.6))]
def flag(top,main):
 length=4.76 if main else 3.05
 height=1.68 if main else 1.16
 n=8 if far else 19
 def point(u,v):return add(top,(-length*u,-height*v,0))
 rows=18 if variant=='galleass' and not main else 4
 for j in range(rows):
  for i in range(n):
   uv=[(i/n,j/rows),((i+1)/n,j/rows),((i+1)/n,(j+1)/rows),(i/n,(j+1)/rows)]
   quad([point(*p) for p in uv],cream,7 if main else 8,8,uv)

def rigging():
 start('03 • rig and guard ropes')
 for idx,(x,h,a,b,c) in enumerate(rigs):
  if variant and idx!=1:
   if not idx:squareMast()
   continue
  base=level(x)
  step=max(1,int((h-base)/2))
  w=.30 if idx==1 else .236
  for k in range(step):
   rod((x,base+(h-base)*k/step,0),(x,base+(h-base)*(k+1)/step,0),w*(1-.61*k/step),wood,0,10,w*(1-.61*(k+1)/step))
  for k in range(2 if far else 9):
   t=k/9
   at=base+(h-base)*t
   rod((x,at,0),(x,at+.241,0),w*(1.-t*.61)+.026,tar,0,8)
  # A yard passes the mast at its own parrel, below the top.
  u=(a[0]-x)/(a[0]-b[0]);y=lerp(a,b,u)[1]
  rod((x,y-.4,0),(x,y+.45,0),.342,oak,0,9)
  rod((x,y-.08,0),(x,y+.08,0),.36,brass,13,9)
  # The standing shrouds run on the mast side of the yard. Keep
  # the moving yard's side free of ratlines for changing tack.
  for sideSign in (-1,):
   bottom=[]
   for i in ([0,3] if far else range(4)):
    xx=x-1.23+.76*i
    p=side(xx,level(xx)-depth(xx),sideSign,.11)
    r=(x,y-.45,.135*sideSign)
    line(p,r,.044,tar,4)
    bottom.append(p)
    if not far:
     q=lerp(p,r,.05)
     rod(sub(q,(0,.117,0)),add(q,(0,.116,0)),.122,oak,0,7,cap=True)
   if not far:
    for k in range(12):
     f=.084+.045*k
     line(lerp(bottom[0],r,f),lerp(bottom[-1],r,f),.022,hemp)
  # Two short purchases below the foot of the canvas return to
  # belaying posts on the other rail, never through the moving cloth.
  for dx in [-.61,.61]:
   if far:continue
   xx=x+dx
   a0=side(xx,level(xx)-depth(xx),1)
   q0=(x,base+1.92,.14)
   line(a0,q0,.041)
   rod(add(a0,(0,-.17,0)),add(a0,(0,.31,0)),.113,oak,0,6,cap=True)
  if idx==(0 if twin else 1):
   rod((x,h-2,0),(x,h-.87,0),.385,oak,0,14,1.16,cap=True)
   for y0 in [h-.95,h-.31]:
    rod((x,y0,0),(x,y0+.134,0),1.18,brass,13,14,cap=True)
   rod((x,h-.86,0),(x,h-.30,0),1.113,teal,13,14,1.15)
   if not far:
    for i in range(12):
     xx=x+1.135*cos(i*pi/6);z=1.135*sin(i*pi/6)
     rod((xx,h-.81,z),(xx,h-.3,z),.057,wood,0,4)
  # The stern rail lies under the mizzen sheet. Move that flag to
  # a masthead staff instead of constraining it against the transom.
  if twin or idx in (1,2):
   main=idx==(0 if twin else 1)
   top=(32.76 if main else 24.65) if twin else (36.18 if main else 23.68)
   if variant:top=b[1]+3.24
   height=1.68 if main else 1.16
   rod((x,h,0),(x,top+.17,0),.109,wood,0,8,.079,cap=True)
   for y0 in [top,top-height]:
    rod((x,y0-.045,0),(x,y0+.045,0),.117,brass,13,8)
   rod((x,top+.12,0),(x,top+.31,0),.127,gold,13,8,.026,cap=True)
   flag((x,top,0),main)
  else:
   rod((x,h,0),(x,h+.22,0),.191,brass,13,8,.099,cap=True)
 if variant:pass
 elif twin:
  line((4.42,24.95,0),(20.52,5.4,0),.055,tar,8)
  line(rigs[0][3],(-11.42,12.92,0),.055,tar,8,4,1)
 else:
  line((11.7,22.87,0),(23.34,6.8,0),.058,tar,8)
  line(rigs[0][3],(-.45,28.48,0),.052,tar,8,4,1)

 # Main, fore and mizzen have different lengths, area and pressure response.
 for i,(x,height,a,b,c) in enumerate(rigs):
  if variant and i!=1:
   squareCanvas(i);continue
  start('0%d • %s'%(4+i,(['Main lateen','Mizzen lateen'] if twin else ['Fore lateen','Main lateen','Mizzen lateen'])[i]))
  j=i+1
  u=(a[0]-x)/(a[0]-b[0])
  anchor=lerp(a,b,u)
  rod((x,anchor[1],0),anchor,.141,tar,0,6,j=j)
  n=9 if far else 22
  for k in range(n):
   t=k/n
   p=lerp(a,b,t-.021);q=lerp(a,b,(k+1)/n-.021)
   rod(p,q,.189-.074*t,oak,0,7,j=j)
   if not far:rod(p,lerp(p,q,.124),.21-.074*t,hemp,0,7,j=j)
  rod(lerp(a,b,.979),lerp(a,b,1.018),.114,oak,0,7,j=j)
  def patch(u,v):return lerp(lerp(a,b,u),c,v)
  n,m=(18,14)if far else(40,29)
  for vertices,tex in roll_faces(patch,n,True,far):quad(vertices,cream,5,j,tex)
  for k in range(n):
   for l in range(m):
    uv=[(k/n,l/m),((k+1)/n,l/m),((k+1)/n,(l+1)/m),(k/n,(l+1)/m)]
    q=[patch(*v)for v in uv]
    if l==m-1:tri(q[:3],cream,5,j,uv[:3])
    else:quad(q,cream,5,j,uv)
  if not far:
   for k in [0,1]:
    for l in range(m):
     u0=(k,l/m);u1=(k,(l+1)/m)
     rod(patch(*u0),patch(*u1),.056,hemp,14,4,j=j,uv=(u0,u1))
  # Tack, peak and sheet. The forward end carries its own attachment key.
  leads=[(0,a,(18.,4.31,0) if i==0 else (9.71,3.71,0) if i==1 else (-6.5,3.74,0)),(1,b,(x,height-.57,0)),(2,c,(2.56,3.84,1.9) if i==0 else (-11.02,6.18,2.48) if i==1 else (-16.86,7.79,1.39))]
  if twin:
   leads=[(0,a,(19.92,5.21,0) if i==0 else (-5.83,3.59,.16)),(1,b,(x,height-.45,0)),(2,c,(-7.76,3.66,1.91) if i==0 else (-16.84,6.52,1.29))]
  if variant:
   leads=[(0,a,(-6.81,level(-6.81)+.43,.16)),(1,b,(x,height-.45,0)),(2,c,(-16.84,level(-16.84)+.75,1.29))]
  if triple:
   leads[0]=(0,a,(-8.45,level(-8.45)+.34,.10))
  for key,corner,anchor in leads:
   line(corner,anchor,.052,hemp,6 if not far else 3,4+i,key)
def fittings():
 start('07 • well deck')
 for i in range(7):
  y=level(-8.01)-i*.373
  box((-7.93+.409*i,y-.096,0),(.48,.194,1.61),wood,1)
 for s in [-1,1]:
  a=(-7.99,level(-8.01),.8*s)
  b=(-5.43,level(-5.43),.8*s)
  for p in (a,b):rod(p,add(p,(0,.81,0)),.061,oak)
  rod(add(a,(0,.81,0)),add(b,(0,.81,0)),.067,oak)
 for x in [5.2,-3.51]:
  box((x,level(x)+.096,0),(2.52,.211,1.92),umber,1)
  if not far:
   for k in range(13):box((x-.94+.16*k,level(x)+.21,0),(.068,.063,1.69),wood)
 for x in (7.77,-2.45,-5.42,-10.43):
  for sideSign in [-1,1]:
   p=(x,level(x),sideSign*(2.61 if x>0 or x<-8 else 2.91))
   for y,r,R in [(0,.43,.51),(.64,.51,.418)]:rod(add(p,(0,y,0)),add(p,(0,y+.64,0)),r,chestnut,1,9,R,cap=True)
   for h,r in ((.172,.47),(.652,.53),(1.118,.458)):rod(add(p,(0,h,0)),add(p,(0,h+.071,0)),r,iron,2,9)
 # The well leaves a clear longitudinal path between cargo and capstan.
 p=(1.76,level(1.76),0)
 for h,r,R,d,col in [(0,.59,.37,.25,oak),(.24,.36,.37,.75,chestnut),(.95,.49,.49,.157,brass),(1.105,.52,.423,.123,oak)]:
  rod(add(p,(0,h,0)),add(p,(0,h+d,0)),r,col,0,10,R,cap=True)
 for a in [0,pi/3,2*pi/3]:
  d=(cos(a),0,sin(a))
  rod(add(p,add(mul(d,-1.34),(0,.86,0))),add(p,add(mul(d,1.34),(0,.86,0))),.058,wood,0,5)
 # Crated stores secured with strops. Both centres remain clear of the ladder.
 for x,z in [(4.9,-2.55),(5.32,2.54),(-3.72,-2.34),(-11.26,1.47)]:
  h=level(x)
  box((x,h+.49,z),(1.68,.98,1.26),chestnut,1)
  for dx in [-.53,.53]:box((x+dx,h+.5,z),(.092,1.014,1.31),umber)
  if not far:
   for s in [-1,1]:
    line((x-.79,h+.988,z+s*.58),(x+.79,h+.988,z-s*.58),.032,0xd6bd89)
    box((x,h+.91,z+s*.64),(1.68,.096,.06),wood)
 if not far:
  for x,z in [(-1.63,-1.58),(7.2,-1.45),(-13.07,-1.19),(12.13,.98)]:
   for i in range(4):
    r=.207+.061*i
    path([(x+r*cos(j*pi/7),level(x)+.066,z+r*sin(j*pi/7))for j in range(15)],.034,0xc99864,0,4)
 # Windlass and handspikes; tiller extends inboard from the blade.
 rod((14.,4.1,-1.43),(14.,4.1,1.43),.271,oak,0,9,cap=True)
 for s in [-1,1]:
  box((14.,3.82,s*1.05),(.29,1.16,.21),umber)
  rod((14.,4.1,s*.41),(14.,4.1,s*.67),.33,brass,13,10)
 # The arm emerges through a low timber bearing at the helm.
 box((-14.26,level(-14.26)+.07,0),(.31,.15,.38),oak)
def write(stem):
 labels=[];vertices={};indices=array('I')
 with (root/(stem+'.dat')).open('wb') as out:
  for name,arr in parts.items():
   assert len(arr)%72==0
   labels.append([name,31,len(indices),len(arr)//24,-1])
   for offset in range(0,len(arr),24):
    v=bytes(arr[offset:offset+24]);indices.append(vertices.setdefault(v,len(vertices)))
   out.write(arr)
 (root/(stem+'.vtx')).write_bytes(b''.join(vertices))
 (root/(stem+'.idx')).write_bytes(indices.tobytes())
 (root/(stem+'.json')).write_text(json.dumps(labels,ensure_ascii=False,indent=1))
 print(stem,len(indices)//3,'triangles',len(vertices),'unique')
if iberian:
 form=Form(variant);side,depth=form.side,form.sheer
 for module in ['timbers41.py','atlasrig.py','royal15.py','shipfit.py','battery15.py','gun_module.py','gun_seats.py','iberia.py']:
  exec(compile((root/module).read_text(),str(root/module),'exec'))
elif variant in NEW:
 form=Form(variant)
 side,depth=form.side,form.sheer
 for module in ['timbers41.py','atlasrig.py']+(['royal15.py','battery15.py','carving15.py','shipfit.py','fit15d.py'] if variant=='line' else ['royal15.py','shipfit.py','battery15.py','frigate14.py'] if variant=='frigate' else [])+(['gun_module.py','gun_seats.py'] if variant in ('line','frigate') else []):
  exec(compile((root/module).read_text(),str(root/module),'exec'))
elif variant in ('galley','galiot','real','galleass','seki','atake','tekko','sue'):
 exec(compile((root/(variant+'.py')).read_text(),str(root/(variant+'.py')),'exec'))
elif east:
 for module in (variant+'.py','rig29.py','east_ports.py','gun_module.py','battery15.py'):
  exec(compile((root/module).read_text(),str(root/module),'exec'))
elif variant:
 for module in ((variant+'.py','mixedrig.py','rig28.py','battery28.py') if triple else ('ibero.py','mixedrig.py')):
  exec(compile((root/module).read_text(),str(root/module),'exec'))
elif twin:
 exec(compile((root/'latina.py').read_text(),str(root/'latina.py'),'exec'))
if variant in ('line','trader'):
 exec(compile((root/'belt.py').read_text(),'belt.py','exec'))
elif iberian or variant in ('frigate','coaster','junk'):
 for source in ('lamella29.py','fleetIron.py'):
  exec(compile((root/source).read_text(),source,'exec'))
if wasenHull:
 for source in ['gun_module.py','battery15.py','wasenShop.py']:
  exec(compile((root/source).read_text(),source,'exec'))
if lateenHull:
 for source in ('gun_module.py','battery15.py','lamella29.py','oceanLateen.py'):
  exec(compile((root/source).read_text(),source,'exec'))
prefix=variant or ('latina' if twin else 'caravel')
if fleetHull:
 for source in ['gun_module.py','battery15.py','lamella29.py','fleet34.py']:
  exec(compile((root/source).read_text(),source,'exec'))
for far in [False,True]:
 parts={}
 hull();rigging();fittings()
 if fleetHull:
  # Keep the original displacement surface for hydrostatics and a separate
  # through-cut render hull, including the safety line of the early craft.
  if _code in (1,2,3):
   start('09 • foredeck safety line')
   for x in (8.68,12.52):
    rod((x,level(x),-1.57),(x,level(x)+1.16,-1.57),.072,oak,0,6)
    rod((x,level(x)+1.02,-1.57),(x,level(x)+1.14,-1.57),.085,brass,0,6)
   path([(x,level(x)+1.075,-1.57)for x in [8.68+.48*i for i in range(9)]],.044,hemp,0,4)
  dress34()
  batteries15()
  stem=prefix+('_far' if far else '')
  write(stem)
  bore15(stem)
  continue
 if lateenHull:
  lateenWorks()
  batteries15()
  stem=prefix+('_far' if far else '')
  write(stem)
  bore15(stem)
  continue
 if wasenHull:
  wasenWorks()
  batteries15()
  bore15(prefix+('_far' if far else ''))
  write(prefix+('_far' if far else ''))
  continue
 if iberian:
  batteries15()
  bore15(('small' if far else 'hull') if variant=='galleon' else 'light_far' if far else 'light')
  continue
 if east:
  batteries15()
  stem=prefix+('_far' if far else '')
  write(stem)   # sealed reference for flotation, sections and the hold model
  bore15(stem)  # through-cut display and shadow geometry
  continue
 if triple or variant in NEW or variant in ('galley' ,'galiot','real','galleass','seki','atake','tekko','sue'):
  broadside()
  write(prefix+('_far' if far else ''))
  if variant in ('line','frigate'):bore15(prefix+('_far' if far else ''))
  continue
 start('09 • foredeck safety line')
 xa,xb,z=(8.68,12.52,-1.57) if twin else (6.94,10.88,-1.57)
 # Match the grab points used by watchStep. Short sections follow sheer.
 for x in [xa,xb]:
  rod((x,level(x),z),(x,level(x)+1.16,z),.072,oak,0,6)
  rod((x,level(x)+1.02,z),(x,level(x)+1.14,z),.085,brass,0,6)
 path([(x,level(x)+1.075,z)for x in [xa+(xb-xa)*j/8 for j in range(9)]],.042,hemp,0,5)
 write(prefix+('_far' if far else ''))

# One rig layout for the loft, the moving lines and the painted sail.
if iberian or east or variant in NEW or variant in ('galley','galiot','real','galleass','seki','atake','tekko','sue'):sys.exit(0)
symbol={'redonda':'rd','nao':'na','light':'lg','carrack':'ck'}.get(variant,'lt' if twin else 'cv')
with (root/(prefix+'.inc' if twin else 'lateen.inc')).open('w') as target:
 for name,i in [('Low',2),('Peak',3),('Clew',4)]:
  values=','.join('float3(%g,%g,%g)'%r[i] for r in rigs)
  print('constant float3 %s%s[]={%s};'%(symbol,name,values),file=target)
 print('constant float %sPivot[]={%s};'%(symbol,','.join('%g'%r[0] for r in rigs)),file=target)
