"""Sea arch from a closed 3D density field, with a consistent waterline cut."""
import numpy as np
from scipy.ndimage import map_coordinates, gaussian_filter, label, binary_fill_holes

def arch():
    step=.625
    origin=np.array([-183.,-7.5,111.])
    f=np.indices((151,74,110),dtype='f')*step+origin[:,None,None,None]
    x,y,z=f
    rng=np.random.default_rng(1709)
    def noise(scale):
        grid=rng.standard_normal(tuple((np.array(x.shape)*step/scale).astype(int)+5),dtype='f')
        return map_coordinates(grid,1+(f-origin[:,None,None,None])/scale,order=1)
    fracture=noise(4.1)+.53*noise(1.89)+.29*noise(.91)
    # Oblique, jointed beds cut by an asymmetric surf tunnel. Field
    # positive in rock. The opening only cuts the parts below the roof.
    q=x+141.+.28*(z-143.)+.41*fracture
    w=z-142.-.18*(x+141.)+np.sin(x*.24)*1.68
    dip=y+.186*q-.12*w+.33*fracture
    # Alternating projecting benches and weaker rock, with unequal
    # thickness. Coordinate the fracture geometry with the material field.
    layer=y+.142*q-.076*w+.145*fracture
    relief=np.zeros_like(x)
    joints=np.zeros_like(x)
    for strike,lean,cut,width,low,high in [
        (-21,.14,1.72,.79,2,23),(-16,-.14,1.32,.87,0,10),
        (-11,.29,1.95,.96,8,25),(-7,.13,1.24,.82,13,23),
        (-1,-.164,1.68,.81,8,27),(5,.06,2.11,.99,11,25),
        (11,-.083,1.61,1.11,0,19),(15,.14,2.24,.96,5,25),(24,-.083,1.45,.83,4,29)]:
        r=np.abs(q-strike+lean*y+.163*w+.072*fracture)
        active=np.clip((layer-low)*.61,0,1)*np.clip((high-layer)*.65,0,1)
        joints=np.maximum(joints,cut*np.maximum(0,1.-r/width)*active)
    for contact,offset in [(1.6,-.77),(3.24,1.04),(5.4,-.82),(7.3,.32),
                           (10.1,.68),(12.8,-1.16),(14.3,.91),(17.5,-.73),
                           (19.06,.48),(20.15,-.66),(22.61,.58)]:
        relief+=offset*np.clip(.5+(layer-contact)*2.33,0,1)
    def join(a,b,r):return np.minimum(a,b)-np.maximum(r-np.abs(a-b),0)**2/(4*r)
    block=noise(2.39)*.26+noise(5.1)*.34
    relief+=.44*np.tanh(block*3.6)
    toe=np.clip((3.5-y)*.72,0,3.7)
    crest=22.3+.145*q-.021*w*w+.43*fracture
    crest-=1.54*np.clip((q+16.)*.62,0,1)
    crest+=2.16*np.clip((q-3.)*.41,0,1)
    crest-=.61*joints
    # Intersect oblique fracture planes to form a wedge at the buttress.
    front=9.46+.057*q+relief-joints+.27*fracture
    front-=np.clip(.282*(y-7.4)+.296*(q+12.),0,3.14)*np.clip((-q-4.)*.46,0,1)
    front-=1.6*np.exp(-((y-1.45)*.77)**2)
    wall=join(w+front+toe,10.6-w+.13*relief,.74)
    wall=join(wall,6.86+.38*(q+16.9)+w-.094*(y-11),.42)
    west=25.8+q-.13*y+.46*toe+relief-.44*joints
    west-=2.82*np.clip((layer-9.05)*1.16,0,1)
    west-=1.18*np.exp(-((y-1.5)/.91)**2)
    rock=join(join(wall,crest-y,.51),join(west,32.-q+.13*y,.92),.66)
    # A sloping crown with a localized roof-fall, not a circular bore.
    left=-q-11.39+.142*y+.63*relief+.37*fracture
    right=q-11.95+.103*y+.4*relief
    roof=y-14.97+.164*q+.173*abs(w)
    roof-=1.35*np.clip((q+7.)*.85,0,1)*np.clip((3.-q)*.79,0,1)
    cornerL=.604*y-.87*q-13.36+.064*w+.46*fracture
    cornerR=.77*y+.66*q-13.68-.093*w+.34*fracture
    cut=np.maximum.reduce([roof,left,right,cornerL,cornerR])
    cut=join(-cut,-(y-.088*q-14.3+.55*block),.72)*-1.
    F=join(rock,cut,.52)
    F=join(F,y+4.1,1.09)+.46*fracture
    xyz,norm,tri,vertex,F=surface_net(F,origin,step,.72,True)
    # Cut recessed courses in the exposed faces without changing adjacency.
    bed=xyz[:,1]+xyz[:,0]*.186-.12*xyz[:,2]
    # Locally faceted ledges; retain topology by displacing the
    # indexed shell and evaluating area-weighted normals afterwards.
    band=np.tanh(3.3*np.sin(bed*1.21+.36*np.sin(xyz[:,0]*.57)))
    bevel=(band*.063+.016*np.sin(4.9*bed))*(1.-abs(norm[:,1]))
    xyz+=norm*bevel[:,None]*np.clip(xyz[:,1]/1.5,0,1)[:,None]
    facepoints=xyz[tri]
    area=np.cross(facepoints[:,1]-facepoints[:,0],facepoints[:,2]-facepoints[:,0])
    area*=np.where((area*norm[tri[:,0]]).sum(1)<0,-1,1)[:,None]
    smooth=np.zeros_like(norm)
    for j in range(3):np.add.at(smooth,tri[:,j],area)
    smooth/=np.maximum(.0001,np.linalg.norm(smooth,axis=1,keepdims=True))
    norm=.41*norm+.59*smooth
    norm/=np.maximum(.0001,np.linalg.norm(norm,axis=1,keepdims=True))
    tint=np.c_[np.full(len(norm),.779),np.full(len(norm),.627),np.full(len(norm),.456)]
    # Ambient occlusion near the tunnel walls and a thin grassy cap.
    ao=np.ones(len(norm))
    # Local cavities from the same signed field, including overhanging lips.
    for distance in (1.25,3.45,7.2):
        sample=map_coordinates(F,(vertex+norm*distance).T,order=1,cval=-50)
        ao*=1.-.215*np.clip(1+sample/(distance*step),0,1)
    for h in (2,5,9):
        ao-=.168*(map_coordinates(F,vertex.T+np.array([[0,h,0]]).T,order=1,cval=-1)>0)
    grass=np.clip((norm[:,1]-.56)*3,0,1)*np.clip((xyz[:,1]-14)/5,0,1)
    tint+=(np.array([.34,.409,.15])-tint)*grass[:,None]
    beds=xyz[:,1]*.73+xyz[:,0]*.164-xyz[:,2]*.096
    mineral=.93+.08*np.sin(beds)+.043*np.cos(beds*3.14)
    # Bands of pale sandstone sit on heavier, darker beds.
    cycle=xyz[:,1]+xyz[:,0]*.186-.12*xyz[:,2]
    ash=np.clip(.5+.5*np.sin(.79*cycle+.43*np.sin(.62*xyz[:,0])),0,1)
    tint*=ao[:,None]*mineral[:,None]*(.83+.28*ash[:,None])
    tint+=np.outer(ash**4,[.045,.048,.047])
    return xyz,norm,tint,tri,F[:,12,:],origin,step,np.max(np.where(F>0,y,-32.),axis=1)


def surface_net(F,origin,step,blur,fit_planes=False):
    # Remove isolated chips and resolve alternating signs on the same
    # voxel face. Ambiguous faces otherwise create four-way mesh edges.
    unfiltered=F
    F=gaussian_filter(F,blur)
    x=F
    labels,_=label(F>0)
    largest=np.bincount(labels.ravel())[1:].argmax()+1
    inside=binary_fill_holes(labels==largest)
    F=np.where(inside,np.abs(F),-np.abs(F))
    for attempt in range(12):
        conflicts=0
        for ax,ay in [(0,1),(1,2),(0,2)]:
            b=np.roll(F,-1,ax);c=np.roll(F,-1,ay);d=np.roll(c,-1,ax)
            checker=((F>0)==(d>0))&((b>0)==(c>0))&((b>0)!=(F>0))
            loc=np.argwhere(checker)
            if not len(loc):continue
            conflicts+=len(loc)
            squares=loc[:,None,:]+np.array([[0,0,0],np.eye(3,dtype=int)[ax],np.eye(3,dtype=int)[ay],np.eye(3,dtype=int)[ax]+np.eye(3,dtype=int)[ay]])[None,:,:]
            values=F[tuple(squares.transpose(2,0,1))]
            pick=abs(values).argmin(1)
            indices=tuple(squares[np.arange(len(loc)),pick].T)
            F[indices]=np.where(F[indices]<0,.34,-.34)
        if not conflicts:break
    assert not conflicts
    assert all(np.all(np.take(F,[0,-1],axis=n)<0) for n in range(3))
    # Surface nets, one shared vertex per intersected cell. Emit one
    # indexed quad for each crossed grid edge, keeping both sides closed.
    cnt=np.zeros_like(x);points=np.zeros((*x.shape,3),dtype='f')
    quads=[]
    basis=np.eye(3,dtype=int)
    for k in range(3):
        other=np.roll(F,-1,axis=k)
        edges=np.argwhere((F>=0)!=(other>=0))
        a=F[tuple(edges.T)];b=other[tuple(edges.T)]
        p=edges+(a/(a-b))[:,None]*basis[k]
        u,v=basis[(k+1)%3],basis[(k+2)%3]
        corners=np.stack([edges,edges-u,edges-u-v,edges-v],axis=1)
        for cell in corners.transpose(1,0,2):
            cnt[tuple(cell.T)]+=1
            points[tuple(cell.T)]+=p
        corners[a<0]=corners[a<0,::-1]
        quads.append(corners)
    lookup=np.full(x.shape,-1,dtype='i4')
    lookup[cnt>0]=np.arange(np.count_nonzero(cnt))
    vertex=points[cnt>0]/cnt[cnt>0,None]
    qids=lookup[tuple(np.concatenate(quads).transpose(2,0,1))]
    tri=qids[:,[0,1,2,0,2,3]].reshape(-1,3)
    if fit_planes:
        # Fit a vertex to the tangent planes at each crossing. The
        # Tikhonov term anchors planar cells to their edge centroid.
        A=np.zeros((len(vertex),3,3));b=np.zeros_like(vertex)
        derivatives=np.gradient(.65*unfiltered+.35*F)
        for k in range(3):
            other=np.roll(F,-1,axis=k)
            e=np.argwhere((F>=0)!=(other>=0))
            h=F[tuple(e.T)];r=other[tuple(e.T)]
            p=e+(h/(h-r))[:,None]*basis[k]
            normals=np.stack([map_coordinates(d,p.T,order=1) for d in derivatives],axis=1)
            normals/=np.maximum(1e-9,np.linalg.norm(normals,axis=1,keepdims=True))
            outer=normals[:,:,None]*normals[:,None,:]
            u,v=basis[(k+1)%3],basis[(k+2)%3]
            for at in (e,e-u,e-u-v,e-v):
                ids=lookup[tuple(at.T)]
                np.add.at(A,ids,outer)
                np.add.at(b,ids,normals*np.sum(normals*p,axis=1)[:,None])
        fit=np.linalg.solve(A+.18*np.eye(3),(b+.18*vertex)[:,:,None])[:,:,0]
        cell=np.argwhere(cnt>0)
        vertex=.32*vertex+.68*np.clip(fit,cell+.04,cell+.96)
        shading=.46*unfiltered+.54*F
    else:shading=F
    norm=-np.stack([map_coordinates(n,vertex.T,order=1) for n in np.gradient(shading)],axis=1)
    norm/=np.maximum(.0001,np.linalg.norm(norm,axis=1,keepdims=True))
    xyz=origin+vertex*step
    return xyz,norm,tri,vertex,F
