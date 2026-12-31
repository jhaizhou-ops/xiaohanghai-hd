"""Convert locally installed, already accessible world tables. No writes to the game."""
from pathlib import Path
import mmap,struct,csv,collections,json,math,sys
import numpy as np
from scipy.ndimage import distance_transform_edt as edt,label, gaussian_filter
from scipy.spatial import cKDTree
from itertools import combinations
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root/'source'))
from sites import SITES
out=root/'assets'
with open(root.parents[2]/'build/extract/v131072/RomFS.img','rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as a:
    name,pos,sz,count=struct.unpack_from('<8s3Q',a)
    assert name==b'DMROMFS1'
    fields={}
    for i in range(count):
        b,k,o,n,_=struct.unpack_from('<QQIHH',a,pos+24*i)
        name=a[pos+24*count+o:pos+24*count+o+n].decode()
        if name in ('World.dat','Route.dk4'):fields[name]=a[b:b+k]
p=list(csv.DictReader(open(root.parent/'reference/atlas/sites.csv')))
# 原版以外加的站：x、y 是海图格的 16 倍，spot 是泊位和朝向。原来那份名单不动
ADDED=[dict(id='S24',name='海南',kind='补给',x=2008*16,y=496*16,status='新设',spot=(2008,499,0.))]
p+=ADDED;assert len(p)==SITES
rows=np.frombuffer(fields['Route.dk4'],'u1').reshape(-1,29)
assert np.all((np.arange(28)<rows[:,28:])==(rows[:,:28]!=171))
paths={(i,j):rows[k,:rows[k,-1]].tolist() for k,(i,j) in enumerate(combinations(range(86),2),1)}
edges={v[0]:(i,j) for (i,j),v in paths.items() if len(v)==1}
def chain(i,j):
    u=i;seq=[]
    if i==j:return []
    for code in paths[min(i,j),max(i,j)][::1 if i<j else -1]:
        e,f=edges[code]
        assert u in (e,f)
        u=f if u==e else e;seq.append(u)
    assert u==j
    return seq
assert len(edges)==168 and len(paths)==3655
routes=np.full((86,86,28),255,'u1')
for i in range(86):
    for j in range(86):
        seq=chain(i,j)
        routes[i,j,:len(seq)]=seq
routes.tofile(out/'itineraries.bin')
a=np.frombuffer(fields['World.dat'],'<u2').reshape(1250,2500)
from passages import linked
sea=linked(np.isin(a,[0,1,16,17]))
# Tile centres, periodic longitude. Use the connected ocean only.
def distance(x):
    return edt(np.pad(x,((0,0),(96,96)),mode='wrap'))[:,96:-96]
water=distance(sea);land=distance(~sea)
D=np.where(sea,water-.5,.5-land)
rng=np.random.default_rng(2311)
def grain(k):
    n=gaussian_filter(rng.normal(size=D.shape).astype('f'),k,mode='wrap')
    return n/n.std()
h=np.clip(21+grain(3.2)*10+grain(1.22)*5+grain(11)*6,5,67)
np.stack([np.clip(D,-64,64),h],axis=-1).astype('<f2').tofile(out/'world.bin')
# Verified by eye against the coastline. Last element = direction along the
# coast's screen-right axis in the game grid (positive Y south).
with (root/'harbours/registry.tsv').open() as f:
    entries=list(csv.DictReader(f,delimiter='\t'))
manual={r['id']:(int(r['anchor_x']),int(r['anchor_y']),float(r['bearing'])) for r in entries}
assert len(manual)==len(entries) and set(manual)<={r['id'] for r in p}
manual.update((r['id'],r['spot']) for r in ADDED)
# 最近的纯海不是原版进城的那一面，手放：泗水原版从东边窄湾进（db470 离城中心两格以内才算到），湾在 harbours/straits.tsv 里开
MOVED={'P84':(2036,676,-90.)}
manual.update(MOVED)
opened={tuple(map(int,c.split(','))) for r in csv.DictReader((root/'harbours/straits.tsv').open(),delimiter='\t') for c in r['cells'].split()}
# P55: open sea E, inland W. screen-right points N.
seaY,seaX=np.where(water==1)
tree=cKDTree(np.c_[seaX,seaY])
# Preserve previous selections for equal-distance ties across scipy trees.
ties={r['id']:(int(r['x']),int(r['y'])) for r in csv.DictReader((root/'harbours/ties.tsv').open(),delimiter='\t')}
used=set();entries=[]
for i,r in enumerate(p):
    x=float(r['x'])/16;y=float(r['y'])/16
    if r['id'] in manual:
        u,v,ang=manual[r['id']]
    else:
        d,j=tree.query([x,y],k=48)
        ranked=sorted(j,key=lambda k:((seaX[k]-x)**2+(seaY[k]-y)**2,(seaX[k],seaY[k])!=ties.get(r['id'])))
        k=next(k for k in ranked if (seaX[k],seaY[k]) not in used and (seaX[k],seaY[k]) not in [m[:2] for m in manual.values()])
        u,v=int(seaX[k]),int(seaY[k])
        ang=math.degrees(math.atan2(x-u,v-y))
    assert math.hypot(x-u,y-v)<=6.,(r["id"],x,y,u,v)
    assert (sea[v,u] or (u,v) in opened) and (u,v) not in used,(i,u,v,D[v,u])
    used.add((u,v))
    entries.append([r['id'],r['name'],r['kind'],x,y,u,v,round(ang,3),r['status']])
with open(out/'ports.tsv','w') as f:
    for r in entries:print(*r,sep='\t',file=f)
with open(out/'edges.tsv','w') as f:
    for code,(i,j) in sorted(edges.items()):print(code,i,j,sep='\t',file=f)
print('world',a.shape,'water',int(sea.sum()),'cities/stops',len(entries),'edges',len(edges),'pairs',len(paths))
print('pilot',*[entries[i] for i in range(len(entries)) if entries[i][0] in manual])
print('P11-P55',chain(11,55))
# Preview chart from our navigable field. UI coordinates use the original port positions as labels.
from PIL import Image
bank=np.clip(1-np.abs(D)/2,0,1)
waterCol=np.array([13,41,54])+np.exp(-np.maximum(0,D[:,:,None])*.14)*[16,39,40]
elev=np.clip(h/56,.07,1)
shade=np.gradient(gaussian_filter(h,.83))[0]
landCol=np.array([180,172,127])+(elev[:,:,None]-.32)*[-79,-43,-15]+shade[:,:,None]*3
rgb=np.where(sea[:,:,None],waterCol,landCol)
rgb+=bank[:,:,None]*[33,35,29]
Image.fromarray(np.uint8(np.clip(rgb,0,255))).save(out/'chart.png')
