"""14 • Sea swallow. One low, swept quarter, common rings from rail to rail."""
outfit14=json.loads((root/'frigate.outfit.json').read_text())
blue,leaf,azure=_frieze,_leaf,0x21706b
ivory=0xf4d8a0

def stern14():
 nodes=outfit14['quarter']
 # Symmetric cross sections, sampled once per seam. A single surface
 # carries the window recesses, returns, roof, sill and curved toe.
 def point(u,h,d=0):
  t=abs(u); k=min(8,int(t));f=t-k
  x,z=lerp(nodes[k],nodes[k+1],f)
  theta=min(pi/2,(.108*t+.94*max(0,min(1,t-3))))
  r=d+.053*h
  return (x-r*cos(theta),3.67-.109*max(0,t-4)+.089*cos(t*.46)+h,(z+r*sin(theta))*(1 if u>=0 else -1))
 def skin(k,h,d,H,D,c):
  quad([point(k,h,d),point(k+1,h,d),point(k+1,H,D),point(k,H,D)],c,13)
 for k in range(-9,9):
  # Fascia has a closed cross-section with a tucked lower edge.
  for h,d,H,D,col in [(-.59,-.77,-.17,0,blue),(-.17,0,.04,.01,azure),(.04,.01,1.39,0,blue),(1.39,0,1.74,.05,blue),(1.74,.05,1.74,-.83,0x593723),(1.74,-.83,-.59,-.77,0x291b16)]:
   skin(k,h,d,H,D,col)
  if abs(k+.5) in (3.5,8.5):
   for y in (.27,.74,1.21):
    q=k+.5
    quad([point(q-.24,y,.042),point(q,y+.175,.04),point(q+.24,y,.042),point(q,y-.175,.04)],leaf,13)
   continue
  def at(f,h,d=.048):return point(k+f,h,d)
  quad([at(.07,.1,.024),at(.93,.1,.024),at(.93,1.318,.024),at(.07,1.318,.024)],0x214753,13)
  for x in (.08,.92) if far else (.08,.36,.64,.92):
   rod(at(x,.092),at(x,1.31),.027 if x in (.08,.92) else .013,0x9b6837,0,4)
  for y in (.12,.78,1.31) if far else (.12,.47,.83,1.14,1.31):
   rod(at(.06,y),at(.94,y),.019,0xc39352,0,4)
  if not far:
   curve([at(.06,1.02,.084),at(.5,1.55,.084),at(.94,1.02,.084)],.031,leaf,13,7)
   for j in range(3):
    u=.22+.28*j
    rod(at(u,1.52),at(u,1.52,.083),.043,leaf,13,5,cap=True)
 for k in range(-9,10):
  rod(point(k,-.14,.052),point(k,1.74,.052),.069,0x543420,0,6)
  for y in (.07,1.33):
   rod(point(k,y-.069,.061),point(k,y+.069,.061),.093,leaf,13,6,.077,cap=True)
  if abs(k)<9:
   # Stop in solid wood even where the transom narrows sharply.
   x,y,z=point(k,-1.07,-1.32)
   x=max(x,-16.38)
   seat=(x,y,(1 if z>=0 else -1)*min(abs(z),abs(side(x,y-depth(x),1)[2])-.11))
   curve([point(k,-.11,.105),point(k,-.3,-.38),point(k,-.91,-.77),seat],.088,0x674129,0,7)
 for h,d,r,c in [(-.19,.026,.061,leaf),(.043,.075,.077,ivory),(1.38,.082,.053,leaf),(1.72,.094,.083,ivory)]:
  turned_bead(lambda t:point(18*t-9,h,d),18,r,c,13)
 for k in (-9,9):
  pts=[point(k,h,d) for h,d in [(-.59,-.77),(-.17,0),(1.74,.05),(1.74,-.83)]]
  quad(pts,blue,13)
 # Roof and false deck extend into the underlying transom.
 for j in range(5):
  for h,c in [(1.738,0x68432b),(-.31,0x332217)]:
   quad([point(-j-1,h),point(-j,h),point(j,h),point(j+1,h)],c,0)
 # Close the after end of the quarterdeck between the two side rails.
 def rail(t,h):
  x,y,z=side(-17,_upper,1)
  return (x-.19*(1-t*t),y+h,z*t)
 for j in range(12):
  t=j/6-1;v=(j+1)/6-1
  quad([rail(t,-.16),rail(v,-.16),rail(v,.29),rail(t,.29)],blue,13)
 # The lower bulwark runs through both open gun positions. Only the upper
 # rail segments at the breeches come out when actual stern guns are fitted.
 turned_bead(lambda t:rail(t*2-1,.27),12,.045,leaf,13)
 def fence(a,b,n,includeEnds):
  for h,r,c in [(_rh,.077,_rail),(_rh+.077,.031,leaf)]:
   turned_bead(lambda t:rail(a+t*(b-a),h),n,r,c,13 if c==leaf else 0)
  for i in range(0 if includeEnds else 1,n+int(includeEnds)):
   u=a+(b-a)*i/n
   rod(rail(u,.27),rail(u,_rh),.048,tarred,0,5)
   if not far:rod(rail(u,.37),rail(u,.53),.066,leaf,13,6,.035)
   if includeEnds and (not i or i==n):
    rod(rail(u,_rh-.08),rail(u,_rh+.11),.076,leaf,13,6,cap=True)
 fence(-1,-.80,1,True);fence(-.245,.245,3,True);fence(.80,1,1,True)
 # Brass shoes under the lantern stanchions, landed on the corner strake.
 lx,_,lz=_posts['lamps']
 for s in (-1,1):
  foot=(lx,level(lx),s*lz)
  rod(foot,add(foot,(0,.16,0)),.165,tarred,0,8,.12,cap=True)
  rod(add(foot,(0,.15,0)),add(foot,(0,.205,0)),.129,leaf,13,8,.095,cap=True)
  rod(rail(s*.92,_rh),add(foot,(0,_rh,0)),.051,_rail,0,5)
 for s in (-1,1):
  for j in range(3):
   u=s*(j+.5)
   curve([point(u-.34,1.76,-.2),point(u,1.78,-.09),point(u+.34,1.76,-.2)],.027,leaf,13,5)
 _light()
 start('Removable stern rail')
 fence(-.80,-.245,3,False);fence(.245,.80,3,False)

def sprit14():
 start('14 • Flying jibboom and gammoning')
 a=(14.63,level(14.63)+.35,0)
 b,c=outfit14['boom']
 rod(a,b,.289,0x815130,0,10,.165,cap=True)
 rod(add(lerp(a,b,.69),(0,.24,0)),c,.145,0xa97541,0,8,.081,cap=True)
 for u in (.08,.27,.315,.54,.68,.74,.91,.954):
  radius=.307-.118*u
  rod(lerp(a,b,u),lerp(a,b,u+.026),radius,tarred,0,8)
  rod(lerp(a,b,u),lerp(a,b,u+.007),radius+.009,leaf,13,8)
 for i,tip in enumerate((b,c)):
  rod(add(tip,(0,-.1,0)),add(tip,(0,.1,0)),.217-.08*i,leaf,13,7,cap=True)
  y=1.85+i*.68
  line((form.stem(y)-.03,y,0),lerp(b,c,.18*i),.053-i*.013,rope,3)
  for s in (-1,1):
   fair=(18.04,4.56+.16*i,.49*s)
   line(side(14.06,_fo,s,.31),fair,.041-i*.008,rope,2)
   line(fair,lerp(b,c,.21*i),.041-i*.008,rope,3)
 start('14 • Swallow, cheeks and cutwater')
 h=level(18)+1.52
 for s in (-1,1):
  for i in range(2):
   curve([side(15.6,_fo-.61*i,s,.12),(18.33,4.52-i*.35,s*1.43),(19.95,5.5-i*.56,s*.79),(22.44,h-.33*i,s*.11)],.067,ivory if not i else leaf)
  q=[(16.93,1.82),(17.95,4.42),(22.56,h),(21.63,h-.92),(18.34,3.1)]
  for j in range(1,len(q)-1):tri([(x,y,.088*s) for x,y in (q[0],q[j],q[j+1])],blue,13)
  curve([(16.93,1.82,.105*s),(18.2,3.53,.105*s),(21.78,h-1.84,.105*s),(22.56,h,.105*s)],.065,leaf)
 for s in (-1,1):
  if s==-1:start("Figure native")
  # Swept wings, feather tips and forked tail on the carved stem.
  for i in range(6 if not far else 3):
   a=(22.83-i*.128,h+.23,.15*s)
   b=(21.09+i*.091,h+1.03-.105*i,s*(1.05-.125*i))
   rod(a,b,.151-i*.013,ivory if not i else leaf,13,6,.019,cap=True)
  rod((22.45,h+.14,0),(21.42,h+.13,s*.39),.108,leaf,13,5,.017,cap=True)
 rod((22.06,h+.09,0),(22.89,h+.24,0),.105,ivory,13,10,.232,cap=True)
 rod((22.87,h+.24,0),(23.27,h+.35,0),.235,azure,13,9,.119,cap=True)
 rod((23.25,h+.33,0),(23.59,h+.31,0),.106,leaf,13,6,.01,cap=True)
 for s in (-1,1):rod((23.09,h+.39,0),(23.09,h+.39,.166*s),.046,tarred,0,7,cap=True)

def work14():
 start('14 • Launch, decklights and winding gear')
 launch15()
 wheel_and_bitts()
 x,z,w,r=outfit14['skylight']
 for s in (-1,1):
  decklight(x,z*s,w,r,level(x),oak,leaf,tarred)
  for a,b,h in [(-16.95,_aft,_upper),(_aft,_fore,_main),(_fore,layouts['bow']['railBreak'][0],_fo)]:
   def p(t,v,d=.068):return add(side(a+t*(b-a),h,s,d),(0,v,0))
   n=max(5,int((b-a)*1.8))
   for j in range(n):
    u=j/n;v=(j+1)/n
    quad([p(u,-.14),p(v,-.14),p(v,.246),p(u,.246)],blue,13)
   for y in (-.14,.25):turned_bead(lambda t:p(t,y),n,.036,leaf if y<0 else ivory,13)
 start('14 Rudder')
