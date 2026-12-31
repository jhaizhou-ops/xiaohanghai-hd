"""Bake a small coverage / light / normal atlas from procedural coastal plants.
Rows: salt reeds, dune grass, prop-root woodland, and coastal scrub."""
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw
from crowns import bake,mangrove,scrub
rng=np.random.default_rng(16437)
U=rng.uniform
def card(index):
    family=index//4
    size=960
    im=Image.new('RGBA',(size,size))
    d=ImageDraw.Draw(im)
    def xy(x,y):return (round((.5+x)*size),round((1-y)*size))
    def tint(value,nx=0,ny=0):
        return tuple(max(0,min(255,round(c*255))) for c in (value,.5+.5*nx,.5+.5*ny,1))
    def twig(x,y,u,v,width,bend,light=0.04):
        last=xy(x,y)
        for j in range(1,10):
            t=j/9
            pt=xy(x+(u-x)*t+bend*t*(1-t),y+(v-y)*(1.65-.65*t)*t)
            d.line((last,pt),fill=tint(light*(.76+.38*t),.22*bend,.38),width=max(1,round(width*size*(1-.69*t))))
            last=pt
    if family<2:
        for clump in range(12):
            x=U(-.34,.34)
            length=U(.52,.91)*(1-.63*abs(x))
            lean=U(-.08,.11)+.045
            for i in range(37):
                a=x+U(-.068,.068)
                h=length*U(.48,1.08)
                b=a+lean*h+U(-.094,.094)
                light=U(.29,.90)
                if family==1:
                    b+=U(-.116,.086)
                    h*=.78
                twig(a,.025,b,h,U(.005,.014),U(-.17,.03),light)
                if family==0 and i%6==0:
                    twig(b,h,b+.013,h+.057,.011,.01,.95)
    a=np.asarray(im)
    return np.rint(a.reshape(320,3,320,3,4).mean(axis=(1,3))).astype('u1')
if __name__=='__main__':
    a=np.vstack([np.hstack([card(4*j+i) for i in range(4)]) for j in range(2)]+
                [np.hstack([bake(4*j+i,(mangrove,scrub)) for i in range(4)]) for j in range(2)])
    for j in range(4):
        a[:,320*j:320*j+4]=a[:,320*j+316:320*j+320]=0
        a[320*j:320*j+3]=a[320*j+317:320*j+320]=0
    path=Path(__file__).resolve().parents[1]/'assets'/'wetland.rgba'
    path.with_suffix('.pending').write_bytes(a.tobytes())
    path.with_suffix('.pending').replace(path)
