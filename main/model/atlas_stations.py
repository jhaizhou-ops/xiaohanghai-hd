"""Loft 18–34, in the common 35 unit coordinate frame, bow first.
L is the Mediterranean/Arabian lateen family, G the fore-and-aft gaff,
Q the square course. Other sails are attached to the carrying mast.
An alternative fore-and-aft head is included on the brigantine.
"""
# Styles, station along the baseline, truck height, length of course yard
# (or projected foot of the fore-and-aft sail), upper courses, rake dx/dy.
RIGS={
'dhow':('LL',(5.20,-8.85),(29.4,21.4),(14.11,9.39),(0,0),(.030,.012)),
'sambuk':('LLL',(11.2,-.30,-11.6),(25.1,28.35,20.4),(10.5,10.72,7.98),(0,0,0),(.028,.012,-.009)),
'xebec':('LLL',(11.05,0.,-11.7),(23.45,27.6,21.15),(10.80,11.26,9.17),(0,0,0),(.135,-.013,-.037)),
'cog':('Q',(1.50,),(29.45,),(22.48,),(0,),(.0,)),
'fluyt':('QQL',(10.,-1.20,-11.9),(29.,32.5,21.20),(12.88,14.18,9.97),(1,1,0),(.0,-.012,-.023)),
'pinas':('QQL',(10.5,-.7,-11.6),(30.20,34.10,23.45),(12.87,14.61,10.24),(1,2,0),(.01,-.015,-.028)),
'sloop':('G',(4.80,),(30.3,),(19.85,),(1,),(-.087,)),
'ketch':('GG',(5.9,-9.),(30.6,22.3),(13.29,9.62),(1,0),(-.022,-.051)),
'brigantine':('QG',(7.90,-5.50),(28.45,31.8),(15.64,13.84),(1,1),(.0,-.023)),
'brig':('QQ',(7.80,-5.80),(30.10,32.6),(15.60,16.61),(2,2),(.0,-.019)),
'corvette':('QG',(8.6,-4.9),(26.08,27.23),(15.44,13.26),(1,0),(.018,-.04)),
'frigate':('QQL',(10.8,0.,-11.30),(29.62,32.80,22.7),(12.27,14.08,10.13),(2,2,0),(.0,-.009,-.019)),
'line':('QQL',(10.9,-.5,-11.7),(30.7,34.6,24.15),(14.95,16.42,9.85),(2,2,0),(.0,-.018,-.026)),
'schooner':('GGG',(10.8,.2,-10.1),(26.8,29.2,31.3),(9.0,8.7,10.54),(0,1,1),(-.02,-.028,-.04)),
'barquentine':('QGG',(11.,.3,-10.8),(28.25,30.09,26.8),(13.67,9.35,9.48),(2,1,0),(.0,-.022,-.035)),
'barque':('QQG',(10.5,-.7,-11.1),(29.51,32.30,25.25),(13.04,14.23,9.62),(2,2,0),(.0,-.017,-.034)),
'ship':('QQQ',(10.8,-.70,-11.8),(31.46,34.78,29.40),(13.81,14.72,11.91),(2,2,2),(.0,-.017,-.019))}
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from iberian_data import IBERIA,form_plan
def station(name,lateen=False):
 mode,x,top,width,tiers,rake=IBERIA[name] if name in IBERIA else RIGS[name]
 if name=='brigantine' and lateen:
  mode,width,tiers='GG',(11.82,width[1]),(1,tiers[1])
 area=[w*(h-10)*{'Q':.81,'L':.52,'G':.77}[m] for m,w,h in zip(mode,width,top)]
 levels=[h-3.6 if m!='L' else .63*h for m,h in zip(mode,top)]
 lead=[p-.36 if m=='Q' else p+.26 for p,m in zip(x,mode)]
 return dict(mode=mode,x=x,top=top,width=width,tiers=tiers,rake=rake,weights=[v/sum(area) for v in area],levels=levels,lead=lead)

from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from fleet_forms import PLANS
# Each panel has two top and two foot corners. W carries mast heel X,
# mast heel Y, rake and the cut (square, lateen, gaff, jib), respectively.
def sheets(name):
 from timber_map import level_at
 p=form_plan(name) if name in IBERIA else PLANS[name];rig=station(name)
 result=[]
 for j,m in enumerate(rig['mode']):
  x=rig['x'][j];rake=rig['rake'][j]
  deck=level_at(p,x)
  highest=rig['top'][j]-3.79
  def axis(y):return x+(y-deck)*rake
  def panel(kind,a,b,c,d):
   return [(*a,x),(*b,deck),(*c,rake),(*d,kind)]
  def cut(m,w,N):
   if m=='Q':
    # Square courses with mild trapezoid. Upper yards narrow and
    # shorten individually; their centrelines remain on the raked mast.
    y0=max(deck+2.83/p['metres']+.36,7.3 if j==2 else 6.72)
    weights=([1.],[.58,.42],[.465,.321,.214])[N]
    y=y0
    out=[]
    for k,r in enumerate(weights):
     h=r*(highest-y0-N*.85)
     width=w*(1.,.794,.579)[k]
     if name in ('line','frigate') or name in IBERIA:width=w*(1.,.825,.559)[k]
     def corner(y,z):return axis(y)+.895,y,z
     lo=.5*width*(1.014 if not k else 1.071)
     hi=.5*width*(.98 if not k else .88)
     if name in ('line','frigate') or name in IBERIA:hi=.5*width*(.936 if not k else .805)
     out.append(panel(0,corner(y+h,-hi),corner(y+h,hi),corner(y,-lo),corner(y,lo)))
     y+=h+.85
    return out
   if m=='L':
    # Steep Mediterranean antennae. On the Arabian settee, the tack
    # extends down from the yard heel to give a deliberately cut-off luff.
    arab=name in ('dhow','sambuk')
    toe=(.323 if name=='dhow' else (.293 if j==0 else .255))*w
    toe+=.21 if j==2 else 0
    base=max(deck+2.16/p['metres']+1.15,7.26 if j==0 else 7.95)
    if name=='sambuk' and j==2:base=10.86
    if name=='xebec' and j==2:base=9.91
    if name in ('pinas','fluyt') and j==2:base=10.76
    heel=base+(2.7 if arab else .46)
    clew=max(base+.16,10.39 if name in ('fluyt','pinas','line') and j==2 else 8.26 if j else 6.92)
    if name=='line':
     # Leave clearance below the mizzen topsail.
     clew=10.60
    if name in ("frigate","light"):clew=9.55 if name=="light" else 9.2
    if name=="galleon":clew=12.36
    a=(x+toe,heel,.85)
    b=(x+toe-w,16.70 if name=="line" else 15.75 if name in ("frigate","light") else 17.95 if name=="galleon" else highest,.85)
    c=(x+toe-(1.03 if arab else .026),base,.85)
    d=(x+toe-w+.125,clew,.85)
    return [panel(1,a,b,c,d)]
   # Peak above the throat. The short top triangle gathers before
   # the gaff descends. Leech and boom retain their launch-side heel.
   base=max(deck+2.52/p['metres']+.71,7.05 if j==0 else 8.02)
   start=axis(base)-.795
   aft=start-w
   throat=highest-(highest-base)*(.37 if N else .24)
   peak=highest-(highest-base)*(.118 if N else .0)
   a=(axis(throat)-.80,throat,.08)
   b=(aft+.09*w,peak,.08)
   c=(start,base,.08)
   d=(aft,base+.16*w,.08)
   out=[panel(2,a,b,c,d)]
   if N:
    out.append(panel(2,(axis(highest)-.80,highest,.08),(axis(highest)-1.12,highest+.031,.08),
      (a[0],a[1]+.6,.08),(b[0]+.54,b[1]+.4,.08)))
   return out
  group=cut(m,rig['width'][j],rig['tiers'][j])
  while len(group)<3:group.append(None)
  # The long fore triangle sheets about its stay, independently of
  # the first gaff. There is no extra mast or extra point of sail.
  if m=='G' and not j:
   y=highest-.14
   toe=(22.7,level_at(p,18)+4.04,.12)
   aft=(x+2.08,max(7.34,deck+3.23),.12)
   head=(axis(y)+1.2,y,.12)
   group.append(panel(3,head,toe,aft,(aft[0]+.081,aft[1],aft[2])))
  else:group.append(None)
  if name=='brigantine' and not j:
   group+=cut('G',11.82,1)
  while len(group)<6:group.append(None)
  if name in ('line','frigate') or name in IBERIA:
   # Two independent stays, plus a square mizzen topsail over the lateen.
   # Slot four is reserved for the interchangeable course on the brigantine.
   if j==0:
    def headstay(high,tip,foot):
     a=(axis(high)+(5.09 if high<24 else 4.23),high,0.)
     return panel(3,a,(*tip,0.),(*foot,0.),(foot[0]+.095,foot[1],0.))
    group[3]=headstay(26.91,(29.13,12.18),(23.26,14.25))
    group[5]=headstay(23.74,(23.67,10.94),(16.62,10.16))
   if j==2:
    def crossarm(y,z):return (axis(y)+.844,y,z)
    group[1]=panel(0,crossarm(21.91,-3.32),crossarm(21.91,3.32),
                     crossarm(17.38,-4.56),crossarm(17.38,4.56))
   if name=="frigate":
    if j==0:
     group[3]=headstay(25.91,(29.13,11.18),(23.26,13.25))
     group[5]=headstay(22.74,(23.67,9.94),(16.62,9.16))
    if j==2:group[1]=panel(0,crossarm(20.5,-3.06),crossarm(20.5,3.06),crossarm(16.43,-4.11),crossarm(16.43,4.11))
   # The first six drops are mast furniture. The seventh belongs
   # exclusively to the end fittings, with its own pivot and tackle.
   group.append(None)
   heavy=name in ('line','galleon')
   if name in IBERIA and j==0:
    group[3]=headstay(25.01 if heavy else 23.61,(25.44,11.67 if heavy else 10.65),(19.47,11.84 if heavy else 11.0))
    group[5]=None
   if name in IBERIA and j==2:
    topY=23.23 if heavy else 20.86
    bottom=18.74 if heavy else 16.51
    group[1]=panel(0,crossarm(topY,-2.91),crossarm(topY,2.91),crossarm(bottom,-3.92),crossarm(bottom,3.92))
   if j<2:
    low=8.45 if heavy else 7.41
    fwd=x+2.31; aft=x-(5.08 if heavy else 4.74)
    if name=="light" and j==1:aft=x-3.92
    peak=group[0][0][1]-.38
    group[4]=panel(1,(fwd,low+.46,.86),(aft,peak,.86),
                      (fwd-.035,low,.86),(aft+.12,low+1.26,.86))
   else:
    low=9.85 if heavy else 8.1
    if name in IBERIA:low=11.45 if heavy else 10.41
    high=group[1][2][1]-.98
    def off(y,z):return (axis(y)+.9,y,z)
    group[4]=panel(0,off(high,-4.19),off(high,4.19),off(low,-4.58),off(low,4.58))
   if j>0:
    # Main and mizzen stays are independent of both headsails.
    high=rig['top'][j]-(5.85 if j==1 else 2.55)
    low=high-(8.81 if j==1 else 3.41)
    if name=="light" and j==2:low+=1.28
    a=(x+(4.41 if j==1 else 3.46),high,0);b=(x+(8.09 if j==1 else 6.21),low,0);c=(x+(4.49 if j==1 else 3.6),low+.56,0)
    group[3]=panel(3,a,b,c,(c[0]+.09,c[1],0))
   if j==0:
    y=10.41 if heavy else 9.41
    def sprit(y,z):return (26.65,y,z)
    group[6]=[(*sprit(y,-3.25),26.),(*sprit(y,3.25),y),
              (*sprit(y-3.98,-3.53),0.),(*sprit(y-3.98,3.53),0.)]
   if j==2 and heavy:
    group[6]=[(-21.13,18.98,.42,-20.91),(-26.55,15.97,.42,12.85),
              (-21.16,13.66,.42,0.),(-26.48,13.92,.42,1.)]
   if name in IBERIA and j==0:
    y=9.63 if heavy else 8.51
    group[6]=[(23.85,y,-3.05,23.2),(23.85,y,3.05,y),(23.85,y-3.45,-3.30,0.),(23.85,y-3.45,3.30,0.)]
  result.append(group)
 return result

def export():
 def v(q):return 'float4('+','.join('%.6f'%k for k in q)+')'
 rows=['// Generated from model/atlas_stations.py','constant AtlasPanel atlasCuts[][3][7]={']
 for slot,name in enumerate([*RIGS,*IBERIA],18):
  if name not in IBERIA:assert PLANS[name]['slot']==slot
  rows.append('{ // '+name)
  import sails34
  for group in (sails34.表(name) if name in sails34.名单 else sheets(name)):         # 换得出来的帆也在表里，见 sails34.py
   rows.append('{'+','.join('{'+','.join(v(t) for t in p)+'}' if p else '{}' for p in group)+'},')
  rows.append('},')
 for n in sorted(sails34.老,key=lambda n:sails34.老[n][0]):                      # 老船换得出来的帆，接在后面；原有的帆不走这张表，留空
  rows.append('{ // '+n)
  for group in sails34.表(n):rows.append('{'+','.join('{'+','.join(v(q) for q in p)+'}' if p else '{}' for p in group)+'},')
  rows.append('},')
 rows.append('};')
 (Path(__file__).resolve().parent/'atlas_spars.inc').write_text('\n'.join(rows)+'\n')
 import sails34
 rows=['// model/atlas_stations.py 写的。加了上帆、桅接高以后旗升到哪：原来的挂点 x、旗长、往 x 和 y 挪多少','constant float4 flagRise[][3]={']
 rows+=['{'+','.join(v(q) for q in (sails34.旗(n) if n in sails34.名单 else [(0,0,0,0)]*3))+'}, // '+n for n in [*RIGS,*IBERIA,*sorted(sails34.老,key=lambda n:sails34.老[n][0])]]
 (Path(__file__).resolve().parent/'flag_rise.inc').write_text('\n'.join([*rows,'};'])+'\n')
if __name__=='__main__':export()
