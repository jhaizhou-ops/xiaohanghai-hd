"""Gulf working dhows and a Mediterranean xebec. All fittings use the
ship's own offsets; the displacement hull and sail type table stay intact."""
gulf=_code!=26
smallDhow=_code==24
lowGun=_ship['guns'][0][1]
oceanBanks=[[(x+dx,y) for dx in (-1.10,0,1.10)] for x,y in _ship['guns']]
deck_start=len(oceanBanks)*6
slide=[(0.,0.,0.,0.)]*(deck_start+2)
S=(-1,1)
coalW=0x30231b
rose=0x83412a
teak=0x865333
husk=0xad8755
reed=0xd4b279
wrought=0x343437
brz=0xa07946
turq=0x16616a
bone=0xf3dcb0
verd=0x19494a
crimson=0x83251f
courses,divisions,frameTint,fillet,wash,ties={
 24:([-1.13,-.12,.58,1.799,2.09],12,0x195462,0xc99e65,0x514b43,(-14.3,-10.7,-7.91,-4.21,-1.8,1.6,4.22,7.99,11.43,14.38)),
 25:([-1.43,-.53,.23,.98,1.61,2.705],15,0x144742,0xcd934b,0x504841,(-14.89,-12.31,-9.02,-5.42,-1.812,0.,1.81,5.42,9.02,12.31,14.89)),
 26:([-1.407,-.54,.16,1.09,1.74,2.84],18,0x75291f,0xba884c,0x434549,(-15.22,-12.82,-10.21,-8.929,-5.45,-1.86,0.,1.86,5.45,8.929,10.21,12.82,15.22))
}[_code]
armourSpec={'forged':{'courses':courses,'sheets':[[.056,.084,.197],[.187,.215,.352]]}}
def rimArmor():collars29()
def bindFleet(stage,back,D,rail,cramp,P,rivet,sideSign):
 # Narrow, long horizontal single wales on the low freeboard dhow.
 # Deeper ships have space for an additional belt under their gun sill.
 h=lowGun-.556
 if sideSign is None:
  rail(h-.161,h,back,D+.106,frameTint)
  rail(h-.054,h+.009,D-.008,D+.129,fillet,2)
  rail(courses[-1]-.067,courses[-1]+.062,back,D+.066,coalW,0)
  if not smallDhow:rail(.19,.286,back,D+.078,coalW,0)
  if stage==2:
   y={24:.069,25:.675,26:.789}[_code]
   rail(y,y+.221,D-.147,D+.136,coalW,0)
   rail(y+.06,y+.177,D+.122,D+.163,frameTint)
   rail(y+.176,y+.234,D+.089,D+.164,fillet,2)
   rail(h-.236,h-.151,D-.033,D+.146,0x39271d,2)
   if not gulf:rail(h-.244,h-.196,D+.119,D+.169,fillet,2)
  return
 if stage==1:return
 for i,x in enumerate(ties):
  y={24:.169,25:.775,26:.9}[_code]
  w=.084 if _code==25 else .065
  # Countersunk flat fishtail straps bridge the two rows.
  z=D+.077;t=3 if far else 6
  def point(j,s):
   a=j/t
   return P(x+w*s*(1+.64*(2*a-1)**6),-.075+(h-.136)*a,z)
  for j in range(t):quad([point(j,-1),point(j,1),point(j+1,1),point(j+1,-1)],0x332820,2)
  for b in (1,-1):path([point(j,b)for j in range(t+1)],.028,wrought,2,4)
  rivet(x,y,D+.167,.069)
  if not far:
   for u in (-.097,.097):rivet(x+u,h-.104,D+.112,.034)
def curve(pts,r,col,mat=13,n=12):
 def sample(t):
  a=pts
  while len(a)>1:a=[lerp(x,y,t)for x,y in zip(a,a[1:])]
  return a[0]
 path([sample(i/n)for i in range(n+1)],r,col,mat,4)
def bar(a,b,r,c,m=0,n=5):rod(a,b,r,c,m,n,cap=True)
def tack(p,s,r=.052):
 rod(p,add(p,(0,0,s*.042)),r,brz,2,6,r*.63,cap=True)
def lateenStrakes():
 # Replace the painted rectangles with lap edges and solid wear timbers.
 for h,r,c in ((.108,.088,coalW),(.219,.041,fillet),(lowGun-.641,.092,_rail),(lowGun-.531,.036,_leaf)):
  _timber(-17,18,h,r,c)
 _segment(-17,18,lowGun-.82,lowGun-.65,frameTint,.037)
 for s in S:
  for h in ([.48,1.013,1.576,1.88]if smallDhow else [.57,.928,1.407,1.932,2.405]):
   path([side(x,h,s,.027)for x in _stations(-17,18)],.022,0x573522,0,4)
  for x in ties:
   if abs(x)<9:continue
   pts=[side(x,y,s,.043) for y in (.293,.58,_main*.49,_main-.614)]
   path(pts,.08,teak,0,4)
   if not far:
    for i in (0,2,3):tack(add(pts[i],(0,0,s*.061)),s,.041)
def lateenFittings():
 shell29()
 start('Ports 2')
 h=min(1.66,_main-.48)
 a=(form.stem(h)-.39,h,0);b=(19.77,h+.526,0)
 rod(a,b,.20,wrought,2,8,.076,cap=True)
 rod(lerp(a,b,.81),add(b,(.27,.05,0)),.146,brz,2,7,.019,cap=True)
 if smallDhow:
  start('08 • Standard pair of light guns')
  for s in S:
   x=14.53;y=level(x)
   fixed=(x,y+1.245,.68*s);bed=dict(height=1.245,slope=.082,extension=.638)
   deck_shoe(None,fixed,(1,0,0),bed)
   turned_tube(fixed,(1,0,0),bed,material=2)
def fitLateenEnds():
 mounts=[]
 for i,(x,z,ht,extra) in enumerate({24:[(15.95,.136,1.89,.981),(-16.55,-.48,1.546,1.006)],
    25:[(16.414,.083,2.04,1.044),(-16.28,-.61,2.052,1.226)],
    26:[(15.812,.0,1.461,1.062),(-17.816,-.41,1.558,1.252)]}[_code]):
  start('Ports '+str(i))
  d=1-2*i
  y=level(x) if x>=-17 else level(-17)+.136
  slope=(y-level(x-d*.81))/.81
  if x<-17:slope=.185
  pivot=(x,y+ht,z)
  fit_gun(deck_start+i,pivot,(d,0,0),dict(height=ht,slope=slope,extension=extra,runIn=.16))
  mounts.append(pivot)
 if not far:write_table('Chase',mounts)
exec(compile((root/'lateenWork.py').read_text(),'lateenWork.py','exec'))
