"""Iberian pair. One raked, flat transom with mitred returns, a short after
castle on the light vessel and two receding tiers on the larger galleon."""
big=variant=='galleon'
outfitIB=json.loads((root/(variant+'.outfit.json')).read_text())
blue,leaf,shade=_frieze,_leaf,0x93532c
ivory,indigo=0xf4e0b4,0x153548
tawny=0xb77336
trim=0xf5bd60 if big else 0xdca759
dark=0x2f1b12
masts=list(rigStation(variant)['x'])
aftBase=level(-17)
hc=outfitIB['pilot']
_posts=dict(helm=(hc[0],level(hc[0]),hc[1]),lamps=outfitIB['lamp'],masts=masts,
 hatches=[(x,level(x),.99,.95) for x in [-4.35,3.3,6.9]])
def atdeck(x,h,s,t=0):return add(side(x,h,s,.085),(0,t,0))
def frieze(a,b,h):
 _fence(a,b,h)
 n=max(2,int((b-a)*1.04))
 for s in (-1,1):
  for i in range(n):
   def pt(u,v,ofs=.145):return add(side(a+(b-a)*(i+u)/n,h,s,ofs),(0,v,0))
   # Paired ochre and bone lozenges run with the sheer.
   if h!=_main:
    quad([pt(.01,-.26),pt(.5,-.45),pt(.99,-.26),pt(.5,-.075)],trim if big else ivory,13)
    if not far:quad([pt(.23,-.26,.165),pt(.5,-.381,.165),pt(.77,-.26,.165),pt(.5,-.138,.165)],blue,13)
   else:
    tri([pt(.1,-.1),pt(.48,-.43),pt(.93,-.10)],ivory if i%2 else trim,13)
   if not far:
    rod(pt(.5,.13,.0),pt(.5,.54,.0),.032,dark,0,4)
    rod(pt(.5,.44,.0),pt(.5,.54,.0),.053,trim,13,4,.029)
  path([atdeck(x,h,s,.025) for x in _stations(a,b)],.043,trim,13,4)
def palace():
 rows=2 if big else 1; bays=7 if big else 5
 half=2.94 if big else 2.32
 after=-18.14 if big else -17.71
 sill=aftBase-rows*1.47-.25
 # Ceiling, cornice, sash and window frames share this one corner curve.
 def back(u,v,o=0):
  t=u*2-1
  return (after+.205*t*t-.203*v-o,sill+1.47*v+.044*t*t,t*(half-.057*v))
 def wall(face,n):
  def pt(t,y,o=0):return face(t,y,o)
  for i in range(n):
   def P(t,h,d=0):return pt((i+t)/n,h,d)
   for j in range(rows):
    def W(t,h,d=.018):return P(t,j+h,d)
    quad([W(0,0,0),W(1,0,0),W(1,1,0),W(0,1,0)],blue,13)
    for inset,b,t,d,c in [(.061,.081,.923,.034,tawny),(.11,.126,.876,.065,dark),(.144,.167,.815,.092,0x214753)]:
     quad([W(inset,b,d),W(1-inset,b,d),W(1-inset,t,d),W(inset,t,d)],c,13)
    if not far:
     for t in (.37,.63):rod(W(t,.145,.096),W(t,.85,.096),.018,trim,13,4)
     for v in (.38,.63):rod(W(.13,v,.10),W(.87,v,.10),.019,trim,13,4)
     curve([W(.09,.68,.121),W(.1,.99,.121),W(.89,.99,.121),W(.91,.68,.121)],.035,trim,13,8)
    for f in (0,1) if i==n-1 else (0,):
     rod(W(f,.013,.077),W(f,.991,.077),.078,oak,0,6,.060)
     for h in (.08,.87):rod(W(f,h,.082),W(f,h+.048,.082),.092,trim,13,6)
   for j in range(rows+1):
    rod(P(0,j,.074),P(1,j,.074),.11,dark,0,6)
    rod(P(0,j+.024,.166),P(1,j+.024,.166),.045,leaf,13,6)
   # Bracketed sill. The stock remains free on the centreline.
   if abs(P(.5,0)[2])>.35:
    q=P(.5,0,.18)
    r=P(.5,0,-.91)
    curve([q,add(q,(0,-.43,0)),add(r,(0,-1.17,0)),add(r,(.35,-1.41,0))],.102,oak,0,6)
 wall(back,bays)
 for s in (-1,1):
  def wing(t,v,o=0):
   a=back(1 if s==1 else 0,v)
   b=side(-13.5 if big else -14.8,_upper,s,.18)
   return (a[0]+(b[0]-a[0])*t,a[1]-t*(1.06 if big else .51),a[2]+t*(b[2]-a[2])+s*(o+.14*sin(t*pi)))
  wall(wing,5 if big else 3)
  for v,h in [(0,_main-.44),(rows,_upper)]:
   for i in range(6):
    def join(t):
     a=wing(t,v)
     return side(max(-17,a[0]),h,s,-.18)
    u=i/6;t=(i+1)/6
    quad([wing(u,v),wing(t,v),join(t),join(u)],_deck if v else dark,1)
  for v in range(rows+1):
   a=back(int(s>0),v,.166);b=wing(0,v,.166)
   curve([a,(a[0],a[1],b[2]),b],.057,leaf,13,4)
  if big:
   # Turn the projecting balcony into the quarter, including end posts.
   end=int(s>0)
   def turn(t,h):
    p=back(end,1+h,.30);q=wing(.136,1+h,.14)
    return (p[0]+(q[0]-p[0])*t*t,p[1]+(q[1]-p[1])*t,p[2]+(q[2]-p[2])*(2*t-t*t))
   for i in range(6):
    u=i/6;v=(i+1)/6
    quad([turn(u,0),turn(v,0),wing(v*.136,1),wing(u*.136,1)],oak,0)
    for h,r,c in [(0,.138,oak),(.46,.064,trim),(.5,.029,ivory)]:
     rod(turn(u,h),turn(v,h),r,c,13,5)
    rod(turn(u,0),turn(u,.49),.056 if not i else .032,trim,13,5)
  # A turned post closes the mitred cornice.
  rod(wing(0,0,.065),wing(0,rows,.065),.118,trim,13,7)
 for i in range(16):
  a=i/16;b=a+.0625
  for v,h in [(0,_main-.44),(rows,_upper)]:
   def inner(t):return (-16.89,h+depth(-17),(2*t-1)*deckHalf(-17))
   quad([back(a,v),back(b,v),inner(b),inner(a)],_deck if v else dark,1)
  if big:
   for y,d,r,c in [(0,.25,.178,oak),(.46,.30,.064,trim),(.5,.30,.029,ivory)]:
    rod(back(a,1+y,d),back(b,1+y,d),r,c,13,5)
   rod(back(a,1,.3),back(a,1.45,.3),.046,trim,13,5)
   if not far:
    for u in [a+.02,a+.041]:rod(back(u,1,.30),back(u,1.46,.30),.025,tawny,13,4)
   quad([back(a,1),back(b,1),back(b,1,.34),back(a,1,.34)],oak,0)
 # Pierced upper rail. A central stepped castle or a star enclosed by a rope.
 def crown(t,y):return back(t,rows+y/1.47,.032)
 for a,b,n in [(0,.115,2),(.385,.615,4),(.885,1,2)]:
  for j in range(n):
   u=a+(b-a)*j/n;t=u+(b-a)/n
   for y in (.17,1.13):rod(crown(u,y),crown(t,y),.065,leaf,13,5)
   for f in (u,t):rod(crown(f,.03),crown(f,1.13),.052,oak,0,5)
   if a>.2 and b<.8:
    quad([crown(u,0),crown(t,0),crown(t,1.18),crown(u,1.18)],blue,13)
 for s in [-1,1]:
  t=.385 if s<0 else .615
  def arch(u):return crown(.5+(t-.5)*u,1.18+.37*cos(u*pi/2))
  for i in range(7):
   p=arch(i/7);q=arch((i+1)/7)
   tri([crown(.5,1.04),p,q],blue,13)
   rod(p,q,.057,trim,13,6)
   if not far:rod(lerp(crown(.5,1.07),p,.56),p,.019,leaf,13,4)
  path([crown(int(s>0),1.13),add(side(-17,_upper,s),(0,_rh,0))],.068,leaf,13,5)
  rod(back(int(s>0),rows),crown(int(s>0),1.15),.088,dark,0,5)
 x,y,_=crown(.5,.72)
 if big:
  for i in (-1,0,1):
   box((x-.14,y,i*.286),(.08,.57 if i else .84,.225),trim,13)
   box((x-.19,y-.082,i*.286),(.025,.175,.086),blue,13)
   for z in (-.084,.084):box((x-.17,y+(.31 if i else .44),i*.286+z),(.11,.122,.078),ivory,13)
  box((x-.16,y-.31,0),(.13,.1,.94),trim,13)
 else:
  def star(k,r):return (x-.15,y+r*cos(k*pi/8),r*sin(k*pi/8))
  for i in range(16):
   tri([star(i,.45 if i%2==0 else .159),star(i+1,.159 if i%2==0 else .45),(x-.271,y,0)],trim if i%2 else ivory,13)
   rod(star(i,.49),star(i+1,.49),.027,leaf,13,5)
 for s in [-1,1]:
  z=s*_posts['lamps'][2];a=_posts['lamps'][0]
  rod(back(int(s>0),rows),(a,_posts['lamps'][1]-.42,z),.085,dark,0,6)
 _light()
 start('Removable stern rail')
 for a,b in [(.115,.385),(.615,.885)]:
  for j in range(5):
   u=a+(b-a)*j/5;t=u+(b-a)/5
   for h in (.34,1.13):rod(crown(u,h),crown(t,h),.058,leaf,13,5)
   rod(crown(u,.03),crown(u,1.13),.048,oak,0,5)

def spritIB():
 start('Beakhead • bowsprit and gammoning')
 a=(14.42,level(14.42)+.32,0)
 mid,b=outfitIB['boom']
 b=(*b,0)
 rod(a,b,.273,0x784224,0,10,.103,cap=True)
 for t in (.02,.15,.27,.31,.49,.69,.81,.951):
  rod(lerp(a,b,t),lerp(a,b,t+.026),.283-.15*t,tarred,0,8)
  rod(lerp(a,b,t),lerp(a,b,t+.008),.289-.15*t,leaf,13,8)
 line((form.stem(2),2,0),lerp(a,b,.72),.059,tarred,3)
 for s in (-1,1):
  x=13.76;h=level(x)
  p=add(side(x,_fo,s,.84),(0,.39,0))
  rod(add(p,(0,0,-1.18*s)),p,.122,oak,0,6,cap=True)
  q=add(p,(-.52,-2.33,0))
  rod(p,q,.098,iron,2,8)
  rod(add(p,(-.88,-.28,0)),add(p,(.35,-.58,0)),.088,wood,0,4)
  for k in (-1,1):
   end=add(q,(k*.74,.59,0))
   path([q,add(q,(k*.52,.18,0)),end],.085,iron,2,6)
   tri([end,add(end,(-.18,.16,0)),add(end,(.18,.04,0))],iron,2)
  tip=level(18)+1.66
  def cheek(t,w):return (16+5.94*t,level(18)+.13+1.4*t*t-w*(.72-.26*t),s*(1.06-.911*t))
  for j in range(10):
   t=j/10;u=t+.1
   quad([cheek(t,0),cheek(u,0),cheek(u,1),cheek(t,1)],blue,13)
   for w in [0,1]:rod(cheek(t,w),cheek(u,w),.063,leaf,13,5)
   if not far:rod(cheek(t,0),cheek(t,1),.034,trim,13,4)
  line(cheek(.45,1),lerp(a,b,.61),.039,tarred,2)
  curve([(form.stem(1),1,.1*s),(18.64,level(18)-.6,.1*s),(20.32,level(18)-.6,.1*s),(21.94,tip-.24,.13*s)],.131,oak,0)
  for j in range(9):rod(cheek(.3+j*.069,0),(cheek(.3+j*.069,0)[0],cheek(.3+j*.069,0)[1],0),.042,dark,0,4)
 start('Figure native')
 # Small billet head on 05 and a gilt crown on 06.
 y=level(18)+1.52
 rod((21.63,y-.32,0),(22.27,y+.134,0),.161,trim,13,9,.29,cap=True)
 if big:
  for i in range(7):
   t=pi*2*i/7
   rod((22.27+.21*cos(t),y+.12,.21*sin(t)),(22.27+.34*cos(t),y+.52,.34*sin(t)),.087,leaf,13,6,.042,cap=True)
 else:
  for s in (-1,1):
   curve([(21.81,y,.18*s),(21.69,y+.65,.25*s),(22.66,y+.64,.25*s),(22.53,y-.24,.18*s)],.095,ivory)
def hull():
 start('01 • oak shell')
 def panel(q,h,i,part):
  quad(q,_deck if part=='deck' else tint(_body,[.96,1.04,1,.91,1.06][i%5]),1)
 form.shell(panel,far)
 start('01b • Working decks')
 if big:
  _rise(-17,-7,6.12)
  save=globals()['_main']
  globals()['_main']=6.12
  _rise(-17,-12.5,7.71)
  globals()['_main']=save
  frieze(-17,-12.5,7.71)
  frieze(-12.5,-7,6.12)
 else:
  _rise(-17,-8,5.65);frieze(-17,-8,5.65)
 _rise(_fore,18,_fo)
 start('02 • Sheer, cap rails and gun strakes')
 frieze(_aft,_fore,_main)
 a,b=layouts['bow']['railBreak']
 frieze(_fore,a,_fo)
 _timber(-17,18,.13,.13,tarred)
 _timber(-17,18,.33,.054,trim)
 for y in ([.91,2.21,3.92] if big else [1.8,3.13]):
  _timber(-16.95,17.75,y,.099,tarred)
  _timber(-16.95,17.75,y+.125,.04,leaf)
 start('Removable bow rail');frieze(a,b,_fo)
 start('Stem rail');frieze(b,18.,_fo)
 path([(form.stem(y),y,0)for y in form.stem_heights()],.157,oak,0,6)
 start('Square counter and quarter lights');palace()
 start('Rudder');build_rudder(form,steer,far=far)
 start('Barge and steering gear');launch15()
 x,y,z=_posts['helm'];y+=.79
 for i in range(12):
  def spoke(r,a):return (x,y+r*cos(pi*a/6),z+r*sin(pi*a/6))
  rod(spoke(.1,i),spoke(.62,i),.036,oak,0,4)
  rod(spoke(.475,i),spoke(.475,i+1),.056,trim,13,5)
 rod((x-.35,y,0),(x+.35,y,0),.122,leaf,13,8,cap=True)
 for t in (-1,1):
  box((x+.18*t,y-.41,0),(.114,.92,.14),oak)
  x0=-13.78 if big else -13.33;z0=1.05*t
  if t==-1 and big:continue
  decklight(x0,z0,.53,.315,level(x0),oak,trim,tar)
 for xx in (8.48,):
  yy=level(xx)
  for k,w,r,c in [(0,.25,.51,tar),(.25,.67,.34,oak),(.67,.79,.46,trim),(.79,.87,.4,oak)]:
   rod((xx,yy+k,0),(xx,yy+w,0),r,c,0,9,cap=True)
  for j in range(6):
   rod((xx,yy+.7,0),(xx+cos(j*pi/3)*.94,yy+.72,sin(j*pi/3)*.94),.045,oak)
