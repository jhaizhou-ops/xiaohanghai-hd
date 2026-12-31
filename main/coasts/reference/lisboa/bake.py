"""1700, river frontage. Positive X east, Z north. DEM for relief, hand-drawn pre-quake bank."""
from pathlib import Path
import json,random,math,csv
import numpy as np
from scipy.ndimage import map_coordinates,gaussian_filter,distance_transform_edt
from PIL import Image
from math import sin,cos,pi
base=Path(__file__).resolve().parent
atlas=base.parent/'atlas'
place=next(r for r in csv.DictReader((atlas/'sites.csv').open()) if r['id']=='P11')
lat,lon=float(place['lat']),float(place['lon'])
rand=random.Random(1700); U=rand.uniform;pick=rand.choice
tile=np.hstack([np.array(Image.open(atlas/f'data/{x}.png'),dtype='f') for x in [1943,1944]])
dem=gaussian_filter(tile[:,:,0]*256+tile[:,:,1]+tile[:,:,2]/256-32768,.79)
pix=40075016.686*cos(math.radians(lat))/2**20
cx=((lon+180)/360*4096-1943)*256-.5
cy=((1-math.asinh(math.tan(math.radians(lat)))/pi)*2048-1569)*256-.5
sx,sz=.19,.19
def bank(x):
 return np.interp(x,[-660,-370,-188,-125,-96,-78,-46,-31,-15,15,48,81,117,151,177,246,360,660],[109,116,130,131,140,138,149,149,157,157,163,171,182,197,218,266,305,424])
def height(x,z):
    y=map_coordinates(dem,[cy-(z-157)/(sz*pix),cx+x/(sx*pix)],order=1,mode='nearest')
    d=z-bank(x)
    t=np.clip((d-3)/34,0,1)
    hills=1.63+.016*np.maximum(d,0)+np.clip(y-9,0,180)*.272*t*t*(3-2*t)
    # Low alluvial terrace of the Terreiro, before the city rises to the north.
    outside=np.maximum(np.abs(x+6)-31,np.abs(z-180)-20)
    ramp=np.clip(outside/10.,0,1)
    return np.where(z>=157,1.93+(hills-1.93)*ramp*ramp*(3-2*ramp),hills)
def land(x,z):return float(height(np.array([x]),np.array([z]))[0])
Z,X=np.mgrid[:512:.5,-512:512:.5]
H=height(X,Z)
edge=Z-bank(X)
D=(distance_transform_edt(edge<0)-distance_transform_edt(edge>=0))*.5
# Finalise the distance chart once the river steps and tower are placed.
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
        if floors and j==0 and not upper:fronts.joinery(globals(),x,z,w,d,b,h,floors,r,count,family)
    if cap:face(q[::-1],c,24 if floors else k)
import eaves
eaves.init(globals())
roof=eaves.roof
def pole(x,z,y,h,r,c=timber):
    box(x,z,r,r,y,y+h,c)
import skyline,slopes
import quarters
tree=quarters.tree
# Triangulate the terrain in strips parallel to the old embankment.
xs=np.arange(-660,661,2)
depths=np.r_[np.arange(0,225,2),np.arange(226,450,6)]
xx,dep=np.meshgrid(xs,depths);zz=dep+bank(xx);yy=height(xx,zz)
dy,dx=np.gradient(yy,depths,xs);dx-=dy*np.gradient(bank(xs),xs)
L=np.sqrt(1+dx*dx+dy*dy)
ground=np.stack([xx,yy,zz,-dx/L,1/L,-dy/L],-1).reshape(-1,6)
G=np.tile([.328,.378,.171],(len(ground),1))
G*=1+.178*np.sin(ground[:,0:1]*.172+ground[:,2:3]*.194)+.081*np.cos(ground[:,2:3]*.19)
V0=np.c_[ground,G,np.full(len(ground),25)]
import visibility
I0=visibility.terrain(V0,xx.shape)
for x in np.arange(-660,660,4):
    a,b=bank(x),bank(x+4)
    face([(x,-4,a),(x,1.68,a),(x+4,1.68,b),(x+4,-4,b)],stone,23)
    box(x+2,(a+b)/2,math.hypot(4,b-a)+.02,.51,1.55,1.87,limestone,24,math.atan2(b-a,4))
# Spatial reservations keep the landmarks and public spaces legible.
blocks=[];num=0
def reserve(x,z,w,d):blocks.append((x,z,w*.5,d*.5))
def occupied(x,z,w,d):return any(abs(a-x)<u+.5*w and abs(b-z)<v+.5*d for a,b,u,v in blocks)
def platform(x,z,w,d,y,c=stone):
    box(x,z,w,d,min(-.5,y-8),y,c,23)
    box(x,z,w+.12,d+.12,y-.21,y+.02,limestone,40 if w>40 and z==177 else 24)
def home(x,z,w,d,b,n,r=0,palace=False):
    global num
    num+=1
    color=pick([(.99,.919,.798),(.938,.813,.643),(.93,.859,.744),(.896,.723,.479),(.86,.686,.557),(.988,.94,.84),(.847,.819,.73)])
    c=ivory if palace else tint(color,U(.79,1.08))
    top=b+n*(1.49 if palace else U(1.14,1.425))
    if not palace:
        top=b+(top-b)*(.98+.096*sin(x*.31+z*.176)+.093*cos(x*2.29-z*.5))
    # Step down to the lowest exposed corner on steep ground.
    low=min(at(xx,zz) for xx,_,zz in rect(x,z,w,d,b,r))
    box(x,z,w,d,min(b-3,low-.51),b,stone,23,r,cap=False)
    if not palace:
        # Local mineral washes. Pick a family per address, independent of LOD.
        c=tuple(np.array(c)*random.Random(round(z*234+x*761)).choice(
           [(1.,1.,1.),(.864,.913,.882),(1.,.856,.748),(.994,.94,.932),(.829,.925,.992),(.961,.78,.82)]))
    if not palace:
        c,_=skyline.palette(x,z,c,(1.,1.,1.))
    r2=r if w>d or palace else r+pi/2
    c2=tint(pick([(.612,.262,.153),(.526,.242,.138),(.523,.197,.118),(.694,.343,.206),(.452,.224,.163),(.37,.208,.15)]),U(.73,1.12))
    _,c2=skyline.palette(x,z,c,c2)
    roofRise=U(.24,.445)*min(d,w)
    profile=None
    if not palace and 2.55<min(w,d) and max(w,d)<9.:
        c,c2,roofRise,r2,profile=slopes.house(x,z,w,d,b,n,r,c,c2,roofRise)
    if not palace and parcels.infill(globals(),x,z,w,d,b,top,n,r,c,c2):
        # Consume the address's chimney decision even when the house is split.
        if abs(x)<235 and z<309:U(0,1)
        return top
    Xh,Zh,Wh,Dh=fronts.storeys(globals(),x,z,w,d,b,top,n,r,c,palace,c2)
    box(Xh,Zh,Wh+.21,Dh+.21,top-.161,top+.018,limestone if palace else tint(c,.51),24,r)
    roof(Xh,Zh,Wh if r==r2 else Dh,Dh if r==r2 else Wh,top,roofRise,c2,r2,profile=profile,coat=c)
    if Wh==w:
        quarters.detail(x,z,w,d,b,top,n,r,c)
        quarters.frontage(x,z,w,d,b,top,n,r,c)
    if abs(x)<235 and z<309 and U(0,1)<.64 and z<235:
        slot=random.Random(round(x*6781+z*8121)).choice([-.335,-.146,.105,.28])
        a=Xh+Wh*slot*cos(r)
        e=Zh+Wh*slot*sin(r)
        eaves.chimney(a,e,top,r,roofRise*.715+random.Random(round(a*391)).uniform(.86,1.55))
    return top
def steeple(x,z,b,w,h,c,mode):
    box(x,z,w,w,b-.48,b+h,c,23 if mode=='fort' else 22 if mode=='royal' else 20,0,3 if mode!='fort' else 0)
    for g in [.09,.8,.98]:
        y=b+h*g
        box(x,z,w+.33,w+.33,y-.21,y+.084,limestone)
    if mode=='fort':
        for j in range(4):
            for k in range(3):
                a=(k-1)*w*.33
                u,v=[(a,-w*.45),(w*.45,a),(a,w*.45),(-w*.45,a)][j]
                box(x+u,z+v,w*.17,w*.17,b+h-.02,b+h+.61,c,23)
        return
import stonework as sw
sw.init(globals())
import details
details.init(globals())
quarters.init(globals())
clay=sw.clay
reserve(-6,179,69,53)
sw.palace()
# hill fortress with parapets and projections
x,z=74,290
b=max(at(x+i,z+j) for i in [-13,0,13] for j in [-7,0,7])+.55
reserve(x,z,49,30)
platform(x,z,37,17,b)
for u,v,w,d in [(0,-8,36,1),(0,8,36,1),(-17,0,1,16),(17,0,1,16)]:
    box(x+u,z+v,w,d,b,b+4.9,stone,23)
    for k in range(round(max(w,d)/1.18)):
        t=k*1.18-max(w,d)*.5
        box(x+u+(t if w>d else 0),z+v+(t if d>w else 0),.61,.61,b+4.85,b+5.54,stone,23)
for a,v in [(-17,-8),(-7,-8),(6,-8),(17,-8),(-17,8),(17,8)]:
    steeple(x+a,z+v,b,4.23,U(7.8,11.12),stone,'fort')
home(x,z,14,7,b,4)
for i in range(9):tree(53+i*5.2,277-rand.random()*2,True)
# Sé, Carmo, São Vicente and hillslope parishes.
for x,z,w,tw in [(61,205,11,2),(-63,302,15,1),(155,322,16,2),(-128,211,11,1),(123,245,10,1),(-184,270,13,2),(16,268,8,1),(223,324,12,1),(-278,192,12,1)]:
    reserve(x,z,w+6,w*2.2)
    b=max(at(x+i,z+j) for i in [-w*.44,w*.44]for j in [-w*.73,w*.73])
    platform(x,z,w+2,w*1.8,b)
    sw.church(x,z,w,b,tw)
    for i in range(5):tree(x+w*.64,z+i*2.3-w*.48,True)
# Preserve the local street / stairs / quay relationships as one riverside quarter.
plan=json.loads((base/'plan.json').read_text())
def local(x,y):return (33+(x-302)*.085,bank(33)+3+(481-y)*.077)
reserve(33,181,26,36)
for x,y,w,d in plan['buildings']:
    a,b=local(x+w/2,y+d/2)
    if a<27 or a>43 or b<bank(a)+1:continue
    home(a,b,w*.079,d*.071,at(a,b)+.14,2)
nodes={k:local(*p[:2]) for k,p in plan['nodes'].items()}
(base/'connections.json').write_text(json.dumps(nodes,indent=2))
for a,z1,z2 in [(33,164,180),(33,180,188)]:
    for i in range(16):
        z=z1+(z2-z1)*i/16
        box(a,z,2.4,(z2-z1)/16+.02,1,at(a,z)+.17,limestone)
import bairros
bairros.init(globals())
bairros.districts()
import lanes
lanes.build(globals(),bairros)
bairros.pave()
print('secondary parcels',dict(parcels.counts))
skyline.ridge(globals(),bairros.plots)
slopes.gardens(globals(),bairros.plots,bairros.green)
# A broad stepped approach at the foot of the cathedral.
for j in range(31):
    z=191.43-j*.417
    top=max(at(61,z)+.046,at(61,205)+.38-j*.196)
    box(61,z,7.76,.423,top-2.5,top,limestone,23)
    for s in [-1,1]:box(61+3.832*s,z,.366,.429,top-2.5,top+.351,stone,23)
import wharf,market
market.init(globals())
wharf.furnish(globals())
wharf.fittings()
market.compose()
import trades
trades.load(globals())
market.contacts()
market.ensemble.save()
market.landing()
details.quayside()
wharf.bond()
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
# Hard contacts include the projecting base of the palace and four stairways.
def apron(u,v,w,l):
    x=np.abs(X-u)-w*.5
    z=np.abs(Z-v)-l*.5
    return np.sqrt(np.maximum(x,0)**2+np.maximum(z,0)**2)+np.minimum(np.maximum(x,z),0.)
D=np.minimum(D,apron(-28,169,17.3,47))
for u in [-36.36,-19.64]:
    D=np.minimum(D,np.hypot(X-u,Z-146.22)-1.436)
for u,v,w in wharf.steps:
    D=np.minimum(D,apron(u,v-1.711,w*1.68,4.46))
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
assert len(wharf.ranges)==24
berths=np.array(wharf.boats[:24],dtype='<f4')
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
print('buildings',num,'vertices',len(v),'elevation range',yy.min(),yy.max(),'castle ground',at(74,290))
