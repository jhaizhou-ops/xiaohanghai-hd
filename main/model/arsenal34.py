"""External iron on the galley stays below the oar benches. The flanking gun
shelves are separate structures ahead of and behind the swept oar field."""
def galleyDress():
 S=S34
 for layer in (0,1,2):
  start(f'Armor {layer} Gun flats' if layer else 'Flank • end cabinets')
  D=(0.,.197,.352)[layer]
  for s in S:
   for d in S:
    x=x34*d
    # Taper the raised timberwork down to the loft, support the roundhouse.
    l=x34-1.695;r=x34+1.695
    H=h34+.53
    def P(t,y,w=0):
     return (d*t,y,s*(flatBeam+w))
    def G(t):
     return side(t*d,.27,s,.112)
    n=5 if layer==2 else 4 if layer else 8
    for j in range(n):
     a=l+(r-l)*j/n;b=l+(r-l)*(j+1)/n
     foot=h34-.562
     for low,high in [(foot,H)]:
      if layer:
       A=[P(p,y,D-.144)for p,y in [(a,foot),(b,foot),(b,H),(a,H)]]
       B=[P(p,y,D) for p,y in [(a+.024,foot+.016),(b-.024,foot+.016),(b-.024,H-.016),(a+.024,H-.016)]]
       quad(B,wash,9,0,[(float(480+d*18+j),32.+layer)]*4)
       for t in range(4):quad([A[t-1],A[t],B[t],B[t-1]],lead34,2)
      else:
       box(P((a+b)/2,(foot+H)*.5,-.071),((b-a)-.009,H-foot,.142),tint(door34,.93+.047*(j%4)),0)
       quad([P(a,foot),P(b,foot),G(b),G(a)],umber34,0)
     if not layer:
      for f in (.16,.282,.389):
       bar34(P(a,H-f,.038),P(b,H-f,.038),.018,umber34,0,4)
      quad([P(a,H),P(b,H),(d*b,H,0),(d*a,H,0)],door34,0)
    if not layer:
     for t in (l,r):
      bar34(G(t),P(t,H),.077,tar34)
      quad([P(t,foot),P(t,H),(d*t,H,0),(d*t,foot,0)],umber34,0)
    for y,w,col in [(H,.074,tar34),(H-.055,.034,fillet),(foot,.072,tar34),(foot+.06,.035,fillet)]:
     bar34(P(l,y,D+.075),P(r,y,D+.075),w,col,13)
    for u in (l+.029,l+.11,r-.11,r-.029):
     bar34(P(u,foot,D+.033),P(u,H,D+.033),.043,umber34)
    for p,h in banks34[0]:
     for k in (-1,1):
      t=p+k*.324
      bar34(P(t,H,D),P(t,h+.828,D+.066),.051,lead34,2)
 # Canted knees and an armoured shell around each raised end. The keel
 # and the narrow corsia are open between the two longitudinal runs.
 for layer in (0,1,2):
  start(f'Armor {layer} End wraps' if layer else 'Flank • cant ends and shutters')
  D=(.04,.197,.352)[layer]
  for s in S34:
   for d in S34:
    l=x34-1.695;r=x34+1.695;stop=18 if d>0 else 17
    H=h34+.538
    def hullPoint(t,y,z):
     w=side(t*d,form.deck,1)[2]
     if t<l:f=max(0.,(t-apronBase)/(l-apronBase))
     elif t>r:f=max(0.,1.-(t-r)/(stop-r))
     else:f=1.
     f=f**1.25
     end=.18 if d==1 else (2.14 if _code==23 else 1.25)
     width=(flatBeam*f+(w if t<l else end)*(1-f))
     h0=form.height(t*d,.276);v=.3+.7*min(1.,y/.43)
     w0=side(t*d,.276,1)[2]
     return (d*t,h0+(H-h0)*y,s*(w0*(1-v)+width*v+z*(.59+.41*f)))
    # Return the lapped belt to the stem and the rudder.
    for a,b,n in [(apronBase,l,2),(r,stop,7)]:
     for j in range(n):
      u=a+(b-a)*j/n;v=a+(b-a)*(j+1)/n
      for top,baseT in [(.509,0),(1.,.509)]:
       pts=[hullPoint(t,h,D) for t,h in ((u,baseT),(v,baseT),(v,top),(u,top))]
       quad(pts,wash if layer else door34,9 if layer else 0,0,[(500.+j,32.+layer)]*4)
       bar34(pts[0],pts[1],.027,lead34,2)
      if not layer:
       for f in (.28,.513,.737):
        bar34(hullPoint(u,f,D+.038),hullPoint(v,f,D+.038),.031,umber34)
       if not far:bar34(hullPoint(u,.834,D+.042),hullPoint(v,.834,D+.042),.033,fillet,13)
      bar34(hullPoint(u,1,D),hullPoint(v,1,D),.074,frameTint,13)
      if not far:bar34(hullPoint(u,.93,D),hullPoint(v,.93,D),.026,fillet,13)
      if j%2==0:
       bar34(hullPoint(u,0,D),hullPoint(u,1,D),.058,tar34)
       peg34(hullPoint(u,.842,D),s)
    for j in range(3):
     x=x34+(j-1)*1.06
     a=side(x*d,.18,s,.114)
     b=(x*d,h34-.539,s*(flatBeam+D))
     bar34(a,b,.087,lead34 if layer else umber34,2 if layer else 0)
     if layer==2:peg34(b,s,.064)
    if layer==2:
     for k in S34:
      x=x34+k*1.638
      bar34((x*d,h34-.566,s*(flatBeam+D)),(x*d,H,s*(flatBeam+D)),.073,tar34)
     bar34((d*l,h34-.57,s*(flatBeam+D+.056)),(d*r,h34-.57,s*(flatBeam+D+.056)),.051,fillet,13)
 galleyFurniture()

def galleyFurniture():
 start('Arsenal • deck grates and tackle')
 Y=apronTop
 for d in S34:
  x=(x34+.02)*d
  for j in range(11):
   z=(j-5)*.353
   box((x,Y+.006,z),(3.333,.037,.336),tint(0xa67745,.86+.035*((j*3)%6)),1)
  for s in S34:
   for x1 in (-1.382,1.382):
    z=s*(flatBeam-.336)
    p=(x+x1,Y-.016,z)
    bar34(p,add(p,(0,.738,0)),.088,umber34)
    finial34(add(p,(0,.691,0)),.669)
   # A leather mantlet and a mitred ledge above the closed iron leaves.
   z=s*(flatBeam+.011)
   box((x,Y+.252,z),(3.416,.356,.117),frameTint,13)
   for h,r,col in ((.087,.083,tar34),(.161,.028,fillet),(.421,.069,umber34),(.498,.026,fillet)):
    bar34((x-1.75,Y+h,z),(x+1.75,Y+h,z),r,col,13 if col==fillet else 0)
   for j in range(7):
    u=x+(j-3)*.46
    tri([(u-.183,Y+.372,z+s*.075),(u,Y+.148,z+s*.077),(u+.183,Y+.372,z+s*.075)],paper34 if j%2 else fillet,13)
   if not far:coil34(x+.55*d,Y+.054,s*1.647,.258)
 # Individual seat straps, raised runner rails, central hatch lids.
 for s in S34:
  w=.57 if _code==23 else .431
  y=1.79 if _code==23 else 1.12
  for j in range(18):
   u=-apronBase+(j+.5)*2*apronBase/18
   box((u,y+.041,w*s),(.157,.084,.129),copper34,2)
  if _code==23:continue
  for x in (-apronBase+.04,apronBase-.04):
   bar34((x,1.104,.484*s),(x,Y+.56,.484*s),.048,umber34)
   bar34((x,Y+.521,.484*s),(x*1.072,Y+.624,.484*s),.048,fillet,13)
 # A stepped prow with bronze jaws and a broad wearing strip.
 start('Arsenal • stem armour and beak')
 length={20:19.26,21:20.086,22:21.81,23:20.202}[_code]
 tip={20:1.86,21:1.92,22:2.106,23:2.407}[_code]
 for s in S34:
  def stem(u,h):
   return (16.35+u*(length-16.35),Y-.208+(tip-Y+.208)*u*u+h,s*((1-u)**1.55*1.052+.117))
  for j in range(12):
   a=j/12;b=(j+1)/12
   quad([stem(a,0),stem(a,.151),stem(b,.151),stem(b,0)],accent34,13)
   for y,col,w in ((-.054,umber34,.078),(.136,fillet,.047)):
    bar34(stem(a,y),stem(b,y),w,col,13)
   if j%2==0:
    bar34(stem(a,-.109),stem(a,.176),.071,lead34,2)
    peg34(stem(a,.064),s,.053)
  if _code in (20,21,22):
   # Tackle made fast under the rail, off the centreline slide.
   for u in (-1,1):
    z=s*(1.354+.11*u)
    path([(14.329,Y+.084,z),(15.025,Y+.106,z),(15.53,Y+.246,z*.716)],.038,tan34,0,4)
   badge34((14.887,Y+.141,1.937*s),s,.249,frameTint,4 if _code==20 else 8)
  if _code==22:
   curve([(15.684,1.836,s*1.806),(17.226,2.497,s*.959),(20.387,2.185,s*.404)],.09,fillet,13)
 if _code==23:
  # Embrasures are left open. Separate battens follow the elliptical
  # breastwork, stopping above the existing five firing arcs.
  def P(a,h,r):return (14.15+(3.78+r)*cos(a),h,(2.75+r)*sin(a))
  for j in range(32):
   a=(j/32-.5)*pi;b=a+pi/32
   for h,c,w in ((2.303,lead34,.113),(3.383,frameTint,.084),(3.445,fillet,.037)):
    bar34(P(a,h,.064),P(b,h,.064),w,c,13)
  for j in range(-2,3):
   for k in S34:
    a=j*pi/5+.153*k
    bar34(P(a,2.39,.056),P(a,3.393,.073),.07,lead34,2)
    finial34(P(a,3.45,.068),.57)
 # Distinct stern profiles, from plain aft lockers to the enclosed castle.
 start('Arsenal • carved quarter and awning ribs')
 if _code==20:
  for s in S34:
   z=1.365*s
   for x in (-16.363,-14.752,-13.053):
    a=(x,1.6,z)
    bar34(a,add(a,(0,.767,0)),.067,umber34)
    finial34(add(a,(0,.747,0)),.46)
   bar34((-16.39,2.295,z),(-13.05,2.295,z),.073,frameTint,13)
   for j in range(6):
    x=-16.27+j*.566
    bar34((x,1.85,z),(x+.256,2.29,z),.042,tan34)
    bar34((x+.256,2.29,z),(x+.569,1.85,z),.042,tan34)
   for j in range(3):
    a=(-15.946,2.361+.079*j,z)
    bar34(a,(-13.912,a[1],z),.049,door34)
   badge34((-15.52,2.046,s*1.532),s,.284,frameTint,4)
 elif _code in (21,22):
  royal=_code==22
  def roof(t,s):
   return (-16.55+4.68*t,3.518+.407*(1.-s*s)-.064*sin(4*pi*t)**2,(1.81+.29*t)*s) if royal else (-16.58+3.86*t,3.521+.292*(1.-s*s)-.065*sin(3*pi*t)**2,(1.646+.159*t)*s)
  for j in range(5 if royal else 4):
   t=j/(4 if royal else 3)
   path([add(roof(t,k*.167),(0,.043,0))for k in range(-6,7)],.055,fillet,13,5)
   if royal:finial34(roof(t,0),.612)
  for s in S34:
   n=12 if royal else 9
   for j in range(n):
    a=roof(j/n,s);b=roof((j+1)/n,s)
    hem=add(lerp(a,b,.5),(0,-.362,0))
    for p in (a,b):bar34(p,hem,.027,fillet,13,4)
    if not far:bar34(hem,add(hem,(0,-.117,0)),.034,tan34,0,5)
   for j in range(5 if royal else 4):
    t=j/(4 if royal else 3);a=roof(t,s)
    p=(a[0],Y+.34,a[2]*.974)
    bar34(p,a,.077,umber34)
    for k in (.11,.61,.902):
     bar34(lerp(p,a,k),lerp(p,a,k+.043),.098,fillet,2)
    for k in S34:
     if .0<t+k*.091<1.:bar34(lerp(p,a,.63),roof(t+k*.091,s),.059,fillet,13)
    if royal:badge34(add(p,(0,.445,s*.056)),s,.263,accent34,8)
   if royal:
    # The flagship carries taller carved supports than the ordinary galley.
    for j in range(5):
     p=roof(j*.25,s)
     finial34(add(p,(0,.129,0)),.699 if j%2 else .971)
     a=add(p,(0,-.392,s*.053))
     b=add(p,(0,-.947,s*.038))
     bar34(a,b,.041,tan34)
     rod(b,add(b,(0,-.221,0)),.067,fillet,13,6,.103,cap=True)
    # Broken gilt fascia above the hanging valance of the flagship.
    for j in range(5):
     a=roof(j*.2,s);b=roof(j*.2+.185,s)
     z=(a[2]+b[2])*.5
     badge34(((a[0]+b[0])/2,3.331,z+.096*s),s,.195,frameTint)
    for j in range(3):
     x=-16.483+j*.469
     bar34((x,1.877,s*1.65),(x-.251,3.065,s*2.14),.084,fillet,13)
 else:
  for s in S34:
   for j in range(5):
    x=-16.405+j*.861
    a=(x,2.509,s*2.214);b=(x,4.201,s*2.336)
    bar34(a,b,.104,umber34)
    for u in (.213,.724):bar34(lerp(a,b,u),lerp(a,b,u+.073),.12,fillet,2)
    bar34(lerp(a,b,.625),add(b,(.274,0,s*.051)),.068,teak34)
    if j!=4:badge34((x+.433,3.876,s*2.36),s,.194,accent34)
   for u in (.18,.36,.54,.72,.90):
    bar34((-16.8+4.264*u,4.14,s*2.285),(-16.8+4.264*u,4.754,s*2.285),.057,fillet,13)
   bar34((-16.66,4.76,2.285*s),(-12.68,4.76,2.285*s),.075,frameTint)
   # Ornate screen at the after corners clears the central crew stations.
   bar34((-16.485,4.204,1.898*s),(-16.485,5.676,1.898*s),.092,umber34)
   finial34((-16.485,5.676,1.898*s),.906)
teak34=0x81502f
