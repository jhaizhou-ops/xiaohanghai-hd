"""Build one common 3D hull and subsets of fitted parts. Axes are bow, up, starboard."""
import struct,math,json,random,itertools
from array import array
from math import sin,cos,pi,sqrt
from pathlib import Path
root=Path(__file__).resolve().parent
import sys
sys.path.insert(0,str(root))
from loft import Form
from roll import roll_faces
from steering import build_rudder
bodyLines=Form('galleon')
cfg=json.loads((root/'rig.json').read_text())
sets=cfg['presets']
ALL=(1<<len(sets))-1
subsets={}
far=False
def mask(fn):return sum((1<<i) for i,r in enumerate(sets) if fn(r))
def group(tag,bits=ALL):
 global label,flag,batch
 label=tag;flag=bits
 if flag:batch=subsets.setdefault((label,flag),bytearray())
 else:batch=bytearray()
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def mul(a,c):return tuple(x*c for x in a)
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def unit(a):return mul(a,1/max(1e-12,sqrt(sum(x*x for x in a))))
def interp(a,b,u):return add(a,mul(sub(b,a),u))
X,Y,Z=(1,0,0),(0,1,0),(0,0,1)
def tint(hex,f):
 return sum(int(min(255,(hex>>i&255)*f))<<i for i in (16,8,0))
wood=0x865938; cedar=0x683e29; oak=0x432b20; tar=0x302424; dark=0x211c1b; rail=0x794631
teal=0x194654; red=0x75392e; gold=0xc99e5f; brass=0xa7824a; deck=0xab835b; cream=0xe6dcc4
iron=0x3e4850; lead=0x55636a; cable=0x382821
pack=struct.Struct('<3fI2f')
motionTag=portNo=0
def tri(a,b,c,col,m=0,uv=((0,0),(1,0),(1,1))):
 # Upper nibble tags the yard so the spars, sail, edges and braces turn together.
 joint={'Square fore':1,'Top fore':1,'Square main':2,'Top main':2,'Main royal':2,'Mizzen top':3,'Sprit':4,'Lateen':5,'Bonaventure':7,'Staysail fore':8,'Staysail main':9}.get(label,0)
 if m==10:joint,m=6,2
 if m==15:joint=0
 if not motionTag and label.startswith("Ports "):
  joint=12;uv=((portNo,1),)*3
 if motionTag:
  joint=motionTag
  uv=((portNo,0),)*3
 code=(joint<<28)|(m<<24)|col
 for pt,tc in zip((a,b,c),uv):batch.extend(pack.pack(*pt,code,*tc))
def quad(a,b,c,d,col,m=0,uv=((0,0),(1,0),(1,1),(0,1))):
 tri(a,b,c,col,m,uv[:3]);tri(c,d,a,col,m,(uv[2],uv[3],uv[0]))
def box(p,sz,c,m=0):
 u,v,w=[mul(ax,s*.5) for ax,s in zip((X,Y,Z),sz)]
 for a,b,h in ((u,v,w),(w,u,v),(v,w,u)):
  for s in [-1,1]:
   q=add(p,mul(h,s))
   quad(sub(sub(q,a),b),sub(add(q,a),b),add(add(q,a),b),add(sub(q,a),b),c,m)
def rod(a,b,r,col,n=6,end=None,m=0,cap=True):
 if far:
  if r<.042:return
  cap=False
  n=min(n,4)
  if r<.105:r*=1.30
 if end is None:end=r
 D=unit(sub(b,a));U=unit(cross(D,Z if abs(D[2])<.8 else X));V=cross(D,U)
 # Long rigging must have intermediate vertices for the beam mode.
 # Use the same rings at segment boundaries, with caps only at free ends.
 sections=1
 if max(a[1],b[1])>9:
  step=4.0 if far else 1.73
  sections=max(1,math.ceil(max(abs(D0) for D0 in sub(b,a))/step))
 for i in range(n+1):
  v=add(mul(U,cos(2*pi*i/n)),mul(V,sin(2*pi*i/n)))
  p=add(a,mul(v,r));q=add(b,mul(v,end))
  if i:
   if sections==1:quad(last,p,q,prev,col,m)
   else:
    A,B=last,p
    for j in range(1,sections+1):
     C,F=interp(p,q,j/sections),interp(last,prev,j/sections)
     quad(A,B,C,F,col,m)
     A,B=F,C
   if cap:tri(last,p,a,col,m);tri(q,prev,b,col,m)
  last=p;prev=q
def cord(a,b,r=.027,col=cable,dip=0):
 if not dip:rod(a,b,r,col,3,m=3,cap=False);return
 p=a
 for j in range(1,6):
  q=add(interp(a,b,j/5),(0,-dip*sin(pi*j/5),0));cord(p,q,r,col);p=q
def path(ps,r,c,n=5):
 for a,b in zip(ps,ps[1:]):rod(a,b,r,c,n,cap=False)
def curve(x,xs,ys):
 for j,u in enumerate(xs[1:]):
  if x<=u:
   f=max(0,(x-xs[j])/(u-xs[j]));return ys[j]*(1-f)+ys[j+1]*f
 return ys[-1]
sheer=bodyLines.sheer
skin=bodyLines.side
locs=sorted(set(bodyLines.stations+list(range(-17,19))))
def steer(a,b,c,col,mat,moving):
 code=((6 if moving else 0)<<28)|(mat<<24)|col
 for v,uv in zip((a,b,c),((0,0),(1,0),(1,1))):batch.extend(pack.pack(*v,code,*uv))
def sideband(x0,x1,y0,y1,color,ofs=0,m=1):
 for s in (-1,1):
  xx=[x0]+[x for x in locs if x0<x<x1]+[x1]
  for a,b in zip(xx,xx[1:]):
   quad(skin(a,y0,s,ofs),skin(b,y0,s,ofs),skin(b,y1,s,ofs),skin(a,y1,s,ofs),color,m)
def surface(x0,x1,h,c):
 xx=[x0]+[x for x in locs if x0<x<x1]+[x1]
 for a,b in zip(xx,xx[1:]):
  quad(skin(a,h,-1),skin(b,h,-1),skin(b,h,1),skin(a,h,1),c,1)
def rim(x0,x1,h,c,r,ofs=0):
 for s in (-1,1):path([skin(x,h,s,ofs) for x in [x0]+[x for x in locs if x0<x<x1]+[x1]],r,c,6)
def endwall(x,y,h,c):
 quad(skin(x,y,-1),skin(x,y,1),skin(x,h,1),skin(x,h,-1),c,1)
def gun(org,axis,g,detail=True):
 length,r,col=[(.72,.22,0x65715a),(1.17,.122,0x64747c),(1.23,.151,0x806445),(.98,.168,0x39383a),(1.28,.225,0x343941),(.88,.205,0xb46736)][g]
 def at(u):return add(org,mul(axis,u))
 seg=6 if far else 12
 # Hollow chase, flared lip and dark recessed bore.
 rod(org,at(length-.096),r*1.16,col,seg,r,m=2,cap=False)
 rod(at(length-.12),at(length),r*1.19,lead if g!=5 else brass,seg,r*1.12,m=2,cap=False)
 u=unit(cross(axis,Y))
 def ring(i,t,R):return add(at(t),mul(add(mul(u,cos(i*2*pi/seg)),mul(Y,sin(i*2*pi/seg))),R*r))
 for i in range(seg):
  quad(ring(i,length,1.12),ring(i+1,length,1.12),ring(i+1,length,.72),ring(i,length,.72),0x756e61,2)
  if not far:quad(ring(i,length,.72),ring(i+1,length,.72),ring(i+1,length-.14,.68),ring(i,length-.14,.68),0x171516)
  depth=length if far else length-.14
  tri(at(depth),ring(i,depth,.72 if far else .68),ring(i+1,depth,.72 if far else .68),0x0a0b0d)
 if not far:
  for t in [.19,length-.20]:rod(at(t),at(t+.046),r*1.18,0x76624c if g in (2,5) else 0x45423d,10,m=2,cap=False)
def hull():
 group('01 Hull • oak strakes')
 def panel(q,h,i,part):
  c=deck if part=='deck' else cedar if part=='end' else tint(0x703b2c if h<0 else wood,[.93,1,.88,.97,1.045][i%5])
  quad(*q,c,1)
 bodyLines.shell(panel,far)
 group('01b Upper works')
 for a,b,h in [(-17,-7,6.12),(-17,-12.5,7.71),(10.7,18,5.78)]:
  endwall(a,4.52,h,teal);endwall(b,4.52,h,teal)
  sideband(a,b,4.52 if h<7 else 6.12,h,teal,.015)
  surface(a,b,h,deck)
  rim(a,b,h,tar,.18);rim(a,b,h+.1,gold,.072,.09)
  sideband(a,b,h-.51,h-.19,lacquer,.085,13)
  rim(a,b,h-.54,gold,.052,.12)
 group('02 Wales and rails')
 for h,r,c in [(.12,.17,tar),(.37,.076,brass),(2.17,.165,tar),(2.36,.052,brass),(3.87,.11,oak),(4.45,.19,tar),(4.56,.084,gold)]:
  rim(-17,18,h,c,r,.05)
 for s in (-1,1):
  for a,b,h in [(-17,-12.5,7.71),(-12.5,-7,6.12),(-7,10.7,4.52),(10.7,18,5.78)]:
   rimpoints=lambda y:[skin(x,h,s,.01) for x in [a]+[x for x in locs if a<x<b]+[b]]
   for dh,c,r in [(.38,oak,.042),(.77,oak,.085),(.845,brass,.039)]:
    path([add(k,(0,dh,0))for k in rimpoints(h)],r,c)
   for j in range(0,int((b-a)/.6)+1,3 if far else 1):
    p=skin(a+(b-a)*j/int((b-a)/.6),h,s);rod(p,add(p,(0,.78,0)),.067,rail,4)
  for x in [-15.4,-12.1,-8.9,-6.45,-3.16,.1,3.34,6.58,9.82,13.07,15.6]:
   path([skin(x,y,s,.04) for y in [.2,.64,1.,1.4,1.95,2.5,3.1,3.81,4.48]],.098,cedar,5)
  for x in [-14.4,-13.05,-11.7,-10.35,-9,-7.65,11.45,12.8,14.15,15.5,16.85]:
   p=skin(x,5.03,s,.132)
   rod(p,add(p,(0,0,s*.13)),.215,brass,8)
   rod(add(p,(0,0,s*.14)),add(p,(0,0,s*.156)),.14,0x162a33,8)
  # Side anchors and catheads
  p=skin(13.62,5.83,s,.65)
  rod(add(p,(0,0,-1.55*s)),add(p,(0,0,.28*s)),.22,oak,4)
  cord(p,add(p,(0,-.67,0)),.07)
  q=add(p,(0,-.49,0));rod(q,add(q,(0,-2.55,0)),.109,iron)
  rod(add(q,(-.78,-.32,0)),add(q,(.78,-.32,0)),.116,cedar)
  path([add(q,(u,v,0))for u,v in [(-.9,-1.74),(-.76,-2.19),(0,-2.55),(.76,-2.19),(.9,-1.74)]],.11,iron)
 gallery()
 group('03 Stern gallery')
 # Quarterdeck handrails follow the companionway, supported at both ends.
 for side in [-1,1]:
  for x,y in [(-12.5,7.71),(-7.,6.12),(10.7,5.78)]:
   sign=1 if x<0 else -1
   feet=[(x+sign*(.12+j*.495),y+sheer(x)-.43*j,side*.757) for j in range(3)]
   for foot in feet:
    rod(foot,add(foot,(0,.78,0)),.052,cedar)
    rod(add(foot,(0,.72,0)),add(foot,(0,.814,0)),.072,brass)
   rod(add(feet[0],(0,.76,0)),add(feet[-1],(0,.76,0)),.054,oak)
 for x,h in [(-12.5,7.7),(-7,6.14),(10.7,5.78)]:
  for j in range(6):
   box((x+(-1 if x>0 else 1)*(.21*j+.08),h+sheer(x)-.225*j,0),(.33,.12,1.4),wood)
 # Bow head, beakhead and gilded stem
 rod((15,5.85,0),(27,10.6,0),.31,wood,10,.13)
 stem=[(bodyLines.stem(y),y,0) for y in bodyLines.stem_heights()]
 path(stem,.202,oak,8)
 path([stem[-1],(19.5,6.31,0),(21,7.3,0),(21.25,8.22,0)],.245,brass,8)
 rod((bodyLines.stern(bodyLines.heel_y),bodyLines.heel_y,0),stem[0],.17,oak,6)
 for s in [-1,1]:
  for k in range(3):
   path([(14.85,5.33+.42*k,2.68*s),(17,5.39+.42*k,1.54*s),(18.09,5.76+.39*k,(1.25+.12*k)*s),(21,7.36+.42*k,.1*s)] if far else [(14.85,5.33+.42*k,2.68*s),(17,5.39+.42*k,1.54*s),(18.09,5.76+.39*k,(1.25+.12*k)*s)],.104,brass)
  cord((26,10.18,0),(bodyLines.stem(2.23),2.23,.113*s),.056)
 group('04 Gilded transom and rudder')
 for z in [-2.39,2.39]:
  rod((-17.67,6.64,z),(-17.67,9.83,z),.071,brass)
 for y in [5.96,8.38,9.7]:
  box((-17.13,y,0),(.30,.16,5.58),oak)
  box((-17.34,y+.07,0),(.14,.065,5.57),brass if y>5.5 else iron)
 build_rudder(bodyLines,steer,far=far)
 for x in [-4.1,4.3,6.86]:
  y=4.6+sheer(x);box((x,y,0),(2.04,.24,2.04),tar)
  for u in range(8):box((x-.87+u*.25,y+.135,0),(.145,.073,1.87),wood)
 group('05 Capstan gratings and belaying pins')
 rod((2.56,4.55,0),(2.56,5.75,0),.36,cedar,10,.30)
 for h in [4.73,5.47,5.68]:rod((2.56,h,0),(2.56,h+.108,0),.48,brass,9)
 for i in range(5):
  d=mul((sin(pi*i/5),0,cos(pi*i/5)),.99)
  rod(sub((2.56,5.52,0),d),add((2.56,5.52,0),d),.058,oak)
 for sign in [-1,1]:
  for x in [-15.96,-14.87,-13.81,-12.92,-11.81,-10.69,-9.55,-8.45]:
   p=skin(x,5.89,sign,.158)
   path([add(p,(u,w,0)) for u,w in [(-.43,0),(0,-.146),(.43,0)]],.046,gold,4)
  for x in [-10.7,-1.23,8.4]:
   p=skin(x,4.8 if x>-7 else 6.43,sign,-.34)
   box(p,(2.4,.14,.36),cedar)
   for k in range(-3,4):
    rod(add(p,(k*.303,-.13,0)),add(p,(k*.303,.32,0)),.043,brass,4)
 # Standing line on the port side of the forecastle.
 for x in [11.10,14.78]:
  y=5.78+sheer(x)
  rod((x,y,-1.59),(x,y+1.16,-1.59),.069,oak,6)
  rod((x,y+1.01,-1.59),(x,y+1.13,-1.59),.084,brass,6)
 path([(x,5.78+sheer(x)+1.075,-1.59) for x in [11.10+.46*i for i in range(9)]],.043,cable,5)
 # helm and compass
 box((-8.83,6.43,0),(.362,.192,.428),cedar)
 # Frame the transom with brass balusters, carved fan and stern crest.
 livery()

def armor(level):
 # One continuous loft wraps from the broadside around both ends. Include
 # the high sheer at the stern, and keep the lower edge under the waterline.
 group(f'Armor {level}',mask(lambda r:r['armor']>=level))
 steel=0x414b52 if level==1 else 0x52606a
 trim=0x242e37
 def h(x,t):
  return -1.42*(1-t)+2.18*t if level==1 else 2.18+2.34*t
 def edge(x,s,t):
  return skin(x,h(x,t),s,.168)
 def cap(x,z,t,d):
  a,b,w=edge(x,1,t)
  return (a+d*(1-abs(z)**4),b,z*w)
 def stern(z,t):return cap(-17,z,t,-.23)
 def nose(z,t):return cap(18,z,t,.256)
 panels=[]
 for sign in [-1,1]:
  for x in range(-17,18):
   panels.append((lambda u,v,x=x,s=sign:edge(x+u,s,v),(0,0,sign)))
 for fun,sign,n in [(stern,-1,6),(nose,1,2)]:
  for i in range(n):
   panels.append((lambda u,v,i=i,f=fun,n=n:f((i+u)*2/n-1,v),(sign,0,0)))
 M=8 if level==1 else 6
 for k,(fn,axis) in enumerate(panels):
  # Adjacent plates share edge coordinates. The recessed seam is shaded
  # using face UVs, never an opening into the wood below it.
  for j in range(M):
   a=j/M;b=(j+1)/M
   color=tint(steel,.88+.033*((j*13+k*3)%7))
   quad(fn(0,a),fn(1,a),fn(1,b),fn(0,b),color,9)
   if not far and not j%2:
    for u,v in [(.13,a+.15/M),(.87,b-.15/M)]:
     p=fn(u,v)
     rod(add(p,mul(axis,-.022)),add(p,mul(axis,.039)),.049,0x998467,5,.034,2)
  for y in [0,1]:
   rod(fn(0,y),fn(1,y),.073,trim,5,m=2,cap=False)
  if not far and (k%3==0 or k>=70):
   for j in range(M):
    rod(fn(0,j/M),fn(0,(j+1)/M),.046,trim,5,m=2,cap=False)
 # Reinforced stem and transom corner strakes. The steering blade projects
 # from the plated transom, with relief for the hinges.
 for s in [-1,1]:
  for x in [-17,17,18]:
   path([edge(x,s,j/M) for j in range(M+1)],.10,0x303941,6)
 for j in range(M):
  a=j/M;b=(j+1)/M
  rod(nose(0,a),nose(0,b),.146,0x60696b,8,m=2)
  for s in [-1,1]:
   p=stern(.83*s,a)
   rod(p,stern(.83*s,b),.09,0x2b3840,6,m=2)
 if level==1:
  build_rudder(bodyLines,steer,plated=True,far=far)
 else:
  for s in [-1,1]:
   path([nose(0,1.),(19.52,6.31,.15*s),(20.1,6.72,.13*s)],.19,steel,7)

portLayout={}
def fittings():
 global motionTag,portNo
 armor(1);armor(2)
 for idx in range(4):
  base=-10.91 if idx%2==0 else .64
  height=1.57 if idx<2 else 3.31
  mounts=[]
  group('Ports '+str(idx),mask(lambda r:idx in r['battery']))
  for j in range(0,7,2 if far else 1):
   x=base+j*1.647
   for s in (-1,1):
    p=skin(x,height,s,.262)
    portNo=idx*14+j*2+int(s>0)
    portLayout[portNo]=p
    # Coaming outside the last armour layer. The shutter swings from a
    # transverse pin after the muzzle has travelled inside the sill.
    box(p,(1.06,1.01,.21),0x512e21)
    box(add(p,(0,0,.119*s)),(.874,.847,.044),0x120e0c)
    if not far:
     for h0 in [-.43,.46]:box(add(p,(0,h0,.145*s)),(1.01,.076,.14),oak)
     for x0 in [-.464,.464]:box(add(p,(x0,0,.14*s)),(.067,.85,.115),oak)
     rod(add(p,(-.49,.5,.223*s)),add(p,(.49,.5,.223*s)),.049,lead,7,m=2)
    motionTag=11
    box(add(p,(0,.5,.69*s)),(.99,.096,.946),lacquer,13)
    if not far:
     for a in [-1,1]:
      box(add(p,(a*.336,.558,.658*s)),(.078,.036,.86),tar)
      for zt in [.34,1.01]:
       rod(add(p,(a*.336,.574,zt*s)),add(p,(a*.336,.597,zt*s)),.027,brass,5,m=2)
     for k in (.52,.83):box(add(p,(0,.549,k*s)),(.96,.009,.018),oak)
    motionTag=12
    if not far:
     for a in [-1,1]:
      cord(add(p,(a*.336,.567,1.09*s)),add(p,(a*.336,.965,.16*s)),.016)
    motionTag=0
    mounts.append((p,(0,0,s),portNo))
  for g in range(6):
   group('Battery %d type %d'%(idx,g),mask(lambda r:idx in r['battery']))
   if flag:
    motionTag=10
    for p,D,portNo in mounts:gun(p,D,g,False)
    motionTag=0
 for name,front in [('bow',True),('stern',False)]:
  for g in range(6):
   group(name+' guns '+str(g),mask(lambda r:r[name]=='gun'))
   if flag:
    for sign in (-1,1):
     x,y,z=(16.5,7.14,sign*1.34) if front else (-16.6,10.39,sign*1.27)
     axis=(1 if front else -1,0,0)
     box((x,y-.28,z),(1.68,.43,.75),red)
     for w in (-.38,.38):
      for k in (-.52,.52):rod((x+k,y-.48,z+w),(x+k,y-.48,z+w*1.38),.21,tar,8)
     rod((x-axis[0]*.59,y,z),(x,y,z),.295,iron,8,.208)
     gun((x,y,z),axis,g)
 for count in [2,3,5]:
  group('Trade deck '+str(count),mask(lambda r:r['holds']==count))
  for sign in (-1,1):
   for j,x in enumerate([-4.3,3.45,6.99,-2.25,5.35][:count]):
    y=4.57+sheer(x);z=sign*2.24
    if j%2==0 and count==5:
     box((x,y+.68,z),(1.63,1.32,1.7),0xaf7540,1)
     box((x,y+1.36,z),(1.75,.16,1.82),teal)
     for k in [-.48,.48]:box((x+k,y+.76,z),(.071,1.56,1.88),0x584435)
    else:
     for k in [-.43,.43]:
      if not far:
       for j2 in range(14):
        a=j2*2*pi/14
        path([(x+k+r*cos(a),y+u,z+r*sin(a))for u,r in [(0,.322),(.50,.403),(.98,.322)]],.009,tar,3)
       for u in [.10,.88]:
        rod((x+k,y+u,z),(x+k,y+u+.038,z),.354,iron,14,m=2)
       rod((x+k,y+.982,z),(x+k,y+1.002,z),.30,oak,14,m=1)
      for u,r1,r2,c in [(0,.32,.4,wood),(.5,.4,.32,wood),(.15,.38,.38,iron),(.81,.38,.38,iron)]:
       rod((x+k,y+u,z),(x+k,y+u+(.5 if c==wood else .08),z),r1,c,14,r2,2 if c==iron else 0)
 group('Canvas bales',mask(lambda r:r['holds']==5))
 for sign in [-1,1]:
  for x,y,c in [(5.92,6.54,0xd7a157),(-3.93,6.43,0x77958a)]:
   z=sign*2.35
   box((x,y,z),(2.64,.94,1.84),c)
   for k in [-.87,0,.87]:
    box((x+k,y,z),(.075,1.,1.89),oak)
   box((x,y+.486,z),(2.7,.05,.08),oak)
  for x in [3.62,7.75,-2]:
   p=skin(x,5.53,sign,.125)
   cord(p,add(p,(0,-1.33,.40*sign)),.044,cedar)
   rod(add(p,(0,-.77,.38*sign)),add(p,(0,-1.55,.38*sign)),.215,0xad834d,7)
 group('Freight cranes',mask(lambda r:r['holds']==5))
 for s in [-1,1]:
  for x in [5.4,-3.8]:
   p=(x,4.55+sheer(x),3.54*s);q=add(p,(0,3.75,0));tip=add(p,(.72,2.71,2.4*s))
   rod(p,q,.12,oak);rod(add(p,(0,.9,0)),tip,.11,wood);cord(q,tip,.045);cord(tip,add(tip,(0,-2.56,0)),.03)
   rod(tip,add(tip,(0,-.31,0)),.17,brass)
def sheet(fn,m=4,u=38,v=24,c=cream):
 if far:u,v=(12,8) if m<7 else (8,3)
 for j in range(v):
  for i in range(u):
   uv=((i/u,j/v),((i+1)/u,j/v),((i+1)/u,(j+1)/v),(i/u,(j+1)/v))
   quad(*(fn(*q) for q in uv),c,m,uv)
 if m<7:
  for vertices,tex in roll_faces(fn,u,m==5,far):quad(*vertices,c,m,tex)
 if far or m>=7:return
 # The intact bolt rope carries small bunches of loose warp threads.
 # Both endpoints keep the attachment UV; material 12 marks loose tips.
 if label in ('Square fore','Square main'):
  rng=random.Random(143 if m==4 else 749)
  for start in ([.076,.294,.672,.854] if m==4 else [.181,.337,.749,.934]):
   for strand in range(12):
    u0=start+rng.uniform(-.022,.022)
    uv=(u0,1.)
    A=fn(*uv)
    L=rng.uniform(.065,.236)*(1.-abs(u0-start)*18)
    D=(rng.uniform(.024,.117),-L,rng.uniform(-.081,.081))
    mid=add(A,mul(D,.51));end=add(A,D)
    w=rng.uniform(.005,.015)
    C=tint(0xd9bd8d,rng.uniform(.65,1.09))
    for f,g,a,b in [(A,mid,1.,1.5),(mid,end,1.5,2.)]:
     quad(add(f,(0,0,-w)),add(f,(0,0,w)),add(g,(0,0,w*.62)),add(g,(0,0,-w*.62)),C,12,((u0,a),)*2+((u0,b),)*2)
 for a,b in [((0,0),(0,1)),((0,1),(1,1)),((1,1),(1,0))]:
  if m==5 and a[1]==b[1]:continue # collapsed clew
  # Border tubes carry the same UVs as the canvas, including the lower hem.
  for i in range(24):
   a0,a1=interp(a,b,i/24),interp(a,b,(i+1)/24)
   q0,q1=fn(*a0),fn(*a1)
   axis=unit(sub(q1,q0));U=unit(cross(axis,X));V=cross(axis,U)
   for k in range(4):
    e0=mul([U,V,mul(U,-1),mul(V,-1)][k],.030)
    e1=mul([V,mul(U,-1),mul(V,-1),U][k],.030)
    quad(add(q0,e0),add(q1,e0),add(q1,e1),add(q0,e1),0x987c55,14 if m==5 else 11,(a0,a1,a1,a0))
def yard(pos,w,r=.105):
 a,b=pos(0),pos(1);rod(a,b,r,wood,8)
 for x in [.02,.48,.52,.98]:rod(pos(x-.012),pos(x+.012),r+.027,tar,6)
lines=[]
pieces={'Square fore':0,'Top fore':1,'Square main':2,'Top main':3,'Main royal':4,'Mizzen top':5,'Sprit':6,'Lateen':7,'Bonaventure':8,'Staysail fore':9,'Staysail main':10}
def sheetLine(a,b,r,rotateB=False,clew=False):
 # Coordinates are shared between the CPU loft and the GPU constraints.
 if far:return
 idx=len(lines);lines.append((a,b,pieces[label],int(rotateB),int(clew)))
 axis=unit(sub(b,a));U=unit(cross(axis,X));V=cross(axis,U)
 for i in range(12):
  t0,t1=i/12,(i+1)/12
  def at(t):return add(interp(a,b,t),(0,-.11*sin(pi*t),0))
  a0,a1=at(t0),at(t1)
  for j in range(3):
   def rim(u):return mul(add(mul(U,cos(u)),mul(V,sin(u))),r)
   e0,e1=rim(2*pi*j/3),rim(2*pi*(j+1)/3)
   quad(add(a0,e0),add(a0,e1),add(a1,e1),add(a1,e0),cable,15,
        ((i,idx),(i,idx),(i+1,idx),(i+1,idx)))
def square(x,y,w,h,m=4,angle=.556,apex=None,corner=None):
 angle=0.
 def top(u):return (x+.3+w*(u-.5)*sin(angle),y,w*(u-.5)*cos(angle))
 yard(top,w,.154 if w>10 else .103)
 def shape(u,v):
  edge=sin(u*pi); lean=(.22+edge*1.76)*sin(v*2.69)*h*.115
  crease=.038*sin(24*pi*u)*sin(v*pi)*edge
  return add(top(u),(lean+.089*v+crease,-v*(h-edge*h*.114),w*(u-.5)*v*.124))
 sheet(shape,m)
 for s in (0,1):
  if apex is not None:sheetLine(top(s),apex,.036)
  else:sheetLine(top(s),(x-.12,y+h*.34,0),.036)
  if corner:sheetLine(shape(s,1),corner(s),.028,abs(x)<12,True)
  else:sheetLine(shape(s,1),skin(x-2.63,5.2 if x<10 else 6.4,2*s-1),.034,False,True)
anchors={}
def tria(a,b,c,m=5):
 anchors[label]=(a,b,c)
 def shape(u,v):
  return add(interp(interp(a,b,u),c,v),(.64*sin(u*pi)*sin(v*pi),0,.97*sin(v*pi)*(1-.76*u)))
 sheet(shape,m,26,20)
def pennant(x,y,z,length,width,redflag=True):
 def shape(u,v):return (x-length*u*(1-.13*(1-abs(2*v-1))*u**3),y-width*v-.27*u+.16*sin(u*6.3),z+.35*sin(u*7.3))
 sheet(shape,7 if redflag else 8,16,5,red if redflag else cream)
def sails():
 for idx,(part,x,h,r,sy,w,sh) in enumerate([('fore',9.25,30,.294,18.95,12.3,10.24),('main',-.58,36.8,.35,21.13,15.1,12.9),('mizzen',-10.92,24,.26,16.2,8.9,7.)]):
  group('Rig '+part)
  base=4.32 if idx<2 else 6.02
  rod((x,base,0),(x,h,0),r,wood,9,r*.352)
  for j in range(int((h-base)/1.65)):
   hh=base+j*1.65;rad=r*(1-.648*(hh-base)/(h-base))
   rod((x,hh,0),(x,hh+.112,0),rad+.034,tar,12,cap=False)
  rod((x,h,0),(x,h+.275,0),.182,brass,8,.083)
  cy=sy+1.76
  rod((x,cy-.88,0),(x,cy,0),.49,oak,12,1.04)
  rod((x,cy,0),(x,cy+.24,0),1.18,brass,12)
  for s in [-1,1]:
   def shroud(u):return skin(x-1.86-2.72*u,4.6 if idx<2 else 6.18,s,.12)
   for j in range(5):
    p=shroud(j/4);q=(x-.77,cy,.72*s);cord(p,q,.041);cord(p,interp(p,q,.048),.099,brass)
   for j in range(1,26,6 if far else 1):
    t=j/28
    cord(interp(shroud(0),(x-.77,cy,.72*s),t),interp(shroud(1),(x-.77,cy,.72*s),t),.018)
   cord((x,cy,s*.85),(x,h-1.8,s*.08),.036)
   cord((x,h-1.2,0),skin(x-4.61,4.61 if idx<2 else 7.9,s),.045,dip=.16)
  # Extra tarred shrouds and cross seizings on the two naval outfits.
  if not far and idx<2:
   group('Naval shrouds '+part,mask(lambda r:len(r['battery'])>=4))
   for s in (-1,1):
    cap=(x-.77,cy,.72*s)
    for u in (.125,.375,.625,.875):
     foot=shroud(u)
     cord(foot,interp(foot,cap,.88),.036,tar)
     cord(foot,interp(foot,cap,.055),.092,oak)
    for k in range(5):
     at=.042+.017*k
     cord(interp(shroud(.01),cap,at),interp(shroud(.99),cap,at),.032,brass)
   group('Rig '+part+' staff')
  top=h+[2.14,2.49,3.32][idx]
  height=[1.08,1.39,.95][idx]
  rod((x,h,0),(x,top+.16,0),.091,wood,7,.073)
  for y0 in [top,top-height]:
   rod((x,y0-.04,0),(x,y0+.04,0),.114,brass,7,m=13)
  pennant(x,top,0,[4.05,5.25,2.71][idx],height,idx!=2)
  if idx<2:
   group('Square '+part,mask(lambda r:r[part].startswith('square')))
   square(x,sy,w,sh,6 if idx==1 else 4)
   group('Top '+part,mask(lambda r:'top' in r[part]))
   square(x,cy+(7.62 if idx==0 else 9.58),w*.718,(6.9 if idx==0 else 8.7),4,.52,(x,h-.18,0),lambda s:(x+.3,sy,w*.784*(s-.5)))
   if idx==1:
    group('Main royal',mask(lambda r:'top' in r[part]))
    square(x,35.08,w*.38,2.31,4,.51,(x,h,0),lambda s:(x+.3,cy+9.58,(s-.5)*5.56))
  else:
   group('Lateen')
   a=(-8.62,10.1,.52);b=(-16.8,20.91,-.8);c=(-16.32,11.68,.4)
   rod(a,b,.11,wood);tria(a,b,c);sheetLine(b,(x,h,0),.032);sheetLine(c,(-16,9.74,1),.035,False,True)
   group('Mizzen top',mask(lambda r:'top' in r[part]))
   square(x,21.82,5.12,3.27,4,.55,(x,h-.13,0),lambda s:(x,17.3,0))
  if idx<2:
   a=(x,h-.35,0);b=(26.94,10.58,0) if idx==0 else (9.25,23.4,0)
   group('Forestays '+part)
   cord(a,b,.045)
   group('Staysail '+part,mask(lambda r:'stay' in r[part]))
   luff=interp(a,b,.19 if idx==0 else .25)
   clew=(x+4.8,11.32 if idx==0 else 14.82,-.89)
   tria(luff,interp(a,b,.94),clew)
   sheetLine(clew,skin(x+2,5 if idx==1 else 6.47,-1),.04,False,True)
 group('Sprit',mask(lambda r:r['bow']=='sprit'))
 square(23.42,9.49,7.13,5.31,4,.24,(26.79,10.48,0),lambda s:(18.7,6.94,1.28*(s-.5)))
 group('Bonaventure',mask(lambda r:r['stern']=='sail'))
 rod((-16.02,9.25,0),(-16.78,17.3,0),.13,oak)
 a=(-16.55,10.73,.25);b=(-21.12,17.1,-.63);c=(-21.13,10.05,.25)
 rod(a,b,.098,wood);tria(a,b,c);sheetLine(b,(-16.77,17.2,0),.035);sheetLine(c,(-17.32,9.48,.68),.035,False,True)
 for sign,ar,tag in [(-1,1,'Task pennants'),(1,2,'Admiral pennant')]:
  group(tag,mask(lambda r:r['armor']>=ar))
  z=sign*3.28
  rod((-16.82,9.43,2.15*sign),(-18.5,11.8,z),.096,oak)
  rod((-18.5,11.8,z),(-18.5,14.48,z),.081,wood,7,.063)
  pennant(-18.5,14.31,z,1.96,.97,sign<0)
 group('Backstay')
 cord((-.58,35.9,0),(-10.95,19.75,0),.041)
 cord((-10.92,23.32,0),(-17.32,10.34,0),.04)

def write_mesh(path,far):
 offset=0;groups=[];vertices={};indices=array("I")
 with (root/(path+'.dat')).open('wb') as f:
  for (tag,bits),arr in subsets.items():
   if not arr:continue
   count=len(arr)//24
   for i in range(0,len(arr),24):
    vertex=bytes(arr[i:i+24])
    indices.append(vertices.setdefault(vertex,len(vertices)))
   g=int(tag[-1]) if (' type ' in tag or ' guns ' in tag) else -1
   f.write(arr);groups.append([tag,bits,offset,count,g]);offset+=count
 (root/(path+'.vtx')).write_bytes(b''.join(vertices))
 (root/(path+'.idx')).write_bytes(indices.tobytes())
 print(path,'corners',offset,'unique vertices',len(vertices))
 (root/(path+'.json')).write_text(json.dumps(groups,ensure_ascii=False,indent=1))
 for i,r in enumerate(sets):
  assert r['armor'] in (0,1,2) and len(set(r['battery']))==len(r['battery']) and set(r['battery'])<=set(range(4))
  print(path,i+1,r['name'],sum(c for _,b,_,c,g in groups if b>>i&1 and g in (-1,r['gun']))//3,'triangles')
exec(compile((root/"gallery.py").read_text(),"gallery.py","exec"))
exec(compile((root/"outfit.py").read_text(),"outfit.py","exec"))
exec(compile((root/"company.py").read_text(),"company.py","exec"))
sailing=True
far=False
watch_counts=[]
distant=True
subsets={}
hands()
write_mesh("lookouts",False)
distant=False
subsets={}
hands()
write_mesh("watch",False)
sailing=False
for far in (False,True):
 subsets={}
 hull();fittings();sails();enrich();hands()
 write_mesh('small' if far else 'hull',far)

# Use the loft's own attachment points when solving triangular cloth.
with (root/'anchors.inc').open('w') as f:
 print('constant float3 triAnchors[] = {',file=f)
 for tag in ('Lateen','Bonaventure','Staysail fore','Staysail main'):
  for xyz in anchors[tag]: print(' float3(%g,%g,%g),'%xyz,file=f)
 print('};',file=f)

 assert len(lines)==34
 print('constant LineSpec lines[]={',file=f)
 for a,b,piece,rotate,clew in lines:
  print(' {float3(%g,%g,%g),float3(%g,%g,%g),%d,%d,%d},'%(*a,*b,piece,rotate,clew),file=f)
 print('};',file=f)
 print('constant int2 sheets[]={',file=f)
 for c in range(11):
  ids=[i for i,q in enumerate(lines) if q[2]==c and q[4]]
  print(' int2(%d,%d),'%(ids[0],ids[-1]),file=f)
 print('};',file=f)
(root/'lines.json').write_text(json.dumps(lines))

assert len(portLayout)==56
with (root/'ports.inc').open('w') as f:
 print('constant float3 mountOrigin[56]={',file=f)
 for i in range(56):print(' float3(%g,%g,%g),'%portLayout[i],file=f)
 print('};',file=f)

assert len(watch_counts)==3
with (root/'duty.h').open('w') as f:
 print('// Generated by yard.py. Fleet, whole-ship and detail index prefixes.',file=f)
 print('constexpr unsigned dutyIndices[3][9]={',file=f)
 for row in watch_counts:print('{'+','.join(map(str,row))+'},',file=f)
 print('};',file=f)
