"""Read P55 roof calls in a disposable build, checking the published geometry."""
from base import *
from collections import Counter
from random import Random
import runpy,tempfile,contextlib,io
import numpy as np
k='P55'
sys.path.insert(0,str(SRC/k))
import dwellings
count=Counter()
original=dwellings.make
def audit(m,a,z,w,d,r,dep):
    origin=m.roof
    records=[]
    def capture(*args,**kw):
        rgb=args[7]
        records.append('red' if rgb[0]/rgb[1]>1.4 else 'grey')
        return origin(*args,**kw)
    m.roof=capture
    try:original(m,a,z,w,d,r,dep)
    finally:m.roof=origin
    assert len(set(records))==1
    group='shop' if dep<14 else 'court' if len(records)>1 else 'small'
    count[group+'_'+records[0]]+=1;count['all_'+records[0]]+=1
    count['ranges_'+records[0]]+=len(records)
dwellings.make=audit
with tempfile.TemporaryDirectory(dir=OUT/k) as temp:
    sys.argv=['bake.py',k,temp]
    with contextlib.redirect_stdout(io.StringIO()):runpy.run_path(str(KIT/'bake.py'),run_name='__main__')
    assert hashes(Path(temp))==hashes(OUT/k/'port')
print('matched built assets, base colour only, excluding landmarks and lit pixel coverage')
print(json.dumps(dict(count),indent=2))
