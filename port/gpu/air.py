#!/usr/bin/env python3
"""显卡小程序：苹果的 .metal → Vulkan 的 SPIR-V。不改写源码：让苹果自己的编译器编成中间码（AIR，就是 LLVM 的），LLVM 15 把调用全展开、跳转理成“如果和循环”，这里逐条翻成 GLSL，再交给 glslang。
air.py <源.metal> <出到哪个目录> [-D… -I…]。每个入口出一个 .spv，外加 shaders.json：绑了哪些格子、顶点往像素传什么、一组多少线程。没见过的写法一律报错停住。
指针：缓冲用真地址（buffer_reference）加偏移，和 Metal 一样能随便算；常量表整个放一块只读缓冲；线程组内存、临时数组按路径取。贴图、采样器走一个大表，格子号由 Args 给。"""
import json,os,re,struct,subprocess as sp,sys,zlib
GUARD=os.environ.get('GUARD')      # GUARD=1：每次读写缓冲先查越没越界，越了改去一块安全内存并记账。慢，查错用
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
LLVM=Path('/opt/homebrew/opt/llvm@15/bin');sys.setrecursionlimit(20000)
class Bad(Exception):pass
# ---------- 类型 ----------
TOK=re.compile(r'\s*([%@]"[^"]*"|[%@][\w.$-]+|-?\d+\.\d+(?:e[+-]?\d+)?|-?0x[HKLMR]?[0-9A-Fa-f]+|-?\d+|[A-Za-z_][\w.]*|"[^"]*"|<\{|\}>|[<>{}\[\](),=*:]|![\w.]*|#\d+|\.\.\.|\S)')
def toks(s):return TOK.findall(s)
class P:                                                   # 一串记号，边看边吃
    def __init__(s,t):s.t=toks(t) if isinstance(t,str) else t;s.i=0
    def at(s,k=0):return s.t[s.i+k] if s.i+k<len(s.t) else ''
    def eat(s,x=None):
        v=s.at()
        if x is not None and v!=x:raise Bad(f'要 {x} 却是 {v}：{" ".join(s.t[max(0,s.i-12):s.i+8])}')
        s.i+=1;return v
    def got(s,x):
        if s.at()==x:s.i+=1;return True
        return False
SCAL={'float':('f',32),'half':('f',16),'double':('f',64)}
def typ(p):
    x=p.eat()
    if x in SCAL:return SCAL[x]
    if re.fullmatch(r'i\d+',x):return ('i',int(x[1:]))
    if x=='void':return ('void',)
    if x=='ptr':
        a=0
        if p.at()=='addrspace':p.eat();p.eat('(');a=int(p.eat());p.eat(')')
        return ('p',a)
    if x=='<':n=int(p.eat());p.eat('x');t=typ(p);p.eat('>');return ('v',n,t)
    if x=='[':n=int(p.eat());p.eat('x');t=typ(p);p.eat(']');return ('a',n,t)
    if x in('{','<{'):
        L=[];e='}' if x=='{' else '}>'
        while not p.got(e):L.append(typ(p));p.got(',')
        return ('s',x=='<{',tuple(L))
    if x[0]=='%':return ('n',x)
    raise Bad('类型 '+x)
class Mod:
    def __init__(m,text):
        m.named={};m.glob={};m.fn={};m.md=dict(re.findall(r'^!(\d+) = (?:distinct )?(.*)$',text,re.M))
        for a,b in re.findall(r'^(%[^\s=]+|%"[^"]+") = type (.*)$',text,re.M):m.named[a]=None if b=='opaque' else typ(P(b))
        for l in text.splitlines():
            if l[:1]=='@' and ' = ' in l:
                a,b=l.split(' = ',1);k=re.search(r'\b(global|constant) ',b);sp_=re.search(r'addrspace\((\d)\)',b[:k.start()]);p=P(re.sub(r', (?:section|align|comdat).*$','',b[k.end():]));t=typ(p);m.glob[a]=(int(sp_[1]) if sp_ else 0,t,p,'externally_initialized' in b[:k.start()+30],b)
        for f in re.finditer(r'^define ([^\n]*?)@([\w.$]+)\((.*?)\)[^\n()]*\{\n(.*?)^\}',text,re.M|re.S):m.fn[f[2]]=(f[1],f[3],f[4])
    def r(m,t):
        while t[0]=='n':t=m.named[t[1]]
        return t
    def size(m,t):                                         # 占多少、按多少对齐（照 datalayout：三个的向量按四个占）
        t=m.r(t)
        if t[0] in 'fi':b=max(1,t[1]//8);return b,b
        if t[0]=='p':return 8,8
        if t[0]=='v':b=m.size(t[2])[0]*t[1];q=1
        if t[0]=='v':
            while q<b:q*=2
            return q,q
        if t[0]=='a':s,a=m.size(t[2]);return s*t[1],a
        if t[0]=='s':
            o,al=0,1
            for e in t[2]:s,a=m.size(e);a=1 if t[1] else a;o=(o+a-1)//a*a+s;al=max(al,a)
            return (o+al-1)//al*al,al
        raise Bad(f'大小 {t}')
    def field(m,t,i):
        o=0
        for k,e in enumerate(t[2]):
            s,a=m.size(e);a=1 if t[1] else a;o=(o+a-1)//a*a
            if k==i:return o,e
            o+=s
# ---------- 常数 ----------
def fbits(x,bits):
    if x.startswith('0xH'):return struct.unpack('<e',struct.pack('<H',int(x[3:],16)))[0]
    if x.startswith('0x'):return struct.unpack('<d',struct.pack('<Q',int(x,16)))[0]
    return float(x)
def const(m,p,t):
    """读一个常数，还回 python 值：数、列表（向量、数组、结构）、None（没定）"""
    t=m.r(t);x=p.eat()
    if x in('undef','poison'):return None
    if x in('zeroinitializer','null'):return zero(m,t)
    if x in('true','false'):return int(x=='true')
    if t[0]=='f':return fbits(x,t[1])
    if t[0]=='i':
        if re.fullmatch(r'-?\d+',x):return int(x)&((1<<t[1])-1)
        raise Bad('整数常数 '+x)
    if t[0]=='v' or t[0]=='a' or t[0]=='s':
        if x=='c':q=p.eat()[1:-1];return [int(m[1],16) if m[1] else ord(m[0]) for m in re.finditer(r'\\([0-9A-Fa-f]{2})|.',q,re.S)]      # 一串字节
        L=[];end={'<':'>','[':']','{':'}','<{':'}>'}[x]
        while not p.got(end):e=typ(p);L.append(const(m,p,e));p.got(',')
        return L
    raise Bad(f'常数 {x} {t}')
def zero(m,t):
    t=m.r(t)
    if t[0]=='f':return 0.0
    if t[0] in 'ip':return 0
    if t[0] in 'va':return [zero(m,t[2])]*t[1]
    return [zero(m,e) for e in t[2]]
def blob(m,t,v):
    t=m.r(t);n=m.size(t)[0]
    if v is None:return bytes(n)
    if t[0]=='f':return struct.pack({16:'<e',32:'<f',64:'<d'}[t[1]],v)
    if t[0]=='i':return int(v).to_bytes(max(1,t[1]//8),'little')
    if t[0] in 'va':b=b''.join(blob(m,t[2],e) for e in v);return b+bytes(n-len(b))
    b=b''
    for i,e in enumerate(t[2]):o=m.field(t,i)[0];b+=bytes(o-len(b))+blob(m,e,v[i])
    return b+bytes(n-len(b))
# ---------- GLSL 的写法 ----------
# SPLIT：给手机显卡的那套。骁龙 8 Gen 2、联发科 9200 这些没有 64 位整数（shaderInt64），一律拆成低、高两个 32 位，算出来一位不差；缓冲地址用 buffer_reference_uvec2 直接由两半拼。没见过的 64 位运算当场报，不许悄悄按分量算
SPLIT=bool(os.environ.get('SPLIT'));P64='uvec2' if SPLIT else 'uint64_t';I64=('i',64)
# 手机那套里，在分支里挑一张常量表、再按挑来的地址去读的：不许地址自己在“如果”里传来传去，只传离常量表开头多远（一个 int），读的时候再加上开头。
# 骁龙的驱动把挑来的地址编坏（2026-12-28，iQOO 13 的 Adreno 830：量桁那段单独算、等做完才读，老译法 7 号船壳量出 -12.3/3.3，该是 -12.9/4.4；换成这样就对了）：荣耀 Adreno 750 船厂里竹骨帆整个没有，iQOO 13 的 830 帆没了、褐色长条甩出去盖住半边海。画坏的几样（竹条 junkBatten、炮位 junkMount、三角帆的角 cvLow）全是这种读法，
# 画好的（多数西洋船的帆 atlasCuts、船壳、桅、旗）一样都不是。PICK=1 照旧传地址，走查和对照用
NEAR=SPLIT and not os.environ.get('PICK')
# 手机那套：按下标读写缓冲，下标一律夹在这块缓冲里头，不靠 if。Arm 自己的毛病清单（SDEN-3735689）里两条至今没修：3779191，写在 if 里、这回不走的读，驱动也会提前去做；3781554，顶点四个一组跑，没用到的也跑。
# 我们常拿贴图坐标当下标（vessel.inc 的 crew[index]），别的部件的坐标不是下标，提前一读就读到几百兆以外，掉线。夹不夹由 7 号专用常量定，只在 Mali 上开（mtl.mm 的 caged），别的显卡编的时候就折没了
CAGE=SPLIT and not GUARD;COUNT=CAGE and bool(os.environ.get('CAGE_COUNT'))
# 手机那套里，四个数按编号挑一个（p.pressure[j] 这种）也不许落内存：glslang 会先把四个数存进函数里的临时变量，再按算出来的地址读，手机显卡要另开一块随身内存。改成比编号直接选，结果一位不差。
# 帆和索具那份顶点从前这样用掉 912 字节，船身那份 112；Adreno 830 上船身好、竹骨帆缺一块（2026-12-28，某位玩家，0.1.4707），是不是它还没有真机坐实。LANE=1 照旧，对照用
WHOLE=SPLIT and not os.environ.get('LANE')
def two(op,a,b):
    if op in('and','or','xor'):return f'({a}{ {"and":"&","or":"|","xor":"^"}[op]}{b})'
    if op in('add','sub','mul','shl','lshr','ashr'):return f'{op}64({a},{b})'
    raise Bad('拆开的 64 位没写 '+op)
XY='xyzw'
def g(t):                                                  # LLVM 类型 → GLSL 类型名
    n=1
    if t[0]=='v':n,t=t[1],t[2]
    if n==1:return {('f',32):'float',('f',16):'float16_t',('i',32):'uint',('i',16):'uint16_t',('i',8):'uint8_t',('i',64):P64,('i',1):'bool'}[t]
    if SPLIT and t==I64:raise Bad('64 位的向量')
    return {('f',32):'vec',('f',16):'f16vec',('i',32):'uvec',('i',16):'u16vec',('i',8):'u8vec',('i',64):'u64vec',('i',1):'bvec'}[t]+str(n)
def sg(G):return 'int' if G=='uint' else G[1:] if re.fullmatch(r'uint\d+_t',G) else 'i'+G[1:]      # 无符号类型名 → 带符号的
def el(t):return t[2] if t[0]=='v' else t
def wide(t):return t[1] if t[0]=='v' else 1
def like(t,e):return ('v',t[1],e) if t[0]=='v' else e
def num(t,v):
    if v is None:v=0
    if t==('i',1):return 'true' if v else 'false'
    if SPLIT and t==I64:v=int(v)&(1<<64)-1;return f'uvec2({v&0xffffffff}u,{v>>32}u)'
    if t[0]=='i':return {32:f'{v}u',64:f'{v}ul',16:f'uint16_t({v}u)',8:f'uint8_t({v}u)'}[t[1]]
    s={16:'hf',32:''}[t[1]]
    if v!=v:return 'float16_t(uintBitsToFloat(0x7fc00000u))' if t[1]==16 else 'uintBitsToFloat(0x7fc00000u)'
    if abs(v)==float('inf'):return ('float16_t(' if t[1]==16 else '(')+f'uintBitsToFloat({0x7f800000 if v>0 else 0xff800000}u))'
    if t[1]==32:v=struct.unpack('<f',struct.pack('<f',v))[0]
    x=f'{v:.9g}'
    if not re.search(r'[.e]',x):x+='.'
    return f'({x}{s})' if v<0 or x[0]=='-' else x+s
def lit(t,v):
    if t[0]=='v':
        if v is None:v=[None]*t[1]
        if len({repr(e) for e in v})==1:return f'{g(t)}({num(t[2],v[0])})'
        return f'{g(t)}({",".join(num(t[2],e) for e in v)})'
    return num(t,v)
class Ptr:                                                 # 翻译时就知道指哪儿的指针
    def __init__(s,kind,root='',off=0,dyn=(),t=None):s.kind,s.root,s.off,s.dyn,s.t=kind,root,off,tuple(dyn),t
    def add(s,o,d=()):return Ptr(s.kind,s.root,s.off+o,s.dyn+tuple(d),s.t)
    def away(s):return '+'.join([*s.dyn]+([str(s.off)] if s.off or not s.dyn else []))      # 离开头多远
    def addr(s,z=0):
        if s.kind!='buf':raise Bad('不是缓冲指针 '+s.kind)
        o='+'.join([*s.dyn]+([str(s.off)] if s.off or not s.dyn else []));k=re.fullmatch(r'A\.b\[(\d+)\]|A\.ro',s.root)
        if GUARD=='夹' and k and z:o=f'caged({k[1] or 31}u,int({o}),{z}u)'      # 先夹再查：验夹住以后真不越界
        if GUARD and k and z:return f'guard({k[1] or 31}u,{s.root},{"int" if SPLIT else "int64_t"}({o}),{z}u)'
        if CAGE and k and z and s.dyn:return f'cage({k[1] or 31}u,{s.root},int({o}),{z}u)'
        q=s.root if not s.dyn and not s.off else f'far({s.root},int({o}))' if SPLIT else f'{s.root}+uint64_t(int64_t({o}))'
        return f'guardAny({q},{z}u)' if GUARD and z else q
HEAD='''#version 460
#extension GL_EXT_buffer_reference2 : require
#extension GL_EXT_scalar_block_layout : require
#extension GL_EXT_shader_explicit_arithmetic_types : require
#extension GL_EXT_shader_16bit_storage : require
#extension GL_EXT_shader_8bit_storage : require
#extension GL_EXT_nonuniform_qualifier : require
#extension GL_EXT_samplerless_texture_functions : require
#extension GL_EXT_shader_image_load_formatted : require
#extension GL_EXT_demote_to_helper_invocation : require
#extension GL_KHR_memory_scope_semantics : require
#extension GL_KHR_shader_subgroup_basic : require
#extension GL_KHR_shader_subgroup_arithmetic : require
#extension GL_KHR_shader_subgroup_ballot : require
#extension GL_KHR_shader_subgroup_quad : require
#extension GL_KHR_shader_subgroup_vote : require
#extension GL_ARB_shader_viewport_layer_array : enable
layout(set=0,binding=0) uniform texture2D t2[];layout(set=0,binding=0) uniform texture2DArray t2a[];layout(set=0,binding=0) uniform texture3D t3[];layout(set=0,binding=0) uniform textureCube tc[];layout(set=0,binding=0) uniform utexture2D u2[];
layout(set=0,binding=1) uniform image2D i2[];layout(set=0,binding=1) uniform image2DArray i2a[];layout(set=0,binding=1) uniform image3D i3[];layout(set=0,binding=1) uniform uimage2D iu2[];
layout(set=0,binding=2) uniform sampler smp[];layout(set=0,binding=2) uniform samplerShadow smpS[];
layout(set=1,binding=P0STAGE,std140) uniform Par{vec4 d[256];} P0;
layout(set=1,binding=STAGE,scalar) uniform Args{uint64_t ro;uint64_t b[31];uint t[64];uint s[16];uint own[16];uvec4 grid;uint n[32];uint64_t none,log;} A;      // ro 常量表；b 缓冲地址；t、s 大表里的格子号；own 源码里写死的采样器；n 每个缓冲多长（31 是常量表）、none 安全内存、log 越界账，都是 GUARD 用的
float pickRound(float x){return trunc(x+(x<0.?-.5:.5));}
uint low64(uint64_t v){uint a=uint(v),b=uint(v>>32);return a!=0u?uint(findLSB(a)):b!=0u?32u+uint(findLSB(b)):64u;}
uint ones64(uint64_t v){return uint(bitCount(uint(v))+bitCount(uint(v>>32)));}
vec4 unSrgb(uint v){vec4 c=unpackUnorm4x8(v);c.rgb=mix(c.rgb/12.92,pow((c.rgb+.055)/1.055,vec3(2.4)),greaterThan(c.rgb,vec3(.04045)));return c;}
'''
HALVES=HEAD.replace('#extension GL_EXT_scalar_block_layout','#extension GL_EXT_buffer_reference_uvec2 : require\n#extension GL_EXT_scalar_block_layout').replace('Args{uint64_t ro;uint64_t b[31]','Args{uvec2 ro;uvec2 b[31]').replace('uint64_t none,log','uvec2 none,log')
LOW8='uint low8(uint v){return v&255u;}\nuint low8(int v){return uint(v)&255u;}\nuint low8(bool v){return uint(v);}\n'
HALVES=re.sub(r'(?m)^uint (?:low|ones)64\(.*\n','',HALVES)+'''uint low64(uvec2 v){return v.x!=0u?uint(findLSB(v.x)):v.y!=0u?32u+uint(findLSB(v.y)):64u;}
uint ones64(uvec2 v){return uint(bitCount(v.x)+bitCount(v.y));}
uvec2 sign64(int v){return uvec2(uint(v),uint(v>>31));}
uvec2 add64(uvec2 a,uvec2 b){uint c;const uint l=uaddCarry(a.x,b.x,c);return uvec2(l,a.y+b.y+c);}
uvec2 sub64(uvec2 a,uvec2 b){uint c;const uint l=usubBorrow(a.x,b.x,c);return uvec2(l,a.y-b.y-c);}
uvec2 mul64(uvec2 a,uvec2 b){uint h,l;umulExtended(a.x,b.x,h,l);return uvec2(l,h+a.x*b.y+a.y*b.x);}
uvec2 shl64(uvec2 a,uvec2 n){const uint k=n.x&63u;return k==0u?a:k<32u?uvec2(a.x<<k,(a.y<<k)|(a.x>>(32u-k))):uvec2(0u,a.x<<(k-32u));}
uvec2 lshr64(uvec2 a,uvec2 n){const uint k=n.x&63u;return k==0u?a:k<32u?uvec2((a.x>>k)|(a.y<<(32u-k)),a.y>>k):uvec2(a.y>>(k-32u),0u);}
uvec2 ashr64(uvec2 a,uvec2 n){const uint k=n.x&63u;const int h=int(a.y);return k==0u?a:k<32u?uvec2((a.x>>k)|(a.y<<(32u-k)),uint(h>>k)):uvec2(uint(h>>(k-32u)),uint(h>>31));}
bool less64(uvec2 a,uvec2 b){return a.y<b.y||(a.y==b.y&&a.x<b.x);}
bool under64(uvec2 a,uvec2 b){return int(a.y)<int(b.y)||(a.y==b.y&&a.x<b.x);}
uvec2 far(uvec2 p,int o){return add64(p,sign64(o));}
'''
TEX={'texture_2d':('t2',2,0),'depth_2d':('t2',2,0),'depth_2d_array':('t2a',2,1),'texture_2d_array':('t2a',2,1),'texture_3d':('t3',3,0),'texture_cube':('tc',3,0)}
KIND={'t2':'sampler2D','t2a':'sampler2DArray','t3':'sampler3D','tc':'samplerCube'}
class Fn:
    def __init__(s,m,name,stage,meta,ro,fcs):
        s.m,s.name,s.stage,s.ro,s.fcs=m,name,stage,ro,fcs;s.val={};s.refs={};s.top=[];s.out=[];s.info={'stage':stage,'tex':{},'buf':{},'smp':{},'own':[],'in':[],'out':[],'color':[],'fc':[]};s.meta=meta;s.shared=[];s.n=0;s.loc={}
    # ---- 值 ----
    def v(s,p,t):
        t=s.m.r(t);x=p.at()
        if x[0]=='%':p.eat();return s.val[x] if x in s.val else s.late(x)
        if t[0]=='p':return s.ptr(p)
        if t[0] in 'as':return ('agg',const(s.m,p,t))
        return lit(t,const(s.m,p,t))
    def late(s,x):raise Bad('用在定义前 '+x)
    def ptr(s,p):
        x=p.eat()
        if x in('null','undef','poison'):return Ptr('buf','uvec2(0u)' if SPLIT else '0ul')
        if x[0]=='@':return s.gptr(x)
        if x[0]=='%':return s.val[x]
        if x=='getelementptr':p.got('inbounds');p.eat('(');r=s.gep(p);p.eat(')');return r
        raise Bad('指针 '+x)
    def gptr(s,x):
        sp_,t,_,ext,raw=s.m.glob[x]
        if ext:return Ptr('fc',x,t=t)
        if '__air_sampler_state' in x:
            k=[int(e)&(1<<64)-1 for e in re.findall(r'i64 (-?\d+)',raw)][0]
            if k not in s.info['own']:s.info['own'].append(k)
            return Ptr('smp',f'A.own[{s.info["own"].index(k)}]',t=k)
        if sp_==2:return Ptr('buf','A.ro',s.ro[x])
        if sp_==3:
            n='tg_'+re.sub(r'\W','_',x)[-40:]
            if n not in s.loc:s.loc[n]=1;s.shared.append(f'shared {s.decl(t,n)};')
            return Ptr('var',n,t=t)
        raise Bad('全局 '+x)
    def decl(s,t,n):
        t=s.m.r(t);d=''
        while t[0]=='a':d+=f'[{t[1]}]';t=s.m.r(t[2])
        return f'{s.gt(t)} {n}{d}'
    def gt(s,t):                                           # 含结构
        t=s.m.r(t)
        if t[0]=='p':return 'uint'
        if t[0]!='s':return g(t)
        k='S_'+str(zlib.crc32(repr(t).encode())%10**9)      # 不能用 hash()：Python 每回给的数不一样，源码没动转出来也不同，显卡当成新的，玩家每更新一版都白等重编（2026-12-28）
        if k not in s.refs:s.refs[k]='struct %s{%s};'%(k,''.join(s.decl(e,f'm{i}')+';' for i,e in enumerate(t[2])))
        return k
    def gep(s,p):
        t=typ(p);p.eat(',');pt=typ(p);b=s.v(p,pt);ix=[]
        while p.got(','):it=typ(p);ix.append(s.idx(p,it))
        if b.kind=='var':return s.path(b,t,ix)
        if b.kind=='texs':
            if len(ix)>1:ix=ix[1:]
            return Ptr('texs',b.root,b.off+(ix[0] if isinstance(ix[0],int) else 0),b.dyn+(() if isinstance(ix[0],int) else (ix[0],)),b.t)
        if b.kind!='buf':raise Bad('在 '+b.kind+' 上算地址')
        o,d=0,[];z=s.m.size(t)[0]
        def step(i,z):
            nonlocal o
            if isinstance(i,int):o+=i*z
            else:d.append(f'int({i})*{z}')
        step(ix[0],z)
        for i in ix[1:]:
            t=s.m.r(t)
            if t[0]=='s':q,t=s.m.field(t,i);o+=q
            else:t=t[2];step(i,s.m.size(t)[0] if t[0]!='x' else 0)
        return b.add(o,d)
    def idx(s,p,it):
        x=p.at()
        if re.fullmatch(r'-?\d+',x):p.eat();return int(x)
        return s.v(p,it)
    def path(s,b,t,ix):
        cur=s.m.r(b.t);root=b.root;t=s.m.r(t)
        if t!=cur:                                         # 按里面那层的类型来算：先钻到那一层，再从头数
            q=cur;pre='';hops=[]
            while q!=t and q[0]=='a':q=s.m.r(q[2]);hops.append(1)
            if q!=t:
                if b.dyn and b.dyn[0]==t:                   # 上一回已经指到某一格，再往后挪几格
                    root,last=b.dyn[1],b.dyn[2];return Ptr('var',f'{root}[{s.plus(last,ix[0])}]',t=t,dyn=(t,root,s.plus(last,ix[0])))
                raise Bad(f'临时数组按别的类型取 {cur} {t}')
            r=root+'[0]'*(len(hops)-1);k=ix[0];nm=f'{r}[{k if isinstance(k,int) else f"int({k})"}]';out=Ptr('var',nm,t=t,dyn=(t,r,k));ix=[0]+ix[1:];b=out;root=nm;cur=t
            if len(ix)==1:return out
        if ix[0]!=0:
            if b.dyn and b.dyn[0]==cur:root=f'{b.dyn[1]}[{s.plus(b.dyn[2],ix[0])}]'
            else:raise Bad('临时变量往外挪')
        last=None
        for i in ix[1:]:
            cur=s.m.r(cur)
            if cur[0]=='s':root+=f'.m{i}';cur=s.m.r(cur[2][i]);last=None
            else:last=(s.m.r(cur[2]),root,i);root+=f'[{i if isinstance(i,int) else f"int({i})"}]';cur=s.m.r(cur[2])
        return Ptr('var',root,t=cur,dyn=last or ())
    def plus(s,a,b):return a+b if isinstance(a,int) and isinstance(b,int) else '+'.join(str(x) if isinstance(x,int) else f'int({x})' for x in(a,b))
    def ref(s,t,al):
        al=max(1,min(al,16));n=f'R{al}_{g(t)}'
        if n not in s.refs:s.refs[n]=f'layout(buffer_reference,scalar,buffer_reference_align={al}) buffer {n}{{{g(t)} v;}};'
        return n
    def load(s,p,t,al):
        t=s.m.r(t)
        if p.kind=='var' and t[0]=='p':s.n+=1;s.top.append(f'uint h{s.n};');s.put(f'h{s.n}={s.leaf(p.root,p.t)};');return Ptr('tex',f'h{s.n}',t='r')
        if p.kind=='pick':
            s.n+=1;k=f'k{s.n}';t=s.m.r(t);s.top.append(f'{g(t)} {k};');s.put(f'{k}={p.root}?{s.load(p.t[0],t,al)}:{s.load(p.t[1],t,al)};');return k
        if p.kind=='fc':
            q=int(re.search(r'MTL_FC_INIT_(\d+)',p.root)[1]);n=f'fc{q}'
            if q not in s.info['fc']:s.info['fc'].append(q);s.shared.append(f'layout(constant_id={q+16}) const uint {n}=0u;')
            return f'{g(t)}({n})' if t!=('i',32) else n
        if p.kind=='buf' and p.root=='P0':
            if t[0] in 'as':pass
            else:return s.par(p,t)
        if p.kind=='var':
            if s.m.r(p.t)!=t:
                q=s.m.r(p.t);root=p.root
                while q!=t and q[0] in 'as':root,q=(root+'[0]',s.m.r(q[2])) if q[0]=='a' else (root+'.m0',s.m.r(q[2][0]))
                if q!=t:
                    if q[0]=='v' and t==q[2]:return root+'.x'
                    raise Bad(f'临时变量换类型读 {p.t} {t}')
                return root
            return p.root
        if p.kind=='texs':return Ptr('tex','A.t['+'+'.join([str(p.off),*[f'int({d})' for d in p.dyn]])+']',t=p.t)
        if t[0]=='p':return Ptr('buf',f'{s.ref(("i",64),8)}({p.addr(8)}).v')
        if t[0]=='a':return ('list',[s.load(p.add(i*s.m.size(t[2])[0]),t[2],min(al,s.m.size(t[2])[1])) for i in range(t[1])])
        if t[0]=='s':return ('list',[s.load(p.add(s.m.field(t,i)[0]),e,min(al,s.m.size(e)[1])) for i,e in enumerate(t[2])])
        return f'{s.ref(t,al)}({p.addr(s.m.size(t)[0])}).v'
    def leaf(s,n,t):                                       # 一路钻到头一个
        t=s.m.r(t)
        while t[0] in 'as':n,t=(n+'[0]',s.m.r(t[2])) if t[0]=='a' else (n+'.m0',s.m.r(t[2][0]))
        return n
    def par(s,p,t):                                        # 从 P0 按字节位置取
        e,n=el(t),wide(t)
        if t==('i',64):q=s.par(p,('v',2,('i',32)));return q if SPLIT else f'packUint2x32({q})'
        if e not in(('f',32),('i',32)):raise Bad(f'常数通道里的类型 {t}')
        if not p.dyn:
            if p.off%4 or p.off%16//4+n>4:c=[f'P0.d[{(p.off+4*i)//16}].{XY[(p.off+4*i)%16//4]}' for i in range(n)];v=c[0] if n==1 else f'vec{n}({",".join(c)})'
            else:v=f'P0.d[{p.off//16}].{XY[p.off%16//4:p.off%16//4+n]}'
        else:
            o='+'.join([*p.dyn]+([str(p.off)] if p.off else []));s.n+=1;k=f'o{s.n}';s.put(f'int {k}={o};')
            c=[f'P0.d[({k}+{4*i})>>4][(({k}+{4*i})>>2)&3]' for i in range(n)];v=c[0] if n==1 else f'P0.d[{k}>>4]' if n==4 and p.off%16==0 and all(re.search(r'\*(16|32|48|64|80|96|112|128)$',d) for d in p.dyn) else f'P0.d[{k}>>4].{XY[:n]}' if p.off%16==0 and all(re.search(r'\*(16|32|48|64|80|96|112|128)$',d) for d in p.dyn) else f'vec{n}({",".join(c)})'
        return v if e[0]=='f' else f'floatBitsToUint({v})'
    def new(s,x,t,e):                                      # 定义一个值
        if isinstance(e,(Ptr,tuple)):s.val[x]=e;return
        n='v'+re.sub(r'\W','_',x[1:]);s.val[x]=n;t=s.m.r(t)
        if x in s.far:s.top.append(f'{g(t)} {n};');s.put(f'{n}={e};')
        else:s.put(f'{g(t)} {n}={e};')
    def put(s,l):s.out.append(l)
    # ---- 一条指令 ----
    def inst(s,l):
        l=re.sub(r', ![\w.]+ !\d+|, !\w+ !\{\}','',l);p=P(l);x=None
        if p.at(1)=='=':x=p.eat();p.eat()
        op=p.eat()
        if op in('tail','musttail','notail'):op=p.eat()
        fl=lambda:[p.eat() for _ in iter(lambda:p.at() in('fast','nnan','ninf','nsz','arcp','contract','afn','reassoc','nuw','nsw','exact','inbounds','volatile','atomic'),False)]
        if op=='call':
            fl()
            while p.at() in('zeroext','signext','noundef','nonnull'):p.eat()
            t=typ(p);f=p.eat()[1:];p.eat('(');a=[]
            while not p.got(')'):
                at=typ(p)
                while p.at() in('noundef','nocapture','readonly','writeonly','readnone','nonnull','noalias','zeroext','signext','returned','immarg','align','dereferenceable') or p.at()[0]=='"':
                    k=p.eat()
                    if k=='align':p.eat()
                    if k=='dereferenceable':p.eat('(');p.eat();p.eat(')')
                a.append((at,s.v(p,at)));p.got(',')
            r=s.call(f,t,a)
            if x and r is not None:s.new(x,t,r)
            return
        fl()
        if op=='getelementptr':s.val[x]=s.gep(p);return
        if op=='alloca':
            t=typ(p);n='a'+re.sub(r'\W','_',x[1:]);s.top.append(s.decl(t,n)+';');s.val[x]=Ptr('var',n,t=t);return
        if op=='load':
            t=typ(p);p.eat(',');q=s.v(p,typ(p));al=1
            if p.got(','):p.eat('align');al=int(p.eat())
            s.new(x,t,s.load(q,t,al));return
        if op=='store':
            t=typ(p);e=s.v(p,t);p.eat(',');q=s.v(p,typ(p));al=1
            if p.got(','):p.eat('align');al=int(p.eat())
            if q.kind=='pick':raise Bad('往挑出来的指针里写')
            if isinstance(e,Ptr) and e.kind=='tex' and q.kind=='var':s.put(f'{s.leaf(q.root,q.t)}={e.root};');return
            if isinstance(e,(Ptr,tuple)):raise Bad('存一整个结构')
            s.put(f'{s.load(q,t,al)}={e};');return
        if op in('fadd','fsub','fmul','fdiv','frem','add','sub','mul','udiv','sdiv','urem','srem','and','or','xor','shl','lshr','ashr'):
            t=s.m.r(typ(p));a=s.v(p,t);p.eat(',');b=s.v(p,t);G=g(t);S=re.sub(r'^uvec','ivec',G).replace('u16vec','i16vec').replace('u64vec','i64vec');S={'uint':'int','uint16_t':'int16_t','uint8_t':'int8_t','uint64_t':'int64_t'}.get(S,S)
            if el(t)==('i',1):
                if op=='xor' and b in('true',f'{G}(true)'):e=f'!{a}' if G=='bool' else f'not({a})'
                elif G=='bool':e=f'({a}{ {"and":"&&","or":"||","xor":"!="}[op]}{b})'
                else:U=f'uvec{t[1]}';e=f'{G}({U}({a}){ {"and":"&","or":"|","xor":"^"}[op]}{U}({b}))'
            elif SPLIT and el(t)==I64:e=two(op,a,b)
            elif op=='frem':e=f'({a}-{b}*trunc({a}/{b}))'
            elif op in('sdiv','srem','ashr'):e=f'{G}({S}({a}){ {"sdiv":"/","srem":"%","ashr":">>"}[op]}{S}({b}))'
            else:
                e=f'({a}{ {"fadd":"+","fsub":"-","fmul":"*","fdiv":"/","add":"+","sub":"-","mul":"*","udiv":"/","urem":"%","and":"&","or":"|","xor":"^","shl":"<<","lshr":">>"}[op]}{b})'
                if el(t)[0]=='i' and el(t)[1]<32:e=f'{G}{e}'
            s.new(x,t,e);return
        if op=='fneg':t=s.m.r(typ(p));s.new(x,t,f'(-{s.v(p,t)})');return
        if op=='freeze':t=typ(p);s.new(x,t,s.v(p,t));return
        if op in('icmp','fcmp'):
            c=p.eat();t=s.m.r(typ(p));a=s.v(p,t);p.eat(',');b=s.v(p,t);rt=like(t,('i',1))
            if t[0]=='p':
                if c not in('eq','ne'):raise Bad('比指针')
                s.new(x,rt,f'({a.addr()}{ {"eq":"==","ne":"!="}[c]}{b.addr()})');return
            if op=='fcmp':
                if c in('ord','uno'):
                    e=f'isnan({a})' if t[0]!='v' else f'isnan({a})';e=f'({e}||isnan({b}))' if t[0]!='v' else None
                    if e is None:raise Bad('fcmp 向量 '+c)
                    s.new(x,rt,e if c=='uno' else '!'+e);return
                c=c[1:]
            elif SPLIT and el(t)==I64 and c not in('eq','ne'):s.new(x,rt,{'lt':f'less64({a},{b})','gt':f'less64({b},{a})','ge':f'!less64({a},{b})','le':f'!less64({b},{a})'}[c[1:]] if c[0]=='u' else {'lt':f'under64({a},{b})','gt':f'under64({b},{a})','ge':f'!under64({a},{b})','le':f'!under64({b},{a})'}[c[1:]]);return
            else:
                if c[0]=='s':G=g(t);S={'uint':'int','uint16_t':'int16_t','uint8_t':'int8_t','uint64_t':'int64_t'}.get(G,'i'+G[1:]);a,b=f'{S}({a})',f'{S}({b})'
                c={'s':c[1:],'u':c[1:]}.get(c[0],c)
            if t[0]=='v':e={'eq':'equal','ne':'notEqual','lt':'lessThan','le':'lessThanEqual','gt':'greaterThan','ge':'greaterThanEqual'}[c]+f'({a},{b})'
            else:e=f'({a}{ {"eq":"==","ne":"!=","lt":"<","le":"<=","gt":">","ge":">="}[c]}{b})'
            s.new(x,rt,e);return
        if op=='select':
            ct=s.m.r(typ(p));c=s.v(p,ct);p.eat(',');t=s.m.r(typ(p));a=s.v(p,t);p.eat(',');typ(p);b=s.v(p,t)
            if t[0]=='p':
                if NEAR and a.kind==b.kind=='buf' and a.root==b.root=='A.ro':n='v'+re.sub(r'\W','_',x[1:]);s.top.append(f'int {n};');s.put(f'{n}={c}?{a.away()}:{b.away()};');s.val[x]=Ptr('buf','A.ro',0,(n,));return
                if a.kind=='buf' and b.kind=='buf':s.new2(x,f'({c}?{a.addr()}:{b.addr()})');return
                if a.kind==b.kind=='var':q=Ptr('pick',c,t=(a,b));s.val[x]=q;return      # 两个临时变量里挑一个：只许拿来读
                raise Bad('挑指针 '+a.kind)
            if ct[0]=='v':e=f'mix({b},{a},{c})' if el(t)!=('i',1) and el(t)[1]!=16 or el(t)==('f',16) else f'{g(t)}({",".join(f"{c}.{XY[i]}?{a}.{XY[i]}:{b}.{XY[i]}" for i in range(t[1]))})'
            else:e=f'({c}?{a}:{b})'
            s.new(x,t,e);return
        if op=='extractelement':
            t=s.m.r(typ(p));a=s.v(p,t);p.eat(',');k=s.idx(p,typ(p));
            if WHOLE and not isinstance(k,int):
                e=f'{a}.{XY[t[1]-1]}'
                for i in range(t[1]-1):e=f'mix({e},{a}.{XY[i]},int({k})=={i})' if t[2] in(('f',32),('f',16),('i',32)) else f'(int({k})=={i}?{a}.{XY[i]}:{e})'
                s.new(x,t[2],e);return
            s.new(x,t[2],f'{a}.{XY[k]}' if isinstance(k,int) else f'{a}[int({k})]');return
        if op=='insertelement':
            t=s.m.r(typ(p));un=p.at() in('undef','poison');a=s.v(p,t);p.eat(',');e=s.v(p,typ(p));p.eat(',');k=s.idx(p,typ(p))
            if isinstance(k,int):s.new(x,t,f'{g(t)}({",".join(e if i==k else (num(t[2],0) if un else f"{a}.{XY[i]}") for i in range(t[1]))})')
            elif WHOLE:s.new(x,t,f'{g(t)}({",".join(f"mix({a}.{XY[i]},{e},int({k})=={i})" if t[2] in(("f",32),("f",16),("i",32)) else f"int({k})=={i}?{e}:{a}.{XY[i]}" for i in range(t[1]))})')
            else:s.new(x,t,a);s.put(f'{s.val[x]}[int({k})]={e};')
            return
        if op=='shufflevector':
            t=s.m.r(typ(p));a=s.v(p,t);p.eat(',');typ(p);b=s.v(p,t);p.eat(',');mt=s.m.r(typ(p));M=const(s.m,p,mt)or[None]*mt[1];n=t[1];rt=('v',mt[1],t[2])
            if all(k is not None and k<n for k in M):e=f'{a}.{"".join(XY[k] for k in M)}'
            elif all(k is None or k<n for k in M):e=f'{a}.{"".join(XY[k or 0] for k in M)}'
            elif all(k is not None and k>=n for k in M):e=f'{b}.{"".join(XY[k-n] for k in M)}'
            else:e=f'{g(rt)}({",".join(num(t[2],0) if k is None else f"{a}.{XY[k]}" if k<n else f"{b}.{XY[k-n]}" for k in M)})'
            s.new(x,rt,e);return
        if op=='extractvalue':
            t=s.m.r(typ(p));a=s.v(p,t);p.eat(',');k=int(p.eat())
            if not isinstance(a,tuple):raise Bad('拆 '+str(a))
            e=a[1][k]
            if a[0]=='agg':e=lit(s.m.r(t[2][k] if t[0]=='s' else t[2]),e)
            s.new(x,t[2][k] if t[0]=='s' else t[2],e);return
        if op=='insertvalue':
            t=s.m.r(typ(p));a=s.v(p,t);p.eat(',');e=s.v(p,typ(p));p.eat(',');k=int(p.eat());T=t[2] if t[0]=='s' else [t[2]]*t[1]
            L=list(a[1]) if a[0]=='list' else [lit(s.m.r(T[i]),(a[1] or [None]*len(T))[i]) if s.m.r(T[i])[0] not in 'as' else ('agg',(a[1] or [None]*len(T))[i]) for i in range(len(T))]
            L[k]=e;s.val[x]=('list',L);return
        if op in('zext','sext','trunc','fpext','fptrunc','bitcast','sitofp','uitofp','fptosi','fptoui','ptrtoint','inttoptr'):
            t=s.m.r(typ(p));a=s.v(p,t);p.eat('to');r=s.m.r(typ(p));G=g(r) if r[0]!='p' else ''
            if SPLIT and I64 in(el(t),el(r)) and op in('sext','zext','trunc','uitofp','sitofp','fptoui','fptosi'):
                if t[0]=='v' or r[0]=='v':raise Bad('64 位的向量')
                if el(r)==I64 and op=='zext':e=f'uvec2({a}?1u:0u,0u)' if t==('i',1) else f'uvec2(uint({a}),0u)'
                elif el(r)==I64 and op=='sext':q=f'({a}?-1:0)' if t==('i',1) else f'int({sg(g(t))}({a}))';e=f'sign64({q})'
                elif el(t)==I64 and op=='trunc':e=f'(({a}.x&1u)!=0u)' if r==('i',1) else f'{G}({a}.x)'
                else:raise Bad('拆开的 64 位没写 '+op)
            elif op=='sext':
                if el(t)==('i',1):e=f'{G}(-ivec{t[1]}({a}))' if t[0]=='v' else f'({a}?{G}(~0ul):{G}(0u))'
                else:S={'uint':'int','uint16_t':'int16_t','uint8_t':'int8_t'}.get(g(t),'i'+g(t)[1:]);W={'uint':'int','uint64_t':'int64_t','uint16_t':'int16_t'}.get(G,'i'+G[1:]);e=f'{G}({W}({S}({a})))'
            elif op=='trunc' and el(r)==('i',1):e=f'(({a}&1u)!=0u)' if r[0]!='v' else None
            elif op=='bitcast':e=s.cast(t,r,a)
            elif op in('ptrtoint','inttoptr'):
                if op=='inttoptr':s.val[x]=Ptr('buf',a);return
                e=a.addr()
            elif op in('zext','trunc','fpext','fptrunc','uitofp'):e=f'{G}({a})'
            else:raise Bad(op)
            if e is None:raise Bad(l)
            s.new(x,r,e);return
        raise Bad('指令 '+l)
    def new2(s,x,e):n='v'+re.sub(r'\W','_',x[1:]);s.top.append(f'{P64} {n};');s.put(f'{n}={e};');s.val[x]=Ptr('buf',n)
    def cast(s,t,r,a):
        e,f=el(t),el(r)
        if t==r:return a
        if wide(t)==wide(r):
            k=(e,f);F={(('f',32),('i',32)):'floatBitsToUint',(('i',32),('f',32)):'uintBitsToFloat',(('f',16),('i',16)):'float16BitsToUint16',(('i',16),('f',16)):'uint16BitsToFloat16'}
            if k in F:return f'{F[k]}({a})'
        F={(('v',2,('f',16)),('i',32)):'packFloat2x16',(('i',32),('v',2,('f',16))):'unpackFloat2x16',(('v',2,('i',16)),('i',32)):'packUint2x16',(('i',32),('v',2,('i',16))):'unpackUint2x16',(('v',4,('i',8)),('i',32)):'pack32',(('i',32),('v',4,('i',8))):'unpack8',(('v',2,('i',32)),('i',64)):'packUint2x32',(('i',64),('v',2,('i',32))):'unpackUint2x32'}
        if SPLIT and (t,r) in((('v',2,('i',32)),I64),(I64,('v',2,('i',32)))):return a
        if (t,r) in F:return f'{F[t,r]}({a})'
        if SPLIT and I64 in(t,r):a={True:f'floatBitsToUint({a})',False:f'uintBitsToFloat({a})'}[r==I64] if ('v',2,('f',32)) in(t,r) else None;return a or s.no64(t,r)
        if t==('v',2,('f',32)) and r==('i',64):return f'packUint2x32(floatBitsToUint({a}))'
        if r==('v',2,('f',32)) and t==('i',64):return f'uintBitsToFloat(unpackUint2x32({a}))'
        raise Bad(f'换看法 {t} {r}')
    def no64(s,t,r):raise Bad(f'拆开的 64 位换看法 {t} {r}')
    # ---- 内建函数 ----
    def call(s,f,t,a):
        if SPLIT and (t and t!=('void',) and s.m.r(t)==I64 or any(s.m.r(q)==I64 and not re.match(r'uvec2\(\d+u,\d+u\)$',str(v)) for q,v in a)) and not re.match(r'air\.(popcount|ctz)\.',f):raise Bad('拆开的 64 位进了 '+f)
        A=[e for _,e in a];T=[s.m.r(k) for k,_ in a];t=s.m.r(t)
        if f.startswith(('llvm.lifetime','llvm.dbg','llvm.assume','llvm.experimental.noalias')):return None
        if f.startswith('llvm.memcpy'):
            d,q,n=A[0],A[1],int(re.match(r'(?:uvec2\()?(\d+)',A[2])[1])
            if d.kind==q.kind=='var':
                if s.m.r(d.t)!=s.m.r(q.t):raise Bad('整块抄，类型不一样')
                s.put(f'{d.root}={q.root};');return None
            if d.kind=='buf' and q.kind=='buf':
                o=0
                while o<n:
                    w=next(k for k in(16,8,4) if n-o>=k);u=('v',w//4,('i',32)) if w>4 else ('i',32);s.put(f'{s.load(d.add(o),u,4)}={s.load(q.add(o),u,4)};');o+=w
                return None
            if d.kind=='var' and q.kind=='buf':s.fill(d.root,d.t,lambda t_,o:s.load(q.add(o),t_,4));return None
            if d.kind=='buf' and q.kind=='var':s.spill(q.root,q.t,d);return None
        if f.startswith('llvm.memset'):
            d,n=A[0],int(re.match(r'(?:uvec2\()?(\d+)',A[2])[1])
            if not re.match(r'uint8_t\(0u\)',A[1]):raise Bad('填的不是零')
            if d.kind=='var' and s.m.size(d.t)[0]==n:s.fill(d.root,d.t,lambda t_,o:lit(t_,zero(s.m,t_)));return None
            if d.kind=='buf':
                for o in range(0,n,4):s.put(f'{s.load(d.add(o),("i",32),4)}=0u;')
                return None
            if d.kind=='var' and d.t and n<s.m.size(d.t)[0]:s.fill(d.root,d.t,lambda t_,o:lit(t_,zero(s.m,t_)) if o<n else None);return None
            raise Bad('memset 一截')
        m=re.match(r'llvm\.(fabs|sqrt|floor|ceil|trunc|sin|cos|exp|exp2|log2|pow|fma|fmuladd|minnum|maxnum|umin|umax|smin|smax|abs|ctpop|usub\.sat|fshl)\.',f)
        if m:
            k=m[1];G=g(t);S=sg(G)
            if k in('umin','umax'):return f'{k[1:]}({A[0]},{A[1]})'
            if k in('smin','smax'):return f'{G}({k[1:]}({S}({A[0]}),{S}({A[1]})))'
            if k=='abs':return f'{G}(abs({S}({A[0]})))'
            if k=='usub.sat':return f'({A[0]}-min({A[0]},{A[1]}))'
            if k=='fshl':return f'(({A[0]}<<({A[2]}&31u))|(({A[1]}>>1u)>>(31u-({A[2]}&31u))))'
            if k=='ctpop':return f'{G}(bitCount({A[0]}))'
            if k in('fma','fmuladd'):return f'({A[0]}*{A[1]}+{A[2]})'
            return {'fabs':'abs','minnum':'min','maxnum':'max'}.get(k,k)+f'({",".join(A)})'
        if not f.startswith('air.'):raise Bad('没展开的 '+f)
        f=f[4:];b=re.sub(r'(\.v\d)?\.?[fiu]\d+$','',f)
        if f.startswith('convert.'):
            _,ra,_,fa,_=(f.split('.')+[''])[:5];S=T[0];G=g(t);e=A[0]
            if ra=='f':
                if fa=='s':e=f'{sg(g(S)) if el(S)[1]>1 else 'int'}({e})'
                return f'{G}({e})'
            if fa!='f':return f'{G}({e})'
            if el(S)[1]==16:e=f'{g(like(S,("f",32)))}({e})'
            if ra=='u':return f'{G}(max({e},0.))'
            return f'{G}({sg(G)}({e}))'
        if f.startswith('fast_'):b=b[5:]
        F1={'sin':'sin','cos':'cos','tan':'tan','asin':'asin','acos':'acos','atan':'atan','sqrt':'sqrt','rsqrt':'inversesqrt','exp':'exp','exp2':'exp2','log':'log','log2':'log2','floor':'floor','ceil':'ceil','trunc':'trunc','fract':'fract','fabs':'abs','sign':'sign','tanh':'tanh','sinh':'sinh','cosh':'cosh','fmin':'min','fmax':'max','clamp':'clamp','mix':'mix','dot':'dot','atan2':'atan','pow':'pow','powr':'pow','any':'any','all':'all','dfdx':'dFdx','dfdy':'dFdy','fwidth':'fwidth','fma':'fma'}
        if b in F1 and not (b=='clamp' and re.search(r'clamp\.[su]\.',f)):
            G=g(t)
            if b in('mix','clamp') and T[0][0]=='v' and any(x[0]!='v' for x in T):A=[e if x[0]=='v' else f'{G}({e})' for e,x in zip(A,T)]
            if el(T[0])==('f',16) and b in('exp','exp2','log','log2','pow','powr','sin','cos','tan','atan2','atan','asin','acos','tanh','sinh','cosh','dfdx','dfdy','fwidth'):W=g(like(T[0],('f',32)));return f'{G}({F1[b]}({",".join(f"{W}({e})" for e in A)}))'
            return f'{F1[b]}({",".join(A)})'
        if b in('fmax3','fmin3'):k=b[1:4];return f'{k}({A[0]},{k}({A[1]},{A[2]}))'
        if b=='fmedian3':return f'max(min({A[0]},{A[1]}),min(max({A[0]},{A[1]}),{A[2]}))'
        if b=='fmod':return f'({A[0]}-{A[1]}*trunc({A[0]}/{A[1]}))'
        if b=='saturate':G=g(t);return f'clamp({A[0]},{num(el(t),0.)},{num(el(t),1.)})'
        if b=='round':
            n=wide(t);W='f' in str(el(t)) and el(t)[1]==16
            if n==1:return f'{g(t)}(pickRound({A[0]}))'
            return f'{g(t)}({",".join(f"pickRound({A[0]}.{XY[i]})" for i in range(n))})'
        if b=='rint':return f'roundEven({A[0]})'
        m=re.match(r'(min|max|clamp|abs|mad24|mul_hi|popcount|clz|ctz|reverse_bits)(?:\.([su]))?\.',f)
        if m:
            G=g(t);S=sg(G)
            if m[1] in('popcount','ctz') and t==('i',64):      # Vulkan 这两条只认 32 位；给 64 位的，英伟达和校验层都不吭声，英特尔直接不给管线
                return f'{G}({"ones64" if m[1]=="popcount" else "low64"}({A[0]}))'
            if m[1]=='popcount':return f'{G}(bitCount({A[0]}))'
            if m[1]=='ctz':return f'{G}(min(uint(findLSB({A[0]})),32u))' if t==('i',32) else f'{G}(findLSB({A[0]}))'
            if m[1] in('min','max','clamp','abs'):
                if m[2]=='u':return f'{m[1]}({",".join(A)})'
                return f'{G}({m[1]}({",".join(f"{S}({e})" for e in A)}))'
        if f.startswith('unpack.unorm4x8.srgb'):return f'unSrgb({A[0]})'
        if f.startswith('unpack.unorm4x8'):return f'unpackUnorm4x8({A[0]})'
        if f=='discard_fragment':s.put('demote;');return None
        if f=='wg.barrier':s.put('controlBarrier(gl_ScopeWorkgroup,gl_ScopeWorkgroup,gl_StorageSemanticsBuffer|gl_StorageSemanticsShared|gl_StorageSemanticsImage,gl_SemanticsAcquireRelease);');return None
        if f=='get_read_sampler':return Ptr('smp','')
        if f.startswith('is_null_texture_'):return f'({A[0].root}<4u)'      # 1 到 3 号格子是替身留的空贴图，没绑的都指到那儿
        if f.startswith('get_null_texture_'):return Ptr('tex',{'texture_2d':'1u','depth_2d':'1u','texture_2d_array':'2u','depth_2d_array':'2u','texture_3d':'3u'}[f[9:]],t='r')
        if f=='get_num_samples.i32':s.info['samples']=1;k='layout(constant_id=15) const uint samplesN=1u;';s.shared+=[k]*(k not in s.shared);return 'samplesN'
        if f=='simd_is_first':return 'subgroupElect()'
        m=re.match(r'simd_(sum|prefix_exclusive_sum|broadcast_first|min|max|or|and)\.',f)
        if m:return {'sum':'subgroupAdd','prefix_exclusive_sum':'subgroupExclusiveAdd','broadcast_first':'subgroupBroadcastFirst','min':'subgroupMin','max':'subgroupMax','or':'subgroupOr','and':'subgroupAnd'}[m[1]]+f'({A[0]})'
        if f.startswith('quad_and.'):q=A[0];return f'({q}&subgroupQuadSwapHorizontal({q})&subgroupQuadSwapVertical({q})&subgroupQuadSwapDiagonal({q}))'
        m=re.match(r'atomic\.(global|local)\.(\w+)(?:\.([su]))?\.i32$',f)
        if m:
            L=s.load(A[0],('i',32),4);k=m[2]
            if k=='store':s.put(f'atomicExchange({L},{A[1]});');return None
            if k=='load':return f'atomicAdd({L},0u)'
            q={'add':'atomicAdd','sub':'atomicAdd','min':'atomicMin','max':'atomicMax','and':'atomicAnd','or':'atomicOr','xor':'atomicXor','xchg':'atomicExchange'}
            if m[3]=='s' and k in('min','max') and A[0].kind=='buf':
                s.refs['R4_sint']='layout(buffer_reference,scalar,buffer_reference_align=4) buffer R4_sint{int v;};';return f'uint({q[k]}(R4_sint({A[0].addr(4)}).v,int({A[1]})))'
            if k not in q or m[3]=='s':raise Bad('原子 '+f)
            return f'{q[k]}({L},{"-"*(k=="sub")}{A[1]})'
        if f=='normalize_function_constant_predicate.i8':return A[0]
        return s.tex(f,t,a,A,T)
    def fill(s,root,t,get,o=0):
        t=s.m.r(t)
        if t[0]=='a':
            for i in range(t[1]):s.fill(f'{root}[{i}]',t[2],get,o+i*s.m.size(t[2])[0])
        elif t[0]=='s':
            for i in range(len(t[2])):q,e=s.m.field(t,i);s.fill(f'{root}.m{i}',e,get,o+q)
        elif (e:=get(t,o)) is not None:s.put(f'{root}={e};')
    def spill(s,root,t,d):
        t=s.m.r(t)
        if t[0]=='a':[s.spill(f'{root}[{i}]',t[2],d.add(i*s.m.size(t[2])[0])) for i in range(t[1])]
        elif t[0]=='s':[s.spill(f'{root}.m{i}',s.m.field(t,i)[1],d.add(s.m.field(t,i)[0])) for i in range(len(t[2]))]
        else:s.put(f'{s.load(d,t,4)}={root};')
    def tex(s,f,t,a,A,T):
        m=re.match(r'(sample|sample_compare|read|write|gather|gather_compare|get_width|get_height|get_depth|get_array_size|get_num_mip_levels)_(texture_2d_array|texture_2d|texture_3d|texture_cube|depth_2d_array|depth_2d)(_grad)?(?:\.(.*))?$',f)
        if not m:raise Bad('显卡指令 '+f)
        op,k,grad=m[1],m[2],m[3];tab,dim,arr=TEX[k];q=A[0]
        if q.kind!='tex':raise Bad('贴图从 '+q.kind)
        k='I'+tab[1:] if q.t=='w' else tab;T_=f'{tab}[{q.root}]';lod0=s.stage!='fragment'
        if op in('get_width','get_height','get_depth'):
            i={'get_width':0,'get_height':1,'get_depth':2}[op]
            if q.t=='w':return f'uint(imageSize({"i"+tab[1:]}[{q.root}])[{i}])'
            return f'uint(textureSize({T_},int({A[1]}))[{i}])'
        if op=='get_num_mip_levels':return f'uint(textureQueryLevels({T_}))'
        if op=='get_array_size':return f'uint(textureSize({T_},0).z)'
        if op=='write':
            c=A[1];z=A[2+arr];l=A[3+arr]
            if l!='0u':raise Bad('写到别的层 '+l)
            c=f'ivec3(ivec2({c}),int({A[2]}))' if arr else f'ivec{dim}({c})'
            if el(T[2+arr])[0]!='f':raise Bad('写整数贴图')
            s.put(f'imageStore(i{tab[1:]}[{q.root}],{c},vec4({z}));');return None
        rt=s.m.r(t);vt=s.m.r(rt[2][0]);out=lambda e:('list',[f'{g(vt)}({e}{"" if wide(vt)==4 else ".x"})','uint8_t(1u)'])
        if op=='read':
            c=A[2];i=3+arr;off=A[i];l=A[i+1]
            if off not in(f'uvec{dim}(0u)','uvec2(0u)'):c=f'({c}+{off})'
            c=f'ivec3(ivec2({c}),int({A[3]}))' if arr else f'ivec{dim}({c})';return out(f'texelFetch({tab}[A.t[{q.both}]],{c},int({l}))' if getattr(q,'both',None) else f'texelFetch({T_},{c},int({l}))')
        S=A[1];sh='S' if 'compare' in op else '';sm=f'smp{sh}[{S.root}]';C=f'{KIND[tab]}{"Shadow" if sh else ""}({T_},{sm})';i=2+('compare' in op);c=A[i];i+=1
        if S.t and S.t>>15&1:c=f'({c}/vec{dim}(textureSize({T_},0){".xy" if arr else ""}))'
        if arr:c=f'vec3({c},float({A[i]}))';i+=1
        if sh:c=f'vec{3+arr}({c},{A[i]})';i+=1
        if grad:dx,dy,ml=A[i:i+3];off=A[i+4];s.no0(off,ml);return out(f'textureGrad({C},{c},{dx},{dy})')
        off=A[i+1]
        if op=='gather':s.no0(off);return out(f'textureGather({C},{c},int({A[i+2]}))')
        if op=='gather_compare':s.no0(off);return ('list',[f'textureGather({C},{c}.xy,{c}.z)','uint8_t(1u)'])
        lv,lb,ml=A[i+2:i+5];s.no0(ml)
        z='' if off==f'uvec{dim}(0u)' else f',ivec{dim}({off})';o='Offset' if z else ''
        if z and not re.fullmatch(r'uvec\d\([\d,u]+\)',off):raise Bad('取样偏移不是常数')
        w=(lambda e:('list',[f'{g(vt)}({e})','uint8_t(1u)'])) if sh else out
        if sh and arr:
            if z or lv=='true' and lb!='0.':raise Bad('带层的深度比较，层数不是零')
            return w(f'textureGrad({C},{c},vec2(0.),vec2(0.))')
        if lv=='true' or lod0:return w(f'textureLod{o}({C},{c},{lb if lv=="true" else "0."}{z})')
        if lv!='false':raise Bad('层数是变的')
        return w(f'texture{o}({C},{c}{z}{"" if re.fullmatch(r"0[.]", lb) else ","+lb})')
    def no0(s,*e):
        for x in e:
            if not re.fullmatch(r'(uvec\d\(0u\)|0\.)',x):raise Bad('没做的取样参数 '+x)
    # ---- 整个函数 ----
    def build(s):
        ret,args,body=s.m.fn[s.name];B={};order=[];cur=None;pre=[]
        for l in body.splitlines():
            q=re.match(r'^([\w.$-]+|"[^"]+"):',l)
            if q:cur='%'+q[1];B[cur]=[];order.append(cur);continue
            if not l.strip() or l.lstrip()[0]==';':continue
            if cur is None:cur='%entry';B[cur]=[];order.append(cur)
            B[cur].append(l.strip())
        if order and order[0]=='%entry':                    # 没写名字的头一块，名字是参数个数
            n='%'+str(args.count('%') if False else len(s.split(args)));B[n]=B.pop('%entry');order[0]=n
        s.B=B;entry=order[0];s.args(args)
        succ={};s.phi={}
        for b in order:
            t=B[b][-1];succ[b]=re.findall(r'label (%[\w.$-]+|%"[^"]+")',t) if t.startswith('br') else []
            s.phi[b]=[l for l in B[b] if ' = phi ' in l];B[b]=[l for l in B[b] if ' = phi ' not in l]
        seen={entry};st=[entry]
        while st:
            for x in succ[st.pop()]:
                if x not in seen:seen.add(x);st.append(x)
        order=[b for b in order if b in seen];s.succ=succ
        where={};s.far=set()
        for b in order:
            for l in B[b]+s.phi[b]:
                q=re.match(r'(%[\w.$-]+) = ',l)
                if q:where[q[1]]=b
        for b in order:
            for l in B[b]:
                for u in re.findall(r'%[\w.$-]+',l.split(' = ',1)[-1]):
                    if where.get(u,b)!=b:s.far.add(u)
            for l in s.phi[b]:
                for v_,pb in re.findall(r'\[ ([^\]]*?), (%[\w.$-]+) \]',l):
                    for u in re.findall(r'%[\w.$-]+',v_):
                        if u in where and where[u]!=pb:s.far.add(u)
        s.graph(order,entry)
        src={}                                             # 哪些挑来的地址，来源全在常量表里
        for b in order if NEAR else ():
            for l in B[b]+s.phi[b]:
                q=re.match(r'(%[\w.$-]+) = (?:tail )?(phi|select|getelementptr|bitcast)\b(.*)',l)
                if not q or 'ptr addrspace(2)' not in q[3]:continue
                a=q[3];src[q[1]]=[e.strip() for e in re.findall(r'\[ (.*?), %[\w.$-]+ \]',a)] if q[2]=='phi' else [e.strip() for e in re.findall(r'ptr addrspace\(2\) (getelementptr inbounds \(.*?@[\w.$-]+|getelementptr \(.*?@[\w.$-]+|[%@][\w.$-]+|undef|poison|null)',a)][:2 if q[2]=='select' else 1]
        table=lambda e:e in('undef','poison') or (k:=re.search(r'@[\w.$-]+',e)) is not None and s.m.glob.get(k[0],(0,0,0,1))[0]==2 and not s.m.glob[k[0]][3] and '__air_sampler_state' not in k[0]
        near=set(src);more=True
        while more:
            bad={x for x in near if not src[x] or not all(e in near or table(e) for e in src[x])};near-=bad;more=bool(bad)
        for b in order:                                    # 汇合处的值先声明好
            for l in s.phi[b]:
                x=l.split(' = ')[0];p=P(l.split(' phi ',1)[1])
                while p.at() in('fast','nnan','ninf','nsz','arcp','contract','afn','reassoc'):p.eat()
                t=s.m.r(typ(p));n='p'+re.sub(r'\W','_',x[1:])
                if t[0]=='p' and x in near:s.val[x]=Ptr('buf','A.ro',0,(n,));s.top.append(f'int {n};')
                elif t[0]=='p':s.val[x]=Ptr('buf',n);s.top.append(f'{P64} {n};')
                elif t[0]=='s' and all(s.m.r(e)[0] not in 'aps' for e in t[2]):
                    s.val[x]=('list',[f'{n}_{i}' for i in range(len(t[2]))]);s.top+=[f'{g(s.m.r(e))} {n}_{i};' for i,e in enumerate(t[2])]
                elif t[0] in 'as':raise Bad('汇合整个结构')
                else:s.val[x]=n;s.top.append(f'{g(t)} {n};')
        s.done=set();s.region(entry,None,None)
        if s.done!=set(order):raise Bad(f'有 {len(set(order)-s.done)} 块没走到')
        return s.text()
    def p0ok(s,i):                                         # 只拿来直接取数的才行：参与汇合、挑选、整块抄的不行
        body=s.m.fn[s.name][2];D={f'%{i}'}
        for l in body.splitlines():
            q=re.match(r'\s*(%[\w.]+) = getelementptr .*?ptr addrspace\(2\) (%[\w.]+)',l)
            if q and q[2] in D:D.add(q[1])
        for l in body.splitlines():
            u=[x for x in re.findall(r'%[\w.]+',l.split(' = ',1)[-1]) if x in D]
            if u and not re.search(r'getelementptr |= load (?!i8|i16|half|<\d x half|<\d x i8|\[|%)',l):return False
        return True
    def split(s,args):
        L=[];d=0;c=''
        for ch in args:
            if ch in '([{<':d+=1
            if ch in ')]}>':d-=1
            if ch==',' and d==0:L.append(c);c=''
            else:c+=ch
        return L+[c] if c.strip() else L
    def graph(s,order,entry):                              # 支配、反支配、循环
        rp=[];vis=set();st=[(entry,iter(s.succ[entry]))];vis.add(entry)
        while st:
            b,it=st[-1]
            for x in it:
                if x not in vis:vis.add(x);st.append((x,iter(s.succ[x])));break
            else:rp.append(b);st.pop()
        rp.reverse();pos={b:i for i,b in enumerate(rp)};pred={b:[] for b in rp}
        for b in rp:
            for x in s.succ[b]:pred[x].append(b)
        def dom(order_,pos_,pr,root):
            D={root:root}
            ch=True
            while ch:
                ch=False
                for b in order_:
                    if b==root:continue
                    n=None
                    for q in pr[b]:
                        if q in D:
                            if n is None:n=q
                            else:
                                x,y=q,n
                                while x!=y:
                                    while pos_[x]>pos_[y]:x=D[x]
                                    while pos_[y]>pos_[x]:y=D[y]
                                n=x
                    if n is not None and D.get(b)!=n:D[b]=n;ch=True
            return D
        D=dom(rp,pos,pred,entry);END='END';sx={b:(s.succ[b] or [END]) for b in rp};po=[END];vis={END};ps={b:list(pred[b]) for b in rp};ps[END]=[b for b in rp if not s.succ[b]]
        out=[];st=[(END,iter(ps[END]))]
        while st:
            b,it=st[-1]
            for x in it:
                if x not in vis:vis.add(x);st.append((x,iter(ps[x])));break
            else:out.append(b);st.pop()
        out.reverse();pp={b:i for i,b in enumerate(out)};s.ipd=dom(out,pp,sx,END)
        def doms(a,b):
            while pos[b]>pos[a]:b=D[b]
            return a==b
        s.loop={}
        for b in rp:
            for h in s.succ[b]:
                if pos[h]<=pos[b] and doms(h,b):
                    if h in s.loop:raise Bad('一个循环两处回头')
                    S={h,b};st=[b]
                    while st:
                        x=st.pop()
                        if x==h:continue
                        for q in pred[x]:
                            if q not in S:S.add(q);st.append(q)
                    ex={y for x in S for y in s.succ[x] if y not in S}
                    if len(ex)>1:raise Bad(f'循环有 {len(ex)} 个出口')
                    s.loop[h]=(S,next(iter(ex)) if ex else None)
    def edge(s,a,b):                                       # 从 a 走到 b：把汇合处的值填上，几个要同时填
        W=[]
        for l in s.phi[b]:
            x=l.split(' = ')[0];p=P(l.split(' phi ',1)[1])
            while p.at() in('fast','nnan','ninf','nsz','arcp','contract','afn','reassoc'):p.eat()
            t=s.m.r(typ(p));e=None
            for v_,pb in re.findall(r'\[ (.*?), (%[\w.$-]+) \]',l):
                if pb==a:e=v_
            if e is None:raise Bad(f'{b} 缺从 {a} 来的值')
            if e in('undef','poison'):continue
            v=s.v(P(e),t);d=s.val[x]
            if t[0]=='s':
                for i,f in enumerate(t[2]):
                    f=s.m.r(f);k=v[1][i] if v[0]=='list' else lit(f,(v[1] or [None]*len(t[2]))[i])
                    if k!=d[1][i]:W.append((d[1][i],k,g(f)))
                continue
            if t[0]=='p':
                if v.kind!='buf':raise Bad('汇合的指针是 '+v.kind)
                if d.dyn:
                    if v.root!='A.ro':raise Bad('说好在常量表里的地址，来自 '+v.root)
                    v=v.away();d=d.dyn[0]
                    if v!=d:W.append((d,v,'int'))
                    continue
                v=v.addr();d=d.root
            if v!=d:W.append((d,v,P64 if t[0]=='p' else g(t)))
        ds={d for d,_,_ in W}
        if len(W)>1 and any(re.search(r'\b(%s)\b'%'|'.join(map(re.escape,ds-{d})),v) for d,v,_ in W if ds-{d}):
            for i,(d,v,t) in enumerate(W):s.n+=1;s.put(f'{t} q{s.n}={v};');W[i]=(d,f'q{s.n}',t)
        for d,v,_ in W:s.put(f'{d}={v};')
    def region(s,b,stop,lp):
        while b!=stop:
            if b in s.loop and (lp is None or lp[0]!=b):
                S,ex=s.loop[b];s.put('for(;;){');s.region(b,None,(b,ex));s.put('}')
                if ex is None:return
                b=ex;continue
            if b in s.done:raise Bad('走了两遍 '+b)
            s.done.add(b);L=s.B[b]
            for l in L[:-1]:
                try:s.inst(l)
                except Bad as e:raise Bad(f'{e}\n      {l[:300]}')
                except (KeyError,TypeError,AttributeError,IndexError) as e:raise Bad(f'{type(e).__name__} {e}\n      {l[:300]}')
            t=L[-1]
            if t.startswith('ret'):s.ret(t);return
            if t.startswith('unreachable'):return
            S=s.succ[b]
            if len(S)==1:
                s.edge(b,S[0])
                if lp and S[0]==lp[0]:return
                if lp and S[0]==lp[1]:s.put('break;');return
                b=S[0];lp=(lp[0],lp[1]) if lp else None;continue
            c=s.v(P(re.match(r'br i1 (.*?), label',t)[1]),('i',1));T,F=S
            if T==F:s.edge(b,T);b=T;continue
            if lp and lp[0] in S:                          # 循环尾：接着转还是出去
                x=lp[1];s.put(f'if({c if x==T else "!("+c+")"}){{');s.edge(b,x);s.put('break;}');s.edge(b,lp[0]);return
            if lp and lp[1] in S:
                x=lp[1];s.put(f'if({c if x==T else "!("+c+")"}){{');s.edge(b,x);s.put('break;}');n=F if x==T else T;s.edge(b,n);b=n;continue
            m=s.ipd[b]
            if m=='END':m=None
            s.put(f'if({c}){{');s.edge(b,T);s.region(T,m,lp) if T!=m else None;k=len(s.out);s.put('}else{');k=len(s.out);s.edge(b,F);s.region(F,m,lp) if F!=m else None
            if len(s.out)==k:s.out[-1]='}'
            else:s.put('}')
            if m is None:return
            b=m
    # ---- 入口：参数从哪儿来、结果往哪儿去 ----
    def nodes(s,i):return [s.m.md[a] for a in re.findall(r'!(\d+)',s.m.md[i])]
    def args(s,args):
        kinds={}
        for n in s.nodes(s.meta[1]):kinds[int(re.match(r'!\{i32 (\d+)',n)[1])]=n
        s.io=[];loc=0
        for i,a in enumerate(s.split(args)):
            p=P(a);t=s.m.r(typ(p));x='%'+str(i);n=kinds[i];h=re.findall(r'!"(air\.[\w.]+)"',n);nm=(re.search(r'!"air.arg_name", !"([^"]*)"',n) or [0,''])[1];q=re.search(r'"air.location_index", i32 (\d+), i32 (\d+)',n);unused='air.arg_unused' in n
            h=[k for k in h if k not in('air.function_constant',)]
            if h[0]=='air.buffer':
                sp_=int(re.search(r'"air.address_space", i32 (\d)',n)[1]);k=int(q[1])
                if sp_==3:                                  # 线程组内存：多大由叫的人定，走专用常数
                    et=re.search(r'"air.arg_type_name", !"(\w+)"',n)[1];et=('n','%struct.'+et) if '%struct.'+et in s.m.named else {'float4':('v',4,('f',32)),'float3':('v',3,('f',32)),'float2':('v',2,('f',32)),'float':('f',32),'uint':('i',32),'half4':('v',4,('f',16))}[et];s.info.setdefault('tg',{})[k]=s.m.size(et)[0]
                    s.shared.append(f'layout(constant_id={8+k}) const int tgN{k}=1;shared {s.gt(et)} tgm{k}[tgN{k}];');et=s.m.r(et);s.val[x]=Ptr('var',f'tgm{k}[0]',t=et,dyn=(et,f'tgm{k}',0));continue
                s.info['buf'][k]={'name':nm,'w':'air.write' in n or 'air.read_write' in n};z=re.search(r'"air.buffer_size", i32 (\d+)',n);one=k==0 and sp_==2 and z and int(z[1])<=4096 and s.p0ok(i);s.val[x]=Ptr('buf','P0' if one else f'A.b[{k}]')
                if one:s.info['p0']=int(z[1])
            elif h[0]=='air.texture':
                w='air.write' in n.split('"air.arg_type_name"')[0] or 'air.read_write' in n;k=int(q[1]);tn=re.search(r'"air.arg_type_name", !"([^"]*)"',n)[1]
                for j in range(int(q[2])):s.info['tex'][k+j]={'name':nm,'type':tn,'w':w}
                s.val[x]=Ptr('texs',off=k,t='w' if w else 'r') if int(q[2])>1 else Ptr('tex',f'A.t[{k}]',t='w' if w else 'r');s.val[x].both=k+32 if 'air.read_write' in n else None      # 又读又写的：写用可写表的号（A.t[k]），读用只读表的号（A.t[k+32]），同一张图两张表里各有一个。读错表读到的是别人的图。只许“读自己这一点、再写这一点”
            elif h[0]=='air.render_target':
                k=int(re.search(r'"air.render_target", i32 (\d+)',n)[1]);s.info['fetch']=1;n_=wide(t);e=f'{g(like(t,("f",32))) if n_>1 else "float"}(imageLoad(i2[A.t[{56+k}]],ivec2(gl_FragCoord.xy)){"" if n_==4 else "."+XY[:n_]})';s.put(f'{g(t)} was{k}={g(t)}({e});');s.val[x]=f'was{k}'
            elif h[0]=='air.sampler':s.info['smp'][int(q[1])]=nm;s.val[x]=Ptr('smp',f'A.s[{int(q[1])}]')
            elif h[0]=='air.fragment_input':
                key=re.search(r'!"(generated\([^"]*\)|user\([^"]*\))"',n)[1];fl='air.flat' in n;I=el(t)[0]=='i';w=like(t,('f',32)) if el(t)==('f',16) else like(t,('i',32)) if I else t
                if el(t)==('i',1):raise Bad('布尔从顶点来')
                s.info['in'].append(key);s.io.append(f'layout(location={loc}) {"flat " if fl or I else "noperspective " if "air.no_perspective" in n else ""}{"centroid " if "air.centroid" in n else "sample " if "air.sample_perspective" in n or chr(34)+"air.sample"+chr(34) in n else ""}in {g(w)} in{loc};');s.val[x]=f'{g(t)}(in{loc})' if w!=t else f'in{loc}';loc+=1
            else:
                S={'air.vertex_id':'uint(gl_VertexIndex)','air.instance_id':'uint(gl_InstanceIndex)','air.position':'gl_FragCoord','air.front_facing':'gl_FrontFacing','air.point_coord':'gl_PointCoord','air.sample_id':'uint(gl_SampleID)','air.sample_mask_in':'uint(gl_SampleMaskIn[0])','air.primitive_id':'uint(gl_PrimitiveID)',
                   'air.thread_position_in_grid':'gl_GlobalInvocationID','air.thread_index_in_threadgroup':'gl_LocalInvocationIndex','air.thread_position_in_threadgroup':'gl_LocalInvocationID','air.threadgroup_position_in_grid':'gl_WorkGroupID','air.threads_per_threadgroup':'gl_WorkGroupSize','air.threads_per_grid':'A.grid.xyz','air.threadgroups_per_grid':'gl_NumWorkGroups',
                   'air.simdgroup_index_in_threadgroup':'gl_SubgroupID','air.thread_index_in_simdgroup':'gl_SubgroupInvocationID','air.threads_per_simdgroup':'gl_SubgroupSize'}.get(h[0])
                if S is None:
                    if unused:s.val[x]=lit(t,None);continue
                    raise Bad('入口参数 '+n[:160])
                if h[0].startswith('air.thread') and h[0]!='air.thread_index_in_threadgroup' and 'simd' not in h[0]:S+={1:'.x',2:'.xy',3:''}[wide(t)]
                s.val[x]=f'{g(t)}({S})' if el(t)!=('i',32) and t!=('v',4,('f',32)) and t!=('i',1) else S
        s.outs=[re.sub(r'"air.arg_type_name".*','',n)+'|'+n for n in s.nodes(s.meta[0])]
    def ret(s,t):
        if s.stage=='kernel' or not s.outs:s.put('return;');return
        p=P(t[4:]);rt=s.m.r(typ(p));v=s.v(p,rt)
        L=[(rt,v)] if len(s.outs)==1 and rt[0]!='s' else [(s.m.r(e),(v[1][i] if v[0]=='list' else lit(s.m.r(e),(v[1] or [None]*len(rt[2]))[i]))) for i,e in enumerate(rt[2])]
        first=not s.info['out'] and not s.info['color'] and not s.info.get('depth')
        loc=0
        for n,(et,e) in zip(s.outs,L):
            if '"air.position"' in n:s.put(f'gl_Position={e};');continue
            if '"air.point_size"' in n:s.put(f'gl_PointSize={e};');continue
            if '"air.clip_distance"' in n:
                e=e[1] if e[0]=='list' else [lit(('f',32),k) for k in (e[1] or [None]*et[1])]
                for i,k in enumerate(e):s.put(f'gl_ClipDistance[{i}]={k};')
                s.info['clip']=len(e);continue
            if '"air.render_target_array_index"' in n:s.put(f'gl_Layer=int({e});');s.info['layer']=1;continue
            if '"air.sample_mask"' in n:s.put(f'gl_SampleMask[0]=int({e});');s.info['mask']=1;continue
            if '"air.depth"' in n:s.put(f'gl_FragDepth={e};');s.info['depth']=1;continue
            I=el(et)[0]=='i';w=like(et,('f',32)) if el(et)==('f',16) else like(et,('i',32)) if I else et
            if '"air.vertex_output"' in n:
                key=re.search(r'!"(generated\([^"]*\)|user\([^"]*\))"',n)[1]
                if first:s.info['out'].append(key);s.io.append(f'layout(location={loc}) out {g(w)} out{loc};')
                s.put(f'out{loc}={g(w)}({e});');loc+=1;continue
            q=re.search(r'"air.render_target", i32 (\d+), i32 (\d+)',n)
            if q:
                k=int(q[1])
                if s.info.get('fetch'):
                    if first:s.info['color'].append(k)
                    s.put(f'imageStore(i2[A.t[{56+k}]],ivec2(gl_FragCoord.xy),vec4({e}{"" if wide(et)==4 else ",0"*(4-wide(et))}));');continue
                if first:s.info['color'].append(k);s.io.append(f'layout(location={k}) out {g(w)} col{k};')
                s.put(f'col{k}={g(w)}({e});');continue
            raise Bad('出口 '+n[:160])
        if s.info.get('fetch'):s.put('endInvocationInterlockARB();')
        s.put('return;')
    def text(s):
        st={'vertex':0,'fragment':1,'kernel':0}[s.stage];h=(HALVES if SPLIT else HEAD).replace('P0STAGE',str(2+st)).replace('STAGE',str(st))
        if s.stage=='vertex':h+='invariant gl_Position;\n'      # 先铺一遍深度再上色，两遍的位置要一位不差
        if s.stage=='kernel':h+='layout(local_size_x_id=0,local_size_y_id=1,local_size_z_id=2) in;\n'
        if s.stage=='fragment' and s.early:h+='layout(early_fragment_tests) in;\n'
        if s.info.get('fetch'):h=h.replace('#version 460\n','#version 460\n#extension GL_ARB_fragment_shader_interlock : require\n')+'layout(pixel_interlock_ordered) in;\n';s.out.insert(0,'beginInvocationInterlockARB();')
        if GUARD and SPLIT:h+='layout(buffer_reference,scalar,buffer_reference_align=4) buffer GuardLog{uint v;};\nuvec2 guard(uint k,uvec2 b,int o,uint z){if(o>=0&&uint(o)+z<=A.n[k])return far(b,o);uvec2 w=far(A.log,%d);if(atomicAdd(GuardLog(w).v,1u)==0u){GuardLog(far(w,4)).v=k;GuardLog(far(w,8)).v=uint(o);GuardLog(far(w,12)).v=A.n[k];}return A.none;}\nuvec2 guardAny(uvec2 a,uint z){for(int i=0;i<32;i++){const uvec2 b=i<31?A.b[i]:A.ro,q=sub64(a,b);if(!under64(q,uvec2(0u))&&q.y==0u&&q.x+z<=A.n[i])return a;}guard(30u,uvec2(0u),-1,0u);return A.none;}\n'%(zlib.crc32(s.name.encode())%4096*16)
        elif GUARD:h+='layout(buffer_reference,scalar,buffer_reference_align=4) buffer GuardLog{uint v;};\nuint64_t guard(uint k,uint64_t b,int64_t o,uint z){if(o>=0l&&o+int64_t(z)<=int64_t(A.n[k]))return b+uint64_t(o);uint64_t w=A.log+uint64_t(%du);if(atomicAdd(GuardLog(w).v,1u)==0u){GuardLog(w+4ul).v=k;GuardLog(w+8ul).v=uint(o);GuardLog(w+12ul).v=A.n[k];}return A.none;}\n'%(zlib.crc32(s.name.encode())%4096*16)
        if GUARD and not SPLIT:h+='uint64_t guardAny(uint64_t a,uint z){for(int i=0;i<32;i++){const uint64_t b=i<31?A.b[i]:A.ro;if(a>=b&&a+uint64_t(z)<=b+uint64_t(A.n[i]))return a;}guard(30u,0ul,int64_t(-1),0u);return A.none;}\n'
        if GUARD=='夹':h+='int caged(uint k,int o,uint z){const uint m=A.n[k];return int(min(uint(o),m-min(m,z)));}\n'
        body='\n'.join(s.out)
        if CAGE and 'cage(' in body+'\n'.join(s.top):
            # CAGE_COUNT=1（只在出试用包时开）：caged 是 2 的时候，真夹到了就记一笔，跟护栏同一本账。平常不带这一句：顶点里带着写内存的指令，有的手机不收
            n='if(caged==2u&&uint(o)>m-min(m,z)){uvec2 w=far(A.log,%d);if(atomicAdd(GuardLog(w).v,1u)==0u){GuardLog(far(w,4)).v=k;GuardLog(far(w,8)).v=uint(o);GuardLog(far(w,12)).v=m;}}'%(zlib.crc32(s.name.encode())%4096*16) if COUNT else ''
            h+=('layout(buffer_reference,scalar,buffer_reference_align=4) buffer GuardLog{uint v;};\n' if n else '')+'layout(constant_id=7) const uint caged=0u;\nuvec2 cage(uint k,uvec2 b,int o,uint z){const uint m=A.n[k];'+n+'return far(b,caged!=0u?int(min(uint(o),m-min(m,z))):o);}\n'
        if s.stage=='kernel' and 'controlBarrier' not in body:body='if(any(greaterThanEqual(gl_GlobalInvocationID,A.grid.xyz)))return;\n'+body      # Metal 能只派半组线程，这里整组派、多出来的当场退
        top='\n'.join(s.top)
        if WHOLE and not re.match(r'(ship|cast|layer|mirror|submerged|touch|forge\w*|bench\w*)V\d*$|spars107$|clearance34$',s.name):top,body=flatten(top,body)      # 画船的顶点不拆：拆过的那份在骁龙 8 至尊上船身转歪、切断（0.1.4918、0.1.4920），是不是它惹的没分清，先照 0.1.4914 的译法
        if SPLIT and 'uint8_t' in top+body and not re.search(r'u8vec|\bint8_t|i8vec',top+body) and 'uint8_t' not in ''.join([*s.refs.values(),*s.shared,*s.io]):      # 骁龙一版驱动（Adreno 750，编译器 E031.45.02.26）编不动 8 位整数的分支合流：海水、天空全黑（2026-12-26）。只在寄存器里待着的都换成 32 位，数一位不差
            h+=LOW8;top,body=(re.sub(r'\buint8_t (?=\w)','uint ',re.sub(r'\buint8_t\(','low8(',x)) for x in(top,body))
        s.info['barrier']='controlBarrier' in body;s.info['kills']='demote;' in body or 'gl_FragDepth' in body or 'gl_SampleMask' in body or 'imageStore' in body or 'atomic' in body
        return h+'\n'.join([*s.refs.values(),*s.shared,*s.io])+'\nvoid main(){\n'+top+'\n'+body+'\n}\n'
def flatten(top,body):
    """八个数以内的小数组，只按写死的编号一个个写、按算出来的编号读的（多边形的六个角这类）：读改成比着编号选，数一位不差。这样优化器就把它拆成散的数，不占随身内存。
    城街那份从前 42 张、2,028 字节，广场 28 张、1,072 字节（2026-12-29）。写的编号也是算的，四个以内也拆，多了照旧（尾流那三道）"""
    def close(t,i):                                        # 从 [ 找到配对的 ]
        d=0
        for j in range(i,len(t)):
            d+=(t[j]=='[')-(t[j]==']')
            if not d:return j
    for ty,n,k in re.findall(r'(?m)^(float|vec[234]|u?int|[ui]vec[234]) (\w+)\[(\d+)\];$',top):
        k=int(k);out='';i=0;ok=1<k<=8
        for q in re.finditer(rf'\b{n}\b',body) if ok else ():
            if q.start()<i:continue                          # 编号里头又用到它自己，下面一起换
            if body[q.end():q.end()+1]!='[':ok=False;break
            e=close(body,q.end());x=body[q.end()+1:e]
            if x.isdigit():continue
            if n+'[' in x:ok=False;break
            b='' if ty in('float','int','uint') else 'bvec'+ty[-1]
            if re.match(r'(\.\w+)?=(?!=)',body[e+1:]) and body[:q.start()].rsplit('\n',1)[-1].strip()=='':      # 写的编号也是算的：四个数以内的，每个都比一遍，是它才换
                w=re.match(r'=(?!=)([^;\n]*);',body[e+1:])
                if k>4 or not w or n+'[' in w[1]:ok=False;break
                out+=body[i:q.start()]+''.join(f'{n}[{j}]=mix({n}[{j}],{w[1]},{b}({x}=={j}));' for j in range(k));i=e+1+w.end();continue
            r=f'{n}[{k-1}]'
            for j in range(k-1):r=f'mix({r},{n}[{j}],{b}({x}=={j}))'
            out+=body[i:q.start()]+r;i=e+1
        if ok and i:body=out+body[i:]
    return top,body
# ---------- 流水 ----------
def lower(src,out,flags):
    """苹果编译器 → 中间码 → LLVM 15 展开、理顺"""
    a=out/'a.ll';r=sp.run(['xcrun','-sdk','macosx','metal','-std=metal3.1','-O3','-S','-emit-llvm',*flags,src.name,'-o',str(a)],cwd=src.parent,capture_output=True,text=True)
    if r.returncode:sys.exit(r.stderr[-2000:])
    t=a.read_text();E=[]
    for kind in('kernel','vertex','fragment'):
        q=re.search(rf'^!air\.{kind} = !\{{(.*)\}}',t,re.M)
        for i in re.findall(r'!(\d+)',q[1] if q else ''):
            n=re.search(rf'^!{i} = !\{{.*\* @(\w+), !(\d+), !(\d+)(.*)\}}',t,re.M);E.append((n[1],kind,(n[2],n[3]),'early_fragment_tests' in n[4]))
    t=re.sub(r'^target triple.*','',t,flags=re.M);t=re.sub(r' (noinline|optnone)\b','',t);keep={e[0] for e in E}
    t=re.sub(r'^define [^\n]*?@([\w.$]+)\([^\n]*\{$',lambda m:m[0] if m[1] in keep else re.sub(r' (#\d+)(?=[^#]*\{$)',r' alwaysinline \1',m[0]),t,flags=re.M)
    # 写死后再编的数（现在只接 108 号，按批拆小着色器用）：苹果先在开头把它抄进一个普通变量，下面的整理只留入口，抄的那步会被当没用的删掉，三份就都编成全的那份。直接去原处读。只有手机那套接：电脑显卡量过没省，核显头一回反倒多编一倍（2026-12-27）
    held=[]
    for x in [] if not SPLIT else re.findall(r'^!\d+ = !\{i32 addrspace\(2\)\* @([\w.$]+), !"\w+", !"\w+", i32 108\}',t,re.M):
        k=re.search(rf'%(\w+) = load i32, i32 addrspace\(2\)\* @{re.escape(x)}, [^\n]*\n\s*store i32 %\1, i32 addrspace\(2\)\* @([\w.$]+),[^\n]*\n',t);assert k,x
        t=t.replace(k[0],'  ; 见上\n',1);t=re.sub(rf'(load i32, i32 addrspace\(2\)\* )@{re.escape(k[2])}(?=,)',lambda m:m[1]+'@'+x,t);held.append(x)
    (out/'b.ll').write_text(t)
    r=sp.run([str(LLVM/'opt'),'-opaque-pointers','-S','-passes=always-inline,internalize,globaldce,function(sroa,early-cse,instcombine,simplifycfg,sroa,adce,lowerswitch,fix-irreducible,unify-loop-exits,structurizecfg,early-cse,adce)','-internalize-public-api-list='+','.join([*keep,*held]),str(out/'b.ll'),'-o',str(out/'c.ll')],capture_output=True,text=True)
    if r.returncode:sys.exit(r.stderr[-2000:])
    return (out/'c.ll').read_text(),E
def one(a):
    name,kind,meta,early,out=a;f=Fn(MOD,name,kind,meta,RO,None);f.early=early
    try:t=f.build()
    except Bad as e:return name,None,str(e)
    except Exception as e:
        import traceback;return name,None,'翻译器自己出错 '+traceback.format_exc()[-600:]
    p=out/f'{name}.glsl';p.write_text(t);v=out/f'{name}.spv';r=sp.run(['glslangValidator','-V','--target-env','vulkan1.2','-S',{'vertex':'vert','fragment':'frag','kernel':'comp'}[kind],'-o',str(v),str(p)],capture_output=True,text=True)
    if r.returncode:
        e=[l for l in r.stdout.splitlines() if 'ERROR' in l][:4];L=t.splitlines();return name,None,'\n      '.join(x+' ▸ '+L[int(m[1])-1][:200] if (m:=re.search(r':(\d+):',x)) else x for x in e)
    r=sp.run(['spirv-opt','-O','--scalar-block-layout','--target-env=vulkan1.2',str(v),'-o',str(v)],capture_output=True,text=True)
    if r.returncode:return name,None,'spirv-opt '+r.stderr[:160]
    return name,f.info,v.stat().st_size
def spv(name,kind,out):
    p=out/f'{name}.glsl';v=out/f'{name}.spv';r=sp.run(['glslangValidator','-V','--target-env','vulkan1.2','-S',{'vertex':'vert','fragment':'frag','kernel':'comp'}[kind],'-o',str(v),str(p)],capture_output=True,text=True)
    if r.returncode:sys.exit(name+r.stdout[-600:])
    sp.run(['spirv-opt','-O','--scalar-block-layout','--target-env=vulkan1.2',str(v),'-o',str(v)],check=True)
def cuts(out,J):
    """联发科全系没有 shaderClipDistance（海岸各段靠它拼接、倒影靠它不露水下）。另备一份：顶点把距离当普通数传过去，像素自己丢掉越界的点。名字后头加 Cut，缺这项的机器才换上（mtl.mm 的 cookRender）"""
    V=[n for n,i in J.items() if i.get('clip')];F=[n for n in J if re.fullmatch(r'worldF\d+|stoneF',n)] if V else [];K='cut'
    for n in V:
        i=J[n];t=(out/f'{n}.glsl').read_text();k=len(i['out']);assert i['clip']==2 and t.count('gl_ClipDistance[')==2,n;t=re.sub(r'gl_ClipDistance\[(\d)\]=',r'cutOut[\1]=',t).replace('\nvoid main(){',f'\nlayout(location={k}) out vec2 cutOut;\nvoid main(){{',1);(out/f'{n}Cut.glsl').write_text(t);spv(n+'Cut','vertex',out);J[n+'Cut']={**{a:b for a,b in i.items() if a!='clip'},'out':[*i['out'],K]}
    for n in F:
        i=J[n];t=(out/f'{n}.glsl').read_text();k=len(i['in']);assert 'early_fragment_tests' not in t,n;t=t.replace('\nvoid main(){\n',f'\nlayout(location={k}) in vec2 cutIn;\nvoid main(){{\nif(min(cutIn.x,cutIn.y)<0.)demote;\n',1);(out/f'{n}Cut.glsl').write_text(t);spv(n+'Cut','fragment',out);J[n+'Cut']={**i,'in':[*i['in'],K],'kills':True}
    return len(V),len(F)
def safes(out,J):
    """华为 Maleoon 920（驱动 B312）：顶点里从缓冲一次读两个 16 位小数，驱动的编译器就崩，陆地、岸边、近处的船全没有（2026-12-27 内测 某位玩家；编得过的顶点没有一个这样读，计算程序这样读没事）。
    另备一份：按一个 32 位读进来再拆，一位不差。它也不许顶点写层号，用到的只有 craftShadeV，写的总是 0（roadstead.inc），去掉。名字后头加 Safe：华为的直接用，别家编不动时顶上（mtl.mm 的 cookRender、stand）"""
    k=0
    for n,i in [*J.items()]:
        p=out/f'{n}.glsl'
        if i.get('clip')==2 and n.endswith('Cut') or not p.exists():continue
        t=p.read_text()
        if 'gl_Position' not in t:continue
        u=t;a=0
        while (a:=u.find('R4_f16vec2(',a))>=0:
            d,e=0,a+10
            while True:
                d+={'(':1,')':-1}.get(u[e],0);e+=1
                if not d:break
            assert u[e:e+2]=='.v',(n,u[a:e+9]);w=f'unpackFloat2x16(R4_pair{u[a+10:e]}.v)';u=u[:a]+w+u[e+2:];a+=len(w)
        assert not re.search(r'R[12]_f16vec2\(',u),n
        u=u.replace('buffer R4_f16vec2{f16vec2 v;}','buffer R4_pair{uint v;}')
        if 'gl_Layer=' in u:assert n=='craftShadeV',n;u=re.sub(r'gl_Layer=[^;]*;','',u)
        if u==t:continue
        (out/f'{n}Safe.glsl').write_text(u);spv(n+'Safe','vertex',out);J[n+'Safe']={a:b for a,b in i.items() if a!='layer'};k+=1
    return k
def flats(out,J):
    """Mali（天玑 8200，驱动 r38p1）不抗锯齿时，写了采样点遮罩的像素该丢的没丢：树叶透明的地方一块块黑（2026-12-29 内测 某位玩家，掉过线降到第 2 档的机器才不抗锯齿）。
    另备一份：不写遮罩，也不用 demote，该丢的先记着，到末尾一把 discard。名字后头加 Flat，Mali 不抗锯齿时换上（mtl.mm 的 cookRender）。
    千万别再让它写深度：头一版树多写了一句 gl_FragDepth，同一台手机 0.1.4821 出海好好的，0.1.4914 一见岸显卡就停，五回停五回（内测 某位玩家，2026-12-30）。自己就写深度的（停船时岸上那张底，手机移植版不用）不备"""
    k=0
    for n,i in [*J.items()]:
        if not i.get('mask') or i.get('depth'):continue
        t=(out/f'{n}.glsl').read_text();assert 'early_fragment_tests' not in t,n
        t=t.replace('demote;','gone=true;');t,q=re.subn(r'gl_SampleMask\[0\]=(int\(.*\));',lambda m:f'if(gone||({m[1]}&1)==0)discard;',t);assert q,n
        t=t.replace('\nvoid main(){','\nbool gone=false;\nvoid main(){',1);assert 'bool gone' in t,n
        (out/f'{n}Flat.glsl').write_text(t);spv(n+'Flat','fragment',out);J[n+'Flat']={**{a:b for a,b in i.items() if a!='mask'},'kills':True};k+=1
    return k
UNSEEN={'shoreBackF'}      # 停船时岸上那张底：移植版不画（stillshore.inc、sea_make.mm 的 PORT_GAME），留着只为先备单子对得上
def unkind(out,J):
    """Mali 上，会丢点的像素不许自己写深度：丢点、写采样点遮罩、写深度凑在一起，天玑 8200（驱动 r38p1）一画就卡死三秒、掉线（内测 某位玩家，0.1.4914）。
    数过，不是画得重（交接/交付/天玑出海掉线.md）；为什么卡没有真机答不了。改法：不丢点，改成全透明、放到最远（见 casino.metal 的 dieF）；或者不写深度"""
    B=[]
    for n in J:
        p=out/f'{n}.glsl'
        if n in UNSEEN or not p.exists():continue
        t=p.read_text()
        if 'gl_FragDepth' in t and re.search(r'\b(demote|discard);|gl_SampleMask\[',t):B.append(n)
    if B:sys.exit(f'不许过：又丢点又写深度，Mali 会卡死：{"、".join(B)}（见 air.py 的 unkind）')
def main(src,out,flags):
    global MOD,RO
    out.mkdir(parents=True,exist_ok=True);t,E=lower(src,out,flags);MOD=Mod(t);RO={};ro=b''
    for n,(sp_,ty,p,ext,raw) in MOD.glob.items():
        if sp_==2 and not ext and '__air_sampler_state' not in n and ('{' in raw or True):
            ro+=bytes(-len(ro)%16);RO[n]=len(ro);ro+=blob(MOD,ty,const(MOD,p,ty))
    (out/'ro.bin').write_bytes(ro)
    with ProcessPoolExecutor(os.cpu_count(),initializer=None) as x:R=list(x.map(one,[(*e,out) for e in E]))
    bad=[r for r in R if r[1] is None];J={r[0]:r[1] for r in R if r[1]}
    if SPLIT:cuts(out,J);safes(out,J);flats(out,J);unkind(out,J)
    (out/'shaders.json').write_text(json.dumps(J,ensure_ascii=False,indent=0))
    print(f'{src.name}：{len(R)} 个入口，转好 {len(R)-len(bad)} 个，常量表 {len(ro)} 字节，SPIR-V {sum(r[2] for r in R if r[1])/1e6:.1f} MB')
    for n,_,e in bad:print('  没转',n,'：',e)
    return not bad
if __name__=='__main__':
    import multiprocessing as mp;mp.set_start_method('fork');sys.exit(not main(Path(sys.argv[1]).resolve(),Path(sys.argv[2]).resolve(),sys.argv[3:]))
