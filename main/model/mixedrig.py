"""Iberian mixed rig. Station, yard, foot and hoist define each working panel.
Dimensions and mast heights are art direction in the common hull basis."""
nao=variant=='nao'
front=4.42
# yard height, foot height, half yard width, half foot width
squares=[(22.45,7.52,10.1,11.15),(30.16,23.85,5.96,7.36)] if nao else [(23.04,6.12,9.32,10.07)]
def corners(row):
 h,foot,half,end=row
 return (front+1.02,h,-half),(front+1.02,h,half),(front+1.02,foot,-end)
rigs=[(front,31.1 if nao else 24.1,*corners(squares[0])),
      (-11.42,20.03,(-7.96,10.52,.71),(-18.25,25.61,.71),(-20.07,11.42,.71)) if nao else
      (-11.42,17.65,(-7.89,7.8,.65),(-17.54,22.61,.65),(-19.83,8.94,.65))]
if nao:rigs.append((front,31.1,*corners(squares[1])))
def squareMast():
 x=front
 h=rigs[0][1]
 base=level(x)
 top=34.82 if nao else 28.45
 rod((x,base,0),(x,h,0),.354,wood,0,12,.19,cap=True)
 rod((x,h,0),(x,top+.26,0),.109,oak,0,7,.071,cap=True)
 for y in [top,top-1.68]:
  rod((x,y-.056,0),(x,y+.056,0),.118,brass,13,7)
 rod((x,top+.19,0),(x,top+.48,0),.16,gold,13,7,.043,cap=True)
 flag((x,top,0),True)
 for i in range(9):
  y=base+(squares[0][0]-base)*i/9
  rod((x,y,0),(x,y+.2,0),.381-.015*i,tar,0,8)
 # Shrouds and ratlines stay aft of the braced course in either tack.
 for s in (-1,1):
  foot=[]
  for i in ([0,3] if far else range(4)):
   xx=x-6.55+i*.49
   a=side(xx,form.deck,s,.12)
   b=(x-.14,squares[0][0]-.48,.16*s)
   foot.append(a)
   line(a,b,.047,tar,4)
   rod(a,lerp(a,b,.018),.13,oak,0,6,cap=True)
  if not far:
   for k in range(14):
    f=.072+.049*k
    line(lerp(foot[0],b,f),lerp(foot[-1],b,f),.024,hemp)
 y=squares[0][0]+.41
 # Small fighting top, clear of both the lower yard and topsail.
 rod((x,y,0),(x,y+.42,0),.4,oak,0,12,1.06,cap=True)
 rod((x,y+.42,0),(x,y+.71,0),1.07,teal,13,12,1.08,cap=True)
 for ht in (.4,.71):rod((x,y+ht,0),(x,y+ht+.085,0),1.11,brass,13,12,cap=True)
 line((x,h,0),(-11.42,rigs[1][1]-.47,0),.044,tar,6)
def squareCanvas(i):
 j=[1,2,3,9,10][i]
 moving=[4,5,6,11,12][i]
 front=rigs[i][0]
 upper=i>=3 if triple else i==2
 course=2 if i==3 else 0
 a,b,c=rigs[i][2:]
 start(('rig %d • %s'%(i,'upper' if upper else 'course')) if triple else ('04 • foresail' if i==0 else '06 • topsail'))
 def patch(u,v):
  e=lerp(a,c,v)
  return (e[0],e[1],e[2]*(1-2*u))
 rod((front,a[1]+.18,0),(a[0],a[1]+.18,0),.129,oak,0,6,j=j)
 for s in (-1,1):
  edge=(a[0],a[1]+.18,s*(b[2]+.58))
  center=(a[0],a[1]+.18,0)
  rod(center,edge,.214 if i==0 else .162,oak,0,9,.092,j=j,cap=True)
  for t in [.12,.68,.84,.944]:
   rod(lerp(center,edge,t),lerp(center,edge,t+.021),.234-.119*t,hemp,0,7,j=j)
 n,m=(14,9) if far else (28,20 if not upper else 13)
 if not triple:n,m=(18,11) if far else (38,24 if i==0 else 15)
 for q,uv in roll_faces(patch,n,False,far):quad(q,cream,5,j,uv)
 for l in range(m):
  for k in range(n):
   uv=[(k/n,l/m),((k+1)/n,l/m),((k+1)/n,(l+1)/m),(k/n,(l+1)/m)]
   quad([patch(*t) for t in uv],cream,5,j,uv)
 for s in (-1,1):
  u=0 if s<0 else 1
  if not far:
   for l in range(m):
    uv=((u,l/m),(u,(l+1)/m))
    rod(patch(*uv[0]),patch(*uv[1]),.052,hemp,14,4,j=j,uv=uv)
  # The upper sail sheets to the lower yard and turns with it.
  cleat=(front-(4.65 if i==0 else 5.1)) if triple else -4.65
  dest=add(rigs[course][2+u],(0,.19,0)) if upper else side(cleat,form.deck,s,.13)
  line(patch(u,1),dest,.046,hemp,3 if far else 7,moving,2+u)
  anchor=(front,rigs[i][1],0)
  line(patch(u,0),anchor,.036,hemp,5,moving,u)
