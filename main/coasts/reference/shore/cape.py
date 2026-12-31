"""An invented Atlantic roadstead. Bake in chart space, +z inland, +y up."""
import numpy as np
from scipy.ndimage import gaussian_filter, distance_transform_edt, map_coordinates, zoom
from scipy.spatial import Delaunay
from pathlib import Path
from math import sin,cos,pi
import random
random.seed(4120)
U=random.uniform
rng=np.random.default_rng(722)
folder=Path(__file__).resolve().parent
def sat(a): return np.clip(a,0,1)
def smooth(a,b,x):
    t=sat((x-a)/(b-a))
    return t*t*(3-2*t)
def field(shape,w):
    s=np.maximum(4,np.rint(np.array(shape)/w).astype(int))
    raw=rng.standard_normal(s,dtype=np.float32)
    return zoom(raw,np.array(shape)/s,order=3,mode='reflect')
def noise(w):return field(X.shape,w*2)
Z,X=np.mgrid[0:512:.5,-512:512:.5].astype('f')
warp=noise(24)*5+noise(7)*2+noise(2)*.7
u=X+warp
v=Z+noise(17)*4+noise(5)*1.7+noise(1.6)*.64
def d(x,z,w,l):
    return (1-np.hypot((u-x)/w,(v-z)/l))*min(w,l)
# The cape, the sandy inlet, the needle rocks and a low barrier island.
cape=np.maximum.reduce([d(-99,228,65,95),d(-158,315,128,94),d(-57,206,49,52),
                         d(-113,171,36,49),d(-289,301,104,75),d(-335,241,48,52)])
hill=np.maximum.reduce([d(-95,359,205,104),d(-4,293,153,76),d(82,259,75,65),d(145,316,48,92)])
isles=np.maximum.reduce([d(220,240,55,36),d(249,223,20,18),d(76,213,14,10),d(-258,161,11,7),
                          d(-44,138,10,9),d(-63,144,6,5),d(-28,142,5,6),d(-383,153,24,10)])
fine=noise(1.4)*.47+noise(.68)*.23
rough=noise(7)*1.3+noise(3)*.62+fine
# Cut a windward escarpment into dipping layers. The high ledge has a
# handful of broad fault planes; small displaced shelves interrupt the scarp.
joints=noise(5.6)*.86+noise(2.3)*.36+noise(.96)*.14
warp2=np.sin(.23*X+.126*Z)+.62*noise(12)
foot=cape+1.1*joints
slab=np.clip(foot*.79,0,5)+np.clip((foot-5-warp2)*2.38,0,7.7)
slab+=np.clip((foot-9.5-.91*warp2)*1.89,0,6.45)
cap=np.minimum(foot,0)+slab+.13*cape+smooth(4,19,cape)*(noise(28)*2.4+.61*noise(10))
cap+=.53*rough+.28*joints
beach=.21*hill+smooth(5,60,hill)*(10+noise(20)*2.2+noise(6)*1.2)+.22*rough
stack=.42*isles+smooth(-1,7,isles)*(4.3+noise(5)*1.36)+.48*rough
stack=np.minimum(stack,8.3+.81*warp2+.38*rough)
H=np.maximum(np.minimum(np.maximum(cap,beach),-.22*u+.018*(v-170)+4+rough*.45),stack)
H=np.minimum(H,35-.22*(u+162)+.43*rough)
H=np.maximum(H,np.minimum(stack,12+rough*.48))
H=np.maximum(H,.235*d(-207,290,63,83)+.32*rough)
H+=smooth(235,360,Z)*(8+noise(44)*7+noise(13)*2)*(1-smooth(-253,-42,X))
# The sheltered crescent: broad dry sand, a wet strand, low dunes and
# a meandering inlet. No pads or straight contours from the old quays.
inlet=smooth(-318,-268,X)*(1.-smooth(-174,-136,X))
along=X+218.
coast=207.-.0061*along**2+1.75*np.sin(.092*along)+.59*noise(11)
run=Z-coast
dunes=noise(9)*.54+.14*noise(2.83)+.51*np.sin(.38*run+.062*along)
beachH=.152*run+.025*rough+smooth(6,30,run)*(dunes+1.02)
beachH+=smooth(22.,76.,run)*(9+noise(18)*2.85+.72*rough)
channel=np.exp(-((along+8.+9.*np.sin(.093*run)+2.1*np.sin(.268*run))/7.6)**2)
beachH-=channel*(1.75+.178*np.clip(run,0,56))
beachMix=inlet*smooth(-27,-9,run)*(1.-smooth(50,93,run))
H=H*(1.-beachMix)+beachMix*beachH
# A broken granite spine plunges east, contrasting with the pale strand.
head=smooth(0,12,cape)*np.exp(-((X+107)/26)**2-((Z-168)/32)**2)
H+=head*(6.8+1.5*joints+2.2*noise(8))
# Replace a smooth knoll with narrow ridges and a sheltered saddle.
H+=smooth(4.,19.,H)*(1-beachMix)*(1.18*noise(12)+.56*noise(4))
# Tidal scour keeps both entrances open below the natural arch, then
# bends west into the cove. Do not let the independent bank seal the exit.
axis=X+141.+.28*(Z-143.)+np.maximum(Z-154.,0)*.655
scour=np.abs(axis)-9.7+.44*joints+.07*np.maximum(0,Z-154.)
H=np.minimum(H,scour+np.maximum(0,125-Z)*1.6+np.maximum(0,Z-179)*1.3)
# Expose fault terraces on the faces and fine spurs up the coastal catchments.
upland=smooth(3.,12.,H)
warpR=.29*noise(4)+.13*noise(1.23)
plane=H+.138*X+.103*Z+warpR
lip=np.arctan(3.92*np.sin(plane*2.05))*.4
H+=upland*(lip+.77*warpR-1.24*np.exp(-2.18*abs(noise(5.6))))
H=np.minimum(H,np.minimum((505-Z)*.8,(505-abs(X))*.7))
# The eastern headland has eroded into a broken spine. The tidal cuts
# continue through this chart, so spume and bathymetry follow the islets.
zone=np.s_[245:490,932:1220]
coords=[(14,181,9.6,8.3,22.8),(6,187,6.2,6.6,17.4),(23,176,6.9,7.6,8.5),
        (-8,183,4.5,4.1,9.5),(37,173,4.1,5.2,7.),(47,169,2.5,3.4,3.2),
        (11,164,2.4,3.9,3.1),(31,185,3.7,4.5,6.8)]
for xx,zz,r,l,h in coords:
    dx=X[zone]-xx;dz=Z[zone]-zz
    a=dx+.37*dz+.64*joints[zone]
    b=dz-.18*dx+.38*warp2[zone]
    edge=r*(1.-(abs(a/r)**3.2+abs(b/l)**2.4)**(1/3.05))
    split=np.exp(-abs(a-.48*b+1.28)*1.05)
    crest=h+.56*a-.23*dz+1.35*warp2[zone]+rough[zone]-4.4*split
    slab=1.4*np.tanh((a+.3*b+.37*joints[zone])*1.6)
    stackH=np.minimum(crest+slab,np.maximum(0,edge-1.32)*(h/r*2.72)+.67*edge)
    stackH-=smooth(2,4,stackH)*np.minimum(5.,np.maximum(0,2.31-a+.67*b))
    stackH+=np.clip(stackH*.16,0,1)*(.66*np.tanh(2.4*np.sin(1.68*stackH))-.82*split)
    H[zone]=np.maximum(H[zone],np.minimum(stackH+.39*rough[zone],2.14+.32*rough[zone]))
# Signed distance to the same land mask sampled by the surf shader.
def mesh(pos,norm,color,tag=0):
    v=np.empty((len(pos),10),np.float32)
    v[:,:3]=pos;v[:,3:6]=norm;v[:,6:9]=color;v[:,9]=tag
    return v
from downs import build
chalkface,cliffidx,cliffbase,clifftop=build(X,Z,H,beachMix,rough,joints,mesh=mesh,smooth=smooth)
from stacks import make
pillars,pillarIdx=make(mesh,X,Z,H,cliffbase,clifftop)
from erosion import arch
ap,an,ac,ai,cut,offset,step,roof=arch()
# Caves remain open in the chart. Project only the actual sea-level cut.
sliceXZ=np.array([(X-offset[0])/step,(Z-offset[2])/step])
footprint=map_coordinates(cut,sliceXZ,order=1,cval=-50.)
datum=np.maximum(np.maximum(H,footprint),cliffbase)
D=(distance_transform_edt(datum<0)-distance_transform_edt(datum>=0))*.5
D=gaussian_filter(D,1.65)
top=np.maximum(map_coordinates(roof,sliceXZ,order=1,cval=-32.),clifftop)
# The roof casts shade but does not displace water inside the opening.
np.stack([D,np.maximum(top,H)],axis=-1).astype('f2').tofile(folder/'tide.bin')

verts=[];faces=[]
# Adaptive triangulation concentrates samples at the tideline and on scarps.
dz,dx=np.gradient(gaussian_filter(H,.48),.5)
incline=np.hypot(dx,dz)
ao=np.exp(-.25*np.maximum(0,gaussian_filter(H,4)-H)-.065*np.maximum(0,gaussian_filter(H,16)-H))
mask=(np.abs(D)<2.5)|((incline>.58)&(Z<251)&(abs(X)<255))
rate=np.where(mask,.445,np.where((Z<276)&(abs(X)<340),.128,.023))
east=np.where((abs(D)<1.5)|((incline>1.23)&(Z<190)),.41,np.where((Z<263),.078,.013))
rate=np.where(X>110,east,rate)
j,i=np.where((rng.random(H.shape)<rate)&(H>-4))
s=(j,i)
P=np.c_[X[s],H[s],Z[s]]
surface=Delaunay(P[:,[0,2]])
idx=surface.simplices
# Fit each trunk to the rendered triangles rather than the dense source
# height field. Use a local triangle guess for the many single queries.
from scipy.spatial import cKDTree
centres=cKDTree(P[idx][:,:,[0,2]].mean(1))
mat=surface.transform
def at(x,z):
    uv=np.array([x,z]); candidates=centres.query(uv,k=9)[1]
    M=mat[candidates]
    coord=(M[:,:2]@(uv-M[:,2])[:,:,None])[:,:,0]
    valid=(coord.min(1)>=-1e-5)&(coord.sum(1)<=1.00001)
    if valid.any():
        k=valid.argmax()
        u,v=coord[k]
        return P[surface.simplices[candidates[k]],1]@[u,v,1-u-v]
    return map_coordinates(H,[[z*2],[(x+512)*2]],order=1)[0]
# Cull bridges over the bay and the empty seabed.
q=P[idx]
idx=idx[(q[:,:,1].max(1)>-2)&(np.ptp(q[:,:,0],axis=1)<15)&(np.ptp(q[:,:,2],axis=1)<15)]
rock=smooth(.38,.98,incline+.09*noise(2)+.13*noise(5))
chalk=np.c_[.73+.061*rough[s],.622+.068*rough[s],.487+.051*rough[s]]
chalk*=np.clip(.94+.091*noise(9)[s]+.05*noise(1)[s],.55,1.22)[:,None]
scrub=sat(.48+.23*noise(12)+.21*noise(3)+.11*noise(1))
leaf=np.array([.125,.213,.105])+scrub[s][:,None]*[.46,.36,.15]
albedo=leaf+(chalk-leaf)*rock[s][:,None]
sand=np.maximum((1-smooth(.4,2.6,H))*(1-rock),beachMix*(1-smooth(2.76,5.58,H+1.18*dunes)))
albedo+=(np.array([1.046,.919,.688])-albedo)*sand[s][:,None]
albedo*=ao[s][:,None]**1.47
# Weathered chalk at rock exposures, soft yellow-green on the high downs.
bright=smooth(108,153,P[:,0])
albedo*=1.+bright[:,None]*np.array([.138,.155,.143])
pasture=bright*smooth(4.,8.,P[:,1])*(1.-smooth(.34,.92,incline[s]))
meadow=np.array([.256,.337,.127])+np.clip(.53+.14*warp[s]/5+.13*rough[s],.02,1.)[:,None]*[.27,.203,.084]
albedo+=pasture[:,None]*(meadow-albedo)
terrain=mesh(P,np.c_[-dx[s],np.ones(len(i)),-dz[s]],albedo,1)
column=((P[:,0]>-23)&(P[:,0]<89)&(P[:,2]<224)&(P[:,1]>-.5))
terrain[column,9]=13
terrain[column,6:9]=np.array([.382,.332,.293])*ao[s][column,None]
archmesh=mesh(ap,an,ac,10)
parts=[terrain,archmesh];indices=[idx,ai+len(P)];count=len(P)+len(ap)
parts.append(pillars);indices.append(pillarIdx+count);count+=len(pillars)
parts.append(chalkface);indices.append(cliffidx+count);count+=len(chalkface)
print('chalk',len(chalkface),len(cliffidx))
print('arch',len(ap),len(ai))
# Fixed chart footprints also allow the verifier to isolate this manifold.
(folder/'arch.range').write_text(f"{len(P)} {len(ap)} {len(ai)}\n")
print('shore',len(P),len(idx))
# Read-only interchange data for a future external planning pass.
# Store untouched ground separately from the combined wet/dry mask.
np.savez_compressed(folder/'terrain.npz',height=H.astype('f2'),origin=np.array([-512.,0.]),spacing=.5,
                    shore_distance=D.astype('f2'),slope=incline.astype('f2'),
                    overhang=(top>np.maximum(H,0.)),crest=np.maximum(H,top).astype("f2"))
from ranges import mountains
for g,triangles in mountains(mesh):
    indices.append(triangles+count);parts.append(g);count+=len(g)
# Mesh helpers for rock faces and tapered tree trunks.
def face(p,c,tag=4):
    a=np.array(p)
    n=np.cross(a[1]-a[0],a[2]-a[0])
    n/=max(.0001,np.linalg.norm(n))
    b=len(verts)
    for v in p:verts.append((*v,*n,*c,tag))
    for i in range(2,len(a)):faces.append((b,b+i-1,b+i))
def ring(x,y,z,r,h,R,c,n=9,shag=0,tag=4):
    a=np.arange(n)*2*pi/n
    def rim(y,r):
        return [(x+r*cos(t)*U(1-shag,1+shag),y+U(-1,1)*shag*h,z+r*sin(t)*U(1-shag,1+shag)) for t in a]
    b,t=rim(y,r),rim(y+h,R)
    for i in range(n):face([b[i-1],t[i-1],t[i],b[i]],c,tag)
    face(t[::-1],c,tag)
from habitat import populate
stones=populate(at,face,ring,verts,faces,D,H,beachMix,ap,an)

# Bake local contact shade under foliage and outcrops.
details=np.asarray(verts)
xz=(details[:,[2,0]]*2+[0,1024]).astype(int)
height=H.copy()
np.maximum.at(height,tuple(xz.T),details[:,1])
# Occlusion from sparse rock and crown vertices fills each footprint.
from scipy.ndimage import maximum_filter
height=np.maximum(H,gaussian_filter(maximum_filter(height,5),1.53))
for w,amt in [(1.5,.144),(6,.069)]:
    terrain[:,6:9]*=np.exp(-amt*np.maximum(0,gaussian_filter(height,w)[s]-P[:,1]))[:,None]
details[:,6:9]*=np.exp(-.13*np.minimum(4.2,np.maximum(0,height[tuple(xz.T)]-details[:,1])))[:,None]
# A topographic light field combines near terrain, overhangs, trees
# and rocks. Bake sky visibility and occlusion from three angles. Sampled
# at native surface coordinates, independent of camera motion.
from canopy import bake
bake(folder,H,top,details,an,ap)
loose=stones.save(count,folder,np.vstack([*parts,details]))
parts.append(details);indices.append(np.asarray(faces)[~loose]+count)
V=np.vstack(parts).astype('f');I=np.vstack(indices).astype('uint32')
assert I.max()<len(V) and np.isfinite(V).all()
V.tofile(folder/'cape.vtx')
print('total',len(V),len(I))
# Seed surf outside the zero contour, culling inland bays. Each seed drives
# several ballistic drops. Store the horizontal face normal for rebound.
gz,gx=np.gradient(D,.5)
j,i=np.where((D>.84)&(D<1.72)&(gz<-.2)&(Z<300)&(beachMix<.68))
surf=np.c_[X[j,i],Z[j,i],gx[j,i],gz[j,i]].astype('f')
surf[::3].tofile(folder/'surf.bin')
# Spatially bin indices for inexpensive frustum rejection. Store exact bounds.
# Keep alpha-tested leaf fragments off the opaque terrain pipeline.
foliage=V[I[:,0],9]==9
I[foliage].tofile(folder/'trees.idx')
I=I[~foliage]
print('leaf triangles',foliage.sum(),'opaque triangles',len(I))
tri=V[I,:3]
nodes=np.floor(tri.mean(1)[:,[0,2]]/64).astype('i')
_,key=np.unique(nodes,axis=0,return_inverse=True)
order=np.argsort(key,kind='stable')
off=np.r_[0,np.cumsum(np.bincount(key))]
bounds=[]
for a,b in zip(off,off[1:]):
    t=tri[order[a:b],:]
    bounds.append([a*3,(b-a)*3,*t.min((0,1)),*t.max((0,1))])
np.asarray(bounds,dtype='f').tofile(folder/'tiles.bin')
I[order].tofile(folder/'cape.idx')
print(len(bounds),'tiles',len(surf[::3]),'surf sites')
# The reflection is 512x288 before its roughness mip. Collapse small edges
# there only. Reuse full mesh points, preserving the main view and depth.
vkey=np.floor(V[:,:3]/[4.1,2.6,4.1]).astype('i')
_,representative,inv=np.unique(vkey,axis=0,return_index=True,return_inverse=True)
# A far ridge cannot reflect into a near-shore lobe beyond the shelf.
ref=np.vstack((I[tri[:,:,2].min(1)<499.],np.fromfile(folder/'talus.idx','u4').reshape(-1,3)))
reduced=representative[inv[ref]]
keep=(reduced[:,0]!=reduced[:,1])&(reduced[:,0]!=reduced[:,2])&(reduced[:,1]!=reduced[:,2])
mirror=reduced[keep].astype('uint32')
mirror.tofile(folder/'mirror.idx')
print(len(mirror),'reflected triangles')
