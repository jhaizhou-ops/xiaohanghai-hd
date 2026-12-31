"""Trace a short upland valley from the low side of each candidate outlet.
The inland distances here are game cells, not historical river lengths."""
import numpy as np
from scipy.ndimage import map_coordinates

def valley(cx,cy,c,s,side,reach,width,bend,u,v,height,mask):
    rng=np.random.default_rng(cx+2500*cy+173)
    river=reach>3
    end=reach*(rng.uniform(1.25,1.72) if river else rng.uniform(.85,1.25))
    # Select successive low saddles. Penalize turns and approaches to the
    # protected city centre. Bend the abandoned banks toward the old channel.
    path=[side]
    direction=.0
    for q in range(1,int(np.ceil(end))+2):
        lateral=np.linspace(-.86,.86,9)
        a=path[-1]+lateral
        coords=[cy+a*s-q*c,cx+a*c+q*s]
        h=map_coordinates(height,coords,order=1,mode='grid-wrap')
        clear=map_coordinates(mask,coords,order=1,mode='grid-wrap')
        cost=.041*h+1.18*(lateral-direction)**2+.36*lateral**2+.12*(a-side)**2+9*(1-clear)+rng.uniform(0,.42,len(a))
        direction=lateral[np.argmin(cost)]
        path.append(path[-1]+direction)
    axis=np.interp(v,np.arange(len(path)),path)
    phase=rng.uniform(-3.,3.)
    axis+=bend*.51*np.sin(1.16*v+phase)+.15*np.sin(2.5*v-phase)
    dist=np.abs(u-axis)
    fan=width*(.40+.65*np.exp(-.32*np.maximum(v,0)**2))
    lateral=fan*(.93+.11*np.sin(2.2*v+phase))-dist
    line=np.minimum(lateral,end-v)
    # A tributary joins upstream, never directly across the roadstead.
    if river:
        origin=rng.uniform(1.6,3.2);join=v-origin
        arm=np.interp(origin,np.arange(len(path)),path)+np.sign(side or 1)*(.79*join+.51*np.sin(join))
        branch=.49-np.abs(u-arm)
        branch=np.minimum(branch,np.minimum(join+.65,end-.9-v))
        line=np.maximum(line,branch)
    offshore=np.maximum(0.,-v)
    delta=side+.49*np.sin(.79*offshore+phase)+.45*offshore*np.sin(phase)
    plume=np.exp(-((u-delta)/(1.20+.53*offshore))**2-.174*offshore**2)
    strength=(1. if river else .28)*np.where(v>0,np.clip(1.25+line*.52,0.,1.),plume)
    return line,strength
