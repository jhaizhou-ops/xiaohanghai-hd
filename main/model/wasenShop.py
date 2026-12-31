"""Azuchi-Momoyama war craft and a Nagasaki trading ship.
Dimensions are loft units. References, game constraints and inferences in README.
Keep the sealed shiki, rudder, working mast stations and the ro pivot frames.
"""
_code=jpCode
merchant=jpCode==32
fortress=jpCode==33
jpWall,foot,scullBase,top,nRo,pitch,jpLid,edge,trim,accent={
30:(3.058,1.10,1.95,3.72,8,2.40,0x805437,0x282323,0xb99557,0x842e1e),
31:(3.59,1.30,2.30,4.06,10,2.,0x674331,0x222325,0xc4924b,0x9b2e1d),
32:(3.80,1.38,2.42,4.16,10,2.,0x93613a,0x39251d,0xd7ac61,0x174941),
33:(3.90,1.32,2.36,4.20,12,1.70,0x373030,0x191c21,0xb28850,0x732719)}[jpCode]
jpBanks=[[(s*12.56+a,3.098)for a in (-1.12,0,1.12)]for s in (1,-1)]
if jpCode==30:
 jpBanks=[[(s*11.96+a,2.554)for a in (-1.065,0,1.065)]for s in (1,-1)]
blackJP=0x1e1916
roofJP=0x282d33
ropeJP=0xb89665
def jpCollars():
 for stage,D in [(1,.192),(2,.348)]:
  for bank,seats in enumerate(jpBanks):
   start(f'Armor {stage} Rim {bank}')
   for x,h in seats:
    for s in [-1,1]:
     def loop(t,d):
      return [(x+u*(W15+t),h+v*(H15+t),s*(jpWall+d))for u,v in [(-1,-1),(1,-1),(1,1),(-1,1)]]
     prev=loop(0,.0 if stage==1 else .177)
     for a,d,col,m in [(0,D+.022,edge,2),(.018,D+.044,trim,2),(.065,D+.044,accent if not fortress else edge,13),(.088,D-.053,edge,2)]:
      cur=loop(a,d)
      for k in range(4):quad((prev[k-1],prev[k],cur[k],cur[k-1]),col,m)
      prev=cur
     for u in (-1,1):
      for v in (-1,1):
       p=(x+u*.488,h+v*.431,s*(jpWall+D+.042))
       rod(p,add(p,(0,0,s*.027)),.031,trim,2,6,.019,cap=True)
def roLayout():
 for i in range(nRo):
  x=(i-(nRo-1)*.5)*pitch
  rise=.225*(x/18)**2
  a=x-pitch/2 if i else -10.5
  b=x+pitch/2 if i<nRo-1 else 10.5
  l=x-(.404 if fortress else .48);r=x+(.684 if fortress else .78)
  low=(1.85 if fortress else 1.87 if merchant else 1.94)+rise
  high=(3.12 if merchant else 3.04)+rise
  yield i,x,a,b,foot+rise,l,r,low,high
def armourJP():
 # Leaves use mitred shoulders and a recessed darker back, with independent
 # installation numbers for weathering. The second course remains outboard.
 for stage in (1,2):
  D=.192 if stage==1 else .348
  back=.052 if stage==1 else .177
  count=0
  def sheet(points):
   nonlocal count
   count+=1
   def Q(u,v,t):
    a,b,c,d=points
    return lerp(lerp(a(t),b(t),u),lerp(d(t),c(t),u),v)
   def ring(inset,w):
    return [Q(i+(1-2*i)*inset,j+(1-2*j)*inset,w) for i,j in [(0,0),(1,0),(1,1),(0,1)]]
   A=ring(-.002,back);B=ring(.008,D-.026);C=ring(.024,D)
   quad(A[::-1],edge,2)
   for i in range(4):
    quad((A[i-1],A[i],B[i],B[i-1]),blackJP,2)
    quad((B[i-1],B[i],C[i],C[i-1]),0x625c4c,2)
   quad(C,0x454746,9,0,[(float(count),32.+stage)]*4)
  start('Armor '+str(stage))
  # Bottom strakes follow the changing chine and the actual stem and sternpost.
  # The centreline does not move under the stock.
  cuts=[-17]+[i+.45*(stage-1) for i in range(-16,18)]+[18]
  levels=[-1.02,-.185,.57,foot-.048] if not merchant else [-1.16,-.12,.645,1.33]
  for s in [-1,1]:
   for a,b in zip(cuts,cuts[1:]):
    def P(x,h):
     return lambda d:side(x,h,s,d*max(.35,.96-.129*max(0,abs(x)-13)))
    for l,h in zip(levels,levels[1:]):sheet([P(a,l),P(b,l),P(b,h),P(a,h)])
   for u in (-17,18):
    def T(y,t):
     x,h,z=side(u,y,s)
     return lambda d:(x+(.37 if u>0 else -.22)*d*(1-t*t),h,t*(z+s*d*max(.35,.96-.129*max(0,abs(u)-13))))
    for j in range(4):
     for l,h in zip(levels,levels[1:]):
      a=j/4;b=a+.25
      sheet([T(l,a),T(l,b),T(h,b),T(h,a)])
  if jpCode==30:
   sekiArmour(stage,D,back,sheet)
   continue
  start(f'Armor {stage} Tate')
  for s in (-1,1):
   def S(x,y):return lambda d:(x,y,(jpWall+d)*s)
   def segment(a,b,l,h):
    if min(b-a,h-l)<.03:return
    sheet([S(a,l),S(b,l),S(b,h),S(a,h)])
   for i,x,a,b,y,l,r,L,U in roLayout():
    # Cut the working rectangle and the small upper firing slit separately.
    # The blade runs aft and down during the power stroke. Project the
    # measured swept cylinder onto each layer rather than extruding one slot.
    l=min(l,x-(.734 if stage==2 else .491))
    L=min(L,y+(.321 if stage==2 else .483))
    split=x+(.18 if stage==2 else -.23)
    for u,v in [(a,split),(split,b)]:
     segment(u,v,y,L)
     segment(u,v,U,3.38 if fortress else 3.32 if not merchant else 3.74)
    segment(a,l,L,U);segment(r,b,L,U)
    if not merchant:
     left=x-(.125 if fortress else .025);right=x+(.205 if fortress else .325)
     h=3.84 if fortress else 3.78
     segment(a,left,3.38 if fortress else 3.32,h)
     segment(right,b,3.38 if fortress else 3.32,h)
     segment(a,b,h,top)
    else:segment(a,b,3.74,top)
    # Binding bars are on the uprights and never bridge a working opening.
    w=.048 if stage==1 else .082
    if i:
     box((a,(y+top)/2,s*(jpWall+D+.008)),(w*2,top-y,.068),edge,2)
     for H in ([y+.17,3.28,top-.115] if not far else [top-.115]):
      p=S(a,H)(D+.042);rod(p,add(p,(0,0,s*.035)),w*.79,trim,2,5,w*.52,cap=True)
    if not far:
     for X in [l-.125,r+.092]:
      for Y in [L-.132,U+.123]:
       p=S(X,Y)(D);rod(p,add(p,(0,0,.026*s)),.037,0x997f56,2,5,.026,cap=True)
   for a,b in ((-14.60,-10.5),(10.5,14.50)):
    n=4 if stage==1 else 5
    for j in range(n):
     u=a+(b-a)*j/n;v=a+(b-a)*(j+1)/n
     for l,h in ((scullBase,2.61),(2.61,3.62),(3.62,top)):segment(u,v,l,h)
   for h,w,c in [(foot+.117,.118,edge),(top-.068,.132,edge),(top-.031,.041,trim)]:
    span=10.5 if h<2 else 14.5
    box((0,h,s*(jpWall+D+.036)),(2*span,w,.108),c,13 if c==trim else 2)
   if stage==2:
    for h,w,c in [(3.219,.142,edge),(3.242,.041,trim),(foot+.248,.083,accent)]:
     box((0,h,s*(jpWall+D+.077)),(20.96,w,.153 if c!=trim else .17),c,13 if c!=edge else 2)
   # Lower hood, cut to the swept stem. Stay under the breeches.
   for sign in (-1,1):
    def sidePoint(x,h):
     u=sign*x
     return lambda d:(u,h,s*(abs(side(u,form.deck,1)[2])+d*max(.35,1-.12*(x-10.5))))
    for j in range(7):
     x=10.5+j*((18 if sign>0 else 17)-10.5)/7
     v=x+((18 if sign>0 else 17)-10.5)/7
     sheet([sidePoint(x,form.height(sign*x,form.deck)-.04),sidePoint(v,form.height(sign*v,form.deck)-.04),sidePoint(v,scullBase-.31),sidePoint(x,scullBase-.31)])
  # End walls retain the centre and shoulder openings and their sight lines.
  start(f'Armor {stage} End')
  for s in (-1,1):
   x=14.50 if s>0 else 14.60
   def E(z,y):return lambda d:(s*(x+d),y,z)
   def endPiece(a,b,y,h):sheet([E(a,y),E(b,y),E(b,h),E(a,h)])
   openings=[(-2.52,-1.59),(-.48,.48),(1.59,2.52)] if s>0 else [(-1.48,-.456)]
   prev=-jpWall-D
   for a,b in openings:
    endPiece(prev,a,scullBase,top);endPiece(a,b,scullBase,scullBase+.21)
    endPiece(a,b,3.815,top);prev=b
   endPiece(prev,jpWall+D,scullBase,top)
   for z in (-1,1):
    box((s*(x+D*.47),(scullBase+top)/2,z*(jpWall+D)),(D+.17,top-scullBase,.13),edge,2)
def wasenWorks():
 armourJP()
 if jpCode==30:finishSeki()
 else:finishJP()
def curve(pts,r,col,mat=13,n=12):
 def sample(t):
  a=pts
  while len(a)>1:a=[lerp(x,y,t)for x,y in zip(a,a[1:])]
  return a[0]
 path([sample(j/n)for j in range(n+1)],r,col,mat,4)
shop='sekiTrim.py' if jpCode==30 else 'wasenTrim.py'
exec(compile((root/shop).read_text(),shop,'exec'))
