"""Geographical candidates. Real north at top, local metric frame before art direction."""
from pathlib import Path
from math import cos, radians, pi, tan, asinh
import numpy as np
from PIL import Image
import subprocess, concurrent.futures as cf, csv
from scipy.ndimage import map_coordinates
root=Path(__file__).parent
cache=root/'data'/'tiles'
cache.mkdir(exist_ok=True)
def places():
    with (root/'sites.csv').open() as f:
        res=[(r['name'],r['kind'],r['area'],float(r['lat']),float(r['lon'])) for r in csv.DictReader(f)]
    assert len(set(r[0] for r in res))==len(res)==121
    return res
def sample(args):
    name,tag,region,lat,lon=args
    z=11 if abs(lat)<55 else 10
    size=256*2**z
    px=40075016.686*cos(radians(lat))/size
    x=(lon+180)/360*size-.5
    y=(1-asinh(tan(radians(lat)))/pi)*size/2-.5
    a,b=int((x-5000/px)//256),int((y-5000/px)//256)
    m,n=int((x+5000/px)//256)+1,int((y+5000/px)//256)+1
    dem=np.zeros(((n-b)*256,(m-a)*256),'f')
    for i in range(a,m):
        for j in range(b,n):
            f=cache/f'{z}-{i}-{j}.png'
            if not f.exists():
                url=f'https://s3.amazonaws.com/elevation-tiles-prod/terrarium/{z}/{i}/{j}.png'
                tmp=f.with_suffix('.part')
                if subprocess.call(['curl','-fs','--retry','1','--max-time','17',url,'-o',tmp]):return name,None
                tmp.replace(f)
            rgba=np.asarray(Image.open(f)).astype('f')
            dem[(j-b)*256:(j-b+1)*256,(i-a)*256:(i-a+1)*256]=rgba[:,:,0]*256+rgba[:,:,1]+rgba[:,:,2]/256-32768
    v,u=np.mgrid[-5000:5000:121j,-5000:5000:121j]
    return name,map_coordinates(dem,[y-256*b+v/px,x-256*a+u/px],order=1,mode='nearest')
if __name__=='__main__':
    rows=places()
    with cf.ThreadPoolExecutor(5) as pool:
        allmaps={}
        for name,h in pool.map(sample,rows):
            if h is None: print(name,'missing',flush=True);continue
            allmaps[name]=h.astype('f2')
            if len(allmaps)%20==0:print('ready',len(allmaps),flush=True)
    print(len(rows),len(allmaps))
    np.savez_compressed(root/'elevation.npz',**allmaps)
    assert len(rows)==len(allmaps)
