"""三艘终极船的船壳：model/legend/<return|dutch|king>{,_far,_war}.vtx/.idx/.json（_war 还有 .seal/.rings）。legend.py [船名…]，再跑 pack/mesh.py。
骨架是 29、5、15 型的：会动的零件、炮、帆、索一个不动，名字和关节照旧，引擎、海战、船厂都当它是那一型。
旧船的船头船尾装饰拿掉，换上这里造的和雕件（界面/终极/雕 → 上好色的 .fig）；新顶点只往后加，naval34 的封板和桅环下标不乱。
顶点 24 字节：位置 3f，颜色|材质<<24|关节<<28，uv 2f。材质 0 木 1 船板 2 铁 3 索 5 帆 13 描金彩漆。雕件的 uv 是法线和露出，见 figure/carved.h。"""
import ast,json,re,shutil,struct,subprocess,sys,tempfile
from math import *
from pathlib import Path
import numpy as np
M=Path(__file__).resolve().parent;O=M/'legend';O.mkdir(exist_ok=True);雕=M.parents[1]/'界面/终极/雕/成'
T=np.dtype([('p','3f4'),('s','u4'),('uv','2f4')])
class Ship:
    def __init__(s,base,kind):                                  # kind：'' 近，'_far' 远，'_war' 海战
        f=M/f'naval34/{base}Open' if kind=='_war' else M/f'{base}{kind}Open';s.kind=kind;s.far=kind=='_far';s.src=f
        r=lambda e:Path(f'{f}{e}')
        s.v=np.fromfile(r('.vtx'),T);s.i=np.fromfile(r('.idx'),'<u4');s.rows=json.loads(r('.json').read_text());s.add=[];s.n=len(s.v);s.new=[]
    def drop(s,*names):
        s.rows=[x for x in s.rows if not any(x[0].startswith(n) for n in names)]
    def tag(s,old,new):
        for x in s.rows:
            if x[0]==old:x[0]=new
    def dye(s,name,c):                                          # 底船留下的零件换颜色。c：一个数；[(到多高, 颜色)…] 从低到高；dict(底=颜色, 条=颜色, 数=几条, 竖=1) 是帆上的条纹
        for x in s.rows:
            if not x[0].startswith(name):continue
            t=s.i[x[2]:x[2]+x[3]].reshape(-1,3);a=s.v[t].copy();m=a['s'][:,0]>>24&15;y=a['p'][:,:,1].mean(1)
            if isinstance(c,dict):
                用=np.isin(m,(4,5,6));u=a['uv'][:,:,0 if c.get('竖',1) else 1].mean(1);u=u-np.floor(u) if (np.abs(u)<=1.001).all() else u;新=np.where((np.floor(np.clip(u,0,.9999)*c['数']).astype(int)%2)==1,c['条'],c['底']) if c.get('条') is not None else np.full(len(t),c['底'])
            else:
                用=np.isin(m,(0,1,11,13) if name in('Caravel Gun deck','Caravel Shutter') else (0,1,13));新=np.full(len(t),c if isinstance(c,int) else c[-1][1])
                if not isinstance(c,int):
                    for h,q in reversed(c):新=np.where(y<h,q,新)
                    明=(a['s'][:,0]&255)/255.;明=明/max(1e-6,np.median(明[用])) if 用.any() else 明;k=np.clip(明,.75,1.25);新=sum((np.clip((新>>b&255)*k,0,255).astype('u4')<<b) for b in(0,8,16))
            a['s'][用]=(a['s'][用]&0xff000000)|np.asarray(新,'u4')[用][:,None];n=len(s.v);s.v=np.concatenate([s.v,a.reshape(-1)]);k=len(s.i);s.i=np.concatenate([s.i,np.arange(n,n+a.size,dtype='<u4')]);x[2]=k
    def spread(s,号,桅,宽,高):                                    # 底船哪张帆太小就放大：绕着桅放宽，从帆脚往上放高；索跟着帆走，钉在甲板上的那头不动
        r=[x for x in s.rows if x[0] in(f'Caravel Course {号}',f'Caravel Haul {号}')];脚=min(float(s.v['p'][s.i[x[2]:x[2]+x[3]],1].min()) for x in r if 'Course' in x[0]);底=min(float(s.v['p'][s.i[x[2]:x[2]+x[3]],1].min()) for x in r)
        for x in r:用,i=np.unique(s.i[x[2]:x[2]+x[3]],return_inverse=True);a=s.v[用].copy();y=a['p'][:,1];k=np.clip((y-底)/(脚-底),0,1);a['p'][:,0]=桅+(a['p'][:,0]-桅)*(1+(宽-1)*k);a['p'][:,1]=np.where(y>脚,脚+(y-脚)*高,y);n=len(s.v);s.v=np.concatenate([s.v,a]);x[2]=len(s.i);s.i=np.concatenate([s.i,(i.ravel()+n).astype('<u4')])
    def extra(s,列,根):                                         # 添的桅：照跟着的那组（桅、帆、索）缩放一份，uv.x 加 1024×第几根，着色器照原来那组转、收、倒，再放回来（caravel.inc 的 nine）
        for k,(j,x,y,sx,sy,z) in enumerate(列,1):
            名=re.compile(r'Caravel (Standing gear|Standing timber|Truck pennant|Bamboo|Battened canvas|Sheet spans|Course|Haul|Upper) (stays |starboard )?%d(\.|$)'%j);组=[(r[0],r[1],s.v,s.i[r[2]:r[2]+r[3]],r[4:]) for r in s.rows if 名.match(r[0])]+[(n,31,v,i,[-1]) for n,v,i in s.new if 名.match(n)]
            for n,fit,v,i,尾 in 组:
                用,i2=np.unique(i,return_inverse=True);a=v[用].copy();a['p']=(a['p']-[根[j][0],根[j][1],0])*[sx,sy,sx]+[x,y,z];a['uv'][:,0]+=1024*k;at=len(s.v);s.v=np.concatenate([s.v,a]);b=len(s.i);s.i=np.concatenate([s.i,(i2.ravel()+at).astype('<u4')]);s.rows.append([n,fit,b,len(i2),*尾])
        撞=0;一=re.compile(r'Caravel (Standing|Truck|Bamboo|Battened|Sheet|Course|Haul|Upper)')
        for r in s.rows:
            if 一.match(r[0]):continue
            v=s.v[s.i[r[2]:r[2]+r[3]]];撞+=int(((v['s']>>28<=8)&(v['uv'][:,0]>900)&(v['uv'][:,1]>-900)).sum())
        if 撞:print('  RED 有',撞,'个顶点会被当成添的桅')
    def verts(s,name):                                          # 一件零件用到的顶点号
        return np.unique(np.concatenate([s.i[x[2]:x[2]+x[3]] for x in s.rows if x[0].startswith(name)] or [np.zeros(0,'<u4')]))
    def part(s,name,tri,shade,uv=None):                         # tri：n×3×3 点，shade：标量或逐点
        tri=np.asarray(tri,'f4').reshape(-1,3);a=np.zeros(len(tri),T);a['p']=tri;a['s']=shade;a['uv']=0 if uv is None else np.asarray(uv,'f4').reshape(-1,2)
        s.put(name,a,np.arange(len(a),dtype='<u4'))
    def put(s,name,a,idx):
        w,back=np.unique(a.view('V24').ravel(),return_inverse=True);a=w.view(T);s.new.append((name,a,back.ravel()[idx].astype('<u4')))
    def cull(s):                                                # 看不见的面不要：杆件插进墙里那截、贴着船板的背面。只清我们造的，底船的件一个不动
        量=M.parents[1]/'交接/未完/性能与稳定性/藏面/藏面.cpp';t=Path(tempfile.mkdtemp());exe=Path(tempfile.gettempdir())/f'uw4_hidden_{int(量.stat().st_mtime)}'
        if not exe.exists():subprocess.check_call(['clang++','-O3','-ffast-math','-std=c++17',str(量),'-o',str(exe)])
        动=re.compile(r'Shutter|Cargo|Infill|Standing|Haul|Course|Upper|pennant|ensign|jib|anvas|Bamboo|Sheet|Rudder|Watch|Oar|staff|Battery|moving|Removable|Rebates');P=[];G=[]
        for k,(name,v,i) in enumerate([(x[0],s.v,s.i[x[2]:x[2]+x[3]]) for x in s.rows]+s.new):
            q=v[i].reshape(-1,3);j=q['s'][:,0]>>28;P.append(q['p'].reshape(-1,9));G.append(np.where((j==0)&(not 动.search(name)),0,1+k*16+j))      # 0 组是钉死的船身，谁都挡得住；会动的只挡自己
        np.concatenate(P).astype('<f4').tofile(t/'v.f32');np.concatenate(G).astype('<i4').tofile(t/'grp.i32');subprocess.check_call([str(exe),str(t),'0' if s.kind=='_war' else '1'],stdout=subprocess.DEVNULL)      # 战损那份会翻，四面八方都算
        看=np.fromfile(t/'vis.u8','u1');shutil.rmtree(t);at=sum(x[3] for x in s.rows)//3;少=0
        for k,(name,v,i) in enumerate(s.new):
            n=len(i)//3;ok=看[at:at+n]>0;at+=n
            if 'Legend' not in name or 'legs' in name:continue
            p=v['p'][i].reshape(-1,3,3).astype(float);大=np.linalg.norm(np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0]),axis=1)*.5>.12      # 大片的只抽查了四个点，留着
            ok|=大;少+=int((~ok).sum());i=i.reshape(-1,3)[ok].ravel();用,i=np.unique(i,return_inverse=True);s.new[k]=(name,v[用],i.ravel().astype('<u4'))
        print('  看不见的',少)
    def write(s,stem):
        v=[s.v];rows=[];i=[];at=0;n=len(s.v)
        for x in s.rows:i.append(s.i[x[2]:x[2]+x[3]]);rows.append([x[0],x[1],at,x[3],*x[4:]]);at+=x[3]
        for name,a,idx in s.new:v.append(a);i.append(idx+n);rows.append([name,31,at,len(idx),-1]);n+=len(a);at+=len(idx)
        o=O/(stem+s.kind);v=np.concatenate(v);i=np.concatenate(i)
        if s.kind!='_war':用,i=np.unique(i,return_inverse=True);v=v[用];i=i.ravel();n=len(v)      # 海战那份的封板、桅环认下标，不能动
        v.tofile(f'{o}.vtx');i.astype('<u4').tofile(f'{o}.idx');Path(f'{o}.json').write_text(json.dumps(rows,ensure_ascii=False,indent=1))
        if s.kind=='_war':[Path(f'{o}{e}').write_bytes(Path(f'{s.src}{e}').read_bytes()) for e in('.seal','.rings')]
        print(o.name,'三角',at//3,'其中新加',sum(len(x[2]) for x in s.new)//3,'顶点',n)
    # —— 造东西的几样 ——
    def box(s,name,c,h,shade,turn=0.):
        c=np.array(c,float);h=np.array(h,float);u=np.array([[-1,-1],[1,-1],[1,1],[-1,1]],float);o=[]
        for a in range(3):
            for k in(-1,1):
                q=np.zeros((4,3));q[:,a]=k;q[:,(a+1)%3]=u[:,0];q[:,(a+2)%3]=u[:,1];q=q[::k];q=q*h;o+=[q[[0,1,2]],q[[0,2,3]]]
        o=np.array(o)
        if turn:t=np.radians(turn);o=o@np.array([[cos(t),sin(t),0],[-sin(t),cos(t),0],[0,0,1]])
        s.buf.append((name,o+c,shade))
    def tube(s,name,pts,r,shade,n=8):                           # pts 一条折线，r 每点粗细
        pts=np.asarray(pts,float);r=np.broadcast_to(np.asarray(r,float),len(pts));d=np.gradient(pts,axis=0);d/=np.maximum(np.linalg.norm(d,axis=1),1e-9)[:,None];rings=[]
        for p,t,w in zip(pts,d,r):
            a=np.cross(t,[0,0,1] if abs(t[2])<.85 else [1,0,0]);a/=np.linalg.norm(a);b=np.cross(t,a);k=np.arange(n)*2*pi/n;rings.append(p+w*(np.cos(k)[:,None]*a+np.sin(k)[:,None]*b))
        o=[];R=np.array(rings);k=np.arange(n);j=(k+1)%n
        for a,b in zip(R[:-1],R[1:]):o.append(np.stack([a[k],b[k],b[j]],1));o.append(np.stack([a[k],b[j],a[j]],1))
        for e,q in((R[0],1),(R[-1],-1)):
            c=e.mean(0);o.append(np.stack([np.broadcast_to(c,e.shape),e[k],e[j]],1)[:,::q])
        s.buf.append((name,np.concatenate(o),shade))
    def flush(s):
        for name in dict.fromkeys(b[0] for b in s.buf):
            t=[(b[1],b[2]) for b in s.buf if b[0]==name];s.part(name,np.concatenate([a for a,_ in t]),np.concatenate([np.full(a.size//3,c,'u4') for a,c in t]))
        s.buf=[]
    buf=[]
    def carve(s,name,f,at,size,lean=0.,yaw=0.,wide=1.,mark=-9000.):         # 雕件：.fig 高 1、朝 +X、底面 y=0
        b=(雕/f'{f}.fig').read_bytes();n=struct.unpack('<4I',b[4:20]);o=20;V=np.dtype([('p','3f4'),('n','2u2'),('c','4u1')])
        if s.far:o+=n[0]*20+n[1]*12
        nv,nt=(n[2],n[3]) if s.far else n[:2];a=np.frombuffer(b,V,nv,o);q=np.frombuffer(b,'<u4',nt*3,o+nv*20)
        e=a['n']/2047.5-1;N=np.c_[e,1-np.abs(e).sum(1)];w=N[:,2]<0;N[w,:2]=(1-np.abs(N[w,1::-1]))*np.where(N[w,:2]>=0,1,-1)
        c,k=cos(radians(lean)),sin(radians(lean));L=np.array([[c,-k,0],[k,c,0],[0,0,1]]);c,k=cos(radians(yaw)),sin(radians(yaw));Y=np.array([[c,0,-k],[0,1,0],[k,0,c]]);R=L@Y
        p=a['p']*[1,1,wide]@R*size+np.array(at);N=N/[1,1,wide]@R;N/=np.abs(N).sum(1,keepdims=True);w=N[:,2]<0;E=N[:,:2].copy();E[w]=(1-np.abs(N[w,1::-1]))*np.where(N[w,:2]>=0,1,-1);E=np.round((E*.5+.5)*4095)
        z=np.zeros(nv,T);z['p']=p;C=a['c'].astype('u4');z['s']=0x0d000000|C[:,0]<<16|C[:,1]<<8|C[:,2];z['uv'][:,0]=E[:,0]*4096+E[:,1];z['uv'][:,1]=mark-C[:,3];s.put(name,z,q)
# 九根桅，船头到船尾：带它的那组（0 主、1 前、2 后）、桅位 x、甲板高、帆放宽、放高、左右错开。写进 model/nine.inc 给着色器用
九=[(1,15.6,7.5,.45,.43,.9),(1,12.6,6.2,.51,.63,-1.3),(1,9.4,5.1,.56,.86,1.5),(0,6.,4.5,.51,.84,-1.6),(0,2.4,4.5,.57,.96,.2),(0,-1.2,4.5,.53,.90,1.7),(2,-4.2,4.7,.70,1.20,-1.6),(2,-6.8,6.9,.61,.98,1.4),(2,-9.2,7.,.46,.76,-1.2)]
原桅={0:(0.,4.6),1:(11.5,5.1),2:(-11.5,6.9)}
def nine(s):
    远=Ship('trader','_far')
    for g in('Caravel Standing timber','Caravel Bamboo','Caravel Battened canvas','Caravel Sheet spans'):
        for j in 原桅:
            r=next(r for r in s.rows if r[0]==f'{g} {j}');s.rows.remove(r);q=远 if 'Bamboo' in g else s      # 竹撑九副，用粗一档的，省四万多三角
            if q is 远:r=next(r for r in q.rows if r[0]==f'{g} {j}')
            t=q.i[r[2]:r[2]+r[3]].reshape(-1,3)
            if s.far and 'Bamboo' in g:t=t[~np.isin(q.v['s'][t[:,0]]&0xffffff,(0xb5894e,0x382414,0x59412b))]      # 远看：桅箍、绑绳、绳子不到一个点粗，只留横竹
            if s.far and 'canvas' in g:                                                                          # 远看：帆布横向十格并成五格
                n0={}
                for x in np.unique(t):c=q.v[x];n0[(round(float(c['uv'][0]*10)),round(float(c['uv'][1]),3),int(c['s']))]=x
                并={x:n0.get((round(float(q.v[x]['uv'][0]*10))+1 if round(float(q.v[x]['uv'][0]*10))%2 else round(float(q.v[x]['uv'][0]*10)),round(float(q.v[x]['uv'][1]),3),int(q.v[x]['s'])),x) for x in np.unique(t)}
                t=np.vectorize(并.get)(t).astype('<u4');t=t[(t[:,0]!=t[:,1])&(t[:,1]!=t[:,2])&(t[:,0]!=t[:,2])]
            用,back=np.unique(t.ravel(),return_inverse=True);A=[];I=[];n=0
            for k,(组,x,y,sx,sy,z) in enumerate(九,1):
                if 组!=j:continue
                a=q.v[用].copy();a['p']=(a['p']-[原桅[j][0],原桅[j][1],0])*[sx,sy,sx]+[x,y,z];a['uv'][:,0]+=64*k;A.append(a);I.append(back.ravel()+n);n+=len(a)
            s.new.append((f'{g} {j}',np.concatenate(A),np.concatenate(I).astype('<u4')))
    (M/'nine.inc').write_text('// model/legend.py 写的。每根桅两行：桅位 x、甲板高、放宽、放高；左右错开、空、原来那组的桅位 x 和甲板高。前九根是宝船，往后是新船添的桅\nconstant float4 nineSteps[]={};')
def gilt(v,mark=-9235.,smooth=.55):                                                    # 走雕像那套旧金漆：法线写进 uv，和龙头是同一种金
    p=v['p'].reshape(-1,3,3).astype(float);n=np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0]);l=np.linalg.norm(n,axis=1);n/=np.maximum(l,1e-12)[:,None];c=p.mean(1);n*=np.where(n[:,2]*c[:,2]<0,-1,1)[:,None]      # 都朝船外
    key=np.round(v['p'].astype(float)*500).astype(np.int64);_,g=np.unique(key,axis=0,return_inverse=True);g=g.ravel();m=np.repeat(n*l[:,None],3,0);a=np.zeros((g.max()+1,3));np.add.at(a,g,m);a/=np.maximum(np.linalg.norm(a,axis=1),1e-12)[:,None];f=np.repeat(n,3,0);w=a[g]*smooth+f*(1-smooth)      # 半平半圆：鳞片有棱，身子不起方格
    w/=np.maximum(np.abs(w).sum(1),1e-9)[:,None];e=w[:,:2].copy();q=w[:,2]<0;e[q]=(1-np.abs(w[q,1::-1]))*np.where(w[q,:2]>=0,1,-1);e=np.round((e*.5+.5)*4095);v['uv'][:,0]=e[:,0]*4096+e[:,1];v['uv'][:,1]=mark
def ports(base):                                                # 底船每个炮窗的中心，右舷量
    s=Ship(base,'');o=[]
    for k in range(4):
        v=s.v['p'][s.verts(f'Caravel Rebates {k}')];v=v[v[:,2]>.5]
        if len(v):
            x=np.sort(v[:,0]);c=np.split(x,np.flatnonzero(np.diff(x)>.10)+1);o+=[(float(a.min()+a.max())/2,float(v[:,1].min()+v[:,1].max())/2) for a in c if np.ptp(a)>.3]
    return o
def groups(base):                                               # 同上，按炮组分开
    s=Ship(base,'');o=[]
    for k in range(4):
        v=s.v['p'][s.verts(f'Caravel Rebates {k}')];v=v[v[:,2]>.5];x=np.sort(v[:,0]);c=np.split(x,np.flatnonzero(np.diff(x)>.10)+1) if len(v) else []
        o.append([(float(a.min()+a.max())/2,float(v[:,1].min()+v[:,1].max())/2) for a in c if np.ptp(a)>.3])
    return o
def yard(base,file,far,ports=()):                                        # 造船的工具：caravel.py 前半段那套，换成 base 的船形；自己造的描金彩漆 uv.y=-7000，不再染色
    import types;sys.path.insert(0,str(M));sys.modules.setdefault('atlas41',types.SimpleNamespace(NEW=['line']))      # 只要船名，不去读制作表
    old=sys.argv;sys.argv=['caravel.py',base];e={'__file__':str(M/'caravel.py'),'__name__':'yard','far':far,'parts':{},'炮窗':ports,'组':groups(base)}
    exec(compile((M/'caravel.py').read_text().split('\ndef hull():')[0],'caravel.py','exec'),e);sys.argv=old
    f=e['Form'](base);e.update(form=f,side=f.side,depth=f.sheer);p=e['pack']
    def put(q,c,m,j,t):e['buf'].extend(p.pack(*q,(j<<28)|(m<<24)|c,*((0,-7000.) if m==13 and not j else t)))
    e['put']=put;[exec(compile((M/x).read_text(),x,'exec'),e) for x in('legend_kit.py',*(['legend_fit.py'] if '船=dict(' in (M/file).read_text() else []),file)];e['build']();e['parts']['封']=e['seal']() if 'seal' in e else None;e['parts']['站']=e['deck']() if 'deck' in e else None;e['parts']['帆']=e.get('帆');return e['parts']
新={ # 底船、造新件的脚本、底船上拿掉的、雕像（.fig、位置、大小、前倾、转、放宽、近看也用粗的）
'return':('trader','legend_return.py',('Caravel 04','Caravel Pilot','Caravel 05','Armor','Caravel Clad','Caravel Upper','Caravel Haul','Caravel Course','Ports 2'),[('20',(23.0,4.92,0),7.6,0,0,1.,0)]),
'dutch':('light','legend_dutch.py',('Caravel Square','Caravel Removable','Caravel Beakhead','Caravel Figure','Caravel Course 2.0','Caravel Haul 2.0','Caravel Upper 0.6','Caravel Haul 0.6','Armor','Caravel Clad','Ports 2','Ports 1'),[('23',(20.0,.1,0),9.6,0,0,.56,0)]),
'king':('line','legend_king.py',('Caravel 03','Caravel Removable stern','Caravel Fixed','Caravel Taffrail','Caravel Aft ensign','Caravel Figure','Caravel Course 2.0','Caravel Haul 2.0','Caravel Upper 2.6','Caravel Haul 2.6','Caravel Removable bow rail','Caravel Beakhead','Armor','Caravel Clad','Ports 2'),[('21',(20.5,2.9,0),7.0,-8,0,1.,0),('22',(-18.0,2.95,3.62),2.7,0,140,1.,0),('22',(-18.0,2.95,-3.62),2.7,0,-140,1.,0)]),
}
# 船厂卖的新船（play/shells）：每条一个 legend_<名>.py，开头写 船=dict(…)，自己的事全在里头说清，这边和着色器都不再为哪条船单写：
#   底 借哪一型的网格；去 底船上拿掉的零件（开头几个字）；雕 雕像 [(.fig, 位置, 大小, 前倾, 转, 放宽, 近看也用粗的)]；舵 要不要把底船装舵的那件里的舵单拎出来（写那件的开头几个字）
#   桨 dict(型=划法照哪一型, 距=隔多远一支, 中=正中那支的 x, 高, 宽=桨座离中线, 收=(每单位 x 平方收多少, 以哪为中), 翘=(每单位平方翘多少, 以哪为中, 多远起))；藏 桨手看不看得见
#   灯 (x, y, z) 船尾那对灯；硬帆 每根桅一串横竹的两头，脚本里的 帆；添桅 [(跟哪组走, x, 甲板高, 放宽, 放高, 左右错开)]；留雕=1 雕像是船板的一部分，装了船首像也不卸（figure 0 才卸）；放帆 {帆号:(放宽,放高)} 底船的帆太小时；断桅 硬帆是自己新造的，海战里断桅要记号；色 {零件开头: 颜色或函数}
船厂={}
for f in sorted(M.glob('legend_*.py')):
    t=f.read_text();m=re.search(r'^船=(dict\(.*?^\))',t,re.M|re.S)
    if not m:continue
    try:c=eval(m[1],{'dict':dict})
    except Exception as e:print('没读懂',f.name,'开头的 船：',e);continue
    船厂[f.stem[7:]]=c;新[f.stem[7:]]=(c['底'],f.name,tuple(c['去']),c.get('雕',[]))
def shade(k):                                                   # 遮挡图：和 ambient.py 一个法子，只算钉死的船身。旧船型那份带着它的舱棚，罩在新船上会有黑影
    from scipy.ndimage import gaussian_filter
    v=np.fromfile(O/f'{k}.vtx',T);x=np.fromfile(O/f'{k}.idx','<u4');a=np.zeros((96,128,256),'f4')
    for r in json.loads((O/f'{k}.json').read_text()):
        if r[0].startswith(('Battery','Caravel Upper','Caravel Course','Caravel Haul','Ports','Caravel Shutter')):continue
        q=v[x[r[2]:r[2]+r[3]]].reshape(-1,3);q=q[(q['s'][:,0]>>28==0)&(q['s'][:,0]>>24&15!=3)];p=(q['p']+[22,4,9])/.1875
        if not len(p):continue
        e=np.linalg.norm(p-np.roll(p,1,1),axis=2).max(1);lo=0
        for m in(1,2,4,8,16,32,64,128,256):
            c=p[(e>lo)&(e<=m)] if lo else p[e<=m];lo=m
            if not len(c):continue
            i,j=np.triu_indices(m+1);w=np.stack([i,j-i,m-j],1)/m
            for u in np.array_split(c,max(1,len(w)*len(c)//100000)):
                g=np.floor(w@u).reshape(-1,3).astype(int);g=g[((g>=0)&(g<[256,128,96])).all(1)];a.flat[np.unique(g@[1,256,256*128])]=1
    s=np.roll(gaussian_filter(a,1.19),-1,1)*.62+np.roll(gaussian_filter(a,3.8),-2,1)*.67;np.rint(np.clip(s*1.38,0,1)*255).astype('u1').tofile(O/f'{k}_ao.vol')
def table():                                                    # 所有新船的声明合成一张表：shells.metal.inc 给着色器，decks_shells.inc 给接舷。次序照 play/shells/shells.h
    有=re.findall(r'\{"(\w+)"',(M.parent/'play/shells/shells.h').read_text());板,桅=[],[];n=lambda *a:'float4('+','.join('%g'%x for x in a)+')';地=['{}'];根,竹=bamboo()
    for k in ['']+有:
        f=O/f'{k}_plan.json';q=json.loads(f.read_text()) if k in 船厂 else {}
        桨,灯,帆=q.get('桨') or {},q.get('灯') or (0,0,0),q.get('帆') or [];收,翘=桨.get('收',(0,0)),桨.get('翘',(0,0,0));起=[]
        for b in (帆+[[],[],[]])[:3]:起.append(len(根));根+=[n(*r) for r in b]
        添=len(桅)//2 if q.get('添桅') else -1;桅+=[x for m in q.get('添桅') or [] for x in m_row(m,船厂[k]['底'])]
        板.append('{%s,%s,%s,%s,uint4(%d,%d,%d,%d),uint4(%d,%d,%d,0)}'%(n(桨.get('距',0),桨.get('中',0),桨.get('高',0),桨.get('宽',0)),n(*收,0,0),n(*翘,0),n(*灯,0),桨.get('型',0),q.get('藏',0),bool(帆),9+添+1 if 添>=0 else 0,*起))
        if k:地.append(f'// {k}\n'+('{'+','.join('{%d,%d,%d}'%tuple(v) for v in q['站'])+'}' if q.get('站') else '{}'))
    (M/'shells.metal.inc').write_text('''// model/legend.py 写的，别手改。船厂卖的新船各自的桨座、灯、硬帆、添的桅，按船壳号（play/shells/shells.h）查，0 到 3 号空着
// oar 间距、正中的 x、高、离中线；tuck 往里收多少、以哪为中；lift 翘多少、以哪为中、多远起；lamp 船尾灯，x 为 0 照底船
// kind 划法照哪一型（0 没桨）、藏不藏桨手、有没有自己的硬帆、添的桅从 nineSteps 第几根起（0 没有）；batten 三根桅的横竹各从第几根起
struct ShellPlan{float4 oar,tuck,lift,lamp;uint4 kind,batten;};
// 硬帆船按船型查，不许写成一串 ?: ——坐实的是：英伟达 617 驱动把那种写法编错，29 型的桅位给成 28 型的（2026-12-30）。那几位玩家显卡停是不是因为它，还没坐实
// bambooOf 按船型号：用哪一行、补帆用哪块布（reedcloth.inc）；一行：三根桅的桅位，每根几格竹条（根数多一），竹条从 shellBatten 第几根起
struct BambooPlan{float4 mast;uint4 count,from;};
'''+竹+'''
constant ShellPlan shellPlans[]={
'''+',\n'.join(板)+'};\nconstant float4 shellBatten[]={'+','.join(根 or ['float4(0)'])+'};\n')
    t=(M/'nine.inc').read_text().split('constant float4 nineSteps[]={')[0];(M/'nine.inc').write_text(t+'constant float4 nineSteps[]={'+','.join([x for m in 九 for x in m_row(m,'trader')]+桅)+'};\n')
    (M/'decks_shells.inc').write_text('// model/legend.py 生成。换了船壳的船人站哪儿，次序同 play/shells/shells.h，全 0 的照骨架那一型（decks114.inc）\ninline constexpr short decksShell[][37][3]={'+',\n'.join(地)+'\n};\n')
def bamboo():                                                   # 四种底船的硬帆：竹条照 junk/coaster/trader/sue.inc 接成一串，新船的接在后头。返回：竹条、按船型查的两张表
    根=[];起={}
    for f in('junk','coaster','trader','sue'):
        for 名,身 in re.findall(r'constant float4 (\w+)\[\]=\{(.*?)\};',(M/f'{f}.inc').read_text(),re.S):起[名]=len(根);根+=re.findall(r'float4\([^)]*\)',身)
    行=((7,(-2.2,10.3,10.3),(8,6,6),('junkBatten0','junkBatten1','junkBatten1')),(8,(2.8,)*3,(7,)*3,('coasterBatten0',)*3),(9,(0,11.5,-11.5),(10,8,6),('traderBatten0','traderBatten1','traderBatten2')),(17,(-4.9,)*3,(8,)*3,('sueBatten1',)*3))      # 船型号、桅位、几格、哪一串。别的船型照头一行
    for _,_,格,串 in 行:
        for g,t in zip(格,串):assert min([v for v in 起.values() if v>起[t]]+[len(根)])-起[t]==g+1,(t,g)      # 每串正好比格数多一根
    号={h:i for i,(h,*_) in enumerate(行)};布={8:0,7:1,9:2}
    return 根,'constant uchar2 bambooOf[]={'+','.join('{%d,%d}'%(号.get(h,0),布.get(h,3)) for h in range(35))+'};\nconstant BambooPlan bambooPlans[]={'+','.join('{float4(%s,0),uint4(%s,0),uint4(%s,0)}'%(','.join('%g'%x for x in m),','.join(map(str,g)),','.join(str(起[t]) for t in 串)) for _,m,g,串 in 行)+'};'
def m_row(m,底):
    j,x,y,a,b,z=m;u,v=(原桅 if 底=='trader' else heels(底))[j];return ('float4(%s,%s,%s,%s)'%(x,y,a,b),'float4(%s,0,%s,%s)'%(z,round(u,3),round(v,3)))
def heels(底):                                                  # 底船三根桅的桅脚在哪：从桅杆那件量
    s=Ship(底,'');o={}
    for j in range(3):
        v=s.v['p'][s.verts(f'Caravel Standing gear {j}')];
        if len(v):v=v[(np.abs(v[:,2])<.45)&(v[:,1]>v[:,1].max()-3)];o[j]=(float(np.median(v[:,0])),4.6)
    return o
def 壳米(k):return float(re.search(r'\{"%s",\d+,([\d.]+)f'%k,(M.parent/'play/shells/shells.h').read_text())[1])      # 一格合几米
sys.path.insert(0,str(M.parent/'pack'));import slim as 瘦
def slim(o,少钉):                                                  # 写出来以后再瘦一遍，做法见 pack/slim.py
    环=Path(f'{o}.rings');v=np.fromfile(f'{o}.vtx',T);m=壳米(o.name.split('_')[0]);w,x,rows,g,_=瘦.slim(v,np.fromfile(f'{o}.idx','<u4'),json.loads(Path(f'{o}.json').read_text()),np.fromfile(环,'<u4') if 环.exists() else [],lambda n:0 if not 少钉 else (.07 if n.startswith('Battery') else .10)/m)
    w.tofile(f'{o}.vtx');x.tofile(f'{o}.idx');Path(f'{o}.json').write_text(json.dumps(rows,ensure_ascii=False,indent=1))
    if len(g):g.tofile(环)
    print('  瘦：三角剩',len(x)//3,'顶点',len(v),'→',len(w))
def build(k):
    底,件,去,雕=新[k]
    for kind in('','_far','_war'):
        s=Ship(底,kind)
        新的=船厂.get(k,{});s.drop(*(['HoldC'] if 新的 else []))
        if 新的.get('舵'):                                            # 舵是原来那把，装舵的船尾换掉
            r=next(r for r in s.rows if r[0].startswith(新的['舵']));i=s.i[r[2]:r[2]+r[3]].reshape(-1,3);i=i[s.v['s'][i[:,0]]>>28==7].ravel();用,i=np.unique(i,return_inverse=True);s.new.append(('Caravel Rudder',s.v[用].copy(),i.ravel().astype('<u4')))
        s.drop(*去)
        if 新的.get('后桅横帆'):s.drop('Caravel Course 2.0','Caravel Haul 2.0');[s.tag(f'Caravel {w} 2.4',f'Caravel {w} 2.0') for w in('Course','Haul')]      # 船尾太高，三角帆会扎进去：后桅换挂横帆
        for 头,色 in 新的.get('色',{}).items():s.dye(头,色)
        for 号,倍 in 新的.get('放帆',{}).items():s.spread(号,heels(底)[int(号[0])][0],*倍)
        if k in('king','dutch'):[s.tag(f'Caravel {w} 2.4',f'Caravel {w} 2.0') for w in('Course','Haul')]      # 后桅那面三角帆会扎进王冠，换成横帆
        if k=='return':nine(s)
        件们=yard(底,件,s.far,ports(底));封,站,帆=件们.pop('封'),件们.pop('站'),件们.pop('帆')
        if 新的 and not kind:(O/f'{k}_plan.json').write_text(json.dumps(dict({q:新的[q] for q in('桨','藏','灯','添桅','像座','卸') if q in 新的},帆=帆,站=站),ensure_ascii=False))
        for name,b in 件们.items():
            v=np.frombuffer(bytes(b),T).copy()
            if name.startswith('Caravel Legend dragon') and 'knee' not in name:gilt(v)
            if 'glow' in name or 'whale' in name:gilt(v,-9300.-(255 if 'glow' in name else 240),0. if 'glow' in name else .8)      # 鬼火、鲸骨
            if ' ice' in name:gilt(v,-9600.-(150 if 'under' in name else 225),.6)
            if 'glaze' in name:gilt(v,-9900.,.92);v['uv'][:,1]-=v['s']&255
            if 新的.get('断桅') and kind=='_war' and 'Standing' in name:m=int(name[-1]);v['uv'][:,1]+=np.where(v['s']>>28==8,16*m,512+128*m)      # 断桅认这个记号
            s.put(name,v,np.arange(len(v),dtype='<u4'))
        if 新的.get('添桅'):s.extra(新的['添桅'],原桅 if 底=='trader' else heels(底))
        for i,(f,at,size,lean,yaw,wide,粗) in enumerate(雕):
            was=s.far;s.far=was or bool(粗);s.carve(f'Caravel Legend figure {i+新的.get("留雕",0)}',f,at,size,lean,yaw,wide,-9600. if k=='dutch' else -9000.);s.far=was
        s.cull();s.write(k)
        if 封 and kind=='_war':z=np.zeros(len(封),T);z['p']=封;z.tofile(O/f'{k}_war.seal')
        if 新的:slim(O/f'{k}{kind}',k!='turtle')
        if 新的 and not kind:shade(k)
if __name__=='__main__':
    for k in sys.argv[1:] or 新:build(k)
    table()
