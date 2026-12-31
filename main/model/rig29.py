"""Batten end stations, panel grids and tackle. All dimensions in the common loft frame."""
solo=variant=='coaster'
# A batten's endpoints are specified relative to its mast, from foot to head.
# The rising leech and increasingly oblique upper battens form a rounded fan.
main=[(3.46,7.95,-11.82,11.60),(3.56,10.24,-12.18,14.47),
      (3.72,12.53,-12.41,17.34),(3.90,14.82,-12.30,20.28),
      (4.02,17.11,-11.85,23.19),(4.04,19.4,-10.96,26.02),
      (3.91,21.69,-9.37,28.50),(3.61,23.98,-7.02,30.57),(3.07,26.27,-4.12,32.15)]
fore=[(3.03,7.94,-6.85,9.28),(3.10,9.76,-6.99,11.57),
      (3.25,11.58,-7.07,13.88),(3.33,13.4,-6.91,16.15),
      (3.26,15.22,-6.4,18.32),(3.04,17.04,-5.26,20.26),
      (2.63,18.86,-3.39,21.87)]
coast=[(5.69,5.96,-12.74,8.47),(5.95,8.32,-13.01,11.66),
       (6.14,10.68,-13.11,14.84),(6.16,13.04,-12.62,17.94),
       (6.03,15.40,-11.42,20.93),(5.57,17.76,-9.66,23.62),
       (4.90,20.12,-6.94,25.98),(4.02,22.48,-3.75,27.80)]
if solo:
 # A low, broad working rig with a rounded shoulder above the seventh mat.
 coast=[(5.77,6.37,-12.86,8.69),(6.17,8.58,-13.29,11.36),(6.32,10.83,-13.51,14.07),
        (6.38,13.09,-13.17,16.82),(6.26,15.33,-12.26,19.55),(5.76,17.69,-10.61,22.32),
        (5.04,20.08,-8.13,25.12),(4.05,22.45,-4.62,27.51)]
rigs=[(2.8,30.65,coast)] if solo else [(-2.2,35.13,main),(10.3,24.78,fore)]
large=variant=='trader'
if large:
 # The three swept envelopes are disjoint. Taller afterworks demand a
 # high mizzen tack and a shorter lower boom than on the medium junk.
 great=[(3.20,9.45,-7.68,11.24),(3.31,11.38,-7.97,13.75),
        (3.44,13.33,-8.09,16.26),(3.58,15.30,-8.14,18.80),
        (3.70,17.28,-8.08,21.30),(3.76,19.28,-7.88,23.84),
        (3.74,21.31,-7.45,26.29),(3.59,23.35,-6.58,28.67),
        (3.36,25.42,-5.29,30.89),(3.04,27.49,-3.64,32.85),(2.64,29.6,-1.63,34.63)]
 bow=[(3.18,9.93,-6.48,11.45),(3.32,11.65,-6.70,13.78),
      (3.45,13.39,-6.81,16.15),(3.50,15.15,-6.74,18.48),
      (3.50,16.92,-6.49,20.79),(3.40,18.71,-5.95,23.02),
      (3.20,20.53,-4.97,25.01),(2.91,22.37,-3.46,26.79),(2.52,24.24,-1.61,28.31)]
 after=[(1.91,13.0,-6.21,14.19),(1.98,14.54,-6.26,16.21),
        (2.03,16.1,-6.18,18.17),(2.07,17.68,-5.87,20.13),
        (2.02,19.29,-5.20,22.01),(1.94,20.91,-3.94,23.73),(1.76,22.55,-2.2,25.13)]
 # Keep the high after boom above the roof and leave the throat of the
 # fore sail open. The main fan carries more area high on the leech.
 great=[(a+.11,b,c-.73*sin(pi*i/10),d+.29*sin(pi*i/10))for i,(a,b,c,d) in enumerate(great)]
 bow=[(a+.19,b,c-.24,d+.18)for a,b,c,d in bow]
 after=[(1.84,14.36,-6.4,15.94),(2.03,15.76,-6.65,17.82),
        (2.13,17.20,-6.65,19.73),(2.16,18.65,-6.23,21.64),
        (2.08,20.08,-5.40,23.42),(1.98,21.46,-4.01,25.03),(1.74,22.88,-2.2,26.26)]
 rigs=[(0.,37.7,great),(11.5,31.38,bow),(-11.5,28.14,after)]
if variant=='junk':
 # Two high-fanned mat sails, shaped separately. Raise the low span to
 # clear the canopy even with its longest batten in the gathered stack.
 main=[(3.26,9.33,-11.26,12.52),(3.59,11.32,-11.89,15.21),
       (3.81,13.34,-12.26,18.03),(3.97,15.39,-12.41,20.98),
       (3.99,17.50,-11.92,23.98),(3.91,19.61,-10.89,26.78),
       (3.71,21.74,-9.38,29.14),(3.44,23.91,-7.19,31.26),(3.04,26.15,-4.47,32.38)]
 fore=[(2.76,7.64,-6.36,9.28),(2.96,9.51,-6.83,11.57),
       (3.24,11.47,-7.06,13.93),(3.37,13.4,-7.03,16.35),
       (3.26,15.26,-6.56,18.66),(3.04,17.05,-5.33,20.52),
       (2.56,18.81,-3.41,21.91)]
 rigs=[(-2.2,35.13,main),(10.3,24.78,fore)]
merchant=variant=='sue'
if merchant:rigs=sueBatten
def battenRig():
 for m,(mast,top,rows) in enumerate(rigs,int(merchant)):
  j=m+1
  start('Standing timber '+str(m))
  foot=level(mast);height=rows[-1][1]+.64
  rod((mast,foot,0),(mast,height,0),.33 if not m else .234,0x68402c,0,10,.138,cap=True)
  rod((mast,height,0),(mast,top+.33,0),.119,wood,0,7,.07,cap=True)
  for y in [foot+.24,foot+1.14,height-.4,height+.02,top]:
   r=.362 if y<foot+2 else .185 if y<top else .109
   rod((mast,y,0),(mast,y+.135,0),r,0x493429,0,7,cap=True)
  rod((mast,top+.25,0),(mast,top+.59,0),.137,brass,13,7,.035,cap=True)
  for dx in [-2.7,2.3]:
   x=mast+(-1.03 if large and m==2 and dx<0 else dx)
   anchor=(mast+dx*.115,4.43,-3.38) if merchant else side(x,level(x)-depth(x),-1,.15)
   line((mast,height-.28,-.17),anchor,.043,tar,4)
  # A tapered ochre-edged pennant. Its cut is also used by flyClear.
  span,h=(5.6,1.01) if merchant else (4.76,1.68) if not m else (3.05,1.16)
  for k in range(14 if not far else 7):
   n=14 if not far else 7
   for i in range(4):
    uv=[(k/n,i/4),((k+1)/n,i/4),((k+1)/n,(i+1)/4),(k/n,(i+1)/4)]
    quad([(mast-span*u,top-h*v,0) for u,v in uv],0xc33e27,7 if merchant or not m else 8,8,uv)
  def spar(i,u):
   a,b,c,d=rows[i]
   return (mast+a+(c-a)*u,b+(d-b)*u,.69)
  start('Bamboo '+str(m))
  for i in range(len(rows)):
   r=.137 if i in [0,len(rows)-1] else .085
   if east:
    r=.143 if i in (0,len(rows)-1) else (.104 if not m else .091)
    # A split bamboo stave runs along the reverse face of each spar.
    def wrap(p,q,rad,tone,shift=(0,0,0)):
     rod(add(spar(i,p),shift),add(spar(i,q),shift),rad,tone,13,6,j=j,uv=((p,i),(q,i)),cap=True)
    wrap(-.021,1.027,r*.74,0xb47935,(0,.033,.069))
    for u in (-.012,.008,.982,1.014):
     wrap(u-.004,u+.004,r*1.24,0x382414)
    if not far:
     for t in range(1,14 if not m else 10):
      u=t/(14 if not m else 10)
      wrap(u-.0026,u+.0026,r*(1.17-.16*u),0xc49355)
   # A thin binding at every fourth of the spar reads as a split bamboo spar.
   rod(spar(i,-.018),spar(i,1.018),r,0x483220,0,6,r*.79,j,((-.018,i),(1.018,i)))
   # Sliding parrels go from the inboard face of each batten to the mast.
   # Their height follows the pole intersection, even while gathering.
   if not far or i%2==0:
    ax,ay,bx,by=rows[i];at=ax/(ax-bx);crossing=spar(i,at)
    if east:
     # The eye is centred on the mast, not on the aerodynamic centre of the cloth.
     pts=[add(crossing,(.368*cos(k*pi/8),0,-.69+.373*sin(k*pi/8))) for k in range(17)]
     for a,b in zip(pts,pts[1:]):rod(a,b,.047,rope28,3,5,j=j,uv=((at,i),(at,i)))
    for s in (-1,1):
     a=add(crossing,(s*.26,0,-.03))
     b=add(crossing,(s*.19,0,-.71))
     rod(a,b,.048,hemp,3,4,j=j,uv=((at,i),(at,i)))
   if not far:
    # Paired lashings on both sides of each mat seam. Keep the far
    # mesh free of subpixel knots.
    length=sqrt(sum(t*t for t in sub(spar(i,1),spar(i,0))))
    for u in [.018,.222,.423,.625,.826,.967]:
     rad=r*(1.12-.18*u)
     for l,a,b in [(0,-.103,.114),(1,-.039,.027)]:
      p=u+a/length;q=u+b/length
      rod(spar(i,p),spar(i,q),rad+.014*l,0xc69b61 if not l else 0x553b24,13 if not l else 0,4,j=j,uv=((p,i),(q,i)))
     if i and i<len(rows)-1:
      offset=(0.,.088,.065)
      rod(spar(i,u),add(spar(i,u),offset),.052,0x8a5528,0,4,j=j,uv=((u,i),(u,i)))
  # Each panel owns the edge at the spar and folds independently.
  start('Battened canvas '+str(m))
  n=10 if far else 23
  div=4 if far else 8
  for i in range(len(rows)-1):
   tone=([0xb3713d,0xb77742,0xb87340,0xa96839] if solo else [0xa74829,0xb15332,0xad4a28,0xa1442b] if not m else [0xbf6640,0xba6033,0xb55930,0xc26738])
   if variant=='junk':
    tone=[([0x9e4327,0xb4532b,0xbe6032,0xc56833,0xc96c37,0xce773e,0xd58446,0xd69152],
           [0xae572e,0xbd6835,0xc4753f,0xcf8247,0xd48e48,0xd69f5d])[m][i]]*4
   if solo:
    tone=[[0x92612f,0xad7539,0xbb8846,0xcc9c55,0xd3ab6e,0xe1bf83,0xe6c98f][i]]*4
   if merchant:tone=[0xc08850,0xcb955d,0xc28e59,0xbe8751]
   if large:
    tone=[([0x722618,0x842e1f,0x963820,0xa53d23,0xaf462a,0xb85030,0xb95632,0xc35f3a,0xcc6c40,0xd57d4c],
           [0x8a321b,0x9d3d23,0xa94726,0xb75126,0xba5728,0xc56131,0xcb6c36,0xd37c47],
           [0x79241c,0x872c1c,0x963520,0xac4224,0xbb5029,0xc56333])[m][i]]*4
   for k in range(n):
    for l in range(div):
     uv=[((k+a)/n,i+(l+b)/div) for a,b in ((0,0),(1,0),(1,1),(0,1))]
     pos=[lerp(spar(i,u),spar(i+1,u),v-i)for u,v in uv]
     quad(pos,tone[i%4],5,j,uv)
   for u in [0.,1.]:
    rod(spar(i,u),spar(i+1,u),.058,0x53321c,14,4,j=j,uv=((u,i),(u,i+1)))
  if merchant:
   # The after sheets must clear both the steering gallery and the
   # helmsman on either tack. Return via an elevated lead on the bitt.
   start('After sheet fairlead')
   rootPost=(-8.3,5.30,3.27)
   rod(rootPost,(-8.30,8.78,3.27),.092,oak,0,7,.067,cap=True)
   for h in (5.44,7.49,8.47,8.71):
    rod((-8.3,h,3.27),(-8.3,h+.084,3.27),.108,brass,2,7)
   rod((-8.3,8.62,3.12),(-8.3,8.62,3.41),.143,wood,0,6,cap=True)
   line((-8.3,8.62,3.12),(-8.3,5.20,3.12),.037,hemp,2)
  start('Sheet spans '+str(m))
  for i in range(0,len(rows),2):
   x=([-8.82,4.48,-16.45][m] if large else (2.44 if m else -15.97))
   # The after ends of each pair have their own moving sheet pennant.
   anchor=(-8.30,8.62,3.27) if merchant else (x,level(x)+1.11,.58)
   if variant=='junk':
    # A high lead takes the mainsheet above the canopy on both tacks.
    anchor=(x,level(x)+lead28(x),.58)
   if solo or large:anchor=sheetLead(m)
   line(spar(i,1),anchor,.031 if i else .045,0x533321,4 if not far else 2,4+m,i)
  # Hoisting line to the masthead and low tack purchase.
  line(spar(len(rows)-1,0),(mast,top-2.45,.18),.042,hemp,5,4+m,-len(rows))
  line(spar(0,0),(-1.10,5.30,3.27) if merchant else (mast+1.26,level(mast+1.26)+.8,.33),.048,hemp,4,4+m,-1)
rigging=battenRig
# Emit the same end stations for skinning and attachment points.
with (root/(variant+'.inc')).open('w') as inc:
 for i,(mast,top,rows) in enumerate(rigs,int(merchant)):
  inc.write('constant float4 %sBatten%d[]={'%(variant,i)+','.join('float4(%g,%g,%g,%g)'%row for row in rows)+'};\n')
