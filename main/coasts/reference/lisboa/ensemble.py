"""Shared normalized figures. X is forward, Y up, Z across the shoulders.
Bone-local coordinates, analytic surface normals and indexed profile loops."""
import numpy as np
from math import sin,cos,pi,sqrt
from pathlib import Path
from random import Random
folder=Path(__file__).parent
actors=[]
verts=[];faces=[];spans=[]
def person(x,y,z,height,heading,grade,walk,load,trade,skin,coat,sash,skirt,hat):
    r=Random(31*len(actors)+48)
    role=2+trade if trade else 2 if walk else 1
    style=2 if load else (1 if skirt else 3 if trade==1 or r.random()<.36 else 0)
    if trade==1 and skirt:style=1
    dark=r.choice([(.098,.062,.038),(.246,.123,.061),(.281,.221,.146),(.128,.096,.073)])
    phase=(1.27*x+.77*z) if walk else (x*.732 if trade else r.uniform(0,6.28))
    # Previous layout sometimes assigned three colours the same brightness.
    # Muted wool, undyed linen, dark soles and weathered straw.
    if style==1:hat=(.874,.797,.641)
    if style==2:hat=(.721,.517,.272)
    if style==3:hat=(.116,.088,.063)
    if style==0:hat=sash
    actors.append([x,y,z,height,heading,grade*.001,role,phase,*skin,style,*coat,r.uniform(.84,1.15),*sash,r.uniform(.77,1.09),*hat,r.random(),*dark,r.uniform(-.08,.08)])
# One 3D silhouette shared across jobs. No head, hand or foot accessories
# that cannot survive projection at the nearest player camera.
def shell(tag,layer,base,top,rx,rz,ux,uz,offset=0,n=4):
    i=len(verts)
    for y,a,b in [(base,rx,rz),(top,ux,uz)]:
        for j in range(n):
            th=2*pi*j/n
            verts.append([cos(th)*a,y,sin(th)*b+offset,tag,cos(th),.18,sin(th),layer,1,1,1,1])
    for j in range(n):
        a=i+j;d=i+(j+1)%n
        faces.extend([(a,a+n,d+n),(a,d+n,d)])
    for j in range(1,n-1):faces.append((i+n,i+n+j+1,i+n+j))
def save():
    shell(0,1,.36,.79,.139,.164,.094,.151,n=5)
    shell(1,0,.764,.921,.077,.073,.086,.081)
    shell(2,3,.884,.991,.136,.136,.064,.069,n=5)
    for j in [-1,1]:
        shell(3 if j<0 else 4,5,.011,.469,.053,.041,.068,.064,j*.065,3)
        shell(5 if j<0 else 6,1,.399,.733,.045,.043,.061,.056,j*.142,3)
    shell(7,6,.608,.99,.127,.095,.081,.066,-.171,3)
    attr=np.array(verts,'f')
    assert attr.shape[1]==12 and len(attr)<65535 and np.isfinite(attr).all()
    raw=np.zeros(len(attr),dtype=[('pos','f4',4),('attrs','f2',8)])
    raw['pos']=attr[:,:4];raw['attrs']=attr[:,4:]
    raw.tofile(folder/'people.p32')
    table=np.array(actors,'f')
    assert table.shape==(220,28) and np.isfinite(table).all()
    table.tofile(folder/'people.bin')
    np.array(faces,'u2').tofile(folder/'people.tri')
    print('town roster',len(table),'single shared mesh',len(verts),'vertices',len(faces),'triangles')
