"""海面实物的网格：海豚、美人鱼、三丛礁石。先写成距离场，再取等值面；颜色和光泽直接涂在顶点上。
身子沿 x 轴放平，头在 0、尾在 1，y 朝上；游动时由着色器把它弯到脊柱上。礁石以米计。
输出 assets/omen.bin：五段（起点、个数、索引起点、索引个数），顶点 28 字节：位置、法线、颜色＋光泽。"""
from pathlib import Path
import numpy as np
work=Path(__file__).resolve().parents[1]
def smin(a,b,k):
    h=np.clip(.5+.5*(b-a)/k,0,1);return b*(1-h)+a*h-k*h*(1-h)
def ell(p,c,r):
    q=(p-np.array(c))/np.array(r);k=np.linalg.norm(q,axis=-1);g=np.linalg.norm(q/np.array(r),axis=-1)
    return k*(k-1)/np.maximum(g,1e-6)
def cap(p,a,b,ra,rb):
    a,b=np.array(a,float),np.array(b,float);d=b-a;t=np.clip(((p-a)@d)/(d@d),0,1)
    return np.linalg.norm(p-a-t[...,None]*d,axis=-1)-(ra+(rb-ra)*t)
def plate(p,o,u,v,chord,thick):
    """鳍：o 起，沿 u 伸出，v 是弦向。chord(s) 给前后缘，thick 是根部半厚。"""
    o,u,v=(np.array(x,float) for x in (o,u,v));n=np.cross(u,v);n/=np.linalg.norm(n);q=p-o;L=np.linalg.norm(u);s=q@(u/L)/L;c=q@(v/np.linalg.norm(v));h=q@n
    t=np.clip(s,0,1);a,b=chord(t);mid,half=(a+b)/2,np.maximum((b-a)/2,1e-3);w=np.clip((c-mid)/half,-1.4,1.4)
    body=np.abs(h)-thick*(1-.72*t)*np.sqrt(np.clip(1-np.minimum(np.abs(w),1)**2,.02,1));edge=(np.abs(w)-1)*half
    return np.maximum(np.maximum(body,edge*.8),np.maximum(-s*L,(s-1)*L))
def profile(x,at,v):return np.interp(x,at,v)
def smooth(a,b,x):t=np.clip((x-a)/(b-a),0,1);return t*t*(3-2*t)
def nets(f,lo,step):
    """等值面：每个跨面的格子一个顶点，取各穿越点的平均。"""
    s=f<0;n=np.array(f.shape);acc=np.zeros((*(n-1),3));num=np.zeros(n-1)
    for ax in range(3):
        a=[slice(None)]*3;b=[slice(None)]*3;a[ax]=slice(0,-1);b[ax]=slice(1,None);fa,fb=f[tuple(a)],f[tuple(b)];cross=s[tuple(a)]!=s[tuple(b)];t=np.where(cross,fa/np.where(cross,fa-fb,1),0)
        o=[k for k in range(3) if k!=ax]
        for i in (0,1):
            for j in (0,1):
                sl=[slice(None)]*3;sl[o[0]]=slice(i,n[o[0]]-1+i);sl[o[1]]=slice(j,n[o[1]]-1+j);c=cross[tuple(sl)];q=np.zeros((*c.shape,3));q[...,ax]=t[tuple(sl)];q[...,o[0]]=i;q[...,o[1]]=j;acc+=q*c[...,None];num+=c
    on=num>0;idx=-np.ones(on.shape,int);idx[on]=np.arange(on.sum());v=(np.argwhere(on)+acc[on]/num[on][:,None])*step+lo;tri=[]
    for ax in range(3):
        a=[slice(1,-1)]*3;b=[slice(1,-1)]*3;a[ax]=slice(0,-1);b[ax]=slice(1,None);sa,sb=s[tuple(a)],s[tuple(b)];c=np.argwhere(sa!=sb);o=[k for k in range(3) if k!=ax];g=c.copy();g[:,o[0]]+=1;g[:,o[1]]+=1
        def at(i,j):
            q=g.copy();q[:,o[0]]-=i;q[:,o[1]]-=j;return idx[tuple(q.T)]
        k=np.stack([at(1,1),at(0,1),at(0,0),at(1,0)],1);flip=sa[tuple(c.T)]^(ax==1);k[~flip]=k[~flip][:,::-1];tri+=[k[:,[0,1,2]],k[:,[0,2,3]]]
    return v,np.concatenate(tri)
def solid(field,lo,hi,step,paint):
    lo,hi=np.array(lo,float),np.array(hi,float);n=np.ceil((hi-lo)/step).astype(int)+1;g=np.stack(np.meshgrid(*[lo[k]+np.arange(n[k])*step for k in range(3)],indexing='ij'),-1)
    v,t=nets(field(g),lo,step);e=step*.6;grad=np.stack([field(v+e*d)-field(v-e*d) for d in np.eye(3)],-1);grad/=np.maximum(np.linalg.norm(grad,axis=1,keepdims=True),1e-9)
    c=np.clip(paint(v,grad),0,1);out=np.zeros(len(v),[('p','<f4',3),('n','<f4',3),('c','u1',4)]);out['p'],out['n'],out['c']=v,grad,np.round(c*255);return out,t.astype('<u4')
rng=np.random.default_rng(1700)
def noise3(p,seed):
    """格点噪声。"""
    r=np.random.default_rng(seed).random((32,32,32));i=np.floor(p).astype(int);f=p-i;f=f*f*(3-2*f);o=0
    for a in (0,1):
        for b in (0,1):
            for c in (0,1):o=o+r[(i[...,0]+a)%32,(i[...,1]+b)%32,(i[...,2]+c)%32]*np.where(a,f[...,0],1-f[...,0])*np.where(b,f[...,1],1-f[...,1])*np.where(c,f[...,2],1-f[...,2])
    return o-.5
# ---------- 海豚：真豚的比例，体长 1，最粗处在三分之一 ----------
def dolphin(p):
    x,y,z=p[...,0],p[...,1],p[...,2]
    r=profile(x,[.02,.055,.085,.12,.18,.26,.36,.46,.58,.70,.80,.88,.94,.97],[.013,.017,.022,.046,.069,.086,.092,.088,.071,.049,.031,.019,.013,.008]);w=profile(x,[0,.1,.2,.4,.7,.9,1],[1,1,.96,.93,.80,.52,.5])
    mid=profile(x,[0,.08,.13,.2,.4,.7,1],[-.022,-.018,-.004,.002,0,.006,.004]);d=np.hypot((y-mid),z/w)-r;d=np.maximum(d,np.maximum(.022-x,x-.965))*.8
    d=smin(d,ell(p,(.108,.012,0),(.036,.030,.032)),.022)
    d=smin(d,plate(p,(.435,.070,0),(.100,.108,0),(1,0,0),lambda t:(-.060*(1-t)-.006*t,.058*(1-t)**1.7+.012),.010),.018)
    q=p.copy();q[...,2]=np.abs(z)
    d=smin(d,plate(q,(.235,-.040,.052),(.110,-.070,.085),(1,-.2,0),lambda t:(-.034*(1-t),.034*(1-t)**.8+.006),.010),.012)
    return smin(d,plate(q,(.930,.002,0),(.050,0,.135),(1,0,0),lambda t:(-.040*(1-t)+.002,.040*(1-t)**1.5+.016*(1-np.exp(-t*8))-.012*(t<.05)),.009),.014)
def dolphinPaint(v,n):
    x,y=v[:,0],v[:,1];z=np.abs(v[:,2]);line=.030-.020*smooth(.25,.45,x)+.045*smooth(.55,.8,x)+.006*np.sin(x*40);back=smooth(line-.016,line+.014,y);belly=smooth(-.032,-.055,y)*(1-smooth(.62,.78,x))
    c=np.array([.50,.575,.62])*(1-back[:,None])+np.array([.205,.265,.32])*back[:,None];c=c*(1-belly[:,None])+np.array([.80,.80,.77])*belly[:,None]
    fin=np.maximum(smooth(.085,.10,y)*(x>.33),np.maximum(smooth(.095,.11,z),smooth(.90,.93,x)));c=c*(1-fin[:,None])+np.array([.175,.23,.28])*fin[:,None]
    eye=np.exp(-((x-.128)**2+(y+.004)**2)/.006**2);c*=1-.8*eye[:,None];return np.concatenate([c,np.full((len(v),1),.85)],1)
# ---------- 美人鱼：头到尾梢 2.3 米。长发披在身前，腰以下是鱼 ----------
def maid(p,parts=False):
    q=p.copy();q[...,2]=np.abs(p[...,2]);x,y,z=p[...,0],p[...,1],q[...,2]
    head=smin(ell(p,(.062,.004,0),(.050,.042,.034)),ell(p,(.082,-.020,0),(.026,.022,.022)),.02)
    skin=smin(head,cap(p,(.10,-.002,0),(.135,.002,0),.017,.020),.014)
    chest=smin(ell(p,(.190,0,0),(.066,.036,.062)),cap(q,(.150,.004,.050),(.158,.004,.074),.020,.021),.03);waist=smin(chest,ell(p,(.275,0,0),(.07,.030,.044)),.04);skin=smin(skin,waist,.02)
    arm=smin(cap(q,(.160,.002,.078),(.245,-.020,.112),.018,.0145),cap(q,(.245,-.020,.112),(.318,-.066,.098),.0145,.0095),.012);arm=smin(arm,ell(q,(.340,-.080,.092),(.022,.007,.011)),.01);skin=smin(skin,arm,.012)
    r=profile(x,[.29,.36,.42,.52,.64,.76,.86,.92],[.030,.052,.060,.056,.043,.028,.016,.010]);tail=np.maximum(np.hypot(y,p[...,2]/1.08)-r,np.maximum(.30-x,x-.93))*.85
    tail=smin(tail,plate(q,(.890,0,0),(.095,0,.120),(1,0,0),lambda t:(-.045*(1-t)+.010*t,.055*(1-t)**1.4+.030*np.sin(np.pi*np.clip(t,0,1))+.004),.010),.02)
    tail=smin(tail,plate(p,(.47,.045,0),(.09,.052,0),(1,0,0),lambda t:(-.050*(1-t),.050*(1-t)+.01),.006),.012)
    wave=.006*np.sin(x*70+4*p[...,2]/.05)+.004*np.sin(x*31+p[...,2]*90)
    hair=smin(ell(p,(.052,.014,0),(.056,.046,.043)),ell(p,(.16,.036,0),(.120,.026,.056)),.03);hair=smin(hair,ell(p,(.29,.046,0),(.10,.018,.050)),.03);hair=smin(hair,cap(q,(.075,-.004,.036),(.225,-.036,.030),.016,.017),.02)+wave
    hair=np.maximum(hair,-ell(p,(.070,-.044,0),(.040,.036,.027)))
    return (skin,tail,hair) if parts else smin(np.minimum(skin,hair),tail,.012)
def maidPaint(v,n):
    skin,tail,hair=maid(v,True);x,y=v[:,0],v[:,1];ring=np.arctan2(v[:,2],y);scale=.5+.5*np.sin(x*330+3.14*(np.floor(ring*7)%2))*np.cos(ring*21);c=np.tile(np.array([.86,.66,.55]),(len(v),1));g=np.full(len(v),.45)
    low=smooth(.25,.33,x+.02*np.cos(ring*3));arm=(np.abs(v[:,2])>.064)&(x<.372);bodice=smooth(.150,.165,x+.012*np.cos(v[:,2]*70))*smooth(.245,.225,x);t=np.where(arm,0,np.maximum(np.maximum(low,bodice)*(hair>0),(tail<skin)&(x>.3)));base=np.array([.055,.255,.235])*(.65+.7*scale[:,None])+np.array([.16,.13,.03])*(scale[:,None]**3)*(y<0)[:,None];fin=smooth(.90,.97,x);base=base*(1-fin[:,None])+np.array([.14,.36,.34])*fin[:,None]
    c=c*(1-t[:,None])+base*t[:,None];g=g*(1-t)+.95*t;h=hair<np.minimum(skin,tail)-.001;lock=.75+.35*np.sin(x*31+v[:,2]*160);c[h]=(np.array([.235,.095,.040])*lock[:,None])[h];g[h]=.6
    eye=np.exp(-((x-.066)**2+(np.abs(v[:,2])-.014)**2)/.0045**2)*(y<-.02);lip=np.exp(-(((x-.090)/.005)**2+(v[:,2]/.010)**2))*(y<-.03);c*=1-.75*eye[:,None];c=c*(1-.6*lip[:,None])+np.array([.62,.20,.17])*.6*lip[:,None];return np.concatenate([c,g[:,None]],1)
# ---------- 礁石：被浪削尖的黑岩，几根立着、几块露头 ----------
def reef(seed):
    r=np.random.default_rng(seed);stones=[]
    for k in range(9):
        a=r.random()*6.283;d=0 if k==0 else 5+13*r.random();h=(9.5+4*r.random()) if k==0 else 1.2+6.5*r.random()**1.6;w=(4.6 if k==0 else 2.2+3.0*r.random());stones.append((np.array([d*np.cos(a),0,.7*d*np.sin(a)]),h,w,r.random()*6.283,.25+.3*r.random()))
    def field(p):
        out=np.full(p.shape[:-1],1e3)
        for c,h,w,a,lean in stones:
            q=p-c;y=q[...,1];t=np.clip((y+5)/(h+5),0,1);qx=q[...,0]-lean*np.maximum(y,0)*np.cos(a);qz=q[...,2]-lean*np.maximum(y,0)*np.sin(a);u,v=np.cos(a)*qx+np.sin(a)*qz,-np.sin(a)*qx+np.cos(a)*qz
            rr=w*(1.35-1.22*t**1.35);d=np.maximum(np.maximum(np.abs(u)*.80+np.abs(v)*.46,np.abs(v)*1.0),np.hypot(u,v)*.86)-rr;out=smin(out,np.maximum(d*.72,np.maximum(y-h,-5-y)),.7)
        big=noise3(p*np.array([.22,.10,.22])+7,seed)*3.0;strata=noise3(p*np.array([.16,1.15,.16])+3,seed+1)*1.25;fine=noise3(p*.95+11,seed+2)*.85;return out+big+strata+fine
    def paint(v,n):
        y=v[:,1];w=noise3(v*.7+5,seed+4);dry=smooth(3.0,6.5,y+3*w);c=np.array([.060,.058,.056])*(1-dry[:,None])+np.array([.185,.170,.150])*dry[:,None];weed=smooth(1.9,.4,y+1.6*w);c=c*(1-weed[:,None])+np.array([.050,.066,.028])*weed[:,None]
        guano=smooth(.75,.95,n[:,1])*smooth(4.5,7,y)*smooth(-.1,.2,w);c=c*(1-.7*guano[:,None])+np.array([.62,.60,.55])*.7*guano[:,None];return np.concatenate([c*(1+.9*w[:,None]),(.80-.62*dry)[:,None]],1)
    return solid(field,(-24,-5.5,-20),(24,17,20),.42,paint)
def bake():
    forms=[solid(dolphin,(-.02,-.20,-.21),(1.06,.24,.21),.0070,dolphinPaint),solid(maid,(-.03,-.14,-.16),(1.05,.14,.16),.0052,maidPaint)]+[reef(s) for s in (5,23,41)]
    head=np.array([len(forms)]+[0]*3,'<u4').tobytes();rows=[];pts=tri=0
    for v,t in forms:rows.append((pts,len(v),tri,t.size));pts+=len(v);tri+=t.size
    out=work/'assets/omen.bin';out.write_bytes(head+np.array(rows,'<u4').tobytes()+b''.join(v.tobytes() for v,_ in forms)+b''.join(t.tobytes() for _,t in forms));print([(len(v),t.size//3) for v,t in forms],out.stat().st_size)
if __name__=='__main__':bake()
