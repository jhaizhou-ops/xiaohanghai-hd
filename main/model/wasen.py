"""Single hoisting yard. Bake the shader pivots directly from the model stations."""
with (root/(variant+'_corners.inc')).open('w') as f:
 print('// Generated with the rig, in local loft coordinates.',file=f)
 for name,num in [('Mast',jpX),('Offset',jpOffset),('Head',jpTop),('Foot',jpFoot),('Width',jpWidth),('Panels',jpPanels)]:
  print('constant float %s%s=%.6ff;'%(variant,name,num),file=f)
 for name,pos in [('Streamer',jpStreamer),('Nobori',jpNobori)]:
  print('constant float3 %s%s=float3(%.6f,%.6f,%.6f);'%((variant,name)+pos),file=f)
def rigging():
 x=jpX
 deck=jpDeck
 lift=jpTop-20.20
 extra=(jpWidth-14.5)/2
 woodDark=0x402721
 cinnabar=0x982a20
 elm=0x946240
 head=jpTop+.178
 yard=x+jpOffset
 def cloth(u,v):return (yard,jpTop+(jpFoot-jpTop)*v,jpWidth*(u-.5))
 start(f'{jpCode}a • Mast step, halyard blocks and collar guide')
 # Paired cheeks carry a single slightly tapered mast.
 for dx in (-.298,.298):
  box((x+dx,deck+.94,0),(.163,1.88,.56),woodDark)
 rod((x,deck,0),(x,21.76+lift,0),.265,elm,0,9,.158,cap=True)
 for h in (deck+.24,deck+.61,deck+1.40,deck+1.85,deck+4.91,20.99+lift,21.47+lift):
  rod((x,h-.049,0),(x,h+.049,0),.291 if h<deck+2 else .194,woodDark,0,8)
 for s in [-1,1]:
  a=(x-.70,deck,s*.27)
  rod(a,add(a,(0,.97,0)),.103,woodDark,0,6,cap=True)
  for k in (0,1):
   line(add(a,(0,.88,.102*k)),(x-.23,21.5+lift,s*(.091+k*.109)),.039-k*.011,hemp,1)
  rod((x-.42,21.35+lift,s*.145),(x+.42,21.35+lift,s*.145),.10,oak,0,6,cap=True)
  rod((x+.05,21.35+lift,s*.095),(x+.05,21.35+lift,s*.225),.188,brass,2,7,cap=True)
 # The fixed ends of the sheets are outside the oarsmen's lane.
 for end in jpBindings if jpCode==30 else []:
  # Put the reeving point above both the standing watch and shield wall.
  rod(add(end,(0,-2.30,0)),add(end,(0,.13,0)),.111,woodDark,0,6,cap=True)
  away=.148 if end[2]>0 else -.148
  if not far:
   rod(add(end,(0,-.14,0)),add(end,(0,-.14,away)),.126,oak,0,6,cap=True)
   line(add(end,(0,-.14,away)),add(end,(0,-1.41,away)),.032,hemp)
   rod(add(end,(0,-1.41,0)),add(end,(0,-1.41,away)),.073,woodDark,0,6,cap=True)
   rod(add(end,(0,-1.46,0)),add(end,(0,-1.31,0)),.134,hemp,0,6)
  rod(add(end,(0,-.12,0)),end,.137,cinnabar,0,6)
 start(f'{jpCode}b • Square yard, sliding parrel and lashings')
 for s in (-1,1):
  rod((yard,head,0),(yard,head,s*(7.86+extra)),.149,elm,0,9,.102,j=1,cap=True)
  rod((yard,head,s*(7.44+extra)),(yard,head,s*(7.74+extra)),.119,cinnabar,0,7,j=1)
  rod((yard,head,s*(7.77+extra)),(yard,head,s*(7.87+extra)),.119,brass,2,7,j=1)
 # Loose wooden segments bound on the side of the mast opposite the yard.
 for i in range(10 if not far else 5):
  n=10 if not far else 5
  def c(a):return (x+.395*cos(a),head,.395*sin(a))
  def at(a):return c(pi*(.20+1.6*a/n))
  rod(at(i),at(i+1),.079,woodDark if i%2 else oak,0,5,j=1)
  if i==0:rod(at(i),(yard,head,.32),.049,hemp,3,4,j=1)
  if i==n-1:rod(at(i+1),(yard,head,-.32),.049,hemp,3,4,j=1)
 for i in range(jpPanels+1):
  z=(i/jpPanels-.5)*jpWidth
  rod((yard,head,z-.046),(yard,head,z+.046),.162,tar,0,6,j=1)
  if not far:
   rod((yard,head,z-.017),(yard,head,z+.017),.166,0xe1b25e,0,6,j=1)
   rod((yard,head+.012,z),(yard,jpTop-.067,z),.039,hemp,3,4,j=1)
 start(f'{jpCode}c • Stitched vertical panels, leeches and gathered foot')
 n,layers=(jpPanels,11) if far else (3*jpPanels,23)
 for r in range(layers):
  for i in range(n):
   uv=[((i+u)/n,(r+v)/layers)for u,v in [(0,0),(1,0),(1,1),(0,1)]]
   quad([cloth(*k)for k in uv],cream,5,1,uv)
 # The foot is a separate surface with continuous dye coordinates.
 for q,uv in roll_faces(lambda u,v:cloth(u,1.),n,False,far):
  quad(q,cream,5,1,uv)
 if not far:
  for u in (0.,1.):
   for j in range(layers):
    uv=((u,j/layers),(u,(j+1)/layers))
    rod(cloth(*uv[0]),cloth(*uv[1]),.040,hemp,14,4,j=1,uv=uv)
 start(f'{jpCode}d • Braces, hoists and running sheets')
 for index,end in enumerate(jpBindings):
  # The fore pair bears on the lower clews, the after pair trims the yard.
  corner=cloth(index%2,1. if index<2 else 0.)
  line(corner,end,.043,hemp,3 if far else 10,4,index)
 for s in (-1,1):
  line((yard,head,.29*s),(x+.07,21.37+lift,.192*s),.042,tar,3 if far else 8,4,4)
 start(f'{jpCode}e • Stern nobori and masthead streamer')
 for selected,top,width,height,material in ((False,jpNobori,2.1,6.1,8),(True,jpStreamer,5.60,1.01,7)):
  xx,h,zz=top
  foot=21.64+lift if selected else jpFlagStep
  rod((xx,foot,zz),(xx,h+.269,zz),.103,elm,0,8,.071,cap=True)
  rod((xx,h+.269,zz),(xx,h+.551,zz),.105,brass,2,8,.021,cap=True)
  if not selected:
   rod((xx+.19,h+.17,0),(xx-width-.35,h+.17,0),.056,woodDark,0,6,cap=True)
   # Sleeves on pole and top batten. The exposed cloth keeps a fixed gap.
   for x0 in (.34,1.04,1.75,2.14):
    box((xx-x0,h+.152,0),(.145,.162,.11),cinnabar)
   for j in range(7):
    y=h-height*(j+.36)/7
    rod((xx,y-.063,0),(xx,y+.063,0),.123,cinnabar,0,6)
  else:
   for y in [h,h-height]:
    rod((xx,y-.037,0),(xx,y+.037,0),.102,cinnabar,0,6)
  n,m=((13,4) if selected else (6,11))if far else ((25,6)if selected else (10,20))
  for i in range(n):
   for j in range(m):
    uv=[((i+u)/n,(j+v)/m) for u,v in ((0,0),(1,0),(1,1),(0,1))]
    quad([(xx-.21-width*u,h-height*v,0)for u,v in uv],cream,material,8,uv)
