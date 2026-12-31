#!/usr/bin/env python3
"""把原版的主程序和系统库（ARM64 机器码）事先整个翻成 C。用法：xlate.py <输出目录> [main] [sdk]
输入：main/towns/host/baked 里改写过、挂好钩子的代码副本，和 build/extract 里的原包。
- 借 x18 的那一万三千多处，改写器为苹果系统绕了路；译文里 x18 就是普通寄存器，直接用原包的那条指令。
- 其余改动（挂钩、停清零、补丁、系统调用关口）照改写后的来，所以和 Mac 上原生跑的是同一份逻辑。
- 函数边界用程序自带的异常表（.eh_frame_hdr），不靠猜。每个函数从入口走遍能到的指令；跳到别的函数开头算尾调用。
输出：c/*.c、tab_<模块>.c（地址 → 译文的表）、report.txt（没译的指令、解不开的跳转，一条不瞒）。"""
import bisect,collections,os,re,struct,sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path[:0]=[str(Path(__file__).parent)]
import insn
from capstone import Cs,CS_ARCH_ARM64,CS_MODE_ARM
BAKED=ROOT/'main/towns/host/baked';EXE=ROOT/'build/extract/v131072/ExeFS';MODS=['main','sdk']+[f'nro{i}' for i in range(8)]
def lz4(b,size):
    """LZ4 的一块：高四位是照抄几个字节，低四位是往回抄几个（少记 4），装不下的往后续"""
    o=bytearray();i=0
    def more(n):
        nonlocal i
        if n==15:
            while True:
                c=b[i];i+=1;n+=c
                if c!=255:break
        return n
    while i<len(b):
        t=b[i];i+=1;n=more(t>>4);o+=b[i:i+n];i+=n
        if i>=len(b):break
        back=b[i]|b[i+1]<<8;i+=2;n=more(t&15)+4;at=len(o)-back;assert back and at>=0
        if back>=n:o+=o[at:at+n]
        else:o+=(o[at:]*(n//back+1))[:n]
    assert len(o)==size;return bytes(o)
def unpack(d):
    """原包里的程序文件（NSO）：头里记着代码、只读、数据三段各在文件哪、装到哪、多大，压没压"""
    assert d[:4]==b'NSO0';fl=struct.unpack_from('<I',d,12)[0];img=bytearray()
    for k in range(3):
        at,to,n=struct.unpack_from('<III',d,16+16*k);z=struct.unpack_from('<I',d,0x60+4*k)[0];b=lz4(d[at:at+z],n) if fl>>k&1 else d[at:at+n];img+=bytes(to-len(img))+b
    return bytes(img)
ROOM=(0x75890,0x75890+0xc88)                                # 停用函数里放搬走的指令的地方，见 main/ui/logbook/hookbase.h
TRUST=0
for k in list(range(19,30))+[31]:TRUST|=1<<k                 # 被调的人会还原的寄存器
class Mod:
    def __init__(s,name):
        s.name=name;s.id=MODS.index(name);s.b=(BAKED/f'{name}.patched.bin').read_bytes();fx={}
        for l in open(BAKED/f'{name}.fixups.tsv'):
            p=l[2:].split('\t')
            if l[:2]=='# ' and len(p)==2:
                try:fx[p[0]]=int(p[1],0)
                except ValueError:pass
        s.fx=fx;s.po=fx['PATCH_OFF'];s.end=len(s.b);s.te=fx['TEXT_END']
        img=s.img=s.b if name[:3]=='nro' else unpack((EXE/name).read_bytes())      # 小模块（九个地区的字表）没动过代码，拿装载用的那份就行
        text=bytearray(s.b[:s.te])
        for l in open(BAKED/f'{name}.sites.tsv'):
            a,k=l.split('\t')[:2];a=int(a,16)
            if k.strip() in('x18','J','W'):text[a:a+4]=img[a:a+4]
        for l in open(BAKED/f'{name}.fixups.tsv'):          # Mac 上装载时会还原的几条（只为手机地址空间小才改）
            p=l.split('\t')
            if p[0]=='# ALIAS_CUT':a=int(p[1],0);text[a:a+4]=bytes.fromhex(p[2])
        s.text=bytes(text);s.md=Cs(CS_ARCH_ARM64,CS_MODE_ARM);s.dec={}
        u32=lambda a:struct.unpack_from('<I',img,a)[0];s32=lambda a:struct.unpack_from('<i',img,a)[0];mod=u32(4);dyn=mod+s32(mod+4);eh=mod+s32(mod+16)
        s.fde=sorted((eh+s32(eh+12+8*i),u32(eh+s32(eh+16+8*i)+12)) for i in range(u32(eh+8))) if img[eh:eh+4]==b'\x01\x1b\x03\x3b' else [];s.starts=[a for a,_ in s.fde]
        tag={};a=dyn
        while (t:=struct.unpack_from('<qQ',img,a))[0]:tag[t[0]]=t[1];a+=16
        e=set(s.starts);s.why=collections.Counter(异常表=len(e))
        def more(k,it):
            n=len(e);e.update(x for x in it if 0<x<s.te and not x&3);s.why[k]=len(e)-n
        rel=[struct.unpack_from('<QQq',img,tag[7]+24*i) for i in range(tag.get(8,0)//24)]
        more('重定位指向代码',(d for _,i,d in rel if i&0xffffffff==0x403))
        n=(tag[5]-tag[6])//24;more('导出表',(v for _,inf,_,sh,v,_ in (struct.unpack_from('<IBBHQQ',img,tag[6]+24*i) for i in range(n)) if sh and inf&15 in(0,2) and v<s.te))
        more('进出口',(tag[k] for k in(12,13) if k in tag))
        more('直接调用',(a+(((w&0x3ffffff)^0x2000000)-0x2000000)*4 for a,w in s.words() if w>>26==0x25))
        # PLT：十六字节一格，adrp x16
        more('转接格',(a for a,w in s.words() if (w&0x9f00001f)==0x90000010 and s.w(a+4)&0xffc003ff==0xf9400211 and s.w(a+12)==0xd61f0220))
        if name=='main':
            r=[ROOM[0]];r+=[a+4 for a,w in s.words() if ROOM[0]+16<=a+4<ROOM[1]-8 and (w>>26==5 or w in(0xd65f03c0,0xd61f0200))]+[ROOM[0]+16];more('挂钩小段',r)
        # 代码里取了地址的函数：adrp+add，只认落在函数开头的
        st=set(s.starts);got=[]
        for a,w in s.words():
            if (w&0x9f000000)==0x90000000:
                p=((w>>5&0x7ffff)<<2|w>>29&3);p=(p^0x100000)-0x100000;base=(a&~0xfff)+(p<<12);rd=w&31
                for k in range(1,6):
                    v=s.w(a+4*k)
                    if (v&0xffc00000)==0x91000000 and (v>>5&31)==rd:got.append(base+(v>>10&0xfff));break
        s.why['代码里取的函数地址（都已在表里）']=len({x for x in got if x in st});s.odd=sorted({x for x in got if 0<x<s.te and x not in e and x>=0x30})
        # 长跳转、异常展开、纤程：不按“调用—返回”走的几个
        nm={};n=(tag[5]-tag[6])//24
        for i in range(n):
            q,inf,_,sh,v,_2=struct.unpack_from('<IBBHQQ',img,tag[6]+24*i);t=img[tag[5]+q:img.index(b'\0',tag[5]+q)].decode()
            if sh:nm[t]=v
            else:nm.setdefault(t,None)
        s.sym=nm;s.setj={v for k,v in nm.items() if k in('setjmp','_setjmp') and v};s.longj={v for k,v in nm.items() if k in('longjmp','_longjmp') and v}
        s.stop={v:k for k,v in nm.items() if v and (k in('__cxa_throw','__cxa_rethrow','_Unwind_RaiseException','_Unwind_Resume','_Unwind_ForcedUnwind') or 'FiberImplByHorizon6Switch' in k)}
        if s.setj:                                          # 经转接格调的也算
            syms=[struct.unpack_from('<I',img,tag[6]+24*i)[0] for i in range(n)];got={}
            for i in range(tag.get(2,0)//24):
                o,inf,_=struct.unpack_from('<QQq',img,tag[23]+24*i);q=tag[5]+syms[inf>>32];got[o]=img[q:img.index(b'\0',q)].decode()
            for a in list(e):
                if (s.w(a)&0x9f00001f)==0x90000010 and s.w(a+12)==0xd61f0220:
                    w=s.w(a);p=((w>>5&0x7ffff)<<2|w>>29&3);p=(p^0x100000)-0x100000;g=got.get((a&~0xfff)+(p<<12)+(s.w(a+4)>>10&0xfff)*8)
                    if g in('setjmp','_setjmp'):s.setj.add(a)
        s.entries=sorted(e);s.eset=e
    def w(s,a):return struct.unpack_from('<I',s.text if a<s.te else s.b,a)[0] if a+4<=s.end else 0
    def words(s):return enumerate4(s.text)
    def fn(s,a):i=bisect.bisect_right(s.starts,a)-1;return s.fde[i] if i>=0 and a<s.fde[i][0]+s.fde[i][1] else None
    def ins(s,a):
        r=s.dec.get(a)
        if r is None:
            t=next(s.md.disasm_lite((s.text if a<s.te else s.b)[a:a+4],a),None);r=s.dec[a]=(t[2],t[3]) if t else ('udf','#0xdead')
        return r
def enumerate4(t):
    for i in range(0,len(t)-3,4):yield i,int.from_bytes(t[i:i+4],'little')
def name(M,a):return f'{M.name}_{a:x}'
def lit(s):return int(s,0)
def table(M,at,reg,lo,hi):
    """br 前面一定是 adr 基址、ldrb/ldrh 取格、add 相加；表的开头可能在函数前面算好了。返回去处，解不开返回 None"""
    a=at;base=idx=tab=None;unit=1
    n=reg[1:]
    for k in range(1,40):
        p=at-4*k
        if p<lo:break
        mn,op=M.ins(p);o=insn.split(op)
        if idx is None and mn=='add' and o[0]==f'x{n}' and len(o)==4 and o[3]=='lsl #2' and o[1]==f'x{n}':idx=o[2][1:]
        elif base is None and mn=='adr' and o[0]==f'x{n}':base=lit(o[1][1:])
        elif idx is not None and tab is None and mn in('ldrb','ldrh') and o[0]==f'w{idx}' and o[1][0]=='[':
            q=insn.split(o[1][1:-1]);tab=q[0];key=q[1][1:];unit=1 if mn=='ldrb' else 2;tp=p
        if base is not None and tab:break
    if base is None or not tab:return None
    # 表的地址：这个寄存器在函数里一切“adrp+add”的来历，隔着 mov 也追。来历不止一个就都算上，多几个去处无妨，真去哪由运行时的值定
    T=set();seen=set();q=[tab]
    while q:
        r=q.pop()
        if r in seen:continue
        seen.add(r)
        for p in range(lo,hi,4):
            mn,op=M.ins(p)
            if mn not in('add','mov','adr'):continue
            o=insn.split(op)
            if o[0]!=r:continue
            if mn=='mov' and o[1][0]=='x' and o[1]!='xzr':q.append(o[1])
            elif mn=='adr':T.add(lit(o[1][1:]))
            elif mn=='add' and len(o)==3 and o[2][0]=='#':
                for k in range(1,60):                       # 往前找同一个寄存器的 adrp
                    m2,p2=M.ins(p-4*k) if p-4*k>=lo else ('','')
                    if m2=='adrp' and p2.startswith(o[1]+','):T.add(lit(p2.split('#')[1])+lit(o[2][1:]));break
    T={t for t in T if M.te<=t<len(M.img)}
    if not T:return None
    n=None
    for k in range(1,60):                                   # 有几格：前面比过界
        p=tp-4*k
        if p<lo:break
        mn,op=M.ins(p)
        if mn=='cmp':
            o=insn.split(op)
            if o[1][0]=='#':n=lit(o[1][1:])+1;break
    out=[];cap=n if n and n<=4096 else 256
    src=M.img
    for t in T:
        for i in range(cap):
            v=src[t+i] if unit==1 else src[t+2*i]|src[t+2*i+1]<<8;d=base+4*v
            if not lo<=d<hi:break
            out.append(d)
    return sorted(set(out))
class Bl:
    __slots__=('at','ins','succ','term','din','lin','lout','need')
def func(M,ent):
    """一个入口 → 指令段。跳到别的函数开头不算这个函数的"""
    f=M.fn(ent);lo,hi=(f[0],f[0]+f[1]) if f else (max(ent-0x10,0),min(ent+0x4000,M.te));todo=[ent];code={};lead={ent};tabs={};bad=[]
    while todo:
        a=todo.pop()
        while a not in code:
            mn,op=M.ins(a);code[a]=(mn,op)
            if mn in('ret','udf','brk'):break
            if mn=='b' or mn.startswith('b.') or mn in('cbz','cbnz','tbz','tbnz'):
                t=lit(op.split('#')[-1])
                if not(t in M.eset and t!=ent):lead.add(t);todo.append(t)
                if mn=='b':break
                lead.add(a+4)
            elif mn=='br':
                g=M.fn(a);t=table(M,a,op,*(g and (g[0],g[0]+g[1]) or (lo,hi)))
                if t:
                    tabs[a]=t
                    for x in t:lead.add(x);todo.append(x)
                break
            a+=4
            if a in M.eset and a!=ent:                      # 顺着走进了下一个函数：当成尾调用
                lead.add(a);break
            if a in code:lead.add(a)
    return code,lead,tabs
def emit(M,ent,rep):
    code,lead,tabs=func(M,ent);order=sorted(code);blocks={};cur=None;last=None
    # 入口那一段放最前
    for a in order:
        if a in lead or cur is None or a!=last+4:cur=Bl();cur.at=a;cur.ins=[];blocks[a]=cur;cur.succ=[];cur.term=None
        cur.ins.append(a);last=a
    # 翻
    done={};flneed=set();flin={}
    for b in blocks.values():
        prev=None;preva=None;use=False;b.need=None
        for a in b.ins:
            mn,op=code[a];t=insn.T(M,a,prev);i=None
            try:i=t.go(mn,op)
            except (KeyError,ValueError,IndexError,TypeError) as e:rep['fail'].append((M.name,a,f'{mn} {op}',repr(e)))
            if i is None:i=insn.Ins();i.kind='trap';i.trap=f'{mn} {op}';rep['miss'][mn]+=1;rep['at'].append((M.name,a,f'{mn} {op}'))
            done[a]=i
            if i.cc is True:
                if preva is None:use=True
                else:flneed.add(preva)
            if i.fl:prev=i.fl;preva=a
            if i.fl and i.fl[0]=='gen':prev=None
            if i.kind in('call','icall'):prev=None;preva=a
        b.need=(use,preva)
        i=done[b.ins[-1]];n=b.ins[-1]+4;k=i.kind
        if k=='b':b.succ=[i.to] if i.to in blocks else []
        elif k=='bc':b.succ=[x for x in(i.to,n) if x in blocks]
        elif k in('ret','trap'):pass
        elif k=='ibr':b.succ=list(tabs.get(b.ins[-1],[]))
        else:b.succ=[n] if n in blocks else []
    # 标志位跨段的
    lv={a:b.need[0] for a,b in blocks.items()};ch=True
    while ch:
        ch=False
        for a,b in blocks.items():
            if not lv[a] and b.need[1] is None and any(lv.get(x) for x in b.succ):lv[a]=True;ch=True
    for b in blocks.values():
        if b.need[1] is not None and any(lv.get(x) for x in b.succ):flneed.add(b.need[1])
    # 哪些局部变量还没写回（往前推），哪些还要用（往后推）
    SYNC=('call','icall','ret','ibr','trap')
    def syncs(a,i):                                         # 这条要不要先把寄存器都写回去
        if i.kind in('call','icall','ret'):return True
        if i.kind=='ibr':return a not in tabs
        if i.kind in('b','bc'):return i.to not in blocks
        return False
    din={a:0 for a in blocks};ch=True
    def walk(b,d,rec=None):
        for a in b.ins:
            i=done[a]
            if syncs(a,i):
                if rec is not None:rec[a]=d
                if i.kind in('call','icall'):d=0
                elif i.kind!='bc':d=0
            else:d|=i.wr
        # 顺着走进别的函数
        return d
    while ch:
        ch=False
        for a,b in blocks.items():
            o=walk(b,din[a])
            for x in b.succ:
                if din[x]|o!=din[x]:din[x]|=o;ch=True
    dirty={}
    fall={}
    for b in blocks.values():
        o=walk(b,din[b.at],dirty);n=b.ins[-1]+4;k=done[b.ins[-1]].kind
        if k in('','call','icall','bc') and n not in blocks:fall[b.at]=o      # 出了这个函数
    ALL=(1<<64)-1;lin={a:0 for a in blocks};reload={}
    def back(b,l,rec=None):
        if b.at in fall:l|=fall[b.at]
        for a in reversed(b.ins):
            i=done[a]
            if syncs(a,i):
                if i.kind in('call','icall'):
                    sj=i.to in M.setj                      # setjmp 会回来两次：保留寄存器也得重读
                    if rec is not None:rec[a]=l if sj else l&~TRUST
                    l=(0 if sj else l&TRUST)|dirty[a]|i.rd
                elif i.kind=='bc':l|=dirty[a]|i.rd
                else:l=dirty[a]|i.rd
            else:l=(l&~i.wr)|i.rd
        return l
    ch=True
    while ch:
        ch=False
        for a,b in reversed(list(blocks.items())):
            l=0
            for x in b.succ:l|=lin[x]
            l=back(b,l)
            if l!=lin[a]:lin[a]=l;ch=True
    for b in blocks.values():
        l=0
        for x in b.succ:l|=lin[x]
        back(b,l,reload)
    # 写出来
    used=0
    for i in done.values():used|=i.rd|i.wr
    used|=lin[ent]
    R=lambda m:[k for k in range(64) if m>>k&1]
    nm=lambda k:f'x{k}' if k<31 else 'sp' if k==31 else f'v{k-32}'
    fd=lambda k:f'c->x[{k}]' if k<31 else 'c->sp' if k==31 else f'c->v[{k-32}]'
    st=lambda m:''.join(f'{fd(k)}={nm(k)};' for k in R(m));ld=lambda m:''.join(f'{nm(k)}={fd(k)};' for k in R(m))
    out=[];decl=set();fls=[];refs=set()
    gen='N' if any(i.cc is True for i in done.values()) or flneed or any('IMMFL' in i.code or 'ADCFL' in i.code for i in done.values()) else ''
    def goto(t,d):
        if t in blocks:return f'goto L{t:x};'
        refs.add(t);return f'{{{st(d)}TAIL {name(M,t)}(c);}}'
    xs=[nm(k) for k in R(used) if k<32];vs=[nm(k) for k in R(used) if k>=32]
    seq=[ent]+[a for a in blocks if a!=ent]
    for q,at in enumerate(seq):
        b=blocks[at];s=[f'L{at:x}:;']
        if at==ent:s=[]                                     # 入口单独放标签
        for a in b.ins:
            i=done[a];k=i.kind;c=i.code
            if i.fl and i.fl[0]!='gen':
                A,Bv,t=i.fl[1:];fls.append((t,A));Bv and fls.append((t,Bv))
                mat=''
                if a in flneed:
                    S='i'+t[1:];mat={'sub':f'(void)SUBFL({t},{S},{A},{Bv});','add':f'(void)ADDFL({t},{S},{A},{Bv});','log':f'(void)LOGFL({t},{S},{A});','fp':f'FCMPFL({A},{Bv});'}[i.fl[0]]
                c=c.replace('@FL@',mat)
            if k=='':s.append(c)
            elif k=='b':s.append(goto(i.to,dirty.get(a,0)))
            elif k=='bc':s.append(f'if({c})'+goto(i.to,dirty.get(a,0)))
            elif k=='call':
                refs.add(i.to);go=f'if(!PORT_SETJMP(*port_setjmp(c))){name(M,i.to)}(c);' if i.to in M.setj else f'{name(M,i.to)}(c);RET_({a+4:#x})'
                s.append(f'{st(dirty[a])}c->x[30]=B+{a+4:#x};{go}{ld(reload[a])}')
            elif k=='icall':s.append(f'{{u64 t={i.reg};{st(dirty[a])}c->x[30]=B+{a+4:#x};port_icall(c,t);RET_({a+4:#x}){ld(reload[a])}}}')
            elif k=='ret':s.append(st(dirty[a])+('port_longjmp(c,jb);' if ent in M.longj else 'return;'))
            elif k=='ibr':
                if a in tabs:s.append(f'switch((u32)({i.reg}-B)){{'+''.join(f'case {t:#x}:goto L{t:x};' for t in tabs[a])+f'default:port_trap(c,{M.id},{a:#x},"jump table");}}')
                else:s.append(f'c->to={i.reg};{st(dirty[a])}TAIL port_jcall(c);')
            elif k=='trap':s.append(f'port_trap(c,{M.id},{a:#x},"{i.trap}");')
        n=b.ins[-1]+4;k=done[b.ins[-1]].kind
        if k in('','call','icall','bc'):
            if n in blocks:
                if q+1>=len(seq) or seq[q+1]!=n:s.append(f'goto L{n:x};')
            elif n in M.eset:refs.add(n);s.append(f'{st(fall[at])}TAIL {name(M,n)}(c);')
            else:s.append(f'port_trap(c,{M.id},{n:#x},"fell out");')
        out.append(''.join(s))
    h=f'void {name(M,ent)}(C *c){{const u64 B=port_base[{M.id}];(void)B;'
    if ent in M.stop:h+=f'port_trap(c,{M.id},{ent:#x},"用到了 {M.stop[ent]}，译文不支持");'
    if ent in M.longj:h+='const u64 jb=c->x[0];'
    if xs:h+='u64 '+','.join(xs)+';'
    if vs:h+='V '+','.join(vs)+';'
    if gen:h+='bool N=0,Z=0,CF=0,VF=0;(void)N;(void)Z;(void)CF;(void)VF;'
    by=collections.defaultdict(list)
    for t,n in dict.fromkeys(fls):by[t].append(n)
    for t,n in by.items():h+=f'{t} '+','.join(n)+';'
    return h+ld(lin[ent])+(f'L{ent:x}:;' if ent in {x for b in blocks.values() for x in b.succ} else '')+'\n'+'\n'.join(out)+'\n}\n',refs,len(code),[(a,code[a]) for a in code if code[a][0]=='br' and a not in tabs]
_M={}
def shard(job):
    mod,k,ents,out=job
    M=_M.get(mod) or _M.setdefault(mod,Mod(mod));rep={'miss':collections.Counter(),'at':[],'fail':[]};text=[];refs=set();n=0;br=[]
    for e in ents:t,r,c,b=emit(M,e,rep);text.append(t);refs|=r;n+=c;br+=b
    p=Path(out)/'c'/f'{mod}_{k:03}.c';new='#include "port.h"\n'+''.join(f'void {name(M,a)}(C*);' for a in sorted(refs))+'\n'+''.join(text)
    if not p.exists() or p.read_text()!=new:p.write_text(new)
    return rep,n,len(ents),br
def tables(M,out):
    """地址 → 译文。按 16 字节一格查，格里不止一个入口时再按地址找"""
    e=[0]+M.entries;first={}
    for i,a in enumerate(e[1:],1):first.setdefault(a>>4,i)
    s=[f'#include "table.h"\n']+[f'void {name(M,a)}(C*);' for a in M.entries]
    s.append(f'\nconst Fn {M.name}_fn[]={{0,'+','.join(name(M,a) for a in M.entries)+'};\n')
    s.append(f'const u32 {M.name}_at[]={{'+','.join(map(hex,e))+f',0xffffffff}};\nconst u32 {M.name}_n={len(M.entries)};\n')
    s.append(f'const u16 {M.name}_slot[]={{'+','.join(str(first.get(i,0)) for i in range((M.te>>4)+1))+f'}};\nconst u32 {M.name}_text={M.te:#x};\n')
    (out/f'tab_{M.name}.c').write_text(''.join(s))
def main():
    out=Path(sys.argv[1]);(out/'c').mkdir(parents=True,exist_ok=True);want=sys.argv[2:] or MODS;PER=60;rep=[]
    for mod in want:
        M=_M[mod]=Mod(mod);tables(M,out);E=M.entries;jobs=[(mod,i//PER,E[i:i+PER],str(out)) for i in range(0,len(E),PER)]
        with ProcessPoolExecutor(int(os.environ.get('J') or os.cpu_count())) as pool:R=list(pool.map(shard,jobs))
        miss=sum((r[0]['miss'] for r in R),collections.Counter());br=[(a,o) for r in R for a,o in r[3]]
        near=lambda a,r:any(mn=='adr' and op.startswith(r+',') for mn,op in (M.ins(a-4*k) for k in range(1,12)))
        lost=[hex(a) for a,o in br if a<M.te and near(a,o[1])]
        if lost:sys.exit(f'{mod}：这几处像跳转表却没解开：{lost}')
        rep.append(f'{mod}: 入口 {len(E)}（{dict(M.why)}），译了 {sum(r[1] for r in R)} 条指令，文件 {len(jobs)}\n  没有译法的 {sum(miss.values())} 条：{dict(miss.most_common())}\n  解析出错 {sum(len(r[0]["fail"]) for r in R)}；当成尾调用的间接跳转 {len(br)}；取了地址却不在表里的 {len(M.odd)}：{[hex(x) for x in M.odd[:12]]}')
        with open(out/f'{mod}.miss.tsv','w') as f:
            for r in R:
                for x in r[0]['at']+r[0]['fail']:print(*x,sep='\t',file=f)
        with open(out/f'{mod}.br.tsv','w') as f:
            for a,o in br:print(hex(a),*o,sep='\t',file=f)
    (out/'tab_all.c').write_text('#include "table.h"\n'+''.join(f'extern const Fn {m}_fn[];extern const u32 {m}_at[],{m}_n,{m}_text;extern const u16 {m}_slot[];' for m in MODS)+'\nconst PortMod port_mods[]={'+','.join(f'{{"{m}",{m}_fn,{m}_at,&{m}_n,&{m}_text,{m}_slot}}' for m in MODS)+f'}};const int port_nmods={len(MODS)};\n')
    print('\n'.join(r for r in rep if r[:3]!='nro' or '没有译法的 0 条' not in r));(out/'report.txt').write_text('\n'.join(rep)+'\n')
if __name__=='__main__':main()
