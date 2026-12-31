"""A single bore profile and local mount frame for deck and hull guns.
Loaded into the existing loft. X forward, Y up. The rig owns the surface
and the ram / sail combinations; the mount owns the pivot and travel."""

def fit_gun(idx,pivot,normal,deck=None):
 global fixture
 # Axis-aligned ship fixtures; the runtime trains around this same origin.
 assert normal in ((1,0,0),(-1,0,0),(0,0,1),(0,0,-1))
 if deck:
  deck_shoe(idx,pivot,normal,deck)
  slide[idx]=(1.,deck['slope'],deck.get('runIn',.34),deck.get('kick',.3834))
 fixture=idx,10
 try:
  turned_tube(pivot,normal,deck)
 finally:
  fixture=None

def turned_tube(origin,axis,deck,material=10):
 x,y,z=origin
 def p(a,r,w):
  if deck:
   w=.88*w if w<0 else w+deck['extension']*min(1,w/.62)
  # The small Sekibune fires from a narrow projecting shelf. Keep the
  # full muzzle and bore, reduce only the length behind the pivot.
  if (variant=='seki' or (fleetHull and sweeper)) and not deck and w<0:w*=.24
  # Keep the historic radial seam for side guns.
  dx=r*cos(a)
  return (x+axis[0]*w+abs(axis[2])*dx,y+r*sin(a),z+axis[2]*w-axis[0]*dx)
 n=10 if far else 20
 profile=[(-1.33,.035),(-1.28,.074),(-1.19,.06),(-1.13,.166),(-1.02,.216),
   (-.975,.221),(-.939,.194),(-.86,.193),(-.82,.204),(-.778,.185),
   (-.47,.177),(-.437,.184),(-.394,.166),(-.067,.148),(-.048,.159),(-.011,.16),
   (.017,.148),(.394,.119),(.428,.134),(.452,.136),(.474,.119),
   (.625,.116),(.731,.141),(.749,.151),(.796,.152),(.824,.142),(.827,.086),(.803,.078),(.263,.071)]
 if far:profile=[profile[i] for i in [0,4,9,13,16,17,19,20,21,23,24,25,26,27,28]]
 for a,b in zip(profile,profile[1:]):
  col=0x100e0d if a[0]>.80 and a[1]<.09 else 0x786650 if a[0] in (.428,-.048,.749,.824) else 0x3c3937
  for j in range(n):
   t=j*2*pi/n;u=(j+1)*2*pi/n
   quad([p(t,a[1],a[0]),p(u,a[1],a[0]),p(u,b[1],b[0]),p(t,b[1],b[0])],col,material)
 for j in range(n):
  tri([p(0,0,.263),p(2*pi*j/n,.071,.263),p(2*pi*(j+1)/n,.071,.263)],0x050403,material)


# One row per hardpoint. x=1 selects an exposed sliding bed, x=0 a port.
deck_start=56 if variant=="galleon" else 12 if variant=="coaster" else 24
slide=[(0.,0.,0.,0.)]*(deck_start+(2 if east else 4))
def deck_shoe(idx,pivot,normal,setting):
 global fixture
 x,y,z=pivot; height=setting['height'];base=y-height;slope=setting['slope']
 ironTone=0x322f2c; bronze=0xa07643; edge=0x594a37
 def at(dx,h,dz=0):
  return (x-normal[0]*dx+normal[2]*dz,y+h,z-normal[2]*dx-normal[0]*dz)
 def foot(dx,h,b):return at(dx,-height-slope*dx+h,b)
 # Two bolted runners follow the deck camber. Keep the underside in the deck.
 for sideSign in (-1,1):
  b=.263*sideSign
  rod(foot(-.35,.035,b),foot(.89,.035,b),.073,ironTone,2,5,cap=True)
  if not far:
   for t in (-.31,.82):
    rod(foot(t,.065,b),foot(t,.125,b),.045,bronze,2,6,.031,cap=True)
 # Saddle (12) shares run-in and yaw. The trunnions carry barrel elevation.
 fixture=None if idx is None else (idx,12)
 ring=6 if far else 10
 rod(at(0,-height),at(0,-.58),.354,0x32251b,0,ring,.278,cap=True)
 if not far:
  rod(at(0,-height+.052),at(0,-height+.098),.369,edge,2,ring,.353)
  for s in (-1,1):
   rod(at(0,-height+.08,.348*s),at(0,-.57,.262*s),.027,bronze,2,4)
 rod(at(0,-.61),at(0,-.555),.346,bronze,13,ring,cap=True)
 rod(at(0,-.56),at(0,-.394),.346,ironTone,2,ring,.305,cap=True)
 rod(at(0,0,-.36),at(0,0,.36),.085,ironTone,2,ring,cap=True)
 for v in (-1,1):
  k=v*.26
  rod(at(0,-.47,k),at(0,.04,k),.146,ironTone,2,6,.102,cap=True)
  rod(at(0,0,v*.32),at(0,0,v*.383),.117,bronze,2,ring,.09,cap=True)
  if not far:
   rod(at(0,0,v*.38),at(0,0,v*.41),.057,ironTone,2,6,.04,cap=True)

 fixture=None

def write_table(kind,values):
 name=variant+kind
 with (root/(name+'.inc')).open('w') as f:
  vector='float'+str(len(values[0]))
  print('constant '+vector+' '+name+'[]={',file=f)
  for row in values:print(vector+'('+','.join('%.6f'%v for v in row)+'),',file=f)
  print('};',file=f)

