"""Late seventeenth-century river frontage. Sixteen variations per family,
128 modules, linear light. RGB includes the reveal, alpha only exposed glass.
The edges of each cell are continuous plain lime, including blank panels."""
from pathlib import Path
import numpy as np
from scipy.ndimage import gaussian_filter
path=Path(__file__).parent
n=192
rng=np.random.default_rng(21371)
v,u=(np.mgrid[:n,:n].astype('f')+.5)/n
x=(u-.5)/.88
y=(v-.5)/.88+.5
p=abs(x)
atlas=np.zeros((512,1024,4),'u1')
def sat(a):return np.clip(a,0,1)
def noise(rx,ry=None):
    field=gaussian_filter(rng.standard_normal(x.shape).astype('f'),(ry or rx,rx),mode='wrap')
    return field/field.std()
def fill(mask,c,emit=0.):
    t=np.asarray(c)
    out[mask]=t[mask] if t.ndim==3 else c
    alpha[mask]=emit[mask] if np.ndim(emit) else emit
def rect(a,b,l,r,c):fill((x>=a)&(x<=b)&(y>=l)&(y<=r),c)
def tint(k,c):return k[...,None]*np.asarray(c)
fine=noise(.78);dust=noise(3.1);drip=noise(1.9,13)
for row in range(8):
 for i in range(16):
    # two casement sizes, boarded shutters, wrought gallery, formal sash,
    # arched warehouse, street entrance, and lime/blocked ventilation bays
    gate=row in (5,6)
    arch=row in (4,5)
    w=[.142,.184,.161,.183,.19,.281,.207,.098][row]
    h=[.193,.253,.22,.31,.287,.368,.356,.124][row]
    cy=[.516,.494,.497,.451,.502,.367,.353,.637][row]
    q=y-cy
    def shape(a,b):
        return np.maximum(-b-h,np.hypot(a,np.maximum(0,b-h+w))-w) if arch else np.maximum(abs(a)-w,abs(b)-h)
    d=shape(x,q)
    wood=[(.183,.121,.068),(.099,.184,.155),(.252,.184,.098),(.26,.087,.051),(.213,.264,.205),(.113,.144,.187)][(i+row)%6]
    ash=np.array([.698,.623,.483]) if i%3 else np.array([.809,.74,.608])
    lime=np.array([.996,.985,.962])
    wall=.954+.052*fine+.034*dust
    alpha=np.zeros_like(x)
    out=tint(wall,lime)
    if row!=7 or i<6:
        # Inset shadows have a consistent light side and a dark intrados.
        sh=shape(x-.018,q+.047)
        out*=1.-.39*np.exp(-np.maximum(sh-.038,0)*36)[...,None]
        if not gate:
            streak=np.exp(-((p-w-.024+.008*dust)*23)**2)*sat((-q-h-.04)*19)*sat((q+h+.29)*5)
            out*=1.-sat(streak*(.17+.08*drip))[...,None]
        trim=.049 if row in (1,4,5) else .036
        fill(d<trim,tint(.743+.077*dust+.29*(x>0),ash))
        fill(d<.012,wood)
        inside=d<-.011
        # Diffuse reflections of the sky are interrupted by sloping reveals,
        # half-closed boards, dark interiors and folded buff linen.
        light=[.43,.68,1.15,.84,.47,1.51,.57,.94,.29,1.31,.82,.51,.88,.62,.43,1.06][i]
        shear=1.13*q+.23*x+.12*np.cos(x*8+i)
        glass=tint((.55+.49*sat(shear*5+.33)+.034*dust)*light,(.181,.254,.269))
        glass*=sat(.32-d*16)[...,None]
        fill(inside,glass,.794)
        if i in (2,4,7,10,13,15) and not gate:
            linen=sat(.57+.213*np.sin(x*91+i)+.06*dust-.10*sat(-q*8))
            curtain=x*(1 if i%2 else -1)>.018+.073*np.sin(4*q+i)
            fill(inside&curtain,tint(linen,(.937,.839,.68)),.24)
        # Stiles, muntins and localized highlights on stone sills.
        fill(inside&((p<.009)|(abs(q-h*.38)<.009)),(.25,.197,.123))
        if i%3 and row!=7:fill(inside&(abs(q+h*.29)<.007),(.366,.315,.23))
        fill((d<.008)&(d>-.025)&((x<-w+.032)|(q>h-.023)),(.057,.053,.041))
        if gate or row==2 or (row!=7 and i in (3,8)):
            boards=inside&(q<(.121 if arch else h))
            if i in (0,4,6,11) and gate:boards&=x<-.017
            elif row!=2 and not gate:boards&=(x<0 if i==3 else x>0)
            f=.781+.112*np.cos(72*x)+.09*drip-.41*(np.mod(x*13.4,.999)<.114)
            if row==2:f+=.128*np.sin(112*y)
            fill(boards,tint(f,wood))
            fill(boards&((p<.015)|(np.abs(q+.09)<.017)|(q<-.29)),np.array(wood)*.61)
            fill(boards&(p>w-.045),np.array(wood)*1.34)
        elif row not in (4,7) and i in (1,2,5,6,9,12,14):
            for sign in [-1,1]:
                if i in (2,9) and sign<0:continue
                s=x*sign-w-.039
                width=.066+.053*((i+sign)%3)
                leaf=(s>=0)&(s<width)&(abs(q)<h)
                fill(leaf,tint(.88+.16*np.sin(y*119)+.047*drip,wood))
                fill(leaf&((s<.015)|(s>width-.017)|(abs(q)>h-.034)),np.array(wood)*1.36)
        if not gate:
            rect(-w-.071,w+.071,cy-h-.091,cy-h-.046,ash*.47)
            rect(-w-.065,w+.065,cy-h-.057,cy-h-.014,ash*1.38)
        if not arch and row!=7:
            rect(-w-.058,w+.058,cy+h+.029,cy+h+.053,ash*1.20)
        if row==3:
            bars=(p<w+.085)&(q<-.018)&(q>-.29)
            fill(bars&((np.mod(x*14,1)<.22)|(abs(q+.042)<.016)|(abs(q+.257)<.014)),(.067,.071,.058))
        if row==7 and i>2:fill(inside,tint(wall*.683,lime))
    # Leave eaves and wall wear to the continuous world-space shader.
    edge=sat(np.minimum(.499-p,.499-abs(y-.5))*13)
    if gate:edge=sat((.499-p)*13)
    out=out*edge[...,None]+(1-edge[...,None])*.929
    result=np.dstack((out,alpha))
    result=sat(result).reshape(64,3,64,3,4).mean((1,3))
    atlas[row*64:row*64+64,i*64:i*64+64]=(result*255+.5).astype('u1')
atlas.tofile(path/'bays.rgba')
