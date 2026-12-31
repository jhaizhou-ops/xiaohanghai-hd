"""Clip distant relief to a soft lowland envelope on a rendering-only chart.
Keep every existing navigation sample and every highland port unmodified.
"""
from pathlib import Path
import csv
import numpy as np
assets=Path(__file__).resolve().parents[1]/'assets'
water=np.fromfile(assets/'world.bin','<f2').reshape(1250,2500,2)[:,:,0]
land=water<0
old=np.zeros(land.shape,'f')
old[land]=np.fromfile(assets/'landforms.u8','u1')
new=old.copy()
points={line.split()[0]:tuple(map(int,line.split()[5:7])) for line in (assets/'ports.tsv').read_text().splitlines()}
Y,X=np.mgrid[-18:19,-18:19]
def smooth(x):
    t=np.clip(x,0.,1.)
    return t*t*(3-2*t)
for row in csv.DictReader((assets/'terrain.csv').open()):
    key=row['id']
    # Restrict the footprint to broad plains. Preserve islands, mountains
    # and relief behind neighbouring ports in the compressed chart.
    if key not in {'P00','P02','P03','P05','P06','P09','P10','P18','P25','P38','P45','P50','P51','P59','P82','P95'}:continue
    x,y=points[key]
    radius=np.hypot(X,Y)
    falloff=1.-smooth((radius-10.5)/6.5)
    cap=min(29.,6.+.46*float(row['p95_m']))
    if key=='P00':cap=29.
    for other,(xx,yy) in points.items():
        if other==key or abs(x-xx)>29 or abs(y-yy)>29:continue
        falloff*=smooth((np.hypot(X+x-xx,Y+y-yy)-4)/3.)
    loc=Y+y,(X+x)%2500
    h=old[loc]
    bound=cap*(.68+.32*np.tanh(h/max(1.,cap)))
    new[loc]=np.minimum(new[loc],h-falloff*np.maximum(0.,h-bound))
out=assets/'district-relief.u8'
tmp=out.with_suffix('.pending')
np.rint(new[land]).astype('u1').tofile(tmp)
tmp.replace(out)
