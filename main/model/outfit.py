"""Deck fittings, carved work and crew. Evaluated in the loft module."""
def spindle(pos,radii,paint,n=8):
 for (a,r),(b,s) in zip(radii,radii[1:]):
  rod(add(pos,(0,a,0)),add(pos,(0,b,0)),r,paint,n,s,cap=False)
def coil(pos,r,loops):
 for i in range(loops):
  radius=r+.048*i
  path([add(pos,(radius*cos(2*pi*k/19),.007*i,radius*sin(2*pi*k/19)))for k in range(20)],.028,0xb89560,4)
def enrich():
 if far:return
 group('08 Tackle and ropework')
 for side in [-1,1]:
  for x in [-5.6,1.05,5.86]:
   foot=(x,4.55+sheer(x),side*3.52)
   coil(foot,.135,5)
   top=add(foot,(-.19,2.34,0))
   for j in [0,1]:
    c=interp(foot,top,.20+.63*j)
    rod(add(c,(0,-.135,0)),add(c,(0,.13,0)),.139,oak,8,.13)
    rod(add(c,(0,0,-.158)),add(c,(0,0,.158)),.055,brass,7,m=2)
    rod(add(c,(0,-.025,0)),add(c,(0,.021,0)),.148,tar,8)
   for k in [-.09,0,.09]:
    cord(add(foot,(k,.05,0)),add(top,(k,0,0)),.022,0xa78857)
   cord(top,(-.58 if x<3 else 9.25,16.8,side*.33),.029,0x967344)
  # A chain with alternating oval links on each stock anchor.
  for j in range(9):
   c=add(skin(13.62,5.83,side,.65),(0,-.118*j,side*.12))
   path([add(c,(.068*cos(t)*cos(j*pi/2),.118*sin(t),.068*cos(t)*sin(j*pi/2))) for t in [2*pi*k/8 for k in range(9)]],.021,iron,4)
  for x in [-14.8,-13.65,12.2,13.58]:
   y=(7.71 if x<0 else 5.78)+sheer(x)
   c=(x,y,side*2.17)
   spindle(c,[(0,.175),(.12,.165),(.43,.12),(.55,.20),(.61,.2)],oak)
   rod(add(c,(0,.58,0)),add(c,(0,.65,0)),.21,brass,8,m=2)
   for j in range(3):
    path([add(c,(.18*cos(i*pi/6),.17+.069*j,.18*sin(i*pi/6)))for i in range(13)],.036,0xb09368,4)
 # Carved stem, two swept gilt wings, a central lozenge and inlaid rays.
 group('09 Winged prow')
 rod((19.48,6.77,0),(21.02,8.19,0),.20,oak,9,.33)
 rod((20.91,8.08,-.29),(20.91,8.08,.29),.345,brass,10,m=2)
 for s in (-1,1):
  # Tapered ridges: the backs are dark bronze, the exposed edges gold.
  for k in range(4):
   def pinion(u):
    return (20.98-.74*u-(1.42+.19*k)*u*u,
            8.05+1.17*u-.41*k*u-.49*u*u+.11*sin(5.*u),
            s*(.244+.57*u+.198*k*u))
   def feather(u):
    tangent=sub(pinion(u+.001),pinion(u-.001))
    return pinion(u),(.13,.42,s),tangent,.009+.156*sqrt(max(0,sin(pi*u)))
   chase(feather,10,1.14,leaf if k%2==0 else gold,shadeGold)
   moulding([pinion(j/8) for j in range(9)],.037,shadeGold,4)
  rod((20.91,8.08,.24*s),(20.91,8.08,.38*s),.356,shadeGold,10,.29,13)
  rod((20.91,8.08,.38*s),(20.91,8.08,.43*s),.233,enamel,10,.216,13)
  rod((20.91,8.08,.43*s),(20.91,8.08,.53*s),.137,leaf,8,.064,13)
  for j in range(3):
   def sweep(u):
    return (18.09+2.88*u,5.76+j*.39+(1.61+.035*j)*u*u,
            s*(1.25-.99*u+.12*j*(1.-u)))
   moulding([sweep(i/8) for i in range(9)],.106 if j==2 else .078,oak,5)
   moulding([add(sweep(i/8),(0,.045,.057*s)) for i in range(9)],.046,leaf,4)
 # Sea chest, compass bowl, coiled lead line and two water breakers.
 group('10 Navigation and stores')
 for s in (-1,1):
  x=-11.64
  p=(x,6.13+sheer(x),s*2.11)
  spindle(p,[(0,.299),(.23,.37),(.65,.37),(.96,.30)],wood,12)
  rod(add(p,(0,.948,0)),add(p,(0,.965,0)),.307,oak,12)
  for y in [.10,.33,.72,.89]:
   rod(add(p,(0,y,0)),add(p,(0,y+.055,0)),.342 if y in (.10,.89) else .387,iron,12,m=2)
  coil((-10.1,6.16+sheer(-10.1),2.87*s),.123,4)
 c=(-8.19,6.15+sheer(-8.19),1.27)
 spindle(c,[(0,.23),(.22,.195),(.81,.14),(.95,.32)],oak,10)
 rod(add(c,(0,.95,0)),add(c,(0,1.03,0)),.327,brass,14)
 rod(add(c,(0,1.03,0)),add(c,(0,1.045,0)),.255,cream,14)
 rod(add(c,(-.16,1.05,0)),add(c,(.16,1.05,0)),.042,red,4,.01)

 # Storm-lashed sea chest. Its footprint participates in route planning.
 p=(13.15,5.79+sheer(13.15),.92)
 box(add(p,(0,.237,0)),(.9,.46,.64),cedar,1)
 box(add(p,(0,.498,0)),(.93,.088,.674),oak,1)
 for k in [-.30,.30]:
  box(add(p,(k,.29,0)),(.071,.535,.706),iron,2)
  for side in (-1,1):
   rod(add(p,(k,.374,side*.35)),add(p,(k,.374,side*.373)),.021,brass,6,m=2)
 for side in (-1,1):
  cord(add(p,(side*.56,.03,-.37)),add(p,(side*.15,.57,-.33)),.019,0xb49564)
  cord(add(p,(side*.15,.57,-.33)),add(p,(-side*.15,.57,.33)),.019,0xb49564)
  cord(add(p,(-side*.15,.57,.33)),add(p,(-side*.56,.03,.37)),.019,0xb49564)
 box(add(p,(0,.40,-.36)),(.126,.19,.04),brass,2)
