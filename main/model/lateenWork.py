"""Local timber work. Use the real upper and main decks at every step."""
def rosetteA(P,u,v,r,col,leaves=8):
 def disk(rad,d,color):
  count=12 if far else 24
  def point(i):return P(u+rad*cos(i*2*pi/count),v+rad*sin(i*2*pi/count),d)
  for i in range(count):tri([P(u,v,d),point(i),point(i+1)],color,13)
 disk(r,.013,col);disk(.84*r,.022,coalW)
 for j in range(leaves):
  t=j*2*pi/leaves
  def polar(dt,k):return P(u+r*k*cos(t+dt),v+r*k*sin(t+dt),.036)
  quad([polar(0,.18),polar(.33,.41),polar(0,.767),polar(-.33,.41)],col,13)
 disk(.164*r,.048,brz)
def lateenStern():
 Y=level(-17);W=deckHalf(-17)
 if gulf:
  # Two raised, raked transoms. The small boat's flared sweep is
  # continuous; on the sambuk, the deeper carved rails turn into wings.
  wide=not smallDhow
  height=1.32 if wide else .91
  ledge=1.34 if wide else 1.19
  def cross(z,h,d=0):
   f=h/height;u=z/(W*ledge)
   return (-17.46-(.73 if wide else .429)*f-d+.143*u*u,Y+h+(.323 if wide else .51)*u*u*(.39+.61*f),z*(.94+.06*f))
  def bottom(u):return (-16.926,Y-1.94+.123*u*u,W*.94*u)
  def above(u,v):return cross(W*ledge*u,v*height)
  for j in range(14):
   a=j/7-1;b=(j+1)/7-1
   for i in range(5):
    l=i/5;t=(i+1)/5
    def Q(x,z):return lerp(bottom(x),above(x,0),z)
    quad([Q(a,l),Q(b,l),Q(b,t),Q(a,t)],tint(_body,.9+.05*((i+j)%4)),0)
    if not far:rod(Q(a,l),Q(b,l),.026,coalW,0,4)
   quad([above(a,0),above(b,0),above(b,1),above(a,1)],_frieze,13)
   quad([above(a,0),above(b,0),(-16.926,Y,W*b),(-16.926,Y,W*a)],_deck,1)
  for s in S:
   pts=[bottom(s),above(s,0),above(s,1)]
   pts2=[side(-15.21,_main+.177,s),side(-15.21,_upper,s),add(side(-15.21,_upper,s),(0,_rh,0))]
   for k in range(2):
    quad([pts[k],pts2[k],pts2[k+1],pts[k+1]],_body if k==0 else frameTint,13)
    bar(pts[k],pts2[k],.091,coalW)
    bar(pts[k],pts[k+1],.123,coalW)
   bar(pts[-1],pts2[-1],.105,_rail)
   tip=add(pts[-1],(-.192,.56,.05*s))
   bar(pts[-1],tip,.112,teak)
   rod(tip,add(tip,(-.107,.206,0)),.155,fillet,2,7,.05,cap=True)
   for i in range(3):
    u=s*(.443+.239*i)
    A=bottom(u);B=above(u,0)
    bar(A,add(B,(-.186,0,0)),.092,coalW)
    bar(lerp(A,B,.45),add(B,(-.34,-.043,0)),.093,teak)
   # A short working davit at either quarter, separate from the lamp.
   a=side(-15.426,_upper,s);b=add(a,(-1.07,1.673,s*.79));c=add(b,(-.996,.234,.373*s))
   bar(a,b,.086,coalW);bar(b,c,.104,teak)
   bar(add(a,(.65,0,0)),b,.058,teak)
   bar(c,add(c,(0,-.18,0)),.103,brz,2)
   for dz in (-.043,.043):bar(add(c,(0,-.128,dz)),add(c,(0,-.814,dz)),.024,hemp)
   bar(add(c,(0,-.812,0)),add(c,(0,-.558,0)),.095,kuriA,0,7)
   # Knee-to-cap strapping on the short open stern.
   for j in range(4):
    x=-15.136+1.36*j
    q=side(x,_upper,s,.097)
    bar(side(x,_main+.117,s,.105),q,.079,_rail)
    bar(add(q,(0,-.468,0)),add(q,(0,-.147,.203*s)),.073,teak)
    if not far:tack(add(q,(0,-.309,.173*s)),s)
  def strip(v,r,c,w):
   path([cross(W*ledge*(j/12-1),v*height,w)for j in range(25)],r,c,13 if c!=coalW else 0,6)
  for y,r,c,w in [(0,.145,coalW,.063),(.124,.049,_leaf,.102),(.853,.06,_leaf,.056),(1,.123,_rail,.051),(1.051,.045,fillet,.069)]:
   strip(y,r,c,w)
  n=8 if wide else 6
  for j in range(n+1):
   z=W*ledge*(2*j/n-1)*.893
   rosetteA(cross,z,height*.475,.284 if wide else .221,fillet if j%2 else bone)
   if j<n and not far:
    u=z+W*ledge*.893/n
    bar(cross(u,height*.215,.054),cross(u,height*.743,.054),.027,teak)
  for i in range(7):
   u=(i-3)*.28
   bar(bottom(u),above(u,0),.053,kuriA)
  # Project the same plank bands around the lower stern, under its counter.
  for l in (.24,.49,.78):
   path([lerp(bottom(j/8),above(j/8,0),l)for j in range(-8,9)],.058 if wide else .047,kuriA,0,5)
  for s in S:
   for i in range(11 if wide else 8):
    a=i/(11 if wide else 8);b=(i+1)/(11 if wide else 8)
    ptsFore=add(side(-11.03,_upper,s,.123),(0,.107,0))
    if wide:
     q=lerp(above(s,.173),ptsFore,a);r=lerp(above(s,.173),ptsFore,b)
     bar(q,add(q,(0,.667,0)),.051,teak)
     bar(add(q,(0,.641,0)),add(r,(0,.641,0)),.062,fillet,13)
 else:
  # The open counter is part of the silhouette. No glassed-in gallery.
  def deck(u,t):
   return (-16.81-2.76*t,Y+.459*t+.057*u*u,(W*(1.-t)+2.256*t)*u)
  for j in range(16):
   a=j/8-1;b=(j+1)/8-1
   quad([deck(a,0),deck(b,0),deck(b,1),deck(a,1)],tint(_deck,.866+.03*(j%6)),1)
   bar(deck(a,0),deck(a,1),.029,coalW)
  for s in S:
   for j in range(3):
    z=s*(.34+.3*j)
    A=side(-15.72,_main-.291,s);A=(A[0],A[1],A[2]*abs(z))
    B=deck(z,1);B=add(B,(0,-.11,0))
    knee=(A[0]-.877,Y-.836,z*1.78)
    path([A,knee,add(B,(.467,-.518,0)),B],.133,_rail,0,5)
    bar(add(deck(z,0),(0,-.127,0)),B,.133,kuriA)
    if not far:bar(knee,add(deck(z,.35),(0,-.124,0)),.069,fillet,2)
   for k in range(2):
    def P(u,h):return add(deck(s,u) if k==0 else deck(s*(1.-u),1.),(0,h,0))
    for h,r,c in [(-.17,.147,coalW),(-.037,.076,fillet),(.048,.121,crimson),(.48,.042,kuriA),(.843,.091,kuriA),(.915,.031,fillet)]:
     bar(P(0,h),P(1,h),r,c,13 if c==fillet else 0)
    for i in range(6):
     a=P(i/6,.024);b=P(i/6,.904)
     bar(a,b,.054,coalW)
     if not far:
      bar(lerp(a,b,.26),lerp(a,b,.73),.079,teak)
      bar(lerp(a,b,.76),lerp(a,b,.83),.083,fillet,2)
   def rear(u,v,d):return (-19.61-d,Y+.454+v,u)
   rosetteA(rear,s*1.734,.427,.334,fillet)
   # Open scuppers and rail knees under the swept counter.
   for i in range(6):
    x=-16.6+1.075*i
    p=side(x,_upper,s,.103)
    bar(side(x,_main+.139,s,.095),p,.096,coalW)
    bar(add(p,(0,-.43,0)),add(p,(0,0,s*.229)),.087,teak)
    tack(add(p,(0,0,.254*s)),s)
 _light()
kuriA=0x522c1e
def lateenWorks():
 details()
 quarters()

def details():
 # Lashings are fixed to the exposed deck gear, not to moving yards.
 def coil(x,z,r=.32):
  if far:return
  for j in range(4):
   w=r*(.48+.14*j)
   path([(x+w*cos(i*pi/9),level(x)+.05+.003*j,z+w*sin(i*pi/9)) for i in range(19)],.026,husk,0,4)
 def ring(p,r,axis=0):
  path([add(p,(r*cos(i*pi/7),r*sin(i*pi/7),0)if not axis else(0,r*sin(i*pi/7),r*cos(i*pi/7)))for i in range(15)],.034,brz,2,5)
 def standing(p,q,n=5):
  # Tapered lanyards through a pair of walnut deadeyes.
  for a in (.064,.417):
   b=lerp(p,q,a)
   rod(add(b,(0,0,-.064)),add(b,(0,0,.064)),.152,teak,0,7,.134,cap=True)
  for i in (-1,0,1):
   d=(.057*i,0,.074)
   bar(add(lerp(p,q,.07),d),add(lerp(p,q,.409),d),.021,husk,0,4)
  bar(lerp(p,q,.48),q,.042,hemp)
 def reedRoof(x0,x1,w,H,bow,rise,paint):
  # Mat over the hatch on 24, elevated textile shade on the 25 helm.
  # Both ends are open to the wind; the far meshes keep the camber.
  def R(u,v):
   return x0+(x1-x0)*u,H+bow*u+rise*(1-v*v)-.166*sin(pi*u)**2, v*w
  for s in S:
   for u in (0,1):
    x=R(u,s)[0]
    p=(x,level(x)-.033,s*.922*w);q=R(u,s)
    bar(p,add(q,(0,.112,0)),.082,teak,0,6)
    bar(lerp(p,q,.739),R(.113 if u==0 else .887,s),.064,coalW)
    if not far:bar(lerp(p,q,.939),q,.092,husk)
   for i in range(12):
    a=i/12;b=(i+1)/12
    for j in range(5):
     l=s*j/5;r=s*(j+1)/5
     q=[R(a,l),R(b,l),R(b,r),R(a,r)]
     quad(q,tint(paint if i%5==0 else reed if smallDhow else bone,.965+.033*(i%3)),13)
    A=R(a,s);B=R(b,s)
    d=(0,-.21 if smallDhow else -.32,0)
    quad([A,B,add(B,d),add(A,d)],paint,13)
    bar(add(A,d),add(B,d),.028,fillet,13,4)
    if not far or not i%3:path([R(a,k*s/5)for k in range(6)],.032,teak,0,5)
   path([R(k/12,s)for k in range(13)],.065,teak,0,5)
  path([R(k/12,0)for k in range(13)],.063,coalW,0,5)
  path([R(1,k/5)for k in range(-5,6)],.057,teak,0,5)
 def gunwale(a,b,H,s):
  n=round((b-a)/(.88 if gulf else 1.036))
  def pt(x,h,o):return add(side(x,H,s,o),(0,h,0))
  for j in range(n):
   x=a+(b-a)*(j+.5)/n
   step=(b-a)/n
   # Interlocking palm leaves and paired wave marks follow the sheer.
   def D(u,v,z=.093):return pt(x+step*u,v,z)
   if smallDhow:
    for u in (-1,1):
     quad([D(u*.31,-.259),D(u*.151,-.114),D(0,-.259),D(u*.151,-.401)],bone,13)
     if not far:tack(D(u*.151,-.259,.099),s,.037)
   elif gulf:
    for t in (-1,1):
     quad([D(-.467*t,-.105),D(-.29*t,-.105),D(.041*t,-.352),D(-.047*t,-.421)],bone if smallDhow else fillet,13)
    if not far:
     quad([D(-.095,-.134),D(0,-.197),D(.095,-.134),D(0,-.092)],crimson,13)
   else:
    for k in range(3):
     u=(k-1)*.288
     quad([D(u-.084,-.122),D(u+.038,-.122),D(u+.114,-.351),D(u-.014,-.351)],fillet if k==1 else bone,13)
   if not j%2:
    x0=x-step*.492
    bar(pt(x0,-.558,.136),pt(x0,_rh+.115,.057),.073,kuriA)
    bar(pt(x0,_rh,.064),pt(x0,_rh+.15,.064),.091,brz,2)
   if not far and (j%3==0 or not gulf):
    bar(D(-.5,-.479),D(.5,-.479),.025,_leaf,13,4)
  if not gulf:
   # Tight crimson weather cloth, punctuated by the dark tops of the knees.
   for i in range(n):
    u=a+(b-a)*i/n;v=a+(b-a)*(i+1)/n
    quad([pt(u,.073,.108),pt(v,.073,.108),pt(v,.444,.104),pt(u,.444,.104)],tint(crimson,.93+.035*(i%4)),13)
    bar(pt(u,.429,.108),pt(v,.429,.108),.035,fillet,13)
    bar(pt(u,.024,.124),pt(u,.551,.124),.05,coalW)
 start('Flank • inlaid strakes and carved risers')
 for s in S:
  for a,b,H in [(-17,_aft,_upper),(_aft,_fore,_main),(_fore,18,_fo)]:
   gunwale(a,b,H,s)
  # Battered strakes at the high after end, well above the iron belt.
  for v,r,c in [(.12,.098,coalW),(.30,.052,fillet),(.48,.072,frameTint)]:
   path([side(x,_main+v,s,.096) for x in _stations(-16.87,_aft)],r,c,13,6)
  for j in range(9):
   x=-16.78+(_aft+16.78)*(j+.5)/9
   y=.5*(_main+_upper)
   p=side(x,y,s,.085)
   H=(_upper-_main-.94)*.449
   if H>.20:
    for u in (-1,1):
     A=add(p,(0,H*u,0));B=add(p,(.35,.08*u,0))
     bar(A,B,.039,fillet if gulf else teak,13)
    if not far:tack(add(p,(0,0,s*.059)),s,.061)
  # Ground tackle: head block, fall and short chain restrained at sea.
  tip=add(side(13.93,_fo,s,.86),(0,.50,0));lower=add(tip,(-.49,-1.95,0))
  bar(side(13.44,_fo-.286,s,.122),tip,.08,kuriA)
  for d in (-.043,.043):
   path([add(tip,(d,.034,0)),add(tip,(-.113+d,-.553,s*.076)),add(lower,(.316+d,1.204,0))],.025,hemp,0,5)
  ring(add(tip,(-.048,-.177,s*.037)),.167)
  bar(lower,side(12.425,_fo-.54,s,.18),.052,husk)
  for h in (.24,.49,.74):bar(lerp(tip,lower,h),lerp(tip,lower,h+.041),.125,brz,2,6)
 start('Standing fittings • belaying pins and coiled falls')
 for j,x in enumerate(_posts['masts']):
  y=level(x)
  for i in range(4):
    r=(.336 if not smallDhow else .296)
    h=y+.51+.082*i
    rod((x,h,0),(x,h+.069,0),r,husk,0,9)
  for s in S:
   p=(x-.23,y+.168,s*.52)
   standing(p,add(p,(.088,1.524,.105*s)))
   bar(add(p,(0,-.148,0)),add(p,(0,.31,0)),.071,coalW)
   for i in range(4):
    z=s*(deckHalf(x)-.325)
    u=x+i*.21-.37
    bar((u,level(u)+.21,z),(u,level(u)+.821,z),.046,teak)
    bar((u,level(u)+.8,z),(u,level(u)+.89,z),.066,husk)
   for i in (-.54,.54):
    u=x+i
    bar((u,level(u),z),(u,level(u)+.77,z),.077,coalW)
   bar((x-.56,level(x-.56)+.557,z),(x+.56,level(x+.56)+.557,z),.089,teak)
   coil(x-.74,s*.721,.29)
 # Carved planks and modest inboard gear. Keep the passage between holds free.
 start('Work deck • hatch fastenings and water jars')
 for x,y,a,b in _posts['hatches']:
  for s in S:
   ring((x,y+.334,s*b),.113)
   for k in (-1,1):
    box((x+k*a*.838,y+.314,s*b),(.166,.064,.187),wrought,2)
   z=(min(deckHalf(x-.73),deckHalf(x+.73))-.67)*s
   if abs(z)>b+1.56:
    for i in (-.524,.524):
     u=x+i;t=level(u)
     for l,h,r,R in [(0,.29,.16,.326),(.29,.55,.326,.311),(.55,.714,.311,.163),(.714,.8,.163,.186)]:
      rod((u,t+l,z),(u,t+h,z),r,0x965233 if gulf else 0x76462a,0,8,R,cap=True)
     for v,r in ((.264,.323),(.421,.328),(.764,.189)):
      rod((u,t+v,z),(u,t+v+.042,z),r+.014,husk if gulf else wrought,0,8)
 # Paired mooring knees, short sweeps and worn rope fenders.
 for s in S:
  for x in (-10.76,10.081,13.14):
   p=side(x,rawdeck(_ship,x),s,-.27)
   bar(p,add(p,(0,.874,0)),.118,coalW)
   bar(add(p,(0,.74,0)),add(p,(0,.96,0)),.137,brz,2)
  for x in ((-8.69,-2.77,2.93,9.856) if smallDhow else (-13.687,-1.366,1.431,10.105)):
   H=rawdeck(_ship,x)
   def knot(t,d):
    return side(x+.29*cos(t),H-.476+.386*sin(t),s,d)
   for j in ([-.044,.061] if far else [-.081,.0,.077]):
    path([knot(k*pi/8,.556+j)for k in range(17)],.068,husk if j>=0 else teak,0,5)
   for i in (-1,1):
    bar(knot(pi/2+i*.432,.535),add(side(x-.192*i,H,s,.104),(0,.396,0)),.033,hemp,0,4)
    bar(knot(i*pi/3,.452),knot(i*pi/3,.639),.079,teak)
  if gulf:
   # Hand-bound spare paddles and stays along the quarter.
   for z in (0.,.168):
    def end(x):return add(side(x,_main,s,.168),(0,.246+z,0))
    bar(end(-5.711),end(-.967),.051,teak)
    rod(end(-1.26),end(-.371),.086,ashA,0,6,.175,cap=True)
 start('Quarter shelter and steering gear')
 if smallDhow:
  reedRoof(-3.883,-.184,1.262,4.452,.027,.278,turq)
 elif gulf:
  reedRoof(-16.38,-13.447,1.83,10.356,-.577,.437,verd)
 else:
  # Steer from an open deck behind the mizzen. Carved quarter rails
  # continue around the flying platform rather than a glazed cabin.
  for s in S:
   for i in range(5):
    x=-16.977+i*1.41
    p=side(x,_upper,s,.164)
    bar(add(p,(0,-.176,0)),add(p,(0,.873,0)),.098,coalW)
    bar(add(p,(0,.795,0)),add(p,(0,.974,0)),.119,brz,2)
    if i<4:
     q=side(x+1.41,_upper,s,.164)
     for h in (.21,.69):bar(add(p,(0,h,0)),add(q,(0,h,0)),.061,crimson,13)
     for d in (.21,.39,.57,.75):
      u=lerp(p,q,d)
      bar(add(u,(0,.18,0)),add(u,(0,.696,0)),.047,teak)
 # Stem post risers and binding. The unrigged xebec sprit needs a
 # visible heel and a martingale down to the fixed cutwater.
 start('Stem and bobstay • gammoning and heel')
 reach,rise={24:(1.53,1.42),25:(2.05,1.67),26:(2.56,1.04)}[_code]
 H=level(18)
 for s in S:
  A=(17.56,H-.56,s*.18);B=(18.27,H-.084,s*.22);C=(18.+reach,H+rise,.106*s)
  curve([A,B,add(C,(-.331,-.484,0)),C],.126,coalW,0,11)
  curve([A,add(B,(0,.256,0)),add(C,(-.284,-.152,0)),C],.052,fillet,13,11)
  for j in range(4):
   a=lerp(B,C,.18+.17*j)
   bar(add(a,(-.114,-.17,0)),add(a,(0,.013,.045*s)),.061,husk)
  if not gulf:
   lo=(16.75,level(16.75)+2.68,0);hi=(23.6,H+3.8,0)
   for x in (16.137,16.813):
    p=(x,level(x),s*.536)
    E=(x,level(x)+1.983,s*.512)
    bar(p,E,.118,teak)
    bar(E,add(lo,((x-16.75)*.31,0,.083*s)),.114,coalW)
    for f in (.28,.38,.81):
     bar(lerp(p,E,f),lerp(p,E,f+.047),.128,husk)
   Q=lerp(lo,hi,.262)
   for dx in (-.22,-.08,.06,.20):
    bar(add(Q,(dx,.13,.162*s)),add(B,(dx,-.33,.22*s)),.038,husk)
   # A paired stem knee and an eye at the chain plate transfer the
   # bobstay load into the bow, clear of the central figurehead pin.
   eye=(18.33,H-.387,.349*s)
   shoulder=side(16.345,3.72,s,.026)
   rootBlock=side(16.712,3.971,s,.045)
   toe=add(B,(.022,-.018,.169*s))
   bar(shoulder,eye,.106,coalW)
   bar(rootBlock,eye,.084,teak)
   bar(toe,eye,.106,teak)
   bar(lerp(eye,toe,.086),lerp(eye,toe,.307),.14,wrought,2,7)
   stud=add(eye,(0,0,.067*s))
   ring(stud,.121)
   tack(eye,s,.106)
   for j in (.56,.891):
    point=lerp(lo,hi,j)
    bar(point,stud,.042,hemp)
    for a in (.016,.044,.927,.958):
     bar(lerp(stud,point,a),lerp(stud,point,a+.022),.06,husk)
   for j in range(4):bar(lerp(lo,hi,.211+j*.024),lerp(lo,hi,.225+j*.024),.179,teak,0,6)
  else:
   bar((16.872,level(16.872),.223*s),add(B,(0,.169,0)),.103,teak)
   for u in (.18,.31,.49):
    p=lerp(B,C,u)
    bar(p,add(p,(.053,.16,.031*s)),.116,brz,2)
ashA=0xae713f

def quarters():
 # Tuck the wales into a scarf on the wing transom. The deckhouse is
 # below the existing quarterdeck; its opening clears the centre stair.
 start('Quarter • screens, shelf and knees')
 Y=level(-17);W=deckHalf(-17)
 for s in S:
  if gulf:
   # Pair of small scuppers set into each side, without a gallery of glass.
   for i in range(3 if not smallDhow else 2):
    x=-14.884+1.83*i;h=(_upper+_main)/2+.03
    def p(u,v,d):return side(x+u,h+v,s,.195+d)
    for j in range(7):
     a=(j/7-.5)*1.15;b=a+.164
     quad([p(a,-.327,0),p(b,-.327,0),p(b,.331,0),p(a,.331,0)],0x291d16,0)
     if not far:bar(p(a,-.314,.021),p(a,.314,.021),.033,teak)
    for y in (-.353,.349):
     path([p(.146*k,y,.039)for k in range(-4,5)],.068,kuriA,0,5)
     path([p(.146*k,y+.047,.074)for k in range(-4,5)],.023,fillet,13,4)
    for x0 in (-.579,.579):bar(p(x0,-.37,.037),p(x0,.361,.037),.061,kuriA)
    for k in (-1,0,1):
     bar(p(-.569,.198*k,.049),p(.573,.198*k,.049),.047,verd)
    if not smallDhow:
     for j in range(4):
      t=(j-1.5)*.252
      for sign in S:bar(p(t-.126,.227*sign,.106),p(t+.126,-.227*sign,.106),.022,fillet,13)
   # Bevelled quarter block and projecting carved cleat at the lashing point.
   for j in range(3):
    x=-16.63+j*.545
    q=side(x,_main+.451,s,.061)
    a=add(q,(-.29,.626,.279*s))
    bar(q,a,.106,teak)
    bar(lerp(q,a,.714),a,.127,frameTint,13)
    tack(a,s,.068)
   # Curved returns. Each lip meets an existing side timber.
   for h,col,r in ((.108,coalW,.07),(.219,fillet,.05),(lowGun-.641,coalW,.09),(lowGun-.531,fillet,.046)):
    path([side(-17,h,s,r*.71),add(side(-17,h,s,r*.71),(-.073,.049,0)),(form.stern(form.height(-17,h))-.092,form.height(-17,h)+.086,s*.423)],r,col,13,4)
   # Canvas side skirts below the shade, independent of the stern lanterns.
   if not smallDhow:
    for j in range(7):
     def T(t,v):
      return (-16.38+t*2.933,10.356-.577*t-.166*sin(pi*t)**2-v,s*(1.841+.052*v))
     a=j/7;b=(j+1)/7
     quad([T(a,.21),T(b,.21),T(b,.611),T(a,.61)],verd if j%2 else frameTint,13)
     tri([T(a,.611),T((a+b)/2,.781),T(b,.611)],fillet,13)
     bar(T(a,.212),T(b,.212),.04,husk)
  else:
   # Xebec stern apron and carved rails below the two corner lights.
   for i in range(7):
    x=-16.788+.936*i
    A=side(x,_upper-.89,s,.161)
    B=side(x+.84,_upper-.89,s,.161)
    C=side(x+.84,_upper-.494,s,.157)
    D=side(x,_upper-.494,s,.157)
    quad([A,B,C,D],crimson,13)
    bar(A,B,.039,fillet,13)
    bar(A,D,.045,coalW)
    for u in (.25,.5,.75):
     p=lerp(lerp(A,B,u),lerp(D,C,u),.51)
     tack(p,s,.063 if u==.5 else .041)
   for i in range(7):
    a=i/7;b=(i+1)/7
    def apron(t,v):return (-16.82-2.76*t,Y+.469*t+v,s*(W+(2.256-W)*t+.065))
    quad([apron(a,.037),apron(b,.037),apron(b,.446),apron(a,.446)],0x61281d,13)
    bar(apron(a,.28),apron(b,.28),.027,fillet,13)
    bar(apron(a,.159),apron(a,.65),.047,coalW)
   # Quarter pennants secured to the outer stanchions. Their lower edges
   # stop above the kickboard and well clear of the tiller.
   x=-19.386;y=Y+.423;z=2.177*s
   bar((x,y,z),(x-.269,y+2.256,z),.061,teak)
   rod((x-.269,y+2.256,z),(x-.297,y+2.428,z),.101,brz,2,7,.032,cap=True)
   for j in range(8):
    def penn(t,v):
     return (x-.244-1.732*t,y+2.156-.192*t-v*(.667-.631*t)+.052*sin(t*5.7),z+.179*sin(4.55*t)*t)
    a=j/8;b=(j+1)/8
    for l,h,c in [(0,.42,crimson),(.42,.6,fillet),(.6,1.,crimson)]:
     quad([penn(a,l),penn(a,h),penn(b,h),penn(b,l)],c,13)
 # Hinged access hatch at the step and rope-bound deck skids.
 for s in S:
  z=s*1.604
  y=level(_aft+.06)
  for i in range(6):
   box((_aft+.015,y+.781,z+(i-2.5)*.179),(.074,1.516,.169),tint(teak,.89+.037*i),0)
  for k in S:
   box((_aft+.079,y+.742,z+.547*k),(.125,1.62,.097),coalW)
   box((_aft+.095,y+.753+.502*k,z),(.149,.087,1.08),wrought,2)
 # Low cargo weave and timber skids on the Gulf boats. Leave open
 # handspike clearances along the after hatch and through the mast partners.
 if gulf:
  start('Hold • spare coir and baskets')
  for s in S:
   x0=-4.845 if smallDhow else -2.52
   for i in range(2):
    x=x0+i*.766;y=level(x);z=s*(deckHalf(x)-.98)
    for h,r,R in [(0,.274,.311),(.193,.311,.356),(.398,.356,.343),(.601,.343,.259)]:
     rod((x,y+h,z),(x,y+h+.203,z),r,husk,0,9,R,cap=True)
    for k in range(8 if not far else 3):
     t=k/(7 if not far else 2);v=.071+t*.665
     r=.307+.068*sin(pi*t)
     rod((x,y+v,z),(x,y+v+.033,z),r,reed if k%3 else teak,0,9)
    for k in S:
     path([(x+.287*k,y+.08,z),(x+.353*k,y+.544,z),(x+.253*k,y+.829,z),(x,y+.857,z)],.035,teak,0,4)
 else:
  # Narrow transverse battens strengthen the open forecastle edge.
  for s in S:
   for j in range(5):
    v=side(12.148+j*.73,_fo,s,-.14)
    rod(v,add(v,(0,.634,0)),.058,kuriA,0,5)
    rod(add(v,(0,.59,0)),add(v,(0,.76,0)),.093,brz,2,6,.073,cap=True)
