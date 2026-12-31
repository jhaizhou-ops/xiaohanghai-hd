"""Offline, bounded-error terrain and separate passes for the port.
Keep the full-resolution apron where feet, boulders and stairs touch it."""
import numpy as np
from scipy.spatial import Delaunay
def terrain(vertices,gridshape):
    ids=np.arange(len(vertices)).reshape(gridshape)
    x,h,z=vertices[:,:3].T
    depth=np.rint(z-z[:gridshape[1]][None,:].repeat(gridshape[0],axis=0).ravel())
    # Triangulate the strips in parameter space. All boundary vertices remain
    # in the convex hull. Preserve the original apron connectivity.
    # Keep the first 18 units of quay exact. Fit the remaining lower
    # hillside to tighter error bounds than the remote terrain.
    rows=9
    apron=ids[:rows,:-1].ravel();n=gridshape[1]
    near=np.vstack([np.c_[apron,apron+n,apron+1],np.c_[apron+1,apron+n,apron+n+1]])
    finite=ids[rows:]
    sel=np.zeros_like(finite,bool)
    sel[::5,::6]=True
    sel[0,:]=sel[-1,:]=True;sel[:,0]=sel[:,-1]=True
    pt=np.stack([x,depth],axis=1)
    targets=pt[finite.ravel()]
    eps=.117+.00128*depth[finite]+.0017*np.maximum(0,np.abs(x[finite])-234.)
    eps=np.where(depth[finite]<46,.049+.00065*depth[finite],eps)
    for _ in range(12):
        use=finite[sel]
        field=Delaunay(pt[use])
        key=field.find_simplex(targets,tol=1e-8)
        assert key.min()>=0
        # Measure vertical error at the original world XZ positions. Include
        # the bank curvature; a coarse triangle must not cover a ravine.
        T=use[field.simplices]
        a,b,c=T[key].T;d=finite.ravel()
        s=(x[b]-x[a])*(z[c]-z[a])-(z[b]-z[a])*(x[c]-x[a])
        u=((x[d]-x[a])*(z[c]-z[a])-(z[d]-z[a])*(x[c]-x[a]))/s
        v=((x[b]-x[a])*(z[d]-z[a])-(z[b]-z[a])*(x[d]-x[a]))/s
        error=np.abs(h[a]+u*(h[b]-h[a])+v*(h[c]-h[a])-h[d]).reshape(sel.shape)
        bad=(error>eps)&~sel
        if not bad.any():break
        # Add the single worst original sample in each failing triangle.
        order=np.argsort(-error.ravel());order=order[bad.ravel()[order]]
        keep=np.unique(key[order],return_index=True)[1]
        sel.ravel()[order[keep]]=True
    lower=error[depth[finite]<46]
    print('lower town height error max',lower.max())
    assert lower.max()<.08
    assert not bad.any() and np.isfinite(error).all()
    a,b,c=T.T
    assert np.all((x[b]-x[a])*(z[c]-z[a])-(z[b]-z[a])*(x[c]-x[a])>0)
    print('terrain triangles',len(near)+len(T),'apron',len(near),'errors P50/95/max',np.percentile(error,[50,95,100]).round(4))
    return np.vstack((near,T[:,::-1]))
def simplify(v,tri):
    # Each triangle belongs to one material. No material split is needed for
    # the opaque light-depth pass. Reuse one index at a shared XYZ corner.
    pos=v[tri,:3];a,b,c=pos.transpose(1,0,2)
    d=np.cross(b-a,c-a)
    area=np.linalg.norm(d,axis=-1)*.5
    tag=v[tri[:,0],9]
    land=tag==25
    roof=np.isin(tag,[20,21,22,32])
    # Below the shadow-map texel: retain long quays, walls and roof planes.
    # Thin moving figures are excluded in sunMapV too.
    span=np.max(np.ptp(pos,axis=1),axis=1)
    dynamic=(tag==38)|((tag>=41)&(tag<=44))
    cast=(land|roof|(area>.073)|((area>.013)&(span>1.24)))&~dynamic
    # Shadow lookup only covers projected chart z=46..366.
    cast &= pos[:,:,2].min(1)<512
    sun=tri[cast]
    # The mirror pass is 512x288 and already mip filtered. Narrow planks,
    # distant alleys and minor projection details are below that footprint.
    near=pos[:,:,2].min(1)<224
    mirror=((land & (pos[:,:,2].min(1)<221)) | roof |
        (np.isin(tag,[23,24,27,34,40,53]) & (area>np.where(near,.53,1.31))) |
        ((tag==28)&(area>.029)) | ((tag==35)&(area>.013)))
    mirror &= pos[:,:,2].min(1)<310
    _,rep,inv=np.unique(v[:,:3],axis=0,return_index=True,return_inverse=True)
    # Only positions are read here. Reject a coincident actor vertex if any.
    candidate=rep[inv[sun]]
    k=v[candidate,9]
    sun=np.where((k==38)|((k>=41)&(k<=44)),sun,candidate)
    print('shadow unique',len(np.unique(sun)),'vs',len(np.unique(tri)))
    return sun.astype("u4"),tri[mirror]
