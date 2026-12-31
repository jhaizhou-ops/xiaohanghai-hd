"""Galley benches, outriggers, oars and seated watch in one indexed batch per LOD.
All moving points are authored in the corresponding strokeStep bone frame.
Local +x points toward the bow. Port seats precede starboard seats. Indices are local to a ship.
"""
from pathlib import Path
import ast
root=Path(__file__).resolve().parent
source=root/'caravel.py'
tree=ast.parse(source.read_text(),filename=str(source))
stop=next(n.lineno for n in tree.body if isinstance(n,ast.FunctionDef) and n.name=='path')
tree.body=[n for n in tree.body if n.lineno<=stop or getattr(n,'name','')=='write']
exec(compile(tree,str(source),'exec'))
blue=0x185562;wine=0x8e3326;bone=0xeadbb5;pine=0xca8d4d
def rise(x):return .225*(x/18.)**2

def gallery():
 # 23. Through-benches for two rowers per long sweep, gold rubbing
 # strake over the outer edge, two knees carrying each bronze yoke.
 global fixture
 for s in (-1,1):
  fixture=(999,-310)
  for h,r,c in ((.26,.065,oak),(.355,.029,gold)):
   path([(x,deck+h+rise(x),pin*s) for x in (span*j/4 for j in range(-4,5))],r,c,0,5)
  for i in range(pairs):
   x=(i-7.5)*pitch
   h=deck+rise(x);hy=h+.78*scale
   fixture=(999,-310)
   box((x+.365,h+.204,2.24*s),(.376,.084,1.96),wood)
   box((x+.06,h+.053,2.71*s),(.085,.076,1.21),cedar)
   box((x,h+.285,3.335*s),(.185,.12,1.16),oak)
   rod((x,h-.25,2.88*s),(x,h+.252,pin*s),.077,cedar,0,5)
   rod((x,h+.288,pin*s),(x,hy-.04,pin*s),.077,brass,2,6)
   if not far:
    rod((x+.25,h-.112,3.04*s),(x,h+.245,pin*s),.055,oak,0,5)
    for z in (1.55,2.72):box((x+.312,h+.085,z*s),(.12,.16,.11),oak)
    rod((x,hy-.12,pin*s),(x-.092,hy-.162,3.36*s),.015,hemp,0,3)
    rod((x+.205,h+.216,3.297*s),(x+.205,hy-.204,3.297*s),.036,brass,2,5)
   if i%2==0:
    # A row of red and indigo oval targes. The top clears the loom.
    for a,b,r,c in ((-.015,.055,.226,gold),(.053,.088,.20,blue if i%4 else wine)):
     rod((x+.54,h+.046,(pin+a)*s),(x+.54,h+.046,(pin+b)*s),r,c,0,8,cap=True)
    if not far:rod((x+.54,h+.046,(pin+.08)*s),(x+.54,h+.046,(pin+.14)*s),.079,brass,2,6,cap=True)
   station=i+(pairs if s>0 else 0)
   fixture=(600+station,-310)
   for dx in (-.144,.144):rod((dx,-.101,0),(dx,.103,0),.037,brass,2,4)
   if not far:
    rod((-.144,-.105,0),(.144,-.105,0),.026,iron,2,5)
    fixture=(632+station,-310)
    rod((-.144,.092,0),(.144,.092,0),.017,hemp,0,5)
    fixture=(664+station,-310)
    rod((0,0,0),(0,1,0),.015,hemp,0,3)
 fixture=(999,-310)

def woodwork():
 global fixture
 fixture=(999,-310)
 # Beams and forked tholes follow the same sheer as the benches.
 for s in (-1,1):
  for i in range(pairs):
   x=(i-(pairs-1)/2)*pitch
   y=rise(x)
   box((x+.47,1.176+y,1.39*s),(.56,.118,1.66),oak)
   if not far:
    box((x+.47,1.242+y,1.39*s),(.52,.034,1.66),pine)
    for z in (.76,2.03):box((x+.47,1.034+y,z*s),(.245,.296,.123),oak)
    rod((x-.073,.971+y,.91*s),(x-.073,.971+y,2.06*s),.079,cedar,0,5)
   rod((x,.651+y,1.96*s),(x,1.357+y,2.87*s),.081,oak,0,5)
   box((x,1.36+y,2.49*s),(.20,.143,.89),wood)
   rod((x,1.396+y,2.86*s),(x,1.619+y,2.86*s),.107,brass,2,7)
   # The moving yoke has its own yaw; its base stays on the pivot.
   station=i+(pairs if s>0 else 0)
   fixture=(600+station,-310)
   for dx in (-.144,.144):
    rod((dx,-.101,0),(dx,.103,0),.037,brass,2,4 if far else 6,cap=True)
   if not far:
    rod((-.144,-.098,0),(.144,-.098,0),.030,iron,2,5)
    fixture=(632+station,-310)
    rod((-.144,.082,0),(.144,.082,0),.025,hemp,0,5)
    rod((.12,.082,0),(.168,.082,0),.034,brass,2,5,cap=True)
   fixture=(999,-310)
   if not far:
    # Hauling line from the pivot to a guide on the support beam
    # and a small belaying pin at the outside end of the bench.
    rod((x,1.49+y,2.86*s),(x-.094,1.436+y,2.17*s),.021,hemp,0,4)
    rod((x-.094,1.36+y,2.17*s),(x-.094,1.475+y,2.17*s),.045,brass,2,5)
    rod((x+.289,1.226+y,2.086*s),(x+.289,1.358+y,2.086*s),.039,oak,0,5)
    fixture=(664+station,-310)
    rod((0,0,0),(0,1,0),.019,hemp,0,4)
    fixture=(999,-310)
   # Painted targe between beams, clear of swept handles and armor.
   if code==20 and i%2==0:continue
   r=x+pitch*.395
   rod((r,.989+y,2.824*s),(r,.989+y,2.943*s),.318,oak if far else gold,0,9,cap=True)
   rod((r,.989+y,2.939*s),(r,.989+y,2.966*s),.278,wine if i%2 else blue,0,9,cap=True)
   if not far:
    rod((r,.989+y,2.952*s),(r,.989+y,3.015*s),.108,brass,2,7,.052,cap=True)
    rod((r,.99+y,2.86*s),(r,1.27+y,2.86*s),.078,oak,0,4)
  for y,r,c in [(1.31,.079,oak),(1.437,.051,gold)]:
   path([(x,y+rise(x),2.86*s) for x in [span*j/4 for j in range(-4,5)]],r,c,0,5)

def oval(y,a,h,d,c,m):
 n=4 if far else 7
 levels=2 if far else 4
 for j in range(levels):
  for k in range(n):
   def at(u,v):
    lat=(u/levels-.5)*pi;lon=v/n*2*pi
    return (a*cos(lat)*cos(lon),y+h*sin(lat),d*cos(lat)*sin(lon))
   f=[at(j,k),at(j,k+1),at(j+1,k+1),at(j+1,k)]
   if j==0:tri(f[1:],c,m)
   elif j==levels-1:tri(f[:3],c,m)
   else:quad(f,c,m)

def sailor(i,partner=False):
 def boneId(k):
  global fixture
  fixture=((1200+i*12 if partner else i*16)+k,-310)
 if not partner:
  boneId(0)
  rod((0,0,-1.524),(0,0,4.38),.065,pine,0,7,.053,cap=not far)
  if not far:
   for z,r,c in [(-1.525,.068,tar),(-.113,.084,oak),(.067,.08,tar),(.193,.079,brass),(3.94,.069,wine)]:
    rod((0,0,z),(0,0,z+.073),r,c,0,6)
  # Keep metal straps and blade spines on the existing sweep bone.
  # The looms retain their original handle, pitch and tip envelopes.
  for j in (1.12,1.28,3.826,4.049):
   rod((0,0,j),(0,0,j+.064),.071,hemp if j<2 else brass,2 if j>2 else 0,5)
  if not far:
   for s in (-1,1):
    rod((s*.018,0,4.21),(s*.019,0,5.26),.023,oak,0,5,.014)
    for u in (4.41,5.122):rod((0,0,u),(s*.046,0,u),.018,brass,2,5,cap=True)
  for a,b,ra,rb,c in [(4.06,4.42,.048,.161,pine),(4.42,5.24,.161,.181,0xeab876),(5.24,5.38,.181,.16,wine)]:
   for s in (-1,1):
    quad([(s*.024,-ra,a),(s*.024,ra,a),(s*.024,rb,b),(s*.024,-rb,b)],c,0)
    if not far:quad([(-.024,ra*s,a),(.024,ra*s,a),(.024,rb*s,b),(-.024,rb*s,b)],c,0)
  if not far:
   box((0,0,5.378),(.049,.319,.009),wine)
   rod((0,0,4.1),(0,0,5.17),.053,0x8c5132,0,5,.012)
 # Mix cap treatments, sleeves and a contrasting waist sash on an
 # unrelated sequence on each bank. The small silhouette stays readable.
 w=(i*7+i//pairs*3+int(partner)*8)%17
 skin=[0xd59b69,0xa66b49,0xbd885c,0xc4956b][w%4]
 cloth=[0xd9c6a1,0x345671,0xd6bb98,0x8b4635,0xe1cda9,0x54756c,0xc5a174][w%7]
 breech=0x374759 if w%2 else 0x654639
 sash=wine if w%3 else blue
 hat=[0x4b3731,0x345369,0x9a4232,0xb7854f][w%4]
 boneId(1)
 rod((0,-.065,0),(0,.434,0),.128,cloth,0,7,.159,cap=True)
 if not far:
  rod((0,.025,0),(0,.098,0),.145,sash,0,7,.15)
  rod((0,.383,0),(0,.46,0),.164,cloth,0,7,.102,cap=True)
  rod((0,.445,0),(0,.53,0),.079,skin,1,6)
  if w%3==0:
   rod((.154,.414,.073),(.122,.149,-.091),.025,0xa77950,2,4)
 boneId(11)
 oval(.12,.101,.149,.117,skin,1)
 if not far:
  rod((.073,.119,0),(.127,.107,0),.026,skin,1,5,.017)
  oval(.176,.11,.117,.117,0x38221e,0)
  if w%4:
   oval(.247,.123,.075,.126,hat,0)
   if w%2:rod((0,.185,0),(0,.22,0),.126,tint(hat,1.19),0,6,.125)
 else:rod((0,.178,0),(0,.285,0),.126,hat,0,4,.061,cap=True)
 for k in range(2,10):
  boneId(k)
  col=skin if k<6 else breech
  rod((0,0,0),(0,1,0),.058 if k<6 else .087,col,1 if k<6 else 0,6,.045 if k<6 else .062,cap=not far)
  if far:continue
  if k<4:rod((0,-.099,0),(0,.42+.18*(w%3),0),.079,cloth,0,6,.078,cap=True)
  if k in (4,5):box((0,1,0),(.118,.29,.104),skin,1)
  if k in (8,9):box((-.018,.98,0),(.144,.197,.176),tar,2)

# Scale crew and thole fittings about the pin, leaving the immersed shell
# and oar station pitch independent. The outer blade has its own length.
for code,pairs,pitch,pin,L,unit,span,stem in [
 (21,12,1.72,2.86,5.38,1.07,10.30,'rowers'),
 (20,8,2.04,2.97,4.86,.84,8.80,'rowers20'),
 (22,16,1.34,2.86,5.52,1.38,10.95,'rowers22'),
 (23,16,1.225,3.84,6.75,1.54,10.22,'rowers23')]:
 scale=1.07/unit
 if code==23:blue,wine,deck=0x15324c,0xa42b25,1.58
 if code==20:blue,wine=0x18695f,0xb7732d
 if code==22:blue,wine=0x601b24,0xb73528
 for far in (False,True):
  parts={}
  start('rowing benches')
  if code==23: gallery()
  else:woodwork()
  for i in range(2*pairs):
   sailor(i)
   if code==23:sailor(i,True)
  for data in parts.values():
   for off in range(0,len(data),24):
    x,y,z,c,k,v=pack.unpack_from(data,off)
    if code==23:
     if k<512 and int(k)%16==0:
      z*=1.72/1.524 if z<0 else L/5.38
      x*=.845;y*=.845
    elif k==999:
     sy=rise(x)
     if abs(z)>2.65:z+=pin-2.86 if z>0 else 2.86-pin
     if y>.90+sy:y=.90+sy+(y-.9-sy)*scale
    elif k<512 and int(k)%16==0:
     z*=scale if z<0 else L/5.38
     # Keep the blade narrower than its parking interval.
     x*=min(1.06,scale); y*=min(1.06,scale)
    pack.pack_into(data,off,x,y,z,c,k,v)
  write(stem+('_far' if far else ''))

# 30–33. Standing ro crews, one bent sculling lever and one hayao per aperture.
# Use the same indexed draw for pin, timber, working cord and crew.
def ro_seat(i,code):
 global fixture
 merchant=code==32
 two=code in (32,33)
 atake=code>=31
 n=12 if code==33 else 10 if atake else 8
 s=-1 if i<n else 1
 x=(i%n-(n-1)/2)*(1.70 if code==33 else 2 if atake else 2.4)
 y=(1.38 if merchant else 1.32 if two else 1.30 if atake else 1.1)+rise(x)
 z=s*(3.87 if merchant else 3.97 if two else 3.66 if atake else 2.96)
 fixture=(999,-310)
 if merchant:
  box((x,y+.047,3.67*s),(.221,.094,.62),oak)
  rod((x,y+.085,z),(x,y+.955,z),.074,cedar,0,6,.063)
  rod((x,y+.814,z),(x,y+.961,z),.072,brass,2,6,.061)
  eye=s*(3.87-.932*.749)
  rod((x+.774*.749,y,eye),(x+.774*.749,y+.095,eye),.051,oak,0,5)
 elif two:
  box((x,y+.047,3.77*s),(.215,.094,.61),oak)
  rod((x,y+.085,z),(x,y+.913,z),.074,cedar,0,6,.063)
  rod((x,y+.775,z),(x,y+.922,z),.072,brass,2,6,.061)
  eye=s*(3.97-.932*.695)
  rod((x+.774*.695,y,eye),(x+.774*.695,y+.093,eye),.051,oak,0,5)
 elif atake:
  # Iron-capped pivot outside the tate-ita. The hayao eye is inside,
  # below the cross-grip. Match roLoom and the ten-port shield frame.
  box((x,y+.053,s*3.49),(.225,.106,.66),oak)
  rod((x,y+.085,z),(x,y+.945,z),.071,cedar,0,6,.065)
  rod((x,y+.804,z),(x,y+.988,z),.071,brass,2,6,.060)
  eye=s*(3.66-.932*.795)
  rod((x+.774*.795,y,eye),(x+.774*.795,y+.094,eye),.055,oak,0,5)
  if not far:
   rod((x,y+.14,z),(x,y+.194,z),.076,tar,0,6)
   rod((x+.774*.795,y+.05,eye),(x+.774*.795,y+.089,eye),.06,brass,2,5)
 else:
  box((x,y+.045,s*2.73),(.31,.116,.75),oak)
  rod((x,y+.056,z),(x,y+1.20,z),.096,cedar,0,6,.072)
  rod((x,y+.969,z),(x,y+1.249,z),.084,brass,2,6,.072)
  rod((x+.774,y,s*2.028),(x+.774,y+.128,s*2.028),.069,oak,0,5)
  if not far:
   rod((x-.21,y+.09,s*2.64),(x,y+.88,z),.054,wood,0,5)
   rod((x+.21,y+.09,s*2.64),(x,y+.88,z),.054,wood,0,5)
   rod((x+.774,y+.08,s*2.028),(x+.774,y+.119,s*2.028),.075,brass,2,5)
 fixture=(16*i,-310)
 length=6.52/5.96 if merchant else 6.43/5.96 if two else 6.31/5.96 if atake else 1
 rod((0,0,-.09),(0,0,5.2*length),.103,oak,0,8,.052,cap=True)
 rod((0,0,-.06),(0,0,.20),.128,tar,0,6,.117,cap=True)
 for t in (.236,3.16,3.33,3.51):
  if atake and t>1:t*=length
  if atake and far and t>1:continue
  rod((0,0,t),(0,0,t+.088),.105 if t<1 else .083,hemp,0,6)
 if code==30:
  for t in (.24,.37,2.173,2.29,3.24,3.44):
   rod((0,0,t),(0,0,t+.058),.111 if t<1 else .097,brass if t<1 else wine if t>3 else hemp,2 if t<1 else 0,7)
  for s0 in [-1,1]:
   rod((.033*s0,0,3.46),(.031*s0,0,5.73),.049,oak,0,5,.018)
   if not far:
    for v in (4.29,5.50,5.66):rod((0,0,v),(s0*.074,0,v),.033,brass,2,6,cap=True)
 if atake:
  # Bound sculling loom, with a short bronze ferrule and visible blade spine.
  for t in (.41,.56,2.36,2.51):
   z0=t*length
   rod((0,0,z0),(0,0,z0+.072),.106,brass if t<1 else tar,2 if t<1 else 0,7)
  if not far:
   for j in range(4):
    rod((0,0,.613+j*.056),(0,0,.66+j*.056),.101,hemp,0,7)
   for d in (-1,1):
    rod((d*.026,0,3.58*length),(d*.032,0,5.792*length),.054,oak,0,5,.029)
    for t in (4.28,5.53):
     rod((d*.011,0,t*length),(d*.072,0,t*length),.042,brass,2,6,.03,cap=True)
 # Unequal taper and a pale worn cutting edge with a dark lacquered toe.
 for a,b,ra,rb,c in [(3.25,4.18,.085,.146,wood),(4.18,5.76,.146,.215,0xbd8651),(5.76,5.96,.215,.158,tar)]:
  a*=length;b*=length
  if code==30:
   if ra>.14:ra*=1.115
   if rb>.14:rb*=1.115
   if a>5.70:c=wine
   elif a>=4.18:c=0xc49350
  if atake:
   if ra>.14:ra*=1.17
   if rb>.14:rb*=1.17
   if c==0xbd8651:c=0xa76c3f if merchant else 0x885339 if two else 0xb07548
   if a>5.7*length:c=0x293433 if merchant else 0x352726 if two else 0x7a2816
  for d in (-1,1):
   quad([(d*.035,-ra,a),(d*.035,ra,a),(d*.035,rb,b),(d*.035,-rb,b)],c,0)
   if not far:quad([(-.035,ra*d,a),(.035,ra*d,a),(.035,rb*d,b),(-.035,rb*d,b)],0xcfa767,0)
 fixture=(700+i,-310)
 rod((0,0,-.06),(0,0,1.594),.092,wood,0,7,.066,cap=True)
 if not (atake and far):
  rod((0,0,.07),(0,0,.22),.106,tar,0,6)
  rod((0,0,1.47),(0,0,1.59),.071,tar,0,6)
 rod((0,-.052,1.41),(0,.233,1.41),.052,cedar,0,5,cap=True)
 if not far:
  rod((0,.165,1.41),(0,.21,1.41),.061,hemp,0,5)
  rod((0,0,.27),(0,0,.35),.091,hemp,0,5)
 fixture=(700+2*n+i,-310)
 rod((0,0,0),(0,1,0),.022,hemp,0,4)
 if two:
  for mate in (False,True):
   base=1200+i*12 if mate else i*16
   palette=(0x415669,0x8d623c,0x253e42,0xe5cf9e) if merchant else (0x38415a,0x6f3322,0x27374e,0xded3ad)
   cloth=palette[(i+2*mate)%4]
   skin=(0xc89668,0xdbac78,0xb67953)[(i+mate)%3]
   fixture=(base+1,-310)
   rod((0,-.10,0),(0,.441,0),.148,cloth,0,4 if far else 5,.169,cap=True)
   fixture=(base+11,-310)
   rod((0,.005,0),(0,.242,0),.091,skin,1,4 if far else 6,.113,cap=True)
   if not far:
    rod((0,.176,0),(0,.267,0),.128,0x242222,0,6,.083,cap=True)
    rod((0,.150,0),(0,.2,0),.129,cream if i%4 else wine,0,6)
   for j in range(2,10):
    fixture=(base+j,-310)
    upper=j in (2,3,6,7)
    c=cloth if j<4 else skin if j<6 else 0x303740
    r=.084 if j<4 else .055 if j<6 else .088
    rod((0,-.072 if upper else 0,0),(0,1.024,0),r,c,int(4<=j<=5),3 if far else 4,r*1.018 if upper else r*.81)
    if not far and j in (4,5):box((0,1,0),(.097,.24,.097),skin,1)
    if not far and j>=8:box((.02,.98,0),(.122,.138,.173),pine)
  return
 def boneId(k):
  global fixture
  fixture=(16*i+k,-310)
 cloth=[0x273c53,0xf0dfbb,0x253848,0x505d64,0xb2a992][(i*7)%5]
 if atake:
  # Only the head, shoulders, sleeves and hands show through a slit.
  # Keep all eight articulated limb segments and both feet for side and low views.
  skin=[0xbd8459,0xd5a276,0xc79069][i%3]
  boneId(1)
  rod((0,-.115,0),(0,.42,0),.154,cloth,0,6,.172,cap=True)
  if not far:
   rod((0,.026,0),(0,.114,0),.167,0x8d2921 if i%3 else tar,0,6)
   rod((0,.395,0),(0,.51,0),.09,skin,1,5)
  boneId(11)
  if far:
   rod((0,.01,0),(0,.255,0),.091,skin,1,4,.12,cap=True)
  else:
   oval(.123,.104,.149,.117,skin,1)
   rod((0,.18,0),(0,.274,0),.121,0x231e1d,0,6,.083,cap=True)
   rod((0,.154,0),(0,.206,0),.126,cream if i%4 else 0x93332a,0,7)
  for j in range(2,10):
   boneId(j)
   upper=j in (2,3,6,7)
   c=cloth if j<4 else skin if j<6 else 0x2a353d
   r=.088 if j<4 else .056 if j<6 else .092
   rod((0,-.08 if upper else 0,0),(0,1.025,0),r,c,int(4<=j<=5),3 if far else 5,r*1.075 if upper else r*.81,cap=(upper and not far))
   if not far and j in (4,5):box((0,1,0),(.11,.264,.11),skin,1)
   if not far and j>=8:box((.02,.98,0),(.126,.152,.189),pine)
  return
 boneId(1)
 rod((0,-.121,0),(0,.37,0),.155,cloth,0,8,.172,cap=True)
 rod((0,.35,0),(0,.467,0),.168,cloth,0,8,.096,cap=True)
 rod((0,.018,0),(0,.096,0),.165,0x8d2921 if i%3 else tar,0,8)
 skin=[0xbd8459,0xd5a276,0xc79069][i%3]
 if not far:
  rod((.149,.373,.047),(.156,.093,-.061),.018,cream,0,4)
  rod((.15,.416,-.066),(.162,.227,.059),.023,cream,0,4)
  rod((0,.414,0),(0,.509,0),.079,skin,1,5)
 boneId(11)
 oval(.123,.104,.149,.117,skin,1)
 oval(.18,.119,.116,.121,0x231e1d,0)
 rod((0,.172,0),(0,.225,0),.128,cream if i%4 else 0x93332a,0,7)
 if not far:
  rod((.09,.109,0),(.133,.104,0),.029,skin,1,5)
  rod((-.095,.24,0),(.017,.302,0),.050,tar,0,4,.035,cap=True)
  rod((-.09,.188,0),(-.18,.084,.083),.024,cream,0,4)
 for j in range(2,10):
  boneId(j)
  rod((0,0,0),(0,1,0),.061 if j<6 else .092,skin if j<6 else tar,1 if j<6 else 0,6,.046 if j<6 else .052,cap=not far)
  if j<4:rod((0,-.11,0),(0,.93,0),.086,cloth,0,6,.099,cap=True)
  if j==6 or j==7:rod((0,-.06,0),(0,.79,0),.093,0x2a353d,0,6,.112,cap=True)
  if not far and j in (4,5):box((0,1,0),(.11,.264,.11),skin,1)
  if j>=8:box((.02,.98,0),(.126,.152,.189),pine)

for code,n in ((30,8),(31,10),(33,12),(32,10)):
 for far in (False,True):
  parts={}
  start('ro and hayao')
  for i in range(2*n):ro_seat(i,code)
  write('rowers'+str(code)+('_far' if far else ''))
