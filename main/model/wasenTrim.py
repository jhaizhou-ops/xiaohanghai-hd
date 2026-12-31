"""Reconstructed visible fittings. X runs from stern to bow; the roofs,
gallery and sea shutters stay independent of the articulated ro and sails."""
def finishJP():
 W=jpWall;Y=jpDeck;S=(-1,1);dark=blackJP
 och=0xc29a54;white=0xe4d9bc
 timber=0x724626 if merchant else 0x47322a if fortress else 0x71412b
 ash=0x975f3d if merchant else 0x75452c
 lead=0x353839
 def bar(a,b,w,c=timber,m=0):rod(a,b,w,c,m,4,cap=True)
 def cap(x,y,z,r=.1):
  rod((x,y,z),(x,y+.108,z),r,trim,2,6,.78*r,cap=True)
 def plank(x,y,z,L,w,c):
  box((x,y,z),(L,.038,w),c,1)
 def head(x,y,z,s,rad=.046):
  rod((x,y,z),(x,y,z+s*.036),rad,trim,2,6,rad*.72,cap=True)
 def crest(x,y,z,r,s,col):
  # Inlaid bosses on the fighting screens. The merchant uses an angular
  # bale mark. Roundels echo the kamon on the existing square sail.
  def disk(a,b,d,q,tone):
   j=8 if far else 16
   def p(u,v):return(x+r*u,y+r*v,s*(z+d))
   for i in range(j):
    t=i*2*pi/j;k=t+2*pi/j
    tri([p(a,b),p(a+q*cos(t),b+q*sin(t)),p(a+q*cos(k),b+q*sin(k))],tone,13)
  disk(0,0,.00,1.,col);disk(0,0,.006,.86,dark)
  if merchant:
   for u,v in ((0,.54),(0,.08)):
    box((x,y+r*v,s*(z+.012)),(1.26*r,.152*r,.025),col,13)
   box((x,y,s*(z+.014)),(.144*r,1.49*r,.026),col,13)
   for a in S:bar((x,y,s*(z+.024)),(x+a*r*.52,y-r*.49,s*(z+.024)),.069*r,col,13)
  elif fortress:
   for j in range(3):
    t=j*2*pi/3
    disk(.46*cos(t),.46*sin(t),.015,.29,col)
    path([(x+r*(.46+.22*u)*cos(t+u),y+r*(.46+.22*u)*sin(t+u),s*(z+.015)) for u in (0,.3,.61,.95,1.28)],r*.088,col,13,5)
  else:
   disk(0,0,.013,.207,col)
   for k in range(6):disk(.523*cos(k*pi/3),.523*sin(k*pi/3),.013,.202,col)
 start('Keel shoes and shoulders')
 # Raked wing pieces tie the projecting gallery back into the narrower
 # shell. Keep the central chase muzzle, even at its lowest angle, clear.
 for s in S:
  for direction in S:
   bow=direction>0
   end=14.5 if bow else 14.6
   capX=(18.0 if bow else 17.)
   def apron(u):
    r=(3.064*u**1.37 if bow else .64*u**1.20) if merchant else (2.49*u**1.59 if bow else .71*u**1.24) if fortress else (2.58*u**1.34 if bow else .72*u)
    return W-r
   def wing(u,k):
    x=end+(capX-end)*u
    y=scullBase+.36+.06*u
    peak=(1.58 if merchant else 1.83 if fortress else 1.53) if bow else (1.32 if merchant else 1.61)
    rise=peak*((1-u)**1.62)+(.46 if merchant and bow else .19)*u*u
    return (direction*x,y+k*rise,s*(apron(u)+.047+.116*k))
   for i in range(10):
    a=i/10;b=(i+1)/10
    for j in range(3):
     low=j/3;hi=(j+1)/3
     pts=[wing(a,low),wing(b,low),wing(b,hi),wing(a,hi)]
     quad(pts,(ash,accent,edge)[j] if not fortress else (0x42372e,0x20282a,edge)[j],13 if j else 0)
     if not far:rod(pts[0],pts[1],.026,dark,0,4)
    bar(wing(a,1),wing(b,1),.082,edge)
    bar(wing(a,.907),wing(b,.907),.029,trim,13)
    if i%3==0:
     bar(wing(a,0),wing(a,1),.069,timber)
     if not far:head(*wing(a,.67),s)
   # Knees carry the overhanging transom. Never occupy the oar gallery.
   for j in range(6):
    x=10.77+j*1.037
    a=side(direction*x,.417,s,.12)
    z=W if x<end else apron((x-end)/(capX-end))
    b=(direction*x,scullBase-.056,s*(z+.04))
    bar(a,b,.141 if fortress else .101,edge)
    if not far:
     bar(lerp(a,b,.67),b,.152 if fortress else .123,timber)
     bar(add(b,(0,-.115,0)),add(b,(0,-.115,s*.135)),.092,trim,2)
   def sheer(t):
    x=10.53+(capX-10.53)*t
    z=apron(max(0,(x-end)/(capX-end)))
    return (direction*x,scullBase+.025,s*(z+.06))
   path([sheer(i/12) for i in range(13)],.119,dark,0,6)
   path([add(sheer(i/12),(0,.066,s*.061))for i in range(13)],.046,trim,13,5)
  # Prow spine with bands on the inclined head timber.
  L=20.19 if merchant else 19.21 if fortress else 19.04
  spine=[(17.26,.10,.074*s),(17.97,1.28,.173*s),(18.48,2.36,.241*s),(L,3.12 if merchant else 3.16,.214*s)]
  path(spine,.123,edge,0,6)
  path([add(p,(0,.092,.071*s)) for p in spine],.042,trim,13,5)
  for j in range(3):
   p=lerp(spine[j],spine[j+1],.62)
   bar(p,add(p,(0,.131,.028*s)),.132,trim,2)
 start('Tate laps and ro frames')
 for s in S:
  # The covering board has a separate sill and lintel, and the
  # iron-capped fulcrum remains exactly on its animated pivot axis.
  for i,x,a,b,y,l,r,L,U in roLayout():
   def at(u,v,d=.091):return (u,v,s*(W+d))
   for u in (l-.041,r+.041):
    bar(at(u,L-.068),at(u,U+.062),.05,edge)
   for v in (L-.072,U+.077):
    bar(at(l-.086,v),at(r+.094,v),.073,timber)
    if not far:
     for u in (l-.023,r+.03):head(*at(u,v,.144),s,.031)
   for v in [y+.13,y+.315,U+.183]:
    bar(at(a,v,.061),at(b,v,.061),.031,dark)
   if not far:
    for j in range(3):
     u=a+(l-a)*(j+.5)/3
     bar(at(u,L,.02),at(u,U,.02),.013,dark)
   if not merchant:
    us=x+(.04 if fortress else .15)
    box(at(us,3.935 if fortress else 3.846,.086),(.563,.082,.205),edge)
   # Angled external timbers break the flat lower silhouette.
   bar(side(a,.39,s,.156),at(a,y+.018,.06),.112,edge)
   if not far:
    bar(at(a,y-.043,.079),at(a,y+.24,.079),.105,timber)
    head(*at(a,y+.059,.18),s,.061)
  # A stepped rail cap and forked knees beneath the working deck.
  for y,z,r,c in [(Y-.188,.105,.086,dark),(Y-.131,.135,.044,trim),(Y-.036,.141,.092,timber)]:
   bar((-14.67,y,s*(W+z)),(14.57,y,s*(W+z)),r,c,13 if c==trim else 0)
  for i in range(15):
   x=-14+i*2
   for k in S:bar((x,Y-.37,s*(W+.046)),(x+k*.262,Y-.095,s*(W+.17)),.068,edge)
   box((x,Y-.112,s*(W+.176)),(.29,.188,.163),timber)
   if not far:head(x,Y-.105,s*(W+.261),s,.047)
 # Weathered planks, staggered butts and deck hardware.
 start('Upper planks and local working gear')
 x0=-9.09 if merchant else -14.5
 x1=14.38
 for j in range(18):
  z=(j-8.5)*(W-.073)/9
  cuts=[x0]+[x0+1.1+(j*3.21)%5.1+6.2*i for i in range(5) if x0+1.1+(j*3.21)%5.1+6.2*i<x1-.44]+[x1]
  for i,(a,b) in enumerate(zip(cuts,cuts[1:])):
   plank((a+b)/2,Y-.012,z,b-a-.019,(W-.073)/9-.014,tint(0xb18458 if merchant else 0xa6784b,.86+.15*((j*11+i*7)%9)/8))
   if not far and j%3==0:
    for k in S:rod((b-.09,Y,z+k*.101),(b-.09,Y+.011,z+k*.101),.025,edge,0,5,cap=True)
 def grating(x,z,w,l):
  box((x,Y+.106,z),(l,.218,w),timber)
  box((x,Y+.225,z),(l-.13,.03,w-.13),dark)
  for k in S:
   box((x+k*(l-.09)*.5,Y+.245,z),(.103,.131,w),ash)
   box((x,Y+.245,z+k*(w-.09)*.5),(l,.131,.104),ash)
  for i in range(1,11):box((x+(i/11-.5)*(l-.17),Y+.271,z),(.059,.071,w-.16),0x956132)
  for i in range(1,6):box((x,Y+.259,z+(i/6-.5)*(w-.17)),(l-.18,.067,.047),0x995b32)
 def cask(x,z,r):
  for lo,hi,a,b in [(0,.22,.86,.95),(.22,.57,.95,1),(.57,.97,1,.95),(.97,1.19,.95,.85)]:
   rod((x,Y+lo*r*2,z),(x,Y+hi*r*2,z),a*r,ash,0,10,b*r,cap=lo==0 or hi>1)
  for t in (.142,.58,1.04):rod((x,Y+t*r*2,z),(x,Y+t*r*2+.053,z),r*(1.029 if t==.58 else .963),edge,2,10)
  rod((x,Y+2.37*r,z),(x,Y+2.399*r,z),.72*r,0xb88249,1,10,cap=True)
 def coil(x,z):
  for i in range(4):
   r=.149+.047*i
   path([(x+cos(t*pi/8)*r,Y+.05,z+sin(t*pi/8)*r)for t in range(17)],.026,ropeJP,0,4)
 if not merchant:
  grating(6.17,0,1.67,2.26);grating(-1.73,0,1.11,1.393)
  for s in S:
   for k in range(3):cask(-5.45+k*.77,2.642*s,.326)
   for k in range(2):cask(7.99+.714*k,s*2.51,.317)
   if not far:coil(4.25,s*2.59);coil(-.54,s*2.45)
   # Covered stock of spare shafts in rope slings.
   for i in range(4):
    x=.69
    bar((x-1.36,Y+.364+i*.107,s*3.056),(x+1.36,Y+.364+i*.107,s*3.056),.064,ash)
   for x in (-.47,1.82):bar((x,Y,3.04*s),(x,Y+.953,3.04*s),.104,edge)
 else:
  for s in S:
   for i in range(2):cask(10.01+i*.84,2.418*s,.377)
   if not far:coil(5.31,s*2.671);coil(-6.85,s*2.51)
   # Tied straw bales in a pair of shallow timber cradles.
   x=.24;z=s*2.74
   for j in range(3):
    u=x+(j-1)*.71
    rod((u,Y+.388,z-.436),(u,Y+.388,z+.436),.336,0xb58a54,0,9,cap=True)
    for v in (-.285,.285):
     rod((u,Y+.388,z+v-.036),(u,Y+.388,z+v+.036),.353,ropeJP,0,9)
   for z0 in (-.426,.426):box((x,Y+.163,z+z0),(2.35,.289,.104),timber)
 # Tapered windlass forward of the mast and iron-bound warping bitts.
 x=12.861 if not fortress else 9.515
 for s in S:
  box((x,Y+.357,.77*s),(.241,.714,.232),timber)
  cap(x,Y+.70,.77*s,.153)
 rod((x,Y+.586,-1.079),(x,Y+.586,1.079),.223,ash,0,9,cap=True)
 for s in S:
  rod((x,Y+.586,s*.62),(x,Y+.586,s*.711),.244,dark,2,8)
  for i in range(6):rod((x,Y+.586,s*(.073+i*.072)),(x,Y+.586,s*(.133+i*.072)),.251,ropeJP,0,9)
  bar((x-.341,Y+.254,s*.961),(x+.341,Y+.917,s*.961),.056,ash)
 start('Castle 08 • Roof brackets, ship curtains and standards')
 def screen(x,y,z,w,h,s,shade,mark=True):
  # Timber shields with a leather-bound cap; single narrow opening.
  for a,b,l,t in [(-w/2,-.116,0,h),(.116,w/2,0,h),(-.116,.116,0,.48*h),(-.116,.116,.79*h,h)]:
   box((x+(a+b)/2,y+(l+t)/2,s*z),(b-a,t-l,.122),shade,13)
  for k in S:
   box((x+k*(w/2-.081),y+h*.48,s*(z+.071)),(.081,h*1.01,.081),edge)
  box((x,y+h,s*z),(w+.075,.094,.195),edge)
  box((x,y+h-.086,s*(z+.063)),(w,.045,.071),trim,13)
  if mark:crest(x,y+h*.252,z+.069,h*.209,s,och)
 def signal(x,y,z,h,shade,Wd):
  # Free lower ends with alternating scallops; hems are modelled on both faces.
  bar((x,y,z),(x,y+h+.253,z),.051,timber)
  cap(x,y+h+.221,z,.072)
  bar((x+.09,y+h,z),(x-Wd-.07,y+h,z),.049,dark)
  def P(u,t):
   return (x-.031-u*Wd-.091*t*t,y+h-.054-t*h*.626+.093*t*t*sin(u*4.1),z+.105*t*sin(6*u+t+x))
  for j in range(9):
   for i in range(5):
    a,b=i/5,(i+1)/5;l,t=j/9,(j+1)/9
    quad([P(a,l),P(a,t),P(b,t),P(b,l)],white if j in (1,7) else shade,13)
  for t in (.03,.34,.638,.93):bar(P(.0,t),add(P(0,t),(.098,0,0)),.037,ropeJP)
 def bracket(x,y,z,s,c):
  for j in range(3):
   box((x,y+j*.101,s*(z+j*.078)),(.257+.117*j,.116,.313+.081*j),c if j!=1 else edge)
  if not far:head(x,y+.174,s*(z+.397),s,.042)
 def gable(x,y,z,s,w,h):
  # A shallow chidori-hafu with paired, stepped bargeboards over the gallery.
  tri([(x-w,y,s*z),(x+w,y,s*z),(x,y+h,s*z)],white if not fortress else 0x544137,13)
  for a in S:
   for j in range(6):
    l=j/6;t=(j+1)/6
    def G(v):return x+w*v*a,y+h*(1.-v)**1.34,s*(z+.072)
    A=G(l);B=G(t)
    bar(A,B,.103,roofJP)
    bar(add(A,(0,-.068,s*.063)),add(B,(0,-.068,s*.063)),.039,trim,13)
    if j<5 and not far:bar((A[0],y,s*(z+.017)),A,.041,timber)
    AA=(A[0],A[1]+.09,s*(z-.466))
    BB=(B[0],B[1]+.09,s*(z-.466))
    quad([A,B,BB,AA],roofJP,13)
  box((x,y,s*z),(2*w+.13,.116,.257),edge)
  crest(x,y+.246,z+.197,.186,s,trim)
 if merchant:
  # A stepped, open steering shelter, bronze stern lights and slatted screens.
  # The passage to the stair, both helmsmen and the mast foot stay open.
  for s in S:
   for x in (-15.64,-13.46,-11.52,-9.75):
    bracket(x,6.124,3.09,s,timber)
   for i in range(6):
    x=-15.119+i*1.02
    box((x,5.486,s*3.235),(.823,.904,.076),0x19282c,13)
    for k in S:
     box((x+.419*k,5.475,s*3.299),(.077,1.245,.119),timber)
     box((x,5.486+k*.464,s*3.32),(.946,.086,.174),trim,13)
    for k in range(-2,3):box((x+k*.147,5.48,s*3.295),(.039,.884,.042),0xb07b41,13)
   for x in (-15.02,-12.886,-10.57):
    bar((x,6.64,s*2.627),(x,8.687,s*2.627),.103,timber)
    for k in S:bar((x,8.111,s*2.627),(x+.449*k,8.586,s*2.627),.065,ash)
   # Slatted sun awning dipped between ribs, with an indigo valance.
   def awn(u,t):return (-15.29+u*5.07,8.631+.441*(1.-t*t)-.084*sin(u*pi*2)**2,s*t*2.947)
   for i in range(14):
    a=i/14;b=(i+1)/14
    for j in range(4):
     p,q=j/4,(j+1)/4
     quad([awn(a,p),awn(b,p),awn(b,q),awn(a,q)],tint(0xd6b380,1-.086*(i%3)),13)
    A=awn(a,1);B=awn(b,1)
    quad([A,B,add(B,(0,-.329,0)),add(A,(0,-.329,0))],accent if i%3 else 0x233438,13)
    bar(add(A,(0,-.296,0)),add(B,(0,-.296,0)),.037,trim,13)
    if i%2==0:path([awn(a,k/5)for k in range(6)],.05,timber,0,4)
   bar((-15.36,8.601,2.947*s),(-10.12,8.601,2.947*s),.084,timber)
   for x in (-13.53,-11.34):crest(x,8.43,2.964,.125,s,white)
   # Stepped forward wash boards on the two-masted merchant.
   for j in range(5):
    x=9.99+j*.932
    h=.54+j*.177
    box((x,Y+h/2,s*3.715),(.905,h,.113),ash)
    box((x,Y+h,s*3.715),(.944,.123,.181),accent,13)
    if j==3:crest(x,Y+h*.623,3.80,.256,s,trim)
   for x in (-7.36,7.42):
    for i in range(4):
     bar((x+(i-1.5)*.262,Y+.067,s*3.64),(x+(i-1.5)*.159,Y+.76,s*3.101),.046,ropeJP)
 else:
  cx=-9.65 if fortress else -9.75
  for s in S:
   for y,w,z in ([(5.795,3.378,2.78),(8.09,2.61,2.219),(9.98,1.949,1.464)] if fortress else [(6.05,3.54,2.48),(8.586,2.116,1.63)]):
    for j in range(7):bracket(cx+w*(j-3)/3,y,z,s,accent)
   gable(cx,8.499 if fortress else 6.55,2.691 if fortress else 2.812,s,1.54,.862)
   if fortress:
    for i in range(3):
     x=11.284+i*1.162
     screen(x,6.49,3.023,1.102,.826,s,edge,not i%2)
    for x in (-12.81,-8.33,-5.84):
     screen(x,Y,3.83,1.35,1.27,s,0x292928)
    signal(-12.862,6.846,2.436*s,5.134,0x812010,.752)
    for i in range(2):
     signal(10.86+i*2.751,6.49,2.704*s,3.74-i*.77,0x872318,.642)
    for j in range(5):
     x=-3.48+2.914*j
     box((x,Y+.457,s*3.994),(1.93,.765,.112),0x252426,13)
     for k in S:box((x+.817*k,Y+.432,s*4.076),(.081,.778,.066),0x866436,2)
     crest(x,Y+.47,4.079,.308,s,trim)
   else:
    # Short raised fore-screen and pole standards leave the bow gunners a clear arc.
    for j in range(4):
     screen(9.95+j*1.247,Y,3.462,1.194,.97+.153*j,s,0x514133,j in (0,3))
    signal(13.82,Y,3.347*s,4.145,0x27354a,.899)
    signal(-12.161,7.17,2.058*s,4.262,0x942619,.794)
    for j in range(10):
     x=-10.85+j*1.946;h=.742 if j<3 else .617
     # Indigo jinmaku panels run only between the two lines of the rail.
     def C(t,l):return (x+(t-.5)*1.847,Y+.87-l*h+.091*l*(2*t-1)**2,s*(3.55+.067*l*sin(5*t+j)))
     for k in range(6):
      a,b=k/6,(k+1)/6
      quad([C(a,0),C(a,1),C(b,1),C(b,0)],0x263044 if j%2 else 0x30394c,13)
      bar(C(a,.86),C(b,.86),.026,white,13)
     if not j%2:crest(x,Y+.605,3.616,.223,s,white)
    for j in range(4):box((13.89,Y+.724,(j-1.5)*1.663),(.204,1.45,1.648),0x564330,0)
    bar((13.89,Y+1.47,-3.393),(13.89,Y+1.47,3.393),.107,edge)
  # Low pitched arch over the armoured fore lookout, open for the two crewmen.
  if fortress:
   for s in S:
    for x in (11.17,13.637):
     bar((x,6.49,s*2.291),(x,8.47,s*2.291),.109,edge)
     bracket(x,8.12,2.292,s,accent)
    for j in range(12):
     def R(a,t):return 12.44+2.066*a,8.438+.808*(1-t)**1.63+.189*a**4*t,3.034*s*t
     u=j/6-1;v=(j+1)/6-1
     for k in range(4):
      a=k/4;b=(k+1)/4
      quad([R(u,a),R(v,a),R(v,b),R(u,b)],roofJP if j%2 else 0x414344,13)
      if not far:rod(R(u,a),R(u,b),.047,edge,0,4)
     bar(R(u,1),R(v,1),.11,edge)
     bar(add(R(u,1),(0,-.064,0)),add(R(v,1),(0,-.064,0)),.052,trim,13)
    for k in S:
     path([R(k,t/6)for t in range(7)],.069,trim,13,5)
   bar((10.223,9.255,0),(14.652,9.255,0),.109,edge)
 start('Shiki • end rails, anchor stocks and raised bow guard')
 for s in S:
  # Canted forward edge and short sheer. The return on the after end
  # is lower than the stern tower and straddles the rudder socket.
  for d in S:
   a,b=(8.65,14.50) if d>0 else (7.24,14.60)
   def lineEnd(t,r=0):
    U=a+(b-a)*t
    return d*U,Y-.02+(.68 if d==1 else .47)*t**2+r,s*(W+.178+.107*t)
   for i in range(10):
    u=i*.1;v=u+.1
    A,B=lineEnd(u),lineEnd(v)
    C,D=add(A,(0,Y-.106-A[1],0)),add(B,(0,Y-.106-B[1],0))
    quad((A,B,D,C),tint(accent,.90+.07*(i%3)),13)
    bar(A,B,.091,edge)
    bar(add(A,(0,.052,.021*s)),add(B,(0,.052,.021*s)),.035,trim,13)
    if i%2==0:
     bar(A,C,.053,timber)
     head(*A,s,.053)
   bar(lineEnd(1.),(d*b,Y-.05,s*(W-.11)),.14,timber)
   cap(*lineEnd(1,.048),.126)
  # Working coils, timber end bits and a forked kagi anchor. The
  # sculling envelope ends inboard of the narrow stem apron.
  for d,x in ((1,16.16),(-1,-15.81)):
   z=(1.24 if d>0 else 2.04)*s
   box((x,scullBase+.205,z),(.214,.41,.182),edge)
   box((x,scullBase+.397,z),(.469,.123,.188),timber)
   for j in range(3):
    r=.19+.044*j
    path([(x+.519*d+r*cos(i*pi/7),scullBase+.044,z+r*sin(i*pi/7))for i in range(15)],.03,ropeJP,0,4)
  # The forward plane narrows under the lifting davit.
  z=W+.627
  suspension=(15.24,3.93,s*z)
  bar((14.37,scullBase+.057,s*(W-.322)),suspension,.132,edge)
  bar((13.893,4.048,s*(W-.243)),suspension,.096,timber)
  eye=(15.381,3.425,s*z)
  for u in (-1,1):bar(add(suspension,(.062*u,0,0)),eye,.044,ropeJP)
  path([add(eye,(.135*cos(i*pi/6),.135*sin(i*pi/6),0))for i in range(13)],.04,lead,2,5)
  toe=(14.91,1.774,s*(z-.161))
  bar(eye,toe,.093,lead,2)
  crossPt=lerp(eye,toe,.258)
  bar(add(crossPt,(-.483,.108,0)),add(crossPt,(.483,-.108,0)),.098,ash)
  for k in S:
   path([toe,add(toe,(k*.338,.091,0)),add(toe,(k*.623,.447,.044*s))],.098,lead,2,5)
   tri([add(toe,(k*.413,.347,0)),add(toe,(k*.755,.284,0)),add(toe,(k*.697,.691,0))],edge,2)
   bar(add(toe,(.079*k,.02,0)),add(toe,(.041*k,.514,.177*s*k)),.069,edge,2)
  bar(toe,(14.01,2.23,s*(W+.106)),.042,ropeJP)
  if merchant:
   # Raised outer arcade framing the painted steering cabin.
   for j in range(6):
    x=-15.813+j*1.204
    bar((x,4.35,3.706*s),(x,6.63,3.58*s),.093,timber)
    if j<5:
     bar((x,5.77,3.641*s),(x+.296,6.142,3.613*s),.063,trim,13)
     bar((x+1.204,5.77,3.641*s),(x+.908,6.142,3.613*s),.063,trim,13)
     bar((x+.296,6.142,3.613*s),(x+.908,6.142,3.613*s),.061,trim,13)
   for u,h,c in [(6.25,.137,edge),(6.32,.069,trim),(6.497,.21,accent)]:
    box((-12.82,u,3.589*s),(6.46,h,.266),c,13)
   for i in range(3):
    x=8.524+i*.88
    box((x,4.868,s*2.813),(.751,.879,.885),ash,0)
    for d in S:box((x+.235*d,4.874,s*2.813),(.058,.89,.912),dark,2)
  else:
   # Rear balcony: corner knees, enclosed stern return and waist shields.
   for j in range(4):
    x=-14.16+.925*j
    box((x,Y+.374,s*(W+.029)),(.91,.733,.126),edge,0)
    for d in S:box((x+d*.342,Y+.376,s*(W+.103)),(.066,.752,.083),ash)
    if j%2==0:crest(x,Y+.402,W+.135,.279,s,och)
   if not fortress:
    # A narrow gate canopy over the forward screen, open to aft. Unlike
    # the high armoured lookout this deck remains a single fighting level.
    for x in (12.462,13.935):
     bar((x,Y,2.838*s),(x,6.281,2.838*s),.139,timber)
     bracket(x,5.975,2.872,s,accent)
    box((13.16,6.206,2.822*s),(2.12,.205,.25),edge)
    for j in range(9):
     def roof(t,q):
      return (13.162+1.261*t,6.288+.544*(1-abs(t))+.192*q**4,s*q*3.382)
     u=j/9;v=u+.11111111
     for sideSign in S:
      a,b,c=roof(sideSign,u),roof(sideSign,v),roof(0,v)
      quad((a,b,c,roof(0,u)),tint(roofJP,.947+.072*(j%2)),13)
      bar(a,b,.092,edge)
      if not far:bar(b,c,.037,edge)
      bar(add(a,(0,-.034,0)),add(b,(0,-.034,0)),.044,trim,13)
     bar(roof(0,u),roof(0,v),.079,timber)
    bar(roof(-1,1),roof(0,1),.089,trim,13)
    bar(roof(0,1),roof(1,1),.089,trim,13)
    tri([roof(-1,1),roof(0,1),roof(1,1)],white,13)
    crest(13.162,6.669,3.401,.184,s,trim)
  # A legible ledge and hammer-headed tie bolts around each oar bay.
  for i,x,a,b,y,l,r,L,U in roLayout():
   box((a+.058,(L+U)/2,s*(W+.052)),(.127,U-L+.126,.112),timber)
   for h in (L-.122,U+.17):head(a+.052,h,s*(W+.105),s,.072)
   if not merchant and not fortress:
    for h in (y+.216,U+.195):
     box((x,h,s*(W+.093)),(1.936,.112,.111),0x704435,0)
     box((x,h+.054,s*(W+.147)),(1.94,.035,.027),trim,13)
 # Stern ledge and a pair of covered lanterns, clear of the flag halyard.
 for s in S:
  w=(2.64 if merchant else 2.36)
  a=(-16.76,scullBase,s*w)
  b=add(a,(-.186,1.194,0))
  bar(a,b,.123,timber)
  cap(*b,.122)
  bar(add(a,(.048,.804,0)),(-14.535,3.926,s*(W-.142)),.068,edge)
  for j in range(2):
   for k in range(3):
    u=k/3;v=u+1/3
    def G(t):return (-16.886,scullBase+.36+.494*j,s*(.089+(w-.089)*t))
    bar(G(u),G(v),.077,timber)
    bar(G(v),add(G(v),(0,-.371,0)),.048,edge)
  if fortress:
   # Tomoe bosses on the high stern apron.
   for x in (-13.796,-11.28,11.24,13.83):
    crest(x,3.939,W+.165,.166,s,trim)
