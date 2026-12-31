"""Periodic, mipmapped building surface relief, in construction coordinates.
R diffuse, G warm fleck, BA height gradients. Six small shared swatches."""
from pathlib import Path
import numpy as np
from scipy.ndimage import gaussian_filter
def texture(k):
    gen=np.random.default_rng(179300+k)
    y,x=(np.indices((256,256))+.5)/256
    def noise(h,w):
        field=gaussian_filter(gen.standard_normal(x.shape),(h,w),mode='wrap')
        return field/field.std()
    wide=noise(25,28); patches=noise(8,9); dust=noise(.4,.4)
    grain=noise(8,.72)
    hue=.16*wide+.13*patches
    if k==0: # Irregular ends of overlapped bundles, long dry vertical fibres.
        blade=x*30+.48*noise(32,6)+.12*grain
        clump=noise(17,3)
        thatch=y*5+.17*clump+.058*grain+.035*patches
        lip=np.exp(-((thatch%1)/.145)**2)
        h=.19*grain+.13*clump+.19*(thatch%1)-.12*lip
        light=.99+.14*clump+.12*grain+.06*wide+.075*patches-.12*lip-.06*np.cos(6.28*blade)
        hue+=.12*clump
    elif k==1: # Split reed mat with over-under diagonal plait.
        u=(x+y)*20+.093*patches;v=(x-y)*20+.076*wide
        h=.087*np.cos(6.28*np.where((np.floor(u)+np.floor(v))%2==0,u,v))
        light=.94+.13*wide+.11*patches+.072*grain-h*1.21
    elif k==2: # Fibre follows the length of a post, horizontal on a sill.
        h=.14*grain+.11*noise(34,2)
        light=.99+.72*h+.13*wide+.087*patches
    elif k==3: # Coral rubble and split fieldstone, not an even brick bond.
        row=y*6+.115*noise(9,12)
        u=x*4+.46*np.floor(row)+.22*wide+.12*patches
        gap=np.minimum(np.abs((row+.5)%1-.5),np.abs((u+.5)%1-.5))
        h=.18*np.tanh(gap*21)+.067*noise(1.1,1.65)
        light=.81+1.14*h+.16*patches+.085*wide
    elif k==4: # Turf and earth above winter dwellings.
        h=.16*noise(1.9,1.5)+.1*patches
        light=.96+.17*wide+.113*patches+.66*h
    else: # Leaflets and pale central rib.
        rib=abs(x-.5)
        h=.16*np.cos(6.28*(y*28-rib*7+.24*patches))+.31*np.exp(-rib*39)
        light=.95+h+.19*wide+.13*grain
    def slope(axis):return .5+.62*(np.roll(h,1,axis)-np.roll(h,-1,axis))
    a=np.stack([(light+.049*dust)/1.58,.5+hue,slope(1),slope(0)],-1)
    return np.rint(255*np.clip(a,0,1)).astype('u1').tobytes()
if __name__=='__main__':
    target=Path(__file__).resolve().parents[1]/'assets/handwork.rgba'
    tmp=target.with_suffix('.pending')
    tmp.write_bytes(b''.join(texture(i) for i in range(6)))
    tmp.replace(target)
