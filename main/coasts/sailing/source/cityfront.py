"""四座专属场景的收尾，不改工坊原稿：民居换成构件房（wards.py），留下的公共建筑补檐线、窗台和积影。
四张三角表（画面、影子、倒影、树）一起重写，用不到的点丢掉。民居和街面写进 wards.pack。"""
from pathlib import Path
from math import sin,cos,pi,hypot,atan2
from random import Random
import numpy as np
from scipy.ndimage import maximum_filter,gaussian_filter
import struct
import wards
assets=Path(__file__).resolve().parents[1]/'assets'
dtype=np.dtype([('xyz','<f4',3),('n','<f4',3),('d','<f2',4)])
assert dtype.itemsize==32

def shelter(v,t):
    # Rasterise the skyline in local coordinates. Sample the horizon outside the
    # front plane so a building does not shade its own top edge.
    pos=v['xyz'];norm=v['n'];mat=v['d'][:,3]
    solid=t[np.isin(mat[t[:,0]],(20,21,22,23,24,32))]
    canopy=np.zeros((1024,1600),np.float32)
    def project(pts):
        x=np.clip(np.rint(2*pts[:,0]+800).astype(int),0,1599)
        z=np.clip(np.rint(2*pts[:,2]-144).astype(int),0,1023)
        np.maximum.at(canopy,(z,x),pts[:,1])
    project(pos[np.unique(solid)])
    # Sample wide spans and sloping roofs in strips. No physical casts in
    # addition to the existing sun map; this is indirect sky access only.
    tri=pos[solid]
    project(tri.mean(1))
    for j in range(3):
        a,b=tri[:,j],tri[:,(j+1)%3]
        length=np.linalg.norm(a[:,::2]-b[:,::2],axis=1)
        ids=np.flatnonzero(length>.75);n=np.ceil(length[ids]/.57).clip(1,80).astype(int)
        k=np.repeat(ids,n);u=((np.arange(len(k))-np.repeat(np.cumsum(n)-n,n))+.5)/np.repeat(n,n)
        project(a[k]+(b[k]-a[k])*u[:,None])
    canopy=gaussian_filter(maximum_filter(canopy,3),.85)
    chosen=np.flatnonzero(np.isin(mat,[20,21,22,23,24,27,32,39]))
    p=pos[chosen];m=mat[chosen]
    n=norm[chosen].copy()
    fronts=(m==20)|(m==22)
    theta=n[fronts,2].copy()
    n[fronts,0]=np.sin(theta);n[fronts,2]=-np.cos(theta);n[fronts,1]=0.
    flat=np.hypot(n[:,0],n[:,2])
    base=np.arctan2(n[:,2],n[:,0])
    total=0.
    for ang in (-1.04,-.51,0.,.51,1.04):
        offset=base+ang*np.where(flat<.24,2.47,1.)
        dx,dz=np.cos(offset),np.sin(offset)
        peak=np.zeros(len(chosen),'f')
        for r in (1.3,2.5,4.8,8.7,16.,28.):
            x=(800+2*(p[:,0]+dx*r)).astype(int).clip(0,1599)
            z=(2*(p[:,2]+dz*r)-144).astype(int).clip(0,1023)
            peak=np.maximum(peak,(canopy[z,x]-p[:,1]-.46)/r)
        total+=peak/(1.06+peak)
    cover=total*.2
    # Retain cool bounce and warm wall return. Do not bake sun direction
    # or lamp level into permanent vertex colours.
    shade=cover*np.where(fronts,.43,np.where((m==21)|(m==32),.215,.32))
    pigment=v['d'][chosen,:3].astype('f')
    pigment*=1.-shade[:,None]*np.array([1.,.92,.78])
    v['d'][chosen,:3]=np.maximum(0,pigment)
    return float(cover.mean())

class Work:
    def __init__(self,port):
        self.port=port;self.points=[];self.indices=[];self.casts=[]
    def pose(self,x,y,z,angle):
        self.origin=x,y,z;self.axis=cos(angle),sin(angle)
    def point(self,u,v,t):
        x,y,z=self.origin;c,s=self.axis
        return x+c*u+s*t,y+v,z+s*u-c*t
    def panel(self,xyz,col,k=27,shade=False):
        x,y,z=xyz[0];a,b,c=[q-r for q,r in zip(xyz[1],xyz[0])]
        d,e,f=[q-r for q,r in zip(xyz[2],xyz[0])]
        n=(b*f-c*e,c*d-a*f,a*e-b*d);length=hypot(*n)
        assert length>1.e-7
        normal=tuple(w/length for w in n)
        j=len(self.points)
        self.points.extend((p,normal,(*col,k)) for p in xyz)
        for i in range(2,len(xyz)):
            tri=(j,j+i-1,j+i);self.indices.append(tri)
            if shade:self.casts.append(tri)
    def strip(self,u,v,t,w,h,d,col,k=27,cast=False):
        # Three exposed planes. Cut through the rear edge into the parent.
        def at(a,b,r):return self.point(u+a*w*.5,v+b*h*.5,t+r*d*.5)
        A,B,C,D=[at(a,b,1) for a,b in [(-1,-1),(-1,1),(1,1),(1,-1)]]
        self.panel((A,B,C,D),col,k,cast)
        self.panel((B,at(-1,1,-1),at(1,1,-1),C),tuple(min(1,x*1.18) for x in col),k,cast)
        if d>.095:
            for side in (-1,1):
                ps=[at(side,a,b) for a,b in [(-1,1),(-1,-1),(1,-1),(1,1)]]
                self.panel(ps[::-1] if side==1 else ps,tuple(x*.62 for x in col),k,cast)
    def cladding(self,v,t):
        pos=v['xyz'];mat=v['d'][:,3];norm=v['n']
        first=t[(t[:,1]==t[:,0]+1)&(t[:,2]==t[:,0]+2)&np.isin(mat[t[:,0]],(20,22)),0]
        faces=[]
        for a in first:
            j=int(a)
            if j+3>=len(v) or mat[j]!=mat[j+3]:continue
            x,y,z=map(float,pos[j])
            if z>280 or abs(x)>185:continue
            w=hypot(*(pos[j+3]-pos[j]));h=float(pos[j+1,1]-y)
            floors=round(float(norm[j+1,1]-norm[j,1]));bays=round(float(norm[j+3,0]))
            theta=float(norm[j,2]);key=round(theta/(2*pi));family=key%8
            if w<3.3 or h<1.86 or not 1<=floors<=5 or not 2<=bays<=22:continue
            if cos(theta)<.48 or abs(pos[j+3,1]-y)>.002:continue
            if abs(x+cos(theta)*w-pos[j+3,0])+abs(z+sin(theta)*w-pos[j+3,2])>.035:continue
            score=z+.19*abs(x)-1.5*h
            faces.append((score,x,y,z,w,h,theta,floors,bays,family,key))
        east=self.port==55
        # Prioritise the visible frontage and keep large civic faces intact.
        bins={};selected=0
        for _,x,y,z,w,h,angle,floors,bays,family,key in sorted(faces):
            band=int((x+w*.5*cos(angle))//9)
            if bins.get(band,0)>=3 or selected>=96:continue
            bins[band]=bins.get(band,0)+1;selected+=1
            self.pose(x,y,z,angle)
            rng=Random(round(x*398+y*775-z*1771))
            wood=rng.choice([(.29,.135,.063),(.212,.088,.047),(.303,.172,.096)])
            lime=(.796,.697,.566) if not east else (.56,.516,.447)
            rake=(.57,.245,.115) if east else (.46,.298,.176)
            dy=h/floors;dx=w/bays
            if east:
                self.strip(w*.5,h-.14,.087,w+.21,.17,.32,wood,27,True)
                for a in range(1,bays*2,2):
                    self.strip(a*dx*.5,h-.25,.132,.16,.25,.36,rake)
                if rng.random()<.68:
                    for a in range(0,bays+1,max(1,bays//4)):
                        self.strip(min(w-.054,max(.054,a*dx)),h*.49,.052,.122,h*.962,.155,wood)
            else:
                self.strip(.5*w,h-.21,.068,w+.092,.159,.21,lime,24,True)
                if self.port==12 or family==4 or w>12:
                    for a in (.105,w-.105):
                        self.strip(a,h*.5,.029,.24,h-.14,.086,lime,24)
                        for k in range(1,int(h/.71),2):
                            self.strip(a,k*.71,.062,.4,.32,.092,(.64,.52,.39),24)
                if floors>1:
                    self.strip(w*.5,dy,.073,w,.149,.197,lime,24,True)
            # Narrow wooden shop hoods in Fujian. Doorways and existing
            # basement openings remain unobstructed.
            if east and z<216 and w<18 and rng.random()<.74:
                reach=rng.uniform(.58,1.21);cap=min(dy-.12,2.65)
                width=w*rng.uniform(.64,.95);u=(w-width)*rng.random()
                cols=[(.53,.213,.092),(.38,.158,.086),(.25,.254,.231)]
                self.panel([self.point(u,cap,.034),self.point(u+width,cap,.034),
                            self.point(u+width,cap-.39,reach),self.point(u,cap-.39,reach)],rng.choice(cols),39,True)
                self.strip(u+width*.5,cap-.436,reach,width+.076,.12,.15,wood)
                for k in (u+.22,u+width-.22):self.strip(k,cap-.49,reach*.5,.122,.14,reach,wood)
            if floors<2 or east or family>4:continue
            for k in range(1,floors):
                if (family==4 or self.port==13) and k==1 and w>5:
                    # A continuous open parapet, with brackets underneath.
                    left=.19*w;right=.81*w
                    height=k*dy+.14
                    self.strip(.5*w,height,.31,right-left,.181,.69,lime,24,True)
                    self.strip(.5*w,height+.76,.632,right-left+.056,.098,.096,wood)
                    n=max(4,round((right-left)/.417))
                    for a in range(n+1):
                        x0=left+(right-left)*a/n
                        self.strip(x0,height+.402,.623,.075,.69,.074,wood)
                        if a%4==0:self.strip(x0,height-.225,.25,.21,.335,.58,lime,24)
                else:
                    for j in range(bays):
                        if rng.random()>.42:continue
                        bottom=(.516-.193,.494-.253,.497-.22,.451-.31,.502-.287)[family]
                        self.strip((j+.5)*dx,(k+bottom)*dy-.112,.086,.52*dx,.127,.212,lime,24)
        return selected

    def crowns(self,v,t):
        pos=v['xyz'];mat=v['d'][:,3]
        roof=t[mat[t[:,0]]==21]
        pts=pos[roof]
        seen=set()
        for p in pts:
            if len(seen)>=178:break
            # Find actual horizontal top edges, ignoring eaves and small caps.
            a,b,c=sorted(p.tolist(),key=lambda x:-x[1])
            x,y,z=a;dx=b[0]-x;dz=b[2]-z;run=hypot(dx,dz)
            if abs(y-b[1])>.06 or run<2.3 or y-c[1]<.88 or z>278 or abs(x)>191:continue
            key=tuple(round(u*4) for u in [(x+b[0])*.5,y,(z+b[2])*.5])
            if key in seen:continue
            seen.add(key);self.pose(x,y,z,atan2(dz,dx))
            east=self.port==55
            tile=(.41,.286,.192) if east else (.65,.312,.164)
            self.strip(run*.5,.072,0,run+.28,.178,.286,tile,39,True)
            if east and run>4.6:
                for u in (0.,run):
                    self.strip(u,.187,0,.32,.37,.355,(.51,.413,.309),39)
                    self.strip(u+(-.142 if u==0 else .142),.317,0,.29,.184,.219,tile,39)
        return len(seen)

LISTS={'cape':'tiles.bin','casters':'casters.tiles','mirror':'mirror.tiles','trees':'trees.tiles'}
def bake(i):
    root=assets/f'ports/P{i}';out=assets/f'fronts/P{i}'
    out.mkdir(parents=True,exist_ok=True)
    v=np.fromfile(root/'cape.p32',dtype)
    lists={k:np.fromfile(root/f'{k}.idx','<u4').reshape(-1,3).astype(np.int64) for k in LISTS}
    tiles={k:np.fromfile(root/f,'<f4').reshape(-1,8) for k,f in LISTS.items()}
    ward=wards.Ward(i,v,lists,np.fromfile(root/'tide.bin','<f2').reshape(1024,2048,2))
    old=ward.find();homes,felled=ward.settle()
    for k,t in lists.items():lists[k]=np.where((v['d'][:,3][t[:,0]]>=64)[:,None],-1,t)      # 旧小船；新的见 roadstead.py
    if i in (12,13):                                       # 旧公共建筑的瓦原来偏艳，压到和新民居一路
        d=v['d'];tile=(d[:,3]==21)&(d[:,0]>1.7*d[:,2]);d[tile,:3]=d[tile,:3]*np.array([.70,.80,.92],'f')
    t=lists['cape'];t=t[t[:,0]>=0]
    shelter(v,t)
    w=Work(i);faces=w.cladding(v,t);tops=w.crowns(v,t)
    detail=np.array(w.points,dtype=dtype);shell,skin=ward.shells(dtype)
    new=np.concatenate((v,detail,shell));base=len(v);far=base+len(detail)
    extra={'cape':np.array(w.indices,np.int64).reshape(-1,3)+base,'casters':np.concatenate((np.array(w.casts,np.int64).reshape(-1,3)+base,skin+far)),'mirror':skin+far,'trees':np.zeros((0,3),np.int64)}
    done={}
    for k in LISTS:
        table,patches,n=[],[],0
        for tile in tiles[k]:                              # 原来的分块照旧，去掉作废的三角
            part=lists[k][int(tile[0])//3:int(tile[0]+tile[1])//3];part=part[part[:,0]>=0]
            if len(part):table.append(part);patches.append((n,3*len(part),*tile[2:]));n+=3*len(part)
        add=extra[k]
        if len(add):
            mid=new['xyz'][add].mean(1);keys=np.floor(mid[:,2]/36).astype(int)*1024+np.floor(mid[:,0]/32).astype(int);add=add[keys.argsort(kind='stable')];a=0
            for size in np.unique(keys,return_counts=True)[1]:
                p=new['xyz'][add[a:a+size]];table.append(add[a:a+size]);patches.append((n,3*size,*(p.min((0,1))-.1),*(p.max((0,1))+.1)));n+=3*size;a+=size
        done[k]=np.concatenate(table),np.asarray(patches,'<f4')
    used=np.unique(np.concatenate([a.ravel() for a,_ in done.values()]));slot=np.zeros(len(new),np.int64);slot[used]=np.arange(len(used))
    def save(name,data):
        p=out/name;tmp=p.with_suffix('.pending')
        tmp.write_bytes(data);tmp.replace(p)
    save('cape.p32',new[used].tobytes())
    for k,(a,b) in done.items():save(k+'.idx',slot[a].astype('<u4').tobytes());save(LISTS[k],b.tobytes())
    # 水面上旧小船底下的暗影也去掉，栈桥底下的留着
    light=np.fromfile(root/'harbour.rgba','u1').reshape(512,1024,4);z,x=np.mgrid[0:512,0:1024]*.5;z+=88.25;x-=255.75;shade=light[:,:,2].astype('f')
    for u,w_,l,r in np.fromfile(root/'berths.bin','<f4').reshape(-1,4):
        a=(x-u)*cos(r)+(z-w_)*sin(r);b=(z-w_)*cos(r)-(x-u)*sin(r);own=255*np.exp(-(a/(l*.474))**4-(b/(l*.19))**2);shade=np.where(own>1.5,np.maximum(0,shade-own-6),shade)
    light[:,:,2]=shade;wards.streets.buildkit.store(f'fronts/P{i}/harbour.pack',light.tobytes())
    note=f'P{i} 旧民居 {old} 新民居 {homes} 拔树 {felled} 公共立面 {faces} 点 {len(v)}→{len(used)}'
    road=b''.join(struct.pack('<4h',*(round(t*64) for t in c),face) for face,*q in ward.ways for c in q)
    return i,ward.homes,road,note
if __name__=='__main__':
    from multiprocessing import Pool
    with Pool(4) as pool:done=pool.map(bake,(11,12,13,55))
    # 头：座数；每座 港号、第一户、户数、第一个街角、街角数、比例、z 起点
    layout=struct.Struct('<8f4I');head=[];rows=b'';roads=b''
    for i,homes,road,note in done:
        head.append(struct.pack('<5I2f',i,len(rows)//48,len(homes),len(roads)//8,len(road)//8,wards.K,wards.Z0));rows+=b''.join(layout.pack(*h) for h in homes);roads+=road;print(note)
    wards.streets.buildkit.store('wards.pack',struct.pack('<2I',len(head),len(rows)//48)+b''.join(head)+rows+roads)
