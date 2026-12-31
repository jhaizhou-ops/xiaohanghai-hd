"""Offline crown baker. Boughs, sprays and single leaves are laid out in three
dimensions and seen from the side: light that reaches each leaf through the
rest, two normal components, and coverage, premultiplied. No port or ship assets.
Four to a row: round broadleaf, parasol, tall broadleaf, conifer, palm, and a
stand of trees close together, for hills too far off to tell one from the next."""
from pathlib import Path
from concurrent.futures import ProcessPoolExecutor
import numpy as np
from scipy.ndimage import gaussian_filter
CELL=320;Q=3;S=CELL*Q;ROWS=6
def unit(v):return v/np.maximum(1e-9,np.linalg.norm(v,axis=-1,keepdims=True))
class Plant:
    def __init__(self,seed):
        self.rng=np.random.default_rng(seed);self.leaf=[];self.wood=[]
    def u(self,a,b,n=None):return self.rng.uniform(a,b,n)
    def limb(self,a,b,w,taper=.5,sag=0.):
        a,b=np.asarray(a,float),np.asarray(b,float);t=np.linspace(0,1,int(np.linalg.norm(b-a)*S*.8)+3)[:,None]
        p=a+(b-a)*t;p[:,1]-=sag*4*(t*(1-t))[:,0];r=w*(1-taper*t);self.wood.append(np.hstack([p,r]))
    # A spray: leaves on a flattened, ragged shell, few inside, some straying out.
    def spray(self,c,r,flat,n,size,heart,open_=.0):
        d=unit(self.rng.normal(size=(n,3)));d[:,1]=np.where(d[:,1]<0,d[:,1]*.62,d[:,1])
        lump=1+.26*np.sin(d@self.u(-5,5,3)+self.u(0,6))+.17*np.sin(d@self.u(-11,11,3)+self.u(0,6))
        t=self.u(0,1,n)**.42*lump*np.where(self.u(0,1,n)<.13,self.u(1.,1.34,n),1.)
        p=c+d*t[:,None]*r*np.array([1.,flat,1.]);out=unit(p-heart)
        nrm=unit(.62*d+.55*out+.62*self.rng.normal(size=(n,3)))
        self.leaf.append(np.hstack([p,nrm,size*self.u(.6,1.3,(n,1)),self.u(0,6.283,(n,1)),np.full((n,1),self.u(-1,1)*.5+0)+self.u(-.5,.5,(n,1))]))
def broadleaf(k,seed):
    P=Plant(seed);u=P.u;kind=k//4;lean=u(-.13,.13);parasol=kind==1;tall=kind==2
    peak=u(.60,.68) if parasol else u(.40,.48);axis=lambda y:np.array([lean*y*y+.014*np.sin(y*8+seed),y,.01*np.cos(7*y)])
    fork=u(.30,.40) if parasol else u(.10,.18)
    for y in np.linspace(0,peak,14)[:-1]:P.limb(axis(y),axis(y+peak/13),.020*(1-.62*y/peak),.06)
    for j in range(5):P.limb(axis(.05),[u(-.055,.055)+axis(0)[0],-.004,u(-.05,.05)],.013,.3)
    heart=axis(peak)+[0,.10 if not tall else .13,0];n=u(12,16) if parasol else u(20,26);n=int(n)
    for i in range(n):
        f=(i+.5)/n;phi=i*2.39996+u(-.35,.35);reach=np.sqrt(f)
        if parasol:q=heart+[reach*u(.36,.45)*np.cos(phi),.13*(1-f)+u(-.045,.03),reach*.38*np.sin(phi)]
        elif tall:
            v=1-2*f;q=heart+[np.sqrt(1-v*v)*u(.22,.31)*np.cos(phi),v*.31+.03+u(-.04,.04),np.sqrt(1-v*v)*.27*np.sin(phi)]
        else:
            v=1-1.72*f;s=np.sqrt(max(0,1-v*v));q=heart+[s*u(.29,.40)*np.cos(phi),v*.25+.03+u(-.045,.045),s*.34*np.sin(phi)]
        a=axis(u(fork,peak));m=a+(q-a)*[.55,.68,.55]+[0,.02,0];P.limb(a,m,.0105,.4);P.limb(m,q,.0060,.6)
        for j in range(int(u(4,7))):
            off=P.rng.normal(size=3)*[.066,.040 if parasol else .056,.062];r=u(.040,.092)
            P.limb(q,q+off,.0028,.6);P.spray(q+off,r,.50 if parasol else .78,int(5200*(r/.07)**2),.0043,heart)
    return P,1.
def conifer(k,seed):
    P=Plant(seed);u=P.u;lean=u(-.03,.03);axis=lambda y:np.array([lean*y+.006*np.sin(y*9),y,0.]);thin=u(.72,1.05)
    for y in np.linspace(0,.96,14)[:-1]:P.limb(axis(y),axis(y+.96/13),.0145*(1-.93*y),.07)
    y=u(.13,.2);i=0
    while y<.985:
        w=(1-y)**.86*thin*u(.27,.37)+.002
        for j in range(int(u(4,7))):
            phi=i*2.39996+j*1.17+u(-.4,.4);l=w*u(.62,1.12);a=axis(y);d=np.array([np.cos(phi),0,np.sin(phi)]);tip=a+d*l+[0,-l*u(.18,.42),0]
            P.limb(a,tip,.0036,.7,-.10*l);n=int(1500*(l/.2)**1.2)+16;t=u(.10,1.02,n)**.8;side=np.array([-d[2],0,d[0]])
            wide=(.30*l*(1.05-t)+.012)*P.rng.normal(size=n)*.62;p=a+(tip-a)*t[:,None]+side*wide[:,None];p[:,1]+=.10*l*4*t*(1-t)-np.abs(P.rng.normal(size=n))*(.002+.075*l)
            nrm=unit(d*.5+[0,.75,0]+side*(wide[:,None]*9)+.5*P.rng.normal(size=(n,3)))
            P.leaf.append(np.hstack([p,nrm,.0036*u(.6,1.35,(n,1)),np.full((n,1),0.)+u(-.9,.9,(n,1))-1.2,u(-.6,.6,(n,1))]))
        y+=u(.026,.042)*(1.12-.62*y);i+=1
    return P,1.
def palm(k,seed):
    P=Plant(seed);u=P.u;bend=u(.07,.20)*(1 if k%2 else -1);top=u(.66,.76);axis=lambda y:np.array([bend*(y/top)**1.7-.55*bend,y,.03*y])
    for y in np.linspace(0,top,22)[:-1]:P.limb(axis(y),axis(y+top/21),.0125*(1-.42*y/top)+(.009*np.exp(-y*30)),.0)
    c=axis(top);n=int(u(19,25))
    for i in range(n):
        phi=i*2.39996+u(-.2,.2);rise=1.15-1.75*(i/n)+u(-.12,.12);l=u(.27,.36)*(1-.12*(i/n>.8));d=np.array([np.cos(phi),0,np.sin(phi)]);m=44
        spine=lambda t:c+d*(l*t*(np.cos(rise)*.75+.25))[:,None]+np.array([0,1,0])*(l*(np.sin(rise)*t-(.42+.34*np.cos(rise))*t*t*1.15))[:,None]
        s=np.linspace(0,1,120);P.wood.append(np.hstack([spine(s),(.0030*(1-.8*s))[:,None]]))
        # Single leaflets swept toward the tip and hanging from their middle on.
        side=np.array([-d[2],0,d[0]]);t=np.tile(np.linspace(.10,.99,m),2)+u(-.006,.006,2*m);hand=np.repeat([-1.,1.],m)
        reach=.098*np.sin(np.pi*np.clip(t*.86+.12,0,1))**.6*u(.8,1.15,2*m);tone=u(-.5,.5,2*m)
        for g in np.linspace(.04,1,26):
            p=spine(np.clip(t+.20*g,0,1.16))+side*(hand*reach*g*.72)[:,None];p[:,1]-=reach*g*g*u(.7,.8)
            nrm=unit(np.array([0,.9,0])+side*(hand*.55)[:,None]+d*.3+.10*P.rng.normal(size=(2*m,3)))
            P.leaf.append(np.hstack([p,nrm,np.full((2*m,1),.0026*(1.1-.7*g)),np.zeros((2*m,1)),tone[:,None]]))
    for i in range(5):P.spray(c+[u(-.02,.02),-.018,u(-.02,.02)],.012,1.,120,.004,c)
    return P,1.
def stand(k,seed):
    # Crowns side by side and behind each other, cut off below where the next begin.
    P=Plant(seed);u=P.u;heart=np.array([0,.1,0.])
    for i in range(26):
        z=u(-.5,.5);x=(i+.5)/26*.92-.46+u(-.03,.03);edge=1-(abs(x)/.5)**3;h=(u(.30,.62)-.16*z*0)*(.55+.45*edge)-.10*(z>0)
        r=u(.085,.15)*(.7+.3*edge);c=np.array([x*(1-.10*edge),h,z*.45]);P.limb([c[0],-.0,c[2]],c,.005,.5)
        for j in range(9):
            o=unit(P.rng.normal(size=3))*[.72,.62,.72]*r;q=u(.36,.60)*r;P.spray(c+o,q,.8,int(2600*(q/.06)**2)+200,.0050,c-[0,.1,0])
        P.spray(c-[0,.55*r,0],r*.8,.9,1500,.005,c)
        P.spray([x,u(.03,.13),z*.4+.1],r*.75,.75,1700,.005,c)
    return P,1.
def mangrove(k,seed):
    # A low spreading crown standing on arched roots, clear of the mud.
    P=Plant(seed);u=P.u;heart=np.array([0,.44,0.])
    for i in range(9):
        x=u(-.30,.30);z=u(-.18,.18);b=np.array([x,u(.24,.32),z]);P.limb(b,[x*1.3,u(.46,.56),z],.013,.4)
        for j in range(7):
            a=u(0,6.283);foot=b+[np.cos(a)*u(.07,.17),-b[1]-.01,np.sin(a)*u(.05,.12)];m=(b+foot)/2+[0,.06,0];m[0]+=(foot[0]-b[0])*.22;P.limb(b-[0,u(0,.1),0],m,.0068,.2);P.limb(m,foot,.0056,.2)
    for i in range(30):
        f=(i+.5)/30;phi=i*2.39996;r=np.sqrt(f)*.42;q=np.array([r*np.cos(phi),.47+.25*(1-f)+u(-.05,.05),r*.7*np.sin(phi)])
        P.limb([q[0]*.6,.40,q[2]*.6],q,.005,.5)
        for j in range(4):w=u(.045,.082);P.spray(q+P.rng.normal(size=3)*[.05,.03,.05],w,.72,int(3800*(w/.07)**2),.0062,heart)
    return P,1.
def scrub(k,seed):
    # Wind-clipped bushes grown into each other, leaf down to the ground.
    P=Plant(seed);u=P.u
    for i in range(int(u(5,8))):
        x=u(-.36,.36);z=u(-.15,.15);t=u(.30,.62)*(1-.8*abs(x));c=np.array([x,t*.5,z]);r=u(.11,.17)
        for j in range(5):P.limb([x+u(-.03,.03),0,z],[x+u(-.11,.11),t*u(.6,.95),z],.0052,.6)
        for j in range(20):
            o=unit(P.rng.normal(size=3));o[1]=abs(o[1])*1.5-.35;q=u(.034,.062);P.spray(c+o*[r,t*.42,r],q,.85,int(2600*(q/.06)**2),.0060,c-[0,.1,0])
    return P,1.
def bake(k,kinds=None):
    P,_=(kinds or (broadleaf,broadleaf,broadleaf,conifer,palm,stand))[k//4](k,7100+37*k)
    leaf=np.vstack(P.leaf);wood=np.vstack(P.wood);pts=np.vstack([leaf[:,:3],wood[:,:3]])
    wide=np.percentile(np.abs(pts[:,0]),99.9);high=pts[:,1].max()
    sx=min(1.15,.478/wide) if k//4!=5 else .486/wide;sy=.955/high;sx=min(sx,sy*1.25) if k//4!=5 else sx
    if kinds is None and k//4==3:sx=.478/wide
    # How much foliage hangs over a leaf, and between it and whoever looks.
    G=72;lo=pts.min(0)-.02;step=(pts.max(0)-pts.min(0)+.04)/G
    idx=lambda p:np.clip(((p-lo)/step).astype(int),0,G-1)
    D=np.zeros((G,G,G),'f');i=idx(leaf[:,:3]);np.add.at(D,(i[:,0],i[:,1],i[:,2]),leaf[:,6]**2);D=gaussian_filter(D,1.);D/=np.percentile(D[D>D.max()*.02],60)
    above=np.cumsum(D[:,::-1],1)[:,::-1]*step[1];front=np.cumsum(D[:,:,::-1],2)[:,:,::-1]*step[2]
    left=np.cumsum(D,0)*step[0];right=np.cumsum(D[::-1],0)[::-1]*step[0]
    sky=.60*np.exp(-9.5*above)+.24*np.exp(-9*front)+.08*np.exp(-9*left)+.08*np.exp(-9*right);sky=gaussian_filter(sky,.6)
    light=sky[i[:,0],i[:,1],i[:,2]];light=light/np.percentile(light,97)
    tone=np.clip(.10+.70*light**.85*(1+.30*leaf[:,8])+.10*leaf[:,4],.17,1.)
    img=np.zeros((S*S,4),'f');zed=np.full(S*S,-9.,'f')
    def splat(p,r,rot,val,nrm,slim):
        order=np.argsort(p[:,2]);p,r,rot,val,nrm=p[order],r[order],rot[order],val[order],nrm[order]
        cx=(.5+p[:,0]*sx)*S;cy=(1-(p[:,1]*sy+.012))*S;R=np.maximum(r*S*min(max(sx,sy),1.25*sy)*.9,.75);m=int(np.ceil(R.max()))
        oy,ox=np.mgrid[-m:m+1,-m:m+1];hit=[];who=[]
        c,s=np.cos(rot),np.sin(rot)
        for dy,dx in zip(oy.ravel(),ox.ravel()):
            a=(dx*c+dy*s)/R;b=(-dx*s+dy*c)/(R*slim);ok=np.nonzero(a*a+b*b<=1.)[0]
            X=np.rint(cx[ok]+dx).astype(int);Y=np.rint(cy[ok]+dy).astype(int);g=(X>=3)&(X<S-3)&(Y>=3)&(Y<S-1);hit.append(Y[g]*S+X[g]);who.append(ok[g])
        hit=np.concatenate(hit);who=np.concatenate(who);o=np.argsort(who,kind='stable');hit,who=hit[o],who[o]
        z=np.full(S*S,-9.,'f');z[hit]=p[who,2];w=np.full(S*S,-1);w[hit]=who
        f=(w>=0)&(z>zed);zed[f]=z[f];w=w[f];img[f]=np.stack([val[w],.5+.5*nrm[w,0],.5+.5*nrm[w,1],np.ones(len(w))],-1)
    splat(leaf[:,:3],leaf[:,6],leaf[:,7],tone,leaf[:,3:6],.52)
    n=np.zeros((len(wood),3));n[:,1]=.3;n[:,2]=.9;splat(wood[:,:3],wood[:,3]*1.0,np.zeros(len(wood)),np.full(len(wood),.035),n,1.)
    a=img.reshape(S,S,4);a[...,:3]*=a[...,3:];a=a.reshape(CELL,Q,CELL,Q,4).mean((1,3))
    a[:2]=0;a[:,:2]=0;a[:,-2:]=0
    return np.rint(255*np.clip(a,0,1)).astype('u1')
if __name__=='__main__':
    with ProcessPoolExecutor(6) as x:c=list(x.map(bake,range(4*ROWS)))
    out=np.vstack([np.hstack(c[4*j:4*j+4]) for j in range(ROWS)])
    path=Path(__file__).resolve().parents[1]/'assets'/'crowns.rgba'
    path.with_suffix('.pending').write_bytes(out.tobytes());path.with_suffix('.pending').replace(path)
