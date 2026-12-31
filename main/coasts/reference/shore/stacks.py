"""Rock stacks built from joint-bounded prisms. Each sub-block has an
independent weathering profile, but shares local uplift and bed dip."""
import numpy as np
from scipy.ndimage import map_coordinates
from erosion import surface_net

def make(mesh,X,Z,H,cliffbase,clifftop):
    rng=np.random.default_rng(716)
    U=rng.uniform
    pts=[];tri=[]
    # location, intact radius, maximum remaining bed height, lithology
    groups=[(14,181,9.6,8.3,22.8,13),(6,187,6.2,6.6,16.7,13),
            (23,176,6.9,7.6,8.5,13),(-8,183,4.5,4.1,9.5,13),
            (37,173,4.1,5.2,7.,13),(47,169,2.5,3.4,3.2,13),
            (11,164,2.4,3.9,3.1,13),(31,185,3.7,4.5,6.8,13),
            (243,149,7.2,6.1,15.8,12),(237,154,6.8,4.7,7.6,12),
            (326,130,4.4,6.1,14.1,12),(332,129,3.9,3.6,6.1,12),
            (145,145,7.3,6.8,9.2,12)]
    for x,z,w,l,h,kind in groups:
        basalt=kind==13
        # Anisotropic cooling joints fracture one continuous rock mass.
        # The cap is cut by two sloping failure planes, then undercut
        # asymmetrically along the exposed waterline.
        step=.58 if w>6. else .48
        origin=np.array([x-w-5.,-3.,z-l-5.])
        shape=tuple((np.ceil(np.array([2*w+10,h+9,2*l+10])/step)+1).astype(int))
        A,B,C=np.indices(shape)*step+origin[:,None,None,None]
        def noise(scale):
            points=(np.asarray([A,B,C])-origin[:,None,None,None])/scale
            return map_coordinates(rng.standard_normal(tuple(np.ceil(np.array(shape)*step/scale).astype(int)+4)),points+1,order=1)
        s=noise(2.65)*.49+noise(1.01)*.234
        a=A-x+(C-z)*.27-B*U(-.117,.119)+s*.38
        b=C-z-(A-x)*.125+B*.079+.17*s
        tilt=U(-.45,.36)
        fault=a+tilt*b-.11*B
        joints=np.zeros_like(a)
        for pos in np.arange(-.87*w,.89*w,2.11 if basalt else 3.8):
            t=fault-pos+U(-.47,.42)+B*U(-.068,.068)
            joints+=np.maximum(0,1-abs(t)*1.43)*U(.73,2.13)
        shape=(abs(a/w)**3.25+abs(b/l)**3.4)**.31
        waist=np.exp(-((B-1.06)/.86)**2)
        rock=(.95-shape)*min(w,l)-np.maximum(B,0)*.119-joints-.75*waist
        mantle=np.clip(2.56-.42*B,0,2.8)*.47
        planes=np.minimum(h+.54*a-.28*b,h*.77+.12*b-.76*a)
        planes-=np.clip((fault+.11*w)*2.26,0,.32*h)
        cap=planes-1.26*joints
        notch=.254*np.tanh(3.*np.sin((B+a*.13-b*.17)*1.89))
        # Cut a second set of oblique slabs through the continuous mass.
        # Vertical planes have staggered heads and inward-facing spalls.
        A0=a+.14*b+.16*s
        slot=np.abs(A0+.127*B-.37*b-.055*w)
        seam=np.clip(1.-slot/1.37,0,1)
        fracture=(.5+.5*np.tanh((A0+.22*w)*3.4))*h*.29
        summit=h-.17*a-.12*b-fracture-1.27*joints
        ridge=np.minimum(summit,.98*h+.45*a-.61*b)
        if basalt:
            ridge+=np.where(fault<-.27*w,-.22*h,0.)
            widthFace=np.minimum(w*.84-abs(a+.083*B),l*.84-abs(b-.36*a))
            rock=np.minimum(widthFace-.105*B,rock+.55)-seam*1.94
            cap=ridge-.12*h*seam
        else:
            cap=np.minimum(ridge+.95,cap+1.6)-.15*h*seam
            rock=np.minimum(rock+.43,np.minimum(w*.83-.109*B-abs(a),l*.92-.14*B-abs(b+.26*a)))
            rock-=.84*seam
        if basalt:
            # A fan of dipping columns, interrupted by slumping wave-cut benches.
            joint=a-.24*b+.19*B+.28*s
            tier=B+.31*a-.17*b+.32*s
            depth=np.zeros_like(B)
            for k,lean,dx in [(-.57,.082,.84),(-.26,-.031,1.29),(.047,.02,.53),(.31,.092,1.19),(.59,-.054,.74)]:
                slot=np.abs(joint-w*k+lean*(B-h*.5))
                depth+=dx*np.clip(1.-slot/.49,0,1)*np.clip((B-1.71)*.51,0,1)
            rock-=depth+.64*np.exp(-((tier-4.43)/.57)**2)+.39*np.exp(-((tier-7.73)/.35)**2)
            cap-=depth*1.67+.096*h*(joint<-.45*w)+.074*h*(joint>.32*w)
        F=np.minimum(np.minimum(rock+mantle+notch*.64,cap-B),B+1.57)+s*.73
        F[[0,-1],:,:]=-4; F[:,[0,-1],:]=-4; F[:,:,[0,-1]]=-4
        P,N,I,V,F=surface_net(F,origin,step,.51,basalt)
        # Preserve the angular block faces without splitting silhouette edges.
        color=np.array([.402,.363,.321] if basalt else [.732,.657,.546])
        ash=.953+.053*np.sin(P[:,1]*1.21+P[:,0]*.36)+.065*np.sin(P[:,0]*2.76+P[:,2]*.364)
        # The chisel direction follows the existing facet family.
        angle=np.arctan2(N[:,2],N[:,0])
        fold=np.round(angle*1.76)/1.76
        side=np.c_[np.cos(fold),N[:,1],np.sin(fold)]
        N=N+.96*side*np.clip(1.-N[:,1,None]**2,0,1)
        N/=np.maximum(np.linalg.norm(N,axis=1,keepdims=True),.001)
        aoc=np.ones(len(P))
        for radius in (2.,4.,7.):
            horizon=map_coordinates(F,(V+radius*N).T,order=1,cval=-100.)
            aoc-=.151*np.clip(1.+horizon/(step*radius),0,1)
        g=mesh(P,N,color*(ash*aoc)[:,None],kind)
        tri.extend(I+len(pts));pts.extend(g)
        # Record only actual contacts in the distance field, not the cap.
        region=np.s_[int((z-l-5)*2):int((z+l+5)*2),int((x-w-5+512)*2):int((x+w+5+512)*2)]
        xy=np.stack([(X[region]-origin[0])/step,(Z[region]-origin[2])/step])
        k=-origin[1]/step
        f0=F[:,int(k),:]*(1.-k%1)+F[:,int(k)+1,:]*(k%1)
        wet=map_coordinates(f0,xy,order=1,cval=-45)
        roof=map_coordinates(np.max(np.where(F>0,B,-34.),axis=1),xy,order=1,cval=-34)
        cliffbase[region]=np.maximum(cliffbase[region],wet)
        clifftop[region]=np.maximum(clifftop[region],roof)
    print('stack vertices / faces',len(pts),len(tri))
    return np.array(pts,'f'),np.array(tri,'i')
