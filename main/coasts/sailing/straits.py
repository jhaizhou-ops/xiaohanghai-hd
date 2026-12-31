"""开峡：原版的船能进岸边格（原程序 0xbe800），我们只把纯海当海，窄海峡就断了。把 harbours/straits.tsv 点名的几格改成水，写成 assets/straits.bin。
world.bin 冻在资源包里，一个字节不动；程序映射海图时把这张小表盖上去（pilot.hpp 的 chart）。每条 8 字节：格号 u32、新的离岸远近 f16、原来的 f16，按格号排。
只加水不减水，所以谁离岸都只会更远：存档里的船、原来的泊位和航线都不会因此进岸里。"""
from pathlib import Path
import csv
import numpy as np
from scipy.ndimage import distance_transform_edt as edt
root=Path(__file__).resolve().parent
ROW=np.dtype([('cell','<u4'),('d','<f2'),('was','<f2')])
def world():return np.fromfile(root/'assets/world.bin','<f2').reshape(1250,2500,2)[:,:,0]
def cells():return {r['name']:[tuple(map(int,c.split(','))) for c in r['cells'].split()] for r in csv.DictReader((root/'harbours/straits.tsv').open(),delimiter='\t')}
def field(sea):                                            # 和 catalog.py 同一条算式
    distance=lambda x:edt(np.pad(x,((0,0),(96,96)),mode='wrap'))[:,96:-96]
    return np.clip(np.where(sea,distance(sea)-.5,.5-distance(~sea)),-64,64).astype('<f2')
def opened():                                              # 开过峡的离岸远近，给海图那边用
    d=world().copy();rows=np.fromfile(root/'assets/straits.bin',ROW);d.ravel()[rows['cell']]=rows['d'];return d
def main():
    old=world();sea=old>0;assert np.array_equal(field(sea),old),'海图和它自己的算式对不上'
    for name,at in cells().items():
        for x,y in at:assert not sea[y,x],(name,x,y,'本来就是水')
        for x,y in at:sea[y,x]=True
    new=field(sea);assert (new>=old).all()
    at=np.flatnonzero(new!=old);rows=np.empty(len(at),ROW);rows['cell']=at;rows['d']=new.ravel()[at];rows['was']=old.ravel()[at]
    out=root/'assets/straits.bin';tmp=out.with_suffix('.pending');rows.tofile(tmp);tmp.replace(out)
    print('开峡',len(cells()),'处，改成水',int(((rows['was']<0)&(rows['d']>0)).sum()),'格，离岸远近跟着变的共',len(rows),'格')
def canals():                                              # 花钱挖的运河（harbours/canals.tsv）：同样的表，各存一份 canal<奇观次序>.bin，挖通了程序才盖上；was 是开过峡、没挖时的
    base=opened()
    for r in csv.DictReader((root/'harbours/canals.tsv').open(),delimiter='\t'):
        sea=base>0;at=[tuple(map(int,c.split(','))) for c in r['cells'].split()]
        for x,y in at:assert not sea[y,x],(r['name'],x,y,'本来就是水');sea[y,x]=True
        new=field(sea);assert (new>=base).all();k=np.flatnonzero(new!=base);rows=np.empty(len(k),ROW);rows['cell']=k;rows['d']=new.ravel()[k];rows['was']=base.ravel()[k]
        out=root/f"assets/canal{r['wonder']}.bin";tmp=out.with_suffix('.pending');rows.tofile(tmp);tmp.replace(out);print(r['name'],len(at),'格，跟着变的',len(rows),'格')
if __name__=='__main__':main();canals()
