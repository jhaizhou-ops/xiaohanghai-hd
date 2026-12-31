"""奥义的编排烘成表：melee/spell/<名>.spell，运行时由 melee/spell.mm 照着演，不再要 Python。

各人的编排在 qa/boarding/solo/fray/art_*.py，一行不用抄。这里假定放招的人站在 0，把对手摆在几种距离上各演一遍：
每格里的数（位置、大小、镜头、光点算式里的常数）都是距离的一次式，记下截距和斜率就够了；另摆一种没用来拟合的距离核对，对不上就报错。"""
import json,os,sys
from pathlib import Path
import numpy as np
HERE=Path(__file__).resolve().parent;MELEE=HERE.parent;ROOT=MELEE.parent;FRAY=ROOT/'qa/boarding/solo/fray'
for p in (HERE,FRAY):
    if str(p) not in sys.path:sys.path.insert(0,str(p))
def rival(who):return 'hodram' if who=='raphael' else 'raphael'      # 烘的时候拿谁当对手：谁都行，别是他自己
class Shot:
    """一次演出：谁放、谁挨、站哪边、是不是收尾、隔多远、远景漂到哪。"""
    def __init__(s,who,foe,side=0,last=False,gap=480.,sky=0.,at=None,limb=None,only=None):
        import bout,brush,ougi,record,trace
        s.side=side;s.g=1-2*side;names=[who,foe][::s.g];bout.cast(*names);s.art=a=trace.adopt(record.adopt(ougi.art(dict(who=who))))
        F=[bout.Fighter(0),bout.Fighter(1)];F[side].x=0.;F[1-side].x=s.g*gap
        s.o=o=ougi.go(a,F,side,last);total=o['total'];base=[[dict(c) for c in f.cells] for f in F];s.lens=None
        fr=[dict(n=n,event=None,attacker=0,contact=[0,0],actors=[dict(F[i].cells[n]) for i in (0,1)],dust=[],deck=0.,cam=[0.,1.,0.,0.],view=(-872,872),at=0) for n in range(total)]
        at=s.g*240. if at is None else at
        if limb is not None and hasattr(a,'limbs'):a.limbs=lambda *c:[tuple(p) for p in np.reshape(limb,(5,2)).tolist()]
        def camera(frames,o,key,hits,home,edge=872):s.lens=dict(key=[[float(v) for v in q] for q in key],hits=[[float(v) for v in q] for q in hits],home=home)
        def pinned(frames,o):
            for f in frames:
                if f.get('scene') or f.get('shatter'):f['ougi']['sx']=float(sky)
        for n,f in (('camera',camera),('pinned',pinned)):
            for m in (brush,a):
                if hasattr(m,n):setattr(m,n,f)
        a.annotate(fr,o);s.frames=[];s.raw=fr if only==() else None
        for k,f in enumerate(fr):
            if only is not None and k not in only:continue
            q=f.pop('ougi');q['at']=at;trace.TAPE=trace.Tape();trace.BUFFER.clear();s.paper=None;s.steps=None
            ougi.job((q,s));A,D=f.pop('actors')[::s.g];was=base[1-side][k];f['self']={n:A.get(n) for n in ('key','frame','x','root','foot','flip','alpha','up','lean','spin') if A.get(n) is not None}
            f['foe']=s.other(D,was);f['shake']=was.get('lean',0)
            for n in ('n','cam','view','at','deck'):f.pop(n)
            f['paper']=s.paper;f['tape']=trace.TAPE;f['count']=sum(n for op,a,n in trace.TAPE.steps if op in ('out','sparks','slash','shell'));f['load']=sum(n for op,a,n in trace.TAPE.steps);s.frames.append(f)
    def other(s,D,was):
        """对手被改成了什么：只记和他自己走出来的不同的几项，动作名去掉他的后缀，换谁来挨都成立。"""
        import bout,kit
        r={n:v for n,v in D.items() if v!=was.get(n) and n not in ('img','root','shade')};T=kit.TABLE[bout.SIDES[1-s.side]]
        if 'key' in r or 'frame' in r:r.update(key=D['key'],frame=D['frame'])
        if 'key' in r and s.art.WHO=='tiya' and (D['key'],D['frame'])==tuple(T.HURT['A']['hit'][-1]):r.update(key='hurt',frame=0)      # 各人挨打后仰的那一格不同
        if 'key' in r:r['key']=kit.base(r['key'])
        return r
def keep(L,o,out):
    """brush.save 的位置：不写文件，把五层纸收成一串指令。"""
    import record,trace;R=[]
    for n in ('aura','under','mid','front','glow'):
        v=L.get(n)
        if v is None:continue
        if isinstance(v,record.Glow):
            if v.any:R.append((n,record.DOTS,dict(buffer=trace.buffer(v))));R+=[(n,kind,k) for kind,k in v.lights]
            continue
        if not isinstance(v,record.Layer):w=record.Layer();record.over(w,v,0,0);v=w
        R+=[(n,kind,dict(k)) for (kind,),k in v.ops]
    out.paper=R;return {}
def lay(s,layer,gain=3.2):
    import record,trace
    if s.any:layer.add(record.SAND,buffer=trace.buffer(s),p=(gain,))
SOURCE=('line','blob','uniform','normal','gamma','beta','exponential','integers')
FIELDS=('c','a','b','uv','tint','p','clear')
class Pool:
    """一格画面拆成两串：骨架（整数，各种距离下都得一样）和数（拿去拟合）。"""
    def __init__(s,book):s.i=[];s.f=[];s.book=book
    def ints(s,*v):s.i.extend(int(q) for q in v)
    def nums(s,v):s.f.extend(float(q) for q in v)
    def meta(s,q):
        """说明（人物、世界、字卡这些）：留成 json，里头的数换成 null，另记进数里。"""
        if isinstance(q,dict):return {k:s.meta(v) for k,v in q.items()}
        if isinstance(q,(list,tuple)):return [s.meta(v) for v in q]
        if isinstance(q,(bool,np.bool_)) or q is None or isinstance(q,str):return q.replace(str(FRAY)+'/','') if isinstance(q,str) else bool(q) if q is not None else ''
        s.f.append(float(q));return None
    def paper(s,P):
        import record
        s.ints(len(P))
        for layer,kind,k in P:
            s.ints(LAYERS.index(layer),kind,s.book.swarm(k['swarm']) if 'swarm' in k else k.get('buffer',-1));s.ints(*(s.book.pic(k[n]) if n in k else -1 for n in ('pic','pic2')))
            s.ints(sum(1<<i for i,n in enumerate(FIELDS) if n in k));[s.ints(len(k['p'])) for _ in '1' if 'p' in k]
            for n in FIELDS:s.nums(k.get(n,()))
            t=k.get('t');s.ints(0 if t is None else len(t))
            if t is not None:s.ints(*t['c'].view('<u4').ravel());s.nums(t['x']);s.nums(t['y'])
    def tape(s,T):
        import trace
        s.ints(len(T.steps))
        for op,a,n in T.steps:
            s.ints(trace.CODE[op],len(a)+(op in SOURCE))
            for v in a:
                if isinstance(v,trace.Ref):s.ints(int(v))
                elif isinstance(v,float):s.ints(-1);s.f.append(v)
                else:s.lump(v)
            if op in SOURCE:s.ints(-1);s.f.append(float(n))
    def lump(s,i):
        """整段的数：短的（闪电的折点）跟着距离变，逐个拿去拟合；长的（撒在身上的点、乱流的一行）是死的，认内容。"""
        shape,b=s.book.data(i);n=int(np.prod(shape))
        if shape[-1]<=600:s.ints(-2,n);s.nums(np.frombuffer(b,np.float32))
        else:s.ints(-3,s.book.bulk(shape,b))
LAYERS=('aura','under','mid','front','glow')
class Book:
    """各格共用的东西：图和整段的数。"""
    def __init__(s,tag,foe,out):s.pics=[];s.at={};s.blobs=[];s.where={};s.swarms=[];s.tag=tag;s.foe=foe;s.out=out
    def data(s,i):
        import trace
        if len(trace.LUMP)<len(trace.DATA):trace.LUMP.extend(list(trace.DATA)[len(trace.LUMP):])
        return trace.LUMP[i]
    def bulk(s,shape,b):
        if b not in s.where:s.where[b]=len(s.blobs);s.blobs.append((shape,b))
        return s.where[b]
    def swarm(s,T):
        b=T.tobytes()
        if b not in s.swarms:s.swarms.append(b)
        return s.swarms.index(b)
    def pic(s,v):
        import ast,hashlib,record
        name=record.KEYS.get(id(v))
        if name is None:u=record.u8(v);name='pic'+hashlib.blake2b(u.tobytes()+repr(u.shape).encode(),digest_size=8).hexdigest()
        if name in s.at:return s.at[name]
        if name.startswith("('four'"):e=dict(noise=[list(q) for q in ast.literal_eval(name)[1:]])
        elif name.startswith("('noise'"):e=dict(noise=[list(ast.literal_eval(name)[1:])])
        elif name.startswith('rows('):e=dict(rays=ast.literal_eval(name[4:])[1])
        elif name=='rowsrise':e=dict(rise=1)
        elif name.startswith('body'):
            import brush;key,n=record.BODIES[name];b=brush.figure(key,n)[1];own=not key.endswith(s.foe);e=dict(body=key if own else key[:-len(s.foe)],n=int(n),own=own,box=[int(q) for q in b],w=v.shape[1],h=v.shape[0])
        elif name.startswith('printed') or name.startswith("('glassy'") and s.foe+"'" in name:e=dict(each='printed' if name[0]=='p' else 'mirror',side=s.side)
        else:e=dict(file=s.store(name,v),w=v.shape[1],h=v.shape[0])
        s.at[name]=len(s.pics);s.pics.append(e);return s.at[name]
    def store(s,name,v):
        """静图存盘：带透明的真图用 webp，别的（形状、只加光的）原样压。"""
        import hashlib,record,zlib;from PIL import Image
        u=record.u8(v);k=hashlib.blake2b(name.encode()+repr(u.shape).encode(),digest_size=8).hexdigest();real=u.ndim==3 and (u[...,:3].max(2)<=u[...,3].astype(int)+1).all() and u[...,3].any();p=s.out/f"{k}.{'webp' if real else 'z'}"
        if not p.exists():
            t=p.with_suffix(f'.{os.getpid()}')
            if real:a=u[...,3:].astype(np.float32);Image.fromarray(np.dstack([(u[...,:3]*255./np.maximum(a,1)+.5).clip(0,255),a]).astype(np.uint8),'RGBA').save(t,'WEBP',quality=92,alpha_quality=100,method=4,exact=False)
            else:t.write_bytes(zlib.compress(u.tobytes(),9)[2:-4])
            t.replace(p)
        return p.name
def install(tex):
    import record,trace
    if trace.CURL:return                                     # 一个进程接连烘几个人，笔只换一次
    record.install(str(tex));import brush,spark;record.Sand.lay=lay;brush.save=spark.save=keep;trace.install();record.Glow.dots=trace.dots
PARAMS=dict(gap=(480.,64.),sky=(60.,48.),at=(240.,40.))        # 放招的人站在 0：对手隔多远；远景此刻的中心；贴图窗口的中心。(基准, 挪多少)
LIMB=[0.,430.,60.,300.,-50.,310.,30.,100.,-30.,100.]          # 只有提线那段要知道对手的头、手、膝在哪
def runs(who,side):
    """基准一遍，每个量单独挪一遍，最后一遍全都乱挪，用来核对。"""
    g=1-2*side;P={k:(v*(1 if k=='gap' else g),d) for k,(v,d) in PARAMS.items()};base={k:v for k,(v,_) in P.items()};R=[(base,None)]+[(dict(base,**{k:v+d}),d) for k,(v,d) in P.items()];last=dict(gap=352.,sky=g*31.-20,at=g*200.)
    if who!='angelo':return R+[(last,[last[k]-base[k] for k in P])]
    L=[v*g if i%2==0 else v for i,v in enumerate(LIMB)];R=[(dict(p,limb=L),d) for p,d in R]+[(dict(base,limb=[v+8*(i==j) for i,v in enumerate(L)]),8.) for j in range(10)];M=[v+4*(-1)**i+i for i,v in enumerate(L)]
    return R+[(dict(last,limb=M),[last[k]-base[k] for k in P]+[m-v for m,v in zip(M,L)])]
def drift(S,P):
    """尘云的浓淡是一张图，对手远近、窗口挪动只会让它整张平移：认出它是跟着放招的人、对手还是窗口走的，图只留基准的那一张。"""
    import record
    M=[(round(p['gap']-P[0]['gap'])*S[0].g,round(p['at']-P[0]['at'])) for p in P]
    for f in zip(*(s.frames for s in S)):
        for ops in zip(*([k for _,kind,k in q['paper'] if kind==record.CLOUD] for q in f)):
            m=ops[0]['pic'].astype(int);off=lambda W:max(np.abs(np.roll(m,z//8,1)-q['pic'])[:,40:-40].mean() for q,z in zip(ops,W))
            W=min(([-a for _,a in M],[g-a for g,a in M],[0]*len(M)),key=off)
            if off(W)>4:raise ValueError(f'尘云对不上，平均差 {off(W):.1f} 级')
            for q,z in zip(ops,W):q['pic']=ops[0]['pic'];q['p']=(*q['p'][:6],float(z))
def origin(who):
    """站左边、站右边的基准各是多少，次序同 C++ 的 Tune：隔多远、远景、窗口，再是提线那段的十个。运行时先减掉它再乘斜率。"""
    r=[]
    for side in (0,1):b=runs(who,side)[0][0];r.append([float(b[k]) for k in PARAMS]+[float(v) for v in b.get('limb',[])])
    return r
def part(a):
    """一个人、站一边、收不收尾，其中一段格子。返回 [(说明, 骨架, 基准的数, [(第几个量, 哪些数, 各自的斜率)], 核对差多少)]。"""
    who,side,last,ks,tex=a;install(Path(tex)/'tex');import kit;foe=rival(who);book=Book(kit.WHO[who][1],kit.WHO[foe][1],MELEE/'spell/pics');book.side=side;R=runs(who,side);got=[]
    S=[Shot(who,foe,side,last,only=set(ks),**p) for p,_ in R];drift(S,[p for p,_ in R])
    for s in S:
        r=[]
        for f in s.frames:
            q=Pool(book);m=q.meta({k:v for k,v in f.items() if k not in ('paper','tape','count','load')});q.paper(f['paper']);q.tape(f['tape']);r.append((json.dumps(m,ensure_ascii=False,separators=(',',':')),tuple(q.i),np.array(q.f)))
        c=Pool(book);m=c.meta(s.lens);got.append((r,m,np.array(c.f),s.o))
    out=[];mix=R[-1][1]
    def fit(V):
        D=[(v-V[0])/d for v,(_,d) in zip(V[1:-1],R[1:-1])];e=np.abs(V[0]+sum(q*w for q,w in zip(D,mix))-V[-1])-.002*np.abs(V[-1]) if len(V[0]) else np.zeros(1);S=[]
        for i,q in enumerate(D):
            j=np.flatnonzero(np.abs(q)*100>1e-3)
            if len(j):S.append((i,j,q[j]))
        return V[0],S,float(e.max())
    for i in range(len(got[0][0])):
        F=[g[0][i] for g in got]
        if any(f[:2]!=F[0][:2] or len(f[2])!=len(F[0][2]) for f in F):raise ValueError(f'{who} 边 {side} 收尾 {last} 第 {ks[i]} 格：换个距离，骨架就变了')
        out.append((*F[0][:2],*fit([f[2] for f in F])))
    return out,(got[0][1],*fit([g[2] for g in got])),book
def pack(m,i,v,S):
    """一格写成一段：说明、骨架、数、各个量的斜率。四字节的按高低字节分开放，压得更小。"""
    b=[np.array([len(i),len(v),len(S)]+[q for p,j,_ in S for q in (p,len(j))],'<u4').tobytes(),np.array([q&0xffffffff for q in i],'<u4').tobytes(),v.astype('<f4').tobytes()]
    for _,j,q in S:b+=[j.astype('<u4').tobytes(),q.astype('<f4').tobytes()]
    q=np.frombuffer(b''.join(b),np.uint8).reshape(-1,4).T.tobytes();m=m.encode();return np.uint32([len(m),len(q)]).tobytes()+m+q
KEEP=('WHO','LAND','ROOM','END','STOP','MEET','CALM','KNEEL','CUT','ROAM','REACH')
def plan(who,tex):
    import importlib;m=importlib.import_module('art_'+who)
    return m,[(who,side,last,list(range(k,(m.STOP if last else m.END),6)),tex) for side in (0,1) for last in (False,True) for k in range(6)]
def write(who,m,done,jobs):
    import zlib;pics=[];at={};blobs=[];where={};swarms=[];body=[];size=0;known={};shots=[[None,None],[None,None]];worst=0
    def put(b):
        nonlocal size
        if b in known:return known[b]
        z=zlib.compress(b,9)[2:-4];known[b]=[size,len(z),len(b)];body.append(z);size+=len(z);return known[b]
    for (_,side,last,ks,_),(out,lens,book) in zip(jobs,done):
        P=[];B=[];M=[]
        for e in book.pics:
            q=json.dumps(e)
            if q not in at:at[q]=len(pics);pics.append(e)
            P.append(at[q])
        for shape,b in book.blobs:
            if b not in where:v=np.frombuffer(b,np.float32);lo,hi=float(v.min()),float(v.max());where[b]=len(blobs);blobs.append(dict(n=len(v),lo=lo,hi=hi,at=put(np.round((v-lo)/max(hi-lo,1e-9)*65535).astype('<u2').tobytes())))
            B.append(where[b])
        for b in book.swarms:                                # 同类的字节挨着放，压得更小；左右两边、收不收尾是同一张表，只存一份
            q=put(np.frombuffer(b,np.uint8).reshape(-1,12).T.tobytes())
            if q not in swarms:swarms.append(q)
            M.append(swarms.index(q))
        s=shots[side][last]=shots[side][last] or dict(frames=[None]*(m.STOP if last else m.END));q,v,S,e=lens;s['lens']=put(pack(json.dumps(q),[],v,S));worst=max(worst,e)
        for k,(q,i,v,S,e) in zip(ks,out):i=renumber(i,P,B,M);s['frames'][k]=put(pack(q,i,v,S));worst=max(worst,e)
    h=json.dumps(dict({n:getattr(m,n) for n in KEEP if hasattr(m,n)},base=origin(who),pics=pics,blobs=blobs,swarms=swarms,shots=shots),ensure_ascii=False,separators=(',',':'),default=float).encode();p=MELEE/f'spell/{who}.spell';t=p.with_suffix('.tmp');t.write_bytes(np.uint32([len(h)]).tobytes()+h+b''.join(body));t.replace(p);return p.stat().st_size,worst
def renumber(i,P,B,M):
    """骨架里图的号、整段数的号换成总表里的。走法和 Pool 写的时候一样。"""
    import record,trace;i=list(i);n=i[0];a=1
    for _ in range(n):
        if i[a+1]==record.SWARM:i[a+2]=M[i[a+2]]
        for j in (a+3,a+4):
            if i[j]>=0:i[j]=P[i[j]]
        a+=6+(i[a+5]>>FIELDS.index('p')&1);a+=1+i[a]
    n=i[a];a+=1
    for _ in range(n):
        c=i[a+1];a+=2
        while c:
            if i[a]==-3:i[a+1]=B[i[a+1]]
            a+=1+(i[a] in (-2,-3));c-=1
    assert a==len(i),(a,len(i));return i
def sound(a):
    """一段奥义自己的声音：干的（要过甲板的回响）和净的两路，各存一条。站右边的左右对调；跪倒那几下看对手，运行时另配。"""
    who,last=a;import subprocess,wave;import foley,ougi,brush;m=ougi.art(dict(who=who));m.fall=brush.fall=lambda *_:None;S=Shot(who,rival(who),0,last,gap=480.,only=());o=S.o;[c['actors'][1].update(key='') for c in S.raw];f=foley.Mix(o['total']/24+1.5);side=lambda x:float(np.clip((x-240)/700,-.6,.6))
    m.sound(foley,f,S.raw,side,0,o);out={}
    for n,v in (('dry',f.dry),('clean',f.clean)):
        g=float(np.abs(v).max());k=np.flatnonzero(np.abs(v).max(1)>g*1e-4)
        if g<1e-4:continue
        p=MELEE/f'spell/sound/{who}{int(last)}.{n}';w=p.with_suffix(f'.{n}.wav')
        with wave.open(str(w),'wb') as q:q.setparams((2,2,foley.FS,0,'NONE','NONE'));q.writeframes((v[:k[-1]+1]/g*32000).astype('<i2').tobytes())
        subprocess.run(['afconvert','-f','m4af','-d','aac','-b','160000',str(w),str(p)+'.m4a'],check=True);w.unlink();out[n]=g/32000*32768
    return who,int(last),out
def foe(a):
    """换个对手就得换的几样：赌徒牌上印着的人、镜里映出来的人、提线木偶的头手膝。"""
    who,tex=a;install(Path(tex)/'tex');import bout,brush,kit,record,trace;from PIL import Image;tag=kit.WHO[who][1];T=kit.TABLE[who];out=MELEE/'spell/foe';A,B,C=(trace.adopt(record.adopt(__import__('art_'+n))) for n in ('manuel','jam','angelo'))
    def put(n,v):a=np.maximum(v[...,3:],1e-3);Image.fromarray((np.dstack([v[...,:3]/a,v[...,3]]).clip(0,1)*255+.5).astype(np.uint8),'RGBA').save(out/f'{n}{tag}.webp','WEBP',quality=92,alpha_quality=100)
    for s in (0,1):g=1-2*s;put(f'printed{s}',A.printed(('hurtC'+tag,12,bout.start_root('hurtC'+tag)),s));put(f'mirror{s}',B.glassy(1.,(('ogtouche.ja',30,-46*g,.74,not s,1.),('wary'+tag,14,20*g,.86,bool(s),1.))))
    R=T.REPLY['B'];cells={(k,n) for k,n in [*T.wary(60,0),*R['pre'],R['hit'],*R['post'],*((d[0]+tag,d[1]) for d in C.DOLL)]};r={}
    for k,n in cells:r.setdefault(k,{})[str(n)]=[round(float(v),1) for p in brush.limbs(k,n,bout.start_root(k)) for v in p]
    return r
def main(names):
    import time;from concurrent.futures import ProcessPoolExecutor
    (MELEE/'spell/pics').mkdir(parents=True,exist_ok=True);tex=os.environ.get('SPELL_CACHE',str(ROOT/'build/spell'));t=time.time()
    with ProcessPoolExecutor(int(os.environ.get("JOBS",6)),max_tasks_per_child=12) as e:
        W=[(w,*plan(w,tex)) for w in names];W=[(w,m,J,[e.submit(part,j) for j in J]) for w,m,J in W]
        for w,m,J,R in W:
            try:n,worst=write(w,m,[r.result() for r in R],J);print(f'{w} {n/1e6:.1f} MB，换距离核对最大差 {worst:.3f}，{time.time()-t:.0f} 秒',flush=True)
            except Exception as x:print(f'{w} 没成：{x}',flush=True)
    used=set()                                               # 哪本编排都不再用的图删掉
    for p in (MELEE/'spell').glob('*.spell'):
        with open(p,'rb') as f:n=int(np.frombuffer(f.read(4),'<u4')[0]);used|={q['file'] for q in json.loads(f.read(n))['pics'] if 'file' in q}
    for p in (MELEE/'spell/pics').iterdir():
        if p.name not in used:p.unlink()
def foes():
    from concurrent.futures import ProcessPoolExecutor;import kit
    (MELEE/'spell/foe').mkdir(parents=True,exist_ok=True);tex=os.environ.get('SPELL_CACHE',str(ROOT/'build/spell'));d={}
    with ProcessPoolExecutor(6) as e:
        for r in e.map(foe,[(w,tex) for w in kit.TABLE]):d.update(r)
    (MELEE/'spell/limbs.json').write_text(json.dumps(d,separators=(',',':')));print(len(kit.TABLE),'个对手')
def sounds():
    from concurrent.futures import ProcessPoolExecutor;import ougi
    (MELEE/'spell/sound').mkdir(parents=True,exist_ok=True);d={}
    with ProcessPoolExecutor(6) as e:
        for w,l,g in e.map(sound,[(w,l) for w in ougi.ART for l in (False,True)]):d[f'{w}{l}']=g
    (MELEE/'spell/sound.json').write_text(json.dumps(d));print(len(d),'条')
if __name__=='__main__':
    if sys.argv[1:]==['foes']:foes()
    elif sys.argv[1:]==['sounds']:sounds()
    else:import ougi;main(sys.argv[1:] or list(ougi.ART))
