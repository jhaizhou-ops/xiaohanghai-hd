"""C3 fixed-camera performance. Coordinates in metres; absolute arc length is the master clock."""
from pathlib import Path
import sys
D=Path(__file__).resolve().parent
sys.path.insert(0,str(D.parent))
import pose as old
from pose import U, project, unit, right, ease, Road, F, H, L, R, fps, math, np, functools, Image, ImageDraw, ImageFont, ImageFilter
from scipy.interpolate import PchipInterpolator,CubicSpline
# Continue both paths below the picture. The sailor is off-screen for the edit.
V=1.12
stride=1.304
class Lane:
    def __init__(self,road,before,after):
        self.road=road;self.lo=-before;self.hi=road.length+after
        self.n=math.ceil((self.hi-self.lo)*fps/V)
    def p(self,t):
        u=float(np.clip(t,0,self.road.length))
        return self.road.p(u)+(t-u)*unit(self.road.p(u,1))
    def forward(self,t):
        return unit(self.road.p(np.clip(t,0,self.road.length),1))
lanes=[Lane(old.roads[0],0,5.30),Lane(old.roads[1],9.15,0)]
N=sum(r.n for r in lanes)
def which(i):
    r,j=(lanes[0],i) if i<lanes[0].n else (lanes[1],i-lanes[0].n)
    return r,r.lo+j*V/fps
def pos(i):
    r,s=which(i);return project(r.p(s))
def smooth(a,b,t):
    x=max(0,min((t-a)/(b-a),1))
    return x*x*x*(10+x*(6*x-15))
# Phase in one stride. Shape-preserving curves constrained at the floor.
pitch=PchipInterpolator([0,.05,.103,.345,.42,.49,.55,.61,.667,.72,.79,.825,.88,.918,.958,1],
                        [11,3,0,0,-4,-15,-29,-44,-49,-35,-10,1,14,18,16,11])
lift=PchipInterpolator([0,.61,.676,.726,.785,.82,.873,.929,.967,1],
                       [0,0,.045,.038,.023,.023,.024,.019,.009,0])
def plant(r,start,side):
    c=start+.227*stride
    forward=r.forward(c)
    tangent=unit(forward+right(forward)*side*.090)
    return r.p(c)+right(forward)*((.072+.004*math.cos(1.43*c))*side),tangent
def shoe(r,s,c):
    sg=1 if c=='R' else -1
    k=s/stride-(.5 if c=='R' else 0)
    phase=k%1
    stepid=math.floor(k)
    start=(stepid+(.5 if sg>0 else 0))*stride
    pt,axis=plant(r,start,sg)
    nxt,other=plant(r,start+stride,sg)
    # Straight portions of a support event keep a fixed world anchor, even on a curve.
    u=max(0.,min(1.,(phase-.61)/.39))
    t=u*u*(3.-2.*u)
    t+=.60*u*u*(1-u)*(1-u)
    # Slightly softer acceleration at toe-off and heel-strike.
    t=.73*t+.27*u**3*(10-15*u+6*u*u)
    f=unit(axis*(1-t)+other*t);ac=right(f)
    mid=pt+(nxt-pt)*t+sg*.021*math.sin(u*math.pi)**2*ac
    ph=math.radians(float(pitch(phase)))
    # Ease the angular velocity through the periodic heel strike, retaining the pinned spans.
    if phase>.947 or phase<.044:
        t0=.947;t1=1.044;t=(phase+(phase<.044)-t0)/(t1-t0)
        ph=math.radians((1-t)**3*float(pitch(t0))+3*t*(1-t)**2*(float(pitch(t0))+float(pitch(t0,1))*(t1-t0)/3)+3*t*t*(1-t)*(float(pitch(.044))-float(pitch(.044,1))*(t1-t0)/3)+t**3*float(pitch(.044)))
    v=f*math.cos(ph)+U*math.sin(ph)
    up=U*math.cos(ph)-f*math.sin(ph)
    # Articulated outsole. Bend at the ball so that the forefoot stays flat
    # while the heel rises. Roll onto the toe for the final push.
    q=ph if ph>=0 else ph*smooth(.495,.678,phase)
    qv=f*math.cos(q)+U*math.sin(q)
    qu=U*math.cos(q)-f*math.sin(q)
    if ph>=0:
        heel=mid-.1*f
        ball=heel+.18*v
        toe=ball+.066*qv
    else:
        toe=mid+.146*f
        ball=toe-.066*qv
        heel=ball-.18*v
    dz=float(lift(phase))*U
    heel+=dz;ball+=dz;toe+=dz
    return dict(base=heel,ball=ball,toe=toe,ankle=heel+.052*v+.082*up,ac=ac,up=up,f=v,qu=qu,qv=qv,phi=phase,id=stepid,axis=f)
def joint(p,q,hint,l1,l2):
    delta=q-p;d=np.linalg.norm(delta);u=delta/d
    along=(d*d+l1*l1-l2*l2)/2/d
    g=l1*l1-along**2
    bend=math.sqrt(.5*(g+math.sqrt(g*g+.000004)))
    return p+u*along+unit(hint-(hint@u)*u)*bend
def body(r,s):
    ph=s/stride%1;w=ph*math.tau
    k,fn,h,ys=old.cycle()
    v=fn(ph)*[h,ys*stride/old.stride,h]
    orig=r.p(s);f=r.forward(s);a=right(f)
    raw={n:dx*a+dy*f+dz*U for n,(dx,dy,dz) in zip(k,v)}
    # Recorded lateral weight transfer, softer vertical rebound, low pelvis.
    feet={c:shoe(r,s,c) for c in 'LR'}
    root=raw['pelvis']
    # The gait captured from a relaxed walker was a little tall and symmetrical.
    # Move into the support hip, varying the balance with turn and breathing.
    turn=(r.forward(s+.65)-r.forward(s-.45))@a
    roll=math.sin(w-.54)
    power=.91+.075*math.cos(s*.92)+.035*math.sin(1.72*s)
    pelvis=orig+(root@a*1.13*power+.038*turn)*a+(root@f*.80-.017)*f+(.916+.56*(root[2]-.933))*U
    hips={c:pelvis+raw[c+'hip']-root for c in 'LR'}
    length=max(np.linalg.norm(hips[c]-feet[c]['ankle']) for c in 'LR')
    d=length-.872
    sink=(d+math.sqrt(d*d+.000035))*.54
    pelvis-=U*sink
    K={'root':orig,'a':a,'f':f,'phase':ph,'pelvis':pelvis,'feet':feet}
    for c in 'LR':
        hip=K[c+'hip']=hips[c]-sink*U
        ank=K[c+'ankle']=feet[c]['ankle']
        K[c+'knee']=joint(hip,ank,.77*f+.23*feet[c]['axis']+(.05 if c=='R' else -.05)*a,.443,.438)
    # Pitch into the load, lean left to counter its off-centre mass. Small head
    # lead on the bend. A deliberately subtle re-grip occurs on the long return.
    def beat(a,b,c,d):return smooth(a,b,s)*(1-smooth(c,d,s))
    readjust=beat(5.02,5.46,5.63,6.41) if r==lanes[1] else .83*beat(9.28,9.85,9.97,10.74)
    glance=.24*beat(6.85,7.46,8.03,9.02)-.105*beat(10.6,11.24,11.82,12.66) if r==lanes[0] else -.15*beat(3.21,3.9,4.43,5.23)
    K['glance']=glance
    K['blink']=max(beat(x,x+.062,x+.084,x+.171) for x in (4.28,8.79,12.27,17.6))
    lag=math.sin(w-.65);breath=math.sin(s*1.35+.33)
    rise=.474+.002*math.sin(2*w-1.45)+.005*breath+.005*readjust
    lean=.092+.006*math.cos(2*w-.37)+.009*breath+.014*readjust
    lead=r.forward(s+.38)
    shoulder=pelvis+rise*U+lean*lead-(.037+.012*lag+.008*readjust)*a
    # Shoulder on the load side lifts, forearm keeps the gathered bag in tension.
    rot=unit(raw['Rshoulder']-raw['Lshoulder'])
    A=unit(a+f*(rot@f*1.24+.048-.10*glance+.028*turn)+U*(.060+.039*lag+.073*readjust))
    B=unit(np.cross(A,U))
    K['Rshoulder']=sr=shoulder+.188*A
    K['Lshoulder']=sl=shoulder-.188*A
    look=unit(r.forward(s+.87)+a*(glance-.039+.044*math.sin(.89*s)))
    K['neck']=shoulder+.069*U+.029*lead
    K['head']=shoulder+(.184+.002*lag+.006*math.cos(2*w+.19)-.014*readjust)*U+.067*look-.018*a+.009*math.cos(w+.35)*f
    K['look']=look
    # Free arm follows the recorded swing with a damped arc and relaxed fingers.
    d=raw['Lelbow']-raw['Lshoulder']
    e=K['Lelbow']=sl+.291*unit(d-.023*a-.037*f+.014*power*math.sin(w-2.1)*f)
    delayed=fn((ph-.025)%1)
    dh=delayed[k.index('Lwrist')]-delayed[k.index('Lelbow')]
    d=dh[0]*a+dh[1]*f+dh[2]*U
    wrist=K['Lwrist']=e+.239*unit((.60*power*(d@f)+.012*readjust-.01)*f+(d@U)*U+.42*(d@a)*a)
    K['Lhand']=wrist+.148*unit(.64*unit(wrist-e)-.45*U+(.015+.10*math.sin(w-2.31))*f+.09*a)
    grip=sr+(.163+.015*readjust)*B-.078*A+(-.047+.007*math.sin(w-.3)+.041*readjust)*U
    K['Rhand']=grip
    K['Rwrist']=wr=grip-.066*U-.004*B+.026*A
    K['Relbow']=joint(sr,wr,.38*A-.92*U+.012*B,.298,.248)
    # The knot follows the shoulder. Bottom of sack lags, stays behind the back
    # and shifts towards the outside of a turn.
    drift=(r.forward(s+.52)-r.forward(s-.52))@a
    K['sling']=sr+.056*U-.038*A-.026*B+.016*readjust*U
    K['sway']=(.022*math.sin(w-1.62)-drift*.08,.014*math.sin(w+.54)-.027*readjust,.010*math.cos(2*w-1.67)+.032*readjust)
    K['adjust']=readjust
    return K
