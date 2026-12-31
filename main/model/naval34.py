"""Compile combat geometry and the matching CPU/Metal artillery tables together."""
from pathlib import Path
import sys,json,re,math,struct
import numpy as np
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root))
from loft import FORMS,Form,slice_mesh
from interiorC import lining
out=root/'naval34'
out.mkdir(exist_ok=True)
slots=list(map(int,re.search(r'unsigned slot\[\]=\{(.*?)\}',(root/'atlas41.h').read_text())[1].split(',')))
names={v['slot']:k for k,v in FORMS.items()}
dtype=np.dtype([('p','3f4'),('tag','u4'),('uv','2f4')])
def table(name):
 return [list(map(float,s.split(',')))for s in re.findall(r'float3\((.*?)\)',(root/(name+'.inc')).read_text())]
def source(c,far=False):
 name=names[slots[c]]
 return ('small' if far else 'hull')+'Open' if c==6 else name+('_far' if far else '')+('Open' if c<30 else '')
def average(pts):return np.unique(pts.round(5),axis=0).mean(0)
def seat34(c,bow):
 # Shift the complete stand to the clear shoulder of a bowsprit. Raise
 # trunnions above high end rails, keeping their feet planted on deck.
 if bow:
  if c in (0,7,8,9,10,11,12,13,16,17,18,19,26):return (.53,1.17) if c==0 else (.40,1.34)
  return {4:(.22,0),21:(.20,0),22:(.28,0),24:(.16,0),25:(.19,0),30:(.30,0)}.get(c,(0,0))
 return {0:(.37,.81),1:(.22,0),3:(.32,0),4:(.78,0),8:(.53,.87),19:(.31,.79),21:(.36,-.18),30:(.06,0)}.get(c,(0,0))
def fit(c):
 h=slots[c];key=names[h];s=source(c)
 data=np.fromfile(root/(s+'.vtx'),dtype);idx=np.fromfile(root/(s+'.idx'),'u4')
 rows=json.loads((root/(s+'.json')).read_text())
 pins=table(key+('Open' if c in [5,6] else '')+'Ports')
 side=len(pins);groups=[-1]*side;yaws=[0.]*side
 moving=c in (5,6,14,15,24,25,26,27,28,29)
 if moving:
  chase=table(key+'Chase');pins.extend(chase);yaws.extend([0.]*len(chase))
 for label,_,start,count,_ in rows:
  ids=idx[start:start+count];a=data[ids]
  if label.startswith('Battery '):
   for i in np.unique(a['uv'][:,0]).astype(int):groups[i]=int(label.split()[1])
  if label not in ('Ports 0','Ports 1'):continue
  face=2 if label=='Ports 0' else -2
  lift,offset=seat34(c,face==2)
  if lift or offset:
   # Duplicate the group before moving it. Exporters may weld a base to the rail.
   un,inv=np.unique(a,return_inverse=True)
   z=un['p'][:,1]
   bottom=float(z.min())
   un['p'][:,2]+=offset
   un['p'][:,1]+=lift*np.clip((z-bottom)/.21,0,1)
   idx[start:start+count]=len(data)+inv.ravel()
   data=np.concatenate([data,un]);a=data[idx[start:start+count]]
  if moving:
   for i in sorted(set(a['uv'][(a['tag']>>28)==12,0].astype(int))):
    pins[i][1]+=lift;pins[i][2]+=offset
    assert i==len(groups),(key,i,groups)
    groups.append(4 if face==2 else 5)
   continue
  # Original deck barrels are contiguous revolved surfaces, followed by
  # their end caps. Keep all the stationary brackets in the original part.
  color,length,n=(0x24e4738,564,10) if c>=31 else (0x248423a,2112,16) if c==30 else (0x2393636,1512,14)
  starts=np.where((a['tag']==color)&(np.r_[True,np.diff(a['tag'])!=0]))[0]
  last=0
  for begin in starts:
   if begin<last:continue
   last=begin+length
   b=a[begin:last]
   assert len(b)==length
   if c>=31:
    # Japanese long piece: preserve its six bands, replace the closed plug
    # with a recessed bore and a dark stop inside the casting.
    pts=b['p'][:120];mid=(pts[:,0].min()+pts[:,0].max())*.5
    u,v=[average(pts[(pts[:,0]-mid)*face*sign>0]) for sign in (-1,1)]
   else:
    assert b['tag'][-1]==(0x12100f if c==30 else 0x14100c)
    q=b['p'][:6*n:6]
    # Use both unique edge loops to avoid dependence on triangle winding.
    def loop(j):
     pts=np.unique(b['p'][j*6*n:(j+1)*6*n],axis=0)
     return pts
    q=loop(0);u=average(q[np.linalg.norm(q[:,None]-loop(1),axis=2).min(1)>.0001])
    v=average(loop(18 if c==30 else 14))
   axis=v-u;L=np.linalg.norm(axis);axis/=L
   assert L>1 and axis[0]*face>0,(key,u,v)
   pin=u+(v-u)*(.1 if c>=30 else .201)
   right=np.cross([0.,1.,0.],axis);right/=np.linalg.norm(right)
   basis=np.array([axis,np.cross(axis,right),right])
   j=len(pins);pins.append(pin.tolist());groups.append(4 if face==2 else 5)
   yaws.append(float(np.arctan2(-axis[2]*face,axis[0]*face)))
   sg=face*.5
   coords=(b['p']-pin)@basis.T
   coords*=np.array([sg,1,-sg])
   if c>=31:
    # Reuse exactly the old two closed cylinders' index budget.
    verts=[]
    for x,y,r,t,col in [(0,L,.248,.164,0x24e4738),(L,L,.164,.111,0x24e4738),(L,L-.46,.111,.102,0x2110e0c),(L-.46,L-.46,.102,0,0x2090807)]:
     def pt(x,r,k):return [sg*(x-L*.1),r*math.sin(k*math.pi/5),r*math.cos(k*math.pi/5)]
     for k in range(10):
      facev=[pt(x,r,k),pt(x,r,k+1),pt(y,t,k+1),pt(y,t,k)]
      verts.extend([(facev[i],col) for i in (0,1,2,2,3,0)])
    coords[[*range(120),*range(length-120,length)]]=[p for p,t in verts]
    b['tag'][[*range(120),*range(length-120,length)]]=[t for p,t in verts]
   b['p']=coords+pin;b['tag']|=np.uint32(12<<28);b['uv']=[j,10]
   # Keep indexed vertices from sharing different joints at the trunnion.
   un,inv=np.unique(b,return_inverse=True);idx[start+begin:start+last]=len(data)+inv.ravel()
   data=np.concatenate([data,un])
 assert len(pins)==len(groups) and len(pins)>side and min(groups)>=0 and len(pins)<=60,(key,groups)
 rings=[]
 referenced=np.zeros(len(data),bool);referenced[idx]=True
 for j,p in enumerate(pins):
  ax=2 if j<side else 0
  ids=np.where(referenced&((data['tag']>>28)==12)&(data['uv'][:,0]==j)&(data['uv'][:,1]==10))[0]
  points=data['p'][ids];z=points[:,ax]*np.sign(p[ax])
  centers=[]
  for end in [z.max(),z.min()]:
   ix=ids[np.abs(z-end)<.00012];xy=np.delete(data['p'][ix],ax,axis=1)
   sub=np.unique(xy.round(4),axis=0,return_index=True)[1]
   d=np.linalg.norm(xy[sub]-xy[sub].mean(0),axis=1)
   ring=ix[sub[d>.92*d.max()]]
   assert 6<=len(ring)<=24,(key,j,end,len(ring),xy[:3])
   centers.append(np.delete(data['p'][ring].mean(0),ax))
   rings.append([len(ring),*ring,*([0]*(24-len(ring)))])
  assert np.linalg.norm(centers[0]-centers[1])<.00025,(key,j,centers)
 return data,idx,rows,dict(slot=h,key=key,side=side,pins=pins,groups=groups,yaw=yaws),rings
def compile_ship(c):
 data,idx,rows,m,rings=fit(c)
 if c>=30:
  from embrasure34 import sockets
  data,idx,rows=sockets(data,idx,rows,m)
 import sparsDamage
 sparsDamage.attach(data,idx,rows,m)
 f=Form(m['key']);skin=[]
 f.shell(lambda q,*_:skin.extend(q[i]for i in(0,1,2,2,3,0)))
 hydro=np.asarray(skin)
 m['deck']=f.deck
 m['top']=max(f.deck,max(p[1]for p in m['pins'][:m['side']])+.44)
 m['width']=[np.interp(np.arange(-18,19),*slice_mesh(hydro,y).T,left=0,right=0).tolist()for y in np.linspace(.03,f.deck-.03,5)]
 name=out/source(c)
 sealed=np.zeros(len(skin),dtype);sealed['p']=hydro;sealed.tofile(name.with_suffix('.seal'))
 np.array(rings,'u4').tofile(name.with_suffix('.rings'))
 name.with_suffix('.stats').write_text(json.dumps(m))
 # Runtime cuts are created only for a defeated, structurally failed hull.
 raw,idx,rows=lining(m["key"],data.tobytes(),idx,rows,(hydro,m))
 name.with_suffix(".vtx").write_bytes(raw)
 idx.astype("<u4").tofile(name.with_suffix(".idx"))
 name.with_suffix(".json").write_text(json.dumps(rows,ensure_ascii=False))
def fmt(n):return '%.7ff'%n
def row(v):return '{'+','.join(map(fmt,v))+'}'
def tables():
 import sparsDamage
 sparsDamage.emit([json.loads((out/source(c)).with_suffix('.stats').read_text()) for c in range(34)])
 cpu=['// Generated by model/naval34.py','struct Vessel34 { int sides,count; float deck,top; P pins[60]; unsigned bank[60]; float yaw[60],beam[5][37]; };','inline const Vessel34 ships34[]={']
 metal=['// Generated by model/naval34.py','constant float deck34[]={'+','.join(fmt(FORMS[names[h]]['deck'])for h in range(35))+'};','constant uint endCount34[]={']
 centres=['{}']*35;counts=[0]*35;arrays=['{}']*35
 for c,h in enumerate(slots):
  m=json.loads((out/source(c)).with_suffix('.stats').read_text());n=m['side'];ps=m['pins']
  centres[h]='{'+','.join('float2('+','.join(map(fmt,p[:2]))+')' for p in ps[2:n:6][:4])+'}'
  counts[h]=len(ps)-n
  cpu.append('{%d,%d,%s,%s,{%s},{%s},%s,{%s}},'%(n,len(ps),fmt(m['deck']),fmt(m['top']),','.join(map(row,ps)),','.join(map(str,m['groups'])),row(m['yaw']),','.join(map(row,m['width']))))
  arrays[h]='{'+','.join('float3('+','.join(map(fmt,p))+')' for p in ps[n:])+'}'
 cpu.append('};\ninline constexpr const char* models34[]={'+','.join(json.dumps(source(c)) for c in range(34))+'};');metal.extend([','.join(map(str,counts))+'};','constant float3 ends34[35][7]={'+',\n'.join(arrays)+'};','inline float3 chase34(uint h,uint j){return ends34[h][j];}'])
 metal.append('constant float2 bank34[35][4]={'+',\n'.join(centres)+'};')
 (out/'fleet.h').write_text('\n'.join(cpu));(out/'fleet.inc').write_text('\n'.join(metal).replace('constant float3 const*','constant float3*'))
if __name__=='__main__':
 from concurrent.futures import ProcessPoolExecutor
 if 'fit' in sys.argv:
  for c in range(34):
   m=fit(c)[3];print(c,m['key'],len(m['pins']),np.round(np.degrees(m['yaw'][m['side']:]),2))
 else:
  if 'tables' not in sys.argv:
   with ProcessPoolExecutor(max_workers=6)as pool:list(pool.map(compile_ship,list(map(int,sys.argv[1:]))or range(34)))
  tables()
