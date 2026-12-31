"""Bake an elevation envelope for the renderer, never write navigation fields."""
from pathlib import Path
import numpy as np
from scipy.ndimage import label, find_objects
root=Path(__file__).resolve().parent
data=np.fromfile(root/'assets/world.bin','<f2').reshape(1250,2500,2).astype('f')
gap,base=data.transpose(2,0,1)
labels,n=label(gap<0)
heights=base.copy()
counts={'open':0,'high':0,'low':0,'ridge':0}
# Broad regional variation in the compressed chart. Connected components
# describe land masses in the game, not a count of real-world islands.
for i,box in enumerate(find_objects(labels),1):
    mask=labels[box]==i
    area=mask.sum()
    if area>6000:
        counts['open']+=1
        continue
    y,x=np.where(mask)
    u=x.mean()+box[1].start;v=y.mean()+box[0].start
    atlantic=(1010<u<1170 and 302<v<491)
    north=v<264 or v>923
    tropical=(v>445 and v<820) and (u<986 or u>1850)
    volcanic=atlantic or (99<u<200 and 445<v<500) or (1940<u<2160 and 517<v<731)
    low=tropical and not volcanic and area<200
    kind='high' if volcanic else 'low' if low else 'ridge'
    counts[kind]+=1
    inland=-gap[box][mask]
    # Broad connected ridges tie the headlands together. Smaller islands
    # have one off-centre summit and an eroded shoulder, not flat plateaux.
    rng=np.random.default_rng(int(19*u+v*423))
    tilt=rng.uniform(-.79,.79)
    scale=np.sqrt(area)
    X=(x-x.mean())/scale;Y=(y-y.mean())/scale
    spine=np.exp(-((Y-X*tilt-.08*np.sin(5.7*X))/.26)**2)
    dome=np.exp(-((X-.12)**2*4.7+(Y+.06)**2*5.6))
    saddle=np.clip((inland-.42)/1.46,0,1)
    pattern=.23+.29*spine+.56*dome+.29*saddle
    strength=(52 if volcanic else 13 if low else 31 if north else 25)*rng.uniform(.86,1.11)
    heights[box][mask]=np.clip(.44*base[box][mask]+strength*pattern,6,78)
# Keep the core old ports undisturbed, introduce longer mainland spurs.
Y,X=np.ogrid[:1250,:2500]
spurs=(np.sin(X*.277+Y*.163)+.76*np.sin(Y*.393-X*.121)+.56*np.sin(Y*.68+X*.32))
highlands=np.clip((heights-base)*.046,0,1)
rough=np.clip((base-11.)/24.,0,1)
uplift=(.47+rough)*np.maximum(0,spurs+.16)*7.4
uplift*=np.clip(-gap*.92,0,1)*(1-highlands)
transition=np.ones_like(gap)
for k in (11,12,13,55):
    x,y=map(int,(root/'assets/ports.tsv').read_text().splitlines()[k].split('\t')[5:7])
    transition=np.minimum(transition,np.clip(((X-x)**2+(Y-y)**2-9)/49,0,1))
heights=base+(heights+uplift-base)*transition
from harbours.ranges import relief
for y,x,weight,target in np.loadtxt(root/'assets/foothills.csv',delimiter=','):
    pos=int(y),int(x)
    heights[pos]+=(target/weight-heights[pos])*min(1.,weight)*transition[pos]
relief(heights,gap,transition)
# One byte per *land* cell. The CPU keeps unmodified route clearances,
# the GPU receives heights in the already allocated second half channel.
heights=np.uint8(np.clip(heights+.5,2,133))
heights[gap<0].tofile(root/'assets/landforms.u8')
print('land components',n,counts,'land samples',(gap<0).sum(),'max envelope',heights.max())
