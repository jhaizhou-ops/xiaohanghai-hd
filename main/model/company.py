"""Crew mesh in joint space. Store bone ID in the fractional portion of
the actor index and a quantized octahedral smooth normal in UV.y."""
def normal_code(n):
 x,y,z=mul(n,1/max(1e-8,sum(abs(v)for v in n)))
 if z<0:x,y=(1-abs(y))*(-1 if x<0 else 1),(1-abs(x))*(-1 if y<0 else 1)
 return round((x+1)*511.5)+1024*round((y+1)*511.5)
def panel(points,ns,color,material):
 joint=14 if limb in (2,4,6) else 15 if limb in (3,5,7) else 13
 code=(joint<<28)|(material<<24)|color
 for j in (0,1,2,2,3,0):
  batch.extend(pack.pack(*points[j],code,actor+limb/32,normal_code(ns[j])))
def form(rows,color,m=0,n=10,pleat=0,arc=(0,2*pi)):
 # Rings in the bone's x-z plane, taper, optional offsets, asymmetric gathers.
 cloud=[]
 for j,row in enumerate(rows):
  h,rx,rz,x,z=(*row,*([0]*(5-len(row))))
  ring=[]
  for k in range(n+1):
   a=arc[0]+(arc[1]-arc[0])*k/n
   r=1+pleat*(sin(5*a+j*.31)+.47*cos(3*a-j*.67))
   ring.append((x+rx*cos(a)*r,h,z+rz*sin(a)*r))
  cloud.append(ring)
 def vert(j,k):
  r=cloud[j]
  tangent=sub(r[(k+1)%n],r[(k-1)%n])
  if arc!=(0,2*pi):tangent=sub(r[min(n,k+1)],r[max(0,k-1)])
  delta=sub(cloud[min(len(rows)-1,j+1)][k],cloud[max(0,j-1)][k])
  return unit(cross(delta,tangent))
 normals=[[vert(j,k) for k in range(n+1)] for j in range(len(rows))]
 for j in range(len(rows)-1):
  for k in range(n):
   ids=[(j,k),(j+1,k),(j+1,k+1),(j,k+1)]
   panel([cloud[a][b] for a,b in ids],[normals[a][b] for a,b in ids],color,m)
def bead(o,r,c,m=0,n=7,b=5):
 x,y,z=o;u,v,w=r
 form([(y-v*cos(j*pi/b),max(.0001,u*sin(j*pi/b)),max(.0001,w*sin(j*pi/b)),x,z)for j in range(b+1)],c,m,n)
def strip(a,b,r,c,m=0,n=6,R=None):
 axis=unit(sub(b,a));u=unit(cross(axis,Z if abs(axis[2])<.88 else X));v=cross(axis,u)
 if R is None:R=r
 def rim(j):return add(mul(u,cos(2*pi*j/n)),mul(v,sin(2*pi*j/n)))
 for j in range(n):
  h,k=rim(j),rim(j+1)
  panel([add(a,mul(h,r)),add(a,mul(k,r)),add(b,mul(k,R)),add(b,mul(h,R))],[h,k,k,h],c,m)
def ring(o,u,v,r,c,m=3,n=16):
 def rim(j,k):
  t,b=j*2*pi/n,k*2*pi/8
  q=add(mul(u,cos(t)),mul(v,sin(t)))
  d=add(mul(unit(q),cos(b)),mul(X,sin(b)))
  return add(add(o,q),mul(d,r)),d
 for j in range(n):
  for k in range(8):
   p,normals=zip(*[rim(a,b)for a,b in [(j,k),(j+1,k),(j+1,k+1),(j,k+1)]])
   panel(p,normals,c,m)
def badge(q,color):
 N=unit(cross(sub(q[1],q[0]),sub(q[2],q[1])))
 panel(q,[N]*4,color,0)
def sailor(i):
 global actor,limb
 actor=i
 captain=i in (0,1,6)
 skin=[0xb77349,0xd8996d,0xc98256,0x995936,0xd99664,0x935633,0xc78756,0xcc8757][i]
 hair=[0x35241c,0x573522,0x493123,0x261c18,0x7b4b2b,0x261b15,0x52321b,0x372620][i]
 vest=[0x1c4055,0x773427,0x945134,0x274e62,0x69512c,0x843423,0x235047,0x71382a][i]
 shirt=[0xddc8a1,0xf1e0c1,0xe2cfaa,0xc1c4b0,0xf5d9a5,0xb8b59a,0xede0bd,0xe4cb9e][i]
 pants=[0x3e3840,0x534130,0x354052,0x735336,0x435345,0x3b322a,0x372c26,0x5e4132][i]
 scarf=[0x9d3120,0x294661,0x26455f,0xae3621,0x713729,0xb9954e,0xa12c1d,0x224955][i]
 cuff=0xdbb46e if captain else shirt
 boot=0x412c21;leather=0x59351e;char=0x261c18
 if distant:return silhouette(i,skin,shirt,vest,pants,scarf)
 if sailing:return underway(i,captain,skin,hair,vest,shirt,pants,scarf,boot)
 limb=0
 # Gathering at the waist, a lace opening, split waistcoat and rolled collar.
 form([(-.118,.136,.175),(-.074,.147,.187),(.036,.135,.175)],pants,0,12)
 has_coat=i not in (2,5,7)
 width=.85 if has_coat else 1.
 form([(.025,.126,.15*width),(.089,.131,.156*width),(.138,.132,.166*width),
       (.189,.123,.16*width),(.33,.135,.174*width),(.407,.137,.184*width),(.461,.092,.177*width),
       (.496,.061,.078),(.51,.043,.054)],shirt,0,14,.026)
 if i not in (2,5,7):
  form([(-.124,.172,.213),(-.045,.178,.223),(.16,.154,.19),(.32,.157,.208),(.422,.167,.226),(.47,.131,.214),(.505,.09,.134)],vest,0,16,.017,(.36,2*pi-.36))
  for s in [-1,1]:
   strip((.148,.16,.067*s),(.159,.405,.08*s),.012,cuff,0)
   strip((.159,.405,.08*s),(.077,.497,.102*s),.012,cuff)
  for s in (-1,1):
   strip((-.13,.15,.08*s),(-.14,.407,.102*s),.005,tint(vest,.71),0,4)
  for y in (.235,.301,.369):bead((.149,y,.089),(.013,.014,.014),brass,3,5,3)
 else:
  for s in [-1,1]:
   strip((.143,.329,.005),(.105,.484,.064*s),.009,leather,2)
   for j in range(3):
    h=.362+j*.031
    strip((.138-.009*j,h,s*(.016+.012*j)),(.131-.009*j,h+.023,-s*(.02+.012*j)),.004,leather,2,4)
 form([(.044,.179,.22),(.08,.186,.221),(.139,.169,.203)],scarf,0,14,.03)
 form([(.018,.187,.223),(.071,.19,.226)],boot,2,14)
 bead((.19,.047,0),(.016,.032,.044),brass,3)
 bead((.205,.048,0),(.01,.017,.028),char,2)
 bead((-.011,.006,.19),(.081,.092,.043),leather,2)
 strip((-.085,.08,-.165),(-.19,-.20,-.23),.032,boot,2)
 strip((-.085,.08,-.165),(-.052,.172,-.148),.023,brass,3)
 form([(.453,.09,.097),(.499,.10,.10),(.533,.075,.078)],scarf,0,12)
 strip((.061,.5,.034),(.158,.359,.024),.033,scarf,0,6,.008)
 form([(.492,.063,.066),(.6,.069,.069)],skin,1)
 # Custom head silhouette. Eyes under brows, bridge, ears, hair and beard.
 limb=1
 form([(.003,.037,.037,.045),(.025,.084,.061,.025),(.061,.097,.081,.019),(.106,.108,.091,.008),(.161,.108,.093,0),(.212,.092,.082,-.008),(.243,.046,.044,-.009)],skin,1,14)
 for s in [-1,1]:
  bead((-.013,.094,.088*s),(.024,.037,.017),skin,1)
  bead((.104,.122,.043*s),(.008,.010,.019),0xedceab,7,8,5)
  bead((.110,.122,.041*s),(.008,.008,.009),0x291b14,6,8,5)
  bead((.117,.125,.039*s),(.0024,.0024,.0024),0xffedd1,6,5,3)
  strip((.111,.142,.019*s),(.101,.149,.047*s),.0064,hair,8)
  strip((.101,.149,.047*s),(.078,.138,.077*s),.0064,hair,8,5,.003)
  strip((.106,.133,.023*s),(.092,.128,.062*s),.0038,tint(skin,.50),7)
  bead((-.016,.09,.098*s),(.016,.019,.008),tint(skin,.72),1,6,4)
  if i in (1,3,7):ring((-.014,.053,.098*s),(.014,0,0),(0,.020,0),.0034,brass,3,9)
  bead((-.066,.063,.067*s),(.041,.066,.031),hair,4)
 bead((.118,.098,0),(.021,.028,.016),tint(skin,.92),1)
 strip((.118,.058,-.030),(.119,.056,.028),.0048,0x682f23,9)
 bead((.113,.05,0),(.006,.005,.024),tint(skin,.79),1)
 for s in [-1,1]:
  for k in range(3):
   u=-.029-.023*k
   strip((u,.157,.1*s),(u+.005,.057+.015*k,.096*s),.018,tint(hair,1.09+.09*k),4,5,.009)
 form([(-.013,.088,.09,-.012),(.045,.112,.104,-.014),(.158,.12,.101,-.01),(.206,.104,.09,-.007)],hair,4,10,.04,(1.28,5.0))
 if i in (0,1,3,4,6):
  form([(-.027,.041,.039,.069),(.007,.079,.065,.04),(.054,.097,.081,.024),(.085,.099,.088,.012)],hair,4,10,.05,(.24,2*pi-.24))
  for s in [-1,1]:strip((.125,.073,0),(.099,.054,.052*s),.014,hair,4,6,.006)
 if captain:
  form([(.171,.173,.172),(.179,.193,.194),(.191,.177,.182),(.192,.123,.12),(.256,.114,.105),(.278,.081,.073),(.282,.001,.001)],0x302b27,2,16)
  form([(.194,.128,.124),(.222,.125,.118)],scarf,0,14)
  form([(.221,.126,.12),(.228,.123,.117)],brass,3,14)
  for s in [-1,1]:
   strip((.08,.205,.092*s),(-.008,.205,.125*s),.005,gold,3,5)
  if i==1:
   strip((.008,.193,-.11),(-.138,.365,-.154),.019,0xf4d6a8,0,6,.008)
   bead((.022,.219,-.112),(.033,.034,.015),gold,3)
 else:
  form([(.149,.113,.108),(.179,.125,.121),(.21,.113,.108),(.26,.092,.079,-.028),(.269,.008,.008,-.043)],scarf,0,12,.043)
  bead((-.105,.161,-.034),(.047,.052,.042),scarf)
  for s in [-1,1]:strip((-.113,.161,-.04),(-.239+.036*s,.051,.049*s),.031,scarf,10,6,.015)
  form([(.162,.119,.118),(.178,.127,.122)],tint(scarf,1.31),0,12,.022)
 if i==7:
  limb=19
  for x,length,r,c in [(.117,.17,.029,brass),(.287,.23,.041,leather),(.504,.14,.057,brass),(.64,.022,.064,tar)]:
   strip((x,.119,-.037),(x+length,.119,-.037),r,c,3,10)
  bead((.658,.119,-.037),(.008,.049,.049),0x163d49,3)
 for k in range(2):
  s=2*k-1
  limb=2+k
  form([(-.16,.031,.033),(.0,.101,.094),(.25,.093,.087),(.49,.085,.082),(.60,.091,.088),(.72,.074,.075),(.97,.069,.07),(1.1,.039,.04)],vest if captain else shirt,0,10,.042)
  form([(.80,.082,.081),(.94,.085,.083)],cuff,0,10)
  form([(.809,.085,.084),(.839,.086,.085)],tint(cuff,.61),0,10)
  form([(.61,.084,.084),(.638,.088,.088),(.686,.082,.079)],vest if captain else shirt,0,10,.025)
  bead((0,1.,0),(.076,.232,.078),shirt,0,9,6)
  form([(.51,.088,.086),(.536,.094,.089),(.57,.085,.082)],tint(vest if captain else shirt,.86),0,9,.03)
  limb=4+k
  form([(-.12,.058,.058),(.12,.068,.065),(.35,.062,.058),(.84,.041,.04),(1.02,.038,.035)],skin,1,9)
  form([(-.09,.08,.08),(.15,.084,.08),(.205,.069,.067)],shirt,0,10,.032)
  form([(.8,.048,.047),(.9,.047,.047)],leather,2,8)
  limb=6+k
  # Palm behind the grasp axis. Four separate curved fingers and thumb.
  grip=.053 if i==0 else ((.067 if k==0 else .050) if i==6 else (.042 if k==0 else .05) if i==7 else .027)
  bead((-grip*.59-.014,0.,0.),(.025,.039,.036),skin,1,7,4)
  bead((-grip-.011,0,0),(.029,.055,.043),skin,1,8)
  for d in range(4):
   v=.031-d*.021
   radius=grip+.009-d*.001
   def digit(phi):return (radius*cos(phi),v,s*radius*sin(phi))
   angles=(2.45,1.81,1.12,.46,-.18+.11*d)
   for u,w in zip(angles,angles[1:]):
    strip(digit(u),digit(w),.011,tint(skin,1.02-.042*d),1,5)
   bead(digit(angles[-1]),(.011,.010,.011),skin,1,5,3)
  strip((-grip-.011,.017,-.02*s),(-.011,.046,-s*(grip+.008)),.019,skin,1,7,.016)
  strip((-.011,.046,-s*(grip+.008)),(.018,.039,-s*(grip+.008)),.016,skin,1,7,.011)
  bead((-.008,.045,-s*grip),(.017,.015,.015),skin,1,6,4)
  limb=8+k
  form([(-.16,.087,.082),(.12,.12,.111),(.49,.125,.109),(.75,.109,.108),(.91,.083,.081),(1.06,.07,.068)],pants,0,10,.041)
  form([(.88,.094,.094),(1.02,.093,.093)],tint(pants,.70),0,10)
  bead((0,1.,0),(.078,.174,.076),pants,0,9)
  limb=10+k
  form([(-.08,.063,.061),(.20,.073,.068),(.54,.061,.058),(.88,.044,.048),(1,.047,.048)],0xb89873,0,10)
  form([(-.132,.095,.095),(.015,.089,.092),(.092,.085,.084),(.114,.062,.056)],tint(pants,.82),0,10)
  top=.31 if captain else .64
  form([(top,.091,.082),(top+.09,.089,.083),(.86,.063,.061),(1.12,.066,.065)],boot,2,10,.024)
  form([(top-.04,.102,.091),(top+.06,.101,.088)],leather,2,10)
  limb=12+k
  form([(-.11,.147,.077,.064),(-.084,.151,.081,.065),(-.055,.142,.071,.064),(-.012,.091,.062,.014),(.064,.066,.061)],boot,2,10)
  form([(-.111,.15,.079,.064),(-.084,.153,.081,.065)],char,2,10)
 if i in (2,3,4,5):
  for limb in [14,15,16]:
   form([(0,.019,.019),(1,.019,.019)],0xbb935a,5,7)
 if i==0:
  limb = 17
  # Pivoted whipstaff through the steering deck, with a short grip.
  strip((0,-.18,0),(0,1.64,0),.057,oak,2,6,.052)
  strip((0,1.06,0),(0,1.55,0),.066,0x59351e,2,6)
  for y in [1.04,1.56]:strip((0,y,0),(0,y+.048,0),.073,brass,3,6)
 if i==1:
  limb=18
  for d in [-.14,-.07,.07,.14]:
   strip((-.09,.012,d),(.09,.087,d-.045),.003,0x754e27)
  ringmark=[(.056*cos(a*.39),.052+.023*cos(a*.39),.056*sin(a*.39)) for a in range(17)]
  for a,b in zip(ringmark,ringmark[1:]):strip(a,b,.003,0x8a4b22)
  badge([(-.112,0,-.23),(.12,.094,-.23),(.12,.094,.23),(-.112,0,.23)],0xead7a3)
  for d in [-.112,.11]:strip((d,.05+d*.41,-.246),(d,.05+d*.41,.246),.018,oak,2)
def hands():
 if far:return
 group('11 Watch on deck')
 # A prefix of this one draw covers the available duty stations.
 counts=[0]
 for i in [0,6,2,4,3,5,7,1]:
  sailor(i)
  counts.append(len(batch)//24)
 watch_counts.append(counts)

# Shared palette and the very same joint IDs as the inspection rig.
# Spend triangles on hat, cuffs and boots, merge the subpixel features.
def underway(i,captain,skin,hair,vest,shirt,pants,scarf,boot):
 global limb
 limb=0
 coat=i not in (2,5,7)
 form([(-.12,.151,.19),(.092,.144,.182),(.356,.16,.201),(.436,.148,.215),(.518,.073,.074)],vest if coat else shirt,0,9)
 if coat:
  badge([(.161,.159,-.034),(.161,.159,.034),(.152,.424,.067),(.152,.424,-.067)],shirt)
 form([(.013,.16,.2),(.104,.161,.203)],scarf,0,8)
 form([(.452,.093,.11),(.516,.084,.082),(.585,.068,.065)],scarf,0,7)
 limb=1
 form([(-.01,.055,.053,.03),(.079,.119,.089,.01),(.186,.112,.097),(.237,.07,.067)],skin,1,9)
 form([(-.022,.095,.084,-.009),(.11,.115,.107),(.2,.114,.105)],hair,4,8,0,(1.13,5.15))
 if captain:
  form([(.169,.18,.177),(.191,.186,.19),(.194,.125,.116),(.274,.107,.101),(.28,.001,.001)],0x302b27,2,10)
  form([(.194,.131,.123),(.223,.13,.12)],scarf,0,10)
 else:
  form([(.131,.113,.109),(.187,.13,.119),(.251,.103,.087,-.026),(.27,.001,.001,-.03)],scarf,0,9)
  strip((-.1,.166,-.03),(-.22,.047,.045),.037,scarf,10,5,.018)
 if i==7:
  limb=19
  strip((.117,.119,-.037),(.66,.119,-.037),.029,brass,3,7,.063)
  bead((.66,.119,-.037),(.01,.05,.05),0x193647,3,6,3)
 for k in range(2):
  limb=2+k
  form([(-.19,.052,.055),(.08,.108,.094),(.73,.084,.085),(.99,.073,.07),(1.12,.037,.043)],vest if captain else shirt,0,7)
  form([(.78,.091,.092),(.986,.086,.084)],shirt,0,7)
  limb=4+k
  form([(-.14,.061,.059),(.21,.071,.063),(1,.042,.04)],skin,1,7)
  limb=6+k
  bead((-.012,0,0),(.064,.069,.054),skin,1,7,4)
  limb=8+k
  form([(-.15,.092,.085),(.27,.121,.113),(.69,.115,.111),(.96,.089,.088),(1.12,.057,.062)],pants,0,8)
  limb=10+k
  form([(-.1,.069,.065),(.27,.074,.068),(.95,.051,.051)],0xc7aa87,0,7)
  form([(.34 if captain else .62,.088,.083),(.79,.074,.069),(1.1,.063,.059)],boot,2,7)
  limb=12+k
  form([(-.109,.147,.078,.065),(-.057,.148,.08,.066),(.034,.081,.066,.021),(.072,.055,.05)],boot,2,8)
 if 2<=i<=5:
  for limb in [14,15,16]:form([(0,.023,.023),(1,.023,.023)],0xbb935a,5,5)
 if i==0:
  limb = 17
  # Pivoted whipstaff through the steering deck, with a short grip.
  strip((0,-.18,0),(0,1.64,0),.057,oak,2,6,.052)
  strip((0,1.06,0),(0,1.55,0),.066,0x59351e,2,6)
  for y in [1.04,1.56]:strip((0,y,0),(0,y+.048,0),.073,brass,3,6)
 if i==1:
  limb=18
  badge([(-.112,0,-.23),(.12,.094,-.23),(.12,.094,.23),(-.112,0,.23)],0xead7a3)

def silhouette(i,skin,shirt,vest,pants,scarf):
 global limb
 limb=0
 form([(-.1,.17,.20),(.38,.175,.237),(.55,.095,.11)],vest if i%2 else shirt,0,5)
 form([(.08,.18,.217),(.155,.18,.217)],scarf,0,5)
 limb=1
 form([(-.015,.10,.10),(.18,.138,.128)],skin,1,5)
 form([(.147,.17,.17),(.285,.098,.10)],scarf if i%2 else 0x392521,0,5)
 for k in range(2):
  for limb,c,r in [(2+k,shirt,.112),(4+k,skin,.079),(8+k,pants,.111),(10+k,0x4c3425,.097)]:
   form([(-.08,r,r),(1.09,r*.83,r*.83)],c,0,4)
 if i==0:
  limb=17
  strip((0,-.1,0),(0,1.60,0),.07,oak,2,4)
