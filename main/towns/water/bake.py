"""Create water-only GPU data. RGB: unturbulated reflection field. A: distance to a protected pixel."""
from pathlib import Path
from PIL import Image, ImageDraw
import numpy as np
from scipy.ndimage import distance_transform_edt, gaussian_filter, map_coordinates, binary_closing
D=Path(__file__).resolve().parent
W,H=1920,1080
plate=np.array(Image.open(D.parent/'data/plate.png').convert('RGB'),np.float32)/255
sam=np.array(Image.open(D.parents[2]/'lisbon/seg/seg013/water.png').convert('L'))>127
assert sam.shape==(H,W)
m=Image.new('L',(W,H),0)
draw=ImageDraw.Draw(m)
# Exclude the top edges of stonework, hulls and rigging. The SAM
# mask is conservative at thin spars; take back open areas between ropes.
outline=[(0,494),(56,533),(178,535),(361,529),(436,521),(467,463),(473,454),(499,453),(507,442),(780,437),(1010,434),(1124,433),(1274,433),(1307,444),(1298,409),(1761,413),(1753,525),(1700,526),(1698,547),(1496,542),(1464,577),(1166,575),(1164,597),(1104,596),(1071,691),(924,696),(900,700),(831,715),(822,726),(805,755),(804,765),(886,792),(945,817),(970,834),(998,868),(1012,911),(1025,951),(1016,977),(995,978),(988,964),(948,963),(934,964),(930,982),(912,982),(905,962),(857,961),(849,983),(824,980),(817,962),(769,961),(764,980),(737,977),(732,951),(404,960),(388,967),(401,987),(348,981),(311,948),(0,942)]
draw.polygon(outline,fill=255)
# Manually trace rope loops, the spars and stays at original resolution.
for line,width in [
 ([(515,546),(573,575),(681,625),(820,690),(920,725)],17),
 ([(580,582),(590,550),(604,535),(724,433)],6),
 ([(607,582),(619,628)],8),
 ([(698,641),(777,574),(951,426)],6), ([(725,643),(961,422)],6),
 ([(702,633),(1107,573)],5), ([(713,631),(951,690)],5),
 ([(575,574),(672,637),(834,722)],5),
 ([(1109,596),(1129,431)],24),
 ([(943,704),(1095,425)],5), ([(982,700),(1117,420)],5),
 ([(1141,599),(1148,417)],5),
 ([(1270,581),(1439,395)],5), ([(1304,583),(1452,398)],5),
 ([(1450,583),(1519,397)],5), ([(1588,557),(1595,395)],25),
 ([(539,641),(542,942)],9), ([(626,690),(625,930)],8),
 ([(541,708),(479,752),(406,814),(326,906)],5),
 ([(541,707),(626,746)],4),
 ([(272,885),(403,942)],10), ([(489,944),(532,868)],5),
 ([(566,927),(550,813)],4), ([(645,810),(673,925)],4)
]:draw.line(line,0,width)
for poly in [
 [(503,757),(508,729),(559,819),(544,840),(540,924),(498,854)],
 [(576,856),(583,794),(598,727),(651,808),(641,818),(619,925)],
 [(356,919),(417,936),(540,935),(638,919),(710,924),(738,939),(730,974),(408,996)],
 [(1155,420),(1215,427),(1268,582),(1166,591)],
 [(1625,404),(1684,403),(1719,530),(1648,548)]
]:draw.polygon(poly,fill=0)
Y,X=np.mgrid[:H,:W].astype(np.float32)
r,g,b=plate.transpose(2,0,1)
# Conservative matte + blue chroma in the right-hand channels missed by initial segmentation.
blue=(b-r>.105)&(g-r>.065)&(b-g>.022)
water=(np.array(m)>0)&(sam|((X>1080)&(Y<580)&blue))
# Suppress a few fragments of hull, mast or rope rejected by local colour.
water&=~((b<r+.015)|(g<r+.006))
dist=distance_transform_edt(water).astype('f')
def smooth(a):
 a=np.clip(a,0,1);return a*a*(3-2*a)
def soften(arr,sig):return gaussian_filter(arr,(sig*.6,sig,0))
def sample(x,y):
 return np.stack([map_coordinates(v,(y,x),order=1,mode='nearest') for v in plate.transpose(2,0,1)],2)
def blend(a,dst,w):return a+(dst-a)*w[...,None]
# Invert sea-facing silhouettes across their own waterlines. The narrow
# gaps beneath the castle towers retain their original contact points.
sea=soften(plate,3.2)
shelf=np.interp(X,[420,520,777,855,1060,1280,1330],[442,439,435,435,432,434,409]).astype('f')
h=Y-shelf
tower=sample(X+.018*h,shelf-1.27*h-2)
tower=soften(tower,1.12)
tower=tower*1.16+np.array([-.166,-.143,-.078],dtype='f')
wallLayer=(smooth((X-414)/68)*smooth((1322-X)/43)*np.exp2(-np.maximum(h,0)/120)*smooth((259-h)/67))
mirror=blend(sea,tower,.88*wallLayer)
stern=np.interp(X,[0,62,294,408,441,473],[491,531,529,524,517,499]).astype('f')
d=Y-stern
ship=sample(X-.074*d,stern-d*1.115-1.3)
ship=soften(ship,1.07)
ship=1.18*ship+np.array([-.129,-.091,-.052],dtype='f')
shipOpacity=smooth((470-X)/44)*np.exp2(-np.maximum(d,0)/112)*smooth((300-d)/100)
mirror=blend(mirror,ship,.94*shipOpacity)
# Under the cutwater and along the quay, reflections at the near edge
# are cast towards the viewer, largely hidden by the architecture.
edge=Y-np.interp(X,[0,312,399,634,1000],[949,949,992,984,984])
mirror+=np.array([-.045,-.035,-.024],dtype='f')*np.exp2(-np.abs(edge[...,None])/12)
# Alpha distance is linear up to 21.25px. Margin used to reject warp taps.
out=np.empty((H,W,4),np.uint8)
out[:,:,:3]=np.clip(mirror*255+.5,0,255).astype('uint8')
out[:,:,3]=np.clip(dist*12+.5,0,255).astype('uint8')
out.tofile(D/'chart.rgba')
print('Wet pixels',np.sum(water),'bytes',out.nbytes)
