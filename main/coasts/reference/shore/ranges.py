"""Bake sub-triangle mountain relief and drainage. One texture lookup per peak pixel."""
import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates
from scipy.interpolate import PchipInterpolator
from pathlib import Path

def mountains(mesh):
    W,H=2048,336
    atlas=np.zeros((1024,W,4),dtype='u1')
    for k,(z0,h0) in enumerate([(365,64),(566,108),(825,164)]):
        rng=np.random.default_rng(397+k)
        def smooth(lo,hi,a):
            t=np.clip((a-lo)/(hi-lo),0,1)
            return t*t*(3.-2*t)
        y,x=np.mgrid[:H,:W].astype('f')
        scale=3.9+k*2.6
        u,v=x*388/(W-1),y*62/(H-1)
        X=(u-211)*scale;Z=z0+v*scale
        def f(w,l=None,du=0,dv=0):
            l=l or w
            g=rng.standard_normal((int(62/l)+12,int(388/w)+12),dtype='f')
            return map_coordinates(g,[(v+dv)/l+6,(u+du)/w+6],mode='reflect')
        # A low discontinuous spur, the main divide and a distant saddle.
        coords=[-1480,-804,-735,-658,-543,-493,-465,-410,-355,-310,-265,-239,-206,-158,-124,-91,-35,28,170,1550]
        profile=[[.29,.26,.24,.36,.38,.55,.61,.48,.33,.64,.58,.39,.42,.32,.29,.18,.11,.01,0,0],
                 [.46,.47,.76,.64,.53,.68,.71,.60,.88,.78,.46,.53,.51,.41,.28,.17,.19,.07,0,0],
                 [.42,.57,.79,.77,.94,.76,.82,.66,.81,.63,.78,.65,.57,.58,.46,.27,.22,.14,0,0]][k]
        ridge=40.+4.7*np.sin(.017*X+1.6*k)+3.1*f(12,60)
        dist=(v-ridge)
        q=np.clip(1.-abs(dist)/np.where(dist<0,ridge,21),0,1)
        bend=3.2*f(14,21)+.84*f(4,7)+.27*f(1.3)
        # Offset watershed axes so the three divides are not stacked.
        shift=[53.,-62.,-69.][k]
        mass=PchipInterpolator(coords,profile)(X+shift+scale*bend)
        mass+=.048*f(7,14)+.023*f(2.7,7)+.008*f(1.1,2.1)
        # Nested tributaries follow the fall line. Warp small channels more
        # than the divide so saddles persist when viewed from the side.
        rib=np.zeros_like(mass)
        for freq,amount in [(10,.211),(4.5,.108),(1.87,.058),(.84,.028),(.39,.013)]:
            g=f(freq,freq*2.7,bend+dist*.18*np.sin(u*.11+k))
            ridgelet=np.exp(-abs(g)*1.27)
            rib+=amount*(ridgelet-.396)
        height=h0*(q**.82)*(mass+rib*(1.-.62*smooth(.65,1.,q)))
        height=gaussian_filter(height,1.22)+h0*.012*f(.62,1.31)*q
        height*=1.-smooth(-130.,64.+97*k,X)
        height=gaussian_filter(height,1.16)-3
        # Flow accumulation on the steepest of eight slopes, solved in
        # descending order by successive downhill transfers with attenuation.
        slope=np.zeros_like(height); dest=np.arange(x.size).reshape(x.shape)
        for i,j in [(1,0),(0,1),(-1,0),(0,-1),(-1,1),(1,-1),(-1,-1),(1,1)]:
            delta=(height-np.roll(height,(i,j),axis=(0,1)))/np.hypot(i,j)
            pick=delta>slope;slope=np.maximum(delta,slope)
            dest[pick]=np.flatnonzero(pick)-i*W-j
        dest=np.clip(dest.ravel(),0,x.size-1)
        flow=np.ones(x.size)
        for _ in range(15):
            flow=1+.93*np.bincount(dest,weights=flow,minlength=x.size)
        gullies=gaussian_filter(np.log(flow.reshape(x.shape)),.76)
        height-=np.minimum(1.6,gullies*.56)*smooth(5,36,height)*scale*.42
        # Long tributaries join the valleys at staggered heights rather
        # than at evenly spaced bands on the lower slopes.
        ridged=1.-np.abs(f(2.6,6.1,bend*.91))
        height+=smooth(3,28,height)*scale*(.21*ridged+.089*f(.42,.78))
        dz,dx=np.gradient(gaussian_filter(height,.92),scale*62/(H-1),scale*388/(W-1))
        L=np.sqrt(1.+dx*dx+dz*dz)
        ao=np.exp(-.22*np.maximum(0,gaussian_filter(height,4)-height)/scale-.09*gullies)
        geology=smooth(.54,1.54,np.hypot(dx,dz)+.26*f(2.9)+.19*f(.5))
        # Two normal components, material class, local occlusion.
        strip=np.stack([.5-.5*dx/L,.5-.5*dz/L,geology,ao],-1)
        atlas[k*340:k*340+H]=np.clip(strip*255.,0,255)
        atlas[k*340+H:k*340+340]=atlas[k*340+H-1]
        # Non-uniform sampling keeps the useful mountain span sharp.
        rows,cols=66,351
        a,b=np.mgrid[:rows,:cols].astype('f')
        ux=np.interp(b,[0,44,310,350],[0,109,241,388])
        vz=a*62/(rows-1)
        h=map_coordinates(gaussian_filter(height,1.12),[vz*(H-1)/62,ux*(W-1)/388],order=1)
        pos=np.c_[((ux-211)*scale).ravel(),h.ravel(),(z0+vz*scale).ravel()]
        uv=np.c_[((ux*(W-1)/388+.5)/W).ravel(),((k*340+vz*(H-1)/62+.5)/1024).ravel(),np.full(a.size,k)]
        g=mesh(pos,uv,[.142,.218,.211],2)
        ids=np.arange(a.size).reshape(a.shape)[:-1,:-1].ravel()
        tris=np.vstack([np.c_[ids,ids+1,ids+cols],np.c_[ids+cols,ids+1,ids+cols+1]])
        yield g,tris[g[tris,1].max(1)>0]
    atlas.tofile(Path(__file__).with_name('ridge.rgba'))
