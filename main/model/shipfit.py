"""Equipment built in local coordinates by caravel.py. No catalogue index here.
Callers supply a continuous (u, height, outward) surface, colours and scale.
Use the same sill profile at both distances, simplify only the balusters."""
def gallery(surface, bays, width, height, trim, rail, dark, floor, knee, bend=0., ends=(0.,1.)):
 def pt(u,y=0.,out=0.):
  foot=surface(u,1.,.104+out)
  return add(foot,(0,y,0))
 def edge(u,h=0.):
  return pt(u,h,width*(1.-bend*u*u))
 xs=[i/bays for i in range(bays+1)]
 for a,b in zip(xs,xs[1:]):
  quad([pt(a),pt(b),edge(b),edge(a)],floor,1)
  quad([edge(a),edge(b),edge(b,-.133),edge(a,-.133)],dark,13)
  quad([pt(a,-.115),pt(b,-.115),edge(b,-.133),edge(a,-.133)],rail,0)
  for h,r,c in [(-.115,.053,trim),(.03,.044,trim),(height,.062,rail),(height+.043,.029,trim)]:
   rod(edge(a,h),edge(b,h),r,c,13 if c==trim else 0,5)
  n=1 if far else 4
  for i in range(n):
   u=a+(b-a)*i/n
   x=edge(u,.06);y=edge(u,height)
   rod(x,y,.047 if not i else .029,trim if not i else knee,13,5,.037 if not i else .025)
   if far:continue
   rod(lerp(x,y,.12),lerp(x,y,.48),.039,trim,13,5,.058)
   rod(lerp(x,y,.48),lerp(x,y,.68),.058,trim,13,5,.022)
  curve([edge(a,-.117),pt(a,-.21,width*.32),pt(a,-.47)],.056,knee,13,5)
 rod(edge(1.),edge(1.,height),.051,trim,13,5)
 for u in ends:
  rod(edge(u,height),pt(u,height),.052,rail,0,5)
  rod(edge(u,height+.053),pt(u,height+.053),.026,trim,13,4)
  if not far:
   for i in [1,2]:
    t=i/3
    rod(lerp(pt(u),edge(u),t),lerp(pt(u,height),edge(u,height),t),.038,knee,13,5)
def eye_block(point,sign,r,stock,binding,cord):
 """A turned block. The recesses and the rope reeving share a plane."""
 a=point
 def at(dx,h,z):return add(a,(r*dx,r*h,r*sign*z))
 rod(at(0,0,-.50),at(0,0,.34),r*1.02,binding,2,10,cap=True)
 rod(at(0,0,.34),at(0,0,.53),r*.92,stock,0,10,r*.82,cap=True)
 for x,y in [(0,.47),(-.42,-.23),(.42,-.23)]:
  rod(at(x,y,.52),at(x,y,.58),r*.195,binding,0,6,cap=True)
  line(at(x,y,.59),at(x,y-1.92,.59),r*.065,cord)
def decklight(x,z,dx,dz,y,woodTone,fillet,tarTone):
 """Low two-sided roof light with recessed glazing and a raised sill."""
 def at(i,t,s,off=0):return (x+dx*i,y+.36+.303*t+off,z+s*dz*(1-t))
 box((x,y+.105,z),(2*dx+.16,.28,2*dz+.16),tarTone)
 box((x,y+.25,z),(2*dx,.244,2*dz),woodTone,1)
 for s in (-1,1):
  tri([at(s,0,-1),at(s,0,1),at(s,1,1)],woodTone,1)
  quad([at(-1,0,s),at(1,0,s),at(1,1,s),at(-1,1,s)],0x193239,13)
  for i in range(3 if far else 7):
   a=i/(1 if far else 3)-1
   rod(at(a,0,s,.015),at(a,1,s,.015),.056 if abs(a)>.99 else .028,woodTone,0,5)
  for h in (0,.5):
   rod(at(-1,h,s,.012),at(1,h,s,.012),.039 if h==0 else .016,fillet,13,4)
 rod(at(-1,1,1,.023),at(1,1,1,.023),.060,tarTone,0,6)

def turned_bead(sample,count,radius,c,mat):
 # Shared rings on the sweep prevent pinholes between short, angled rods.
 prev=None
 for i in range(count+1):
  t=i/count;pos=sample(t)
  tangent=norm(sub(sample(min(1,t+.001)),sample(max(0,t-.001))))
  out=norm(cross(tangent,Y))
  ring=[add(pos,add(mul(out,radius*cos(j*pi/4)),mul(Y,radius*sin(j*pi/4)))) for j in range(8)]
  if prev is not None:
   for k in range(8):quad([prev[k-1],prev[k],ring[k],ring[k-1]],c,mat)
  if not i or i==count:
   for k in range(8):tri([pos,ring[k-1],ring[k]],c,mat)
  prev=ring

def return_join(back,flank,sign,rear_width,side_width,height,trim,rail,dark,knee):
 # The outside edge, rail and cornice use the same elliptical return.
 # Both end stations are evaluated by the original wall functions.
 def turn(v,r,s,t,h=0):
  a=back(int(sign>0),v)
  if t==0:q=back(int(sign>0),v,r)
  elif t==1:q=flank(0,v,s)
  else:
   p=add(a,(-r,0,0));b=add(a,(0,0,sign*s))
   # Ease into the rising transverse and side rails without a hard miter.
   cp=add(p,(.159*s,0,sign*s*.56))
   cb=add(b,(-r*.56,0,-sign*r*.17))
   q=lerp(lerp(lerp(p,cp,t),lerp(cp,cb,t),t),lerp(lerp(cp,cb,t),lerp(cb,b,t),t),t)
  return add(q,(0,h,0))
 n=4 if far else 8
 def sweep(v,d,h,r,col,mat=13):
  turned_bead(lambda t:turn(v,d,d,t,h),n,r,col,mat)
 # Join the capping beads of both windows and the continuous corner post.
 for k in [0,1,2]:
  sweep(k,.06,0,.134,rail,0)
  sweep(k,.174,.017,.060,trim)
  if not far:sweep(k,.157,-.071,.025,knee)
 for k in [0,1]:
  m=back(int(sign>0),k);p=back(int(sign>0),k+1)
  rod(m,p,.102,knee,13,8)
  for t in (0.,.5,1.):
   rod(turn(k,.107,.107,t),turn(k+1,.107,.107,t),.033,trim,13,5)
 # Lower apron and a closed corner gusset under the gallery.
 for h,d,r,col in [(-.10,.20,.075,trim),(-.17,.16,.101,dark),(-.27,.115,.035,0xffda87)]:
  sweep(0,d,h,r,col)
  path([add(flank(i/5,0,d),(0,h,0))for i in range(6)],r,col,13,6)
 for i in range(n):
  t=i/n;u=(i+1)/n
  quad([turn(0,.185,.185,t),turn(0,.185,.185,u),turn(0,.112,.112,u,-.275),turn(0,.112,.112,t,-.275)],dark,13)
 outer=flank(0,0);A=(-16.9,2.81,sign*2.63);B=side(-16.95,3.26,sign)
 tri([outer,A,B],0x56361e,1)
 rod(add(outer,(-.05,-.171,sign*.061)),lerp(A,B,.5),.118,knee,13,6)
 for k in (0,2):
  pin=flank(0,k)
  x=(-16.9,2.81 if not k else level(-17),sign*2.63)
  c=(-17.02,4.1+k*1.46,0)
  tri([pin,c,x],0x513222,1)
 # Cover both sides of the walking surface, then turn the bottom moulding.
 def edge(t,h):return turn(1,.104+rear_width,.104+side_width,t,h)
 for i in range(n):
  t=i/n;u=(i+1)/n
  for h,c in [(0,0x93623c),(-.133,rail)]:
   tri([add(flank(0,1),(0,h,0)),edge(t,h),edge(u,h)],c,1)
  quad([edge(t,0),edge(u,0),edge(u,-.133),edge(t,-.133)],dark,13)
 for h,r,c in [(-.115,.053,trim),(.03,.044,trim),(height,.062,rail),(height+.043,.029,trim)]:
  turned_bead(lambda t:edge(t,h),n,r,c,13 if c==trim else 0)
 for i in range(1,6 if not far else 3):
  t=i/(6 if not far else 3)
  a=edge(t,.06);b=edge(t,height)
  rod(a,b,.029,knee,13,5,.025)
  if not far:
   rod(lerp(a,b,.12),lerp(a,b,.48),.039,trim,13,5,.058)
   rod(lerp(a,b,.48),lerp(a,b,.68),.058,trim,13,5,.022)
 curve([edge(.5,-.117),turn(1,.26,.26,.5,-.25),turn(1,.08,.08,.5,-.47)],.062,knee,13,6)
