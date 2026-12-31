from pathlib import Path
import sys
D4=Path(__file__).resolve().parent
sys.path.insert(0,str(D4.parent/'c3'))
from textile import *
from compose import stat,people,bg
from scipy.ndimage import gaussian_filter
from time import perf_counter
# Rendering is at actual game resolution. The screen-space filter is part of the look.
lib=ct.CDLL(str(D4/'street_light.dylib'))
lib.draw.argtypes=legacy.lib.draw.argtypes+[ct.c_void_p]+[ct.c_float]*4+[ct.c_void_p]
lib.draw.restype=None
off=np.array([56,125])
sun=(.39,.36)
legacy.light=unit(np.array([sun[0]*1.38,sun[1],1.]))
def occlude(x,y):
    return ease(x-np.interp(y,[690,745,786,789,795,852,870],[887,887,887,891,887,887,888])+.5)*ease(np.interp(y,[690,828,832,835,839,922,950],[1334,1334,1331,1334,1335,1335,1336])-x+.5)
def sprite(K,xy,S=5):
    obj=Figure(K).make()
    v=np.vstack(obj.v).astype('f')
    v[:,:2]=(v[:,:2]-xy)*S
    tri=np.vstack(obj.tr).astype('i')
    ids=np.zeros((150*S,112*S,4),'uint8')
    art=np.zeros_like(ids)
    shad=np.empty((150*S,176*S),'uint8')
    lib.draw(112*S,150*S,v.ctypes.data,tri.ctypes.data,len(tri),ids.ctypes.data,art.ctypes.data,S,palette().ctypes.data,float(xy[0]),float(xy[1]),*sun,shad.ctypes.data)
    return art,ids,shad
def compose_frame(i,sub=2,S=6):
    r,s=which(i)
    p=pos(i);origin=np.round(p).astype(int)-off
    x0,y0=origin-[32,0]
    yy,xx=np.mgrid[:150,:176].astype(np.float32)+.5
    yy+=y0;xx+=x0
    clip=occlude(xx,yy)
    mask=np.zeros((150,176,1),np.float32)
    surface=np.zeros((150,176,3),np.float32)
    cast=np.zeros((150,176),np.float32)
    for k in range(sub):
        # Accumulate in premultiplied colour before resampling. No reprojection of poses.
        t=s+V/fps*((k+.5)/sub-.5)*.74
        K=body(r,t)
        art,ids,shade=sprite(K,origin,S)
        im=np.asarray(Image.fromarray(art).convert('RGBa').resize((112,150),Image.Resampling.LANCZOS),np.float32)
        mask[:,32:144,0]+=im[:,:,3]/(255*sub)
        surface[:,32:144]+=im[:,:,:3]/sub
        cast+=np.array(Image.fromarray(shade).resize((176,150),Image.Resampling.BOX),np.float32)/(255*sub)
    # Object-ID witness at centre of shutter. Geometry shared with C3.
    cov=np.asarray(Image.fromarray(ids).convert('RGB').resize((112,150),Image.Resampling.BOX))
    if sub%2==0:
        K=body(r,s)
    scale=(p[1]-480)*.157/78
    # Preserve contact and the per-shoe taper as the foot rolls forward.
    sh=.145*np.exp(-((xx-p[0]+2*scale)/(14.1*scale))**2-((yy-p[1]+.88*scale)/(4.1*scale))**2)
    for c in 'LR':
        ft=K['feet'][c]
        for start,end,weight in [(ft['base'],ft['ball'],.36),(ft['ball'],ft['toe'],.216)]:
            b,e=project(np.array([start,end])*[1,1,0])
            d=e-b
            u=np.clip(((xx-b[0])*d[0]+(yy-b[1])*d[1])/(d@d+.01),0,1)
            h=start[2]+(end[2]-start[2])*u
            x=xx-b[0]-u*d[0];y=yy-b[1]-u*d[1]
            sh+=weight*np.exp(-((x/(3.1*scale))**2+(y/(1.24*scale))**2)-np.maximum(0,h)*29)
    near=ease(.5+(yy-932.9+.006*(xx-1100)-.48*np.sin(xx*.154))/4.)*ease(.5+(xx-1091+.094*(yy-933))/46.)
    far=ease(.5+(790+.33*(xx-968)-yy)/10)*ease((xx-920)/53)
    direct=1-np.maximum(near,far)
    cast=gaussian_filter(cast,(max(.63,scale*.88),max(.86,scale*1.22)))*direct
    # Keep the soft reflected end of the shadow, suppress an isolated dark island
    # where the painted contact plane is already mostly in the shade.
    cast*=1-.70*float(ease((p[1]-928)/19)*ease((p[0]-1075)/36))
    # Cool bounce on the sunlit paving, with penumbra. The stone texture comes through.
    box=(x0,y0,x0+176,y0+150)
    road=np.asarray(bg.crop(box),np.float32)[:,:,:3]
    stone=road*(1.-cast[...,None]*np.array([.218,.164,.119],np.float32))
    stone+=sh[...,None]*(np.array([61,74,77],np.float32)-stone)
    image=surface+stone*(1-mask)
    col=road+clip[...,None]*(image-road)
    out=Image.fromarray((col+.5).clip(0,255).astype('uint8'))
    out.paste(stat.crop(box),mask=stat.crop(box).getchannel('A'))
    a=mask[:,32:144,0]*clip[:,32:144]
    bodymask=(a*255+.5).clip(0,255).astype('uint8')
    result=np.zeros((150,112,6),np.uint8)
    result[:,:,:3]=np.asarray(out)[:,32:144]
    result[:,:,3]=bodymask
    result[:,:,4:6]=cov[:,:,:2]
    return out,result,cast,cov
def run(i):
    im,z,ca,co=compose_frame(i,3,5)
    np.save(D4/'frames'/('%04d.npy'%i),z)
    im.save(D4/'frames'/('%04d.png'%i),compress_level=1)
def tile(i):
    return np.round(pos(i)).astype(int)-[88,125],Image.open(D4/'frames'/('%04d.png'%i))
if __name__=='__main__':
    start=perf_counter()
    for i in range(int(sys.argv[1]),N,int(sys.argv[2])):
        run(i)
    print('ok',sys.argv[1],perf_counter()-start)
