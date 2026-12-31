"""Bake repeatable ship materials. RG = reflectance variation and surface
mask, BA = signed relief gradient. Airborne wear is added in ship space."""
import numpy as np
from scipy.ndimage import map_coordinates,gaussian_filter
from pathlib import Path
import hashlib,json
base=Path(__file__).resolve().parent
path=base/'craft.rgba'
version=hashlib.sha256(Path(__file__).read_bytes()).hexdigest()
H,W=1024,2048
if path.exists() and path.stat().st_size==H*W*4*4 and (base/'craft.json').exists() and json.loads((base/'craft.json').read_text())['version']==version:quit()
rng=np.random.default_rng(105701)
y,x=np.mgrid[:H,:W].astype('f4')
pi=np.pi
def sat(a):return np.clip(a,0,1)
def field(w,h=None):
 h=h or w
 v=rng.standard_normal((max(3,round(H/h)),max(3,round(W/w))),dtype='f4')
 return map_coordinates(v,[y*(v.shape[0]/H),x*(v.shape[1]/W)],mode='grid-wrap',order=3)
def warp(a,v):return map_coordinates(a,[y+v,x],mode='grid-wrap',order=1)
def pack(name,tone,mask,relief,amount):
 height=gaussian_filter(relief,.62,mode='wrap')
 du=np.roll(height,1,axis=1)-np.roll(height,-1,axis=1)
 dv=np.roll(height,1,axis=0)-np.roll(height,-1,axis=0)
 tile=np.stack([tone,mask,.5+du*amount,.5+dv*amount],axis=2)
 data=(sat(tile)*255+.5).astype('u1')
 print(name,'mean and std',data.mean((0,1)).round(1),data.std((0,1)).round(1))
 data.tofile(output)
def oak():
 # Intersect an undulating growth-ring field with rays and knot whorls.
 bend=field(270,140)*8+field(130,37)*1.65+field(62,12)*.38
 eye=np.zeros_like(x);pith=eye.copy()
 for i in range(20):
  u,v=rng.uniform(0,W),rng.uniform(0,H)
  r=rng.uniform(4.5,16.)
  dx=((x-u+W/2)%W-W/2)/(1.7*r)
  dy=((y-v+H/2)%H-H/2)/r
  rho=np.sqrt(dx*dx+dy*dy)
  bend-=dy*r*1.9*np.exp(-dx*dx*.23-dy*dy*.46)
  eye+=np.exp(-rho*rho*.92)*(.69+.34*np.cos(rho*18.))
  pith+=np.exp(-rho*rho*.24)*np.sin(22*rho)
 z=y+bend
 phase=z*(2*pi*67/H)+warp(field(200,21),bend)*1.9
 rings=(.5+.5*np.cos(phase))**5
 fibres=warp(.55*field(42,1.2)+.29*field(93,3)+.19*field(6,1),bend)
 split=sat((warp(field(80,1.35),bend)-1.64)*2)*sat(.32+field(50,18))
 fleck=sat(field(5,1)-1.14)*sat(field(18,7))
 ray=sat(warp(field(35,1.55),bend)-1.45)
 t=.55+.105*field(210,35)+.09*fibres-.135*rings-.31*eye-.46*split-.14*fleck+.1*pith+.16*ray
 pack('oak',t,.54+.12*fibres+.29*split+.13*rings-.16*ray,.36*fibres-.35*rings-.78*split-.14*fleck-.19*eye+.15*ray,.45)
def pitch():
 # Cracked old paint over caulking, salt bloom and rubbed high spots.
 tide=field(145,50)*.4+.19*field(36,24)+.115*field(11,7)+.061*field(2)
 scales=sat((tide-.25)*11)
 edge=np.exp(-((tide-.25)*14)**2)
 runs=field(3.7,82)*.17+field(1,20)*.095
 flakes=field(14,2)*.12+field(4,1)*.061
 checks=sat((abs(field(21,18))-.042)*-22)*sat(.57+field(21,15))
 salt=sat(.34+field(41)*.27+runs+flakes+.11*field(2))
 pack('pitch',.48+flakes*.76+.12*scales+.19*edge-.32*checks+.21*runs,salt,.45*scales+.2*edge-.46*checks+flakes+salt*.1,.64)
def iron():
 forge=.55*field(57)+.27*field(14)+.13*field(4)+.1*field(1)
 pit=sat((field(2.1)+.34*field(12)-1.55)*1.5)
 rust=sat((.38*field(23,80)+.26*field(13)+.21*field(4)+.135*field(1.6)+.15*field(2,40)-.12)*2.2)
 drag=field(44,1.2)
 scour=warp(sat((drag-1.7)*3.),field(250,96)*18)*sat(field(87,31)+.2)
 t=.52+forge*.16-.13*pit-.085*rust+.26*scour
 pack('wrought iron',t,rust,.42*forge-.6*pit-.33*scour+rust*.19,.74)
def canvas():
 # Alternating raised warp and weft, slubs, worn threads and stains.
 a=(x+field(60,188)*.42)*2*pi*256/W
 b=(y+field(153,31)*.56)*2*pi*128/H
 w=np.cos(a)*np.cos(b)
 thread=.23*np.cos(2*a)+.24*np.cos(2*b)+.49*w
 tuft=.54*field(1,12)+.46*field(10,1)
 patina=.35+.16*field(39,82)+.13*field(20)+.083*field(3)
 pack('linen',.53+.14*thread+.06*tuft+.059*field(143),patina,thread+.08*tuft,.43)
with (base/'craft.tmp').open('wb') as output:
 oak();pitch();iron();canvas()
(base/'craft.tmp').replace(path)
(base/'craft.json').write_text(json.dumps(dict(version=version,size=[W,H],layers=['oak','pitch','wrought iron','linen']),indent=1))
