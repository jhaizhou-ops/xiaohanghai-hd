from pose import *
import ctypes as ct
lib=ct.CDLL(str(R/'raster.dylib'))
lib.draw.argtypes=[ct.c_int,ct.c_int,ct.c_void_p,ct.c_void_p,ct.c_int,ct.c_void_p,ct.c_void_p,ct.c_int]
lib.draw.restype=None
atlas=[np.array(Image.open(L/'sprites/sailor_w'/p).convert('RGBA')) for p in ['B/r0_f0.png','B/r1_f0.png','A/r0_f0.png']]
# Material palette, with paired front/back garment reference strokes (u, radius, v top, v bottom).
swatches={
 'blouse':('efe4cb',(89,27,87,164),(93,24,88,165)),
 'trouser':('839593',(101,10,166,278),(102,10,171,278)),
 'cuff':('97a4a0',(100,10,264,278),(104,9,264,278)),
 'cap':('b64532',(89,14,37,57),(90,14,45,64)),
 'brim':('8f3226',(89,15,50,57),(90,14,57,64)),
 'flesh':('dfab80',(89,10,56,81),(92,10,68,83)),
 'hair':('634331',(86,8,58,64),(91,10,63,78)),
 'sleeve':('e8dac0',(120,8,96,155),(121,8,98,155)),
 'skin':('d8a87c',(133,3,154,193),(131,3,155,188)),
 'sock':('caa57a',(97,5,278,307),(79,4,276,301)),
 'shoe':('574638',(79,6,320,333),(94,5,317,333)),
 'bundle':('ae9269',(44,14,116,176),(52,17,113,176)),
 'strap':('9c7550',(65,3,88,119),(71,3,92,120)),
 'belt':('634737',(92,21,159,165),(90,18,163,168)),
 'ink':('53392b',None,None),'collar':('fff1d8',None,None)}
for name,(col,fr,bk) in swatches.items():swatches[name]=(np.array(list(bytes.fromhex(col)),float),fr,bk)
@functools.lru_cache(None)
def mesh(M,N):
    t=np.arange(N)*math.tau/N
    a=np.arange((M-1)*N);b=a//N*N+(a+1)%N
    tri=np.array([[a,a+N,b],[b,a+N,b+N]]).transpose(2,0,1).reshape(-1,3)
    return np.cos(t)[None,:,None],np.sin(t)[None,:,None],tri
def tex(texid,map_,x,y,c):
    cx,rad,y0,y1=map_
    # preserve the registration of the shirt opening, cuffs and other strokes
    u=np.clip(np.rint(cx+rad*x),0,atlas[texid].shape[1]-1).astype(int)
    v=np.clip(np.rint(y0+(y1-y0)*y),0,atlas[texid].shape[0]-1).astype(int)
    rgba=atlas[texid][v,u]
    a=rgba[...,3:4]/255
    return c*(1-a)+rgba[...,:3]*a
@functools.lru_cache(None)
def color(name,M,N,ts):
    c,fr,bk=swatches[name]
    co,si,_=mesh(M,N)
    y=np.array(ts)[:,None]
    if fr:
        left=tex(0,fr,-co[...,0],y,c)
        rightcol=tex(1,bk,co[...,0],y,c)
        w=np.clip(.5+si*3,0,1)
        C=w*left+(1-w)*rightcol
        if name=='bundle':
            C=C*.30+.70*tex(2,(55,15,125,189),si[...,0],y,c)
        k=.93 if name in ['blouse','flesh','trouser','bundle','cap'] else .67
        C=C*k+c*(1-k)
    else:C=np.broadcast_to(c,(M,N,3)).copy()
    # Narrow, surface-bound pencil hatching follows cross sections on the textile.
    theta=np.arange(N)[None,:]*math.tau/N
    wash=3*np.sin(theta*7+20*y)+3*np.sin(theta*4-32*y)
    if name in ('trouser','blouse','bundle','cap','sleeve'):
        wash-=13*np.maximum(0,np.cos(13*theta+36*y))**5
        if name in ['blouse','trouser']: wash-=20*np.maximum(0,np.sin(9*theta+5*np.sin(8*y)))**8*(y>.61)
    if name in ['bundle','trouser','sleeve','blouse','cuff']:
        # Additional ink clusters, dense in creases, registered to garment space
        strokes=np.cos(theta*6+y**2*5+np.sin(y*9))
        wash-=22*np.maximum(0,strokes)**13
        if name=='bundle':wash-=30*np.maximum(0,np.cos(theta*4+3*y))**8
        if name=='blouse':wash-=25*(np.abs(co[...,0])<.04)*(si[...,0]>.5)
    return c,C+wash[...,None]
light=unit(np.array([-.48,.34,.8]))
class Figure:
 def __init__(self,K):
    self.K=K;self.a=K['a'];self.f=K['f'];self.v=[];self.tr=[];self.n=0
 def loft(self,mat,O,A,B,profile,group,ns=20):
    # ring centers, radii across and fore/aft; strokes anchored to the ring material coordinates
    P=np.array(profile);M=len(P)
    co,si,tr=mesh(M,ns)
    z=P[:,0]; nms=unit(np.cross(A,B))
    if nms[2]<0:nms=-nms
    pts=np.stack([O(t) for t in z])
    x=(P[:,1,None,None]*co)*A;y=(P[:,2,None,None]*si)*B
    V=pts[:,None,:]+x+y
    dr=np.gradient(V,axis=0);dq=np.roll(V,-1,axis=1)-np.roll(V,1,axis=1)
    nor=unit(np.cross(dr,dq))
    nor*=np.where(np.sum(nor*(x+y),axis=2,keepdims=True)<0,-1,1)
    d=nor@light
    t=tuple(np.round((z-z[0])/(z[-1]-z[0]),5))
    c,C=color(mat,M,ns,t)
    # B: three-tone wash. C: guide painting, continuous diffuse modulation.
    tint=np.array([.93,1.,1.04])
    b=(c*np.where(d[...,None]>.38,1.035,np.where(d[...,None]>-.25,.919,.765)))
    b=b*np.where(d[...,None]<-.25,tint,1)
    C=(C-134)*1.10+132;C=C*(.932+.14*d[...,None])+np.maximum(0,-d[...,None])*np.array([-8,1,6])
    X=project(V);dep=V[...,1:2]+100
    self.v.append(np.concatenate([X,dep,b,C,np.full_like(dep,group)],axis=-1).reshape(-1,10))
    self.tr.append(tr+self.n);self.n+=M*ns
 def tube(self,mat,p,q,profile,g,ns=14,aa=None):
    n=unit(q-p)
    aa=self.a if aa is None else aa
    a=unit(aa-(aa@n)*n)
    b=unit(np.cross(n,a))
    if b@self.f<0:b=-b
    self.loft(mat,lambda t:p+(q-p)*t,a,b,[(t,x,x*ratio) for t,x,ratio in profile],g,ns)
 def cord(self,mat,p,q,r,g):
    self.tube(mat,p,q,[(-.05,.002,1),(0,r,1),(1,r,1),(1.05,.002,1)],g,9)
 def make(self):
    K=self.K;a=self.a;f=self.f
    P=K['pelvis'];S=(K['Rshoulder']+K['Lshoulder'])/2
    A=unit(K['Rshoulder']-K['Lshoulder']);B=unit(np.cross(A,U))
    # rolled breeches, shin, low-cut shoe with separate ball and toe
    for side,c in enumerate('LR'):
        hip=K[c+'hip'];kn=K[c+'knee'];ft=K['feet'][c];ank=ft['ankle']
        gr=5+side
        self.tube('trouser',hip,kn,[(-.21,.034,1),(-.14,.092,1.21),(.02,.113,1.21),(.17,.11,1.25),(.48,.098,1.13),(.77,.081,1.11),(.93,.086,1.04),(1.06,.078,1.07),(1.13,.01,1)],gr,22)
        self.tube('sock',kn,ank,[(0,.047,1),(.26,.062,1.22),(.51,.054,1.19),(.83,.036,1.17),(1,.034,1.15),(1.035,.031,1.1)],8+side)
        self.tube('trouser',kn,ank,[(-.16,.044,1),(-.06,.079,1.1),(.06,.078,1.1),(.2,.081,1.09),(.29,.076,1),(.36,.065,1)],gr)
        self.tube('cuff',kn,ank,[(.235,.083,1.07),(.255,.087,1.05),(.36,.082,1.04),(.375,.071,1.04)],10+side)
        Fw=ft['f'];up=ft['up'];ac=ft['ac']
        def sole(t):
            return ft['base']+(ft['ball']-ft['base'])*t if t<=1 else ft['ball']+(ft['toe']-ft['ball'])*(t-1)/.36
        shape=[(0,.038,.034),(.1,.049,.044),(.29,.05,.054),(.5,.051,.052),(.86,.056,.039),(1,.057,.035),(1.28,.048,.029),(1.36,.016,.018)]
        self.loft('shoe',lambda t:sole(t)+up*dict((x,z) for x,y,z in shape)[t],ac,up,shape,12+side,16)
    self.loft('trouser',lambda t:P+t*U,a,f,[(.108,.155,.114),(.024,.196,.134),(-.057,.201,.13),(-.102,.14,.1),(-.13,.045,.04)],5)
    self.loft('belt',lambda t:P+t*U,a,f,[(.094,.189,.139),(.056,.188,.141)],4)
    self.loft('blouse',lambda t:S*(1-t)+(P+.076*U)*t,A,B,[(-.102,.065,.084),(-.07,.157,.107),(-.015,.205,.124),(.07,.21,.143),(.17,.202,.151),(.28,.195,.151),(.39,.188,.147),(.5,.177,.146),(.61,.177,.138),(.7,.179,.139),(.79,.187,.143),(.86,.19,.146),(.96,.178,.136),(1,.16,.121)],1,32)
    self.tube('skin',K['neck']-.099*U,K['head'],[(0,.068,1),(.67,.062,1),(1,.069,1)],17)
    # Open collar and ink edges
    for sg in [-1,1]:
        self.cord('collar',S+.082*sg*A+.128*B+.038*U,S+.009*sg*A+.158*B-.123*U,.014,18)
    self.loft('skin',lambda t:S+t*U+B*(.141-.16*t),A,B,[(.033,.067,.024),(-.068,.042,.021),(-.138,.005,.018)],19)
    # red cap, dark hair, nose, brow and ear
    h=K['head']
    self.loft('flesh',lambda t:h+t*U+max(0,-t)*.34*f,a,f,[(.1,.02,.023),(.065,.079,.094),(.035,.089,.102),(.01,.089,.104),(-.025,.084,.098),(-.05,.079,.09),(-.082,.064,.08),(-.11,.046,.061),(-.125,.01,.026)],20,26)
    self.loft('hair',lambda t:h+t*U-.047*f,a,f,[(.078,.07,.05),(.02,.093,.069),(-.047,.089,.066),(-.09,.052,.044)],21)
    self.loft('cap',lambda t:h+t*U-t*.26*f,a,f,[(.157,.009,.008),(.147,.043,.056),(.127,.067,.077),(.093,.087,.099),(.052,.103,.121),(.03,.101,.118)],22,24)
    self.loft('brim',lambda t:h+t*U-.006*f,a,f,[(.068,.103,.121),(.049,.109,.125),(.026,.108,.126),(.019,.098,.12)],23,24)
    self.cord('ink',h+.111*f-.074*U-.014*a,h+.111*f-.074*U+.017*a,.0035,25)
    self.cord('flesh',h+.097*f,h+.124*f-.045*U,.017,20)
    for sg in [-1,1]:
        self.cord('ink',h+.096*f+.022*sg*a-.012*U,h+.088*f+.048*sg*a-.012*U,.006,25)
        self.cord('skin',h+.088*sg*a,h+.087*sg*a-.043*U,.02,20)
    # cloth bundle and suspender, bob slightly delayed relative to shoulder
    base=K['Rshoulder']-.166*B+.013*A+(.017*math.sin(math.tau*K['phase'])-.005)*U
    self.loft('bundle',lambda t:base+t*U+.05*t*A+.22*t*B,A,B,[(.048,.013,.021),(-.015,.07,.079),(-.088,.118,.103),(-.22,.165,.141),(-.32,.171,.152),(-.426,.148,.137),(-.513,.099,.082),(-.526,.04,.035)],26,25)
    self.cord('strap',base,K['Rshoulder']+.063*U-.023*A,.037,27)
    self.cord('strap',K['Rshoulder']+.063*U-.023*A,K['Rhand']-.032*U,.025,27)
    for j,c in enumerate('LR'):
        sh=K[c+'shoulder'];e=K[c+'elbow'];w=K[c+'wrist'];d=K[c+'hand']
        self.tube('sleeve',sh,e,[(-.15,.019,1),(-.072,.062,1),(.078,.076,1.09),(.36,.071,1.09),(.66,.065,1.15),(.75,.079,1),(.89,.072,1.06),(1.04,.067,1),(1.14,.02,1)],28+j)
        self.tube('collar',sh,e,[(.77,.078,1.08),(.83,.085,1),(.96,.079,1.06),(1,.069,1)],30+j)
        self.tube('skin',e,w,[(-.18,.035,1),(-.025,.054,1.06),(.29,.049,1.11),(.85,.03,1.03),(1.1,.029,1.1)],32+j)
        self.tube('skin',w,d,[(-.12,.019,1),(0,.031,1.15),(.47,.036,1.22),(.86,.032,1.09),(1,.016,1)],32+j)
    return self
 def render(self,xy,S=5,W=112,HH=150):
    v=np.vstack(self.v).astype('f');v[:,:2]=(v[:,:2]-xy)*S
    tri=np.vstack(self.tr).astype('i')
    outs=[np.zeros((S*HH,S*W,4),np.uint8) for i in range(2)]
    lib.draw(W*S,HH*S,v.ctypes.data,tri.ctypes.data,len(tri),*[z.ctypes.data for z in outs],S)
    return [Image.fromarray(t) for t in outs]
if __name__=='__main__':
 out=Image.new('RGB',(6*310,2*480),'#cee0e6')
 for j,i in enumerate([120,273,360,610,775,1380]):
    r,s=which(i);K=body(r,s)
    xy=np.round(project(K['root'])).astype(int)-[56,125]
    for m,z in enumerate(Figure(K).make().render(xy)):
        b=z.getbbox()
        if b:out.paste(z,(j*310+155-(b[0]+b[2])//2,480*m+467-b[3]),z)
 out.save('study.png')
