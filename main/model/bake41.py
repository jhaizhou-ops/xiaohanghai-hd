"""Build independent mesh pairs and occlusion volumes in bounded parallel batches."""
from pathlib import Path
import os,sys,subprocess as sp
from concurrent.futures import ThreadPoolExecutor
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root))
from atlas41 import NEW
os.chdir(root.parent)
def bake(key):
 assert key in NEW
 with open('qa/'+key+'.txt','w') as output:
  for file in ('caravel','ambient'):
   sp.run([sys.executable,'-IB','model/'+file+'.py',key],stdout=output,check=True,env=dict(os.environ,OPENBLAS_NUM_THREADS='1',VECLIB_MAXIMUM_THREADS='1'))
 print(key, 'baked',flush=True)
if __name__=='__main__':
 with ThreadPoolExecutor(max_workers=4) as pool:list(pool.map(bake,sys.argv[1:] or NEW))
