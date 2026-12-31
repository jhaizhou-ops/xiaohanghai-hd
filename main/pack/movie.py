"""人物动作 → 素材箱。一段动作 12 格一节，每节三路 HEVC（格式见 交接/素材格式.md 第四节，读取端是 pack.h 的 pack_movie_*）。
颜色路  1.5 倍，固有色
轮廓路  1.5 倍，亮度＝轮廓；两个色度＝皮肤、身形（都很平滑，几乎不占大小）
表面路  亮度上半＝法线 x，下半＝法线 y，分辨率另定"""
import json,struct,subprocess,tempfile
import numpy as np
from PIL import Image
from scipy.ndimage import distance_transform_edt
import box
GOP=12
up=lambda v,m:-(-v//m)*m
half=lambda v:(v[...,0::2,0::2]+v[...,1::2,0::2]+v[...,0::2,1::2]+v[...,1::2,1::2])/4
small=lambda v,s:np.stack([np.asarray(Image.fromarray(q).resize(s,Image.BOX)) for q in v])
def lay(R):
    """R：一段动作逐格 dict(x,y,w,h 1 倍取景框，四边都是双数；color 1.5 倍 RGBA；surface 1 倍 法线xy/皮肤/身形)，uint8。摆进同一个框。"""
    x0=min(r['x'] for r in R);y0=min(r['y'] for r in R);w=up(max(r['x']+r['w'] for r in R)-x0,16);h=up(max(r['y']+r['h'] for r in R)-y0,16);W,H=w*3//2,h*3//2
    C=np.zeros((len(R),H,W,4),np.float32);T=np.zeros((len(R),h,w,4),np.float32);T[...,:2]=.5
    for i,r in enumerate(R):
        x,y=r['x']-x0,r['y']-y0;assert not (x|y|r['w']|r['h'])&1,'取景框要取双数，不然放大 1.5 倍后错半个像素'
        C[i,y*3//2:(y+r['h'])*3//2,x*3//2:(x+r['w'])*3//2]=r['color']/255.;T[i,y:y+r['h'],x:x+r['w']]=r['surface']/255.
    a=C[...,3];mean=(C[...,:3]*a[...,None]).sum((0,1,2))/a.sum()
    for i in range(len(R)):          # 轮廓外 16 像素内延伸边色，再外渐变到平均色：看不见的地方不花码率，边上采样也不发黑
        d,j=distance_transform_edt(a[i]<.02,return_indices=True);t=np.clip(d/16,0,1)[...,None];C[i,...,:3]=C[i,j[0],j[1],:3]*(1-t)+mean*t
        d,j=distance_transform_edt(T[i,...,3]<.02,return_indices=True);t=np.clip(d/8,0,1)[...,None];T[i,...,:2]=T[i,j[0],j[1],:2]*(1-t)+.5*t
    return (x0,y0,w,h),C,T
def planes(C,T,scale):
    r,g,b=C[...,0],C[...,1],C[...,2];Y=.2126*r+.7152*g+.0722*b;n,h,w=T.shape[:3];W,H=C.shape[2],C.shape[1];size=(up(int(w*scale),8),up(int(h*scale),8))
    N=np.concatenate([T[...,0],T[...,1]] if scale==1 else [small(T[...,i],size) for i in (0,1)],1);z=np.full((n,N.shape[1]//2,N.shape[2]//2),.5,np.float32)
    return (Y,half((b-Y)/1.8556+.5),half((r-Y)/1.5748+.5)),(C[...,3],small(T[...,2],(W//2,H//2)),small(T[...,3],(W//2,H//2))),(N,z,z)
def encode(p,crf,look):
    """返回 (三条解码参数, [[(显示次序, 内容)…每格] …每节])。look：给眼睛看的那路保留观感优化，数据路不要。"""
    n,h,w=p[0].shape;q=lambda v:(np.clip(v,0,1)*1023+.5).astype('<u2').tobytes();raw=b''.join(q(v[i]) for i in range(n) for v in p)
    x=f'keyint={GOP}:min-keyint={GOP}:scenecut=0:open-gop=0:bframes=3:range=full:colormatrix=bt709:log-level=none:info=0'+('' if look else ':psy-rd=0:psy-rdoq=0')
    with tempfile.TemporaryDirectory() as d:
        f=d+'/a.mp4';r=subprocess.run(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','yuv420p10le','-s',f'{w}x{h}','-r','24','-i','-','-c:v','libx265','-pix_fmt','yuv420p','-preset','slow','-crf',str(crf),'-x265-params',x,'-tag:v','hvc1','-video_track_timescale','24',f],input=raw,capture_output=True);assert not r.returncode,r.stderr.decode()
        J=json.loads(subprocess.run(['ffprobe','-loglevel','error','-show_entries','packet=pts,size,pos,flags','-of','json',f],capture_output=True,check=True).stdout)['packets'];b=open(f,'rb').read()
    at=b.index(b'hvcC')+4+22;sets={}
    for _ in range(b[at]):
        kind=b[at+1]&63;k,=struct.unpack_from('>H',b,at+2);at+=3
        for _ in range(k):ln,=struct.unpack_from('>H',b,at+1);sets.setdefault(kind,b[at+3:at+3+ln]);at+=2+ln
    base=min(int(q['pts']) for q in J);out=[];assert len(J)==n
    for i,q in enumerate(J):
        if 'K' in q['flags']:assert i%GOP==0;out.append([])
        s=int(q['pts'])-base-(len(out)-1)*GOP;assert 0<=s<GOP;out[-1].append((s,b[int(q['pos']):int(q['pos'])+int(q['size'])]))
    return [sets[k] for k in (32,33,34)],out
TIER=(26,30,30,.5)          # 甜点，怎么定的见 素材格式.md
def move(name,R,tier=TIER):
    """tier：(颜色档, 轮廓档, 表面档, 表面分辨率)。R 按格号排好，每格另带 number 格号、soles [(列,行)…]"""
    assert [r['number'] for r in R]==sorted({r['number'] for r in R})
    b,C,T=lay(R);t=[encode(p,q,i==0) for i,(p,q) in enumerate(zip(planes(C,T,tier[3]),tier))]
    return name,len(R),b,[s for s,_ in t],[[g[k] for _,g in t] for k in range(len(t[0][1]))],[r['soles'] for r in R],[r['number'] for r in R]
mark=lambda t:t[0]|t[1]<<8|t[2]<<16|round(t[3]*100)<<24          # 档位记在目录段第 2 个数里
def write(path,moves,tier=TIER):
    head=8+40*len(moves);rows=b'';tail=b'';body=[];part=1
    for name,n,(x,y,w,h),sets,gops,soles,nums in moves:
        a=head+len(tail)
        for s in sets:q=b''.join(struct.pack('<H',len(v))+v for v in s);q+=b'\0'*(-len(q)%4);tail+=struct.pack('<I',len(q))+q
        c=head+len(tail);e=[0]
        for s in soles:e.append(e[-1]+len(s))
        q=struct.pack(f'<{n+1}I',*e)+struct.pack(f'<{up(n,2)}H',*nums,*[0]*(n%2))+b''.join(struct.pack('<2h',*p) for s in soles for p in s);tail+=q
        rows+=struct.pack('<16sHHhhHHIII',name.encode(),n,GOP,x,y,w,h,part,a,c);part+=3*len(gops)
        for g in gops:
            for f in g:body.append(struct.pack('<I',len(f))+b''.join(struct.pack('<I',s<<24|len(v)) for s,v in f)+b''.join(v for _,v in f))
    book=struct.pack('<II',len(moves),mark(tier))+rows+tail
    return box.write(path,box.BYTES,0,0,[(i,0,0,0,0,b) for i,b in enumerate([book]+body)])
def read(path):
    """write 的反过来：(档位, {动作名: 那一段})。补动作时，没变的段原样搬，不重编。"""
    P=[q[5] for q in box.read(path)[3]];b=P[0];n,t=struct.unpack_from('<II',b);out={}
    for i in range(n):
        name,k,_,x,y,w,h,part,a,c=struct.unpack_from('<16sHHhhHHIII',b,8+40*i);name=name.rstrip(b'\0').decode();sets=[]
        for _ in range(3):
            ln,=struct.unpack_from('<I',b,a);e=a+4;v=[]
            for _ in range(3):m,=struct.unpack_from('<H',b,e);v.append(b[e+2:e+2+m]);e+=2+m
            sets.append(v);a+=4+ln
        e=struct.unpack_from(f'<{k+1}I',b,c);c+=4*(k+1);nums=list(struct.unpack_from(f'<{k}H',b,c));c+=2*up(k,2);q=np.frombuffer(b,'<i2',2*e[-1],c).reshape(-1,2).tolist();gops=[]
        for g in range(-(-k//GOP)):
            r=[]
            for f in P[part+3*g:part+3*g+3]:
                m,=struct.unpack_from('<I',f);z=struct.unpack_from(f'<{m}I',f,4);at=4+4*m;v=[]
                for u in z:v.append((u>>24,f[at:at+(u&0xffffff)]));at+=u&0xffffff
                r.append(v)
            gops.append(r)
        out[name]=(name,k,(x,y,w,h),sets,gops,[q[e[i]:e[i+1]] for i in range(k)],nums)
    return t,out
