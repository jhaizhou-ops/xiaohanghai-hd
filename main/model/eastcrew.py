"""Build both Chinese deck watches using the shipyard's bone-local primitives.

Uniforms and sleeves are art direction for medium distance. The hat, bun,
shirt overlap, sash, rolled sleeves and cropped trousers survive animation
without a new bone, material texture, or draw call.
"""
from pathlib import Path
import ast

root=Path(__file__).resolve().parent
# Reuse yard.py's pure declarations and mesh writer without executing the
# full galleon bake. Keep the existing 24-byte vertex layout and part tags.
yard=root/'yard.py'
tree=ast.parse(yard.read_text(),filename=str(yard))
keep={'group','add','sub','mul','cross','unit','tint','write_mesh'}
first_mesh=next(f.lineno for f in tree.body if getattr(f,'name','')=='tri')
tree.body=[node for node in tree.body if node.lineno<first_mesh or
           isinstance(node,ast.FunctionDef) and node.name in keep]
exec(compile(tree,str(yard),'exec'))
primitives=root/'company.py'
exec(compile(primitives.read_text(),str(primitives),'exec'))

japan=False
def sailor(i):
 global limb,actor
 actor=i
 senior=i in (0,1)
 shade=i in (4,6)
 wrap=i in (0,2,5)
 skin=(0xb9744d,0xd4986b,0xb0714c,0xd2976a,0xcb8858,0xac6d45,0xba7850,0xbf794d)[i]
 shirt=(0x234561,0x355863,0xb1c6c1,0x43617d,0x385475,0xcfbc8d,0x2a5260,0xc4d0c4)[i]
 piping=(0xb3c8c7,0xd8c695,0x385572,0xe4d8af,0xcfceb1,0x3b5059,0xc9cca4,0x416480)[i]
 pants=(0x25353e,0x2a3c48,0x444447,0x313948,0x373238,0x433c31,0x283b48,0x383842)[i]
 band=(0x963d29,0x714128,0x7d3a24,0x4c2f24,0xb45137,0x315263,0xa04a2c,0x743128)[i]
 hair=0x221c19
 strap=0x593d29
 boots=0x382e27
 straw=0xd6a659
 cloth=0x203c51 if i!=5 else 0x7f3b27
 if japan:
  # Small-ship deck party: indigo, white hachimaki, lacquered jingasa.
  shirt=(0x26324c,0xa4402c,0x304a62,0xa33023,0x3d5663,0xd4c8a3,0x29394b,0x944630)[i]
  piping=(0xb99b5e,0xe6daba,0xf7eedb,0xf7eedb,0x283545,0x263340,0xc29a59,0xedddd2)[i]
  band=0x832b23 if i in (0,2,6) else 0x282434
  cloth=0xe9dec8
  shade=i in (0,6)
  wrap=not shade
  straw=0x262225
 # Short right-lapped work coat and broad cloth sash, with a loose hem.
 limb=0
 if distant:
  form([(-.15,.19,.227),(.10,.148,.193),(.41,.176,.234),(.519,.076,.09)],shirt,0,5)
  form([(.039,.179,.219),(.146,.168,.218)],band,0,5)
 else:
  form([(-.14,.175,.215),(-.092,.176,.216),(.044,.149,.191),
        (.14,.138,.18),(.333,.157,.208),(.432,.15,.211),(.50,.082,.116)],shirt,0,10,.031)
  form([(.454,.073,.09),(.586,.071,.072)],skin,1,7)
  form([(.045,.156,.201),(.094,.159,.202),(.142,.149,.198)],band,0,10,.024)
  form([(-.146,.179,.216),(-.113,.179,.216)],tint(shirt,.68),0,10)
  # The lapel crosses from the left shoulder toward the right hip.
  for poly in [[(.047,.491,.089),(.147,.413,.06),(.161,.344,.0),(.148,.266,-.072),(.075,.148,-.161)],
               [(.047,.491,-.089),(.147,.413,-.06),(.161,.344,0)]]:
   for p,q in zip(poly,poly[1:]):strip(p,q,.018,piping,0,5)
  strip((.133,.116,.101),(.119,-.118,.152),.029,band,0,5,.019)
  if senior:
   form([(.055,.162,.209),(.095,.161,.21)],strap,2,10)
   badge([(.168,.053,-.03),(.168,.054,.03),(.168,.10,.03),(.168,.10,-.03)],0xcc9a58)
 limb=1
 if distant:
  form([(-.01,.078,.074,.03),(.15,.126,.117)],skin,1,5)
  form([(.14,.134,.125),(.245,.089,.089)],cloth if wrap else hair,0,5)
 else:
  form([(.002,.048,.047,.04),(.069,.108,.09,.014),(.15,.112,.105,.006),(.223,.082,.083)],skin,1,8)
  form([(.021,.106,.095,-.012),(.137,.122,.111,-.008),(.212,.107,.094,-.012)],hair,4,8,.01,(1.10,5.18))
  form([(.159,.118,.109),(.215,.118,.107),(.247,.056,.063,-.02)],hair,4,8)
  for s in (-1,1):
   strip((.115,.132,s*.011),(.101,.139,s*.057),.009,hair,8,4)
   strip((.113,.114,s*.026),(.103,.114,s*.051),.006,hair,6,4)
  strip((.111,.092,0),(.129,.081,0),.016,skin,1,5)
  if senior:
   strip((.117,.066,.036),(.119,.061,-.036),.012,hair,4,5)
   strip((.084,.032,.0),(.092,-.017,.0),.028,hair,4,5,.011)
 if shade:
  # Tightly woven sun hat. The shaded underside reads as a second rim.
  n=7 if distant else 13
  form([(.167,.105,.095),(.121,.308,.295),(.156,.315,.301)],0xb98a44 if japan else 0x704a28,2,n)
  form([(.156,.315,.301),(.31,.071,.067),(.321,.004,.004)],straw,0,n)
  if not distant:
   form([(.275,.136,.126),(.294,.101,.097)],0x9c642c,0,n)
   for s in (-1,1):strip((.004,.147,.14*s),(.064,.002,.042*s),.007,strap,2,4)
 elif wrap:
  if not distant:
   form([(.143,.123,.119),(.195,.136,.125),(.233,.099,.106),(.267,.031,.033,-.03)],cloth,0,9,.03)
   form([(.152,.13,.122),(.18,.141,.127)],tint(cloth,1.29),0,9)
   for s in (-1,1):strip((-.10,.17,-.03),(-.21+.03*s,.026,.045*s),.029,cloth,10,5,.018)
 else:
  form([(.208,.054,.064,-.029),(.294,.074,.067,-.036),(.338,.013,.012,-.037)],hair,4,5 if distant else 8)
  if not distant:form([(.231,.071,.068,-.033),(.253,.074,.074,-.034)],band,0,7)
 for k in range(2):
  limb=2+k
  if distant:
   form([(-.10,.121,.115),(1.026,.098,.092)],shirt,0,4)
  else:
   form([(-.175,.058,.05),(.13,.12,.11),(.58,.111,.106),
         (.76,.117,.114),(.91,.087,.089),(1.06,.058,.053)],shirt,0,7,.042)
   form([(.69,.115,.11),(.754,.121,.119),(.876,.105,.102)],piping,0,7)
  limb=4+k
  if distant: form([(-.1,.082,.074),(1,.045,.04)],skin,1,4)
  else:
   form([(-.132,.052,.051),(.215,.077,.069),(1.,.043,.039)],skin,1,6)
   if senior:form([(-.132,.074,.07),(.75,.091,.086),(.884,.088,.083)],shirt,0,7)
   limb=6+k
   bead((-.012,0,0),(.064,.069,.054),skin,1,6,4)
  limb=8+k
  if distant:form([(-.08,.114,.122),(1.02,.109,.102)],pants,0,4)
  else:form([(-.18,.085,.096),(.26,.138,.137),(.73,.139,.132),(1.08,.083,.084)],pants,0,7,.035)
  limb=10+k
  if distant:form([(-.1,.098,.087),(1.1,.071,.066)],pants,0,4)
  else:
   form([(-.14,.093,.094),(.285,.111,.103),(.48,.094,.093),(.61,.067,.067)],pants,0,7,.026)
   form([(.48,.088,.091),(.62,.073,.072),(.98,.053,.049)],0x96866b if senior else 0xa27656,0,6)
   form([(.52,.089,.091),(.585,.085,.08)],tint(pants,1.4),0,7)
   limb=12+k
   form([(-.108,.151,.075,.068),(-.076,.153,.077,.069)],0xc4a77d,2,7)
   form([(-.076,.151,.078,.068),(-.039,.139,.073,.068),(.022,.081,.065,.016),(.062,.053,.049)],boots,2,7)
 if not distant and 2<=i<=5:
  for limb in [14,15,16]:form([(0,.023,.023),(1,.023,.023)],0xb89154,5,5)
 if i==0:
  limb=17
  strip((0,-.16,0),(0,1.63,0),.061,oak,2,4 if distant else 7,.055)
  if not distant:
   for y in [1.04,1.56]:strip((0,y,0),(0,y+.043,0),.069,0x98714a,3,6)
 if i==1 and not distant:
  limb=18
  badge([(-.112,0,-.23),(.12,.094,-.23),(.12,.094,.23),(-.112,0,.23)],0xe5c484)

sailing=True
for japan,suffix in ((False,"East"),(True,"JP")):
 watch_counts=[]
 for distant,stem in ((True,'lookouts'),(False,'watch')):
  subsets={}
  hands()
  write_mesh(stem+suffix,False)
  assert len(subsets)==1
  assert all(a<b for a,b in zip(watch_counts[-1],watch_counts[-1][1:]))
 with (root/('duty'+suffix+'.h')).open('w') as f:
  print('// Generated by eastcrew.py. Fleet and whole-ship index prefixes.',file=f)
  print('constexpr unsigned duty'+suffix+'Indices[2][9]={',file=f)
  for row in watch_counts:print('{'+','.join(map(str,row))+'},',file=f)
  print('};',file=f)
