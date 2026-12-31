"""Carved head, shell motifs, fluted gallery mouldings and deck joinery."""
def carving(path15,col=leaf,n=10):
 # A curved chisel stroke from a set of elliptical sections. Use parallel
 # horizontal stations even when the neck turns down into the hooked beak.
 if far:n=min(n,6)
 sections=[]
 for x,y,z,ry,rz in path15:
  sections.append([(x,y+ry*cos(2*pi*j/n),z+rz*sin(2*pi*j/n)) for j in range(n)])
 for a,b in zip(sections,sections[1:]):
  for j in range(n):quad([a[j-1],a[j],b[j],b[j-1]],col,13)
 for end,k in ((sections[0],0),(sections[-1],-1)):
  for j in range(n):tri([path15[k][:3],end[j-1],end[j]],col,13)

def eagle15():
 # Raised mahogany console and a hooked bill cut in a separate billet.
 carving([(20.,6.56,0,.36,.23),(21.51,7.35,0,.57,.31),(22.46,7.74,0,.48,.34),
   (22.84,8.09,0,.28,.29)],0x674021)
 start("Figure native")
 carving([(20.7,7.16,0,.065,.13),(21.25,7.38,0,.35,.42),(21.95,7.64,0,.52,.56),
   (22.53,7.95,0,.57,.54),(22.81,8.13,0,.45,.42),(23.04,8.43,0,.418,.392),
   (23.3,8.49,0,.365,.356),(23.54,8.5,0,.235,.22)],0xc9903e,14)
 carving([(23.33,8.49,0,.164,.217),(23.63,8.53,0,.154,.193),(23.81,8.49,0,.107,.135),
          (23.94,8.40,0,.082,.085),(23.98,8.23,0,.041,.048),(23.95,8.175,0,.01,.013)],glint,12)
 carving([(23.43,8.37,0,.08,.207),(23.81,8.32,0,.036,.082)],shade)
 for s in (-1,1):
  def sidepoint(x,y,z):return (x,y,s*z)
  rod(sidepoint(23.25,8.55,.305),sidepoint(23.25,8.55,.363),.092,shade,13,12,.081,cap=True)
  rod(sidepoint(23.25,8.55,.365),sidepoint(23.25,8.55,.387),.054,0x1f1612,0,10,.049,cap=True)
  curve([sidepoint(22.86,8.69,.27),sidepoint(23.22,8.66,.41),sidepoint(23.54,8.60,.21)],.042,glint,13,8)
  curve([sidepoint(23.45,8.397,.196),sidepoint(23.67,8.37,.172),sidepoint(23.86,8.37,.099)],.017,0x402715,0,5)
  # A swept fan of overlapping vanes on a solid shoulder. The tips are
  # flattened with a central ridge and chiselled ends, not round cones.
  def feather(a,b,c,w,colour):
   dirs=norm(cross(sub(c,a),(0,.19,s)))
   def pt(t):return lerp(lerp(a,b,t),lerp(b,c,t),t)
   last=None
   for t,f in [(0,.08),(.17,.72),(.42,1.),(.72,.86),(.91,.53),(.985,.2),(1,.035)]:
    v=pt(t)
    ring=[add(v,mul(dirs,w*f)),add(v,(0,.028,s*.085*f)),sub(v,mul(dirs,w*f)),add(v,(0,-.04,-s*.044*f))]
    if last:
     for i in range(4):quad([last[i-1],last[i],ring[i],ring[i-1]],colour if i in (1,2) else shade,13)
    last=ring
   if not far:curve([add(q,(0,.028,.083*s))for q in (a,b,c)],.015,glint,13,5)
  for row in [0,1]:
   n=9 if row==0 else 7
   for j in reversed(range(n)):
    t=j/(n-1)
    a=sidepoint(22.64-.32*t+row*.15,8.25-.55*t,.33+row*.23)
    b=sidepoint(21.71+.20*row,8.57-.85*t,1.32-.36*t+row*.09)
    c=sidepoint(20.19+.91*row-.64*t,9.45-2.14*t-row*.38,1.92-.67*t-row*.22)
    feather(a,b,c,.205 if row else .236,(leaf,0xe1a44b,0xc28b38)[(j+row)%3])
  for j in range(4):
   t=j/4
   feather(sidepoint(23.13,8.49-t*.36,.327),sidepoint(22.8,8.35-t*.51,.527),sidepoint(22.33,8.24-t*.59,.63),.108,glint if j==0 else leaf)
  curve([sidepoint(22.89,7.99,.274),sidepoint(22.64,7.25,.421),sidepoint(21.68,6.82,.199)],.066,leaf)
  for i in range(7 if s==1 else 0):
   x=17.23+i*.51;h=6.64+(x-17.23)*.204
   rod((x,h,-.69),(x,h,.69),.066,0x634329,0,5)
  curve([side(14.68,4.12,s,.154),sidepoint(16.7,3.83,1.89),sidepoint(18.88,5.09,1.12)],.067,shade)
  # The blackened anchor's hawser is turned around the cathead.
  a=side(13.93,_fo,s,.86)
  curve([add(a,(-.49,-1.31,0)),add(a,(-.45,.35,.34*s)),add(a,(.25,.71,0)),side(15.4,4.01,s,.19)],.084,0x603f21,0)
  eye=side(15.4,4.01,s,.19)
  rod(add(eye,(0,0,-.34*s)),eye,.247,0x422d1d,0,12,cap=True)
  rod(eye,add(eye,(0,0,.061*s)),.15,0x1d1815,2,12,cap=True)

def relief15(x,y):
 # Paired acanthus scrolls lie against the curved taffrail.
 for s in (-1,1):
  def pt(u,h,d=.0):return (x+.097+.043*u*u-d,y+h,s*u)
  for j in range(3):
   u=.75+.808*j
   curve([pt(u,-.139),pt(u+.19,.34),pt(u+.38,.235),pt(u+.56,.113),pt(u+.37,.055)],.043,leaf,13,10)
   for k in range(3):
    p=pt(u+.13*k,-.17,.028)
    q=pt(u+.18*k+.16,-.32-.054*k,.075)
    r=pt(u+.24*k+.25,-.34-.049*k,.062)
    rod(p,q,.027,shade,13,6,.065);rod(q,r,.065,leaf,13,7,.008)
  for j in range(10):
   u=.56+.246*j
   a=pt(u,-.508+.13*(u/3)**2)
   rod(a,add(a,(-.056,0,0)),.056,glint,13,7,.032,cap=True)
 start("Fixed medallion beading")
 for i in range(3):
  r=.32+i*.057
  path([(x-.17+i*.032,y+r*cos(j*pi/18),r*sin(j*pi/18)) for j in range(37)],.025,shade if i==1 else glint,13,5)

def brightwork15():
 # Cheek blocks, pegs, and reeved line at the shoulders of the barge.
 for side15 in (-1,1):
  for x in (-11.7,-.50,10.90):
   h=level(x)
   for j in range(3 if side15>0 else 0):
    height=h+.38+j*.153
    rod((x,height,0),(x,height+.071,0),.339 if x<0 else .302,0x835e34,0,12)
   if not far:
    z=side15*.68
    for j in range(4):
     a=(x-.27+.182*j,h+.374,z)
     rod(a,add(a,(0,.359,0)),.041,0x6b4224,0,6,cap=True)
     rod(add(a,(0,.27,0)),add(a,(0,.356,0)),.065,0xb48545,13,6,cap=True)
    box((x,h+.423,z),(.911,.085,.159),0x693520)
    for dx in [-.29,.29]:box((x+dx,h+.192,z),(.12,.457,.135),tarred)
  for i in [2,4,6,8,10,12,14]:
   t=i/8-1
   w=(1-abs(t)**2.48)**.68
   y=level(4.73)+.52+.22*t*t
   pts=[(4.73+2.61*t*(.89+.11*l),y+.81*l,side15*(.025+(.24+.63*l)*w)) for l in [.07,.33,.64,.93]]
   path(pts,.043,0x65391d,0,4)
