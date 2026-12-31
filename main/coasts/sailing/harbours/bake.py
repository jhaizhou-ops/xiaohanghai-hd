from pathlib import Path
import json,sys,runpy
work=Path(__file__).resolve().parent
sys.path.insert(0,str(work.parents[1]/'kit'))
import base
base.SRC=work
k=sys.argv[1];target=Path(sys.argv[2]).resolve() if len(sys.argv)>2 else work.parent/'assets/ports'/k
target.mkdir(parents=True,exist_ok=True)
from base import sites
s=sites()[k]
cfg=dict(id=k,name=s['name'],seed=1700+int(k[1:]),quayHeight=1.81,ground=[.364,.372,.196],geo=dict(lat=float(s['lat']),lon=float(s['lon']),heading=180 if k=='P12' else 64,anchorZ=156,metresX=6.,metresZ=6.,distanceStretch=1.3,vertical=.154),shore=[[-700,228],[-265,179],[-161,165],[-89,159],[-45,157],[0,155],[60,160],[140,151],[242,173],[700,227]],stairs=[-102,-31,23,122],piers=[[-146,9,3.8],[-88,7,3.1],[-5,10,4.12],[57,9,3.76],[101,8,4.1]],berths=[[x,15+i%3*1.5,5.2+i%4*.78,-.3+i%5*.149] for i,x in enumerate([-176,-138,-106,-67,-43,-17,7,29,58,82,117,144,168])])
base.write(work/k/'port.json',cfg)
sys.path.insert(0,str(work))
sys.argv=['bake.py',k,str(target)]
runpy.run_path(str(base.KIT/'bake.py'),run_name='__main__')
