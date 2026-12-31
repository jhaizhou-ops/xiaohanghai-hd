"""Per-hull plate courses, seam rhythm, wales and fittings. All dimensions
are in the ship's own loft. The visible working side ends below the frieze."""
# courses, plates per course, wales (bottom, crown, pigment), edge, frame,
# stations of clamps, iron wash
fleetProfiles={
 'light':([-1.55,-.46,.43,1.17,2.05,3.19],18,
  [(.22,.39,0x35251a),(1.72,1.91,0x70281a),(3.10,3.22,0x882e1e)],
  0xc49148,0x73311c,[-14.2,-9.38,-5.59,-1.86,1.86,5.59,9.38,14.2],0x555043),
 'galleon':([-1.78,-.65,.22,1.02,2.19,2.77,4.10],16,
  [(.16,.37,0x352019),(.78,.96,0x56251c),(2.24,2.56,0x731f16),(3.99,4.13,0x57261a)],
  0xd29a49,0x712919,[-14.66,-11.51,-8.34,-5.15,-1.85,1.46,4.67,7.75,11.34,14.7],0x534c43),
 'frigate':([-1.67,-.72,.08,.94,1.93,3.04],15,
  [(.11,.26,0x1a2632),(1.59,1.86,0x112837),(2.986,3.12,0x10263a)],
  0xb58d51,0x192e40,[-14.3,-9.02,-5.39,5.39,9.02,14.3],0x444951),
 'coaster':([-1.04,-.18,.72,1.93],12,
  [(.03,.19,0x372b20),(.54,.69,0x663422),(1.86,1.98,0x315044)],
  0xbd9153,0x2d4036,[-14.8,-11.9,-8.7,-5.6,-4.18,.68,3.96,8.56,10.42,13.61],0x4a4742),
 'junk':([-1.16,-.17,.68,1.91,3.045],13,
  [(.07,.24,0x28231c),(1.46,1.70,0x6e2416),(1.72,1.824,0x1a4942),(2.97,3.09,0x1a443b)],
  0xb58644,0x812f19,[-15.45,-12.72,-10.23,-7.48,-5.64,-1.86,1.86,5.58,9.46,12.41,15.26],0x434740)}
courses,divisions,wales,fillet,frameTint,uprights,wash=fleetProfiles[variant]
armourSpec={'forged':{'courses':courses,'sheets':[[.056,.084,.197],[.187,.215,.352]]}}
def shellArmor():shell29()
def rimArmor():collars29()
def bindFleet(stage,back,D,rail,cramp,P,rivet,side):
 # The frigate and the two Spanish hulls use continuous long wales.
 # Chinese hulls expose the bulkhead rhythm above the turn of the bilge.
 # Raised rails on the outer course break up the highlights at playing distance.
 stiffener={5:(.83,1.01,0x3e2721),6:(.51,.698,0x433126),14:(.77,.985,0x152837),
            27:(.253,.435,0x234138),28:(.68,.917,0x1a403c)}
 a,b,c=stiffener[_code]
 if side is None:
  if stage==2:
   rail(a,b,D-.064,D+.115,c)
   rail(b-.042,b+.021,D+.069,D+.133,fillet if _code!=14 else 0x9a9580,2)
   if _code==28:rail(a-.071,a+.007,D-.035,D+.083,0x81271b)

  for i,(low,high,col) in enumerate(wales):
   major=i==len(wales)-2 or (variant=='junk' and i==1)
   d=D+(.144 if major and stage==2 else .079 if major else .046)
   rail(low,high,back,d,col)
   if i and (major or stage==2 or _code in (5,6)):
    rail(high-.043,high+.016,D+.006,d+.023,fillet,2)
   if major and stage==2:
    rail(low-.068,low+.012,back,d+.019,0x29211c,0)
    if _code in (6,14,28):rail(low-.068,low-.015,d-.04,d+.028,fillet,2)
  return
 if stage==1 and not east:return
 for i,x in enumerate(uprights):
  if stage==1 and i%2:continue
  w=(.073 if _code in (6,28) else .049) * (1.34 if stage==2 else 1.)
  d=D+(.079 if stage==2 else .044)
  if east:
   top=1.84 if _code==27 else 2.96
   cramp(x,w,.24,top,d)
   if _code==28 and stage==2:
    for dir in [-1,1]:
     path([P(x,1.82,d),P(x+dir*.234,2.08,d-.021)],.044,0x33291c,2,5)
  else:
   # Narrow knee plates end below the battery on the low, fine frigate.
   top=1.56 if _code==14 else 1.68 if _code==5 else 2.21
   cramp(x,w,.382,top,d)
   if _code==6:cramp(x,w,2.605,3.971,d)
  if stage==2:
   # Join the strengthening strake at the frame with a pressed saddle.
   # Spanish and escort knees have square heels, the junks use lozenges.
   mid=(a+b)/2
   shape=((-1,0),(0,1),(1,0),(0,-1)) if east else ((-1,-1),(-1,1),(1,1),(1,-1))
   for h0,h1,r,metal in ((.10,.147,1.,0x423831),(.147,.158,.76,fillet)):
    p0=[P(x+u*r*.145,mid+v*r*.176,D+h0)for u,v in shape]
    p1=[P(x+u*r*.145,mid+v*r*.176,D+h1)for u,v in shape]
    quad(p1,metal,2)
    for j in range(4):quad([p0[j-1],p0[j],p1[j],p1[j-1]],metal,2)
   rivet(x,mid,D+.164,.057)
  if stage==2 and _code in (5,6,28):
   h={5:1.80,6:2.401,28:1.563}[_code]
   for dx in (-.146,.146):rivet(x+dx,h,D+.155,.047)
