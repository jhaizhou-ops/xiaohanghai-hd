"""Short chart links at blocked straits. Endpoints are existing water.
Keep other basins closed, including inland lakes."""
import csv
from pathlib import Path
import numpy as np
from scipy.ndimage import label
def linked(mask):
    sea=mask.copy()
    for row in csv.DictReader((Path(__file__).parent/'harbours/passages.tsv').open(),delimiter='\t'):
        pts=[tuple(map(int,v.split(','))) for v in row['points'].split()]
        for x,y in [pts[0],pts[-1]]:
            assert mask[y,x],(row['name'],x,y)
        n=sea.sum()
        for (x,y),(u,v) in zip(pts,pts[1:]):
            steps=abs(u-x)+abs(v-y)
            assert 0<steps<=5
            for i in range(steps+1):
                a=round(x+(u-x)*i/steps)
                b=round(y+(v-y)*i/steps)
                sea[b,a]=True
                if i:sea[b,prev]=True
                prev=a
        print(row['name'],int(sea.sum()-n),'added cells')
    labels,_=label(sea)
    return labels==np.bincount(labels.ravel())[1:].argmax()+1
