"""Project the existing rig and the C wardrobe into the square camera.
Each slot is one 48-sample cyclic 3D action or a turn in place."""
from pathlib import Path
import sys,math,os
import numpy as np
base=Path(__file__).resolve().parent
sys.path.insert(0,str(base.parent/'rig'/'cast'))
import inspect_cast as rig
from inspect_cast import q, d, pose, project, unit, U
from counter import Seller
from math import sin,cos,pi
from concurrent.futures import ProcessPoolExecutor
def build(slot):
    ss=3; arr=[]
    for i in range(48):
        cyc=i/48; a=cyc*2*pi
        name=['noble','noble','noble','noble','vendor','merchant','basketwoman','scribe','lady','boy','trader','friar'][slot]
        yaw=[3.00,3.14,1.577,3.00-1.43*i/47,.21,-.17,.09,-.22,1.57,-1.57,-1.57,1.57][slot]
        stride=slot in [2,8,9,10,11]
        greet=(1-cos(a))*.5
        if slot==1:yaw=3.21
        if slot<8:yaw=[.21,-.17,.09,-.22][slot%4]
        K=pose(yaw,cyc if stride else .103)
        if not stride:
            f=K['f']; a0=K['a']; org=K['root']
            for side,sign in [('L',-1),('R',1)]:
                basePt=org+sign*.103*a0+(-.105+.056*sign)*f
                axis=unit(f+sign*.14*a0)
                ank=basePt+.052*axis+.082*U
                K['feet'][side].update(base=basePt,ball=basePt+.18*axis,toe=basePt+.246*axis,ankle=ank,ac=rig.right(axis),up=U,f=axis,qu=U,qv=axis,axis=axis)
                K[side+'ankle']=ank
                K[side+'knee']=rig.joint(K[side+'hip'],ank,f,.443,.438)
            K['turn']=.156*sin(a)+.182*math.sin(a*2) if slot>=4 else .064*sin(a)
            K['idle']=1.
            K['gesture']=greet if slot>=4 or slot==1 else 0.
            K['pelvis']+=U*.009*sin(a)+.012*K['a']*cos(a)
            for k,sign in [('L',-1),('R',1)]:
                W=K['pelvis']+sign*.223*K['a']+K['f']*(.113+.026*sin(a))-.079*U
                if (slot==1 or slot>=4) and k=='R':
                    W+=greet*(.39*U+.274*K['f']-.08*K['a'])
                if slot==3:W+=float(i/47)*.032*K['f']*sign
                K[k+'wrist']=W
                K[k+'hand']=W+unit(W-K[k+'elbow'])*.094
                K[k+'elbow']=rig.joint(K[k+'shoulder'],W,-U-.69*K['f']+sign*.2*K['a'],.30,.235)
        if slot<8:
            ob=Seller(slot%4,K,i/47.,int(slot>=4)).assemble()
        else:ob=q.make(name,K,'walk',3.74*cyc)
        xy=project(K['root'])-[56,116]
        v=np.vstack(ob.v).astype('f')
        v[:,:2]=(v[:,:2]-xy)*ss
        tri=np.vstack(ob.tr).astype('i')
        ids=np.zeros((150*ss,112*ss,4),'uint8'); art=np.zeros_like(ids);shade=np.empty((150*ss,176*ss),'uint8')
        d.lib.draw(112*ss,150*ss,v.ctypes.data,tri.ctypes.data,len(tri),ids.ctypes.data,art.ctypes.data,ss,q.palette().ctypes.data,float(xy[0]),float(xy[1]),*d.sun,shade.ctypes.data)
        arr.append(art[60:60+320,40:40+256])
    return np.array(arr).tobytes()
if __name__=='__main__':
    with (base/'cast.rgba').open('wb') as f, ProcessPoolExecutor(5) as pool:
        for i,payload in enumerate(pool.map(build,range(12))):
            f.write(payload)
            print(i,len(payload),flush=True)
