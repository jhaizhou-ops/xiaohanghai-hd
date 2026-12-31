"""Prove that moving the frozen Lisbon bundle to the shared runtime leaves the view intact."""
from base import *
import numpy as np
from PIL import Image
check()
d=runtime('P11')
for name,x,h in [('p20',20,14.25),('p-65',-65,14.25),('gold',50,17.56)]:
 orig=np.array(Image.open(REF/f'qa/current/{name}.png').convert('RGB'))
 def frame(home):
    a=sp.check_output(['bin/ocean','raw','1','1280','1','60','3'],env=env({},CHART_X=x,HOUR=h),cwd=home,stderr=sp.DEVNULL)
    return np.frombuffer(a,'u1').reshape(720,1280,4)[:,:,2::-1]
 frozen=frame(REF);new=frame(d)
 delta=np.abs(frozen.astype('i2')-new)
 print(name,'runtime delta max',delta.max(),'mean',delta.mean(),'vs accepted PNG',abs(new.astype('i2')-orig).max())
 assert np.array_equal(new,frozen) and np.array_equal(orig,new)
