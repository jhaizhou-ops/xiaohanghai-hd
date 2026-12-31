"""Visual-only drainage and folded ridges, in the game's compressed grid.
All mouths are art direction, never imported as pilots' navigable channels.
"""
import numpy as np
from scipy.ndimage import gaussian_filter,map_coordinates,label
from pathlib import Path
from harbours.watershed import valley
import csv
folder=Path(__file__).resolve().parents[1]/'assets'

def relief(heights,gap,guard):
    H,W=gap.shape
    y,x=np.ogrid[:H,:W]
    a=x*(2*np.pi/W)
    def field(k):
        rng=np.random.default_rng(7867+k)
        return gaussian_filter(rng.standard_normal(gap.shape,dtype='f'),k,mode=('nearest','wrap'))*(3.54*k)
    def ramp(t):
        t=np.clip(t,0.,1.)
        return t*t*(3.-2.*t)
    # An elongated fold follows each continental margin. Its lower spurs
    # advance towards the sea; broad low regions retain their flat horizons.
    broad=field(15);branch=field(4);detail=field(2)
    distance=gaussian_filter(np.clip(-gap,0.,32.),1.75,mode=('nearest','wrap'))
    belt=ramp((heights-10.)/29.)*ramp((-gap-.24)/1.28)*guard
    crest=distance-3.9+1.4*branch+2.4*broad+.38*detail
    main=np.exp(-.189*crest*crest)
    rear=np.exp(-.087*(crest-5.5)**2)
    spur=np.exp(-np.square(.84*branch+.48*detail))
    amp=.65+.35*np.sin(31*a+y*.117+branch)+.42*ramp((broad+1.4)/2.)
    # Eroded saddles split long crests and prevent a flat line at the
    # representable height limit. Dry branches feed wider lower valleys.
    ravine=np.exp(-np.square((branch+.52*detail+.28*np.sin(crest*.74))*3.07))
    saddle=np.exp(-np.square(1.17*broad+.52*branch))
    folded=(main*54.+rear*66.+spur*14.)*amp
    heights+=belt*(folded*(1.-.48*ravine-.26*saddle)+6.5*detail-4.)
    excess=np.maximum(0.,heights-83.)
    heights-=excess-50.*np.tanh(excess/50.)
    # Model selected inlets on the flanks of harbour districts, away from
    # quay footprints. Values are local tangent offsets and reach in cells.
    # Directly authored districts keep their full ±253-unit local field.
    rows=list(csv.reader((folder/'ports.tsv').open(),delimiter='\t'))
    plans=np.fromfile(folder/'waterfront.idx','<f4').reshape(-1,12)
    river={0,1,2,3,4,5,10,11,13,25,38,45,50,51,54,55,56,59,68,71,79,81,82,85,89,95}
    # Select unbuilt low valleys in between the ports as well.
    channels=gap.copy()
    overlay=np.zeros_like(gap)
    audit=[]
    sediment=np.zeros_like(gap)
    def cut(cx,cy,c,s,side,reach,width,bend,name):
        yy,xx=np.mgrid[-12:13,-12:13]
        j=yy+cy;k=(xx+cx)%W
        u=xx*c+yy*s;v=xx*s-yy*c
        line,load=valley(cx,cy,c,s,side,reach,width,bend,u,v,heights,protection)
        d=gap[j,k]
        inside=(v>-.72)&(line> -1.4)&(d<0)&(protection[j,k]>.99)
        if not inside.any():return
        cut=np.where(inside,np.maximum(channels[j,k],np.minimum(.54,line)),channels[j,k])
        weight=ramp((line+1.4)/1.72)*inside
        channels[j,k]=cut
        sediment[j,k]=np.maximum(sediment[j,k],load*protection[j,k])
        overlay[j,k]=np.maximum(overlay[j,k],weight)
        audit.append((name,int(((cut>0)&(d<0)).sum())))
    protection=np.ones_like(gap)
    for i,row in enumerate(rows):
        cx,cy=map(int,row[5:7])
        rad=4.1 if i in (11,12,13,55) else 2.9 if i<97 else 2.
        v,u=np.mgrid[-5:6,-5:6]
        protection[cy+v,(cx+u)%W]*=(u*u+v*v>rad*rad)
    for i,row in enumerate(rows[:97]):
        if row[-1]=='待核':continue
        cx,cy=map(int,row[5:7])
        c,s=plans[i,:2]
        if c==s==0:
            phi=np.radians(float(row[7]));c,s=np.cos(phi),np.sin(phi)
        estuary=i in river
        # Only cut inwards from a flank where the chart actually meets water.
        best=None
        for side in (-1,1):
            for shift in ([4.7,5.3,6.2] if estuary else [4.2,5.2,6.1]):
                p=shift*side
                v=np.arange(-2,5,.5)
                g=map_coordinates(gap,[cy+p*s-v*c,cx+p*c+v*s],order=1)
                if max(g[:6])<=0 or min(g[6:])>-.6:continue
                err=abs(float(g[5]))+.12*shift
                if best is None or err<best[0]:best=(err,p)
        if best:
            side=best[1]
            cut(cx,cy,c,s,side,5.3 if estuary else 2.25,1.21 if estuary else 1.57,.53 if estuary else .19,row[0])
    # Intermediate headlands of the strait: a shallow inlet, then higher
    # folded terrain. The coast was surveyed against the game mask.
    for x0,y0,span in [(1219,378,2.6),(1233,378,4.7),(1246,373,2.9),(1257,371,3.8),(1281,367,3.3)]:
        cut(x0,y0,-1.,0.,0.,span,1.37,.41,str(x0))
    # Keep an uninterrupted path from every wet sample to open water.
    ids,_=label(channels>0)
    ocean=ids[np.nonzero(gap>0)[0][0],np.nonzero(gap>0)[1][0]]
    isolated=(channels>0)&(ids!=ocean)&(gap<0)
    channels[isolated]=gap[isolated]
    overlay[isolated]=0
    # The alluvial floor widens at the mouth. Suppress vertical ledges
    # near the water and leave a gentler secondary floodplain.
    wash=gaussian_filter(overlay,1.18)*protection
    heights*=1.-np.maximum(.953*overlay,.85*wash)
    load=np.uint8(255*np.clip(gaussian_filter(sediment,.63)*protection,0.,1.))
    indices=np.flatnonzero(load).astype('<u4')
    (indices|(load.flat[indices].astype('<u4')<<24)).tofile(folder/'plumes.bin')
    changed=np.flatnonzero(channels!=gap)
    assert not np.any((channels<gap)|((channels!=gap)&(gap>=0)))
    table=np.empty(len(changed),dtype=[('id','<u4'),('gap','<f4')])
    table['id']=changed;table['gap']=channels.flat[changed]
    table.tofile(folder/'inlets.bin')
    with (folder/'inlets.csv').open('w') as f:
        csv.writer(f).writerows([('site','candidate_samples'),*audit])
    print('banks',len(audit),'samples',len(changed),'wet',np.sum((gap<0)&(channels>0)))
