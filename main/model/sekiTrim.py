"""30: light ro-driven escort. Ages, equipment and dimensions are the
project's interpretation. Keep shiki, crew lanes, tholes and rig unchanged."""
indigo=0x20323d
bengara=0x922f20
kuri=0x673c25
bamboo=(0xa58b4b,0x897636,0xc1994e,0x95823f,0xb48c44)
bone30=0xe6d4a8
zTate=2.884
def sekiTray(x,h,s,pos):
 # A short, open-backed mounting outside the crew lane. The back of
 # the box stops before the watch and the steering shelter.
 for a in (-1,1):
  box(pos(.472*a,0,-.989),(.067,.965,1.313),kuri,0)
  box(pos(.289*a,-.295,-.795),(.11,.278,.821),0x97562e,0)
  for u in (-.636,-1.046):
   rod(pos(a*.332,-.319,u),pos(a*.413,-.319,u),.11,edge,2,8,cap=True)
  for v in (-.43,.425):
   box(pos(.399*a,v,-.106),(.047,.09,.657),edge,2)
 box(pos(0,-.465,-.83),(1.026,.132,1.668),0x4b2a15,0)
 box(pos(0,.462,-.845),(1.024,.119,1.681),kuri,0)
 box(pos(0,0,-1.613),(1.022,.958,.068),0x201913,0)
 if not far:
  for i in (-1,1):
   curve([pos(i*.264,-.12,-.427),pos(i*.392,-.303,-.672),pos(i*.36,-.24,-1.23)],.026,hemp,0,6)
def gates30():
 for i in range(8):
  x=(i-3.5)*2.4
  yield i,x,x-1.2 if i else -10.30,x+1.2 if i<7 else 10.30
def sekiProfile(x,d):
 f=max(0,min(1,(x-13.57)/(4.43 if d>0 else 3.43)))
 w=2.75-2.57*((x-10.30)/7.7)**1.72 if d>0 else 2.76-.68*(x-10.30)/6.7
 span=w+(jpWall-(2.75-2.57*(3.27/7.7)**1.72 if d>0 else 2.76-.68*3.27/6.7))*(1-f)**2
 h=2.412+(.811*f**3 if d>0 else .111*f)+.796*(1-f)**2
 return span,h
def sekiArmour(stage,D,back,sheet):
 # The second skin laps beyond the first. Lower and aft edges of the
 # ro gates retreat with the measured outer shaft sweep.
 start(f'Armor {stage} Tate')
 for s in (-1,1):
  def bay(a,b,l,h):
   if b-a<.025 or h-l<.023:return
   def A(x,y):return lambda d:(x,1.1+depth(x)+y,s*(zTate+d))
   sheet([A(a,l),A(b,l),A(b,h),A(a,h)])
  for i,x,a,b in gates30():
   left=x-(.692 if stage==1 else .857)
   right=x+.687;low=.778 if stage==1 else .532
   for u,v in ((a,left),(right,b)):
    split=1.614 if stage==1 else 1.209
    bay(u,v,.018,split);bay(u,v,split,2.614)
   mid=x+(.209 if stage==1 else -.256)
   for u,v in ((left,mid),(mid,right)):
    bay(u,v,.018,low);bay(u,v,2.386,2.614)
   # Metal lining follows the cut. Fixed fulcrum stays inside the gate.
   def slot(u,y,z):return (u,1.1+depth(u)+y,s*(zTate+z))
   for u,v,p,q in ((left,low,left,2.386),(left,low,right,low),(right,low,right,2.386)):
    quad([slot(u,v,back),slot(p,q,back),slot(p,q,D),slot(u,v,D)],0x342b20,2)
   if stage==2:
    bar=[slot(a,u,D+.03) for u in (.04,2.615)]
    rod(*bar,.074,edge,2,5)
    for y in (.257,1.274,2.481):
     p=slot(a,y,D+.064);rod(p,add(p,(0,0,s*.055)),.062,trim,2,6,.044,cap=True)
   for y,r,c in ((.157,.087,indigo),(.231,.027,trim),(2.565,.067,edge)):
    rod(slot(a,y,D+.011),slot(b,y,D+.011),r,c,13,5)
   if stage==2:rod(slot(a,.364,D+.023),slot(b,.364,D+.023),.073,bengara,13,5)
   if not far:
    for u in (a+.113,b-.116):
     for y in (.461,2.476,1.11,1.852):
      p=slot(u,y,D)
      rod(p,add(p,(0,0,s*.035)),.039,0x997445,2,6,.026,cap=True)
  for d in (-1,1):
   stop=18 if d>0 else 17
   def shelf(x,h):
    z,y=(jpWall,3.208)if x<13.57 else sekiProfile(x,d)
    def Q(r):
     offset=r*(1-.41*max(0,(x-13.57)/(stop-13.57)))
     if h<1.91:
      z0=abs(side(d*x,form.deck,1)[2]);t=(h-form.height(d*x,form.deck))/(1.94-form.height(d*x,form.deck))
      return (d*x,h,s*(z0+t*(z-z0)+offset))
     return (d*x,y if h==4 else h,s*(z+offset))
    return Q
   n=4 if stage==1 else 5
   cuts=[10.30+3.27*i/n for i in range(n)]+[13.57+(stop-13.57)*i/8 for i in range(9)]
   for i,(a,b) in enumerate(zip(cuts,cuts[1:])):
    sheet([shelf(a,form.height(d*a,form.deck)-.067),shelf(b,form.height(d*b,form.deck)-.067),shelf(b,1.94),shelf(a,1.94)])
    for l,h in ([(1.94,2.095),(2.095,3.011),(3.011,4)]if i<n else [(1.94,4)]):
     sheet([shelf(a,l),shelf(b,l),shelf(b,h),shelf(a,h)])
    for y,w in [(1.94,.062),(4,.068)]:
     rod(shelf(a,y)(D+.048),shelf(b,y)(D+.048),w,edge,2,5)
   # Return the armour around the cheek shelf, leaving the stem fitting
   # and the offset steering stock clear of the central shoe.
   for y in [2.004,3.154]:
    rod((10.3*d,y,s*(jpWall+D)),(13.57*d,y,s*(jpWall+D)),.042,trim,2,5)
   def end(z,h):
    return lambda r:(stop*d+d*r*.38,h,s*(z+r*.59*z/sekiProfile(stop,d)[0]))
   width,H=sekiProfile(stop,d)
   for u,v in [(0,.5),(.5,1)]:
    sheet([end(u*width,1.94),end(v*width,1.94),end(v*width,H),end(u*width,H)])
def finishSeki():
 S=(-1,1)
 def bar(p,q,r,c,m=0,n=5):rod(p,q,r,c,m,n,cap=True)
 def stud(p,s,r=.044):
  rod(p,add(p,(0,0,s*.039)),r,trim,2,6,r*.74,cap=True)
 def seal(x,y,z,s,r,col=bone30):
  # The ship's existing maru-ni-jo sail sign is repeated on its screens.
  def disc(R,d,c):
   n=12 if far else 24
   for j in range(n):
    def P(i):return (x+R*cos(2*pi*i/n),y+R*sin(2*pi*i/n),s*(z+d))
    tri([(x,y,s*(z+d)),P(j),P(j+1)],c,13)
  disc(r,0,col);disc(r*.853,.006,indigo)
  for u,v,w,h in [(0,-.427,1.343,.147),(-.061,.033,.143,1.08),(.24,.21,.591,.132)]:
   box((x+u*r,y+v*r,s*(z+.014)),(w*r,h*r,.018),col,13)
 def coil(x,y,z):
  for j in range(4):
   r=.144+.054*j
   path([(x+r*cos(t*pi/8),y+.037+.006*j,z+r*sin(t*pi/8)) for t in range(17)],.029,ropeJP,0,4)
 start('Castle 01 • Gun shelves and replaceable boards')
 for s in S:
  for d in S:
   # Low exterior shelves only at the two end stations. A clear central
   # walkway and the light bow pieces share the original deck.
   for i in range(5):
    x=10.30+(i+.5)*3.27/5
    box((d*x,2.579,s*(jpWall-.081)),(.654,1.258,.162),tint(kuri,.84+.053*(i%4)),0)
    if not far:
     for j in range(4):
      box((d*(x-.239+j*.161),2.576,s*(jpWall+.002)),(.145,1.18,.022),tint(0xa27343,.81+.061*((i*7+j*3)%5)),0)
   for y,h,c in [(1.99,.113,edge),(2.063,.042,trim),(3.117,.14,bengara),(3.212,.083,ink)]:
    box((d*11.935,y,s*(jpWall-.032)),(3.29,h,.241),c,13)
   for x in (10.352,13.519):
    box((d*x,2.565,s*(jpWall+.04)),(.093,1.223,.102),edge)
    for y in (2.13,2.96):stud((d*x,y,s*(jpWall+.084)),s)
 start('Seki • Swept wales and hull brackets')
 for s in S:
  for d in S:
   stop=18 if d>0 else 17
   for j in range(16):
    a=10.30+(stop-10.30)*j/16
    b=10.30+(stop-10.30)*(j+1)/16
    def Q(x,u):
     w,h=sekiProfile(x,d) if x>13.57 else (jpWall,3.208)
     return x*d,1.94+(h-1.94)*u,s*w
    def B(x):return side(x*d,form.deck,s,.027)
    A,F=Q(a,0),Q(b,0)
    quad([B(a),B(b),F,A],tint(0x6f4021,.86+(j%4)*.046),0)
    quad([A,F,(b*d,1.937,0),(a*d,1.937,0)],hinoki,1)
    bar(A,F,.094,edge)
    bar(add(A,(0,-.09,0)),add(F,(0,-.09,0)),.038,trim,13)
    if not j%2:
     bar(B(a),A,.085,edge)
     stud(A,s)
    if b>13.57:
     l=max(a,13.57)
     for u,v,c in [(0,.34,ink),(.34,.83,0x853421 if d==1 else indigo),(.83,1.,kuri)]:
      quad([Q(l,u),Q(b,u),Q(b,v),Q(l,v)],c,13)
     bar(Q(l,1),Q(b,1),.072,edge)
     bar(Q(l,.837),Q(b,.837),.033,trim,13)
     if j%2==0:
      bar(Q(l,0),Q(l,1),.057,edge)
      stud(Q(l,.623),s)
   for i in range(3):
    x=d*(10.854+1.067*i)
    bar(side(x,.6,s,.024),(x,1.89,s*(jpWall+.063)),.103,edge)
    bar((x,1.777,s*(jpWall+.05)),(x,1.91,s*(jpWall+.05)),.13,kuri)
   for u in (.21,.95):
    a=Q(stop,u);bar(a,(a[0],a[1],0),.057,edge)
  # Bound stem, tapered cheeks and cutwater at the foot of the miyoshi.
  path([(16.09,2.646,1.04*s),(17.81,3.124,.288*s),(19.551,4.02,.133*s)],.064,trim,13,6)
  bow=[(17.32,.153,.072*s),(17.995,1.412,.166*s),(18.807,2.552,.194*s),(19.509,4.022,.129*s)]
  path(bow,.113,ink,0,6)
  path([add(p,(0,.027,s*.068))for p in bow],.042,bengara,13,4)
  for i in range(3):
   p=lerp(bow[i],bow[i+1],.62)
   bar(p,add(p,(0,.113,.055*s)),.112,trim,2)
  for x in (14.24,14.64):
   box((x,2.117,s*1.897),(.156,.346,.17),kuri)
  if not far:coil(15.39,1.959,s*.702)
 start('Seki • Lashed bamboo tate, open tholes')
 for s in S:
  for i,x,a,b in gates30():
   def p(u,v,z=.101):return line3(u,v,s,2.81+z)
   # Split bamboo bundles with fine nodes, rope bindings and red cross-laces.
   for u,v in ((a+.038,x-.734),(x+.734,b-.038)):
    n=max(2,round((v-u)/(.106 if not far else .197)))
    r=(v-u)/n*.52
    for j in range(n):
     h=2.447-.026*((i+j)%3)
     A=u+(v-u)*(j+.5)/n
     bar(p(A,.416,.103),p(A,h,.103),r,bamboo[(i+j*3)%5],0,5)
     if not far:
      for t in [.736,1.38,2.04]:
       k=t+.057*((j+2*i)%3)
       bar(p(A,k),p(A,k+.037),r*1.064,0x705730,0,5)
    for t in (.56,1.77,2.336):
     bar(p(u,t,.16),p(v,t,.16),.034,ropeJP)
     if not far:bar(p(u,t+.061,.16),p(v,t+.061,.16),.023,edge)
   for u in (a,x-.733,x+.733):
    bar(p(u,.113,.166),p(u,2.577,.166),.066,edge)
    for h in (.592,2.281):
     bar(p(u,h,.165),p(u,h+.184,.165),.081,bengara,13)
     if not far:stud(p(u,h+.088,.241),s,.027)
   # Each oar runs in its own free bay. Nothing spans the working height.
   for v,r,c in ((.051,.088,blackJP),(.232,.034,trim),(.34,.041,bengara),(2.502,.084,bengara),(2.615,.087,edge)):
    bar(p(a,v,.113),p(b,v,.113),r,c,13)
   for y in (.75,2.425):
    bar(p(x-.709,y,.103),p(x+.709,y,.103),.059,kuri)
   for j in range(3):
    bar(p(x-.639,.479+.092*j,.092),p(x+.639,.479+.092*j,.092),.042,0x693e27)
   # Knees at the bulkheads, clear of the moving thole-pin.
   bar(side(a,.238,s,.107),p(a,.074,.135),.087,ink)
   box(p(a,.105,.14),(.171,.155,.189),kuri)
   stud(p(a,.109,.229),s)
   if i in (1,3,5,7):
    box(p(a,1.274,.192),(.743,1.143,.091),indigo,13)
    for y in (.74,1.827):box(p(a,y,.242),(.752,.044,.04),trim,13)
    seal(a,1.1+depth(a)+1.28,3.061,s,.292)
  # The top runs in a shallow rising curve from the waist to the ends.
  for j in range(16):
   def rail(t):
    x=(t-8)*1.2875
    return (x,3.72+depth(x)+.255*(x/10.3)**4,s*2.926)
   A,B=rail(j),rail(j+1)
   quad([line3(A[0],2.55,s,2.92),line3(B[0],2.55,s,2.92),B,A],ink,13)
   bar(A,B,.054,trim,13)
   if not j%2:bar(add(A,(0,-.117,0)),add(A,(0,.124,0)),.075,edge)
 # Covered ends: the fore and after racks have their own lifting cheek.
 # Fair the end of each screen down to the gun shelf, under the sheet leads.
 start('Seki • Gun shelf lintels and rising end rails')
 for s in S:
  for d in S:
   for j in range(8):
    def rail(t):
     return (d*(10.25+3.36*t),3.391+.611*(1.-t)**3+.089*t*t,s*(3.005+.032*sin(pi*t)))
    l=j/8;r=(j+1)/8
    a,b=rail(l),rail(r)
    quad([a,b,(b[0],3.198,b[2]),(a[0],3.198,a[2])],indigo,13)
    bar(a,b,.069,edge)
    bar(add(a,(0,-.046,.036*s)),add(b,(0,-.046,.036*s)),.038,trim,13)
   bar((10.26*d,3.026,3.047*s),rail(.0),.088,kuri)
   bar((13.548*d,3.054,3.047*s),rail(1.),.079,kuri)
   for i in range(3):
    v=10.895+1.065*i
    for k in S:
     bar((v*d+.324*k,3.186,s*3.064),(v*d+.324*k,3.396,s*3.064),.062,edge)
   # Fore hooks slung on the quarter above the flared forward boards.
   if d==1:
    eye=(14.58,3.063,3.043*s);toe=(14.032,1.394,s*3.001)
    bar((13.21,3.289,2.827*s),(14.692,3.336,s*3.004),.072,edge)
    bar((14.221,2.308,2.407*s),(14.692,3.336,s*3.004),.087,kuri)
    bar((14.641,3.336,3.004*s),eye,.047,ropeJP)
    path([add(eye,(.126*cos(i*pi/7),.126*sin(i*pi/7),0))for i in range(15)],.036,0x494137,2,5)
    bar(eye,toe,.073,0x33302c,2,7)
    cp=lerp(eye,toe,.234)
    bar(add(cp,(-.446,.137,0)),add(cp,(.446,-.137,0)),.075,0x975828)
    for k in S:
     path([toe,add(toe,(.316*k,.076,0)),add(toe,(.568*k,.413,.084*s))],.071,0x383332,2,6)
     tri([add(toe,(.397*k,.328,0)),add(toe,(.632*k,.252,0)),add(toe,(.56*k,.637,.115*s))],0x3e3832,2)
    bar(toe,(13.244,1.828,s*3.093),.036,ropeJP)
  # Aft timber knees support the projecting side ledge.
  for i in range(5):
   x=-13.756-i*.727;w=sekiProfile(-x,-1)[0]
   A=side(x,.7,s,.064);B=(x,1.89,w*s)
   bar(A,B,.097,edge)
   bar(B,add(B,(0,.119,.025*s)),.122,kuri)
   stud(B,s)
  for x in (-16.76,-13.683):
   z=sekiProfile(-x,-1)[0]
   bar((x,1.954,z*s),(x,2.921,z*s),.095,edge)
   bar((x,2.85,z*s),(x,2.969,z*s),.113,trim,2,6)
  # Short gallery curtains leave the cabin windows and helm sightline open.
  for j in range(4):
   a=13.708+j*.762;b=a+.753
   def N(t,h):
    x=a+t*(b-a);w,H=sekiProfile(x,-1)
    return -x,H+.17+h+.035*cos(t*2*pi),s*(w+.076+.032*sin(pi*t))
   for k in range(6):
    u=k/6;v=(k+1)/6
    quad([N(u,-.336),N(v,-.336),N(v,.095),N(u,.095)],indigo,13)
    bar(N(u,-.254),N(v,-.254),.021,bone30,13)
   bar(N(0,.096),N(1,.096),.044,kuri)
   bar(N(0,-.37),N(0,.13),.035,trim)
   bar(N(0,.092),add(N(0,.092),(0,-.19,-s*.122)),.049,edge)
 start('Seki • Low yakata relief and roof furniture')
 cx=-15.285
 # Modest ridge, carved gable and eaves. A single low command station.
 for s in S:
  for x in (cx-1.498,cx,cx+1.498):
   for j in range(3):
    box((x,3.515+.129*j,s*(2.007+.084*j)),(.156+.093*j,.12,.263+.043*j),kuri if j%2 else bengara,13)
   bar((x,3.328,1.99*s),(x,3.798,2.257*s),.059,edge)
   stud((x,3.725,2.338*s),s,.052)
  for x in (cx-.75,cx+.75):
   # Rolled woven screens under the timber noses.
   for i in range(5):
    box((x,3.731-i*.061,2.009*s),(1.329,.055,.047),bamboo[(i+1)%5],13)
   for k in S:box((x+.419*k,3.595,2.045*s),(.052,.326,.028),edge)
   bar((x-.728,3.439,2.018*s),(x+.728,3.439,2.018*s),.059,bamboo[2])
   if not far:
    for j in range(3):box((x,2.806+j*.187,1.981*s),(1.169,.023,.029),kuri,0)
  # Outboard decorative roof battens and ridge clips.
  for i in range(15):
   u=(i-7)/7
   path([(cx+1.94*u,4.828-1.146*w+.34*w*w+.086*u*u*w,w*s*(2.197+.091*u*u))for w in (0,.25,.5,.75,1)],.043,0x383938,2,5)
   p=(cx+1.94*u,4.004+.086*u*u,s*(2.2+.091*u*u))
   if not far:stud(p,s,.045)
  # Small triangular bargeboard, distinct from a tiled castle roof.
  def g(u):
   return cx+u,4.529-.362*abs(u)**.9,s*2.192
  tri([g(-1.064),g(0),g(1.064)],bone30,13)
  for k in S:
   bar(g(k*1.08),g(0),.074,edge)
   bar(add(g(k*1.08),(0,.032,.033*s)),add(g(0),(0,.032,.033*s)),.034,trim,13)
   for j in range(4):
    a=k*j*.268;b=a+k*.268
    quad([g(a),g(b),(cx+b,4.529,s*1.186),(cx+a,4.529,s*1.186)],tile,13)
  bar(g(-1.081),g(1.081),.076,edge)
  seal(cx,4.277,2.282,s,.185,trim)
  for x in (cx+1.811,cx-1.811):
   bar((x,4.691,.025*s),(x,4.935,.026*s),.115,edge)
   if s==1:bar((x,4.85,0),(x,4.981,0),.091,trim,2)
  # Small red standards anchored to the inner end of the rail.
  x=-13.931;z=2.067*s
  bar((x,1.945,z),(x,6.418,z),.051,kuri)
  bar((x,6.418,z),(x,6.554,z),.068,trim,2)
  bar((x-.778,6.351,z),(x+.07,6.351,z),.043,edge)
  for i in range(10):
   for j in range(5):
    def F(u,v):return (x-.019-.715*u-.089*v,6.322-v*1.653+.063*v*sin(pi*u),z+.076*sin(4*u+v)*v)
    a,b=i/10,(i+1)/10;c,d=j/5,(j+1)/5
    quad((F(c,a),F(d,a),F(d,b),F(c,b)),bone30 if i in (1,7,9) else bengara,13)
  for i in range(4):
   p=F(0,i/4);bar(p,(x,p[1],z),.028,ropeJP)
  # Lanterns behind the side stair, on thin sheltered stanchions.
  x=-16.639;z=s*2.015
  bar((x,2.719,z),(x,3.418,z),.045,kuri)
  for j in range(4):
   a=j*pi/4;b=(j+1)*pi/4
   p=(x,3.37-.257*cos(a),z);q=(x,3.37-.257*cos(b),z)
   rod(p,q,.102+.098*sin(a),0xe5ac59,13,9,.102+.098*sin(b),cap=True)
   bar(p,add(p,(0,.036,0)),.101+.111*sin(a),edge)
 start('Seki • Narrow walk lashings and gear')
 # Ship's centreline remains clear for the crew. Only add low fittings here.
 for s in S:
  for x in (-9.95,-7.19,-4.8,-2.41,0,2.4,4.8,7.2,9.95):
   box((x,1.17,s*.617),(.105,.097,.463),edge)
   if not far:bar((x,1.116,s*.661),(x,1.222,s*.661),.048,trim,2)
  for x in (10.529,-10.529):
   box((x,2.191,1.815*s),(.19,.566,.176),kuri)
   box((x,2.446,1.815*s),(.334,.092,.195),edge)
  for x in (-11.66,11.70):
   plank=1.246*s
   for k in range(4):
    box((x+.258*k-.359,1.95,plank),(.24,.026,.183),kuri)
 # Bound mooring posts under the cutwater.
 for s in S:
  x=15.86
  bar((x,1.971,s*.963),(x,2.679,s*.963),.089,kuri)
  bar((x,2.612,s*.963),(x,2.777,s*.963),.112,edge)
  for j in range(3):
   bar((x,2.26+j*.086,s*.963),(x,2.315+j*.086,s*.963),.109,ropeJP)

def sekiEndGun(a,b,r):
 # A stepped cast muzzle with a genuine bore, oriented to the original seat.
 axis=norm(sub(b,a));v=norm(cross(axis,(0,1,0)));up=norm(cross(v,axis))
 def at(w,d,t):
  return add(lerp(a,b,w),add(mul(v,r*d*cos(t)),mul(up,r*d*sin(t))))
 n=9 if far else 16
 profile=[(0,.63),(.046,.85),(.095,.982),(.135,1.066),(.157,1.066),(.162,.98),
          (.343,.865),(.355,.964),(.378,.957),(.391,.861),(.75,.69),(.776,.738),(.796,.738),
          (.818,.674),(.91,.665),(.942,.78),(.967,.861),(.994,.831),(1,.596),(1,.414),(.969,.402),(.812,.388)]
 for j,((u,d),(w,e)) in enumerate(zip(profile,profile[1:])):
  tone=0x151411 if j>18 else 0x90774f if j in (3,7,11,16) else 0x48423a
  for k in range(n):
   A=2*pi*k/n;B=2*pi*(k+1)/n
   quad([at(u,d,A),at(u,d,B),at(w,e,B),at(w,e,A)],tone,2)
 for k in range(n):
  for u,d in (profile[0],profile[-1]):
   tri([at(u,0,0),at(u,d,2*pi*k/n),at(u,d,2*pi*(k+1)/n)],0x12100f,0)
