"""The ground of every open coast, seen closer than the mesh can carry it.
Five tiles of 1024: worn upland, bedded cliff, closed canopy, turf, shingle.
RG is the tangent slope, B the light on it (ravines, joints and gaps are dark),
A what the shader needs besides: bare rock, ledge, crown tint, stones."""
import subprocess as sp,sys
import numpy as np
from pathlib import Path
from scipy.ndimage import gaussian_filter,map_coordinates,zoom
from scipy.spatial import cKDTree
src=Path(__file__).resolve().parent;work=src.parent;N=1024
Y,X=np.mgrid[:N,:N].astype('f')/N
sat=lambda a:np.clip(a,0,1)
gau=lambda a,s:gaussian_filter(a,s,mode='wrap')
def step(a,b,x):
    t=sat((x-a)/(b-a));return t*t*(3-2*t)
def pack(h,scale,light,extra,soft=.6):
    dy,dx=np.gradient(np.pad(gau(h,soft),1,mode='wrap'));dy,dx=dy[1:-1,1:-1],dx[1:-1,1:-1]
    m=1/np.sqrt(1+scale**2*(dx*dx+dy*dy))
    return (sat(np.stack([.5-.5*m*scale*dx,.5-.5*m*scale*dy,light,extra],-1))*255+.5).astype('u1')
def noise(rng):
    def f(w,h=None,u=X,v=Y):
        h=h or w
        return map_coordinates(rng.standard_normal((h,w),dtype='f'),[v*h,u*w],order=3,mode='grid-wrap')
    return f
def upland():
    exe=work/'build/erosion103';raw=work/'build/erosion103.f32'
    sp.run(['clang++','-std=c++17','-O3',src/'erosion103.cpp','-o',exe],check=True);sp.run([exe,raw],check=True)
    h,area=np.fromfile(raw,'f').reshape(2,512,512);f=noise(np.random.default_rng(1));raw.unlink()
    big=lambda a:map_coordinates(a,[Y*512,X*512],order=3,mode='grid-wrap')
    h=big(h);flow=sat(big(np.log(area))/6)
    # Equal vigour everywhere: a tile with one great peak repeats visibly.
    h=h-gau(h,46);h/=np.sqrt(gau(h*h,70))+.12*h.std();dy,dx=np.gradient(gau(h,2));steep=np.hypot(dx,dy);steep/=np.percentile(steep,90)
    h=h+.016*steep*(f(110)+.6*f(230))
    hollow=sat(.5+1.5*(h-gau(h,9))+.75*(h-gau(h,30)))
    light=sat(.30+.62*hollow-.17*flow**2)
    print('upland',light.mean(),steep.mean())
    return pack(h,34,light,step(.52,1.12,steep+.10*f(40)+.06*f(150)))
def facets(rng,u,v,nx,ny,near=7):
    """Broken rock on a wrapping sheet: the outermost of many planes, each
    leaning its own way, so faces meet in arrises instead of drawn cracks."""
    p=rng.random((int(nx*ny),2))*[nx,ny];t=cKDTree(p,boxsize=[nx,ny]);q=np.stack([(u%1)*nx%nx,(v%1)*ny%ny],-1)
    _,i=t.query(q,k=near);off=q[...,None,:]-p[i];off-=np.round(off/[nx,ny])*[nx,ny]
    lean=rng.normal(size=(len(p),2))*[.50,.60];key=rng.random(len(p))
    z=.75*key[i]+(off*lean[i]).sum(-1)-.72*(off**2).sum(-1);o=np.sort(z,-1);j=np.take_along_axis(i,z.argmax(-1)[...,None],-1)[...,0]
    return o[...,-1].astype('f'),(o[...,-1]-o[...,-2]).astype('f'),key[j].astype('f')
def cliff():
    rng=np.random.default_rng(2);f=noise(rng)
    # Beds of unequal thickness show as ledges that come and go, never as a
    # ruled line; between them the rock is broken in three sizes.
    u=X+.012*f(5)+.004*f(21)+.0018*f(63);v=Y+.026*f(4)+.010*f(9)+.0038*f(27)+.0014*f(80)
    a1,c1,k1=facets(rng,u,v,6,10,26);a2,c2,k2=facets(rng,u+.003*f(40),v,19,30,12);a3,_,k3=facets(rng,u,v,58,84)
    edge=np.sort(rng.random(13));edge=edge[np.r_[True,np.diff(edge)>.035]];lo=(v%1)[...,None]-edge;lo=np.where(lo<0,lo+1,lo);near=lo.min(-1);n=lo.argmin(-1);thick=np.diff(np.r_[edge,edge[0]+1])[n]
    hard=rng.random(len(edge))[n];shown=step(-.7,.8,f(5,7)+.5*f(13));ledge=shown*(np.exp(-near*30)*(.4+.6*hard)-.6*np.exp(-(thick-near)*70))
    worn=f(6)*.6+f(19)*.3+f(57)*.14;fine=f(120)*.5+f(230)*.35+f(410)*.3;hold=step(-1.2,.5,worn)
    h=.018*ledge+.105*a1+hold*.030*a2+.0095*a3-.004*np.exp(-c2*26)*hold+.007*worn+.0022*fine
    h=gau(h,.8);dip=lambda s:np.maximum(0,gau(h,s)-h);ao=sat(1-14*dip(4)-9*dip(12)-5*dip(36))
    light=sat((.66+.05*(k1-.5)+.07*(k2-.5)*hold+.05*(k3-.5)+.05*worn+.02*fine+2.4*np.clip(h-gau(h,5),-.02,.03))*(.22+.78*ao))
    print('cliff',light.mean(),light.std())
    return pack(h,330,light,sat(.5+.16*worn+2.2*np.clip(h-gau(h,40),-.09,.09)),.7)
def canopy():
    # A closed wood from above: boughs heaped on boughs, light on the tops,
    # night in the gaps, nothing with a drawn edge.
    rng=np.random.default_rng(3);f=noise(rng);h=np.zeros((N,N),'f');tone=np.zeros((N,N),'f');w=np.zeros((N,N),'f')
    for n,r,lift in ((230,.040,0.),(900,.024,.0),(5200,.0098,.35),(15000,.0052,.5)):
        p=rng.random((n,2));R=r*(.65+.7*rng.random(n));g=rng.random(n).astype('f');q=np.stack([(X+.005*f(50)+.002*f(140))%1,(Y+.005*f(50)+.002*f(140))%1],-1)
        d,i=cKDTree(p,boxsize=1).query(q,k=3);b=np.exp(-(d/R[i])**2*1.6);dome=(b*R[i]).max(-1)
        if lift:h+=dome*lift*step(.15,.6,h/np.percentile(h,95));tone+=.35*(g[i]*b).sum(-1)/(b.sum(-1)+.2)
        else:
            h=np.maximum(h,gau(dome*(.75+.5*g[i[...,0]]),1.5));tone+=.4*gau(g[i[...,0]],3)
    h+=.0011*f(300)+.0009*f(480)
    ao=sat(1-22*np.maximum(0,gau(h,4)-h)-16*np.maximum(0,gau(h,14)-h));light=sat((.30+.50*step(np.percentile(h,2),np.percentile(h,98),h))*(.35+.65*ao)+.02*f(300))
    print('canopy',light.mean(),light.std(),tone.mean())
    return pack(h,430,light,sat(tone/tone.mean()*.5),.8)
def turf():
    rng=np.random.default_rng(4);f=noise(rng);p=rng.random((5200,2));g=rng.random(5200)
    d,i=cKDTree(p,boxsize=1).query(np.stack([X,Y],-1),k=1)
    tuft=sat(1-d/(.0052+.0072*g[i]))*step(-.5,.7,f(9)+.5*f(31))
    stone=np.where((g[i]>.94)&(d<.0062),1.,0.)
    h=.012*f(14)+.007*f(45)+.0045*f(130)+.003*f(340)+.016*tuft+.012*gau(stone,1.2)
    light=sat(.52+.10*f(8)+.07*f(26)+.06*f(90)+.045*f(260)+.16*tuft-7*np.maximum(0,gau(h,4)-h))
    print('turf',light.mean())
    return pack(h,120,light,sat(gau(stone,.8)))
def shingle():
    # Heaped stones, each lying on others: big ones washed out in places, the
    # gaps between them packed with small ones and grit.
    rng=np.random.default_rng(5);f=noise(rng);h=np.zeros((N,N),'f');tone=np.full((N,N),.5,'f')
    for n,r,lift in ((26000,.0040,0.),(9000,.0071,.0016),(2600,.0125,.0030),(420,.022,.0040)):
        p=rng.random((n,2));R=r*(.6+.75*rng.random(n));g=rng.random(n).astype('f');a=rng.random(n)*np.pi;e=.62+.38*rng.random(n);keep=rng.random(n)<(1. if n>9000 else .8)
        d,i=cKDTree(p,boxsize=1).query(np.stack([X,Y],-1),k=4);off=np.stack([X,Y],-1)[...,None,:]-p[i];off-=np.round(off)
        c,s=np.cos(a[i]),np.sin(a[i]);x=(off[...,0]*c+off[...,1]*s)/R[i];y=(off[...,1]*c-off[...,0]*s)/(R[i]*e[i])
        dome=np.where(keep[i],np.maximum(0,1-(x*x+y*y)**1.35),0)**.5*R[i]*.62;top=dome.argmax(-1)[...,None];z=np.take_along_axis(dome,top,-1)[...,0];z=np.where(z>0,z+lift*(.5+g[np.take_along_axis(i,top,-1)[...,0]]),0)
        tone=np.where(z>h,g[np.take_along_axis(i,top,-1)[...,0]],tone);h=np.maximum(h,z)
    h+=.0004*f(400)+.0005*f(170);dip=lambda s:np.maximum(0,gau(h,s)-h);ao=sat(1-70*dip(3)-45*dip(9))
    light=sat((.44+.34*tone+.02*f(200))*(.30+.70*ao));print('shingle',light.mean(),light.std())
    return pack(h,420,light,tone,.7)
out=work/'assets/relief.rgba';tmp=work/'build/relief.pending'
tmp.write_bytes(b''.join(f().tobytes() for f in (upland,cliff,canopy,turf,shingle)));tmp.replace(out)
