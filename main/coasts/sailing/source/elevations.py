"""二十种民居、四种公共建筑（21 日本城郭 22 教堂 23 市政和宫殿 24 中式殿阁）、闽南红砖厝（25）的立面和表面材质，离线画好。

立面：每种风格 6 张，每张横四开间、高一层，左右能接着铺。
  0 底层（门和窗） 1 底层（铺面、拱门） 2 楼层甲 3 楼层乙 4 山墙尖（阁楼门） 5 侧墙和背墙
两张都装在素材箱里（main/pack，无损），图按层依次排：
fronts.rgba  颜色，A＝墙体遮罩（1 的地方乘每户自己的墙色，窗、门、木作是固定色）
frontdeep.rgba  半幅：RG 法线，B 凹进去的深浅（0 墙面，1 最深），A 玻璃（夜里会亮的地方）
屋瓦、墙、铺地的料在 material/料.py（skins.rgba）。
"""
from pathlib import Path
from random import Random
import numpy as np
from scipy.ndimage import gaussian_filter,uniform_filter
ASSETS=Path(__file__).resolve().parent.parent/'assets'
W,H,S=256,96,4                  # 成图宽高，画的时候放大几倍
BAY=64
STYLES=25;ROLES=6

def rgb(s):return np.array(tuple(bytes.fromhex(s)),'f')/255
# 每户的墙色和瓦色。墙色按一座城里出现的多少排，前面的多。
walls={
 1:'a5674f 96583f b98263 c9b795 8d4f3c b06f50',2:'8c4a37 7b3f31 a35b41 64372d 9a5a42 b88a63',
 3:'c9a063 a9573f d9bd8b b7694c 9fa58c ddcfae',4:'d9cdb1 c9bb9b e3d8bf bfae8d d6c3a0 cbb9a4',
 5:'ece2cc e4d3b0 dcc08f e9d9c2 d9b293 f0e8d8',6:'dcb690 cf9679 e5cfaa c98a66 e2c190 b9705a',
 7:'e0cdaa 9c6a48 d2b48c 7a4d37 e8d9bd a5533e c7a27c',8:'f0e8d6 e8dcc3 f4eee0 e2d2b2 ebe2cf ddcfb4',
 9:'d8c6a2 cbb48c e2d4b6 bfa57c d2bd96 e8ddc4',10:'c9a676 bb9565 d5b88b ab8558 cfae80 dcc49c',
 11:'c98f62 e4d5b5 b5764f d9c29a c4855c ece1c8',12:'e6c37e ede1c6 d79f62 e9d3a1 c9785a dfe0d2',
 13:'8a6846 a17c55 745539 b48f65 6b4d35 947049',14:'e6dbc2 a9563f ded0b0 b7694d ece4d0 cfae88',
 15:'ebe5d6 e2dac8 f0ebde d6ccb6 e8e0cf ddd2bd',16:'7d6248 e9e2d0 6a513c e4dbc6 8f7355 a0805c ded4be',
 17:'e0d5bd c9b894 e9e0cc b9a27c d6c7a6 ac9470',18:'ecd9ae e8c7ac b5593f ede4cf dcb98a c56b4b',
 19:'ecd2a0 e0a878 f0e4c8 d98f68 e6c288 cfd6c4',20:'a97a4d bd9163 946840 cda97a b38757 9e744b',
 21:'eee8da',22:'cbb99a',23:'d9cbaa',24:'8f4632',25:'a4583e 94492f b0674a c9b28e 8a4632 d8c6a4'}
roofs={
 1:'7d4a3a 6b4438 8d5743 5a463f 74503f',2:'8a4633 6f3d30 9d553d 4f4541 a4604a',
 3:'9b4a35 a95a41 7f4233 5b4a44 8c5140',4:'62625f 716f69 55565a 7d7a70 8b5a47 6a625a',
 5:'b3654a a4573f c27a5a 95543f bb7352',6:'a85c42 b87154 97503b c07f5f 8c5341',
 7:'84452f 9a5638 6f4030 a8694a 5f3e33 8f5a3c',8:'e2d7bf d6c8ab ddd0b5 cbbb9b e8dfca',
 9:'cdb990 bda67b d8c8a4 c5b087 b39d74',10:'b99b6d ab8b5e c6aa7d a1835a cfb68c',
 11:'95513a a5644a 824736 b07256 744a3b',12:'a9583f b86a4d 98503b c47c5d 8a4d3d',
 13:'8a734f 9b835c 78633f a68f68 6d5a3e',14:'9f4f39 ae6349 8a4635 ba7558 75473a',
 15:'4f5152 5e605f 434648 6b6b67 57544e',16:'4c4e50 5b5b59 7a6450 3f4244 696863 8a745a 565049',
 17:'5a5c5b 9a815a 666866 8b7450 4f5253',18:'a24e37 b05f45 8f4736 626463 ba6f52',
 19:'a95c42 b76e50 995440 c17f5f 8b5442',20:'98804f a88f5e 87713f b39b6c 7b6740',
 21:'4a4d4f',22:'5a6066',23:'68706f',24:'4f5254',25:'8a4636 733c30 9a5541 4f5051 5f342c 45484a 7f4a39'}
# 屋面用哪种瓦、素墙用哪种料（skins 的层号）
PANTILE,PLAIN,SLATE,BARREL,EAST,THATCH,PLANK,RUBBLE,PLASTER,COBBLE,BRICK,EARTH=range(12)
roofskin={1:PLAIN,2:PANTILE,3:PANTILE,4:SLATE,5:BARREL,6:BARREL,7:BARREL,8:EARTH,9:EARTH,10:EARTH,11:PLAIN,12:BARREL,13:THATCH,14:PANTILE,15:EAST,16:EAST,17:EAST,18:BARREL,19:BARREL,20:THATCH,21:EAST,22:SLATE,23:SLATE,24:EAST,25:BARREL}
wallskin={1:BRICK,2:BRICK,3:PLASTER,4:PLASTER,5:PLASTER,6:PLASTER,7:PLANK,8:PLASTER,9:RUBBLE,10:PLASTER,11:PLASTER,12:PLASTER,13:PLANK,14:PLASTER,15:PLASTER,16:PLANK,17:PLASTER,18:PLASTER,19:PLASTER,20:EARTH,21:PLASTER,22:RUBBLE,23:PLASTER,24:PLASTER,25:BRICK}

STONE=rgb('d8c9a8');DARK=rgb('2a241f');GLASS=rgb('2f3a40');WHITE=rgb('ece6d6');IRON=rgb('2b2927')
class Sheet:
    """一层楼的四个开间。x 向右、y 从楼板向上，单位是成图像素。"""
    def __init__(self,style,role):
        self.style,self.role=style,role
        self.r=Random(style*977+role*131)
        self.g=np.random.default_rng(style*4099+role*37)
        h,w=H*S,W*S
        self.c=np.zeros((h,w,3),'f');self.m=np.ones((h,w),'f')
        self.z=np.zeros((h,w),'f');self.lamp=np.zeros((h,w),'f')
        self.y,self.x=(np.mgrid[:h,:w]+.5)/S
    def noise(self,v,u):
        a=gaussian_filter(self.g.standard_normal((H*S//2,W*S//2)).astype('f'),(v*S/2,u*S/2),mode=('nearest','wrap'))
        return np.kron(a/a.std(),np.ones((2,2),'f'))
    def paint(self,mask,color,z=None,wall=0.,lamp=0.):
        self.c[mask]=color;self.m[mask]=wall;self.lamp[mask]=lamp
        if z is not None:self.z[mask]=z
    def box(self,x0,y0,x1,y1,color,z=None,wall=0.,lamp=0.):
        for k in (-W,0,W):              # 左右接得上
            a,b=round((x0+k)*S),round((x1+k)*S)
            if b<=0 or a>=W*S:continue
            cut=np.s_[max(0,round(y0*S)):max(0,round(y1*S)),max(0,a):b]
            self.c[cut]=color;self.m[cut]=wall;self.lamp[cut]=lamp
            if z is not None:self.z[cut]=z
    def arch(self,x,y0,half,top,color,z=None,lamp=0.,point=0.):
        spring=top-half*(1+point)
        dx=abs((self.x-x+W/2)%W-W/2);dy=np.maximum(0,self.y-spring)/(1+point)
        self.paint((dx**2+dy**2<half**2)&(self.y>y0),color,z,lamp=lamp)
    # 墙面本身：0.5 是中间调，运行时乘 2 再乘墙色
    def ground(self,kind):
        n=1.+.05*self.noise(9,13)+.035*self.noise(2.5,4)+.02*self.noise(.4,.4)
        x,y=self.x,self.y
        if kind=='brick':
            row=np.floor(y/4.);u=(x+4*(row%2))/8.
            g=self.g.normal(1,.12,(40,W//8+1));g[:,-1]=g[:,0]
            n*=g[row.astype(int)%40,np.floor(u).astype(int)%(W//8)]
            joint=(y%4<.7)|((u%1)<.08);n=np.where(joint,n*1.13,n);self.z-=joint*.02
        elif kind=='stone':
            row=np.floor(y/8.);u=(x+8*(row%2))/16.
            g=self.g.normal(1,.075,(20,W//16+1))
            n*=g[row.astype(int)%20,np.floor(u).astype(int)%(W//16)]
            joint=(y%8<.8)|((u%1)<.05);n=np.where(joint,n*.76,n);self.z-=joint*.05
        elif kind=='plank':
            k=np.floor(y/6.).astype(int)
            n*=self.g.normal(1,.12,20)[k%20]*(1+.09*self.noise(.3,14));joint=y%6<.9
            n=np.where(joint,n*.6,n);self.z-=joint*.08
        elif kind=='upright':
            k=np.floor(x/6.4).astype(int)
            n*=self.g.normal(1,.13,41)[k%40]*(1+.09*self.noise(14,.3));joint=x%6.4<.9
            n=np.where(joint,n*.6,n);self.z-=joint*.08
        elif kind=='woven':
            u=x/4;v=y/4;n*=1+.13*np.where((np.floor(u)+np.floor(v))%2>0,np.sin(u*6.28),np.sin(v*6.28))
        elif kind=='mud':
            n*=1+.07*self.noise(1.5,6)+.05*self.noise(5,2)
        else:                           # 灰泥：雨水往下淌，补过的一块块
            drip=np.maximum(0,self.noise(26,1.2));n-=.05*drip
            patch=np.clip(2*self.noise(8,10)-1.6,0,1);n+=.06*patch
        self.c[:]=(.5*n)[...,None]
    # 窗：石套或木框、窗洞、玻璃、棂子，都有深浅
    def window(self,x,y0,y1,half,frame,cols=2,rows=3,sill=STONE,shutter=None,top='flat',open_=None,trim=2.,recess=.5,glass=GLASS):
        r=self.r
        if trim:
            if top=='flat':
                self.box(x-half-trim,y0-1,x+half+trim,y1+trim+.6,sill,.13)
                self.box(x-half-trim-1,y1+trim+.2,x+half+trim+1,y1+trim+2,sill*1.05,.3)
            else:self.arch(x,y0-1,half+trim,y1+trim,sill,.13,point=.55 if top=='point' else 0)
        dim=glass*r.uniform(.7,1.25)
        if top=='flat':self.box(x-half,y0,x+half,y1,frame,-.62*recess)
        else:self.arch(x,y0,half,y1,frame,-.62*recess,point=.55 if top=='point' else 0)
        a=half-1.1
        for i in range(cols):
            for j in range(rows):
                l=x-a+2*a*i/cols+.38;q=x-a+2*a*(i+1)/cols-.38
                b=y0+1.1+(y1-y0-2.2)*j/rows+.38;t=y0+1.1+(y1-y0-2.2)*(j+1)/rows-.38
                pane=(self.x>l)&(self.x<q)&(self.y>b)&(self.y<t)
                if top!='flat':
                    s=y1-half*(1.55 if top=='point' else 1)
                    pane&=((self.x-x)**2+(np.maximum(0,self.y-s)/(1.55 if top=='point' else 1))**2)<a*a
                sky=.75+.6*(self.y-y0)/(y1-y0)+r.uniform(-.12,.12)
                self.c[pane]=(dim*sky[...,None])[pane];self.m[pane]=0;self.z[pane]=-recess;self.lamp[pane]=1
        self.box(x-half-trim-1.4,y0-2.6,x+half+trim+1.4,y0-.2,sill*1.08,.42)
        if shutter is not None:
            w=half*.92;state=r.random() if open_ is None else open_
            for sgn in (-1,1):
                if state<.18:u=x+sgn*half*.5;k=half*.5;z=-.1;self.lampoff(x,y0,y1,half)
                else:u=x+sgn*(half+trim+w*.5);k=w*.5;z=.22
                tone=shutter*r.uniform(.88,1.1)
                self.box(u-k,y0,u+k,y1,tone,z)
                for yy in np.arange(y0+2,y1-1.5,2.2):self.box(u-k+.8,yy,u+k-.8,yy+.9,tone*.72,z-.05)
    def lampoff(self,x,y0,y1,half):self.lamp[round(y0*S):round(y1*S),max(0,round((x-half)*S)):round((x+half)*S)]=0
    def door(self,x,half,top,color,frame=STONE,arch=False,leaves=1,step=True,light=True,trim=2.6):
        if arch:
            self.arch(x,0,half+trim,top+trim,frame,.16);self.arch(x,0,half,top,color*.55,-.7)
            self.box(x-half+.8,0,x+half-.8,top-half-1,color,-.6)
        else:
            self.box(x-half-trim,0,x+half+trim,top+trim,frame,.16);self.box(x-half-trim-1,top+trim-.4,x+half+trim+1,top+trim+1.6,frame*1.06,.34)
            self.box(x-half,0,x+half,top,color*.5,-.7);self.box(x-half+.8,0,x+half-.8,top-(9 if light else 1),color,-.6)
            if light:self.box(x-half+1,top-8,x+half-1,top-1,GLASS,-.75,lamp=1)
        for k in range(1,leaves):
            u=x-half+2*half*k/leaves;self.box(u-.4,0,u+.4,top-2,color*.5,-.7)
        for y0,y1 in ((5,top*.36),(top*.42,top*.72)):
            for k in range(leaves):
                l=x-half+2*half*k/leaves+2;q=x-half+2*half*(k+1)/leaves-2
                if q-l>2:self.box(l,y0,q,y1,color*.8,-.68)
        if step:self.box(x-half-3,0,x+half+3,2.4,STONE*.9,.5)
    def rail(self,x,y0,y1,half,color,gap=2.4,z=.55,cap=True):
        self.box(x-half,y0-1.6,x+half,y0,color*1.2,z)
        for u in np.arange(x-half+.6,x+half,gap):self.box(u,y0,u+.7,y1,color,z)
        if cap:self.box(x-half,y1-1.1,x+half,y1,color*1.15,z+.05)
    def lattice(self,x0,y0,x1,y1,color,gap=2.6,back=DARK,bar=1.2,z=-.12,lamp=.7):
        self.box(x0,y0,x1,y1,back,-.4,lamp=lamp)
        for u in np.arange(x0,x1,gap):self.box(u,y0,min(x1,u+bar),y1,color*self.r.uniform(.9,1.08),z)
        for y in (y0,(y0+y1)*.5-.6,y1-1.2):self.box(x0,y,x1,y+1.2,color*.9,z+.04)
    def band(self,y0,y1,color,z=.3,wall=0.):self.box(0,y0,W,y1,color,z,wall)
    def post(self,x,color,half=1.8,z=.24,y0=0,y1=H):self.box(x-half,y0,x+half,y1,color,z)
    def finish(self):
        # 洞口里和挑出物下面的积影按深浅算；窗台下挂雨痕，墙根返潮
        z=self.z
        near=gaussian_filter(z,(3.2*S,2.6*S),mode=('nearest','wrap'))-z
        ao=np.clip(1-.62*np.clip(near,0,.8),.3,1)
        lip=np.clip(np.roll(z,2*S,0)-z,0,.6)          # y 向上：上面挑出来的压着下面
        cast=np.clip(gaussian_filter(np.roll(z,-2*S,0),(1.6*S,.8*S),mode=('nearest','wrap'))-z,0,.8)
        ao*=1-.34*cast
        sill=np.zeros_like(z);ledge=(z>.36)
        run=np.maximum.accumulate(ledge[::-1]*1.,0)[::-1]
        dist=np.zeros(z.shape[1]);streak=np.maximum(0,self.noise(30,.9))
        for row in range(z.shape[0]-1,-1,-1):
            dist=np.where(ledge[row],1.,dist*.985);sill[row]=dist
        wash=self.m*run*sill*streak
        c=self.c*ao[...,None]*(1-.11*np.clip(wash,0,2))[...,None]
        if self.role<2:
            damp=np.clip(1-self.y/22+.22*self.noise(3,7),0,1)*self.m
            c*=1-damp[...,None]*np.array((.2,.23,.27),'f')
        def shrink(a,k):
            a=a.reshape(a.shape[0]//k,k,a.shape[1]//k,k,*a.shape[2:]);return a.mean((1,3))
        small=np.dstack([shrink(c,S),shrink(self.m,S)])
        smooth=gaussian_filter(z,.7*S,mode=('nearest','wrap'))
        gx=(np.roll(smooth,-S,1)-np.roll(smooth,S,1));gy=np.gradient(smooth,axis=0)*2*S
        deep=np.dstack([shrink(np.clip(.5-.55*gx,0,1),2*S),shrink(np.clip(.5-.55*gy,0,1),2*S),
                        shrink(np.clip(-z*1.25,0,1),2*S),shrink(self.lamp,2*S)])
        pack=lambda a:np.rint(np.clip(a[::-1],0,1)*255).astype('u1')      # 图的第一行是楼顶
        return pack(small),pack(deep)

def bays():return [BAY*(k+.5) for k in range(4)]
def sheet(style,role):
    s=Sheet(style,role);r=s.r;g0,g1,u0,u1,gable,side=(role==k for k in range(6))
    street=role<2;X=bays()
    pick=lambda *a:rgb(r.choice(a))
    if style==1:                        # 泰晤士河边：砖墙、白木直推窗、木铺面
        s.ground('brick')
        if g1:
            wood=rgb('4b3a2c');s.band(0,H-14,wood,.12);s.band(H-15,H-9,wood*1.3,.6)
            for k,x in enumerate(X):
                if k==2:s.door(x,10,62,rgb('3e4a3c'),wood*1.2,trim=1.6)
                else:s.window(x,24,72,24,wood*1.35,6,4,wood*1.2,trim=1)
        elif gable:
            for x in X[1:3]:s.window(x,18,58,10,WHITE,2,3)
        elif side:s.window(X[1],30,68,9,WHITE,2,3,trim=1.4)
        else:
            for k,x in enumerate(X):
                if g0 and k==1:s.door(x,11,66,rgb('34463c'),WHITE)
                else:s.window(x,24 if street else 18,78 if street else 70,12 if u0 or street else 11,WHITE,3,5 if not u1 else 4)
            s.band(H-5,H,STONE,.35)
    elif style==2:                      # 阿姆斯特丹：窄楼、大十字窗、下半截绿窗板、吊货门
        s.ground('brick');green=rgb('3f5a43') if role!=3 else rgb('7a3328')
        if gable:
            s.box(W/2-17,6,W/2+17,72,STONE,.13)
            s.box(W/2-14,6,W/2+14,69,green,-.25)
            for y in (22,38,54):s.box(W/2-14,y,W/2+14,y+1.4,green*.6,-.3)
            s.box(W/2-.6,6,W/2+.6,69,green*.45,-.3)
            for x in (W/2-52,W/2+52):s.window(x,14,48,9,WHITE,2,3,trim=1.6)
        elif side:
            s.window(X[2],34,68,9,WHITE,2,3,trim=1.2)
        else:
            for k,x in enumerate(X):
                lo,hi=(20,82) if street else (15,76)
                if street and k==(1 if g0 else 2):
                    s.door(x,12,70,rgb('2f4a3b'),WHITE);continue
                s.window(x,lo,hi,16.5,WHITE,4,6,trim=1.6)
                s.box(x-17,lo+(hi-lo)*.47,x+17,lo+(hi-lo)*.53,WHITE,-.05)
                if role in (0,3) or k%2:
                    for sg in (-1,1):s.box(x+sg*22.6-4.6,lo,x+sg*22.6+4.6,lo+(hi-lo)*.48,green*r.uniform(.9,1.1),.2)
            s.band(H-4,H,STONE*.97,.32)
            if street:s.band(0,11,rgb('8d8a80'),.2)
    elif style==3:                      # 波罗的海：抹灰或红砖，小窗成对，石拱大门
        s.ground('brick' if role in (1,4) else 'plaster')
        if gable:
            for x in X:s.arch(x,8,15,78,rgb('caa77a'),-.2);s.window(x,14,48,8,WHITE,2,3,trim=0)
        elif side:s.window(X[1],32,64,8,WHITE,2,3,trim=1.4)
        else:
            for k,x in enumerate(X):
                if street and k==1:s.door(x,16,76,rgb('4f3a2a'),STONE,True,2);continue
                for d in (-10.5,10.5):s.window(x+d,26 if street else 22,72,7.8,WHITE,2,4,trim=1.2)
            s.band(H-5,H,STONE,.3)
            if street:s.band(0,12,rgb('8f897b'),.2)
    elif style==4:                      # 法国、西弗兰德：石墙，灰蓝窗板
        s.ground('stone');blue=rgb('6f8290')
        if gable:s.window(W/2,16,54,10,WHITE,2,4,shutter=blue)
        elif side:s.window(X[2],30,66,9,WHITE,2,4)
        else:
            for k,x in enumerate(X):
                if street and k==2:s.door(x,14,76,rgb('41505a'),STONE,g1,2);continue
                if g1 and k%2==0:s.arch(x,0,21,76,STONE,.12);s.arch(x,0,18,73,DARK*1.3,-.8,.4);s.box(x-18,0,x+18,24,rgb('5d4632'),-.4);continue
                s.window(x,20 if not street else 26,76,11,WHITE,2,5,shutter=blue if role!=3 else rgb('8b8a7a'))
            s.band(H-5,H,STONE*1.05,.36)
    elif style in (5,12,19,18):         # 伊比利亚和它的海外城：灰泥墙、阳台门、拱门
        s.ground('plaster')
        shut={5:'4d6a55',12:'6d4a33',19:'4a6b62',18:'5c7a63'}[style];shut=rgb(shut);ir=IRON if style in (5,18) else rgb('5a3f2b')
        if gable:s.window(W/2,22,54,8,WHITE,2,3,trim=2)
        elif side:
            s.window(X[1],34,66,8,shut,2,3,trim=1.5)
            if r.random()<.6:s.window(X[3],40,62,6,shut,2,2,trim=1)
        elif g1:
            for k,x in enumerate(X):
                s.arch(x,0,25,80,STONE,.18);s.arch(x,0,21,76,DARK*1.2,-1.,.45)
                s.box(x-20,0,x+20,26,rgb(('8a5d38','6e4a30','9c7a4a','5d4030')[k]),-.85)
            s.band(H-9,H-5,STONE,.4)
        elif g0:
            for k,x in enumerate(X):
                if k==1:s.door(x,14,74,rgb('5c3f28'),STONE,True,2)
                elif k==3:s.window(x,34,72,10,shut,2,3,shutter=shut)
                else:
                    s.window(x,36,68,9,shut,1,1,trim=2.4)
                    s.rail(x,34,70,11,ir,3,.3,False)
            s.band(0,13,rgb('b8a27c') if style!=12 else rgb('b9694a'),.14)
        else:
            for k,x in enumerate(X):
                if u0 or k%2==0:
                    s.window(x,8,76,11,shut,2,5,shutter=shut if u0 else None,open_=.6)
                    s.rail(x,7,32,19,ir)
                    s.box(x-20,3,x+20,6.5,STONE*.9,.85)
                else:s.window(x,26,72,10,shut,2,4,shutter=shut)
            s.band(H-6,H,STONE,.42)
    elif style==6:                      # 意大利：玫瑰和赭色灰泥，尖拱窗排，绿窗板
        s.ground('plaster');green=rgb('4e6a50')
        if gable or side:s.window(X[1 if side else 2]-(0 if side else 32),28,66,8,WHITE,2,3,trim=1.8,shutter=green if side else None)
        elif g1:
            for x in X:s.arch(x,0,26,84,STONE*1.05,.2);s.arch(x,0,21,79,DARK*1.15,-1.,.4)
        elif g0:
            for k,x in enumerate(X):
                if k==1:s.door(x,14,76,rgb('4b3525'),STONE,True,2)
                else:s.window(x,30,68,11,rgb('4a3a2c'),3,3,trim=2.4);s.rail(x,29,69,11,IRON,3.4,.2,False)
            s.band(0,15,STONE*.9,.2)
        else:
            if u0:
                for k,x in enumerate(X):
                    if k in (1,2):
                        for d in (-13,13):s.window(x+d,10,82,9.6,rgb('6b4a36'),2,5,STONE*1.06,top='point',trim=2.6)
                    else:s.window(x,14,78,10.5,rgb('6b4a36'),2,5,STONE*1.06,top='round',trim=2.4,shutter=green,open_=.8)
                s.box(BAY+3,7,3*BAY-3,10,STONE,.8);s.rail(2*BAY,10,27,BAY-4,STONE*1.02,4.2,.7)
            else:
                for x in X:s.window(x,18,72,10.5,rgb('6b4a36'),2,4,STONE,shutter=green)
            s.band(H-5,H,STONE,.4)
    elif style==7:                      # 奥斯曼：底层毛石，楼层木板和格窗
        if street:s.ground('stone')
        else:s.ground('plank' if role!=5 else 'plaster')
        wood=rgb('5b3d2a')
        if gable:s.window(W/2,20,50,8,wood,2,2,wood)
        elif side:s.window(X[1],30,64,8,wood,2,2,wood,trim=1.5)
        elif g1:
            for k,x in enumerate(X):
                s.box(x-26,0,x+26,74,wood,.1);s.box(x-23,16,x+23,70,DARK*1.2,-.8,lamp=.4);s.box(x-23,0,x+23,18,wood*1.35,-.1)
                for y,cc in ((20,'b0713c'),(30,'8d8a4a')):s.box(x-20,y,x+20,y+6,rgb(cc),-.5)
        elif g0:
            for k,x in enumerate(X):
                if k==2:s.door(x,14,72,rgb('5a3a26'),STONE*.9,True,2)
                elif k%2==0:s.window(x,48,74,7,wood,2,2,STONE*.9,trim=1.6)
        else:
            for k,x in enumerate(X):
                s.window(x,20,78,13,wood*1.25,2,5,wood*1.45,trim=2.2)
                s.lattice(x-13,20,x+13,48,wood*1.7,3,DARK*1.2,1.1,-.1)
                s.post(x-BAY/2,wood*1.15,2.2,.2)
            s.band(0,6,wood*1.1,.35);s.band(H-6,H,wood,.4)
    elif style in (8,9,10):             # 北非、红海、海湾：白灰或土墙，窗少，雕门、木格挑窗
        s.ground({8:'plaster',9:'stone',10:'mud'}[style]);wood=rgb({8:'35605c',9:'5a3b26',10:'6b4629'}[style])
        if style==9:s.c[:]=.5+(s.c-.5)*.6
        if gable or side:
            for x in X[::3]:s.window(x,54,70,4.6,DARK,1,1,STONE,trim=.8,recess=.7)
        elif street:
            for k,x in enumerate(X):
                if k==(1 if g0 else 2) or (g1 and k==0):
                    s.box(x-21,0,x+21,82,STONE*(1.08 if style!=10 else .9),.14)
                    s.arch(x,0,15.5,73,STONE*.8,-.1);s.arch(x,0,13,70,wood,-.65)
                    s.box(x-.5,0,x+.5,68,wood*.5,-.7)
                    for y in range(8,54,9):s.box(x-11,y,x+11,y+1.3,wood*1.35,-.6)
                elif g1:s.box(x-20,20,x+20,60,DARK*1.2,-.8,lamp=.4);s.box(x-21,60,x+21,63,wood,.2);s.box(x-20,0,x+20,20,STONE*.8,.1)
                elif k==3:s.window(x,56,74,5,DARK,1,1,STONE,trim=.8,recess=.7)
        else:
            for k,x in enumerate(X):
                if (k+role)%2==0:
                    if u0 and style!=8:
                        s.box(x-19,12,x+19,80,wood,.6);s.lattice(x-17,24,x+17,74,wood*1.6,3.1,DARK*1.3,1.3,.5)
                        s.box(x-21,79,x+21,83,wood*1.3,.9);s.box(x-15,6,x+15,12,wood*.7,.35)
                    else:s.window(x,26,66,8.5,wood,2,3,STONE*1.06,top='round',trim=2.4,recess=.7)
                elif r.random()<.6:s.window(x,54,70,4.6,DARK,1,1,STONE,trim=.8,recess=.7)
            s.band(H-4,H,STONE*(1.05 if style!=10 else .85),.25)
    elif style==11:                     # 马拉巴尔、孟加拉：红土石墙、木廊、直棂窗
        s.ground('plaster');wood=rgb('6a452c')
        if gable:s.lattice(W/2-46,8,W/2+46,52,wood*1.3,4,DARK,1.8,-.1)
        elif side:s.window(X[2],30,62,9,wood,4,1,wood*1.2,trim=1.6)
        else:
            for k,x in enumerate(X):
                if street and k==1:s.door(x,14,70,rgb('5a3820'),wood*1.2,False,2,light=False)
                else:s.window(x,24,70,13,wood*1.1,6,1,wood*1.3,trim=2,shutter=wood*1.35 if u1 else None)
                if not g0:s.post(x-BAY/2,wood*1.2,2.6,.4)
            if g1 or u0:s.rail(W/2,4,26,W/2,wood*1.1,3.4,.45)
    elif style==13:                     # 马来群岛：木板、编席、撑窗，离地
        s.ground('upright' if role in (0,2,4) else 'woven');wood=rgb('5b3f29')
        if gable:
            for x in X:s.post(x,wood,1.6,.2)
            s.lattice(W/2-30,20,W/2+30,40,wood*1.3,5,DARK,2,-.1)
        else:
            for k,x in enumerate(X):
                s.post(x-BAY/2,wood*1.15,2.6,.4)
                if street and k==1:s.box(x-13,0,x+13,72,DARK*1.2,-.7,lamp=.5);s.box(x-13,0,x-1,72,wood*1.4,-.4)
                elif side and k!=2:continue
                else:
                    s.box(x-16,28,x+16,62,DARK*1.2,-.7,lamp=.6);s.rail(x,28,42,16,wood*1.3,3.4,-.1)
                    s.box(x-18,60,x+18,68,wood*1.7,.8)
            for y in (0,20,H-7):s.band(y,y+3.4,wood,.3)
    elif style==14:                     # 荷兰海外商站：白灰墙、大木窗、绿板
        s.ground('plaster');green=rgb('46604a')
        if gable:s.window(W/2,12,52,11,WHITE,2,4,shutter=green,open_=.8)
        elif side:s.window(X[1],28,68,10,WHITE,2,4,trim=1.6)
        else:
            for k,x in enumerate(X):
                if street and k==(1 if g0 else 2):s.door(x,14,76,green*.85,WHITE,False,2)
                else:s.window(x,18,76,14,WHITE,4,6,trim=2,shutter=green if (k+role)%2 else None,open_=.8)
            s.band(H-5,H,WHITE*.94,.36)
            if street:s.band(0,10,rgb('9a8f7f'),.16)
    elif style==15:                     # 江南：粉墙、黑木门板、花窗
        s.ground('plaster');wood=rgb('4a3327');red=rgb('6d4232')
        if gable:s.window(W/2,34,56,7,wood,3,3,rgb('8a8678'),trim=1.8)
        elif side:
            s.window(X[2],42,64,8,wood,4,3,rgb('9a968a'),trim=1.6)
        elif g0 or g1:
            s.band(0,H,wood*.9,.02)
            for k,x in enumerate(X):
                s.post(x-BAY/2,red,2.6,.5)
                if k==(1 if g0 else 3):s.box(x-24,0,x+24,76,DARK*1.1,-.9,lamp=.6);s.box(x-24,0,x+24,20,wood*1.5,-.1);s.box(x-24,20,x+24,23,wood*1.9,.1)
                elif g1:
                    for j in range(6):s.box(x-28+j*9.4,2,x-28+j*9.4+8.6,74,wood*r.uniform(1.15,1.6),-.1)
                else:
                    for j in range(4):
                        a=x-28+j*14;s.box(a,0,a+13,76,red*r.uniform(.9,1.1),-.1)
                        s.lattice(a+1.4,30,a+11.6,72,red*1.35,2.6,rgb('b9ab8c')*.7,.9,-.12,1)
            s.band(76,82,red*1.1,.3);s.band(82,H,rgb('d8d0bd'),.05)
        else:
            s.band(0,6,red,.35)
            for k,x in enumerate(X):
                s.post(x-BAY/2,red,2.2,.35)
                for j in range(4):
                    a=x-28+j*14;s.box(a,8,a+13,30,red*r.uniform(.85,1.05),-.05)
                    s.lattice(a+1,32,a+12,76,red*1.3,2.6,rgb('b9ab8c')*.65,.9,-.12,1)
            s.band(H-8,H,red*.95,.3)
    elif style==16:                     # 日本町屋：细木格、虫笼窗；土藏白墙
        wood=rgb('5a4331');s.ground('plank' if street else 'plaster')
        if gable or side:
            s.ground('plaster')
            if side:s.box(0,0,W,40,rgb('5d4a3a'),.12);[s.box(u,0,u+1.2,40,rgb('3f3128'),.18) for u in range(0,W,12)]
            else:s.window(W/2,26,46,7,DARK,1,1,rgb('d9d3c4'),trim=2.4,recess=.8)
        elif street:
            for k,x in enumerate(X):
                s.post(x-BAY/2,wood*.9,2.2,.35)
                if k==(1 if g0 else 2):
                    s.box(x-27,0,x+27,70,DARK,-.9,lamp=.7)
                    cloth=rgb('34495e') if g0 else rgb('7a4a35')
                    for j in range(4):s.box(x-26+j*13.2,46,x-26+j*13.2+12,69,cloth*r.uniform(.9,1.1),.1)
                else:s.lattice(x-28,8,x+28,70,wood*1.5,2.9,DARK*1.2,1.5,-.05,.8)
            s.band(0,7,rgb('77716a'),.2);s.band(70,76,wood,.4);s.band(76,H,rgb('ded6c4'),0)
        else:
            c=rgb('e4dccb') if u0 else rgb('6b5340')
            s.band(0,H,c,0)
            for k,x in enumerate(X):
                if u0:s.lattice(x-24,26,x+24,66,rgb('d5ccb8'),4.2,DARK*1.3,2.1,-.05,.7)
                else:s.lattice(x-28,18,x+28,74,wood*1.6,2.9,DARK*1.2,1.4,-.05,.8)
                s.post(x-BAY/2,wood,1.9,.25)
            s.band(0,5,wood,.35);s.band(H-6,H,wood,.35)
    elif style==17:                     # 朝鲜、琉球：木柱白壁、纸窗、石台基
        s.ground('plaster');wood=rgb('6b4a33')
        if gable:s.post(W/2,wood,2,.2)
        else:
            for k,x in enumerate(X):
                s.post(x-BAY/2,wood,2.8,.4)
                if side:continue
                if street and k==(1 if g0 else 2):
                    s.box(x-27,10,x+27,72,DARK*1.3,-.7,lamp=.5);s.box(x-27,10,x+27,18,wood*1.4,.3)
                elif k%2==0 or not street:
                    for d in (-11,11):s.box(x+d-10.4,20,x+d+10.4,70,rgb('d9cdb0'),-.1,lamp=1);s.lattice(x+d-10,21,x+d+10,69,wood*1.25,4.4,rgb('d9cdb0'),.9,-.08,1)
            s.band(H-10,H-4,wood,.4);s.band(42,45,wood,.3) if side else None
            if street:s.band(0,11,rgb('918b7f'),.3)
    elif style==21:                     # 日本城郭：白灰墙、竖格窗、黑下见板、箭眼
        s.ground('plaster');wood=rgb('3b332d')
        if g0 or g1 or u1:
            s.box(0,0,W,30 if u1 else 40,wood,.14)
            for u in np.arange(0,W,8):s.box(u,0,u+1,30 if u1 else 40,wood*.7,.2)
        if not (gable or side):
            for k,x in enumerate(X):
                if g1 and k==1:s.box(x-26,0,x+26,68,wood*1.6,.2);s.box(x-23,0,x+23,64,rgb('6a4d35'),-.5);s.box(x-.6,0,x+.6,64,wood,-.5)
                elif k%2==0:s.lattice(x-15,46,x+15,74,rgb('d9d2c2'),5.2,DARK*1.2,2.4,-.06,.8)
                else:s.box(x-2.2,50,x+2.2,66,DARK,-.8)
        elif gable:s.lattice(W/2-12,20,W/2+12,42,rgb('d9d2c2'),5.2,DARK*1.2,2.4,-.06,.5)
        s.band(H-5,H,rgb('cfc8b8'),.3)
    elif style==22:                     # 教堂：大门、高窗、钟口、钟面、玫瑰窗、扶壁
        s.ground('stone');lead=rgb('39434c')
        if g0:
            for k in (1,):
                x=W/2;s.arch(x,0,38,90,STONE*1.05,.25,point=.4);s.arch(x,0,31,82,STONE*.8,-.2,point=.4);s.arch(x,0,25,74,DARK*1.2,-.8,point=.4)
                s.box(x-20,0,x+20,42,rgb('5b3d28'),-.7);s.box(x-.6,0,x+.6,42,DARK,-.8)
            for x in (BAY*.4,W-BAY*.4):s.arch(x,8,11,60,STONE,.1);s.arch(x,8,8.5,57,STONE*.7,-.3)
        elif g1:
            for x in X:
                s.arch(x,6,19,94,STONE*1.06,.18,point=.5);s.window(x,8,90,15.5,STONE*.95,3,7,top='point',trim=0,recess=.8,glass=lead)
        elif u0:
            for x in (BAY*1.1,BAY*2.9):
                s.arch(x,8,33,92,STONE*1.06,.2);s.arch(x,8,27,86,DARK,-1.)
                for y in range(12,70,7):s.box(x-26,y,x+26,y+3.2,rgb('6e6250'),-.5)
        elif u1:
            r0=np.hypot(s.x-W/2,s.y-48);s.paint(r0<40,STONE*1.05,.2);s.paint(r0<35,rgb('1f3a52'),.1);s.paint((r0<33)&(r0>30),rgb('c9a24c'),.15)
            for h in range(12):
                a=h*np.pi/6;s.paint(np.hypot(s.x-W/2-26*np.sin(a),s.y-48-26*np.cos(a))<2.3,rgb('d8b560'),.15)
            s.box(W/2-1.4,48,W/2+1.4,74,rgb('d8b560'),.2);s.box(W/2,46.6,W/2+17,49.4,rgb('d8b560'),.2)
        elif gable:
            r0=np.hypot(s.x-W/2,s.y-46);s.paint(r0<34,STONE*1.06,.2);s.paint(r0<28,lead,-.7,lamp=.7)
            for h in range(8):
                a=h*np.pi/4;s.paint((abs((s.x-W/2)*np.cos(a)+(s.y-46)*np.sin(a))<1.3)&(r0<28),STONE,-.2)
            s.paint((r0<9)&(r0>6),STONE,-.2)
        if not (gable or g0 or u1):s.band(0,4,STONE,.35);s.band(H-5,H,STONE*1.05,.4)
        for x in (0,W):s.box(x-5,0,x+5,H,STONE*.98,.4)
    elif style==23:                     # 市政厅、宫殿：基座条石、长窗、壁柱、檐部
        s.ground('stone' if street else 'plaster')
        if gable:
            s.band(0,6,STONE*1.06,.4);r0=np.hypot((s.x-W/2)/1.4,s.y-36);s.paint(r0<24,STONE*1.05,.25);s.paint(r0<20,rgb('8c7a56'),.1)
        elif side:
            for x in X[::2]:s.window(x,18,72,10,WHITE,2,4)
        else:
            for k,x in enumerate(X):
                if g1:s.arch(x,0,24,84,STONE*1.06,.2);s.arch(x,0,20,80,DARK*1.2,-1.,.4)
                elif g0 and k==1:s.door(x,16,78,rgb('4a3a2a'),STONE*1.06,True,2)
                else:
                    s.window(x,20,80,12,WHITE,2,6,STONE*1.06,trim=3)
                    if not street:
                        for sg in (-1,1):s.paint((abs(s.x-x-sg*0)<17)&(s.y>84)&(s.y<92-.5*abs(s.x-x)),STONE*1.08,.4)
                if not street:s.box(x-BAY/2-4,0,x-BAY/2+4,H-7,STONE*1.05,.32);s.box(x-BAY/2-6,H-12,x-BAY/2+6,H-7,STONE*1.1,.45);s.box(x+BAY/2-4,0,x+BAY/2+4,H-7,STONE*1.05,.32)
            s.band(H-7,H,STONE*1.06,.55);s.band(0,3,STONE,.4)
    elif style==25:                     # 闽南：花岗岩裙堵、红砖墙、白石条窗、凹进去的大门；铺面是木板门
        s.ground('brick');gran=rgb('b9b2a2');wood=rgb('5a3a2a');red=rgb('8a3a2a')
        if gable:s.box(W/2-6,30,W/2+6,46,gran,.15);s.box(W/2-4,32,W/2+4,44,DARK,-.6)
        elif side:
            s.band(0,24,gran,.08)
            s.window(X[2],40,62,8,gran,4,1,gran*1.08,trim=1.6)
        elif g1:
            s.band(0,H,wood*.8,0)
            for k,x in enumerate(X):
                s.post(x-BAY/2,red,2.8,.5)
                if k in (1,2):s.box(x-28,0,x+28,72,DARK*1.1,-.9,lamp=.7);s.box(x-28,0,x+28,24,wood*1.5,-.1);s.box(x-26,24,x+26,31,rgb(('b0713c','7d8a4a')[k-1]),.05)
                else:
                    for j in range(6):s.box(x-28+j*9.4,2,x-28+j*9.4+8.6,72,wood*r.uniform(1.15,1.6),-.1)
            s.band(72,79,red,.35);s.band(79,H,rgb('c9b28e'),.05)
        else:
            s.band(0,26,gran,.08);s.band(26,29,gran*1.1,.2)
            for k,x in enumerate(X):
                if street and k==1:
                    s.box(x-26,0,x+26,82,gran*.95,-.25);s.box(x-13,0,x+13,68,wood*.6,-.8);s.box(x-12,0,x+12,66,red,-.7);s.box(x-.6,0,x+.6,66,wood*.5,-.75)
                    s.box(x-19,14,x-15.5,62,rgb('a8322a'),-.2);s.box(x+15.5,14,x+19,62,rgb('a8322a'),-.2);s.box(x-14,70,x+14,78,rgb('3a2a22'),-.1);s.box(x-11,72,x+11,76,rgb('c9a24c'),-.05)
                else:
                    s.box(x-14.5,40,x+14.5,74,gran*1.12,.18);s.box(x-12,42.5,x+12,71.5,DARK*1.2,-.5,lamp=.7)
                    for u in np.arange(x-11,x+11,4.4):s.box(u,42.5,u+2.2,71.5,gran*1.12,-.05)
            s.band(H-9,H-3,rgb('d8c9a8'),.3)
    elif style==24:                     # 中式殿阁：红柱、隔扇、额枋彩画
        s.ground('plaster');red=rgb('8f3528');wood=rgb('6a3a28')
        if not gable:
            for k,x in enumerate(X):
                if side:
                    if k==1:s.window(x,34,60,9,wood,4,3,rgb('b7a98c'),trim=1.5)
                    continue
                for j in range(4):
                    a=x-27+j*13.5;s.box(a,0,a+12.6,30,wood*r.uniform(.95,1.1),-.1);s.lattice(a+1.2,30,a+11.4,68,red*1.1,2.7,rgb('c9b58a')*.7,1.,-.12,1)
                for d in (-BAY/2,BAY/2):s.box(x+d-4,0,x+d+4,H-16,red,.5)
            s.band(H-22,H-14,rgb('2f5f58'),.4);s.band(H-14,H-10,rgb('b98a3a'),.45);s.band(H-10,H,rgb('34506b') if u0 else rgb('2f5f58'),.5)
    else:                               # 20 西非等：泥墙、矮门
        s.ground('mud');wood=rgb('5a3f28')
        if gable:pass
        else:
            for k,x in enumerate(X):
                if street and k==1:s.box(x-14,0,x+14,66,wood,.1);s.box(x-11,0,x+11,63,DARK*1.1,-.8,lamp=.4)
                elif not side and k==3:s.window(x,40,58,7,DARK,2,1,wood,trim=1.4,recess=.7)
                s.post(x-BAY/2,wood*1.1,1.6,.2)
    return s.finish()

def one(k):return sheet(k//ROLES+1,k%ROLES)
if __name__=='__main__':
    from multiprocessing import Pool
    from buildkit import ASSETS
    with Pool(6) as pool:done=pool.map(one,range(STYLES*ROLES))
    # 原件；压缩、装箱在 pack/mesh.py
    (ASSETS/'fronts.rgba').write_bytes(b''.join(a.tobytes() for a,b in done))
    (ASSETS/'frontdeep.rgba').write_bytes(b''.join(b.tobytes() for a,b in done))
