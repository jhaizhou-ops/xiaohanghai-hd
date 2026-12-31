"""Find conflicting vertical wall rectangles in chart space, including rotated façades."""
import numpy as np
from pathlib import Path
from vertex import read_port
def scan(root):
 d=root
 v=read_port(d)
 t=np.fromfile(d/'cape.idx','u4').reshape(-1,3)
 # Generators use one contiguous quartet per planar wall.
 ids,ct=np.unique(t[:,0],return_counts=True)
 ids=ids[(ct==2)&(ids+3<len(v))]
 p=v[ids[:,None]+np.arange(4),:3].astype('d')
 ok=(np.linalg.norm((p[:,1]-p[:,0])[:,[0,2]],axis=1)<1.e-6)&(p[:,1,1]-p[:,0,1]>.001)&(np.linalg.norm(p[:,1]+p[:,3]-p[:,2]-p[:,0],axis=1)<.00014)
 ids=ids[ok];p=p[ok]
 side=(p[:,3]-p[:,0])[:,[0,2]]
 theta=np.arctan2(side[:,1],side[:,0])%np.pi
 from collections import defaultdict
 planes=defaultdict(list)
 uv=(v[ids,9]==20)|(v[ids,9]==22)
 findings=[]
 for i,angle in enumerate(theta):
    a=round(float(angle),4)
    if a>3.14149:a=0
    along=np.array([np.cos(a),np.sin(a)]);normal=along[::-1]*[1,-1]
    xz=p[i,[0,3]][:,[0,2]]
    d0=xz[0]@normal
    lo,hi=sorted(xz@along)
    z0,z1=p[i,:2,1]
    key=(a,round(d0,3))
    for j,l,h,u,w in planes[key]:
        if not(uv[i] or uv[j]):continue
        area=(min(z1,w)-max(z0,u))*max(0,min(hi,h)-max(lo,l))
        if area>1e-5:findings.append((area,i,j))
    planes[key].append((i,lo,hi,z0,z1))
 print(root,'window planes',int(uv.sum()),'overlap pairs',len(findings),'largest',max([s for s,i,j in findings]+[0]))
 for area,i,j in sorted(findings,reverse=True)[:7]:
    print(round(area,4),v[ids[[i,j]],9],p[i,0].round(3),p[i,2].round(3),p[j,0].round(3),p[j,2].round(3))
 return findings
