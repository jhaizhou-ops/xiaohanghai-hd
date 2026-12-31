import sys,math,time
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'c4'))
import draw as d
import wardrobe as q
import numpy as np
from PIL import Image
def sprite(obj,xy,S=4):
    v=np.vstack(obj.v).astype('f')
    v[:,:2]=(v[:,:2]-xy)*S
    tri=np.vstack(obj.tr).astype('i')
    ids=np.zeros((150*S,112*S,4),'uint8')
    art=np.zeros_like(ids)
    shad=np.empty((150*S,176*S),'uint8')
    d.lib.draw(112*S,150*S,v.ctypes.data,tri.ctypes.data,len(tri),ids.ctypes.data,art.ctypes.data,S,q.palette().ctypes.data,float(xy[0]),float(xy[1]),*d.sun,shad.ctypes.data)
    return Image.fromarray(art)
from loadwalk import *
def pose(angle,phase):
    r,s=which(550)
    K=body(r,phase*stride)
    oldF=K['f'];oldA=K['a'];cent=K['root']
    f=np.array([math.sin(angle),math.cos(angle),0]);a=right(f)
    mat=np.stack([f,a,U]).T@np.stack([oldF,oldA,U])
    orig=r.p(s)
    for key,v in list(K.items()):
        if type(v)==np.ndarray:
            K[key]=mat@v if key in ['look','a','f'] else mat@(v-cent)+orig
    for C,Ft in K['feet'].items():
        for key,v in Ft.items():
            if type(v)==np.ndarray:
                Ft[key]=mat@(v-cent)+orig if key in ['ankle','toe','base','ball'] else mat@v
    return K
def test(names,path):
    out=Image.new('RGB',(len(names)*255,3*380),'#c1cfd0')
    times=[]
    for j,phi in enumerate([-.2,-1.35,2.95]):
        K=pose(phi,[.22,.06,.45][j])
        for i,name in enumerate(names):
            xy=np.round(project(K['root'])).astype(int)-[56,125]
            tic=time.time()
            obj=q.make(name,K,'carry',1.8)
            times.append(time.time()-tic)
            z=sprite(obj,xy)
            box=z.getbbox()
            assert box
            out.paste(z,(i*255+125-(box[0]+box[2])//2,j*380+365-box[3]),z)
    out.save(path)
    print('mean ms',np.mean(times)*1000)
if __name__=='__main__':
    test(q.roles,'look.png');test(q.alts,'look2.png')
