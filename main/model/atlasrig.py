"""Masts and running gear for the open-water catalogue. Executed by caravel.py.
Joint 1..3 is a yard, 4..6 its running lines. In uv.y each multiple of
eight selects a separate drop on that mast. The remainder encodes its
cloth coordinate (roll if negative), or a corner index on a running line.
"""
from atlas_stations import station as rigStation,sheets as rigSheets
def rigging():
 spec=rigStation(variant)
 groups=rigSheets(variant)
 dark=0x3e2b24;twine=0xb69058;elm=0x90603d;leather=0x603d23
 arab=variant in ('dhow','sambuk')
 old=variant in ('fluyt','pinas','cog')
 canvas=(0xe9cb90 if arab else 0xf2e1bc if variant!='cog' else 0xd4b576)
 # The spar is seated on the fore step with its heel inside the bulwark.
 # The jib and the heel support use exactly the same outer end.
 if iberian:spritIB()
 elif variant=='frigate':sprit14()
 elif variant=='line':royal_sprit(groups)
 elif not arab and variant!='cog':
  start('Bowsprit • heel, gammoning and martingale')
  x=16.75
  lo=(x,level(x)+2.68,0.)
  n=23.8 if variant in ('sloop','ketch','brigantine','ship','barquentine','schooner') else (22.9 if variant!='xebec' else 23.6)
  hi=(n,level(18)+3.8,0)
  if groups[0][3]:
   hi=groups[0][3][1][:3]
   hi=(hi[0],hi[1]-.60,0)
   rod(hi,(hi[0],hi[1]-.092,0),.056,leather,0,5)
  rod(lo,hi,.188,elm,0,7,.082,cap=True)
  for t in (.035,.13,.245,.76,.93,.978):
   rod(lerp(lo,hi,t),lerp(lo,hi,t+.018),.198-.101*t,leather if t<.4 else twine,0,6)
  for s in (-1,1):
   if variant!="xebec":rod((16.6,level(16.6),.69*s),lo,.079,dark)
   line((16.95,level(16.95)+.53,.80*s),lerp(lo,hi,.87),.037,hemp)
  rod(lerp(lo,hi,.91),hi,.098,elm,0,6,.08)
  rod(hi,lerp(lo,hi,1.12),.075,elm,0,6,.042,cap=True)
 if variant in ('line','frigate','light','galleon'):rosette()
 for j,panels in enumerate(groups):
  m=j+1; heel=spec['x'][j]; top=spec['top'][j]; rake=spec['rake'][j]; typ=spec['mode'][j]
  deck=level(heel)
  def axis(y,z=0.):return (heel+rake*(y-deck),y,z)
  start('Standing gear '+str(j))
  radius=.295 if j==1 and len(groups)==3 or len(groups)==1 else .241
  if arab:radius*=.91
  low=panels[0]
  crossAt=low[0][1]+.3
  if typ=='L':
   a,b=low[:2];ax=a[0]-axis(a[1])[0]; bx=b[0]-axis(b[1])[0]
   crossAt=lerp(a,b,ax/(ax-bx))[1]
  shoulder=top-4.55
  rod(axis(deck),axis(shoulder),radius,elm,0,9,.153,cap=True)
  rod(axis(shoulder-.07),axis(top+.13),.152,elm,0,7,.062,cap=True)
  for dx in [-.34,.34]:
   box(add(axis(deck+.461),(dx,0,0)),(.164,.926,.57),dark)
  for y in [deck+.36,deck+.89,deck+1.51,crossAt+.22,shoulder,top-1.21,top]:
   thick=radius+(.153-radius)*(y-deck)/(shoulder-deck)
   rod(axis(y-.052),axis(y+.052),thick+.028,dark if y<shoulder else twine,0,6)
  rod(axis(top+.105),axis(top+.311),.117,0xe5b661,2,7,.033,cap=True)
  if typ=='Q' and not (variant=='brigantine' and j==0):
   # A backing cross-tree and modest open fighting top. Keep its front
   # face abaft the moving cloth, even at full brace.
   h=crossAt+.49
   r=1.16 if variant in ('line','pinas','cog') else .76
   c=add(axis(h),(-.49,0,0))
   box(c,(.99,.135,1.52*r),dark)
   for s in (-1,1):
    rod(axis(h-1.14),add(c,(-.32,-.05,.67*r*s)),.062,dark)
    if not far:
     box(add(c,(0,.124,r*.705*s)),(.94,.14,.093),elm)
  # Standing rig. A square yard has its shrouds led aft to the channels.
  # Gaff shrouds are forward of the luff, lateen shrouds to port.
  if variant in ('line','frigate','light','galleon'):royal_mast(j,axis,crossAt,top,deck,heel)
  for s in ([-1] if typ=='L' else [-1,1]):
   x=heel
   sideway=s*max(.71,deckHalf(x)-.161)
   h=level(x)+.91
   end=(x,h,sideway)
   rod((x,h-.97,sideway),end,.112,dark,0,6,cap=True)
   rod(add(end,(0,-.13,0)),end,.134,twine,0,6)
   if variant in ('line','frigate','light','galleon'):pass
   elif typ=='Q':
    # Short lower ratlines terminate at the spreader below the foot.
    # A vertical continuation on the lee of the mast stays clear above.
    ly=low[2][1]-.55
    short=add(axis(ly),(-.315,0,s*.33))
    line(short,add(axis(crossAt),(-.215,0,s*.145)),.048,hemp,2)
    line(end,short,.055,hemp,2)
    if not far:
     dx=.98
     x2=x-dx
     b=(x2,level(x2)+.63,s*(deckHalf(x2)-.131))
     if b[1]<ly-.3:
      line(b,short,.051,hemp)
      rod(add(b,(0,-.71,0)),b,.094,dark)
      for k in range(1,6):
       t=k/7
       rod(lerp(b,short,t),lerp(end,short,t),.027,hemp,3,3)
   else:
    attach=axis(crossAt+.24,s*.184)
    if typ=='G':
     bend=add(axis(low[2][1]-.43),(.48,0,s*.31))
     line(end,bend,.05,hemp,2)
     line(bend,add(attach,(.43,0,0)),.046,hemp,2)
     rod(attach,add(attach,(.43,0,0)),.067,leather,0,4)
    else:line(end,attach,.046,hemp,3)
    if not far and typ=='L':
     dx=.39 if typ=='L' else .77
     line((x+dx,level(x+dx)+.73,s*(deckHalf(x+dx)-.142)),attach,.036,hemp,2)
   rod((x,h+.025,sideway-.14),(x,h+.025,sideway+.14),.122,leather,0,7,cap=True)
  # A free-turning tapered streamer high enough for slack-wind droop.
  if variant not in ('line','frigate','light','galleon'):start('Truck pennant '+str(j))
  span=4.14 if len(groups)==1 else (3.88 if j==1 else 3.12)
  tall=1.66 if len(groups)==1 else (1.45 if j==1 else 1.21)
  if variant in ('line','frigate','light','galleon'):
   span=(4.95,6.54,4.15)[j];tall=(1.78,2.30,1.61)[j]
   staff=top+3.76
   rod(axis(top+.03),axis(staff+.12),.089,elm,0,7,.064,cap=True)
   rod(axis(staff),axis(staff+.23),.135,twine,13,7,.07,cap=True)
   start('Truck pennant '+str(j))
  n=8 if far else 17
  for i in range(n):
   for k in range(4):
    uv=[((i+a)/n,(k+b)*.25) for a,b in ((0,0),(1,0),(1,1),(0,1))]
    quad([add(axis(staff if variant in ("line","frigate","light","galleon") else top),(-span*u,-tall*v,0))for u,v in uv],0xcb3320,7 if not j else 8,8,uv)
  for k,panel in enumerate(panels):
   if panel is None:continue
   a,b,c,d=(point[:3] for point in panel)
   mode=panel[3][3]
   code=k*8
   main=k in (0,4)
   # Cloth below the bolt, or over the boom. A second strip covers the
   # outside turn of the roll as the amount paid out changes.
   start(('Course ' if main else 'Upper ')+str(j)+'.'+str(k))
   cols=(10 if far else 24) if main else (7 if far else 16)
   rows=(9 if far else 20) if main else (6 if far else 12)
   def local(u,v):return lerp(lerp(a,b,u),lerp(c,d,u),v)
   shade=tint(canvas,1. if main else .955 if k==3 else 1.039)
   def dye(st):return [(u,v+code)for u,v in st]
   for i in range(cols):
    for h in range(rows):
     uv=[((i+q)/cols,(h+w)/rows)for q,w in ((0,0),(1,0),(1,1),(0,1))]
     quad([local(*t)for t in uv],shade,5,m,dye(uv))
   for q,uv in roll_faces(lambda u,v:local(u,float(mode==2)),cols,False,far):
    quad(q,shade,5,m,dye(uv))
   for u in (0.,1.):
    for h in range(rows):
     uv=[(u,(h+i)/rows)for i in (0,1)]
     rod(local(*uv[0]),local(*uv[1]),.03 if main else .024,twine,14,3,j=m,uv=dye(uv))
   def spar(p,q,r,y):
    def portion(l,h,w,tone):
     # Keep the UV code on moving caps too. Default rod caps have
     # ordinary 0..1 UVs and would be attached to the wrong hoist.
     a0,b0=lerp(p,q,l),lerp(p,q,h)
     rod(a0,b0,w,tone,0,7,w*.91,j=m,uv=((l,y+code),(h,y+code)))
     if l<0.:
      tangent=norm(sub(b0,a0))
      one=norm(cross(tangent,Z if abs(tangent[2])<.85 else X))
      two=cross(tangent,one)
      faces=4 if far else 7
      for z0,z1,c0 in [(a0,w,l),(b0,w*.91,h)]:
       def capAt(i):
        angle=2*pi*i/faces
        return add(z0,add(mul(one,z1*cos(angle)),mul(two,z1*sin(angle))))
       for i in range(faces):
        tri([z0,capAt(i),capAt(i+1)],tone,0,m,[(c0,y+code)]*3)
    portion(-.026,1.026,r,elm if main else 0x684030)
    if far:return
    for t in [0.,.226,.446,.667,.866,1.]:
     portion(t-.009,t+.009,r*1.095,dark)
     if main:portion(t-.003,t+.003,r*1.16,twine)
   if mode in (0,1):
    spar(a,b,.142 if main else .106,0.)
    if mode==1 and main:
     # Overlapping lengths of timber are lashed to form the antenna.
     rod(add(lerp(a,b,.32),(0,0,.15)),add(lerp(a,b,.71),(0,0,.15)),.115,dark,0,6,.09,j=m,uv=((.32,code),(.71,code)))
   if mode==2 and main:
    spar(a,b,.137,0.);spar(c,d,.144,1.)
   if k==6:
    if j==0:
     # Pendant from the projecting jib boom to the independent square yard.
     sx=23.85 if iberian else 26.65
     rod((sx-.65,a[1]+.26,0),(sx,a[1],0),.11,oak,0,6)
     rod((sx,a[1]+.084,0),(sx,a[1]+(.65 if iberian else .44),0),.135,tarred,0,9,cap=True)
    else:
     if iberian:
      rod((-17.2,aftBase,0),(-20.91,12.85,0),.085,oak,0,6,.06,cap=True)
      line((-20.91,12.85,0),(-18.41,aftBase+.97,0),.041,tarred,2)
     rod((-20.91,12.74,0),(-20.91,19.24,0),.084,elm,0,7,.052,cap=True)
     rod((-20.91,19.17,0),(-20.91,19.42,0),.117,leaf,13,6,.061,cap=True)
     line(axis(top-.55),(-20.91,19.1,0),.041,tarred,2)
     spar(c,d,.065,1.)
   if mode==3:
    spar(a,b,.039,0.)
    if variant in ('line','frigate','light','galleon') and j:
     line(axis(top+1.62 if j==1 else top-.29),a,.043,tarred,2,m,code)
     line(b,(spec['x'][j-1],b[1]+(3 if j==2 else -2),0),.036,tarred,2,m,code)
    elif variant in ('line','frigate','light','galleon'):
     line(axis(top-(.06 if k==3 else .43)),a,.049,tarred,3,m,code)
     toe=outfit14["boom"][int(k==3)] if variant=="frigate" else (29.35,11.36,0) if k==3 else (24.18,9.99,0)
     if iberian:toe=(*outfitIB["boom"][1],0)
     line(b,toe,.047,tarred,2,m,code)
   # Running tackle shares exact moving corners and fixed belaying points.
   start('Haul '+str(j)+'.'+str(k))
   def sheet(which,end):
    line([a,b,c,d][which],end,.038 if main else .028,hemp,2 if far else 6,m+3,code+which)
   if k==6:
    if j==0:
     for i,s in enumerate((-1,1)):
      sheet(i,(*outfitIB["boom"][1],0) if iberian else (29.35,a[1]+.95,0))
      sheet(i+2,(18,level(18)+.34,s*.24))
    else:
     sheet(0,(-20.91,19.20,0));sheet(2,(-20.91,13.51,0))
     sheet(3,(-20.91,13.4,0))
    continue
   if variant in ('line','frigate','light','galleon') and mode==0:
    for opposite in (0,1):
     sheet(opposite,axis(min(top-.32,a[1]+(4.7 if main else 3.05))))
   if variant in ('line','frigate','light','galleon') and mode==3:
    if j:sheet(2,(heel+.42,deck+.6,-1.21))
    else:sheet(2,(14.38,level(14.38)+.55,(-1 if k==3 else 1)*.54))
   if main:
    if mode==0:
     for s in (-1,1):
      sheet(2 if s<0 else 3,(heel,deck+.91,s*(deckHalf(heel)-.161)))
    elif mode==1:
     sheet(0,(heel+.04,deck+.91,-deckHalf(heel)+.161))
     sheet(3,(heel-.12,deck+.89,deckHalf(heel)-.158))
    elif mode==2:
     sheet(1,add(axis(top-3.38),(-.08,0,0)))
     sheet(3,(heel-.28,deck+1.22,deckHalf(heel)-.267))
   elif mode==0:
    sheet(2,add(axis(c[1]-.446),(-.153,0,-.19)))
    sheet(3,add(axis(d[1]-.446),(-.153,0,.19)))
