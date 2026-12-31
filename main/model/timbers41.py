"""Indian Ocean through the full-rigged carriers. Render layers for caravel.py.
The loft is the sole displaced volume. Topsides, cargo and weapons are loads.
Ends, paint, quarter windows, carvings and equipment positions are project designs.
"""
from timber_map import layout, rawdeck, PLANS
from loft import slice_mesh
import numpy as np
form=Form(variant)
depth,side=form.sheer,form.side
if iberian:
 from iberian_data import form_plan,port_rows
 _ship=form_plan(variant)
 _posts={}
else:
 _ship=PLANS[variant]
 _posts=layout(variant)
_code=_ship['catalogue']
_aft,_fore=_ship['breaks'][1:]
_upper,_,_main,_fo=_ship['decks']
_scale=max(.8,min(1.22,1/_ship['metres']))
# hull, weatherdeck, painted sheer, narrow fillet, gun-lid, rail, rail height
_paint={
 5:(0x553324,0xc99d6a,0x114358,0xf1d7a1,0x743321,0x322219,.80),
 6:(0x44271e,0xb78551,0x781f20,0xe7ae56,0x692320,0x281919,.90),
 24:(0xb2723b,0xc9a46a,0x116375,0xefe4b2,0x135863,0x562f21,.73),
 25:(0x8c452a,0xc4945f,0x1c494b,0xe8a835,0xa43723,0x512824,.89),
 26:(0x633528,0xb2834b,0x982f24,0xf3c871,0x96251f,0x301d19,.65),
 0:(0x7d5134,0xb68755,0x803423,0xe2c488,0x78281e,0x4f3425,1.07),
 7:(0x94522d,0xc28d54,0x0c544c,0xf3c86a,0x963825,0x38261a,.93),
 8:(0x744127,0xb98750,0x183a66,0xe5ad4b,0x983821,0x35231d,.88),
 9:(0x8d482a,0xdbac73,0x184242,0xf6e5ba,0x78291c,0x402b21,.65),
 10:(0x88532e,0xc7955e,0x386056,0xeec66f,0x336056,0x493222,.78),
 11:(0x844126,0xbb905a,0x8e2a22,0xe8b64f,0xa43621,0x341c16,.79),
 12:(0x583d2b,0xb58b59,0x193854,0xe9cd93,0x25394f,0x33231a,.84),
 13:(0x482d20,0xae7d4e,0x1c353e,0xe6bc71,0x8c2821,0x251c18,.69),
 14:(0x35251d,0xc49d71,0x0b4849,0xe4b86e,0x74311c,0x261e19,.79),
 15:(0x33241f,0xb48756,0x102e4e,0xefba59,0x842a1c,0x211c1b,.83),
 16:(0x70432a,0xcc9e61,0x215545,0xe6d3a2,0x1b594f,0x32231d,.71),
 17:(0x7d402b,0xbd8d51,0x85261a,0xeeba61,0x882f1e,0x3e2e1d,.79),
 18:(0x684227,0xbf894f,0x22506a,0xe2d7a9,0x12435c,0x351e19,.82),
 19:(0x554132,0xb78a5a,0x173546,0xe9bc63,0x852922,0x29201a,.9)}
_body,_deck,_frieze,_leaf,_lid,_rail,_rh=_paint[_code]
def level(x):return rawdeck(_ship,x)+depth(x)
def deckHalf(x):return side(x,rawdeck(_ship,x),1)[2]
def _stations(a,b):
 return sorted(set([a,b]+[x for x in form.stations if a<x<b]+[i for i in range(-16,18,2 if far else 1)if a<i<b]))
def _segment(a,b,h,v,colour,offset=.04):
 for s in (-1,1):
  xs0=_stations(a,b)
  for l,r in zip(xs0,xs0[1:]):
   quad([side(l,h,s,offset),side(r,h,s,offset),side(r,v,s,offset),side(l,v,s,offset)],colour,13)
def _timber(a,b,h,r,colour):
 for s in (-1,1):
  path([side(x,h,s,r*.66)for x in _stations(a,b)],r,colour,13 if colour==_leaf else 0,4)
def _fence(a,b,h):
 _segment(a,b,h-.498,h-.063,_frieze,.064)
 _timber(a,b,h-.517,.05,_leaf)
 _timber(a,b,h-.04,.10,_rail)
 if _code in (0,8,11,15,19,25,26):
  _segment(a,b,h-.634,h-.548,_leaf,.067)
 for s in (-1,1):
  def at(x,y,o=0):return add(side(x,h,s,o),(0,y,0))
  height=_rh
  # Low solid furniture on fighting ships, open bulwarks on traders.
  if _code in (13,14,15,26):
   for l,r in zip(_stations(a,b),_stations(a,b)[1:]):
    quad([at(l,0),at(r,0),at(r,.34),at(l,.34)],_rail,0)
  n=max(1,round((b-a)/(1.28*_scale)))
  for j in range(n+1):
   x=a+(b-a)*j/n
   if not far or j%2==0 or j==n:rod(at(x,0),at(x,height),.061,_rail,0,4)
   if _code in (0,7,8,11,15) and j<n:
    mid=x+(b-a)/(2*n);delta=min(.34,(b-a)*.43/n)
    if _code in (0,26):
     tri([at(mid-delta,-.105,.126),at(mid,-.45,.126),at(mid+delta,-.105,.126)],cream if j%2 else _leaf,13)
    elif _code in (7,8) or j%2==0:
     quad([at(mid-delta,-.27,.104),at(mid,-.392,.104),at(mid+delta,-.27,.104),at(mid,-.15,.104)],_leaf,13)
     if not far:quad([at(mid-.122,-.27,.155),at(mid,-.335,.155),at(mid+.122,-.27,.155),at(mid,-.205,.155)],_lid,13)
  for frac,r,c in [(.47,.047,_rail),(1,.081,_rail),(1+.08/height,.037,_leaf)]:
   if far and frac!=1:continue
   path([at(x,height*frac)for x in _stations(a,b)],r,c,13 if c==_leaf else 0,4)
def _rise(a,b,h):
 if h<=_main:return
 vals=_stations(a,b)
 for x,y in zip(vals,vals[1:]):
  quad([side(x,h,-1),side(x,h,1),side(y,h,1),side(y,h,-1)],_deck,1)
  for s in (-1,1):
   quad([side(x,_main,s),side(y,_main,s),side(y,h,s),side(x,h,s)],_body,1)
 for x in (a,b):
  quad([side(x,_main,-1),side(x,_main,1),side(x,h,1),side(x,h,-1)],_body,1)
  if abs(x)<16:
   for s in (-1,1):
    rod(side(x,_main,s,.042),side(x,h,s,.042),.099,_rail,0,4)
 # Crossing ladders, on the low side of the step, not through a mast.
 delta=h-_main
 x,s=(b,1) if b<0 else (a,-1)
 if delta>.18:
  run=min(delta*.92,1.89)
  stair=0.
  if any(min(x,x+s*run)-.61<m<max(x,x+s*run)+.61 for m in _posts['masts']):
   stair=deckHalf(x)-.96
  n=max(2,int(delta/.27))
  for j in range(n):
   f=(j+.52)/n; u=x+run*s*f
   box((u,depth(u)+h-delta*f-.073,stair),(run/n+.082,.149,.95),_deck,1)
  for k in (-1,1):
   z=stair+k*.49
   p=(x,h+depth(x),z);q=(x+run*s,_main+depth(x+run*s),z)
   rod(p,q,.061,_rail,0,4)
   if delta>1.18:
    for pt in (p,q):rod(pt,add(pt,(0,.66,0)),.051,_rail,0,4)
    rod(add(p,(0,.66,0)),add(q,(0,.66,0)),.057,_rail,0,4)
def _light():
 x,y,r=_posts['lamps']
 for s in [-1,1]:
  z=s*r
  rod((x,level(x),z),(x,y-.256,z),.068,_rail,0,6)
  rod((x,y-.26,z),(x,y+.24,z),.167,0xffc875 if _code==14 else 0xffca81,13,7,.205,cap=True)
  for h,R in ((-.28,.18),(.215,.219)):
   rod((x,y+h,z),(x,y+h+.068,z),R,brass,2,7,cap=True)
  rod((x,y+.274,z),(x,y+.541,z),.255,_frieze,13,7,.04,cap=True)
  if not far:
   for i in range(4):
    p=(x+.167*cos(.5*pi*i),y-.228,z+.167*sin(.5*pi*i))
    rod(p,add(p,(0,.475,0)),.018,iron,2,4)
def _window(x,y,z,w,h,s,arch=False):
 # Local X follows the sill. Set s=0 to face aft.
 def t(i,j,d):return (x+i if s else x-d,y+j,z+d*s if s else z+i)
 for mul0,col,o in [(1,_rail,.01),(.91,_leaf,.034),(.79,0x10232d,.05)]:
  a=w*.5*mul0;b=h*.5*mul0
  quad([t(-a,-b,o),t(a,-b,o),t(a,b,o),t(-a,b,o)],col,13)
 if not far:
  rod(t(0,-b,.067),t(0,b,.067),.027,oak,0,4)
  rod(t(-a,.04,.066),t(a,.04,.066),.031,_leaf,13,4)
  if arch:
   path([t(a*cos(pi*i/6),b+.217*sin(pi*i/6),.056)for i in range(7)],.045,_leaf,13,4)
def _transom():
 if lateenHull:return lateenStern()
 if _code==14:return stern14()
 if _code==15:return royal_stern()
 # Sloping Gulf tombstone, projecting gallery, arcaded transom and
 # low taffrail have independent sections rather than one scaled cabin.
 y=level(-17)
 width=deckHalf(-17)
 if _code in (24,25):
  broad=_code==25
  rows=[(-16.85,y-1.61,width*.94),(-17.25,y-.74,width*1.18),
        (-17.72 if broad else -17.47,y+.18,width*1.28),
        (-18.04 if broad else -17.69,y+(.96 if broad else .77),width*(1.21 if broad else 1.08))]
  def at(k,u,d=0):
   x,h,w=rows[k];rise=((.39 if broad else .59)*abs(u)**2 if k==3 else .16*abs(u)**2)
   return x-d,h+rise,w*u
  for i in range(3):
   for j in range(10):
    t0=-1+j*.2;t1=t0+.2
    quad([at(i,t0),at(i,t1),at(i+1,t1),at(i+1,t0)],_frieze if i==2 else _body,13 if i==2 else 1)
   path([at(i+1,j*.2-.99,.032)for j in range(11)],.083,_leaf if i!=1 else _rail,13,5)
  for s in (-1,1):
   path([at(k,s)for k in range(4)],.118,_rail,0,5)
   for k in range(3):
    quad([at(k,s),at(k+1,s),side(-15.73,_upper-.4+.51*k,s),side(-15.73,_upper-.91+.51*k,s)],_body,1)
   a=at(3,s)
   rod(a,add(a,(-.22,.63,0)),.092,_rail,0,6,.045,cap=True)
   rod(add(a,(-.19,.48,0)),add(a,(-.23,.651,0)),.106,_leaf,13,6,.062,cap=True)
   for i in range(3 if broad else 2):
    x=-15.84+i*1.32
    _window(x,level(x)-1.12,s*deckHalf(x)+.16*s,.98,.73,s)
  for k in range(9):
   u=(k-4)/4.7
   def m(a,b):return lerp(at(2,a,.053),at(3,a,.053),b)
   quad([m(u-.094,.47),m(u,.85),m(u+.094,.47),m(u,.12)],cream if k%2 else _leaf,13)
 elif _code==26:
  # Xebec's narrow stern carries an open flying platform on curved knees.
  back=-19.12
  for s in [-1,1]:
   a=side(-16.86,_upper,s);b=(back,y+.33,1.97*s)
   quad([a,b,(back,y+.33,0),(-16.86,a[1],0)],_deck,1)
   for h in (0,.55):
    path([add(a,(0,h,0)),add(b,(0,h,0)),(back,y+.33+h,0)],.092,_frieze,13)
   path([side(-15.91,_main-.49,s),(-17.68,y-.61,s*1.29),b],.129,_rail)
   rod(b,add(b,(0,.57,0)),.074,_leaf,13)
   for u in (.22,.44,.66,.88):
    p=lerp(a,b,u)
    rod(p,add(p,(0,.55,0)),.051,wood,0,4)
    line(add(p,(0,.54,0)),(-15.1,level(-15.1),s*2.23),.023,hemp,1)
 elif _code==7:
  # Curved Dutch tuck, with a small curved loft above the narrow stern.
  for s in (-1,1):
   q=[side(x,_upper,s,.16)for x in (-16.96,-16.5,-16.,-15.,-14.,-13.)]
   for dy,col in ((.02,_leaf),(-.44,_frieze),(-1.59,_leaf)):
    path([add(p,(0,dy,0))for p in q],.09,col,13,5)
   for i in range(2):
    x=-15.793+i*1.208
    quarterLights34(x,_upper-1.036,s,.963,.738)
  for h,r in ((-.04,.16),(-1.42,.117)):
   p=side(-17,_upper+h,1,.12)
   path([(-17-.22*(1-i*i/16.),p[1],p[2]*i/4)for i in range(-4,5)],r,_leaf,13)
  rod((-17.1,y-.75,0),(-17.41,y-.75,0),.48,_frieze,13,10,.39,cap=True)
  rod((-17.41,y-.75,0),(-17.44,y-.75,0),.28,_leaf,13,8,cap=True)
 elif _code==0:
  # Timber sterncastle. Tall open struts and solid notched parapets.
  for i in range(8):
   v=(i-3.5)*.55
   box((-17.42,y+.42,v),(.16,.94,.545),oak)
   if not i%2:box((-17.42,y+1.,v),(.18,.38,.54),_frieze,13)
  box((-17.16,y-.1,0),(.69,.24,4.67),_rail)
  for s in (-1,1):
   for i in range(3):
    x=-16.72+1.83*i
    a=side(x,_main,s);b=side(x,_upper,s,.09)
    rod(a,b,.17,_rail,0,4)
    rod(lerp(a,b,.47),side(x+.72,_upper,s,.09),.12,_rail,0,4)
   path([side(-15,-.2,s),(-17.4,y-.15,s*2.01)],.16,_rail,0,4)
   for j in range(6):
    x=-16.78+.85*j
    p=side(x,_upper,s,.116)
    box(add(p,(0,.55,0)),(.70,1.04,.13),_body)
    if not j%2:box(add(p,(0,1.16,0)),(.71,.28,.14),_frieze,13)
 else:
  rich=_code in (8,15,19)
  rows=2 if _code in (8,15) else 1
  count={8:7,9:3,10:5,11:4,12:5,13:3,14:5,15:8,16:3,17:4,18:5,19:6}[_code]
  ext={8:.89,9:.16,10:.38,11:.27,12:.52,13:.18,14:.49,15:1.12,16:.19,17:.33,18:.56,19:.82}[_code]
  x0=-17.-ext
  pitch=1.016 if rich else .878
  gallery=(rows*pitch+.28)
  for i in range(rows):
   z=width*(1.03+.055*i)
   yy=y-i*pitch
   front=x0+.13*i
   box((front+ext*.51,yy-.53*pitch,0),(ext*1.11,pitch*1.08,z*2),_frieze,13)
   for h,r,c in ((.0,.095,_leaf),(-pitch+.067,.065,_rail)):
    box((front-.043,yy+h,0),(.144,r,z*2+.19),c,13)
   step=2*z/(count+.32)
   for k in range(count):
    _window(front-.083,yy-.545*pitch,(k-(count-1)*.5)*step,step*.91,pitch*.71,0,rich)
   for sign in (-1,1):
    for k in range(3 if rich else 1):
     xx=-16.52+k*.871
     if fleetHull:
      quarterLights34(xx,_upper-.61*pitch-i*pitch,sign,.824,.719)
      continue
     pt=side(xx,_upper-.61*pitch-i*pitch,sign,.125)
     # A narrow projecting bay avoids clipping the rounded afterbody.
     box(pt,(.82,.781,.23),_frieze,13)
     _window(xx,pt[1],pt[2]+.127*sign,.75,.656,sign)
    for k in range(2 if rich else 1):
     pt=(front,yy-.03,k*.16*sign+sign*z)
     rod(pt,add(pt,(.13,-pitch,0)),.086,_leaf,13,5)
   if i==rows-1:
    for sign in (-1,1):
     for v in (.43,.84):
      rod((front+.17,yy-pitch,z*v*sign),(-16.85,yy-pitch-.56,z*v*.67*sign),.144,_rail,0,4)
  # Arched transom crown above a flat gun sill.
  h={8:1.30,9:.63,10:.8,11:.67,12:.84,13:.54,14:.78,15:1.12,16:.66,17:.77,18:.91,19:.97}[_code]
  def cap(t):
   return x0-.073,y+h*(1.-.36*t*t),t*width*1.082
  for i in range(12):
   p=cap((i-6)/6);q=cap((i-5)/6)
   quad([p,q,(q[0],y,q[2]),(p[0],y,p[2])],_frieze,13)
   rod(p,q,.051,_leaf,13,4)
  rod((x0-.08,y+h*.48,0),(x0-.17,y+h*.48,0),h*.42,_leaf,13,9,cap=True)
  if rich:
   for sign in (-1,1):
    for k in range(3):
     path([(x0-.124,y+h*(.42+.18*sin(t*pi)),sign*(.45+t*(width-.53)))for t in [k/3,(k+.5)/3,(k+1)/3]],.060,_leaf,13,4)
 _light()

def _bow():
 # Bulkhead, knees, cutwater and stem shoe, clear of the bowsprit.
 h=level(18)
 stem=[(form.stem(y)+.033,y,0)for y in form.stem_heights()]
 path(stem,.114,_rail,0,6)
 rod((form.stern(form.heel_y),form.heel_y,0),stem[0],.11,_rail,0,5)
 reach,up={24:(1.53,1.42),25:(2.05,1.67),26:(2.56,1.04),0:(.49,1.45),7:(.78,.95),8:(1.44,1.31),
 9:(.86,.68),10:(.77,.79),11:(1.28,.68),12:(.99,.90),13:(1.34,.54),14:(1.58,.97),15:(1.94,1.25),
 16:(.97,.66),17:(1.42,.77),18:(1.31,.95),19:(1.84,1.085)}[_code]
 if _code==14:reach,up=4.36,1.52
 if _code==15:reach,up=4.63,1.66
 tip=(18.+reach,h+up,0)
 for s in (-1,1):
  def strake(t):
   return (18+reach*t,h+up*t**1.47,.108*s)
  pts=[strake(i*.125) for i in range(9)]
  path(pts,.069,_leaf if s==1 else _rail,13)
  for a,b in zip(pts,pts[1:]):
   quad([a,b,(b[0]-.22,b[1]-.32,b[2]),(a[0]-.22,a[1]-.32,a[2])],_frieze,13)
  a=side(16.14,_fo,s)
  path([a,(17.55,h+.209,s*.698),(tip[0]-.38,tip[1]-.25,s*.265),tip],.089,_rail,0,5)
  if _code in (8,12,13,14,15,17,18,19,26):
   a=add(side(15.84,_fo,s),(0,-.46,0))
   path([a,(17.81,h-.25,s*.612),(tip[0]-.38,tip[1]-.48,s*.237),tip],.074,_leaf,13,4)
   for j in range(4):
    t=j*.26
    a=(17.61+t*(reach+.06),h+.19+t*(up-.405),(.71-.49*t)*s)
    rod(a,add(a,(.09,-.45,0)),.053,_leaf,13,4)
  # Anchor, cathead and flukes.
  x=13.93
  p=side(x,_fo,s,.86)
  p=add(p,(0,.50,0))
  rod(add(p,(0,0,-1.13*s)),add(p,(0,0,.14*s)),.123,_rail,0,5,cap=True)
  q=add(p,(-.49,-1.95,0))
  rod(p,q,.105,iron,2,6)
  rod(add(p,(-.86,-.32,0)),add(p,(.63,-.65,0)),.087,oak,0,5)
  for d in (-1,1):
   f=add(q,(d*.81,.58,0))
   path([q,add(q,(d*.54,.19,0)),f],.079,iron,2,5)
   tri([f,add(f,(-.234,-.109,0)),add(f,(.091,-.226,0))],iron,2)
 if _code in (0,24,25):
  rod(add(tip,(-.087,-.18,0)),add(tip,(.04,.15,0)),.17,_leaf,13,7,.091,cap=True)

def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  colour=_body if h>=0 else tint(_body,.66)
  quad(q,_deck if part=='deck' else tint(colour,[.98,1.035,.94,1.,.92,1.048][i%6]),1)
 form.shell(panel,far)
 start('01b • Working decks')
 _rise(-17.,_aft,_upper)
 _rise(_fore,18.,_fo)
 start('02 • Sheer, cap rails and gun strakes')
 _timber(-17,18,.113,.118,_rail)
 _timber(-17,18,.285,.052,_leaf)
 if lateenHull:
  lateenStrakes()
 elif _code==0:
  # The upper edge of each lapstrake stands proud of the one beneath.
  for j in range(10):
   h=.305+j*.306
   for s in [-1,1]:
    v=_stations(-17,18)
    for x,t in zip(v,v[1:]):
     quad([side(x,h,s,.02),side(t,h,s,.02),side(t,h+.313,s,.126),side(x,h+.313,s,.126)],tint(_body,1+.043*(j%3)),1)
    path([side(x,h+.306,s,.14)for x in v],.022,_rail,0,4)
 elif _code in (8,13,14,15,16,17,18,19,26):
  # Continuous gun wales bypass the lids rather than covering the muzzles.
  for y in sorted(set(g[1]for g in _ship['guns'])):
   if _code in (14,15):
    _timber(-14.42,14.6,y+.553,.044,0x57361f)
    _timber(-16.87,17.4,y-.79,.128,_rail)
    _timber(-16.95,17.76,y-.59,.046,_leaf)
   else:_segment(-13.8,13.94,y-.811,min(y+.53,_main-.51),_leaf if _code in (8,14,15,19) else _frieze,.034)
   _timber(-16.98,17.7,y-.81,.093,_rail)
 else:
  _segment(-17,18,.618,.875,_frieze,.051)
  _timber(-17,18,.888,.049,_leaf)
 for a,b,H in [(-17.,_aft,_upper),(_aft,_fore,_main),(_fore,18.,_fo)]:
  if _code in (14,15) and a==_fore:
   begin,end=layouts['bow']['railBreak']
   _fence(a,begin,H)
   start('Removable bow rail')
   _fence(begin,end,H)
   start('Cap to stem')
   _fence(end,b,H)
  else:_fence(a,b,H)
  if not far:
   for s in (-1,1):
    for j in range(1,int((b-a)/2.43)+1):
     x=a+(b-a)*j/(1+int((b-a)/2.43))
     if lateenHull or _code in (14,15) or any(abs(x-q)<1.87 for q,_ in _ship['guns']):continue
     path([side(x,h,s,.072) for h in [.16,.67,(H-.42)*.63,H-.50]],.066,_rail,0,4)
 start('03 • Stern house and quarter lanterns')
 _transom()
 start('04 • Stem joinery, ground tackle and rudder')
 _bow()
 if _code==15:royal_work()
 if _code==14:work14()
 build_rudder(form,steer,far=far)

def _cask(x,z):
 p=(x,level(x)-.023,z)
 for a,b,r,R in [(0,.45,.30,.37),(.45,.91,.37,.30)]:rod(add(p,(0,a,0)),add(p,(0,b,0)),r,_body,1,8,R,cap=True)
 for h,r in [(.14,.338),(.746,.339)]:
  rod(add(p,(0,h,0)),add(p,(0,h+.076,0)),r,iron,2,8)
def _holds():
 start('07 • Hatch coamings, tiller and grating')
 x,y,z=_posts['helm']
 box((x,y+.072,z),(.36,.165,.37),oak)
 for x,y,a,b in _posts['hatches']:
  box((x,y+.094,0),(a*2,.219,b*2),_rail)
  for s in (-1,1):
   box((x,y+.262,s*(b-.086)),(a*2,.144,.171),oak)
   box((x+s*(a-.088),y+.25,0),(.177,.16,2*b),oak)
   if not far:
    for u in (-.64,.64):
     box((x+a*u,y+.338,s*(b-.077)),(.187,.031,.171),brass,2)
  n=5 if far else int(8*a)
  for j in range(n):
   box((x+(a-.17)*(2*(j+.5)/n-1),y+.251,0),(.104,.082,2*b-.302),_deck)
  if not far:
   for j in range(4):
    box((x,y+.231,(b-.17)*(j-1.5)*.48),(2*a-.316,.086,.088),wood)
 for i,(x,y,a,b) in enumerate(_posts['hatches']):
  if _code in (5,6,13,14,15) and i:break
  start('Cargo '+str(i+1))
  z=b+.67
  if z+.58>min(deckHalf(x+.7),deckHalf(x-.7))-.31:z=deckHalf(x)-1.08
  for s in (-1,1):
   if s==(1 if not i else -1):
    _cask(x-.36,z*s);_cask(x+.38,z*s)
    continue
   p=(x,y+.406,z*s)
   box(p,(1.63,.878,.945),_body,1)
   box(add(p,(0,.412,0)),(1.71,.118,.98),_frieze)
   for dx in (-.43,.43):
    path([add(p,(dx,h,j))for h,j in [(-.379,-.521),(.516,-.476),(.516,.476),(-.379,.521)]],.037,hemp,3,4)
def _chaser(x,z,d,fixed=False):
 y=level(x); height=1.24 if fixed else 1.51
 if fleetHull:
  a=(x-d*.405,y+height-.171,z)
  b=(x+d*(2.47 if fixed else 3.26),max(level(18*d if d>0 else -17)+_rh+((1.25 if _code==8 and d<0 else .89) if not fixed else .402),y+height+.21),z)
  gun34(a,b,.158 if fixed else .227,(x,y,z))
  return
 box((x,y+.312,z),(1.064,.596,.519),oak)
 for h in (-1,1):
  box((x,y+.848,z+h*.233),(.854,.95,.121),_rail)
  rod((x,y+height-.13,z+h*.139),(x,y+height-.13,z+h*.33),.109,brass,2,5,cap=True)
 a=(x-d*.405,y+height-.171,z)
 b=(x+d*(2.47 if fixed else 3.26),max(level(18*d if d>0 else -17)+_rh+((1.25 if _code==8 and d<0 else .89) if not fixed else .402),y+height+.21),z)
 R=.158 if fixed else .227
 rod(a,b,R,0x55473b,2,8,R*.67,cap=True)
 for t in (.034,.33,.93):
  rod(lerp(a,b,t),lerp(a,b,t+.042),R*(1.09-.28*t),brass,2,7)
 rod(b,lerp(a,b,1.01),R*.47,0x1b1815,0,7,cap=True)
def fittings():
 _holds()
 if lateenHull:
  lateenFittings()
  return
 if _ship['batteries']==0:
  start('08 • Standard pair of light guns')
  for s in (-1,1):_chaser(14.56,.646*s,1,True)
 if fleetHull:pass
 elif iberian or variant in ('line','frigate'):shellArmor()
 else:legacyBelts()
 for ix,d in enumerate((1,-1)):
  if _code in (5,6,14,15):continue # common port shop below
  start('Ports '+str(ix))
  _chaser(15.48 if d>0 else -15.99,0,d)
 start('Ports 2')
 high=min(1.66,_main-.48)
 a=(form.stem(high)-.39,high,0)
 b=(19.77,high+.526,0)
 rod(a,b,.20,iron,2,8,.076,cap=True)
 rod(lerp(a,b,.81),add(b,(.27,.05,0)),.146,brass,2,7,.019,cap=True)

def _gunRibbon(skin,bank,h,stations):
 # Cut closed square ports to the *local* sweep of the ship, including
 # its tumblehome. Hinges, timber, strap and iron shadow are independent.
 if not stations:return
 def rib(dy):
  xx=slice_mesh(skin,h+dy)
  return lambda x:np.interp(x,xx[:,0],xx[:,1])
 curves={y:rib(y)for y in [-.461,-.379,-.218,.238,.382,.461]}
 for x in stations:
  for s in (-1,1):
   def edge(dx,dy,d):return (x+dx,h+dy,s*(curves[dy](x+dx)+d))
   def shield(l,r,b,t,d,c):
    quad([edge(l,b,d),edge(r,b,d),edge(r,t,d),edge(l,t,d)],c,13)
   # A darker coaming, red-brown planks and the pale hinge shoulders.
   shield(-.455,.455,-.461,.461,.217,0x1d1815)
   shield(-.387,.387,-.379,.382,.234,0x211915 if _code==15 else 0x44201a if _code!=8 else 0x622a20)
   shield(-.383,.383,.238,.382,.249,_lid)
   if not far:
    shield(-.358,.358,-.379,-.218,.248,0x2a211d)
    for u in (-.247,.247):
     shield(u-.035,u+.035,-.218,.461,.252,0x161819)
     rod(edge(u-.079,.382,.273),edge(u+.079,.382,.273),.043,brass,2,4)

def _framing(skin):
 if _code not in (8,14,15):return
 start('06 • Closed gun ports')
 if _code==15:
  _gunRibbon(skin,0,_ship['guns'][0][1],[-13.10,-11.67,-10.24,-8.81,-3.21,-1.60,0.,1.60,3.21,8.81,10.24,11.67,13.10])
  _gunRibbon(skin,2,_ship['guns'][2][1],[-12.52,-10.93,-9.58,-8.48,-2.98,-1.,1.,2.98,8.48,9.58,10.93,12.52])
 else:
  _gunRibbon(skin,0,_ship['guns'][0][1],[-12.75,-11.24,-9.73,-1.235,0.,1.235,9.73,11.24,12.75])

def broadside():
 if _code in (14,15):return batteries15()
 global fixture
 pins=[]
 skin=np.frombuffer(next(iter(parts.values())),dtype='6f4')[:,:3].astype(float)
 _framing(skin)
 for bank,(x,y) in enumerate(_ship['guns']):
  rib=slice_mesh(skin,y)
  pitch=1.24 if _code==15 else 1.10
  if _code in (8,14,15):
   start('Shutter '+str(bank))
   _gunRibbon(skin,bank,y,[x-pitch,x,x+pitch])
  start('Battery '+str(bank))
  for u in (x-pitch,x,x+pitch):
   for s in (-1,1):
    p=(u,y,s*(float(np.interp(u,rib[:,0],rib[:,1]))+.239))
    idx=len(pins);pins.append(p)
    def at(dy,dz,dx=0):return add(p,(dx,dy,dz*s))
    fixture=idx,0
    box(p,(.906,.936,.308),_rail)
    box(at(0,.166),(.777,.78,.037),0x120e0b)
    if not far:
     for t in (-1,1):
      box(at(t*.422,.168),(.91,.077,.064),_leaf,13)
      box(at(0,.169,.414*t),(.077,.791,.064),_leaf,13)
    fixture=idx,11
    box(at(.50,.65),(.854,.067,.851),_lid,13)
    if not far:
     for dx in (-.259,.259):box(at(.549,.647,dx),(.047,.036,.786),iron,2)
    fixture=idx,10
    rod(at(0,-.086),at(0,1.),.184,0x514839,2,9,.142,cap=True)
    rod(at(0,.927),at(0,1.04),.168,brass,2,9,.146,cap=True)
    rod(at(0,1.037),at(0,1.051),.105,0x151516,0,7,cap=True)
    fixture=None
 if not far:
  with (root/(variant+'Ports.inc')).open('w')as out:
   print('constant float3 %sMount[]={'%variant,file=out)
   for p in pins:print('float3(%.6f,%.6f,%.6f),'%p,file=out)
   print('};',file=out)


def legacyBelts():
 for layer,lo,hi in [(1,form.heel_y*.466,.37),(2,.37,_main-.61)]:
  start('Armor '+str(layer))
  def belt(h):
   a=[side(x,h,-1,.125)for x in _stations(-17,18)]
   stern,bow=a[0],a[-1]
   a.append((bow[0]+.193,bow[1],0))
   a.extend(side(x,h,1,.125)for x in reversed(_stations(-17,18)))
   a.extend((stern[0]-.144*(1-t*t),stern[1],-t*stern[2])for t in (.68,.34,0,-.34,-.68))
   return a+[a[0]]
  n=(4 if layer==2 else 3) if far else (7 if layer==2 else 5)
  for j in range(n):
   a=belt(lo+(hi-lo)*j/n);b=belt(hi if j+1==n else lo+(hi-lo)*(j+1)/n)
   for i in range(len(a)-1):
    quad([a[i],a[i+1],b[i+1],b[i]],tint(0x48535b,.91+.025*((i+2*j)%8)),9)
  if not far:path(b,.029,iron,2,4)
