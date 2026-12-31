from base import *
from vertex import read_port
import walls, numpy as np
from scipy.spatial import ConvexHull
def require(ok,why):
    if not ok:raise ValueError(why)
def inspect(d):
    for f,n in [('tide.bin',2048*1024*4),('harbour.rgba',1024*512*4),('streets.rgba',1024*512*4),('bays.rgba',1024*512*4),('finish.rgba',512*512*16)]:
        require((d/f).stat().st_size==n,f+' 大小异常')
    v=read_port(d)
    require(np.isfinite(v).all(),'顶点存在无效值')
    for idx,tiles in [('cape.idx','tiles.bin'),('trees.idx','trees.tiles'),('casters.idx','casters.tiles'),('mirror.idx','mirror.tiles')]:
        a=np.fromfile(d/idx,'<u4')
        bounds=np.fromfile(d/tiles,'<f4').reshape(-1,8)
        require(len(a)>0 and len(a)%3==0 and a.max()<len(v),idx+' 索引越界')
        require(np.isfinite(bounds).all() and np.all(bounds[:,2:5]<=bounds[:,5:]),tiles+' 包围盒异常')
        require(np.array_equal(bounds[:,0],np.cumsum(bounds[:,1])-bounds[:,1]) and bounds[:,1].sum()==len(a),tiles+' 分区不完整')
    require(not walls.scan(d),'窗面共面冲突')
    people=np.fromfile(d/'people.bin','<f4').reshape(-1,28);boats=np.fromfile(d/'berths.bin','<f4').reshape(-1,4)
    require(np.isfinite(people).all() and 1<=len(people)<=256,'人群容量异常')
    require(np.isfinite(boats).all() and 1<=len(boats)<=24,'泊船容量异常')
    tags=v[:,9].astype(int);ids=tags[tags>=64]
    require(set(ids//64)==set(range(1,len(boats)+1)) and set(ids%64)<={28,35},'船只和泊位不一致')
    tide=np.fromfile(d/'tide.bin','<f2').reshape(1024,2048,2)
    require(np.isfinite(tide).all(),'水线场存在无效值')
    # A bridge can cross a water texel. Test a real deck face underneath
    # the feet, including shoreline piers for which the tide chart is solid.
    tris=np.fromfile(d/'cape.idx','u4').reshape(-1,3)
    level=v[tris,:3]
    level=level[(np.ptp(level[:,:,1],axis=1)<.017)&(v[tris[:,0],9]<64)]
    deckPoints=0
    for x,y,z,h,angle,grade,role,*rest in people:
        path=x+(np.linspace(-2.48,2.48,25) if role==2 else np.zeros(1))
        require(abs(z-256)<255 and np.all(abs(path)<511),'人物超出图幅')
        for u in path:
            hh=y+(u-x)*grade
            distance,ground=tide[round(2*z),round(2*(u+512))]
            if distance<0 and abs(hh-ground)<.12:continue
            b=level[abs(level[:,0,1]-hh)<.054][:,:,[0,2]]
            q=b-[u,z]
            edge=q*np.roll(q,-1,axis=1)[:,:,::-1]
            cross=edge[:,:,0]-edge[:,:,1]
            require(np.any((cross.min(1)>=-1e-4)|(cross.max(1)<=1e-4)),f'脚下缺少可站立面 {u},{z}')
            deckPoints+=1
    print('verified elevated deck samples',deckPoints)
    size=sum(f.stat().st_size for f in d.iterdir() if f.suffix in {'.p32','.tri','.bin','.idx','.tiles','.rgba'})
    print('validated',len(v),'vertices',len(people),'people',len(boats),'berths',round(size/2**20,3),'MiB')
    return size
def polygon(points):
    pts=np.unique(points,axis=0)
    return pts[ConvexHull(pts).vertices]
def axes(points):
    v=np.roll(points,-1,axis=0)-points
    return (v/np.linalg.norm(v,axis=1)[:,None])[:,::-1]*[-1,1]
def gap(a,b):
    q=np.vstack((axes(a),axes(b))).T
    l,r=a@q,b@q
    return max((l.min(0)-r.max(0)).max(),(r.min(0)-l.max(0)).max())
def check_route(d,cfg,a):
    v=read_port(d)
    seats=np.fromfile(d/'berths.bin','f').reshape(-1,4)
    bodies=[]
    for i,(x,z,l,angle) in enumerate(seats):
        pts=v[v[:,9]==(i+1)*64+28,:3]
        hull=polygon(pts[pts[:,1]<=.17*l][:,[0,2]])
        bodies.append(hull)
    spacing=min((gap(h,k) for i,h in enumerate(bodies) for k in bodies[:i]),default=999)
    print('min small hull separation bound',round(spacing,4))
    assert spacing>0
    cam=cfg['camera']
    offset=np.array([cam['CHART_X'],cam['CHART_Z']+42])
    x,z=(a[:,1:3]*.699+offset).T
    tide=np.fromfile(d/'tide.bin','f2').reshape(1024,2048,2)
    require(np.all((x>-511)&(x<511)&(z>1)&(z<511)), '航线超出局部图')
    water=tide[np.rint(z*2).astype('i'),np.rint((x+512)*2).astype('i'),0]
    print('minimum hull centre to shoreline',water.min())
    require(water.min()>24.5,'标准路线离岸过近')
    row=np.fromstring((REF/'model/sections.inc').read_text().splitlines()[3+16].strip('{},').replace('f',''),sep=',')
    assert len(row)==99
    x=np.linspace(row[0],row[1],97)
    profile=polygon(np.vstack((np.column_stack((x,row[2:])),np.column_stack((x,-row[2:]))))*.699)
    least=float("inf");ref=(0,-1)
    for i,(X,Z) in enumerate(a[:,1:3]*.699+offset):
        co=np.cos(a[i,4]);si=np.sin(a[i,4])
        ids=np.flatnonzero(np.hypot(X-seats[:,0],Z-seats[:,1])<least+20)
        for j in ids:
            boat=profile@np.array([[co,si],[-si,co]])+[X,Z]
            dist=gap(boat,bodies[j])
            if dist<least:least=dist;ref=(i/30,j)
    print('min separation bound to ship',round(least,4),'chart units at',round(ref[0],3),'s, berth',ref[1])
    assert least>0
    X,Z=(a[:,6:]+[cam['CHART_X'],cam['CHART_Z']]).T
    totals=np.zeros(len(a))
    for f in ['tiles.bin','trees.tiles','mirror.tiles']:
        tiles=np.fromfile(d/f,'f').reshape(-1,8)
        depth=tiles[:,7]-Z[:,None]+.41
        width=.877*depth+.53
        vis=(depth>=10)&(tiles[:,5]>=X[:,None]-width)&(tiles[:,2]<=X[:,None]+width)
        totals+=vis@(tiles[:,1]/3)
    p=np.fromfile(d/'people.bin','f').reshape(-1,28)
    dz=p[:,2]-Z[:,None]
    vis=(dz+1>=10)&(abs(p[:,0]-X[:,None])<=.879*dz+np.where(p[:,6]==2,4.9,2.4))
    totals+=vis.sum(1)*((d/'people.tri').stat().st_size//6+2)
    return dict(shore=float(water.min()),ship=float(least),spacing=float(spacing),meanTriangles=round(totals.mean()),maxTriangles=round(totals.max()))

def typology(d,p):
    # Measure actual facade quads after occlusion removal, not a design intention.
    v=read_port(d)
    faces=np.fromfile(d/'cape.idx','<u4').reshape(-1,3)
    starts,count=np.unique(faces[np.isin(v[faces[:,0],9],[20,22]),0],return_counts=True)
    require(np.all(count==2),'门窗面不是完整四边形')
    q=v[starts[:,None]+np.arange(4)]
    f=q[:,:,4];f=f-64*(f>60)
    n=np.floor((f+.003)*.125).astype(int)
    require(np.all(n==n[:,0:1]) and np.all(f-8*n==n*[0,1,1,0]),'楼层编码错误')
    counts={str(i):int((n[:,0]==i).sum()) for i in np.unique(n)}
    maximum=p['typology']['ordinaryMaxStoreys']
    require(len(n)>0 and n.min()>=1 and n.max()<=maximum,'街屋超过证据卡设定的层数')
    print('ordinary facade planes by storeys',counts)
    return counts
