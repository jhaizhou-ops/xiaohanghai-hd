"""Finite fragments cut by bedding and conjugate joint planes. A low
complexity convex cage and its bevel share the same lithology and pose."""
import numpy as np
from scipy.spatial import ConvexHull
from pathlib import Path

class Fragments:
    def __init__(self,verts,faces):
        self.verts,self.faces=verts,faces
        self.rng=np.random.default_rng(43782)
        self.groups=[]
        self.far=[]
    def add(self,x,z,y,w,h,kind=None):
        g=self.rng
        U=g.uniform
        # Fresh debris near the chalk face and the sandstone buttress keeps
        # its parent colour. The wave-worn apron has a different response.
        if kind is None:
            if w<.72:kind=14
            elif x>112:kind=12 if g.random()<.72 else 14
            elif x>-21:kind=13
            else:kind=8 if g.random()<.68 else 14
        tint={8:[.665,.521,.381],12:[.822,.763,.65],13:[.371,.39,.419],14:[.524,.458,.379]}[kind]
        tint=np.array(tint)*U(.81,1.18)
        # Intersect a family of oblique halfspaces by polar duality. Each
        # intersection below produces a corner on the rock's convex shell.
        n=int(g.integers(3,8) if w<.72 else g.integers(7,16))
        dir=g.normal(size=(n,3));dir/=np.linalg.norm(dir,axis=1)[:,None]
        cube=np.concatenate((np.eye(3),-np.eye(3)))
        cube+=g.normal(0,.18,cube.shape)
        planes=np.vstack((cube,dir))
        reach=np.r_[U(.75,1.02,6),U(.81,1.264,n)]
        if kind==14:reach[6:]*=.95
        hull=ConvexHull(planes/reach[:,None])
        points=-hull.equations[:,:3]/hull.equations[:,3,None]
        j=points[:,1]
        j[:]=(j-j.min())/np.ptp(j)
        # Most of the rock's height is buried. A few thin scree plates
        # remain partially detached from the adjacent boulder.
        rot=U(-.38,.38)+.43*np.sin(.086*x+.017*z)
        c,s=np.cos(rot),np.sin(rot)
        u=points[:,0]*w*U(.71,1.21)
        v=points[:,2]*w*U(.45,1.01)
        q=(j*h+.17*u-.1*v)
        P=np.stack([x+c*u-s*v,y+q,z+s*u+c*v],axis=1)
        cage=ConvexHull(P)
        B=np.zeros_like(P)
        # Accumulate area-weighted normals and a chipped edge stain.
        tri=cage.simplices
        p=P[tri]
        size=np.linalg.norm(np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0]),axis=1)
        for k in range(3):np.add.at(B,tri[:,k],cage.equations[:,:3]*np.sqrt(size)[:,None])
        center=P.mean(0)
        unit=(P-center)/np.maximum(.001,np.linalg.norm(P-center,axis=1)[:,None])
        B/=np.maximum(1.e-9,np.linalg.norm(B,axis=1)[:,None])
        B=.79*B+.21*unit
        B/=np.maximum(.001,np.linalg.norm(B,axis=1)[:,None])
        base=len(self.verts)
        for coord,norm in zip(P,B):
            colour=tint*(.81+.17*norm[1]+U(-.066,.066))*(.62+.47*np.clip((coord[1]-y)/h,0,1))
            self.verts.append((*coord,*norm,*colour,kind))
        # Add a small number of in-face vertices, preserving a crisp plane
        # bounded by rounded edges. The far mesh uses the original cage.
        first=len(self.faces)
        for a,ids in enumerate(tri):
            j,k,l=base+ids
            if w>1.02 and size[a]>.33*w*w:
                mid=P[ids].mean(0)
                normal=cage.equations[a,:3]
                mid+=normal*min(.068*w,.125)
                m=len(self.verts)
                self.verts.append((*mid,*normal,*tint*U(.93,1.07),kind))
                self.faces.extend([(j,k,m),(k,l,m),(l,j,m)])
            else:self.faces.append((j,k,l))
        self.far.extend(base+tri)
        self.groups.append((first,len(self.faces)-first,len(tri),w))
    def save(self,offset,folder,xyz):
        # Keep both sets indexed by the SAME whole-stone tiles. A boundary
        # never slices a boulder in two, even when the camera translates.
        tiled={}
        removed=np.zeros(len(self.faces),bool)
        cursor=0
        for first,n,m,w in self.groups:
            full=np.asarray(self.faces[first:first+n],dtype='u4')+offset
            far=np.asarray(self.far[cursor:cursor+m],dtype='u4')+offset
            cursor+=m
            removed[first:first+n]=True
            center=xyz[far,:3].mean((0,1))
            key=tuple(np.floor(center[[0,2]]/44).astype('i4'))
            tiled.setdefault(key,[]).append((full,far))
        for layer,name in enumerate(('rocks','talus')):
            out=[];bounds=[];n=0
            for key in sorted(tiled):
                group=np.vstack([entry[layer] for entry in tiled[key]])
                p=xyz[np.vstack([entry[0] for entry in tiled[key]]),:3]
                bounds.append([n,group.size,*p.min((0,1)),*p.max((0,1))])
                n+=group.size;out.append(group)
            np.vstack(out).astype('u4').tofile(folder/(name+'.idx'))
            np.asarray(bounds,'f').tofile(folder/(name+'.tiles'))
            print(name,len(tiled),'tiles',n//3,'triangles')
        print('rock count',len(self.groups),'distinct cage sizes',np.unique(np.asarray(self.groups)[:,2]))
        return removed
