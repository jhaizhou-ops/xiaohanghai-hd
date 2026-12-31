from streets import *
import functools
U=np.array([0.,0.,1.])
stride=1.405
def ease(t):
    t=np.clip(t,0,1);return t*t*(3-2*t)
@functools.lru_cache(None)
def cycle():
    x=np.load(R/'motion/walk.npz')
    k=[a for a in x.files if x[a].ndim==2 and x[a].shape[-1]==3]
    q=np.stack([x[a] for a in k],axis=1)
    return k,CubicSpline(np.linspace(0,1,len(q)+1),np.concatenate([q,q[:1]]),bc_type='periodic'),1.70/np.mean(x['crown'][:,2]),stride/float(x['stride'])
def foot(r,s,c):
    sign=1 if c=='R' else -1
    step=s/stride-(.5 if sign==1 else 0)
    phi=step%1
    land=s-phi*stride+.236*stride
    p=land+stride*ease((phi-.60)/.40)
    f=r.forward(p)
    a=right(f)
    g=r.p(p)+sign*.063*a
    f=unit(f+.085*sign*a)
    a=right(f)
    # roll over heel at contact, ball at toe-off; continuous swing.
    angle=.23*(1-ease(phi/.106))-.77*ease((phi-.39)/.275)+1.0*ease((phi-.68)/.28)
    lift=.062*math.sin(np.pi*float(np.clip((phi-.60)/.40,0,1)))**1.5
    m=math.sin(angle);n=math.cos(angle)
    axis=f*n+U*m;up=U*n-f*m
    pivot=-.058 if angle>0 else .145
    center=g+pivot*(f-axis)+lift*U
    return dict(base=center,ankle=center+.083*up,f=axis,up=up,ac=a,phi=phi,contact=g+pivot*f,pivot=pivot)
def body(r,s):
    ph=(s/stride)%1
    k,fn,h,ys=cycle()
    orig=r.p(s);f=r.forward(s);a=right(f)
    v=fn(ph)*[h,ys,h]
    K={key:orig+dx*a+dy*f+dz*U for key,(dx,dy,dz) in zip(k,v)}
    K['feet']={}
    for c in 'LR':
        # The captured contacts live in a straight lane. Transport the contact
        # anchors along the curved lane independently of the pelvis orientation.
        def place(key):
            dx,dy,dz=v[k.index(c+key)]
            return r.p(s+dy)+dx*right(r.forward(s+dy))+U*dz
        heel=place('heel'); ball=place('ball'); toe=place('toe')
        axis=unit(ball-heel);ac=right(unit(axis* [1,1,0]))
        up=unit(np.cross(axis,ac))
        ft=dict(base=heel,ankle=place('ankle'),f=axis,up=up,ac=ac,phi=(ph-(.5 if c=='R' else 0))%1,ball=ball,toe=toe)
        K['feet'][c]=ft
        hip=K[c+'hip'];ank=ft['ankle']
        # Match mocap bend plane, then solve 2 links against the planted shoe.
        axis=unit(ank-hip)
        norm=unit(f-axis*(axis@f))
        bend=K[c+'knee']-hip
        bend=unit(bend-axis*(axis@bend)+norm*.105)
        ds=np.linalg.norm(ank-hip)
        amt=np.sqrt(.5*(.427**2-ds**2/4+np.sqrt((.427**2-ds**2/4)**2+.00005)))
        K[c+'knee']=(hip+ank)*.5+bend*amt
        K[c+'ankle']=ank
    lead=r.forward(s+.35)
    # position load over the right shoulder; restrict the load-bearing arm
    for key in ['head','neck','Lshoulder','Rshoulder','Lelbow','Lwrist','Lhand']:
        K[key]=K[key]+(.044 if key=='head' else .049)*lead
    K['head']+=.003*U
    K['Lhand']=K['Lwrist']+unit(K['Lhand']-K['Lwrist'])*.118
    K['Relbow']=K['Rshoulder']+.11*f-.277*U+.052*a+.018*math.sin(ph*6.283)*f
    K['Rwrist']=K['Rshoulder']+.16*f-.052*U-.027*a
    K['Rhand']=K['Rwrist']-.034*a+.056*U
    K['a']=a;K['f']=f;K['root']=orig;K['phase']=ph
    return K
