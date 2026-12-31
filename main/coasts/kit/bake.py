"""Shared city baker. One cold process per port isolates deterministic RNG,
geometry registries and source-specific modules from other cities."""
from base import *
import math,random,runpy
import numpy as np
from math import sin,cos,pi
from scipy.ndimage import gaussian_filter,distance_transform_edt
from geo import Ground
cfg=project(sys.argv[1])
base=Path(sys.argv[2])
source=SRC/cfg['id']
sys.path[:0]=[str(source),str(REF/'lisboa')]
rand=random.Random(cfg['seed']);U=rand.uniform;pick=rand.choice
groundMap=Ground(cfg)
bank,height=groundMap.bank,groundMap.height
Z,X=np.mgrid[:512:.5,-512:512:.5]
H=height(X,Z);edge=Z-bank(X)
D=(distance_transform_edt(edge<0)-distance_transform_edt(edge>=0))*.5
def at(x,z):
    return H[max(0,min(1023,round(z*2))),max(0,min(2047,round((x+512)*2)))]
verts=[];idx=[]
def face(v,c,k=24,uv=None):
    a=len(verts)
    if uv is None:
        x,y,z=(v[1][i]-v[0][i] for i in range(3))
        u,w,t=(v[2][i]-v[0][i] for i in range(3))
        n=(y*t-z*w,z*u-x*t,x*w-y*u)
        l=math.sqrt(sum(s*s for s in n))
        if l<1e-7:return
        uv=[tuple(s/l for s in n)]*len(v)
    for p,n in zip(v,uv):verts.append((*p,*n,*c,k))
    for j in range(2,len(v)):idx.append((a,a+j-1,a+j))
def tint(c,t):return tuple(v*t for v in c)
ivory=(.984,.888,.702);stone=(.676,.574,.436);limestone=(.866,.781,.64);timber=(.31,.18,.095)
def rect(x,z,w,d,y,r=0):
    co,si=cos(r),sin(r)
    return [(x+u*w*co-v*d*si,y,z+v*d*co+u*w*si)for u,v in [(-.5,-.5),(.5,-.5),(.5,.5),(-.5,.5)]]
import fronts,parcels
hidden=[]
def box(x,z,w,d,b,h,c,k=24,r=0,floors=0,upper=False,cap=True):
    p=rect(x,z,w,d,b,r);q=rect(x,z,w,d,h,r)
    for j in range(4):
        l=(j+1)%4
        a=[p[j],q[j],q[l],p[l]]
        uv=None
        if floors:
            count,family,uv=fronts.layout(x,z,w,d,b,h,floors,r,k,j,upper)
        # The river cameras all face positive Z. Omit only back walls
        # of solid, grounded boxes. Preserve the full light-space silhouette.
        t=r+j*pi/2
        back=-cos(t)>.89*abs(sin(t))
        if back and w>.05 and d>.05 and h>b and (b<11. or floors or b<min(at(xx,zz) for xx,yy,zz in p)+.042):
            hidden.extend([len(idx),len(idx)+1])
        face(a,c,k,uv)
        
    if cap:face(q[::-1],c,24 if floors else k)
import eaves
eaves.init(globals())
roof=eaves.roof
def pole(x,z,y,h,r,c=timber):
    box(x,z,r,r,y,y+h,c)
# Triangulate the terrain in strips parallel to the old embankment.
xs=np.arange(-660,661,2)
depths=np.r_[np.arange(0,225,2),np.arange(226,450,6)]
xx,dep=np.meshgrid(xs,depths);zz=dep+bank(xx);yy=height(xx,zz)
dy,dx=np.gradient(yy,depths,xs);dx-=dy*np.gradient(bank(xs),xs)
L=np.sqrt(1+dx*dx+dy*dy)
ground=np.stack([xx,yy,zz,-dx/L,1/L,-dy/L],-1).reshape(-1,6)
G=np.tile(cfg['ground'],(len(ground),1))
G*=1+.178*np.sin(ground[:,0:1]*.172+ground[:,2:3]*.194)+.081*np.cos(ground[:,2:3]*.19)
V0=np.c_[ground,G,np.full(len(ground),25)]
import visibility
I0=visibility.terrain(V0,xx.shape)
# Spatial reservations keep the landmarks and public spaces legible.
blocks=[];num=0
def reserve(x,z,w,d):blocks.append((x,z,w*.5,d*.5))
def occupied(x,z,w,d):return any(abs(a-x)<u+.5*w and abs(b-z)<v+.5*d for a,b,u,v in blocks)
def platform(x,z,w,d,y,c=stone):
    box(x,z,w,d,min(-.5,y-8),y,c,23)
    box(x,z,w+.12,d+.12,y-.21,y+.02,limestone,40 if w>40 and z==177 else 24)

import wharf,ensemble,stonework,riverboats
stonework.init(globals())
for key in ('face','box','at','bank','pole','roof','stone','limestone','ivory','timber','tint','verts','rect'):
    setattr(wharf,key,globals()[key])
# Keep the master mesh, materials and binary layouts common to all cities.
for file in ('finish.rgba','people.p32','people.tri'):
    link(base/file,REF/'lisboa'/file)
from furniture import Furnish
stage=Furnish(globals())
import scene
scene.assemble(stage)
stage.finish()
assert (base/'bays.rgba').stat().st_size==1024*512*4
# Chart-space contact shadows and lamplight. Only the selected port is resident.
az,ax=np.mgrid[0:512,0:1024].astype('f')
az=88+(az+.5)*.5;ax=(ax+.5)*.5-256
halo=np.zeros_like(az);bounce=halo.copy();occlusion=halo.copy()
for u,v in wharf.lamps:
    halo+=np.exp(-((ax-u)**2+(az-v)**2)*.112)
    bounce+=np.exp(-((ax-u)**2*.98+(az-v+1.9)**2*.017))
for berth,(u,v,l,r) in enumerate(wharf.boats):
    beam=wharf.beams[berth] if berth<len(wharf.beams) else .142
    s=(ax-u)*cos(r)+(az-v)*sin(r);t=(az-v)*cos(r)-(ax-u)*sin(r)
    occlusion+=np.exp(-((s/(l*.474))**4+(t/(l*(beam+.043)))**2))
# Contact field in the existing blue channel. The pier piles have a
# tighter footprint than the soft shadow underneath the deck.
for u,v,w,l in wharf.piers:
    s=ax-u; t=az-v
    occlusion+=.63*np.exp(-np.minimum(40,(s/(.556*w))**4+((t+.5*l)/(.562*l))**6))
    piles=np.maximum(abs(t+.5*l)-.5*l,0)+np.where((t<0)&(t>-l),abs(t-l/6*np.rint(t*6/l)),0)
    occlusion+=.58*np.exp(-((abs(s)-w*.438)/.394)**2-(piles/.424)**2)
np.stack([D,np.where(edge>=0,H,-6.)],-1).astype('f2').tofile(base/'tide.bin')
print('quay deck / stair contacts',len(wharf.piers),len(wharf.steps))
# Bake, separately bucket city and its reflection, retain ground normals across seams.
v=np.vstack([V0,verts]).astype('f')
tri=np.vstack([I0,np.array(idx)+len(V0)]).astype('u4')
assert np.isfinite(v).all() and tri.max()<len(v)
# Static courtyard and under-eave occlusion, independent from solar shadows.
from scipy.ndimage import maximum_filter
x,y,z=v[:,:3].T
i=np.clip(np.rint((x+512)*2).astype(int),0,2047);j=np.clip(np.rint(z*2).astype(int),0,1023)
top=np.zeros_like(H)
np.maximum.at(top,(j,i),y)
local=gaussian_filter(maximum_filter(top,size=6),2.6)
ao=np.exp(-.112*np.maximum(0,local[j,i]-y)-.038*np.maximum(0,gaussian_filter(local,8)[j,i]-y))
v[:,6:9]*=np.where((v[:,9]<=27)&(z<490)&(abs(x)<490),.42+.58*ao,1.)[:,None]
# The alpha channel holds an occluder height in chart space. Splat static
# wall and eave edges into the ground chart, using several mip distances at
# shading time. Keep the water and moving parts out of the height field.
shadow=np.zeros_like(az)
ids=tri[np.isin(v[tri[:,0],9],[9,20,21,22,23,24,27,32,34,53])]
for j in range(3):
    a=v[ids[:,j],:3];b=v[ids[:,j-1],:3]
    span=np.max(abs(a[:,[0,2]]-b[:,[0,2]]),axis=1)
    count=np.clip(np.ceil(span/.37).astype(int),1,96)
    step=np.repeat(count,count)
    t=(np.arange(len(step))-np.repeat(np.cumsum(count)-count,count))/step
    points=np.repeat(a,count,0)+np.repeat(b-a,count,0)*t[:,None]
    u,h,d=points.T
    ii=np.floor((u+256)*2).astype(int);jj=np.floor((d-88)*2).astype(int)
    ok=(ii>=0)&(ii<1024)&(jj>=0)&(jj<512)
    np.maximum.at(shadow,(jj[ok],ii[ok]),h[ok])
shadow=gaussian_filter(maximum_filter(shadow,2),.63)
np.clip(np.stack([halo,bounce,occlusion,shadow/48],axis=-1)*255,0,255).astype('u1').tofile(base/'harbour.rgba')
# Compact the whole shared buffer after AO is computed, before all passes.
leaf_mask=v[tri[:,0],9]==9
opaque=tri[~leaf_mask]
sun,mirror=visibility.simplify(v,opaque)
# Drop the underside of the inland terrain from the river mirror. Its
# reflection is hidden by the embankment. Keep tall landmarks and close
# silhouettes, including foliage, and retain the full direct pass.
p0=v[mirror,:3]
depth=(p0[:,:,2]-bank(p0[:,:,0]))
limit=np.where(v[mirror[:,0],9]==25,11.,22.+p0[:,:,1].max(1)*4.7)
mirror=mirror[depth.min(1)<limit]
leaves=tri[leaf_mask]
p0=v[leaves,:3]
depth=p0[:,:,2]-bank(p0[:,:,0])
nearLeaves=leaves[depth.min(1)<27.]
print('reflected foliage triangles',len(nearLeaves))
mirror=np.vstack((mirror,nearLeaves))
keep=np.ones(len(tri),bool)
keep[len(I0)+np.array(hidden,dtype=int)]=False
print('hidden rear triangles omitted',len(hidden))
tri=tri[keep]
# Encode a berth in the exact integer range of half-precision tags, after
# the offline filters have finished using the base material numbers.
assert 1<=len(wharf.ranges)<=24 and len(wharf.ranges)==len(wharf.boats)
berths=np.array(wharf.boats,dtype='<f4')
berths.tofile(base/'berths.bin')
for i,(a,b) in enumerate(wharf.ranges):
    k=v[len(V0)+a:len(V0)+b,9]
    assert len(k) and np.isin(k,[28,35]).all()
    k+=64*(i+1)
used=np.unique(np.r_[tri.ravel(),sun.ravel(),mirror.ravel()])
remap=np.empty(len(v),dtype='u4');remap[used]=np.arange(len(used))
tri=remap[tri];sun=remap[sun];mirror=remap[mirror];v=v[used]
# Only color and material ID are half precision. Preserve world, UV and
# skeleton data exactly, including the quantized slope inside an actor's root.
packed=np.empty(len(v),dtype=[('geometry','<f4',6),('tint_kind','<f2',4)])
packed['geometry']=v[:,:6];packed['tint_kind']=v[:,6:]
assert packed.dtype.itemsize==32 and np.array_equal(packed['tint_kind'][:,3],v[:,9])
assert np.isfinite(packed['tint_kind']).all()
print('vertex bytes',v.nbytes,'to',packed.nbytes,'max color error',abs(v[:,6:9]-packed['tint_kind'][:,:3]).max())
packed.tofile(base/'cape.p32')
def save(t,name,bounds):
    assert t.dtype==np.dtype("u4") and t.max()<len(v)
    p=v[t,:3]
    # River-facing cameras: resolve fine horizontal cells on the near bank.
    # Consecutive x-ranges in each depth band coalesce to one Metal draw.
    x,z=p.mean(1)[:,[0,2]].T
    if name=='casters.idx':
        grid=np.floor(np.column_stack((z,x))/48).astype(int)
    else:
        near=z<240
        band=np.where(near,np.floor(z/32),1000+np.floor((z-240)/64))
        grid=np.column_stack((band,np.floor(x/np.where(near,16,32)))).astype(int)
    _,k,n=np.unique(grid,axis=0,return_inverse=True,return_counts=True)
    order=k.argsort(kind='stable');q=np.r_[0,np.cumsum(n)]
    out=[]
    for i,j in zip(q,q[1:]):
        a=p[order[i:j]]
        # Animated foliage, boats, cloth and strolling figures may reach
        # beyond the static tile on either side. Keep conservative bounds.
        tags=v[t[order[i:j],0],9]
        walking=np.any((tags==38)|((tags>=41)&(tags<=44)))
        fabric=np.any((tags>=46)&(tags<=54))
        pad=np.array([3.89 if walking else .49 if np.any(tags==9) else 0.,
                      .21 if fabric else .14 if walking or np.any((tags==28)|(tags==35)|(tags==45)) else 0.,
                      .32 if walking or fabric else .23 if np.any((tags==9)|(tags==29)) else 0.])
        if np.any(tags>=64):pad=np.maximum(pad,[2.1,4.94,2.1])
        out.append((i*3,(j-i)*3,*(a.min((0,1))-pad),*(a.max((0,1))+pad)))
    np.asarray(out,'f').tofile(base/bounds);t[order].tofile(base/name)
    print(name,len(t),'triangles',len(out),'tiles')
leaf=v[tri[:,0],9]==9
save(tri[leaf],'trees.idx','trees.tiles')
tri=tri[~leaf]
save(tri,'cape.idx','tiles.bin')
save(sun,'casters.idx','casters.tiles')
save(mirror,'mirror.idx','mirror.tiles')

print('vertices',len(v),'elevation range',yy.min(),yy.max())
write(base/'metrics.json',dict(id=cfg['id'],triangles=len(tri),trees=int(leaf_mask.sum()),casters=len(sun),mirror=len(mirror),vertices=len(v),people=len(ensemble.actors),boats=len(wharf.boats),dem=groundMap.tiles,counts=stage.stats))
