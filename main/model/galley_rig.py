"""21 · A single compound lateen yard, moving parrel and two clear hoists.
Loaded in the galley.py loft. Keep the same three corners in both meshes.
"""
galley_mast=2.45
galley_corners=[(12.55,4.25,.76),(-10.65,23.50,.76),(-10.80,4.65,.76)]
with (root/'galley_corners.inc').open('w') as _corners:
 print('constant float galleyMast=%g;'%galley_mast,file=_corners)
 print('constant float3 galleyPins[]={'+','.join('float3(%g,%g,%g)'%r for r in galley_corners)+'};',file=_corners)

def rigging():
 x=galley_mast
 a,b,c=galley_corners
 k=(a[0]-x)/(a[0]-b[0])
 pivot=lerp(a,b,k)
 start('21a • mast and hoists')
 base=1.10
 h=16.04
 for j in range(6):
  v=(h-base)/6
  rod((x,base+j*v,0),(x,base+(j+1)*v,0),.23-.015*j,wood,0,10,.215-.015*j,cap=j==5)
 for y,r in [(1.14,.32),(1.58,.278),(2.15,.256),(14.58,.196),(15.26,.188)]:
  rod((x,y-.072,0),(x,y+.072,0),r,tar,0,8)
 for y,r in [(14.52,.21),(15.36,.198)]:
  rod((x,y-.031,0),(x,y+.031,0),r,gold,13,8)
 # Narrow shrouds to the centre gangway leave the full arc of the oars free.
 for dx in (-.58,.58):
  r=(x+dx,1.10,-.33)
  end=(x,14.52,-.13)
  line(r,end,.039,tar)
  if not far:
   rod(lerp(r,end,.02),lerp(r,end,.042),.084,oak,0,6,cap=True)
   line((x+dx*.87,1.10,-.27),end,.021,hemp)
   for i in range(9):
    anchor=lerp(r,end,.063+i*.037)
    line(anchor,(x,anchor[1],-.26),.019,chestnut)
 # The masthead staff must clear the diagonal peak lift in any wind.
 for xx,foot,top,main in [(x,15.9,21.94,True),(-16.85,1.60,7.64,False)]:
  rod((xx,foot,0),(xx,top+.105,0),.12,wood,0,8,.069,cap=True)
  for y in [top,top-(1.68 if main else 1.16)]:
   rod((xx,y-.049,0),(xx,y+.048,0),.109,brass,13,8)
  rod((xx,top+.11,0),(xx,top+.366,0),.111,gold,13,8,.016,cap=True)
  flag((xx,top,0),main)
 start('21b • travelling collar and spliced antenna')
 j=1
 # The mast collar translates vertically, independently of yard inclination.
 y=pivot[1]
 for dy,w,r,col in [(0,.48,.281,oak),(-.176,.071,.307,brass),(.176,.071,.307,brass)]:
  rod((x,y+dy-w/2,0),(x,y+dy+w/2,0),r,col,2 if col==brass else 0,9,j=j,uv=((0,-5),(0,-5)))
 rod((x,y,0),pivot,.146,tar,0,6,j=j)
 # Lower and upper halves overlap at the sling. Bind the splice separately.
 for l,r,thick,taper,dz,col in [(-.023,.57,.155,.128,-.074,oak),(.31,1.028,.146,.075,.088,chestnut)]:
  p=add(lerp(a,b,l),(0,.006,dz));q=add(lerp(a,b,r),(0,.006,dz))
  rod(p,q,thick,col,0,9,taper,j=j,cap=True)
  if not far:
   for t in [.023,.11,.23,.37,.56,.74,.82,.94]:
    u=thick*(1-t)+taper*t+.019
    rod(lerp(p,q,t),lerp(p,q,t+.006),u,hemp,0,6,j=j)
 for t in [.328,.383,.498,.551]:
  rod(lerp(a,b,t),lerp(a,b,t+.006),.242,tar,0,7,j=j)
  if not far:rod(lerp(a,b,t+.002),lerp(a,b,t+.004),.247,brass,2,7,j=j)
 start('21c • Mediterranean lateen')
 n,m=(18,13) if far else (42,30)
 def patch(u,v):return lerp(lerp(a,b,u),c,v)
 for q,uv in roll_faces(patch,n,True,far):quad(q,cream,5,j,uv)
 for l in range(m):
  for i in range(n):
   uv=[((i+di)/n,(l+dl)/m)for di,dl in [(0,0),(1,0),(1,1),(0,1)]]
   q=[patch(*t)for t in uv]
   if l==m-1:tri(q[:3],cream,5,j,uv[:3])
   else:quad(q,cream,5,j,uv)
 if not far:
  for u in [0,1]:
   for i in range(m):
    uv=((u,i/m),(u,(i+1)/m))
    rod(patch(*uv[0]),patch(*uv[1]),.050,hemp,14,4,j=j,uv=uv)
 start('21d • halyard, tack and working sheet')
 for xx in (11.67,-11.67):
  rod((xx,1.60,1.4),(xx,2.62,1.4),.099,oak,0,7,cap=True)
  rod((xx,2.45,1.4),(xx,2.555,1.4),.128,brass,2,7,cap=True)
 for i,(corner,end) in enumerate(zip([a,b,c,pivot],[(11.67,2.55,1.40),(x,14.64,0),(-11.67,2.55,1.4),(x,15.23,0)])):
  line(corner,end,.045,tar if i==1 else hemp,3 if far else 8,4,i)
