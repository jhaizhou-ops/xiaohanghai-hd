"""Slots 18–34. Reproducible design lofts in the project's 35-unit frame.
HD equipment counts by name, catalogue number is a project identifier only.
Hull dimensions, working deck limits, curvature and room arrangement are design estimates.
"""
from pathlib import Path
import json
ROOT=Path(__file__).resolve().parent
# catalogue, m/unit, moulded deck, keel, aft/fore steps, quarter and fore height,
# sheer coefficient/centre/after-lift/break, stern at rest/rake, S C B M
FLEET={
'dhow':        (24,.73,2.58,-2.54,-9.8,11.5,4.66,2.58,[1.04,1.5,.24,12],-15.42,.40,'1200'),
'sambuk':      (25,.95,3.13,-2.95,-9.2,11.6,5.18,3.13,[1.34,1.4,.27,12],-15.66,.36,'2311'),
'xebec':       (26,1.19,3.29,-2.85,-10.5,11.8,4.96,3.88,[.74,1.7,.19,12],-15.05,.52,'3422'),
'cog':         (0,.68,3.56,-2.64,-11.7,12.4,5.90,3.56,[.80,.2,.105,12],-16.25,.186,'1200'),
'fluyt':       (7,1.00,4.35,-3.53,-8.8,11.,6.45,4.92,[1.03,1.4,.18,12],-16.18,.23,'3400'),
'pinas':       (8,1.23,4.13,-3.75,-8.1,11.3,6.02,5.49,[.97,.9,.214,12],-15.56,.369,'4421'),
'sloop':       (9,.72,2.39,-2.86,-10.6,11.9,2.78,2.39,[.60,1.1,.091,12],-15.63,.487,'1200'),
'ketch':       (10,.88,3.39,-3.08,-9.8,11.2,4.08,3.39,[.72,.7,.125,12],-15.97,.34,'3400'),
'brigantine':  (11,.935,3.18,-3.04,-10.3,10.6,4.14,3.18,[.665,1.8,.123,12],-15.64,.417,'3400'),
'brig':        (12,.97,3.43,-3.21,-10.,10.4,4.28,3.86,[.61,.4,.117,12],-15.77,.37,'3400'),
'corvette':    (13,.815,2.67,-3.00,-11.,12.3,2.67,2.98,[.524,.5,.052,12],-16.03,.35,'1110'),
'frigate':     (14,1.17,3.41,-3.63,-10.3,12.2,4.51,4.08,[.483,.7,.108,12],-16.04,.311,'3121'),
'line':        (15,1.55,4.68,-4.21,-8.4,10.8,6.22,5.91,[.62,.5,.092,12],-15.90,.317,'4232'),
'schooner':    (16,1.245,3.42,-3.17,-10.7,11.6,4.15,3.42,[.524,.8,.105,13],-15.38,.465,'4520'),
'barquentine': (17,1.285,3.61,-3.35,-10.4,11.4,4.60,3.91,[.512,.5,.118,12],-15.54,.442,'4520'),
'barque':      (18,1.32,3.94,-3.58,-11.4,11.8,5.50,4.66,[.566,1.1,.133,12],-15.92,.345,'4520'),
'ship':        (19,1.375,4.04,-3.73,-9.3,11.3,5.27,4.99,[.614,.4,.115,12],-15.78,.392,'4520')}
NAMES=json.loads((ROOT/'complements.json').read_text())
def plan(key,slot,p):
 code,u,d,k,x0,x1,a,b,sheer,post,rake,rooms=p
 S,C,B,M=map(int,rooms)
 assert NAMES[code]['marines']==M
 q=round(d-2,3)
 if code in (24,0,9,13):
  bot=max(.14,round(d-2.66,2)); rows=[[bot,d,-12,12,'ACNSCA' if not B else 'ABNSCA']]
  banks=[1,4]
 elif code==15:
  rows=[[-1.32,.44,-12,12,'SCSACS'],[.44,2.55,-12,12,'NBADBA'],[2.55,d,-12,12,'SBMMXA']]
  banks=[7,10,13,16]
 else:
  labels=['N','X','X','A','X','X','D']
  banks=[1,5,2,4]
  for i in banks[:B]:labels[i]='B'
  low=['A']*7
  for i in [3,1,5,2,4][:C]:low[i]='C'
  more='S'*S+'M'*M
  for dest,idx in [(low,i) for i in [0,6,3,2,4,1,5]]+[(labels,i) for i in banks[B:]]:
   if dest[idx] in 'AX' and more:dest[idx],more=more[0],more[1:]
  assert not more,key
  q=round(max(.19,d-max(2.,1.85/u)),3)
  rows=[[round(q-max(1.89,1.76/u),3),q,-11.6,11.6,''.join(low)],[q,d,-12.6,12.6,''.join(labels)]]
  banks=[i+7 for i in banks]
 if (a-d)*u>1.36:rows.append([d,a,-15,x0,'HDV'])
 coords=[];labels='';access=[]
 for lo,hi,l,r,types in rows:
  for i,t in enumerate(types):
   x=round(r-(i+.5)*(r-l)/len(types),4)
   coords.append([x,round(lo+1.07,4)])
   if t=='C':access.append(x)
  labels+=types
 assert all(labels.count(t)==n for t,n in zip('SCBM',(S,C,B,M))),(key,labels)
 return dict(catalogue=code,name=NAMES[code]['name'],metres=u,reference=0 if len(banks)==2 else 2 if code==15 else 1,
  supplies=S,trade=C,batteries=B,marines=M,extra=labels.count('X'),tiers=rows,access=access,slot=slot,
  deck=d,keel=k,stern_x=post,rake=rake,sheer=sheer,breaks=[-13.6,x0,x1],decks=[a,a,d,b],banks=banks,guns=[coords[i]for i in banks])
PLANS={n:plan(n,i,r)for i,(n,r)in enumerate(FLEET.items(),18)}

# Half breadths measured at the following original baseline stations.
# Design plane and weather deck are independent curves. The prow and stern
# at each water level are moved longitudinally by loft.Form.x.
FRAMES=[-17,-16,-14,-11,-7,-3,0,2,6,9,12,14,16,17,18]
# (keel end, water end, entry ease, stem rake shaping), keel strip, bilge
# fullness, narrowing of immersed run/entrance, waterline and deck profiles.
LINES={
'dhow':((9.86,14.85,.72,.82),.094,1.91,.55,.69,
 [.17,.59,1.72,2.85,3.79,4.04,4.01,3.86,3.39,2.74,1.83,1.04,.42,.236,.105],
 [1.98,2.34,2.95,3.64,4.08,4.25,4.19,4.07,3.69,3.13,2.31,1.52,.65,.30,.102]),
'sambuk':((10.41,15.04,.61,.74),.107,2.21,.39,.81,
 [.24,.83,2.14,3.28,3.94,4.17,4.12,4.01,3.55,2.82,1.93,1.17,.58,.304,.113],
 [2.46,2.71,3.26,3.85,4.10,4.26,4.23,4.13,3.71,3.15,2.34,1.58,.73,.351,.111]),
'xebec':((10.9,15.32,.55,.91),.097,1.99,.81,.55,
 [.137,.393,1.24,2.31,3.06,3.33,3.41,3.38,3.01,2.54,1.77,1.13,.522,.292,.098],
 [1.46,1.80,2.43,3.03,3.36,3.51,3.53,3.50,3.22,2.79,2.01,1.31,.67,.343,.098]),
'cog':((11.41,15.63,.84,1.07),.125,2.31,.27,.34,
 [.24,1.14,2.57,3.77,4.62,4.98,5.08,5.06,4.85,4.34,3.50,2.56,1.28,.68,.151],
 [1.49,2.19,3.23,4.12,4.86,5.21,5.30,5.29,5.06,4.59,3.81,2.86,1.55,.85,.156]),
'fluyt':((11.89,16.35,.48,1.25),.125,3.48,.21,.26,
 [.48,1.86,3.42,4.29,4.95,5.16,5.18,5.15,4.94,4.54,3.85,3.02,1.91,1.11,.191],
 [.58,1.94,2.72,3.08,3.32,3.42,3.44,3.42,3.32,3.15,2.83,2.36,1.56,.947,.164]),
'pinas':((10.95,15.99,.51,1.15),.113,2.80,.51,.40,
 [.27,.96,2.37,3.70,4.45,4.75,4.83,4.82,4.58,4.16,3.30,2.51,1.40,.78,.184],
 [2.84,3.05,3.53,3.89,4.21,4.41,4.44,4.42,4.23,3.85,3.12,2.41,1.39,.779,.142]),
'sloop':((10.51,15.07,.56,.93),.107,1.82,.71,.65,
 [.181,.50,1.36,2.39,3.23,3.58,3.65,3.62,3.24,2.66,1.88,1.19,.602,.32,.116],
 [1.67,1.97,2.58,3.20,3.59,3.77,3.80,3.76,3.44,2.96,2.18,1.47,.77,.39,.104]),
'ketch':((11.83,16.04,.65,1.13),.120,2.82,.37,.41,
 [.32,1.01,2.33,3.48,4.21,4.47,4.53,4.49,4.24,3.77,2.99,2.21,1.31,.76,.138],
 [2.73,2.97,3.48,3.94,4.19,4.33,4.36,4.34,4.11,3.68,2.97,2.28,1.35,.79,.132]),
'brigantine':((10.43,15.46,.61,.91),.107,2.32,.64,.75,
 [.212,.591,1.729,2.83,3.68,3.96,4.01,3.98,3.59,2.99,2.13,1.33,.654,.358,.114],
 [2.28,2.56,3.01,3.55,3.91,4.03,4.04,4.01,3.73,3.18,2.35,1.61,.81,.46,.110]),
'brig':((11.35,16.11,.47,1.09),.114,2.52,.57,.42,
 [.267,.76,1.90,3.14,3.84,4.15,4.18,4.17,3.93,3.46,2.66,1.90,1.02,.538,.138],
 [2.08,2.41,3.04,3.56,3.89,4.03,4.05,4.04,3.87,3.41,2.72,2.06,1.19,.644,.13]),
'corvette':((11.63,16.42,.51,.99),.102,2.09,.75,.70,
 [.151,.45,1.37,2.47,3.13,3.45,3.53,3.52,3.30,2.89,2.18,1.50,.747,.409,.115],
 [1.71,1.99,2.52,3.09,3.43,3.56,3.57,3.56,3.47,3.10,2.38,1.69,.889,.493,.107]),
'frigate':((11.98,16.52,.49,1.06),.119,2.24,.76,.50,
 [.23,.61,1.44,2.64,3.42,3.73,3.83,3.86,3.73,3.33,2.573,1.845,1.02,.545,.13],
 [2.00,2.37,2.89,3.34,3.63,3.74,3.77,3.76,3.67,3.32,2.66,1.97,1.12,.61,.12]),
'line':((11.19,16.14,.45,1.18),.14,2.78,.56,.32,
 [.36,1.03,2.43,3.70,4.41,4.70,4.80,4.84,4.73,4.44,3.72,2.92,1.79,1.04,.171],
 [2.72,2.98,3.37,3.68,3.94,4.06,4.09,4.10,4.01,3.72,3.06,2.28,1.30,.72,.154]),
'schooner':((11.09,15.29,.57,.86),.106,2.14,.63,.87,
 [.161,.522,1.436,2.54,3.24,3.56,3.63,3.62,3.31,2.87,2.07,1.345,.62,.31,.097],
 [1.91,2.18,2.78,3.27,3.58,3.71,3.73,3.72,3.50,3.06,2.29,1.55,.758,.394,.107]),
'barquentine':((11.33,15.61,.54,.91),.108,2.31,.72,.64,
 [.17,.538,1.54,2.72,3.50,3.78,3.84,3.82,3.58,3.14,2.35,1.55,.745,.404,.108],
 [2.16,2.44,2.97,3.49,3.78,3.88,3.90,3.89,3.72,3.31,2.51,1.73,.89,.48,.113]),
'barque':((11.71,16.05,.51,1.11),.12,2.70,.51,.47,
 [.26,.764,1.995,3.15,3.87,4.08,4.14,4.12,3.96,3.61,2.93,2.11,1.208,.723,.133],
 [2.58,2.79,3.19,3.65,3.91,4.04,4.08,4.07,3.92,3.59,2.99,2.23,1.284,.754,.126]),
'ship':((11.57,15.81,.48,.96),.127,2.52,.52,.66,
 [.286,.769,1.90,3.18,3.95,4.20,4.27,4.28,4.13,3.79,3.08,2.21,1.178,.655,.149],
 [2.45,2.68,3.18,3.71,4.04,4.17,4.21,4.23,4.07,3.73,3.07,2.29,1.25,.693,.137]),
}

def loft(name,p):
 (toe,nose,ease,rise),keel,bilge,run,entry,water,deck=LINES[name]
 draft=-p['keel'];d=p['deck'];a,b,c,t=p['sheer']
 stem=[];sections=[]
 for h in [0,.05,.155,.32,.57,.81,1.]:
  row=[]; y=round(draft*(h-1),5)
  ratio=h if name=='cog' else .68*h**ease+.32*(1-(1-h)**1.67)
  stem.append([y,round(toe+(nose-toe)*ratio,6)])
  for x,w in zip(FRAMES,water):
   end=(max(-x,0)/17)**2*run+(max(x,0)/18)**2*entry
   if name=='cog':
    # Broad garboard with an abrupt turn of bilge, narrowing at both ends.
    plate=.62*max(0,1-(abs(x)/17.)**2)
    v=plate+(1-plate)*(.68*h+.32*min(h/.48,1))
   else:
    # Rounded bilge. Gradually raise the afterbody and refine the forefoot.
    v=(1-(1-h)**bilge)**(.69+end*1.35)
   row.append(round(keel+(w-keel)*v,6))
  sections.append([y]+row)
 head=d+a*((18-b)/18)**2
 for h in (.22,.48,.74,1.):
  row=[]
  for x,w,z in zip(FRAMES,water,deck):
   ratio=h**(1.42 if name=='fluyt' else 1.22 if x<-11 else .96)
   if name=='line':
    # Shoulders below the upper ports, followed by a tucked-in weather deck.
    ratio=h**1.68 if z<w else h**1.25
   row.append(round(w+(z-w)*ratio,6))
  sections.append([round(d*h,5)]+row)
  stem.append([round(head*h,6),round(nose+(18-nose)*h**rise,6)])
 # Refine only the curved stem and post. Keep the authoring surface
 # intact and give both LODs common knots where the profile bends.
 import numpy as np
 from scipy.interpolate import PchipInterpolator as Pchip
 table=np.array(sections);knots=set(table[:,0].tolist())
 postY=(17+p['stern_x'])/p['rake']
 after=a*((-17-b)/18)**2+c*(17-t)
 if postY<d+after:
  lo,hi=0.,d
  for _ in range(30):
   y=(lo+hi)*.5
   if y+after*(y/d)**2*(3-2*y/d)<postY:lo=y
   else:hi=y
  if min(abs(lo-h) for h in knots|{.12,1.57,2.18})>.007:knots.add(round(lo,6))
 if name!='cog':curve=Pchip(table[:,0],table[:,1:])
 else:
  from scipy.interpolate import interp1d
  curve=interp1d(table[:,0],table[:,1:],axis=0)
 # Additional knots go only into wide spans, so there are no slivers.
 xs=sorted(knots)
 for lo,hi in zip(xs,xs[1:]):
  if hi< -2:continue
  if (lo<0 or name in ('dhow','fluyt','barquentine')) and hi-lo>.39:
   knots.update(round(float(v),6) for v in np.linspace(lo,hi,int(np.ceil((hi-lo)/.39))+1)[1:-1])
 sections=[[k,*np.round(curve(k),7).tolist()]for k in sorted(knots)]
 rec={k:p[k] for k in ('slot','deck','keel','stern_x','rake','sheer')}
 if name=='cog':rec['chines']=True
 rec.update(meshes=[name,name+'_far'],stem=stem,stations=FRAMES,sections=sections)
 return rec

def export():
 assert set(PLANS)==set(LINES)
 for name,p in PLANS.items():
  f=loft(name,p)
  for kind,data in (('form',f),('plan',p)):
   out=ROOT/(name+'.'+kind+'.json')
   out.write_text('{\n '+',\n '.join(json.dumps(k)+': '+json.dumps(v,ensure_ascii=False) for k,v in data.items())+'\n}\n')
if __name__=='__main__':export()
