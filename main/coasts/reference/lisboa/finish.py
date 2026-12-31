"""Periodic relief fields. R,G tangent slopes, B reflectance variation, A weathering."""
from pathlib import Path
from scipy.ndimage import gaussian_filter,map_coordinates
import numpy as np
n=512
rng=np.random.default_rng(1557)
y,x=np.mgrid[:n,:n].astype('f')/n
def sat(t):return np.clip(t,0,1)
def smooth(a,b,t):
    u=sat((t-a)/(b-a))
    return u*u*(3-2*u)
def grain(s,t=None):
    a=gaussian_filter(rng.standard_normal(x.shape).astype('f'),(t or s,s),mode='wrap')
    return a/a.std()
def cell(u,v,sx,sy):
    grid=rng.uniform(-1,1,(sy,sx))
    return grid[np.floor(v).astype(int)%sy,np.floor(u).astype(int)%sx]
def pack(height,brightness,weather,amp):
    h=gaussian_filter(height,.55,mode='wrap')
    nx=np.roll(h,1,1)-np.roll(h,-1,1)
    ny=np.roll(h,1,0)-np.roll(h,-1,0)
    fields.append(np.clip(np.dstack([.5+amp*nx,.5+amp*ny,brightness,weather])*255+.5,0,255).astype('uint8'))
fields=[]
fine=grain(.54);med=grain(2.82);broad=grain(17)
# Lime render. Exposed islands of lower coats, mineral runnels and broken hairline cracks.
run=grain(1.7,21)*.59+.41*grain(6.8,43)+.22*med
oxidation=.52*broad+.37*run+.149*med+.121*fine
lower=smooth(.455,.72,oxidation)
chips=smooth(.665,.747,oxidation)
vein=np.abs(.63*grain(9,28)+.34*grain(4.8,11)+.049*med)
cracks=(1-smooth(.008,.069,vein))*smooth(.04,.37,run+.24*med)
bleach=smooth(.38,.97,-.46*broad+.29*med)
h=.067*fine+.094*med-.41*lower-.41*chips-.19*cracks+.063*run
pack(h,.572+.029*fine+.037*med+.052*bleach-.072*lower-.125*chips-.21*cracks-.048*run,
     .14+.27*lower+.28*chips+.12*run+.094*broad,.59)
# Hand-laid curved pan-and-cover tiles with individually fired colour and chipped lips.
u=x*28+.041*grain(15,24)+.013*med
column=cell(u,y,28,1)
v=y*18+.126*column+.024*med+.046*grain(21)
rand=cell(u,v,28,18)
# Kiln batches, replacement tiles and pan-aligned streaking. Frequency
# bands remain visible when the fine relief reaches the mip tail.
batch=cell(np.floor(u)/4.,np.floor(v)/3.,7,6)
runoff=grain(3.11,28.3)
rand=.81*rand+.37*batch+.26*column
phase=u+.028*rand+.012*fine
side=abs(phase%1-.5)
cap=np.sqrt(sat(1-(side/.207)**2))
lip=smooth(.826,.974,v%1)
gap=1-smooth(.0,.112,v%1)
valley=smooth(.166,.362,side)
edge=np.exp(-((side-.208)*24)**2)
shade=.18*gap+.133*edge+.039*valley
h=cap*1.87-.36*valley+.52*lip-.63*gap+.032*fine+.053*med
pack(h,.577+.136*rand+.028*fine+.058*cap+.062*lip-shade+.036*broad-.033*runoff,.33+.214*rand+.143*broad+.218*gap+.096*med+.132*runoff,.219)
# Quarried blocks with uneven joints, softened arrises, pits and salt bloom.
v=y*16+.028*med+.038*grain(13)+.009*fine
u=x*9+cell(x,v,1,16)*2.33+.037*med+.049*broad+.009*fine
random=cell(u,v,9,16)
d=np.minimum((.5-abs(u%1-.5))*1.72,.5-abs(v%1-.5))
joint=1-smooth(.013,.082,d)
pit=smooth(.77,1.23,.32*med+.32*fine+.17*broad)
h=-joint*1.052+.285*random+.093*med+.077*fine-.32*pit-.19*np.exp(-d*8)
pack(h,.571+.091*random-.157*joint-.107*pit+.031*fine+.043*med+.032*broad,.46+.29*random+.13*med+.173*broad,.349)
# Split-grain boards, end-to-end planks and iron-fastening streaks.
v=y*19+.037*med+.088*broad
u=x*2+2*cell(x,v,1,19)
fibres=.59*grain(19,.71)+.37*grain(31,2.8)+.27*med
d=np.minimum((.5-abs(u%1-.5))*8,.5-abs(v%1-.5))
openjoint=1-smooth(.012,.068,d)
grainmark=cell(u,v,2,19)
pack(.184*fibres-.56*openjoint+.151*grainmark+.036*fine,.521-.192*openjoint+.084*grainmark+.078*fibres+.025*fine,.53+.158*grainmark+.16*broad+.11*fibres,.389)
out=np.stack(fields)
assert out.shape==(4,n,n,4)
out.tofile(Path(__file__).with_name('finish.rgba'))
for k,layer in zip(('lime','tiles','masonry','wood'),out):
    print(k,'mean/stdev',layer.mean((0,1)).round(1),layer.std((0,1)).round(1))
