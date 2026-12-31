"""Local harbour traffic. Model in metres; the oarlock is the fixed pivot."""
from pathlib import Path
import sys,subprocess as sp
from concurrent.futures import ProcessPoolExecutor
from math import pi, sin, cos, tau
import numpy as np
root=Path(__file__).resolve().parent
sys.path[:0]=[str(root.parent),str(root)]
from dress import Cloth,Guest
from ensemble import pose,unit,joint,project,d,q,U

X=np.array([1.,0.,0.])
Y=np.array([0.,1.,0.])
FLEET=['north','cape','souk','strait','min']
# hull length, half beam, bow rake, stem height, band and plank colour
LINES=[(5.18,.704,.16,.24,'slate','tan'),(5.72,.573,.24,.34,'wine','walnut'),
       (5.24,.684,.17,.28,'spinach','oak'),(5.68,.623,.22,.33,'russet','tan'),
       (5.64,.691,.04,.13,'inksoft','walnut')]
class Puller(Guest):
    def arms(self):
        for j,sign in enumerate((-1,1)):
            sh=self.K['LR'[j]+'shoulder']
            axis=unit(np.array([self.sweep,sign,self.heave]))
            lock=self.origin-.291*X+self.width*sign*Y+.575*U
            grip=lock-(self.width-.092)*axis
            tip=lock+1.742*axis
            self.stripe('binding',[lock-.082*U,lock+.013*U],.039,30)
            self.stripe('binding',[grip-.094*axis,tip],.043,32)
            self.stripe('straw',[lock+.052*axis+.033*U,tip-.32*axis+.033*U],.016,32)
            self.tube('russet',tip-.48*axis,tip,[(0,.029,1),(.31,.08,1.22),(.95,.087,1.12),(1.,.049,1)],34,12)
            self.stripe('binding',[lock-.081*axis,lock+.081*axis],.035,30)
            wrist=grip+.041*U+.057*X
            elbow=joint(sh,wrist,sign*.51*Y-U+.48*X,.318,.262)
            self.tube('linen',sh,elbow,[(-.14,.053,1),(.21,.094,1.13),(.83,.092,1),(1.05,.071,1)],28+j)
            self.tube('fold',elbow,wrist,[(-.08,.081,1),(.14,.098,1.15),(.28,.066,1)],30+j)
            self.tube('arm',elbow,wrist,[(.19,.055,1.1),(.62,.041,1),(1.09,.031,1)],32+j)
            self.tube('hand',wrist,grip,[(0,.03,1),(.61,.048,1.21),(1.28,.042,1)],32+j)
def plank(m,pts,color,g=38):
    # Quad strip in world space. One vertex per edge per station.
    a=np.asarray(pts).reshape(-1,3)
    v=np.zeros((len(a),10))
    v[:,:2]=project(a);v[:,2]=100+a[:,1]
    v[:,3:6]=v[:,6:9]=q.legacy.swatches[color][0]*np.array([.89,1.04]*len(pts))[:,None]
    v[:,9]=g
    tri=[[i,i+1,i+2] if i%2==0 else [i+1,i,i+2] for i in range(len(a)-2)]
    m.v.append(v);m.tr.append(np.asarray(tri)+m.n);m.n+=len(v)

def vessel(job):
    index,k=job
    length,width,rake,lift,trim,timber=LINES[index]
    Cloth.region=FLEET[index]
    phase=k/48
    a=phase*tau
    b=pose(-pi/2,0.)
    org=b['root']
    def at(x,y,z):return org+x*X+y*Y+z*U
    # The pull occupies 43 percent of one stroke. Return by feathering.
    arc=pi*(phase/.43 if phase<.43 else 1+(phase-.43)/.57)
    sweep=.497*cos(arc)
    for j,sign in enumerate((-1,1)):
        c='LR'[j]
        foot=at(-.59,sign*.119,.071)
        ankle=foot+.088*U
        hip=at(.037,sign*.088,.465)
        b[c+'hip']=hip;b[c+'ankle']=ankle
        b[c+'knee']=joint(hip,ankle,U-X,.44,.434)
        b['feet'][c].update(ankle=ankle,base=foot,toe=foot-.18*X,ball=foot-.138*X,ac=-Y,up=U,f=-X,qu=U,qv=-X,axis=-X)
    b.update(pelvis=.5*(b['Lhip']+b['Rhip']),idle=1.,turn=.069*sin(a),gesture=0.)
    m=Puller(3,index%2==1,b,'walk',phase*3.74)
    m.origin=org;m.width=width;m.sweep=sweep
    m.heave=-.3-.127*np.tanh(3.9*sin(arc))
    delta=(-.055-.183*cos(arc+.31))*X-.079*cos(arc)**2*U
    m.S+=delta
    for part in ('Lshoulder','Rshoulder','head','neck'):m.K[part]+=delta
    m.K['look']=unit(-X-U*(.19+.143*cos(arc)))
    m.assemble()
    us=np.linspace(-1,1,23)
    def board(u,side,v):
        radius=1-abs(u)**(2.9 if index==4 else 2.15)
        if index in [0,4] and u<0:radius=.42+.58*radius
        if index==4 and u>0:radius=.223+.777*radius
        z=v*(.523+lift*u**4)
        return at(u*(length*.5-(rake+.31)*max(0.,1-v)**1.7*abs(u)**3),side*width*radius*(.733+.267*v),z)
    for side in (-1,1):
        for j,mat in enumerate(['binding',timber,timber,trim,timber]):
            v=j/5
            plank(m,[(board(x,side,v),board(x,side,v+.2)) for x in us],mat)
            m.stripe('inksoft' if j<3 else 'binding',[board(x,side,v) for x in us],.011,39)
        m.stripe('straw',[board(x,side,1) for x in us],.029,39)
        m.stripe('walnut',[board(x,side,.91) for x in us],.026,39)
        for u in (-.77,-.45,.33,.59,.8):
            m.stripe('walnut',[board(u,side,v) for v in (.3,.52,.81,.995)],.014,39)
        for u in (-.56,.48):
            loop=[board(u+.031*cos(th),side,.857+.17*sin(th))+.017*Y*side for th in np.linspace(0,tau,17)]
            m.stripe('corded',loop,.015,39)
    for end in [-1,1]:
        plank(m,[(board(end,-1,v),board(end,1,v)) for v in (0,.5,1)],timber)
    plank(m,[(board(x,-1,.09),board(x,1,.09)) for x in us],'binding')
    for xx in [-1.68,-.81,.062,.85,1.57]:
        m.box(at(xx,0,.368),X,Y,(.094,width*(1-abs(xx*2/length)**2)*.89,.047),'oak',38)
    if index in (0,2):
        for xx in (1.08,1.71):
            m.loft('oak',lambda z:at(xx,0,z),X,Y,[(.83,.228,.23),(.747,.25,.25),(.54,.278,.28),(.31,.231,.23)],38,24)
            for z in (.472,.727,.819):
                r=.26 if z<.8 else .238
                m.loft('binding',lambda h:at(xx,0,h),X,Y,[(z+.018,r,r),(z-.018,r,r)],39,24)
    if index in (1,2,3):
        for xx,zz in [(-1.24,.398),(-1.862,.354),(-1.55,.658)]:
            m.loft('corded' if index!=1 else 'straw',lambda z:at(xx,0,zz+z),X,Y,[(.314,.227,.295),(.24,.308,.329),(.083,.313,.347),(-.04,.277,.271)],36)
            m.stripe('binding',[at(xx,y,zz+z) for y,z in [(-.339,.092),(-.226,.302),(0,.334),(.233,.305),(.337,.068)]],.021,36)
    if index in (3,4):
        # Stitched bamboo hood. Curved ribs, fitted to each gunwale.
        for j in range(10):
            lo=.597+.147*j
            def hood(x,beta):
                height=.47+(.76-.229*(x-1.23)**2)*sin(beta)
                return at(x+.189*cos(beta)-.108*sin(beta),.526*cos(beta),height)
            angles=np.linspace(0,pi,13)
            plank(m,[(hood(lo,theta),hood(lo+.15,theta)) for theta in angles],('tan','oak','tan','maple','tan')[j%5])
            m.stripe('binding',[hood(lo,theta) for theta in angles],.024 if j%3==0 else .011,39)
        for angle in (.085,.38,1.17):
            m.stripe('straw',[hood(v,angle)+.024*Y for v in np.linspace(.598,2.07,15)],.014,39)
        m.stripe('walnut',[hood(2.07,v) for v in angles],.031,39)
    if index==1:
        for xx in (1.01,1.5):
            m.loft('tan',lambda z:at(xx,0,z),X,Y,[(.81,.184,.19),(.56,.271,.25),(.25,.22,.228)],36)
    if index in (0,4):
        for y,z in [(-.17,.69),(.226,.705),(-.052,.93)]:
            m.stripe('rope',[at(-1.52+.33*cos(th),y+.24*sin(th),z-.21) for th in np.linspace(0,tau,26)],.064,38)
    v=np.vstack(m.v).astype('f')
    # Orthographic harbour lens, lower than that of a city street.
    rel=v[:,2]-100-org[1]
    v[:,0]=((v[:,0]-960.)*(v[:,2]-100.)/org[1]+960.-project(org)[0])*2+288
    v[:,1]=((v[:,1]-480.)*(v[:,2]-100.)/org[1]+480.-project(org)[1]+7.1*rel)*2+175
    tri=np.vstack(m.tr).astype('i')
    ids=np.zeros((288,576,4),'uint8');art=np.zeros_like(ids);shade=np.empty((288,704),'uint8')
    d.lib.draw(576,288,v.ctypes.data,tri.ctypes.data,len(tri),ids.ctypes.data,art.ctypes.data,2,q.palette().ctypes.data,0.,0.,*d.sun,shade.ctypes.data)
    return art.tobytes()
if __name__=='__main__':
    dest=root/'boats.rgba'
    cmd=['ffmpeg','-v','error','-y','-f','rawvideo','-s','576x288','-pix_fmt','rgba','-i','-','-vf','scale=256:128:flags=lanczos,tile=12x20','-frames:v','1','-pix_fmt','rgba','-f','rawvideo',dest.with_suffix('.tmp')]
    with ProcessPoolExecutor(4) as pool,sp.Popen(cmd,stdin=sp.PIPE) as proc:
        for buf in pool.map(vessel,[(i,j) for i in range(5) for j in range(48)]):proc.stdin.write(buf)
    assert proc.returncode==0 and dest.with_suffix('.tmp').stat().st_size==3072*2560*4
    dest.with_suffix('.tmp').replace(dest)
