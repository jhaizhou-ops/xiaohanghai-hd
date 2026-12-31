"""Bake repeatable lithology tiles. RG is a tangent normal, B the diffuse
mineral value with cavity shading, A dry perceptual roughness."""
from pathlib import Path
import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates
from scipy.spatial import cKDTree
root=Path(__file__).resolve().parent
N=1024
Y,X=np.mgrid[:N,:N].astype('f')/N
def sat(a):return np.clip(a,0,1)
def gau(a,sigma):return gaussian_filter(a,sigma,mode='wrap')
def bake(kind):
    rng=np.random.default_rng(71+kind)
    def field(w,h=None,u=X,v=Y):
        h=h or w
        return map_coordinates(rng.standard_normal((h,w),dtype='f'),[v*h,u*w],order=3,mode='grid-wrap')
    def cells(u,v,w,h):
        p=rng.random((w*h,2))*[w,h]
        r,i=cKDTree(p,boxsize=(w,h)).query(np.stack((u*w,v*h),axis=2)%[w,h],k=2)
        d=(r[:,:,1]-r[:,:,0]).astype('f')
        block=rng.standard_normal(w*h,dtype='f')[i[:,:,0]]
        return d,block
    worn=field(7)*.64+field(24)*.24+field(58)*.12
    grains=field(590)*.52+field(274)*.34+field(128)*.19
    grit=field(72)*.49+field(165)*.32+grains*.28
    u=X+field(5)*.012+field(14)*.004+field(46)*.0018+.0013*grit
    v=Y+field(4)*.009+field(18)*.003+field(73)*.001+.0009*grains
    def courses(freq,bend,spread):
        # Unequal thickness with a shallow bevel and a narrow recessed bed.
        phase=(v*freq+bend*field(4,6)+spread*field(16,33))%1
        return sat(phase*8)*sat((1-phase)*18),np.exp(-np.minimum(phase,1-phase)*19)
    if kind==0: # chalk, powder and isolated flint lenses
        d,k=cells(u,v,12,3)
        crack=np.exp(-d*34)*sat(.65+.44*worn)
        white=field(21,4)*.34+field(64,8)*.13
        block,joint=courses(7,.079,.011)
        flint=joint*sat(field(11,23)+.19+grit*.64)
        spall=sat((worn+.33*grit-.79)*2.)
        height=.066*block+.055*k-.091*crack-.057*spall-.076*flint+.026*white+.023*grit
        hue=.812+.029*worn+.037*white+.022*grains-.31*flint-.14*crack-.082*spall
        rough=.857+.043*worn-.19*flint+.055*grit
    elif kind==1: # cross-bedded honey sandstone
        d,k=cells(u+.009*field(7),v,8,5)
        crack=np.exp(-d*32)*sat(.61+.48*worn)
        block,joint=courses(9,.163,.027)
        lamina=np.sin((v+.006*field(5,6)+.0018*k)*2*np.pi*54)
        lip=np.exp(-((lamina+.93)/.33)**2)*sat(.45+.68*field(9,24))
        gulley=sat((field(31,6)+worn-.85)*1.13)
        height=.153*block-.017*lip+.082*k-.124*crack-.046*gulley+.023*grit
        hue=.762+.074*k+.065*worn-.27*crack-.13*joint-.109*lip-.065*gulley+.037*grains
        rough=.733+.08*worn+.106*joint+.055*grains
    elif kind==2: # fractured basalt, column joints and vesicles
        d,k=cells(u,v,11,4)
        l,r=cells(v+.07*(u-X),u,10,6)
        crack=np.exp(-d*26)+.82*np.exp(-l*38)*sat(worn+.6)
        bubble=sat((grains+.36*grit-1.14)*2.31)
        planes=np.clip(k,-1.,1.)+.34*np.clip(r,-1,1)
        height=.116*planes-.19*crack-.039*bubble+.026*grit
        hue=.651+.096*planes-.286*crack+.043*grit-.134*bubble+.058*worn
        rough=.633+.109*grit+.107*crack-.052*planes
    else: # wave-worn breccia with small hollows
        d,k=cells(u+.015*worn,v,12,13)
        pit=sat((field(69,77)+.54*grit-.88)*2)
        matrix=sat(1.-d*4.3)
        shell=sat(1.-d*7.)-sat(1.-d*15.)
        height=.053*k-.042*pit-.107*matrix+.026*grit
        hue=.717+.057*worn+.097*k-.129*matrix-.16*pit+.103*shell+.066*grains
        rough=.565+.13*worn+.16*pit+.061*grit
    blurred=gau(height,.85)
    dy,dx=np.gradient(blurred)
    occlusion=sat((gau(height,7)-height)*2.86)+.46*sat((gau(height,25)-height)*2.)
    rim=sat((height-gau(height,3))*4.)
    hue=hue*(1.-.38*occlusion)+rim*.165
    steep=[6.9,8.7,7.7,7.0][kind]
    m=.5*steep/np.sqrt(1.+steep**2*(dx*dx+dy*dy))
    return (sat(np.stack([.5-m*dx,.5-m*dy,hue,np.clip(rough,.25,.97)],-1))*255+.5).astype('u1')
with open(root/'lithology.rgba','wb') as dst:
    for k,name in enumerate(['chalk','sandstone','basalt','breccia']):
        tile=bake(k)
        # Oversample the chips, then area-filter 4 source texels onto 3.
        def reduce(a):
            b=a.astype('f').reshape(256,4,*a.shape[1:])
            return np.stack([.75*b[:,0]+.25*b[:,1],.5*(b[:,1]+b[:,2]),.25*b[:,2]+.75*b[:,3]],axis=1).reshape(768,*a.shape[1:])
        tile=reduce(reduce(tile).transpose(1,0,2)).transpose(1,0,2).round().astype('u1')
        tile.tofile(dst)
        print(name,tile.mean((0,1)).round(2),tile.std((0,1)).round(2),flush=True)
