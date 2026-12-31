"""Same-port A/B with matched simulation inputs; old and new never draw concurrently."""
from base import *
import fast,bench, numpy as np
from PIL import Image
def study(p,candidate='fast'):
    k=p['id']
    folders=[]
    for src in (engine(),fast.build(candidate)):
        dest=OUT/'perf'/k/src.name
        dest.mkdir(parents=True,exist_ok=True)
        for name,t in [('port',OUT/k/'port'),('shore',REF/'shore'),('model',REF/'model'),('bin',src/'bin')]:link(dest/name,t)
        folders.append(dest)
    return folders
def diff(p,q,homes):
    q.mkdir(parents=True,exist_ok=True)
    extra=[(-65,17.4,1,'斜照',228,3),(30,14.25,3,'闪电',0,2.34),(50,13.3,1,'变光',228,3),(20,13.3,1,'变光2',228,3.017)]
    for x,h,sea,name,dy,t in [(*r,228 if j==6 else 0,3) for j,r in enumerate(p['shots'])]+extra:
        frames=[]
        for root in homes:
            raw=sp.check_output(['bin/ocean','raw','1','3840','1','60',str(t)],cwd=root,env=env(p,CHART_X=x,HOUR=h,SEA=sea,DAY_CYCLE=dy),stderr=sp.DEVNULL)
            frames.append(np.frombuffer(raw,'u1').reshape(2160,3840,4)[:,:,:3])
        delta=abs(frames[1].astype('i2')-frames[0]).mean(2)
        print(name,'MAE / p99 / max / pixels >8',round(delta.mean(),5),np.percentile(delta,99),round(delta.max(),1),int((delta>8).sum()),flush=True)
        if name in ('东埠','变光','风暴','斜照','闪电'):
            Image.fromarray(frames[1][:,:,::-1]).resize((1280,720),Image.Resampling.LANCZOS).save(q/(name+'.png'))
def compare(p,tag="final",mode="full"):
    q=QA/p['id']/'perf'/tag
    homes=study(p)
    if mode=='diff':diff(p,q,homes)
    else:return bench.measure(p,q,homes,mode=='quick')
if __name__=='__main__':
    compare(project(sys.argv[3] if len(sys.argv)>3 else 'P55'),sys.argv[1],sys.argv[2])
