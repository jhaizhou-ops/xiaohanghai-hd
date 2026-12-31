"""Per-location shelter and contact exposure for the near field."""
from scipy.ndimage import gaussian_filter,maximum_filter
import numpy as np

def bake(folder,H,top,details,an,ap):
    # Four samples per unit over a 512 by 256 chart window.
    h=H[192:704,224:1248]
    h=np.repeat(np.repeat(h,2,0),2,1)
    cover=np.repeat(np.repeat(top[192:704,224:1248],2,0),2,1)
    surface=np.maximum(cover,h)
    groups=details[details[:,9]==9,:3].reshape(-1,4,3)
    centers=groups.mean(1)
    widths=np.linalg.norm(groups[:,0]-groups[:,1],axis=1)
    def stamp(x,y,z):
        j,i=np.rint(4*(z-96)).astype(int),np.rint(4*(x+400)).astype(int)
        mask=(i>=0)&(i<2048)&(j>=0)&(j<1024)
        np.maximum.at(surface,(j[mask],i[mask]),y[mask])
    stamp(*details[details[:,9]==8,:3].T)
    for t in np.arange(9)*2*np.pi/9:
        stamp(centers[:,0]+widths*np.cos(t)*.29,centers[:,1]+widths*.13,centers[:,2]+widths*np.sin(t)*.21)
    surface=maximum_filter(surface,size=4)
    crown=np.maximum(surface-h,0)
    shade=gaussian_filter(np.clip(crown*.55,0,1),2.1)
    channels=[np.clip(1.-.42*shade-.17*gaussian_filter(shade,11),0,1)]
    for dx,dz in [(-.88,.46),(.85,.52),(.44,-.87)]:
        shadow=shade*.81
        for j in [2,4,6,9,13,17,22,29,36,45,57,72,95]:
            r=np.roll(surface,(-round(dz*j),-round(dx*j)),(0,1))
            ratio=(r-h)*4/j
            shadow=np.maximum(shadow,np.clip((ratio-.34)*1.52,0,1))
        channels.append(1.-gaussian_filter(shadow,1.35))
    field=np.stack(channels,axis=-1)
    # Average-sample at chart grid density after calculating fine shadows.
    field=field.reshape(512,2,1024,2,4).mean((1,3))
    np.clip(field*255,0,255).astype('u1').tofile(folder/'light.rgba')
