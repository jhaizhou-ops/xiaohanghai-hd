"""Visual stations for the two Iberian lofts; never replace the displacement plan."""
import json,re
from pathlib import Path
base=Path(__file__).resolve().parent
IBERIA={
 'light':('QQL',(10.0,-1.,-11.42),(28.0,31.33,22.95),(12.4,14.7,10.1),(1,1,0),(0.,-.013,-.019)),
 'galleon':('QQL',(10.5,-.51,-11.10),(29.78,33.53,25.6),(13.9,15.87,10.7),(1,2,0),(0.,-.015,-.021))}
def form_plan(name):
 p=json.loads((base/'sections27.json').read_text())[name]
 light=name=='light'
 p.update(sheer=json.loads((base/'forms.json').read_text())[name]['sheer'],
   breaks=[-17.,-8.,10.7] if light else [-12.5,-7.,10.7],
   decks=[5.65,5.65,3.64,4.52] if light else [7.71,6.12,4.52,5.78])
 return p
def port_rows(name):
 # Preserve the old station indices and bank groupings, measuring the
 # actual depth on the new display skin. The light plan uses 3 pairs/bank.
 if name=='light':
  plan=form_plan(name)
  cells=[]
  for low,_,a,b,labels in plan['tiers']:
   cells.extend((b-(j+.5)*(b-a)/len(labels),low+1.07) for j in range(len(labels)))
  return [[(cells[k][0]+u,cells[k][1]) for u in (-1.23,0,1.23)]for k in (7,10,8,11)]
 src=(base/'ports.inc').read_text()
 pts=[tuple(map(float,r.split(',')[:2]))for r in re.findall(r'float3\(([^)]*)\)',src)][::2]
 assert len(pts)==28
 return [pts[i:i+7] for i in range(0,28,7)]
