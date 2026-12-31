"""Clear stations on the new decks. Positions are loft units with sheer applied."""
from fleet_forms import PLANS
from math import pi
from atlas_stations import station
# Hand-placed openings (x, longitudinal and transverse half-span).
# Narrow gaps between the masts are kept free for braces and capstan bars.
HATCHES={
 24:[(-2,1.86,1.09),(9.04,1.25,.89)],
 25:[(-5.01,1.42,1.05),(4.25,1.70,1.12)],
 26:[(-5.17,1.79,.95),(4.80,1.54,.95)],
 0:[(-4.35,2.39,1.62),(7.68,1.94,1.37)],
 7:[(-5.07,1.18,.91),(4.17,1.98,1.13)],
 8:[(-4.52,1.31,1.07),(4.72,2.05,1.18)],
 9:[(-3.01,1.72,.97),(9.36,1.17,.86)],
 10:[(-4.22,1.60,1.29),(1.86,1.36,1.16)],
 11:[(-.02,1.52,1.05),(4.26,1.16,1.00)],
 12:[(-1.85,1.43,1.21),(3.64,1.42,1.01)],
 13:[(-.12,1.08,.97),(4.29,.93,.83)],
 14:[(-4.73,.98,.98),(5.10,1.20,.96)],
 15:[(-4.79,1.26,1.20),(4.82,1.22,1.13)],
 16:[(-5.08,1.64,1.12),(5.49,1.62,1.05)],
 17:[(-4.98,1.64,1.16),(5.39,1.82,1.19)],
 18:[(-5.67,1.93,1.19),(4.72,1.91,1.24)],
 19:[(-4.44,1.37,1.19),(4.69,1.87,1.34)]}
def rawdeck(p,x):
 a,b,c=p['breaks']
 return p['decks'][0 if x<a else 1 if x<b else 2 if x<c else 3]
def level_at(p,x):
 a,b,c,d=p['sheer']
 return rawdeck(p,x)+a*((x-b)/18)**2+c*max(0,-d-x)
def layout(name):
 p=PLANS[name];code=p['catalogue'];u=p['metres']
 ms=list(station(name)['x'])
 level=lambda x:level_at(p,x)
 helmx=-14.48 if code!=7 else -14.02
 man=helmx-.48/u
 lights=-16.62 if code!=7 else -15.49
 lampZ={24:1.15,25:1.33,26:1.19,0:1.56,7:.78,8:1.84,9:.83,10:1.34,11:.89,
        12:1.17,13:.88,14:1.17,15:2.23,16:.89,17:1.19,18:1.41,19:1.49}[code]
 if code==14:
  import json
  from pathlib import Path
  lampZ=json.loads(Path(__file__).with_name('frigate.outfit.json').read_text())['lampBeam']
 def seat(x,z,a=0):return (x,level(x),z,a)
 main=ms[min(1,len(ms)-1)]
 f,a=ms[0],main
 af=f-1.39 if len(ms)==1 else f-.94
 aa=f+1.40 if len(ms)==1 else a+.87
 if code==24:aa=a+1.73
 if code==13:aa=a-.81
 if code==7:af=f-.64
 forePos=12.85 if code not in (13,0,14) else 13.22
 foreZ=.98 if u>.81 else 1.11
 crew=[seat(man,0),seat(man+.49,1.12/u,-.54)]
 for s in (-1,1):
  crew.append(seat(af,s*1.54,-s*.67))
  crew.append(seat(aa,s*1.58,-s*2.28 if aa>a else -s*.72))
 crew += [seat(forePos,-foreZ),seat(forePos,foreZ)]
 return dict(helm=(helmx,level(helmx),0),watch=crew,masts=ms,haul=[f,a,f,a],
   lamps=(lights,level(lights)+1.38,lampZ),
   hatches=[(x,level(x),r,w) for x,r,w in HATCHES[code]])
