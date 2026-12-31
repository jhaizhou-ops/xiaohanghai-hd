"""Deck, head and quarter geometry for the square, gaff and early lateen rigs.
All mounting points are in the owning loft. The large reliefs are part of the
ship's timberwork. Keep the replaceable head seat below the bowsprit empty."""
if iber34:
 aft34=breakX
 fore34=18. if _code==1 else foreX
 top34=poop
 bow34=form.deck if _code==1 else foreDeck
 height34=.86
 masts34={1:[4.42,-11.42],2:[4.42,-11.42],3:[4.42,-11.42],4:[10.,0.,-11.42]}[_code]
else:
 aft34,fore34,top34,bow34,height34,masts34=_aft,_fore,_upper,_fo,_rh,_posts['masts']
main34=form.deck
def hd34(x):return level(x)-depth(x)
def rim34(x,s,t=0,d=0):return add(side(x,hd34(x),s,d),(0,t,0))
def flange34(a,b,H,l,h,c,stand=.133):
 for s in S34:
  n=max(4,int((b-a)*(.79 if far else 1.57)))
  def p(t,z):return side(a+(b-a)*t,H+z,s,stand)
  for i in range(n):
   u=i/n;v=(i+1)/n
   quad([p(u,l),p(v,l),p(v,h),p(u,h)],c,13)
def rails34():
 # A stepped, continuous cap, and a second carved band under the overhang.
 start('Flank • knees and mouldings')
 zones=[(-17.,aft34,top34),(aft34,fore34,main34),(fore34,18.,bow34)]
 if _code==4:zones=[(-17.,-12.6,poop),(-12.6,breakX,quarter),*zones[1:]]
 col=frameTint
 for a,b,H in zones:
  if b-a<.04:continue
  if _code!=0:
   flange34(a,b,H,-.443,-.073,col)
   flange34(a,b,H,-.478,-.416,fillet,.146)
  for s in S34:
   def Q(x,y,k=.153):return add(side(x,H,s,k),(0,y,0))
   n=max(3,round((b-a)/(1.09 if _code in (4,8,18,19)else 1.448)))
   for h,w,o,c in [(-.512,.069,.139,umber34),(-.034,.083,.153,tar34),(.024,.041,.178,fillet)]:
    path([Q(a+(b-a)*i/n,h,o)for i in range(n+1)],w,c,13 if c==fillet else 0,5)
   for j in range(n):
    x=a+(b-a)*(j+.5)/n
    if _code in (1,2,3,4,8,11,12,13,16,17,18,19):
     if iber34 and _code<4:
      # inlaid diamonds on the caravel, chevron scarf on the nao
      for k in S34:
       quad([Q(x,-.099),Q(x+.251*k,-.259),Q(x,-.418),Q(x+.094*k,-.26)],fillet,13)
     elif _code in (11,13,16,18):
      for k in S34:bar34(Q(x+k*.34,-.132),Q(x+k*.34,-.344),.035,fillet,13,4)
      if not far:peg34(Q(x,-.239),s)
     else:
      for k in S34:
       tri([Q(x+k*.203,-.114),Q(x,-.368),Q(x+k*.079,-.112)],fillet if j%2 else paper34,13)
    if not j%2:
     u=x-.239
     bar34(Q(u,-.542,.161),Q(u,.166,.08),.063,umber34,0,4)
     if not far:peg34(Q(u,-.156,.198),s,.044)
 # Tie end posts and knees into the side instead of leaving a flat vertical step.
 for s in S34:
  for x,d,H in [(aft34,1.,hd34(aft34-.13)),(fore34,-1.,hd34(min(18.,fore34+.13)))]:
   if H-main34<.24:continue
   height=H-main34
   for r,c in [(-.124,fillet),(.0,umber34)]:
    path([side(x+d*u,main34+height*v+r,s,.174)for u,v in ((-.15,1.),(.13,.94),(.242,.47),(.498,.211),(1.09,.027))],.052 if r else .127,c,13 if r else 0,6)
   for v in [.211,.52,.906]:
    peg34(side(x,main34+v*height,s,.235),s,.067)
  for x in [-16.73,-15.93,-14.45,-12.36,-10.687,-9.12,-5.40,-1.829,1.841,5.37,9.21,11.404,13.47,15.45,16.704]:
   if any(abs(x-u)<.623 for bank in banks34 for u,h in bank):continue
   H=hd34(x)-.511
   path([side(x,.214+(H-.214)*j/6,s,.093)for j in range(7)],.077 if not iber34 else .101,umber34,0,5)
   if not far:
    for y in (.441,H-.203):peg34(side(x,y,s,.168),s,.048)
 # The wales are fixed wood. A clean rebate follows each aperture on
 # armed levels, with its cut pieces saved for each civilian fitting.
 for y in sorted(set(u[1]for u in centers34)):
  for s in S34:
   for v,w,c in [(-.679,.106,tar34),(-.583,.051,fillet),(.53,.048,umber34)]:
    path([side(-16.88+34.67*j/48,y+v,s,.061)for j in range(49)],w,c,13 if c==fillet else 0,5)
def head34():
 start('Flank • stem cheek and gammoning')
 longship=_code in (9,10,11,12,13,16,17,18,19)
 stout=_code in (0,3,4,7,8)
 H=level(18.)
 r={0:.57,1:1.71,2:2.01,3:1.81,4:2.77,7:.891,8:1.69,9:1.534,10:1.22,11:1.63,12:1.74,13:1.91,16:1.78,17:1.87,18:2.23,19:2.59}[_code]
 k=1.18 if stout else .731
 for s in S34:
  # Cheek pieces run from the shoulder to the head timber, narrowing
  # into a single beak. Reserve the carving socket on the underwater run.
  A=side(14.871,bow34,s,.145)
  B=(17.94,H+.081,s*.704)
  C=(18+r,H+k,s*.139)
  def curve34(t,y):
   q=lerp(lerp(A,B,t),lerp(B,C,t),t)
   return add(q,(0,y*(1.-.71*t)-.373*sin(t*pi),.058*s))
  if not iber34 and _code!=0:
   # Land the head rail at the original forefoot, including 19's high bow.
   reach,up={7:(.78,.95),8:(1.44,1.31),9:(.86,.68),10:(.77,.79),11:(1.28,.68),12:(.99,.90),13:(1.34,.54),16:(.97,.66),17:(1.42,.77),18:(1.31,.95),19:(1.84,1.085)}[_code]
   a=(18.+reach,H+up,.108*s)
   bar34(C,a,.104,umber34)
   bar34((C[0],C[1]-.127,C[2]),add(a,(0,-.127,0)),.079,copper34,2)
  for j in range(13):
   u=j/13;v=(j+1)/13
   for h,w,c in ((-.584,.123,umber34),(-.491,.053,fillet),(0,.114,frameTint),(.078,.041,fillet)):
    bar34(curve34(u,h),curve34(v,h),w,c,13 if c!=umber34 else 0)
   if j%2==0:
    bar34(curve34(u,-.556),curve34(u,.077),.052,umber34)
    if not far:peg34(curve34(u,-.218),s,.042)
  if _code==0:
   bar34((17.746,H-.721,.186*s),(18.242,H+1.879,.17*s),.153,umber34)
   finial34((18.242,H+1.8,.17*s),.71)
  else:
   bar34(side(17.79,bow34-.653,s,.064),C,.134,umber34)
   bar34(add(C,(0,.067,0)),add(C,(.152,.31,0)),.127,fillet,2)
  # Stock, falls, flukes, and a common cathead eye.
  x=13.93
  t=add(side(x,bow34,s,.86),(0,.513,0))
  b=add(t,(-.49,-1.95,0))
  if iber34:
   bar34(side(x,bow34,s,-.309),t,.128,umber34)
   bar34(t,b,.094,lead34,2,7)
   bar34(add(t,(-.536,-.255,0)),add(t,(.479,-.479,0)),.093,door34)
   for u in S34:
    p=add(b,(.715*u,.626,.034*s))
    path([b,add(b,(.388*u,.052,0)),p],.081,lead34,2,6)
    tri([p,add(p,(-.212*u,-.167,0)),add(p,(.153*u,-.07,0))],lead34,2)
  bar34(side(13.49,bow34-.269,s,.085),t,.068,umber34)
  tackle34(add(t,(-.074,-.477,.061*s)),add(t,(0,.079,.071*s)))
  bar34(b,side(x-1.12,bow34-.62,s,.101),.032,hemp)
  path([add(t,(.161*cos(i*pi/7),.161*sin(i*pi/7),.068*s)) for i in range(15)],.034,copper34,2,5)
  if not iber34 and _code!=0:
   # An actual timber cradle below the long jib boom. The opening
   # between its cheeks is reserved for the centreline chase gun.
   a=(16.75,level(16.75)+2.68,0)
   q=side(15.72,bow34,s,-.084)
   p=(16.712,a[1]-.661,s*.477)
   bar34(q,p,.098,umber34)
   bar34(p,a,.109,teak34)
   for t in (.43,.61,.83):bar34(lerp(q,p,t),lerp(q,p,t+.058),.111,tan34)
   if longship:
    for j in range(3):
     bar34((16.72+j*.074,a[1]-.176,.163*s),add(q,(.13*j,0,0)),.026,hemp)
 # Extend the open fighting platform forward on northern and Iberian castles.
 if stout or _code==8:
  for s in S34:
   for j in range(5):
    x=12.854+j*.856
    p=side(x,bow34,s,.122)
    q=add(p,(0,.836 if _code!=0 else 1.18,0))
    bar34(p,q,.081,umber34,0,4)
    finial34(q,.397)
    if j:
     bar34(last,q,.061,frameTint,13)
     if _code in (0,4,8):
      quad([prev,p,add(q,(0,-.291,0)),add(last,(0,-.291,0))],door34,0)
      bar34(add(last,(0,-.312,.023*s)),add(q,(0,-.312,.023*s)),.034,fillet,13)
    prev=p;last=q
teak34=0x81502f
def cargo34():
 start('Deck • working hardware and cargo lashings')
 if iber34:ms={1:(4.42,-11.42),2:(4.42,-11.42),3:(4.42,-11.42),4:(10.,-1.,-11.42)}[_code]
 else:ms=masts34
 for x in ms:
  y=level(x)
  for j in range(3):
   rod((x,y+.5+.086*j,0),(x,y+.56+.086*j,0),.359,tan34,0,9,cap=True)
  for s in S34:
   p=(x,y+.121,.466*s)
   bar34(add(p,(0,-.151,0)),add(p,(0,.315,0)),.091,umber34)
   tackle34(p,add(p,(0,.914,s*.074)))
   coil34(x+.551,y,s*.689,.316)
   z=s*(side(x,hd34(x),1)[2]-.181)
   for k in range(4):
    X=x+(k-1.5)*.184
    if abs(X)>17 or abs(level(X)-y)>.36:continue
    bar34((X,y+.18,z),(X,y+.756,z),.041,door34)
   bar34((x-.429,y+.476,z),(x+.429,y+.476,z),.081,teak34)
   for k in S34:bar34((x+k*.421,y-.063,z),(x+k*.421,y+.637,z),.066,umber34)
 # Low weather covers, knees, rails, grooved and pinned hatch boards.
 if not iber34:
  for x,y,a,b in _posts['hatches']:
   for s in S34:
    for i in (-.764,0,.764):
     box((x+i*a,y+.271,b*s),(.109,.178,.162),lead34,2)
    if not far:coil34(x+.321,y,s*(b+.357),.278)
   if _code in (7,8,18,19,10):
    for j in range(7):
     l=x+(j-3)*a*.256
     box((l,y+.363,0),(a*.248,.07,1.734*b),tint(frameTint,.91+.029*j),13)
    for u in (-.625,.625):
     path([(x+a*u,y+.19,-b),(x+a*u,y+.434,-.8*b),(x+a*u,y+.434,.8*b),(x+a*u,y+.19,b)],.028,tan34,0,4)
 # Stowed bumpers at frame positions away from the mouths.
 for s in S34:
  for x in (-11.92,-1.638,1.639,10.148):
   H=hd34(x)
   if min(abs(x-u) for group in banks34 for u,_ in group)<.845:continue
   if _code in (13,9,11) and x<0:continue
   r=.316 if _code in (0,4,7,8,18,19) else .231
   def loop(t,u):
    return side(x+r*cos(t),H-.437+r*1.2*sin(t),s,u)
   for d in ([.463] if far else [.403,.506]):
    path([loop(i*pi/8,d) for i in range(17)],.075,tan34,0,5)
   for k in S34:
    bar34(add(side(x-.157*k,H,s,.11),(0,.358,0)),loop(pi/2+k*.53,.466),.029,hemp)
    bar34(loop(k*pi/4,.35),loop(k*pi/4,.56),.077,umber34)
 # Water casks and winch bitts in the forward shoulder.
 for s in S34:
  x=10.233 if not _code==4 else 11.995
  z=(side(x,hd34(x),1)[2]-.65)*s
  y=level(x)
  for j in range(1 if _code in (9,13)else 2):
   u=x+j*.709;Y=level(u)
   if abs(Y-y)>.41:continue
   for l,h,r,R in [(0,.409,.277,.341),(.409,.8,.341,.265)]:
    rod((u,Y+l,z),(u,Y+h,z),r,door34,0,8,R,cap=True)
   for t in (.133,.556):rod((u,Y+t,z),(u,Y+t+.066,z),.334,lead34,2,9)
   bar34((u,Y+.8,z),(u,Y+.824,z),.241,tan34,1,8)
  coil34(x-.649,y,s*(abs(z)-.129),.241)
def sailDress():
 rails34();head34();cargo34()
 if 'finish34' in globals():finish34()
# The raised counter and side galleries follow the deck breaks in each loft.
def sternCrown34(x,y,w,lift,col,rich):
 def P(u,h=0):return x-.08*(1.-u*u),y+lift*(1-u*u)+h,u*w
 for i in range(18):
  a=i/9-1;b=(i+1)/9-1
  A=P(a);B=P(b)
  quad([(A[0],y-.03,A[2]),(B[0],y-.03,B[2]),B,A],col,13)
  bar34(A,B,.078,fillet,13)
  if not far:bar34(P(a,-.093),P(b,-.093),.041,umber34,0,4)
 if rich:
  r=min(.32,lift*.467)
  c=(x-.148,y+lift*.373,0)
  bar34(c,add(c,(-.065,0,0)),r,copper34,2,10)
  bar34(add(c,(-.069,0,0)),add(c,(-.105,0,0)),r*.794,accent34,13,10)
  for j in range(8):
   t=j*pi/4
   def V(a,R):return add(c,(-.109,r*R*sin(a),r*R*cos(a)))
   tri([V(t-.48,.129),V(t,.762),V(t+.48,.129)],fillet,13)
  for s in S34:
   for j in range(8):
    a=(j+2)*.089*s;b=a+.089*s
    bar34(P(a,-.253+.059*sin(j)),P(b,-.253+.059*sin(j+1)),.041,copper34,2)
def opening34(x,y,z,s,width,height,c):
 box((x,y,z),(width,height,.063),tar34)
 box((x,y,z+.041*s),(width-.105,height-.1,.043),0x243337,13)
 for d in S34:
  box((x+d*width*.468,y,z+.081*s),(.079,height+.084,.118),c)
  box((x,y+d*(height*.5),z+.104*s),(width+.15,.107,.171),c)
  box((x,y+d*(height*.5)+.044,z+.188*s),(width+.174,.032,.053),fillet,13)
 if not far:
  for i in range(1,5):
   box((x+width*(i/5-.5),y,z+s*.088),(.035,height,.039),copper34,2)
  box((x,y+.106,z+s*.092),(width,.051,.044),copper34,2)
def knees34(x0,spread,n,Y,H,s):
 for i in range(n):
  x=x0+spread*i/(n-1)
  low=side(x,Y,s,.123);top=side(x,H,s,.294)
  mid=lerp(low,top,.49)
  bar34(low,top,.113,umber34,0,4)
  bar34(mid,add(top,(.312,0,s*.119)),.092,teak34,0,4)
  if not far:
   for u in (.166,.808):bar34(lerp(low,top,u),lerp(low,top,u+.093),.122,copper34,2,4)
def northern34():
 Y=level(-17.);W=side(-17.,top34,1)[2]
 if _code==0:
  # The open cog castle rests on timbers. The ladder and knees remain visible through it.
  for s in S34:
   for i in range(6):
    x=-16.771+.833*i
    p=side(x,top34,s,.204)
    q=add(p,(0,1.199 if i%2==0 else 1.018,0))
    bar34(p,q,.079,umber34,0,4)
    badge34(add(p,(0,.543,s*.069)),s,.306,accent34 if i%2 else frameTint,4)
    if i%2==0:finial34(q,.572)
    if i>0:bar34(last,q,.063,teak34)
    last=q
   knees34(-16.76,4.493,5,main34-.86,top34-.048,s)
   for i in range(11):
    x=-15.08+2.727*i
    if any(abs(x-u)<.681 for bank in banks34 for u,h in bank):continue
    p=side(x,.646,s,.142);q=side(x,main34-.29,s,.163)
    bar34(p,q,.064,umber34)
    if not far:
     for y in (.28,.546,.806):peg34(lerp(p,q,y),s)
   for i in range(3):
    p=(-17.18,Y-.03,s*(.47+.656*i))
    bar34(p,add(p,(0,1.137,0)),.121,teak34,0,4)
    bar34(add(p,(0,-.197,0)),add(p,(.479,-1.19,0)),.124,umber34,0,4)
   # Cargo lift led from a low A frame, below the single square course.
   A=(7.57,level(7.57),1.32*s);B=(9.242,level(9.242)+2.274,.23*s)
   bar34(A,B,.144,teak34)
   bar34((10.662,level(10.662),1.186*s),B,.092,umber34)
   bar34(add(A,(0,.48,0)),lerp(A,B,.31),.073,tan34)
  bar34((9.242,level(9.242)+2.274,-.363),(9.242,level(9.242)+2.274,.363),.122,lead34,2)
  tackle34((9.242,level(9.242)+.729,0),(9.242,level(9.242)+2.237,0))
 elif _code==7:
  # Recess the pear transom between two deep, curving tuck timbers.
  def P(u,h,w):
   x=-17.+1.736*abs(u)**3
   z=side(x,top34-h,1)[2]
   return (x-w-.387*(1.-u*u),depth(x)+top34-h,u*z*1.13)
  for j in range(16):
   u=j/8-1;v=(j+1)/8-1
   for h,c in ((.15,frameTint),(.502,fillet),(.681,teak34),(1.56,frameTint)):
    bar34(P(u,h,.13),P(v,h,.13),.074 if h!=.502 else .039,c,13)
   if j%2==0:
    bar34(P(u,1.651,.12),P(u,.037,.141),.068,umber34)
  for s in S34:
   for x in (-16.614,-15.191,-13.907,-12.777,-11.10,-9.46):
    a=side(x,1.073,s,.124);b=side(x,main34,s,.131);c=side(x,top34-.558,s,.131)
    path([a,b,c],.131,umber34,0,5)
    bar34(lerp(b,c,.396),add(c,(.276,.056,.24*s)),.088,teak34,0,5)
   for j in range(3):
    x=-15.657+j*1.673
    p=side(x,top34-.942,s,.273)
    badge34(p,s,.293,accent34)
   # Side sheaves on the narrow deck and short lifting posts.
   for x in (-6.77,6.52):
    a=rim34(x,s,0,-.245);b=add(a,(.642,1.988,.692*s))
    bar34(a,b,.113,teak34)
    bar34(add(a,(.616,0,0)),lerp(a,b,.734),.093,umber34)
    tackle34(add(b,(0,-.791,0)),b)
  # Close the band below the shallow crown and support its inboard corners.
  for d in S34:
   A=(-17.47,Y+.083,d*W*.918);B=side(-16.792,top34,d,.12)
   bar34(A,B,.099,umber34)
   bar34(A,(-17.267,Y-.376,W*d*.844),.071,teak34)
  box((-17.331,Y-.032,0),(.436,.275,W*1.927),frameTint,13)
  sternCrown34(-17.47,Y+.086,W*.918,.526,frameTint,True)
 else:
  # Wide, square Dutch stern. A shallow lower walk is braced below the lights.
  for s in S34:
   knees34(-16.628,6.94,6,main34-.487,top34-.568,s)
   for i in range(5):
    x=-16.88+1.428*i
    a=side(x,top34-.45,s,.261)
    bar34(a,add(a,(0,.511,s*.131)),.094,teak34)
    badge34(add(a,(0,.056,s*.089)),s,.17,accent34)
   for j in range(5):
    z=s*(.25+.157*j)*W
    p=(-18.15,Y-1.932,z)
    bar34(p,add(p,(0,.47,0)),.051,fillet,13)
    bar34(add(p,(1.348,-.942,0)),p,.086,umber34)
   bar34((-18.15,Y-1.469,0),(-18.15,Y-1.469,W*s),.062,teak34)
  box((-17.65,Y-1.976,0),(1.1,.108,2.22*W),teak34)
  sternCrown34(-18.004,Y+.146,1.11*W,1.294,frameTint,True)
def iberian34():
 Y=level(-17);W=side(-17.,top34,1)[2]
 if _code!=4:
  # Shallow, open command platform on the two caravels; a deeper
  # projected walk with an arch on the taller round-shouldered nao.
  for s in S34:
   n=7 if nao34 else 5
   knees34(-16.68,(-10.11 if nao34 else -10.62)+16.68,n,main34-.211,top34-.153,s)
   for j in range(n):
    x=-16.67+j*(aft34+16.0)/(n-1)
    p=rim34(x,s,.041,.193)
    q=add(p,(0,.874,.081*s))
    bar34(p,q,.066,umber34);finial34(q,.47)
    if j:
     bar34(last,q,.093,frameTint,13)
     bar34(add(last,(0,-.248,0)),add(q,(0,-.248,0)),.04,fillet,13)
    last=q
    if j%2==0:badge34(add(p,(0,.312,s*.111)),s,.246,frameTint)
   if _code==3:
    knees34(13.266,3.047,4,main34-.713,bow34,s)
    for i in range(3):
     x=13.331+i*1.299
     badge34(side(x,bow34-.787,s,.219),s,.272,frameTint,4)
   for k in range(4):
    z=s*W*(.19+k*.203)
    lo=(-16.917,Y-1.751,z*.778)
    hi=(-17.351,Y-.544,z)
    bar34(lo,hi,.107,umber34,0,4)
    bar34(lerp(lo,hi,.42),add(hi,(0,.213,.16*s)),.057,teak34)
  sternCrown34(-17.268,Y+.071,W*1.091,{1:.481,2:.702,3:1.029}[_code],frameTint,_code!=1)
  if _code==1:
   # Low wind cloth on the tiller quarter rather than a high cabin.
   for s in S34:
    for i in range(9):
     def Q(k,h):
      x=-16.68+5.352*k/9
      return rim34(x,s,h,.257)
     quad([Q(i,.19),Q(i+1,.19),Q(i+1,.779),Q(i,.779)],tint(frameTint,.87+.029*(i%4)),13)
     bar34(Q(i,.686),Q(i+1,.686),.034,paper34,13)
  if _code==2:
   for s in S34:
    for x in (-15.377,-12.727):
     p=rim34(x,s,-.279,.242)
     badge34(p,s,.276,accent34,4)
    bar34(side(14.854,main34-.357,s,.152),side(16.73,main34+.263,s,.117),.102,umber34)
    for i in range(5):
     p=rim34(11.5+i*.632,s,.058,.096)
     bar34(p,add(p,(0,.589,0)),.079,teak34)
     if i:bar34(last,add(p,(0,.553,0)),.067,frameTint,13)
     last=add(p,(0,.553,0))
 else:
  # Carrack buttresses carry the two gallery floors separately.
  for s in S34:
   for i in range(5):
    x=-16.794+i*1.295
    b=side(x,quarter,s,.177);a=side(x,main34-.577,s,.153)
    bar34(a,b,.131,umber34,0,5)
    bar34(lerp(a,b,.53),add(b,(.384,0,s*.311)),.117,teak34)
    if x< -12.6:
     d=side(x,poop-.226,s,.223)
     bar34(b,d,.088,umber34)
     badge34(lerp(b,d,.884),s,.219,frameTint)
   knees34(9.711,6.614,6,main34-.45,bow34-.196,s)
   for i in range(8):
    x=9.651+.893*i
    p=rim34(x,s,-.902,.272)
    badge34(p,s,.321,frameTint if i%2==0 else accent34,4)
   for level0 in (quarter,poop):
    for j in range(6):
     z=W*(.116+.162*j)*s
     y=level0+depth(-17.)-.476
     p=(-17.546,y,z)
     bar34(p,add(p,(0,.589,0)),.053,fillet,13)
     bar34(add(p,(.661,-.718,0)),p,.078,umber34)
    bar34((-17.546,y+.54,0),(-17.546,y+.54,z),.083,frameTint,13)
    box((-17.244,y,0),(.69,.076,2*W+.451),teak34)
  sternCrown34(-17.337,Y+.134,W+.336,1.327,frameTint,True)
nao34=_code==3
def finish34():
 start('Counter • brass lights, rising knees and cap rail')
 if iber34:iberian34()
 elif _code in (0,7,8):northern34()
 elif 'oceangoing34' in globals():oceangoing34()

def yawl34(x0,length,beam,high,sign=0):
 # An open clinker boat secured upside-up on chocks. Four overlapping
 # strakes per side, inner frames and transverse thwarts remain in 3D.
 def V(t,s,v):
  x=x0+length*(t-.5)
  w=beam*max(.041,sin(pi*t)**.671)*(.44+.56*v)
  return (x,high+.48*v+.16*(2*t-1)**2,s*w+sign)
 n=10 if far else 18
 for i in range(n):
  a=i/n;b=(i+1)/n
  for s in S34:
   for j in range(4):
    l=j*.25;r=l+.25
    quad([V(a,s,l),V(b,s,l),V(b,s,r),V(a,s,r)],door34 if j%2 else teak34,0)
   bar34(V(a,s,1),V(b,s,1),.046,fillet,13)
  quad([V(a,-1,0),V(b,-1,0),V(b,1,0),V(a,1,0)],umber34,0)
 for t in (.207,.394,.598,.784):
  bar34(V(t,1,.686),V(t,-1,.686),.079,tan34)
  if not far:
   for s in S34:bar34(V(t,s,0),V(t,s,.92),.044,umber34)
 for t in (.221,.781):
  x=V(t,1,0)[0]
  box((x,high-.084,sign),(.169,.183,beam*1.77),umber34)
  for s in S34:
   A=(x,high-.17,sign+s*beam*.859);B=(x,level(x)-.084,A[2])
   bar34(A,B,.078,umber34)
   bar34(A,V(t,s,1),.038,hemp)
  bar34(V(t,-1,1),V(t,1,1),.042,tan34)
def skylight34(x,w,l,h):
 y=level(x)
 box((x,y+h*.5,0),(2*l,h,2*w),door34)
 for s in S34:
  for j in range(6):
   a=x-l+j*l/3;b=a+l/3
   def K(t,u):return(t,y+h+.217*(1.-u),s*(w+.054)*u)
   quad([K(a,.0),K(b,.0),K(b,1.),K(a,1.)],0x223944,13)
   bar34(K(a,.0),K(a,1.),.046,teak34)
   bar34(K(a,1),K(b,1),.058,fillet,13)
   bar34(K(a,.53),K(b,.53),.027,copper34,2)
  tri([K(x+s*l,.0),K(x+s*l,1.),(x+s*l,y+h,0)],teak34,0)
 bar34((x-l,y+h+.226,0),(x+l,y+h+.226,0),.057,umber34)
def skids34(x,z,n,t):
 # Cleats supporting the two ends keep the spar bundle off the planks.
 for a in S34:
  u=x+a*n*.366
  box((u,level(u)+.176,z),(.17,.373,.544),umber34)
 for j in range(3):
  A=(x-n*.5,level(x-n*.5)+.316+j*.138,z)
  B=(x+n*.5,level(x+n*.5)+.316+j*.138,z)
  bar34(A,B,.077,t,0,6)
  for u in (.141,.875):bar34(lerp(A,B,u),lerp(A,B,u+.029),.095,tan34)
def windlass34(x,y,width):
 for k in S34:
  box((x,y+.337,width*.792*k),(.226,.67,.171),teak34)
  bar34((x,y+.516,width*k),(x,y+.516,width*.893*k),.185,lead34,2,8)
  bar34((x-.265,y+.247,width*.893*k),(x+.265,y+.785,width*.893*k),.051,teak34)
 bar34((x,y+.516,-width),(x,y+.516,width),.171,door34,0,8)
 for j in range(9):
  w=(j-4)*.077
  bar34((x,y+.516,w),(x,y+.516,w+.068),.203,tan34,0,8)
def oceangoing34():
 # All dimensions are measured relative to the actual transom and deck.
 # The rake at the main mast, number of stays and sail choice remain live.
 c=_code;Y=level(-17.);W=side(-17,top34,1)[2]
 ext={9:.16,10:.38,11:.27,12:.52,13:.18,16:.19,17:.33,18:.56,19:.82}[c]
 x=-17.-ext
 broad=c in (12,18,19)
 if c in (9,13,16):
  # Low flush counter without a gallery or high lights.
  for s in S34:
   p=(x-.146,Y-.817,s*W*.877);q=side(-15.36,top34-.38,s,.156)
   bar34(p,q,.082,frameTint,13)
   bar34(add(p,(0,.157,0)),add(q,(0,.14,0)),.044,fillet,13)
   badge34(add(q,(0,.083,.04*s)),s,.228,accent34,4 if c==9 else 7)
   for j in range(4):
    t=j*.3
    a=lerp(p,q,t)
    bar34(a,add(a,(0,.704,0)),.056,umber34)
    if not far:peg34(add(a,(0,.476,0)),s,.043)
 else:
  # A bracketed window ledge and an inset rim shield the lantern deck.
  N,H={10:(5,.416),11:(4,.484),12:(5,.621),17:(4,.539),18:(5,.659),19:(6,.918)}[c]
  for s in S34:
   knees34(-16.72,min(4.36,aft34+16.12),5,max(.75,main34-1.158),top34-.43,s)
   for i in range(N):
    z=s*W*(.125+.908*i/(N-1))
    p=(x-.131,Y-.969,z);q=(x+.651,Y-1.604,z*.791)
    bar34(p,q,.088,umber34,0,4)
    bar34(p,add(p,(0,.191,0)),.099,fillet,2,5)
   for i in range(2 if not broad else 3):
    u=-16.69+1.129*i;h=top34-.911
    if c in (8,19) or i==0:continue
    p=side(u,h,s,.223)
    if top34-main34>1.32:
     quarterLights34(u,h,s,.937,.561)
    else:badge34(add(p,(0,.491,.037*s)),s,.253,frameTint,6)
   if broad:
    for j in range(5):
     p=(x-.176,Y-.08,s*W*(.136+.215*j))
     bar34(p,add(p,(0,.63,0)),.048,teak34)
     if c==19:bar34(add(p,(0,.123,0)),add(p,(0,.491,0)),.071,fillet,2)
    bar34((x-.173,Y+.532,0),(x-.173,Y+.532,s*W*1.06),.064,umber34)
   for j in range(5):
    t=j/4
    a=(x-.174,Y-.875,s*W*1.075)
    b=side(-15.397,top34-.582,s,.274)
    p=lerp(a,b,t);q=add(p,(0,.828,0))
    bar34(p,q,.079,teak34)
    if j:
     bar34(p,r,.082,frameTint,13);bar34(q,z0,.062,fillet,13)
    r=p;z0=q
  sternCrown34(x-.247,Y+.176,W*1.032,H,frameTint,c in (12,18,19))
 # Specific deck use leaves the gangway clear between the hatches and helm.
 start('Weather deck • boat chocks, pin racks, arm chests and skids')
 if c==9:
  skylight34(-7.626,.46,.85,.268)
  skids34(-.041,-1.94,2.62,door34)
  windlass34(11.272,level(11.272),.947)
 elif c==10:
  skylight34(-6.942,.685,1.076,.456)
  windlass34(10.44,level(10.44),1.186)
  skids34(7.27,-2.441,2.638,teak34)
 elif c==11:
  skids34(-2.941,-2.187,3.312,teak34)
  skylight34(-8.694,.501,.864,.267)
  windlass34(10.72,level(10.72),1.084)
 elif c==12:
  yawl34(3.641,4.089,.633,level(3.641)+.631)
  skylight34(-8.643,.723,1.014,.308)
 elif c==13:
  for s in S34:
   for x in (-9.917,-7.89,-2.82,6.828):
    t=side(x,main34,s,-.362);p=add(t,(0,.272,0))
    box(p,(1.198,.536,.485),umber34)
    box(add(p,(0,.301,0)),(1.22,.094,.519),frameTint,13)
    for d in S34:box(add(p,(d*.445,.014,0)),(.064,.62,.51),lead34,2)
  windlass34(10.526,level(10.526),.98)
 elif c==16:
  skids34(-4.49,-2.62,5.657,door34)
  skids34(4.882,2.48,4.94,teak34)
  skylight34(-12.521,.617,.767,.37)
 elif c==17:
  yawl34(5.273,4.832,.77,level(5.273)+.693)
  skids34(-4.531,2.65,4.364,teak34)
 elif c==18:
  windlass34(7.514,level(7.514),1.165)
  skylight34(-13.064,.596,.792,.395)
  for x in [-5.67,4.72]:
   for s in S34:
    # Grated hatches carry doubled battens and tarpaulin lashings.
    a=(x,level(x)+.357,s*1.337)
    bar34(add(a,(-1.83,0,0)),add(a,(1.83,0,0)),.088,umber34)
    for j in range(4):
     p=add(a,(j-.53,0,0))
     bar34(p,add(p,(-.257,-.244,s*.362)),.042,tan34)
 else:
  yawl34(4.593,5.055,.858,level(4.593)+.737)
  skylight34(-12.905,.646,.886,.51)
  windlass34(8.597,level(8.597),1.188)
 if c in (11,12,13,16,17,18,19):
  # Rope ladders terminate well below the bottom moving spar. The
  # projection on the hull follows each mast's actual rake.
  spec=rigStation(variant)
  for j,x in enumerate(masts34):
   if spec['mode'][j]!='Q':continue
   y=level(x)
   height=min(5.93-y,(spec["top"][j]-y)*.223)
   if height<1.32:continue
   for s in S34:
    A=rim34(x-.924,s,.416,-.044);B=rim34(x+.071,s,.47,-.044)
    t=(x+height*spec["rake"][j]-.227,y+height,s*.149)
    if abs(A[1]-y)>1.65:continue
    for d in (0.,.5,1.):
     bar34(lerp(A,B,d),add(t,((d-.5)*.286,0,0)),.031,hemp,3,4)
    for k in range(1,5 if far else 8):
     f=k/(5 if far else 8)
     bar34(lerp(A,add(t,(-.143,0,0)),f),lerp(B,add(t,(.143,0,0)),f),.016,hemp,3,3)

def quarterLights34(x,h,s,w,H):
 # The skewed casement is fitted to the actual tucked-in stern surface.
 # Sample all four corners separately instead of projecting a rectangular
 # box from a single frame normal.
 def P(i,j,k):return side(x+w*i,h+H*j,s,k)
 for l,r,a,b,k,col in [(-.524,.524,-.561,.566,.195,umber34),(-.485,.485,-.482,.489,.219,fillet),(-.417,.417,-.426,.418,.243,0x1d3039)]:
  for u,v in ((l,0),(0,r)):quad([P(u,a,k),P(v,a,k),P(v,b,k),P(u,b,k)],col,13)
 for i in (-.508,.508):
  bar34(P(i,-.558,.25),P(i,.564,.25),.042,umber34)
  path([P(j,i,.25)for j in (-.549,0,.549)],.048,fillet,13,5)
 for i in (-.234,0,.234):bar34(P(i,-.412,.255),P(i,.417,.255),.018,copper34,2,4)
 bar34(P(-.426,.117,.242),P(.426,.117,.242),.021,copper34,2)
 for i in (-.51,.51):
  for x0 in (-.547,.547):bar34(P(x0,i,.081),P(x0,i,.252),.045,teak34)
