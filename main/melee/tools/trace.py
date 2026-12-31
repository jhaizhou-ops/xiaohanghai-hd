"""录算式：奥义里撒光点的代码全是“一批随机数 + 逐个元素的算式”。这里让 numpy 照常算，同时把每一步记在带子上；运行时由 melee/spell.mm 照带子重算。

一批数是 T：手里拿着真算出来的值（判断、循环照旧走得通），另外记得自己是带子上的哪几号（二维的一列一号）。
碰到没教过的写法会直接报错，不会悄悄退回成死数。带子上的一步是 (算子, 参数…)，参数要么是前面某一步的号，要么是一个常数。"""
import numpy as np
from numpy.lib.mixins import NDArrayOperatorsMixin
OPS=('const','line','blob','uniform','normal','gamma','beta','exponential','integers','add','sub','mul','div','pow','mod','min','max','atan2','hypot','lt','le','gt','ge','eq','ne','and','or','neg','abs','sqrt','exp','sin','cos','log','floor','trunc','sign','not','where','pick','row','curlx','curly','noise','interp','out','sparks','slash','shell')
CODE={n:i for i,n in enumerate(OPS)}
class Tape:
    """一格画面的带子：[(算子, 参数, 多少个)]。整段的数各格共用，放在 DATA 里按内容认。"""
    def __init__(s):s.steps=[]
    def add(s,op,*a,n=0):s.steps.append((op,a,n));return len(s.steps)-1
TAPE=None;DATA={};LUMP=[]                                   # DATA：整段的数 → 第几段；LUMP 反过来
class Ref(int):
    """带子上的号，和常数区分开。"""
def blob(v):
    v=np.ascontiguousarray(v,np.float32);k=(v.shape,v.tobytes());DATA.setdefault(k,len(DATA));return DATA[k]
def node(op,*a,n):return Ref(TAPE.add(op,*a,n=n))
def lift(v,n):
    """一列数进带子：等差的记两头，别的整段存。"""
    v=np.array(v,float)
    if v.ndim==0 or len(v)==1:return float(v.ravel()[0])
    d=(v[-1]-v[0])/(len(v)-1)
    return node('line',float(v[0]),float(d),n=len(v)) if np.allclose(v,v[0]+d*np.arange(len(v)),atol=1e-6*max(1,abs(v).max())) else node('blob',blob(v),n=len(v))
class T(NDArrayOperatorsMixin):
    __array_priority__=1000
    def __init__(s,v,c):s.v=np.array(v);s.c=list(c);assert s.v.ndim in (1,2) and len(s.c)==(1 if s.v.ndim==1 else s.v.shape[1]),(s.v.shape,len(s.c))
    shape=property(lambda s:s.v.shape);ndim=property(lambda s:s.v.ndim);dtype=property(lambda s:s.v.dtype);size=property(lambda s:s.v.size)
    def __len__(s):return len(s.v)
    def __array__(s,*a,**k):raise TypeError('录算式：这一步会把整批数变成死数，要在 trace.py 里教它')
    def __bool__(s):raise TypeError('录算式：整批数不能当真假')
    def __iter__(s):return (T(s.v[:,i],[s.c[i]]) for i in range(s.v.shape[1])) if 0 else (s[i] for i in range(len(s)))
    # ---- 逐个元素 ----
    def __array_ufunc__(s,f,how,*a,**k):
        if how!='__call__' or set(k)-{'out'}:raise TypeError(f'录算式：{f} {how} {list(k)}')      # out 只在 t/=q 这种就地算时有，返回值会重新绑上去
        if f is np.floor_divide:return np.floor(a[0]/a[1])
        if f in (np.radians,np.deg2rad):return a[0]*(np.pi/180)
        return ufunc(f.__name__,f,a)
    def __array_function__(s,f,types,a,k):
        g=FUN.get(f.__name__)
        if g is None:raise TypeError(f'录算式：没教过 np.{f.__name__}')
        return g(*a,**k)
    def astype(s,t,**k):return s if np.issubdtype(np.dtype(t),np.floating) else ufunc('trunc',np.trunc,(s,),lambda v:v.astype(t))
    def clip(s,a=None,b=None):return FUN['clip'](s,a,b)
    def copy(s):return s
    any=lambda s,*a:s.v.any(*a);all=lambda s,*a:s.v.all(*a);sum=lambda s,*a:s.v.sum(*a);min=lambda s,*a:s.v.min(*a);max=lambda s,*a:s.v.max(*a);mean=lambda s,*a:s.v.mean(*a);argmax=lambda s:s.v.argmax()
    T=property(lambda s:Turned(s))
    def ravel(s):assert s.ndim==1;return s
    # ---- 取一部分 ----
    def __getitem__(s,i):
        if isinstance(i,T):
            if i.v.dtype==bool:return T(s.v[i.v],[pick(c,i.c[0],int(i.v.sum()),len(s)) for c in s.c])
            raise TypeError('录算式：拿一批号去取另一批数')
        if isinstance(i,tuple) and len(i)==2 and i[0]==slice(None):
            if i[1] is None:return T(s.v[:,None],s.c)
            if isinstance(i[1],(int,np.integer)):return T(s.v[:,i[1]],[s.c[i[1]]])
            if isinstance(i[1],slice):return T(s.v[:,i[1]],s.c[i[1]])
        if isinstance(i,tuple) and i==(Ellipsis,None):return T(s.v[:,None],s.c)
        if isinstance(i,slice) or isinstance(i,np.ndarray):
            m=np.zeros(len(s),bool);m[i]=True;assert not isinstance(i,np.ndarray) or i.dtype==bool or (np.diff(i)>0).all()
            q=float(1) if m.all() else node('lt',node('line',0.,1.,n=len(s)),float(m.sum()),n=len(s)) if m[:m.sum()].all() else lift(m,len(s));return s if m.all() else T(s.v[m],[pick(c,q,int(m.sum()),len(s)) for c in s.c])
        raise TypeError(f'录算式：取法 {i!r}')
class Turned:
    """转置只用在 np.hypot(*t.T)、x,y=p.T 这种拆列的地方。"""
    def __init__(s,t):s.t=t
    def __iter__(s):return (s.t[:,i] for i in range(s.t.shape[1]))
    def __getitem__(s,i):return s.t[:,i]
def pick(c,m,n,full):return c if not isinstance(c,Ref) else node('pick',c,m,n=n)
NAME=dict(add='add',subtract='sub',multiply='mul',divide='div',true_divide='div',power='pow',float_power='pow',remainder='mod',minimum='min',maximum='max',arctan2='atan2',hypot='hypot',less='lt',less_equal='le',greater='gt',greater_equal='ge',equal='eq',not_equal='ne',bitwise_and='and',logical_and='and',bitwise_or='or',logical_or='or',negative='neg',absolute='abs',sqrt='sqrt',exp='exp',sin='sin',cos='cos',log='log',floor='floor',trunc='trunc',sign='sign',invert='not',logical_not='not')
def cols(a,n,m):
    """一个参数在每一列上是什么：号或常数。"""
    if isinstance(a,T):return a.c*m if len(a.c)==1 else a.c
    v=np.array(a)
    if v.ndim==0:return [float(v)]*m
    if v.ndim==1:return [float(q) for q in v] if len(v)==m and m>1 else [lift(v,n)]*m
    if len(v)==1:return cols(v[0],n,m)
    q=[lift(v[:,i],n) for i in range(v.shape[1])];return q*m if len(q)==1 else q
def ufunc(name,f,a,after=None):
    v=f(*[q.v if isinstance(q,T) else q for q in a]);v=after(v) if after else v;op=NAME.get(name)
    if op is None:raise TypeError(f'录算式：没教过 {name}')
    n=len(v);m=1 if v.ndim==1 else v.shape[1];C=[cols(q,n,m) for q in a];return T(v,[node(op,*[q[i] for q in C],n=n) for i in range(m)])
def many(op,f):
    def g(*a):
        v=f(*[q.v if isinstance(q,T) else q for q in a]);n=len(v);m=1 if v.ndim==1 else v.shape[1];C=[cols(q,n,m) for q in a];return T(v,[node(op,*[q[i] for q in C],n=n) for i in range(m)])
    return g
def stack(a,axis=0,**k):
    assert axis in (1,-1);n=len(next(q for q in a if isinstance(q,T)));return T(np.stack([q.v if isinstance(q,T) else q for q in a],1),[cols(q,n,1)[0] for q in a])
def hstack(a):
    n=len(next(q for q in a if isinstance(q,T)));c=[]
    for q in a:c+=q.c if isinstance(q,T) else cols(q,n,np.shape(q)[1])
    return T(np.hstack([q.v if isinstance(q,T) else q for q in a]),c)
def clip(a,lo=None,hi=None,**k):
    if hi is not None:a=np.minimum(a,hi)
    return np.maximum(a,lo) if lo is not None else a
def interp(x,xp,fp,left=None,right=None):
    assert left is None and right is None;return T(np.interp(x.v,xp,fp),[node('interp',x.c[0],blob(np.stack([np.asarray(xp,float),np.asarray(fp,float)])),n=len(x))])
def take(t,i,axis=0):assert axis==0;return table(t)[i]
FUN=dict(where=many('where',np.where),stack=stack,hstack=hstack,clip=clip,interp=interp,broadcast_to=lambda a,s:a if a.shape==tuple(s) else T(np.broadcast_to(a.v,s).copy(),a.c*(s[1] if len(s)>1 else 1)),concatenate=lambda a,axis=0:hstack(a) if axis in (1,-1) else (_ for _ in ()).throw(TypeError('录算式：竖着接')),
    ptp=lambda a,**k:np.ptp(a.v),any=lambda a,**k:a.v.any(),all=lambda a,**k:a.v.all(),sum=lambda a,**k:a.v.sum(),max=lambda a,**k:a.v.max(),amax=lambda a,**k:a.v.max(),min=lambda a,**k:a.v.min(),mean=lambda a,**k:a.v.mean(),median=lambda a,**k:np.median(a.v),shape=lambda a:a.shape,atleast_1d=lambda a:a,round=lambda a,*k:(_ for _ in ()).throw(TypeError('录算式：round')),flatnonzero=lambda a:np.flatnonzero(a.v),isfinite=lambda a:np.isfinite(a.v),ones_like=lambda a,**k:np.ones(a.shape),zeros_like=lambda a,**k:np.zeros(a.shape),full_like=lambda a,q,**k:np.full(a.shape,q))
class Table(np.ndarray):
    """可以拿一批号去查的表（乱流的一行、折线的顶点）。"""
    def __getitem__(s,i):
        if isinstance(i,T) and i.v.dtype==bool:
            t=np.array(s);n=len(i);m=int(i.v.sum());return T(t[i.v],[pick(lift(c,n) if np.ptp(c) else float(c[0]),i.c[0],m,n) for c in (t[None] if t.ndim==1 else t.T)])
        if isinstance(i,tuple) and any(isinstance(q,T) for q in i):
            a,b=i;n=len(a);return T(np.array(s)[a.v.astype(int),b.v.astype(int)],[node('noise',*map(float,s.key),a.c[0],b.c[0],n=n)])
        if isinstance(i,T):
            t=np.array(s);i_=i.v.astype(int);return T(t[i_],[node('row',i.c[0],blob(c),n=len(i)) for c in (t[None] if t.ndim==1 else t.T)])
        r=np.ndarray.__getitem__(s,i);return r
    def __array_finalize__(s,o):s.key=getattr(o,'key',None)
def table(v,key=None):r=ASARRAY(v).view(Table);r.key=key;return r
class Dice:
    """替掉 np.random.default_rng。要一批数时上带子，一次要一个的照旧给个死数（那是拿来定张数、位置的）。"""
    def __init__(s,seed):s.r=REAL(seed);s.seed=int(seed) if np.ndim(seed)==0 else hash(tuple(seed))&0xffffffff;s.k=0
    def __getattr__(s,n):return getattr(s.r,n)
    def choice(s,*a,**k):v=s.r.choice(*a,**k);return T(v,[node('blob',blob(v),n=len(v))]) if np.ndim(v)==1 and len(v)>=FEW else table(v) if np.ndim(v) else v
    def draw(s,op,f,a,size):
        size=(size,) if np.ndim(size)==0 else tuple(size)
        if size[0]<FEW:s.k+=1;return table(f(*a,size))      # 几十个一批的是在定几块碎片、一条闪电怎么拐，当死数；折线的顶点还会被一批号去查
        v=getattr(REAL((s.seed&0xffffffff,s.k)),f.__name__)(*[q.v if isinstance(q,T) else q for q in a],size);n=size[0];C=[]      # 自成一股，不搅动后面那些死数
        for i in range(1 if len(size)==1 else size[1]):C.append(Ref(TAPE.add(op,float(s.seed),float(s.k),*[cols(q,n,1)[0] for q in a],n=n)));s.k+=1
        return T(v,C)
def dice(op,name,rest=()):
    def f(s,*a,size=None,**k):
        need=dict(uniform=2,normal=2,gamma=2,beta=2,exponential=1,integers=2,lognormal=2)[name];a=list(a)
        if len(a)>need:size=a.pop()
        a+=list(rest)[len(a)-need:] if len(a)<need else []
        g=getattr(s.r,name)
        if size is None:return g(*a)
        if name=='lognormal':return np.exp(s.draw('normal',s.r.normal,a,size))
        return s.draw(op,g,a,size)
    return f
for op,name,rest in (('uniform','uniform',(0.,1.)),('normal','normal',(0.,1.)),('gamma','gamma',(1.,)),('beta','beta',()),('exponential','exponential',(1.,)),('integers','integers',()),('normal','lognormal',(0.,1.))):setattr(Dice,name,dice(op,name,rest))
REAL=np.random.default_rng;FEW=200;ASARRAY=np.asarray
def curl(seed,x,y,t,s=46):
    """spark.curl：无散的乱流。"""
    import spark
    if not isinstance(x,T) and not isinstance(y,T):return CURL(seed,x,y,t,s)
    n=len(x);x,y=(q if isinstance(q,T) else T(q,[lift(q,n)]) for q in (x,y));a,b=spark.swirl(seed,s);xs=x+float(spark.AT[0]);ys=y+t*2.;i=(xs.v.astype(int)+700)%1500;j=(ys.v.astype(int)+300)%1500;n=len(xs)
    return tuple(T(np.array(q[j,i]),[node(o,xs.c[0],ys.c[0],float(seed),float(s),n=n)]) for q,o in ((a,'curlx'),(b,'curly')))
CURL=None
BUFFER=[]                                                    # 这一格里各张收光点的纸（Glow、Sand）排第几
def buffer(g):
    for i,b in enumerate(BUFFER):
        if b is g:return i
    BUFFER.append(g);return len(BUFFER)-1
def dots(g,x,y,rgb,e,wide=None):
    """Glow.dots：把这一批的位置、颜色、亮度记成一步。"""
    n=next((len(q) for q in (x,y,e,rgb) if isinstance(q,T)),None)
    if n is None:n=max(np.size(x),np.size(y))
    if not n:return
    g.any=True;TAPE.add('out',float(buffer(g)),cols(x,n,1)[0],cols(y,n,1)[0],*cols(rgb,n,3)[:3],cols(e,n,1)[0],n=n)
def whole(f):
    """sparks、slash、shell 占了大半光点，运行时有现成的一份，整个记成一步。"""
    import inspect;sign=inspect.signature(f);op=f.__name__
    def g(*a,**k):
        b=sign.bind(*a,**k);b.apply_defaults();v=list(b.arguments.items());G=v[0][1];from spark import Sand
        if op=='sparks' and not b.arguments['born'][0]-1<=b.arguments['k']<b.arguments['born'][1]+b.arguments['life'][1]:return
        if op=='slash' and not 0<=b.arguments['k']<b.arguments['hold']*3+b.arguments['span']:return
        if op=='shell' and not 0<b.arguments['k']<b.arguments['life']:return
        c=[]
        for n,q in v[1:]:
            q=np.ravel(ASARRAY(q)).astype(float).tolist()
            if n=='heat' and isinstance(G,Sand):q=[0.]
            c+=q
        G.any=True;TAPE.add(op,float(buffer(G)),*c,n=int(b.arguments['n']))
    return g
def scatter(f):
    """grains、motes：在一张图的身子上撒点。撒在哪、什么颜色是死数，整张图摆到哪是活的。at 是 x、y 在参数里排第几。"""
    def g(*a):
        a=list(a);x=a[2];y=a[3] if f.__name__=='motes' else 0.
        a[2]=0.
        if f.__name__=='motes':a[3]=0.
        np.random.default_rng=REAL;u,v,c=f(*a);np.random.default_rng=Dice;n=len(u);k=lambda q:T(q,[node('blob',blob(q),n=n)]);return k(u)+float(x),k(v)+float(y),T(c,[node('blob',blob(c[:,i]),n=n) for i in range(c.shape[1])])
    return g
def still(noise,a):
    np.random.default_rng=REAL;v=noise(*a);np.random.default_rng=Dice;return table(v,a)
def install():
    """换掉 spark 里的乱流、撒点和随机数。各人的编排是 from spark import *，载入以后要用 adopt 再换一遍。"""
    global CURL;import brush,spark
    if CURL:return
    CURL=spark.curl;noise=spark.noise;spark.noise=brush.noise=lambda *a:still(noise,a);spark.curl=curl;spark.grains=scatter(spark.grains);spark.motes=scatter(spark.motes);spark.Glow.dots=dots;spark.sparks,spark.slash,spark.shell=whole(spark.sparks),whole(spark.slash),whole(spark.shell);np.random.default_rng=Dice
    np.asarray=lambda a,*k,**w:a if isinstance(a,T) else ASARRAY(a,*k,**w)
    np.take=lambda t,i,axis=None,f=np.take,**k:take(t,i,axis) if isinstance(i,T) else f(t,i,axis,**k)
    for n in ('broadcast_to','insert'):setattr(np,n,(lambda f:lambda a,*k,**w:f(a,*k,**w) if isinstance(a,T) else table(f(a,*k,**w)))(getattr(np,n)))
def adopt(m):
    import spark
    for n in ('curl','noise','grains','motes','sparks','slash','shell'):
        if hasattr(m,n):setattr(m,n,getattr(spark,n))
    for n,f in list(vars(m).items()):
        if getattr(f,'tabled',0) is True:setattr(m,n,real(f))
    return m
def real(f):
    """成群小图的位置表：拿真的随机数算，不上带子。"""
    def g(*a,**k):
        np.random.default_rng=REAL
        try:return f(*a,**k)
        finally:np.random.default_rng=Dice
    return g
