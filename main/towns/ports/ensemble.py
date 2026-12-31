"""Render reusable 48-pose cycles from the existing town rig. No scenery baked in."""
from pathlib import Path
import sys, math
import numpy as np
from concurrent.futures import ProcessPoolExecutor
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'rig'/'cast'))
from inspect_cast import pose,project,d,q,U,unit,right,joint
# positive yaw faces right, zero faces the viewer
roles=[('merchant',1.21),('scribe',-1.72),('basketwoman',.46),('laborer',-1.16),
       ('porter',1.96),('matron',-1.16),('noble',-1.21),('boy',-2.83),
       ('trader',1.57),('lady',-1.57),('apprentice',-1.57),('vendor',2.16),
       ('matron',3.05),('matron',1.57),('matron',3.05),('friar',1.91)]
# On the sloping warehouse street, two people can share a stride and
# still turn towards one another. Other clips face the canal and counters.
roles+=[('basketwoman',-.735),('noble',-.735),('laborer',2.32),('trader',2.32),
        ('lady',-2.94),('porter',-.71),('merchant',.08),('laborer',1.57),
        ('scribe',2.78),('basketwoman',-2.8),('noble',1.22),('matron',-1.31),
        ('porter',-1.31),('apprentice',1.12),('vendor',.94),('scribe',-2.41)]
class Traveller(q.Citizen):
    def cap(self,h,f):
        super().cap(h,f)
        a=right(f)
        root=h-.024*f-.036*a
        self.loft("spinach",lambda z:root+z*U,a,f,[(.245,.018,.03),(.194,.146,.13),(.12,.168,.149),(.095,.161,.15),(.092,.243,.229),(.073,.239,.22),(.066,.094,.12)],22,36)
        self.loft("brass",lambda z:root+z*U,a,f,[(.141,.166,.154),(.113,.176,.16)],23,30)
        for k in (-1,0,1):
            points=[root-.14*a-.082*f+U*.124,root-.208*a-.108*f+U*(.218+.022*k),root-.288*a-.135*f+U*(.252+.021*k),root-.37*a-.151*f+U*.18]
            self.stripe("milk",points,.021,23)
    def torso(self):
        super().torso()
        s=self.S-.21*self.B
        for level in (.16,.19):
            self.stripe("brass",[s+x*self.A-self.B*(.087-.73*abs(x))+U*(abs(x)*.46-level) for x in (-.22,-.12,0,.12,.22)],.012,26)
        self.loft("brass",lambda z:self.P+z*U,self.a,self.f,[(.102,.235,.206),(.067,.241,.215)],4,30)
# The street atlas is inexpensive at 104 x 132. Only the poses used in the
# foreground square get a separate high-resolution projection, including
# an actual pivot from the counter to the walking direction.
SQUARE = (12,13,14,12,24,25,31,30,28,9,8,23,10,20)
def render(i, near=False, pivot=False, officer=None, heading=None):
    name,angle=roles[i]
    if near and i==31:
        name='noble'
    q.variants[2]={'bride':'blue','cloak':'iris','silk':'white','white':'hood'}
    if 12<=i<=14:
        q.variants[2]={'bride':'green','cloak':'jade','silk':'gold','white':'straw'}
    out=[]
    for j in range(48):
        k=j/48
        a=k*math.tau
        idle=i in (0,1,6,11,12,14,24,25,26,27,28,29,30,31)
        if pivot:
            angle=math.pi*(1.-.5*j/47.)
        b=pose(angle if heading is None else heading,.027 if idle else k)
        if idle:
            if near:
                # Replace the bent-knee support phase of the borrowed walk
                # with a planted standing pelvis. Keep the hip joints level.
                for key in ('Lhip','Rhip','pelvis'):
                    b[key]=b[key]+(.954-b[key][2]+b['root'][2])*U
            for side,sg in [('L',-1),('R',1)]:
                f=unit(b['f']+.1*sg*b['a'])
                foot=b['root']+sg*.113*b['a']+.047*sg*b['f']
                ankle=foot+.092*U-.056*f
                b['feet'][side].update(ankle=ankle,base=foot,toe=foot+.18*f,ball=foot+.128*f,f=f,a=right(f),qu=f,qv=U,axis=f)
                if near:
                    b['feet'][side].update(ac=right(f),up=U,qu=U,qv=f)
                b[side+'ankle']=ankle
                b[side+'knee']=joint(b[side+'hip'],ankle,(f if near else U*-.8+f),.443,.438)
            b.update(idle=1.,turn=.17*math.sin(a)+.035*math.cos(3*a),
                     gesture=0 if i==12 else (.5-.5*math.cos(a))**(1 if i==14 else 4))
            b['pelvis']=b['pelvis']+U*.013*math.sin(a)+.017*b['a']*math.cos(a)
        # Eyes and weight lead the wrist. A second short nod settles the reply.
        if idle and i not in (12,14):
            b['turn']+=.22*math.sin(a-.5)+.084*math.sin(2*a-1.8)
            b['pelvis']=b['pelvis']+.028*math.sin(a+.33)*b['a']+.023*math.cos(2*a)*b['f']
            b['gesture']=(.5-.5*math.cos(a))**3
            b['look']=unit(b['look']+b['a']*.44*math.sin(a))
        if i in (16,17):
            b['turn']=(.46 if i==16 else -.37)*(.64+.36*math.sin(a))
            b['gesture']=(.5+.5*math.sin(a))*.23 if i==17 else 0.
        if pivot:
            b.update(turn=.12*math.sin(math.pi*j/47),gesture=0.)
        if 12<=i<=14:
            action='talk' if idle else 'walk'
            obj=(officer(b,action,3.74*k) if officer else Traveller(2,True,b,action,3.74*k)).assemble()
        else:obj=q.make(name,b,'talk' if idle else 'carry' if i in (3,4,18,21,23) else 'walk',3.74*k)
        origin=project(b['root'])-[56,116]
        verts=np.vstack(obj.v).astype('f')
        verts[:,:2]=(verts[:,:2]-origin)*3
        tri=np.vstack(obj.tr).astype('i')
        ids=np.zeros((450,336,4),'uint8'); pixels=np.zeros_like(ids)
        shadow=np.empty((450,528),'uint8')
        d.lib.draw(336,450,verts.ctypes.data,tri.ctypes.data,len(tri),ids.ctypes.data,pixels.ctypes.data,3,q.palette().ctypes.data,float(origin[0]),float(origin[1]),*d.sun,shadow.ctypes.data)
        out.append(pixels[60:380,40:296].tobytes())
    return b''.join(out)
def closeup(slot):
    return render(SQUARE[slot], near=True, pivot=slot==3)

if __name__=='__main__':
    near='--square' in sys.argv
    with ProcessPoolExecutor(5) as pool:
        for role in pool.map(closeup if near else render,range(len(SQUARE if near else roles))):
            sys.stdout.buffer.write(role)
