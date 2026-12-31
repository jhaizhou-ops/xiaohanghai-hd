"""Bake hydrostatics from the same triangles used by the hull shader.
X and Y in local mesh units, output mass in design tonnes, lever in mesh units."""
from pathlib import Path
import sys;sys.path.insert(0,str(Path(__file__).resolve().parent))
from loft import Form,FORMS,slice_mesh
import json,numpy as np
root=Path(__file__).resolve().parent
plans=json.loads((root/'sections27.json').read_text())
assert set(plans)==set(FORMS)
density=1.025
def compute(key):
 spec=plans[key];f=Form(key);u=spec['metres']
 mesh=FORMS[key]['meshes'][0]
 count=json.loads((root/(mesh+'.json')).read_text())[0][3]
 points=np.fromfile(root/(mesh+'.dat'),dtype='6f4',count=count)[:,:3].astype(float)
 assert abs(points[:,1].min()-f.heel_y)<.001
 # Composite trapezoids at 2.5 cm of model height or finer. Integrate
 # both mass and moments, so the load has a centre of flotation.
 levels=np.unique(np.r_[np.linspace(f.heel_y,0,int(np.ceil(-f.heel_y/.025))+1),np.arange(1,61)*.025])
 areas=[]
 for y in levels:
  x,b=slice_mesh(points,min(f.deck-.001,max(f.heel_y+.00001,y))).T
  areas.append([2*np.trapezoid(b*term,x) for term in [1,x,x*x]])
 a=np.array(areas)*density*u**3
 v=np.r_[0,np.cumsum(.5*(a[:-1,0]+a[1:,0])*np.diff(levels))]
 rows=[]
 for y in np.arange(-24,31)*.05:
  A,F,I=[np.interp(y,levels,col) for col in a.T]
  rows.append([round(q,6) for q in (np.interp(y,levels,v),F/A,I-F*F/A,A)])
 assert np.all(np.diff(np.array(rows)[:,0])>0)
 spec['deck']=f.deck;spec['keel']=f.heel_y
 spec['referenceMass']=rows[24][0]
 spec['cells']=[]
 # Template columns run from the bow (left in the artwork) toward the stern.
 # Store the actual ship coordinate instead of treating art IDs as save IDs.
 for tier,(low,high,left,right,labels) in enumerate(spec['tiers']):
  for col,type_ in enumerate(labels):
   dx=(right-left)/len(labels)
   x=right-(col+.5)*dx
   # Rectangle inscribed between limiting ribs; keep the end bays clear of the post.
   top=min(high,f.deck-.01)
   cuts=[slice_mesh(points,y) for y in np.linspace(low,top,4)] if low<top else []
   xs=np.linspace(x-.44*dx,x+.44*dx,7)
   half=min([np.interp(xs,c[:,0],c[:,1],left=0,right=0).min() for c in cuts] or [min(f.side(t,f.deck,1)[2] for t in xs)])
   clear=(high-low)*u-.14
   assert half>.31 and clear>1.2,(key,x,half,clear)
   gun_y=low+(.95 if key=='galleon' and tier==1 else .76 if key=='galleon' and tier==2 else 1.07)
   rib=slice_mesh(points,min(gun_y,f.deck-.01))
   gun_z=float(np.interp(x,rib[:,0],rib[:,1]))
   spec['cells'].append(dict(row=tier,column=col,role=type_,x=round(x,4),length=round(.88*dx,4),width=round(2*half-.28,4),floor=low,ceiling=high,bore=round(gun_y,4),mount=round(gun_z,4),clear_m=round(clear,3)))
 cells=spec['cells']
 for code,k in zip('SCBMX',['supplies','trade','batteries','marines','extra']):assert sum(c['role']==code for c in cells)==spec[k]
 if key=='galleon':
  for i,y in enumerate([1.57,3.31],1):
   a,b=spec['tiers'][i][:2]
   assert a<y-.51 and y+.51<b-.14/u
 # Reserve access to the bilge; a low quarterdeck is not a standing work room.
 print(key,'slot',f.slot,'deck m',round(35*u,2),'draft m',round(-u*f.heel_y,3),'reference t',rows[24][0],'lowest clear height per tier',[(t[1]-t[0])*u-.14 for t in spec['tiers']],flush=True)
 return rows
keys=sorted(plans,key=lambda key:FORMS[key]['slot'])
rows={k:compute(k) for k in keys}
def lit(n):return str(float(n))+'f'
with (root/'hydrostatics.h').open('w')as out:
 print('''// Generated from the exported shell. Cell indices are project-local.
struct StationCell { char role; float x,y,length,width,floor,ceiling,bore,mount; };
struct ShipPlan { int code; float metres,keel,deck; int extra,supplies,trade,batteries,marines,n; StationCell cells[24]; };
struct Plane {float mass,centre,stiffness,area;};
constexpr ShipPlan shipPlan[]={''',file=out)
 for k in keys:
  s=plans[k]
  part=','.join("{'%s',%s,%s,%s,%s,%s,%s,%s,%s}"%(c['role'],lit(c['x']),lit((c['floor']+c['ceiling'])/2),lit(c['length']),lit(c['width']),lit(c['floor']),lit(c['ceiling']),lit(c['bore']),lit(c['mount'])) for c in s['cells'])
  print('{%d,%s,%s,%s,%d,%d,%d,%d,%d,%d,{%s}},'%(s['catalogue'],lit(s['metres']),lit(s['keel']),lit(s['deck']),s['extra'],s['supplies'],s['trade'],s['batteries'],s['marines'],len(s['cells']),part),file=out)
 print('};\nconstexpr Plane plane[][55]={',file=out)
 for k in keys:print('{'+','.join('{'+','.join(map(lit,row))+'}' for row in rows[k])+'},',file=out)
 print('};',file=out)
(root/'compartments.json').write_text(json.dumps(plans,ensure_ascii=False,indent=2))
