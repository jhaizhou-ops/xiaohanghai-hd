"""End sockets for these two hulls. Fittings face fore/aft and have no box.
Keep ship-specific rails, crest and goldwork outside the shared gun generator."""
layouts=json.loads((root/(variant+'.outfit.json')).read_text())['deckGuns']

def fit_deck_pairs():
 seats=[]
 for bank,(key,d) in enumerate((('bow',1),('stern',-1))):
  start('Ports '+str(bank))
  spec=layouts[key]
  assert spec['seat'] in ('shoulder','crest','rail')
  x=spec['x'];base=spec['deckY'] if 'deckY' in spec else level(x)
  for sign in (-1,1):
   pivot=(x,base+spec['height'],sign*spec['beam'])
   if spec.get('seat')=='shoulder':shoulder(spec,sign)
   fit_gun(deck_start+len(seats),pivot,(d,0,0),spec)
   seats.append(pivot)
  if spec.get('seat')=='crest':armed_taffrail(spec)
 if not far:
  write_table('Chase',seats)
  # Runner table is emitted after all mounts have been attached.


def shoulder(spec,s):
 # Open-sided forecastle wings. Continue the existing deck out to the
 # mounting points and land the load on knees against the stem.
 x=spec['x'];z=spec['beam']
 first,last=spec['railBreak']
 knots=[(first,deckHalf(first)),(first+.31,z+.36),(x-.42,z+.48),(x+.34,z+.48),
        (x+.58,z+.36),(x+.74,z+.06),(last,deckHalf(last))]
 def edge(j,y=0):
  a,b=knots[j];return (a,level(a)+y,s*b)
 def inner(j,y=0):
  a=knots[j][0];return (a,level(a)+y,s*(deckHalf(a)-.064))
 for j in range(len(knots)-1):
  # Small end wedges close the two points where the shoulder meets the rail.
  quad([inner(j,-.012),edge(j),edge(j+1),inner(j+1,-.012)],_deck,1)
  quad([inner(j,-.34),edge(j,-.31),edge(j+1,-.31),inner(j+1,-.34)],_rail,0)
  quad([edge(j),edge(j+1),edge(j+1,-.31),edge(j,-.31)],_frieze,13)
  for v,r,c in [(.018,.068,_rail),(.067,.032,_leaf),(-.30,.048,_leaf)]:
   rod(edge(j,v),edge(j+1,v),r,c,13 if c==_leaf else 0,5)
  if j<3:
   rod(edge(j),edge(j,.53),.048,_rail,0,5)
   rod(edge(j,.53),edge(j+1,.53),.047,_leaf,13,5)
   rod(edge(j,.28),edge(j+1,.28),.035,_rail,0,4)
 rod(edge(3),edge(3,.57),.052,_rail,0,5,cap=True)
 for j in [2,3,4]:
  u=knots[j][0]
  curve([edge(j,-.21),edge(j,-.51),side(u,_fo-.83,s,.05)],.079,0x6f452b,0,6)

def armed_taffrail(spec):
 # The crest remains at the centre. The shoulders dip under the tubes.
 def raised(t,h=0):
  x,y,z=counter15(t)
  return (x-.06,y+h,z)
 for a in [3,12]:
  for i in range(3):
   l=(a+i)/18;r=l+1/18
   quad([counter15(l),counter15(r),raised(r,.22),raised(l,.22)],blue,13)
   rod(raised(l,.22),raised(r,.22),.056,leaf,13,6)
  for u in [a/18,(a+3)/18]:
   rod(raised(u,.21),crest15(u),.059,leaf,13,6)
  if not far:
   s=-1 if a==3 else 1
   def relief(z,h):
    px,py,pz=raised(.5+s*z/6.74,h)
    return px-.068,py,pz
   curve([relief(2.36,.43),relief(2.7,.89),relief(3.07,.6),relief(2.87,.3),relief(2.68,.54)],.043,leaf,13,10)
   curve([relief(.46,.71),relief(.82,.83),relief(.94,.42),relief(.63,.51)],.039,leaf,13,9)
   for j in range(4):
    p=relief(2.34+.19*j,.20)
    rod(p,add(p,(-.042,0,0)),.042,glint,13,6,cap=True)
