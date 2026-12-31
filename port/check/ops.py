#!/usr/bin/env python3
"""最底层的对拍：两个模块里出现过的每一种指令写法，挑几个真实编码，在这台机器的 ARM 核上原样执行，再拿译文编成 x86-64 跑，寄存器、标志位、内存逐位比。
用法：ops.py [每种写法挑几个编码] [每个编码几组随机数] [--弄坏]。--弄坏：译文里故意不照顾“不是数”，验这把尺子报得出错。跳转和系统指令不在这里（由整函数的对拍管）。"""
import collections,os,random,re,struct,subprocess as sp,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[1];sys.path[:0]=[str(ROOT/'port/xlate')]
import xlate,insn
OUT=ROOT/'port/gen/ops';OUT.mkdir(parents=True,exist_ok=True)
BREAK='--弄坏' in sys.argv;ARG=[x for x in sys.argv[1:] if x[0]!='-'];PER=int(ARG[0]) if ARG else 6;RUNS=int(ARG[1]) if len(ARG)>1 else 400
SKIP={'mrs','msr','svc','udf','brk','adr','adrp','ldaxr','ldxr','stlxr','stxr','ldaxrb','stlxrb','ldaxrh','stlxrh','ldxrb','stxrb','ldxrh','stxrh','clrex','yield','wfe','hint','ngcs','sevl','nop','isb','dmb','dsb','ic','dc','autia1716','autib1716','prfm','prfum'}
def form(mn,op):return mn+' '+re.sub(r'\b([xwsdqbhv])\d+',r'\1N',re.sub(r'#-?(0x[0-9a-f]+|[\d.]+)','#I',op))
seen=collections.defaultdict(dict)
for m in xlate.MODS:
    M=xlate.Mod(m)
    for a,w in M.words():
        if m[:3]=='nro' and not M.fn(a):continue           # 小模块的代码段里大半是空白和别的数据
        mn,op=M.ins(a)
        if mn in SKIP or mn=='udf' or mn.startswith('b.') or mn in('b','bl','br','blr','ret','cbz','cbnz','tbz','tbnz'):continue
        if mn.startswith('ldr') and '[' not in op:continue
        if re.search(r'\b[xw]18\b',op):continue                # x18 在这台机器上归系统，换个用别的寄存器的编码
        seen[form(mn,op)].setdefault(w,(mn,op))
rng=random.Random(20261224);cases=[]
for f in sorted(seen):
    ks=sorted(seen[f]);rng.shuffle(ks)
    for w in ks[:PER]:
        mn,op=seen[f][w];t=insn.T(None,0,None);i=t.go(mn,op)
        if i is None:sys.exit(f'没有译法 {mn} {op}')
        o=insn.split(op);mem=next((x for x in o if x[0]=='['),None);base=idx=None
        if mem:
            q=insn.split(mem.strip('!')[1:-1]);base=q[0];idx=q[1] if len(q)>1 and q[1][0]!='#' else None
        cases.append((w,mn,op,i,base,idx))
def rg(r):return 31 if r in('sp','wsp') else 29 if r=='fp' else 30 if r=='lr' else int(r[1:])
def spr(mn,op,k):                                           # 写 sp 的：来源寄存器要给个能当栈的数，加减的寄存器要小
    o=insn.split(op)
    if o[0]!='sp' or len(o)<=k or o[k][0] not in 'xw' or o[k][1:]=='zr':return -1
    return rg(o[k])
W=len(cases);print(f'写法 {len(seen)} 种，编码 {W} 个，每个 {RUNS} 组')
tab=','.join(f'{{{w:#x}u,{rg(b) if b else -1},{rg(x) if x and x[1:]!="zr" else -1},{spr(mn,op,1)},{spr(mn,op,2)}}}' for w,mn,op,_,b,x in cases)
(OUT/'cases.h').write_text(f'static const struct{{u32 w;int base,idx,spsrc,spidx;}}K[]={{{tab}}};\nenum{{NK={W},RUNS={RUNS}}};\n')
# 原生：每条前后各一小段，装回被借走的 x0、x1、x30，执行，再跳回去存
(OUT/'native.inc').write_text('__asm__(".p2align 2\\n"\n'+''.join(f'"_n{k}: ldp x0,x1,[x0]\\n .inst {c[0]:#x}\\n b _back\\n"\n' for k,c in enumerate(cases))+'"_back:\\n b _native_done\\n");\nextern void '+','.join(f'n{k}(void)' for k in range(W))+';\nvoid *const N_[]={'+','.join(f'n{k}' for k in range(W))+'};\n')
# 译文
def one(k):
    w,mn,op,i,b,x=cases[k];used=i.rd|i.wr;c=i.code;decl=''
    for r in range(64):
        if used>>r&1:n=f'x{r}' if r<31 else 'sp' if r==31 else f'v{r-32}';fd=f'c->x[{r}]' if r<31 else 'c->sp' if r==31 else f'c->v[{r-32}]';decl+=f'{"u64" if r<32 else "V"} {n}={fd};'
    if i.fl and i.fl[0]!='gen':
        A,Bv,t=i.fl[1:];decl+=f'{t} {A};'+(f'{t} {Bv};' if Bv else '');S='i'+t[1:];c=c.replace('@FL@',{'sub':f'(void)SUBFL({t},{S},{A},{Bv});','add':f'(void)ADDFL({t},{S},{A},{Bv});','log':f'(void)LOGFL({t},{S},{A});','fp':f'FCMPFL({A},{Bv});'}[i.fl[0]])
    back=''.join((f'c->x[{r}]=x{r};' if r<31 else 'c->sp=sp;' if r==31 else f'c->v[{r-32}]=v{r-32};') for r in range(64) if i.wr>>r&1)
    return f'static void t{k}(C *c){{const u64 B=0;(void)B;bool N=c->nzcv>>31&1,Z=c->nzcv>>30&1,CF=c->nzcv>>29&1,VF=c->nzcv>>28&1;{decl}{c}{back}c->nzcv=(u32)N<<31|(u32)Z<<30|(u32)CF<<29|(u32)VF<<28;}}\n'
N=16;files=[]
for s in range(N):
    p=OUT/f't{s}.c';ks=range(s,W,N);p.write_text('#include "port.h"\n'+''.join(map(one,ks))+f'void (*const T{s}[])(C*)={{'+','.join(f't{k}' for k in ks)+'};\n');files.append(p)
(OUT/'all.h').write_text(''.join(f'extern void (*const T{s}[])(C*);' for s in range(N))+f'static void run(int k,C *c){{switch(k%{N}){{'+''.join(f'case {s}:T{s}[k/{N}](c);break;' for s in range(N))+'}}\n')
I=['-I',str(ROOT/'port/rt'),'-I',str(OUT)];X=['clang','-arch','x86_64','-march=x86-64-v2','-O2','-w','-fwrapv','-fno-strict-aliasing','-ffp-contract=off','-fno-math-errno',*(['-DBREAK'] if BREAK else []),*I]
jobs=[X+['-c',str(p),'-o',str(p.with_suffix('.o'))] for p in files]+[X+['-c',str(ROOT/'port/rt/math.c'),'-o',str(OUT/'math.o')],X+['-DXL','-c',str(HERE/'ops.c'),'-o',str(OUT/'ops.o')],['clang','-O1','-w',*I,str(HERE/'ops.c'),'-o',str(OUT/'native')]]
with ThreadPoolExecutor(os.cpu_count()) as pool:
    for r in pool.map(lambda j:sp.run(j,capture_output=True,text=True),jobs):
        if r.returncode:sys.exit('\n'.join([l for l in r.stderr.splitlines() if 'error' in l][:12]))
sp.run(['clang','-arch','x86_64',*[str(p.with_suffix('.o')) for p in files],str(OUT/'math.o'),str(OUT/'ops.o'),'-o',str(OUT/'x86')],check=True)
SZ=8*32+16*32+8+256
def both(*a):
    r=[sp.run([str(OUT/x),*a],stdout=sp.PIPE) for x in('native','x86')]
    if r[0].returncode or r[1].returncode:sys.exit(f'没跑完：原生 {r[0].returncode} 译文 {r[1].returncode}')
    return r[0].stdout,r[1].stdout
x,y=both();assert len(x)==len(y)==W*RUNS*8,(len(x),len(y))      # 先比每例的指纹，不符的再取全部寄存器来看
bad=collections.OrderedDict()
for k in range(W):
    lo=k*RUNS*8
    if x[lo:lo+RUNS*8]==y[lo:lo+RUNS*8]:continue
    n=sum(x[lo+8*r:lo+8*r+8]!=y[lo+8*r:lo+8*r+8] for r in range(RUNS));ex=None
    if len(bad)<40:
        u,v=both(str(k))
        for r in range(RUNS):
            p,q=u[r*SZ:(r+1)*SZ],v[r*SZ:(r+1)*SZ]
            if p!=q:j=next(j for j in range(SZ) if p[j]!=q[j])//8*8;ex=(r,'x%d'%(j//8) if j<256 else 'v%d+%d'%((j-256)//16,(j-256)%16) if j<768 else 'nzcv' if j<776 else f'mem+{j-776}',p[j:j+8][::-1].hex(),q[j:j+8][::-1].hex());break
    bad[k]=(n,ex or (0,'?','?','?'))
for k,(n,ex) in list(bad.items())[:40]:print(f'  不符 {cases[k][0]:#010x} {cases[k][1]} {cases[k][2]}：{n}/{RUNS}，第 {ex[0]} 组 {ex[1]} 原生 {ex[2]} 译文 {ex[3]}')
print(f'指令对拍：期望 0 个编码不符 → 真结果 {len(bad)} 个（共 {W} 个编码、{len(seen)} 种写法、{W*RUNS} 例）');sys.exit(bool(bad))
