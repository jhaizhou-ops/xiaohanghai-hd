from loadwalk import *
from materials import names,palette
import sailor as legacy
from sailor import mesh
import ctypes as ct
for name,col in [('sole','4c4339'),('thread','b69f75'),('rope','d5bb88'),('crease','705952'),('tie','745342'),('sash','7d5540'),('buckle','d3b17b'),('shine','f6efd9'),('eye','49362d'),('lip','a75e47'),('trim','91806b'),('finger','d3a076'),('knuckle','edc398'),('curl','4d382e'),('dark','523a2b')]:
    legacy.swatches[name]=(np.array(list(bytes.fromhex(col)),float),None,None)
class Figure(legacy.Figure):
 def loft(self,mat,O,A,B,profile,group,ns=24):
    if mat not in names:
        return super().loft(mat,O,A,B,profile,group,ns)
    m=len(profile);P=np.array(profile)
    co,si,tr=mesh(m,ns)
    t=P[:,0]; v=(t-t[0])/(t[-1]-t[0])
    z=v[:,None,None];theta=np.arange(ns)[None,:,None]*math.tau/ns
    pts=np.stack([O(i) for i in t])[:,None,:]
    ph=self.K['phase']*math.tau
    radius=1.;fold=0
    if mat in ('thighL','thighR','knee','shirt','bag','sleeve','fold','cuff'):
        # Needle-thin wrinkles break the mechanical contour. Shading remains attached
        # to the fibres when the elbow or knee compresses.
        strength={'shirt':.047,'bag':.06,'fold':.083,'sleeve':.065,'cuff':.075}.get(mat,.045)
        amount=(.44+z*.56) if mat!='bag' else (.84-z*.48)
        wr=theta*6+4*z+.45*np.sin(theta*4+ph+z*5)
        radius=1+strength*amount*(np.sin(wr)+.54*np.sin(3*theta-13*z)+.45*np.sin(theta*10+9*z))
        fold=6.*np.cos(wr)*amount
        if mat in ('fold','cuff'):
            pts=pts+U*(.009*np.sin(theta*3+.6)+.004*np.sin(theta*7+z))
        if mat=='shirt':
            pts=pts+U*(.013*z*z*np.sin(theta*5+z)+.008*z*np.sin(theta*2+ph))
    xx=co*P[:,1,None,None]*radius;yy=si*P[:,2,None,None]*radius
    V=pts+xx*A+yy*B
    if mat=='face':
        # Brow and nose are part of the facial surface, not separate ink cylinders.
        nose=np.exp(-((z-.56)/.177)**2-((co)/.163)**2)*(si>.6)
        V+=.025*nose*B
    if mat=='hat':
        V+=U*(.01*np.sin(theta*2+.65)*z-.011*si*si*z*(si<0))
    d1=np.roll(V,-1,axis=1)-np.roll(V,1,axis=1)
    d2=np.gradient(V,axis=0)
    normal=unit(np.cross(d1,d2))
    normal*=np.where(np.sum(normal*(xx*A+yy*B),axis=2,keepdims=True)<0,-1,1)
    ldot=(normal@legacy.light)[...,None]
    # Thin warm wash in light; a broken cool ink shadow on the turned-away side.
    dark=np.clip((.26-ldot)*1.22,0,1)
    shade=(3.8+fold+4.7*ldot)-dark*np.array([26,19,11])
    if mat=='face':
        shade=shade*.62-17*np.maximum(0,.37-z)-29*np.maximum(0,z-.72)
    if mat=='neck':shade-=18
    if mat=='hat':shade-=np.array([13,22,17])
    if mat=='sleeve':shade-=9*np.maximum(0,z-.64)
    if mat in ['thighL','thighR','knee','calf']:
        other=self.K['Rknee' if group in (5,8) else 'Lknee']
        shade=shade-17*np.clip(.76-(V-other)@self.f*2,0,1)[...,None]
    if mat=='bag':shade-=np.array([14,11,9])
    if mat=='shirt':shade-=16*np.maximum(0,co)*np.maximum(0,1-z)
    if mat in ('face','shirt','bag','grip','sleeve','cuff','thighL','thighR'):
        shade+=2.1*np.sin(theta*22+z*24)
    out=np.empty((m,ns,10))
    out[...,:2]=project(V);out[...,2]=V[...,1]+100
    out[...,3]=np.arange(ns)/ns;out[...,4]=v[:,None];out[...,5]=-1-names.index(mat)
    if mat=='face':
        # Lid passes over the painted eye, without changing the face contour.
        blink=self.K['blink']
        out[...,4]+=.093*blink*np.exp(-((z[:,:,0]-.335)/.073)**2)*(si[...,0]>.52)
    out[...,6:9]=shade;out[...,9]=group
    self.v.append(out.reshape(-1,10));self.tr.append(tr+self.n);self.n+=m*ns
 def strand(self,mat,points,r,g,sides=7):
    # tapered hand-placed seams in garment space
    pts=np.array(points); tang=unit(np.gradient(pts,axis=0))
    axis=np.eye(3)[np.argmin(abs(tang[0]))]
    u=unit(np.cross(tang,axis)); b=np.cross(tang,u)
    co,si,tr=mesh(len(pts),sides)
    w=np.ones(len(pts))*r;w[0]*=.36;w[-1]*=.4
    xyz=pts[:,None,:]+w[:,None,None]*(co*u[:,None,:]+si*b[:,None,:])
    col=legacy.swatches[mat][0]
    V=np.zeros((len(pts),sides,10));V[:,:,:2]=project(xyz);V[:,:,2]=100+xyz[:,:,1];V[:,:,3:6]=col;V[:,:,6:9]=col;V[:,:,9]=g
    self.v.append(V.reshape(-1,10));self.tr.append(tr+self.n);self.n+=sides*len(pts)
 def boot(self,ft,side):
    # Actual flat-bottomed leather outsole. Two separate local frames articulate at the ball.
    a=ft['ac'];g=12+side;A=ft['base'];B=ft['ball'];T=ft['toe']
    self.solepoints=[]
    def arc(t):
        if t<=1:return (1-t)*A+t*B
        return B+(T-B)*(t-1)/(.066/.18)
    def patch(mat,profile,lower):
        M=len(profile);ns=18
        co,si,tr=mesh(M,ns)
        # Superelliptical shoe section. Flatten the central contact patch.
        co=np.sign(co)*abs(co)**.76; si=np.sign(si)*abs(si)**.81
        rings=[]
        for j,(t,w,height) in enumerate(profile):
            up=ft['up'] if t<.999 else ft['qu']
            if abs(t-1)<.001:up=unit(ft['up']+ft['qu'])
            zz=lower+(height-lower)*np.maximum(0,(si[0]+.68)/1.68)
            rings.append(arc(t)+a*co[0]*w+up*zz)
            if lower==0:self.solepoints.append(arc(t))
        xyz=np.array(rings)
        col=legacy.swatches[mat][0]
        luma=(.91+.28*si+.09*co)*col+np.sin(8*si+5*co)*5
        V=np.zeros((M,ns,10));V[...,:2]=project(xyz);V[...,2]=100+xyz[...,1];V[...,3:6]=luma;V[...,6:9]=luma;V[...,9]=g
        self.v.append(V.reshape(-1,10));self.tr.append(tr+self.n);self.n+=M*ns
    patch('sole',[(0,.006,.017),(.04,.039,.018),(.18,.048,.019),(.65,.05,.016),(1,.056,.018),(1.21,.05,.019),(1.32,.031,.018),(1.366,.004,.017)],0)
    patch('shoe',[(.006,.003,.025),(.053,.037,.066),(.21,.045,.092),(.35,.046,.095),(.62,.049,.082),(.85,.052,.062),(1,.053,.059),(1.25,.044,.05),(1.36,.005,.029)],.013)
    for t in [.40,.52,.63]:
        self.strand('trim',[arc(t)+ft['up']*.054-a*.046,arc(t)+ft['up']*(.1-t*.022),arc(t)+ft['up']*.052+a*.043],.004,g)
 def make(self):
    K=self.K;a=self.a;f=self.f;P=K['pelvis']
    S=(K['Rshoulder']+K['Lshoulder'])/2
    A=unit(K['Rshoulder']-K['Lshoulder']);B=unit(np.cross(A,U))
    for side,c in enumerate('LR'):
        sg=side*2-1
        hip=K[c+'hip'];kn=K[c+'knee'];ft=K['feet'][c];ank=ft['ankle']
        gr=5+side
        self.tube('thigh'+c,hip,kn,[(-.24,.03,1.14),(-.14,.093,1.16),(.012,.107,1.21),(.17,.114,1.2),(.4,.109,1.15),(.61,.095,1.14),(.70,.099,1.17),(.78,.092,1.09),(.84,.097,1.09),(.93,.086,1.13),(1.02,.084,1.13),(1.14,.032,1)],gr,26)
        self.tube('calf',kn,ank,[(0,.047,1),(.29,.061,1.22),(.44,.056,1.19),(.77,.036,1.14),(.96,.033,1.14),(1.1,.032,1.1)],8+side)
        self.tube('knee',kn,ank,[(-.18,.045,1),(-.07,.079,1.15),(.02,.09,1.05),(.12,.085,1.08),(.15,.091,1.1),(.23,.079,1.10),(.33,.07,1.08)],gr)
        self.tube('cuff',kn,ank,[(.212,.068,1.04),(.229,.086,1.08),(.238,.095,1.07),(.294,.092,1.04),(.32,.089,1.1),(.334,.066,1.07)],10+side)
        self.boot(ft,side)
    self.loft('hip',lambda t:P+t*U,a,f,[(.116,.154,.106),(.055,.185,.122),(-.022,.194,.131),(-.081,.171,.128),(-.11,.092,.067),(-.14,.028,.03)],5)
    self.loft('sash',lambda t:P+t*U,a,f,[(.112,.177,.128),(.09,.193,.135),(.072,.194,.131),(.043,.192,.138),(.036,.179,.123)],4,32)
    self.loft('belt',lambda t:P+t*U,a,f,[(.075,.194,.14),(.049,.195,.143)],4,32)
    self.strand('buckle',[P+f*.142+a*x+U*z for x,z in [(-.024,.051),(-.027,.077),(.022,.077),(.022,.048),(-.026,.048)]],.006,4)
    shape=[(-.117,.074,.076),(-.088,.129,.107),(-.047,.175,.125),(.015,.199,.135),(.12,.205,.146),(.255,.194,.153),(.355,.183,.150),(.46,.186,.143),(.57,.183,.136),(.65,.186,.136),(.76,.18,.14),(.84,.201,.148),(.92,.194,.154),(.97,.185,.146),(1.035,.16,.117)]
    shirt=lambda t:S*(1-t)+(P+.088*U)*t+.013*math.sin(math.pi*t)*B
    self.loft('shirt',shirt,A,B,shape,1,48)
    for sg in (-1,1):
        self.strand('trim',[shirt(t)+A*sg*q+B*p for t,q,p in [(.48,.155,.072),(.66,.12,.109),(.84,.087,.136),(.97,.077,.136)]],.0038,1)
    self.tube('neck',K['neck']-.086*U-.022*B,K['head'],[(0,.082,1),(.35,.061,1.1),(.7,.058,1.13),(1,.063,1)],17)
    # Stand collar with narrow folded lapels. Open over the painted V.
    for sg in [-1,1]:
        q=[S+.066*sg*A+.020*B+.070*U,S+.092*sg*A+.087*B+.033*U,S+.075*sg*A+.135*B+.007*U,S+.033*sg*A+.163*B-.079*U,S+.003*sg*A+.168*B-.133*U]
        self.strand('collar',q,.011,1)
        self.strand('crease',[x-.012*sg*A+.005*B for x in q],.0036,1)
    self.head(K['head'],K['look'])
    self.bundle(K,S,A,B)
    for j,c in enumerate('LR'):
        sh=K[c+'shoulder'];e=K[c+'elbow'];w=K[c+'wrist'];hand=K[c+'hand']
        self.tube('sleeve',sh,e,[(-.14,.029,1),(-.093,.057,1.06),(.04,.079,1.12),(.19,.083,1.09),(.32,.078,1.15),(.55,.072,1.12),(.63,.081,1.04),(.745,.074,1.12),(.788,.089,1.06),(.92,.077,1.02),(1,.06,1)],28+j,28)
        self.tube('fold',sh,e,[(.714,.068,1),(.735,.089,1.03),(.79,.093,1.12),(.86,.092,1.06),(.91,.095,1.03),(.97,.076,1.08),(.973,.056,1)],30+j,28)
        self.tube('arm',e,w,[(-.18,.038,1),(-.03,.053,1),(.17,.054,1.07),(.37,.048,1.09),(.78,.032,1.1),(.96,.027,1.14),(1.07,.025,1.05)],32+j,22)
        if j:self.grab(w,hand,A,B)
        else:self.fingers(w,hand,a,f)
    return self
 def grab(self,w,h,A,B):
    # Four bent digits around the webbing. Thumb lies across the index finger.
    self.tube('grip',h+.04*U,w,[(0,.012,1),(.14,.032,1),(.45,.041,.87),(.79,.032,.98),(1,.023,1)],33,24)
    for j in range(4):
        p=h+(.024-.018*j)*U+.002*j*A+.004*(1-abs(j-1))*B
        self.strand('finger',[p-.037*A,p+.033*B-.027*A,p+.044*B+.008*A+.004*U,p+.031*B+.034*A+.003*U,p-.004*B+.036*A],.011,33)
        if j<3:self.strand('crease',[p+.040*B-.018*A-.009*U,p+.054*B+.006*A-.005*U,p+.04*B+.028*A-.006*U],.003,33)
        self.strand('knuckle',[p+.038*B-.027*A,p+.052*B+.008*A,p+.039*B+.031*A],.0045,33)
    self.strand('knuckle',[w-.016*A,h-.041*U+.022*B-.039*A,h-.007*U+.044*B-.038*A,h+.019*U+.053*B-.022*A,h+.022*U+.049*B-.006*A],.014,33)
 def fingers(self,w,h,a,f):
    d=unit(h-w);b=unit(f-d*(f@d));n=unit(np.cross(b,d))
    if n@a<0:n=-n
    centre=w+.082*d
    self.loft('hand',lambda t:w+(centre-w)*t,n,b,[(-.12,.022,.025),(.11,.023,.029),(.49,.024,.039),(.84,.023,.041),(1,.016,.034),(1.12,.006,.027)],32,20)
    clench=.39+.17*math.sin(self.K['phase']*math.tau-.41)+.08*self.K['adjust']
    for j in range(4):
        start=centre+b*(.026-.017*j)
        length=[.067,.078,.071,.052][j]
        mid=start+length*(d*.51+b*.04)
        end=mid+length*(.36*d+clench*n+.058*b)
        self.strand('finger',[start-.023*d,start,mid,end,end+n*.013-.008*d],.010 if j<3 else .008,32)
        self.strand('knuckle',[start-.013*d-n*.007,start-.009*n,mid-.008*n],.0043,32)
    self.strand('finger',[w+.021*d+.019*b,w+.043*d+.038*b+.008*n,w+.069*d+.051*b+.014*n,w+.080*d+.047*b+.03*n],.013,32)
 def head(self,h,f):
    a=right(f)
    # Compact cap with a tilted fold. The painted brow, eyes and lips are registered
    # to the nose and jaw rings rather than attached to the screen.
    tilt=.043+.038*self.K['adjust']+.016*math.sin(2*math.pi*self.K['phase'])
    u=unit(U-tilt*f+.05*a);f=unit(f+tilt*U);h=h+.003*U
    self.loft('face',lambda t:h+u*(.05-.172*t)+f*(.006+.03*t*t),a,f,
      [(0,.086,.099),(.08,.089,.104),(.16,.091,.108),(.23,.09,.108),(.30,.09,.106),(.34,.09,.105),(.395,.089,.107),(.45,.087,.104),(.51,.086,.101),(.59,.081,.097),(.65,.078,.094),(.75,.073,.09),(.84,.066,.08),(.93,.047,.066),(1,.023,.052)],20,48)
    self.loft('hair',lambda t:h+t*u-.047*f,a,f,[(.078,.057,.055),(.036,.092,.083),(-.009,.098,.077),(-.041,.094,.078),(-.076,.077,.066),(-.099,.057,.04)],21,26)
    for sg in [-1,1]:
        self.strand('curl',[h+.078*sg*a+.048*f+.056*u,h+.086*sg*a+.055*f+.018*u,h+.075*sg*a+.057*f-.027*u],.013,21)
        self.strand('finger',[h+.087*sg*a+.018*f+.004*u,h+.098*sg*a+.025*f-.011*u,h+.088*sg*a+.022*f-.038*u],.011,20)
        self.strand('curl',[h+.075*sg*a+.061*f+.032*u,h+.097*sg*a+.042*f+.021*u,h+.092*sg*a+.043*f-.004*u,h+.079*sg*a+.054*f-.021*u],.011,21)
        for j in range(3):
            p=h+sg*(.092-j*.014)*a+(-.012-.027*j)*f
            self.strand('curl',[p+.015*u,p+.009*sg*a-.037*u,p+sg*.008*a-.059*u+.012*f,p+sg*(.013+.009*math.sin(j*4))*a+.025*f-(.065+j*.014)*u],.012,21)
    self.loft('hat',lambda t:h+t*u-(.013+.34*t*t/.14)*f+.115*t*a,a,f,[(.155,.008,.014),(.144,.052,.065),(.13,.078,.089),(.112,.087,.105),(.089,.094,.117),(.075,.099,.121),(.068,.098,.12),(.062,.109,.133),(.041,.112,.135),(.028,.106,.124),(.026,.099,.122)],22,38)
 def bundle(self,K,S,A,B):
    anchor=K['sling'];dx,dy,dz=K['sway']
    # Tie at shoulder, creases fan out into the lower weighted bulge.
    cord=[K['Rhand']-.064*U,K['Rhand']+.013*U,K['Rhand']+.06*U+.014*A-.01*B,anchor+.091*B-.026*U,anchor-.01*U,anchor-.087*B-.024*U,anchor-.149*B-.092*U]
    self.strand('strap',cord,.026,27)
    self.strand('crease',[q+.018*B+.015*A for q in cord],.008,27)
    self.strand('thread',[q+.023*A+.005*B for q in cord],.005,27)
    self.strand('crease',[q-.022*A for q in cord],.006,27)
    def center(t):
        return anchor-U*t+B*(-.060-.218*(1-math.exp(-6*t)))+A*(.065*math.sin(3*t)+.005)+t/.61*(A*dx+B*dy+dz*U)
    shape=[(.021,.02,.024),(.083,.051,.06),(.102,.078,.067),(.137,.102,.093),(.19,.125,.125),(.265,.156,.157),(.34,.188,.167),(.401,.198,.183),(.48,.179,.172),(.534,.195,.161),(.578,.158,.137),(.611,.098,.104),(.626,.011,.03)]
    self.loft('bag',center,A,B,shape,26,44)
    def sample(t,ang,offset=.002):
        wi=np.interp(t,*np.array(shape).T[[0,1]])
        de=np.interp(t,*np.array(shape).T[[0,2]])
        return center(t)+(wi+offset)*math.cos(ang)*A+(de+offset)*math.sin(ang)*B
    for ang in [-1.26,-2.26,-.48,2.89,.04]:
        self.strand('crease',[sample(t,ang+.22*math.sin(t*8)) for t in (.052,.11,.138,.215,.304,.371)],.005,26)
    for t in [.077,.09]:
        self.loft('tie',center,A,B,[(t-.009,.062,.067),(t,.073,.079),(t+.009,.069,.07)],35,22)
    self.strand('rope',[sample(.09,.07),sample(.15,.1)+A*.038,sample(.215,.085)+A*.03,sample(.264,.05)+A*.027],.009,26)
