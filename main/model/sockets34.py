"""Audit local display geometry and pin detachable equipment to each loft.
The equipment reservation is independent from purchase and inventory permissions.
The original layout has three *indexed* mast cells. Absent cells stay empty.
"""
from pathlib import Path
import csv,sys,os,json,re,numpy as np
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root))
from atlas_stations import station
from stockrig import read,equipment
from loft import Form
builtins={5,6,14,15}
# local mast heels, in fore-to-aft order, plus actual canvas joint IDs
legacy={1:[4.42,-11.42],2:[4.42,-11.42],3:[4.42,-11.42],4:[10.,-1.,-11.42],
 20:[1.88],21:[2.45],22:[6.90,-7.3],23:[9.55,.90,-9.58],
 27:[2.8],28:[10.3,-2.2],29:[11.5,0.,-11.5],30:[1.95],31:[2.],32:[7.65,-4.9],33:[2.]}
swap={4:[1,3,2],23:[2,1,3],28:[2,1],29:[2,1,3]}
def data(stem):
 a=json.loads((root/(stem+'.json')).read_text())
 v=np.fromfile(root/(stem+'.vtx'),dtype=[('p','3f4'),('m','u4'),('uv','2f4')])
 idx=np.fromfile(root/(stem+'.idx'),'u4')
 assert len(idx)==sum(g[3] for g in a) and idx.max()<len(v)
 return {g[0]:v[idx[g[2]:g[2]+g[3]]] for g in a}
def vec(v):return [round(float(x),5)for x in v]
def bounds(p):return [vec(p.min(0)),vec(p.max(0))]
def aft_fore(p,sign):
 assert len(p)>18 and np.all(np.isfinite(p))
 assert (p[:,0]*sign).max()>15
 return dict(localBounds=bounds(p),outward=[sign,0,0],triangles=len(p)//3)
def mast_check(parts,x,j,code):
 # Test actual canvas, not pennants, Japanese banners or optional topsails.
 pts=[]
 for name,t in parts.items():
  m=t['m']>>24
  pick=((m>>4)==j)&((m&15)>=4)&((m&15)<=6)
  if name.startswith(('Caravel Upper','Caravel Haul')):continue
  if pick.any():pts.extend(t['p'][pick])
 p=np.array(pts);assert len(p)>15 and np.ptp(p[:,1])>2,(code,x,j,len(p))
 # Verify that a long fixed mast runs next to the registered heel.
 poles=[]
 for name,t in parts.items():
  if name.startswith(('Ports','Battery','Armor')):continue
  f=t['p'].reshape(-1,3,3);mat=t['m'][::3]>>24
  f=f[(mat<3)&(np.ptp(f[:,:,1],axis=1)>3.1)&(abs(f[:,:,2]).max(1)<1.35)]
  if len(f):poles.extend(f)
 q=np.asarray(poles)
 assert len(q) and np.abs(q[:,:,0]-x).min()<.86,(code,x)
 q=q[np.min(abs(q[:,:,0]-x),axis=1)<.86]
 return [round(float(q[:,:,1].min()),4),round(float(q[:,:,1].max()),4)]
def socket(groups,f,c):
 # Both LODs must seat the same pin above the ram and below the forward
 # gun assembly. Sample the physical stem at that height, not the rail tip.
 ramRoof=max(g['Ports 2']['p'][:,1].max() for g in groups)
 ramBottom=min(g['Ports 2']['p'][:,1].min() for g in groups)
 gunFloor=min(g['Ports 0']['p'][:,1].min() for g in groups)
 def forwardFloor(g):
  # Clip the actual triangle edges against a plane ahead of the gun bed.
  p=g['Ports 0']['p'].reshape(-1,3,3)
  a=p.reshape(-1,3);b=np.roll(p,1,axis=1).reshape(-1,3)
  k=(a[:,0]<17.3)&(b[:,0]>=17.3)
  t=(17.3-a[k,0])/(b[k,0]-a[k,0])
  return min(np.r_[a[a[:,0]>=17.3,1],a[k,1]+t*(b[k,1]-a[k,1])])
 ceiling=min(forwardFloor(g) for g in groups)
 # A low sheer on these ships ends well below the permanent spur.
 # Use the upper, fixed timber in both detail meshes. Keep the removable
 # ram and the forward gun clear even when they are loaded separately.
 raised={9:(19.387,3.46,.449),20:(19.16,1.967,.235),21:(20.31,1.969,.242),22:(22.65,2.14,.158),
         30:(18.95,2.747,.453),31:(18.81,2.621,.457),
         32:(19.98,3.016,.417),33:(18.885,2.765,.467)}
 if c in raised:
  x,y,r=raised[c]
  assert y+r<ceiling and y-r>ramRoof,(c,ceiling,ramRoof)
  contacts=[]
  for g in groups:
   v=np.concatenate([q['p']for n,q in g.items() if n.startswith('Caravel ')])
   delta=float(np.min(np.linalg.norm(v-[x,y,0],axis=1)))
   assert delta<r+.06,(c,delta)
   contacts.append(delta)
  return dict(center=[x,y,0],radius=r,normal=[1,0,0],up=[0,1,0],timberDistance=vec(contacts),
              gapToGun=round(float(ceiling-y-r),4),gapToRam=round(float(y-r-ramRoof),4))
 floor=ramRoof
 top=min(next(iter(g.values()))["p"][next(iter(g.values()))["p"][:,0]>17.9,1].max() for g in groups)
 ceiling=min(ceiling,top+.12)
 # On a beaked rowing hull use the stem below the ram instead of blocking
 # the forward battery or covering the working end of the ram.
 under=c==23 or ceiling-floor<.54
 if under:floor=.056;ceiling=ramBottom
 radius=float(min(.545,.356*(ceiling-floor)))
 y=float(.48*floor+.52*ceiling)
 assert radius>.158,(c,radius,ceiling,floor)
 points=[]
 for g in groups:
  p=next(iter(g.values()))['p'].reshape(-1,3,3)
  a=p.reshape(-1,3);b=np.roll(p,1,axis=1).reshape(-1,3)
  m=(a[:,1]<=y)&(b[:,1]>y)
  k=(y-a[m,1])/(b[m,1]-a[m,1])
  points.append(float((a[m,0]+k*(b[m,0]-a[m,0])).max()))
 x=max(points)
 if not under and gunFloor<y+radius:
  assert x>17.55,(c,x)
 assert min(points)>11 and abs(points[0]-points[1])<.45,points
 return dict(center=[round(x,4),round(y,4),0],radius=round(radius,4),normal=[1,0,0],up=[0,1,0],
   skinX=vec(points),gapToGun=round(float((gunFloor if under else ceiling)-y-radius),4),gapToRam=round(float(ceiling-y-radius if under else y-radius-floor),4),belowRam=bool(under))
def panels(g,r):
 # Count working drops, excluding hidden alternative cuts and banners.
 c=r['ship'];names=[]
 for tag,v in g.items():
  mat=(v['m']>>24)&15
  if not ((mat>=4)&(mat<=6)).any():continue
  hit=re.search(r'(?:Course|Upper) (\d+)\.(\d+)',tag)
  if hit:
   j,k=map(int,hit.groups())
   if c==11 and j==0 and k>=4:continue
   if c in builtins:
    cell=r['masts'][j]
    active=[bool(cell&2)==(j!=2),cell&4,cell&4,cell&8,bool(cell&2)==(j==2),cell&8,
     r['flags']&(1 if j==0 else 2)]
    if not active[k]:continue
  names.append(tag.removeprefix('Caravel '))
 return names

def main(records):
 forms={v['slot']:(k,v)for k,v in json.loads((root/'forms.json').read_text()).items()}
 slots=list(map(int,re.search(r'unsigned slot\[\]=\{([0-9,]+)\}',(root/'atlas41.h').read_text())[1].split(',')))
 assert len(set(slots))==34
 table=[];audit=[]
 for r,slot in zip(records[:34],slots,strict=True):
  c=r['ship'];key,form=forms[slot];f=Form(key)
  stems=[k+('Open' if c<30 else '')for k in form['meshes']]
  groups=[data(k) for k in stems]
  xs=legacy[c] if c in legacy else station(key)['x']
  joints=swap.get(c,list(range(1,len(xs)+1)))
  cells=[None,None,None]
  active=[j for j,k in enumerate(r['masts']) if k]
  assert len(active)==len(xs)==len(joints)
  for i,x,j in zip(active,xs,joints):
   span=[mast_check(g,x,j,c) for g in groups]
   cells[i]=dict(stock=r['masts'][i],x=x,joint=j,vertical=span,
     slots=['course','top','stay'],stockPanels=1+bool(r['masts'][i]&4)+bool(r['masts'][i]&8))
  end={};fig=None
  for stem,g in zip(stems,groups):
   end[stem]={tag:aft_fore(g['Ports '+str(n)]['p'],1 if n==0 or n==2 else -1) for n,tag in enumerate(('bow','stern','ram'))}
  if c in builtins:
   fig={'native':bounds(groups[0]['Caravel Figure native']['p']),'rose':bounds(groups[0]['Caravel Figure rose']['p'])}
   assert all(all(len(g['Caravel Figure '+n])>12 for n in ('rose','native')) for g in groups)
  else:
   try:fig=socket(groups,f,c)
   except Exception as e:print('socket',c,e);raise
  bow,stern=equipment(r)
  stock=sum(a['stockPanels']for a in cells if a)+bool(r['flags']&1)+bool(r['flags']&2)
  evidence=[v['row'] for v in records[34:] if v['ship']==c and (v['flags']&192)==192]
  assert evidence,c
  flags=[bool(r['flags']&k)for k in (64,128)]
  top=r['size']!='小';aft=r['size']=='大'
  # Sockets are reservations. They do not create a gameplay permission.
  def sailPin(forward):
   if not (top if forward else aft):return None
   j=active[0 if forward else -1]
   return dict(parentCell=j,mastX=cells[j]['x'],leadX=18 if forward else -17,stock=bool(r['flags']&(1 if forward else 2)))

  # There is no spare pole for topsails and staysails. They are children
  # of a real, existing mast. End sails each have their own logical cell.
  meshes=panels(groups[0],r)
  assert panels(groups[1],r)==meshes,(c,meshes,panels(groups[1],r))
  item=dict(code=c,slot=slot,key=key,masts=cells,stockSailSlots=stock,visibleCanvasGroups=meshes,
   endSails={'bow':top,'stern':aft},stockEndGuns=flags,figurehead=fig,
   endSailParents=[sailPin(True),sailPin(False)],nonStandardBowAndStern=evidence,
   renderGroups=end,independentRig=c in builtins)
  audit.append(item)
  table.append([f'{c:02}',r['name'],r['size'],slot,key,' '.join('%02X'%v for v in r['masts']),len(active),stock,len(meshes),' '.join(meshes),
      sum(bool(v&4) for v in r['masts']),sum(bool(v&8) for v in r['masts']),bow,stern,'可' if top else '不可','可' if aft else '不可',
      '原厂自带' if flags[0] else '已预留','原厂自带' if flags[1] else '已预留',' / '.join(map(str,evidence)),'专属双件' if c in builtins else '通用双件',
      '可逐桅换装' if c in builtins else '桅位已核对，子帆待逐型接入'])
 assert len(audit)==34
 (root/'sockets34.json').write_text(json.dumps(audit,ensure_ascii=False,indent=1)+'\n')
 dest=root.parent/'中式三船评审'
 dest.mkdir(exist_ok=True)
 with (dest/'34型装配检查.csv').open('w',encoding='utf-8-sig') as file:
  w=csv.writer(file)
  w.writerow('目录号 名称 级别 运行槽 模型键 前主后桅码 桅数 原厂逻辑帆数 试航帆布组数 试航帆布分组 原厂顶帆 原厂支索帆 原厂船首 原厂船尾 艏帆船级 艉帆船级 艏炮原厂及预留 艉炮原厂及预留 非标准双炮样本行 独立首像 逐桅换装'.split())
  assert all(len(t)==21 for t in table)
  w.writerows(table)
 print('PASS',len(table),'ships, 68 display meshes,',sum(t[6]for t in table),'mast cells,',sum(t[7]for t in table),'stock sail cells')
if __name__=='__main__':
 # Permit an offline art rebuild using the previously extracted manifests.
 if '--native' in sys.argv:rows=read()
 else:
  rows=[]
  for name in ['34型原厂帆装','非标准装配样本']:
   with (root.parent.parent/('船型资料/'+name+'.csv')).open(encoding='utf-8-sig') as f:
    for d in csv.DictReader(f):
     rows.append(dict(row=int(d['只读表行']),ship=int(d['目录号']),name=d['船型'],size=d['级别'],masts=[int(t,16) for t in d['桅码'].split()],flags=int(d['首尾装备字'],16),ram=int(d['撞角字'],16)))
 assert len(rows)==102
 src=[l.strip().rstrip(',') for l in (root/'stockrig.h').read_text().splitlines() if l.strip().startswith('{')]
 for i,r in enumerate(rows):
  assert i==r['row']and src[i]=='{%d,{%d,%d,%d},%d,%d}'%(r['ship'],*r['masts'],r['flags'],r['ram'])
 main(rows)
