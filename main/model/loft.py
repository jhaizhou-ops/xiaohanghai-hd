"""One loft for hull geometry, attachments, plating and runtime immersion.

u is a station on the original 35-unit design baseline, h is height above
the nominal waterplane before the sheer is introduced. Neither is a world
coordinate. Only the returned xyz is used for collision and rig mounting.
"""
from functools import lru_cache
from pathlib import Path
from math import sqrt
import json
import numpy as np
from scipy.interpolate import PchipInterpolator as Pchip, interp1d

ROOT=Path(__file__).resolve().parent
FORMS=json.loads((ROOT/'forms.json').read_text())

def smooth(t):
 t=min(1.,max(0.,t))
 return t*t*(3.-2.*t)

class Form:
 def __init__(self,key):
  s=FORMS[key]
  self.key=key
  self.slot=s['slot']
  self.deck=s['deck']
  self.heel_y=s['keel']
  self.post=s['stern_x']
  self.rake=s['rake']
  self.head_y=(17+self.post)/self.rake
  self.sheer_params=s['sheer']
  self.stations=s['stations']
  section=np.array(s['sections'])
  self.levels=section[:,0].tolist()
  self.water=section[:,1:]
  self.profile=np.array(s['stem'])
  assert self.stations[0]==-17 and self.stations[-1]==18 and self.rake>0
  assert section.shape[1]==1+len(self.stations) and np.all(self.water>0)
  assert self.heel_y==self.levels[0]==self.profile[0,0] and 0 in self.levels
  assert self.deck==self.levels[-1] and self.profile[-1,1]==18
  assert np.all(np.diff(self.profile[:,1])>0)
  self.stem_curve=Pchip(np.sqrt(self.profile[:,0]-self.heel_y),self.profile[:,1])
  # Planks meet along a hard chine on wasen. Keep each station's
  # vertical runs straight, and still fair the longitudinal waterlines.
  self.section_curve=(interp1d(self.levels,self.water,axis=0,assume_sorted=True)
                      if s.get('chines') else Pchip(self.levels,self.water,axis=0))
 def sheer(self,u):
  a,b,c,d=self.sheer_params
  return a*((u-b)/18)**2+c*max(0,-d-u)
 def stern(self,y):
  return max(-17.,self.post-self.rake*y)
 @lru_cache(maxsize=4096)
 def stem(self,y):
  if y>=self.profile[-1,0]:return 18.
  return float(self.stem_curve(sqrt(max(0.,y-self.heel_y))))
 @lru_cache(maxsize=512)
 def waterline(self,h):
  return Pchip(self.stations,self.section_curve(min(self.deck,max(h,self.heel_y))))
 def height(self,u,h):
  return h+self.sheer(u)*smooth(h/self.deck)
 def x(self,u,y):
  # Fair the ends into a straight central keel with no change in slope
  # where they join it. Keep all the topside equipment above the loft fixed.
  if u< -6:return u+(17+self.stern(y))*smooth((-u-6)/11)
  if u>2:return u+(self.stem(y)-18)*smooth((u-2)/16)
  return u
 def side(self,u,h,sign,offset=0):
  y=self.height(u,h)
  z=float(self.waterline(h)(u))
  if h>self.deck:z*=max(.8,1.-(h-self.deck)*.027)
  return (self.x(u,y),y,sign*(z+offset))
 def grid(self,far=False):
  # Same knot lines on both meshes, plus refined panels close to the eye.
  xs=sorted(set(self.stations+list(range(-17,19,2 if far else 1))+[-12.5,-8,10.7]))
  if not far:xs+= [x*.5 for x in range(-33,36,2) if abs(x)>20]
  levels={h for h in self.levels+[0.,.12,1.57,2.18] if h<=self.deck}
  for a,b in zip(self.levels,self.levels[1:]):
   n=int(np.ceil((b-a)/(.78 if far and a>=-2.0 else .32)))
   levels.update(a+(b-a)*i/n for i in range(1,n))
  # Resolve the horizontal tangent at the forefoot, including on far LOD.
  for i in [0.006,0.025,0.075]:levels.add(self.heel_y+i)
  return sorted(set(xs)),sorted(levels)
 def stem_heights(self):
  return [self.height(18,h) for h in self.grid()[1]]
 def shell(self,quad,far=False):
  xs,hs=self.grid(far)
  rows=[[[self.side(u,h,s) for u in xs]for s in (-1,1)]for h in hs]
  for i,(lo,hi) in enumerate(zip(rows,rows[1:])):
   for j in range(len(xs)-1):
    for k in range(2):
     v=(lo[k][j],lo[k][j+1],hi[k][j+1],hi[k][j])
     quad(v if k else v[::-1],hs[i],i,'side')
   for j in [0,-1]:
    v=(lo[0][j],lo[1][j],hi[1][j],hi[0][j])
    quad(v if j==0 else v[::-1],hs[i],i,'end')
  for layer,tag in [(rows[0],'sole'),(rows[-1],'deck')]:
   for j in range(len(xs)-1):
    v=(layer[0][j],layer[0][j+1],layer[1][j+1],layer[1][j])
    quad(v if tag=='sole' else v[::-1],self.deck if tag=='deck' else self.heel_y,0,tag)

def slice_mesh(points,y):
 a=points.reshape(-1,3,3).reshape(-1,3)
 b=np.roll(points.reshape(-1,3,3),-1,axis=1).reshape(-1,3)
 ok=(np.minimum(a[:,1],b[:,1])<=y)&(np.maximum(a[:,1],b[:,1])>y)
 a,b=a[ok],b[ok]
 pts=a+(b-a)*((y-a[:,1])/(b[:,1]-a[:,1]))[:,None]
 pts=pts[pts[:,2]>0]
 pts=pts[np.argsort(pts[:,0])]
 # A transverse cap may cross the cut along its internal diagonal.
 # Only the outboard edge belongs in the external waterline.
 ix=np.r_[0,1+np.flatnonzero(np.diff(pts[:,0])>1.e-7)]
 return np.column_stack((pts[ix,0],np.maximum.reduceat(pts[:,2],ix)))

def tables(form):
 faces=[]
 def emit(q,*args):
  faces.extend([q[i] for i in (0,1,2,2,3,0)])
 form.shell(emit)
 # Trim at the deck for very high waves. The array is in physical x/y.
 rows=[]
 for h in np.arange(-4,5.01,.25):
  y=min(form.deck-.001,max(form.heel_y+.0005,h))
  wz=slice_mesh(np.asarray(faces),y)
  assert np.all(np.diff(wz[:,0])>=0)
  xs=np.linspace(wz[0,0],wz[-1,0],97)
  rows.append([wz[0,0],wz[-1,0],*np.interp(xs,wz[:,0],wz[:,1])])
 return np.asarray(rows)

def export():
 forms=sorted((Form(k) for k in FORMS),key=lambda f:f.slot)
 assert [f.slot for f in forms]==list(range(len(forms)))
 def nums(data):return ','.join('%.6ff'%v for v in data)
 with (ROOT/'sections.inc').open('w') as out:
  print('// Generated by model/loft.py. Rows contain stern, stem and 97 half-breadths.',file=out)
  print('constant float shellRows[][37][99]={',file=out)
  made=[tables(f) for f in forms]
  for f,mesh in zip(forms,made):
   print('{',file=out)
   for row in mesh:print('{'+nums(row)+'},',file=out)
   print('},',file=out)
   print(f.key,'water ends',mesh[16,:2],'keel',mesh[0,:2])
  print('};',file=out)
  # 多数着色器只查水线那一行，或只查船头船尾在哪：单给两张小的。整张表五十万字节，谁提到它，谁就在自己的机器码里背一整份
  print('constant float waterRows[][99]={',file=out)
  for m in made:print('{'+nums(m[16])+'},',file=out)
  print('};',file=out)
  print('constant float2 rowEnds[][37]={',file=out)
  for m in made:print('{'+','.join('float2('+nums(row[:2])+')' for row in m)+'},',file=out)
  print('};',file=out)
  print('constant float deckRows[][99]={',file=out)
  for f in forms:
   xs=np.linspace(-17,18,97)
   print('{'+nums([-17.,18.]+[f.side(x,f.deck,1)[2] for x in xs])+'},',file=out)
  print('};',file=out)
  print('constant float2 postLine[]={' + ','.join('float2('+nums((f.post,f.rake))+')' for f in forms)+'};',file=out)
 with (ROOT/'waterline.h').open('w') as out:
  print('// Generated by model/loft.py, stern positions at rest.\nstatic constexpr float sternWaterX[]={' +nums([f.post for f in forms])+'};',file=out)

if __name__=='__main__':export()
