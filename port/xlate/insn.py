"""一条 ARM64 指令 → 一段 C。输入是 capstone 的文字（助记符、操作数），输出 Ins：代码、读写哪些寄存器、怎么改标志位、去哪。
没有实现的指令返回 None，由 xlate.py 译成 port_trap：碰到就当场停下报位置，不会悄悄算错。"""
import re
SP=31                                                       # 寄存器编号：0–30 通用，31 sp，32–63 向量
class Ins:
    __slots__=('code','rd','wr','kind','to','cc','fl','reg','trap')
    # kind：'' 普通；'b' 跳；'bc' 条件跳；'call' 直接调；'icall' 间接调；'ret'；'ibr' 间接跳；'gate'；'trap'
    # fl：这条设标志位的话 (类, 甲, 乙, 类型)；cc：用到标志位
    def __init__(s):s.code='';s.rd=0;s.wr=0;s.kind='';s.to=None;s.cc=False;s.fl=None;s.reg=None;s.trap=None
ARR={'16b':('b',16,8),'8b':('b',8,8),'8h':('h',8,16),'4h':('h',4,16),'4s':('s',4,32),'2s':('s',2,32),'2d':('d',2,64),'1d':('d',1,64),'1q':('d',2,64)}
SIGN={'b':'B','h':'H','s':'S','d':'D'};FL={'s':'f','d':'g'};BITS={'b':8,'h':16,'s':32,'d':64}
INV={'eq':'ne','ne':'eq','hs':'lo','lo':'hs','mi':'pl','pl':'mi','vs':'vc','vc':'vs','hi':'ls','ls':'hi','ge':'lt','lt':'ge','gt':'le','le':'gt','al':'al'}
GEN={'eq':'Z','ne':'!Z','hs':'CF','lo':'!CF','mi':'N','pl':'!N','vs':'VF','vc':'!VF','hi':'(CF&&!Z)','ls':'(!CF||Z)','ge':'(N==VF)','lt':'(N!=VF)','gt':'(!Z&&N==VF)','le':'(Z||N!=VF)','al':'1'}
def split(s):
    out=[];d=0;cur=''
    for ch in s:
        if ch in '[{':d+=1
        if ch in ']}':d-=1
        if ch==',' and d==0:out.append(cur.strip());cur=''
        else:cur+=ch
    if cur.strip():out.append(cur.strip())
    return out
def imm(s):return int(s.lstrip('#'),0)
def hx(v,w=64):v&=(1<<w)-1;return f'{v:#x}'+('ull' if w==64 else 'u')
class T:
    """翻一条。M 模块号，at 地址"""
    def __init__(s,M,at,flags=None):s.M=M;s.at=at;s.i=Ins();s.last=flags      # last：同一段里最近一次设标志位的 (类,甲,乙,类型)
    # ---- 寄存器 ----
    def n(s,r):
        if r in('sp','wsp'):return SP
        if r[0] in 'xw':return int(r[1:])
        if r=='fp':return 29
        if r=='lr':return 30
        raise KeyError(r)
    def nm(s,k):return 'sp' if k==SP else f'x{k}'
    def r(s,r):
        """读一个通用寄存器，按它的宽度"""
        if r in('xzr',):return '0ull'
        if r in('wzr',):return '0u'
        k=s.n(r);s.i.rd|=1<<k;return s.nm(k) if r[0]!='w' else f'(u32){s.nm(k)}'
    def w(s,r,e):
        if r in('xzr','wzr'):return f'(void)({e});'
        k=s.n(r);s.i.wr|=1<<k;return f'{s.nm(k)}={"(u32)" if r[0]=="w" else ""}({e});'
    def W(s,r):return 32 if r[0]=='w' else 64
    def op2(s,ops,W):
        """寄存器或立即数，后面可以跟移位、扩展"""
        o=ops[0]
        if o[0]=='#':
            v=imm(o)
            if len(ops)>1:v<<=imm(ops[1].split()[1])
            return hx(v,W)
        e=s.r(o)
        if len(ops)>1:
            k=ops[1].split();n=imm(k[1]) if len(k)>1 else 0;t=k[0]
            if t=='lsl':return f'({e}<<{n})' if n else e
            if t=='lsr':return f'({e}>>{n})'
            if t=='asr':return f'(u{W})((i{W}){e}>>{n})'
            if t=='ror':return f'ror{W}({e},{n})'
            c={'uxtb':'u8','uxth':'u16','uxtw':'u32','uxtx':'u64','sxtb':'i8','sxth':'i16','sxtw':'i32','sxtx':'i64'}[t]
            e=f'(u{W})({c}){e}';return f'(({e})<<{n})' if n else f'({e})'
        return e
    # ---- 向量 ----
    def vk(s,o):
        m=re.match(r'[vqdshb](\d+)',o);return int(m[1])
    def vr(s,o):k=s.vk(o);s.i.rd|=1<<(32+k);return f'v{k}'
    def vw(s,o):k=s.vk(o);s.i.wr|=1<<(32+k);return f'v{k}'
    def arr(s,o):return ARR[o.split('.')[1]]
    def lane(s,o):
        """v3.s[1] → (向量, 's', 1)"""
        m=re.fullmatch(r'v(\d+)\.(\d*)([bhsd])\[(\d+)\]',o);return s.vr(o),m[3],int(m[4])
    def fr(s,o):
        """读标量浮点"""
        v=s.vr(o);return f'{v}.{FL[o[0]]}[0]'
    def fw(s,o,e):return f'{s.vw(o)}=(V){{.{FL[o[0]]}={{{e}}}}};'
    def sw(s,o,e):return f'{s.vw(o)}=(V){{.{o[0]}={{{e}}}}};'     # 标量，按位
    # ---- 地址 ----
    def addr(s,ops,k):
        """ops[k] 是 [ … ]，后面可能是后变址。返回 (地址, 前头的代码, 后头的代码, 在不在栈上)"""
        o=ops[k];pre=o.endswith('!');q=split(o.strip('!')[1:-1]);b=s.n(q[0]);s.i.rd|=1<<b;base=s.nm(b);e=base;stack=b in(SP,29)
        if len(q)>1:
            if q[1][0]=='#':
                v=imm(q[1])
                if v:e=f'{base}+{v:#x}' if v>0 else f'{base}-{-v:#x}'
            else:e=f'{base}+{s.op2(q[1:],64)}';stack=False
        if pre:s.i.wr|=1<<b;return 'A',f'u64 A={e};',f'{base}=A;',stack
        if len(ops)>k+1:
            p=ops[k+1];s.i.wr|=1<<b;return 'A',f'u64 A={base};',f'{base}=A+{hx(imm(p)) if p[0]=="#" else s.r(p)};',stack
        return e,'','',stack
    # ---- 条件 ----
    def cond(s,cc):
        """能照上一条比较直接写就直接写，否则用四个标志位"""
        s.i.cc=True;f=s.last
        if cc in('al','nv'):return '1'
        if not f:return GEN[cc]
        kind,a,b,t=f
        if kind=='sub':
            S='i'+t[1:];z=b in('0x0u','0x0ull')
            m={'eq':f'{a}=={b}','ne':f'{a}!={b}','hs':f'{a}>={b}','lo':f'{a}<{b}','hi':f'{a}>{b}','ls':f'{a}<={b}','ge':f'({S}){a}>=({S}){b}','lt':f'({S}){a}<({S}){b}','gt':f'({S}){a}>({S}){b}','le':f'({S}){a}<=({S}){b}','mi':f'({S})({a}-{b})<0','pl':f'({S})({a}-{b})>=0'}
            if cc in m:s.i.cc='direct';return m[cc]
        if kind=='log':
            S='i'+t[1:];m={'eq':f'{a}==0','ne':f'{a}!=0','mi':f'({S}){a}<0','pl':f'({S}){a}>=0','lt':f'({S}){a}<0','ge':f'({S}){a}>=0','gt':f'({S}){a}>0','le':f'({S}){a}<=0','hs':'0','lo':'1','hi':'0','ls':'1','vs':'0','vc':'1'}
            s.i.cc='direct';return m[cc]
        if kind=='add':
            S='i'+t[1:];m={'eq':f'({t})({a}+{b})==0','ne':f'({t})({a}+{b})!=0','mi':f'({S})({a}+{b})<0','pl':f'({S})({a}+{b})>=0'}
            if cc in m:s.i.cc='direct';return m[cc]
        if kind=='fp':
            s.i.cc='direct';return {'eq':f'{a}=={b}','ne':f'!({a}=={b})','mi':f'{a}<{b}','pl':f'!({a}<{b})','hs':f'!({a}<{b})','lo':f'{a}<{b}','hi':f'!({a}<={b})','ls':f'{a}<={b}','ge':f'{a}>={b}','lt':f'!({a}>={b})','gt':f'{a}>{b}','le':f'!({a}>{b})','vs':f'({a}!={a}||{b}!={b})','vc':f'({a}=={a}&&{b}=={b})'}[cc]
        return GEN[cc]
    def setfl(s,kind,a,b,t):
        """标志位：先把两边存成变量，后面同段的条件直接比；NZCV 是否真算出来由 xlate.py 定（@FL@ 换成代码或去掉）"""
        A,Bv=f'a{s.at:x}',f'b{s.at:x}';s.i.fl=(kind,A,Bv if kind!='log' else None,t);return A,Bv
    # ---- 翻 ----
    def go(s,mn,op):
        ops=split(op);f=getattr(s,'i_'+mn.replace('.','_'),None)
        if f is None:
            f=TABLE.get(mn)
            if f is None:return None
            r=f(s,mn,ops)
        else:r=f(ops)
        if r is None:return None
        s.i.code=r;return s.i
def table(*names):
    def deco(f):
        for n in names:TABLE[n]=f
        return f
    return deco
TABLE={}
def isv(o):return o[0]=='v' and '.' in o
def isf(o):return o[0] in 'sdhbq' and o[1:].isdigit()
# ---------- 整数 ----------
@table('nop','isb','prfm','prfum','sevl','autib1716','autia1716','ngcs','hint','csdb','ic')
def _(s,mn,o):return ';'
@table('dc')
def _(s,mn,o):return ';' if not o[0].startswith('zva') else None
@table('yield','wfe','sev')
def _(s,mn,o):return 'port_pause();'
@table('dmb','dsb')
def _(s,mn,o):return '__atomic_thread_fence(__ATOMIC_SEQ_CST);'
@table('clrex')
def _(s,mn,o):return 'c->exAddr=~0ull;'
@table('mov')
def _(s,mn,o):
    d,a=o
    if isv(d) or isf(d) or isv(a):return vmov(s,o)
    return s.w(d,hx(imm(a),s.W(d)) if a[0]=='#' else s.r(a))
@table('movz')
def _(s,mn,o):return s.w(o[0],s.op2(o[1:],s.W(o[0])))
@table('movn')
def _(s,mn,o):return s.w(o[0],'~'+s.op2(o[1:],s.W(o[0])))
@table('movk')
def _(s,mn,o):
    W=s.W(o[0]);k=imm(o[2].split()[1]) if len(o)>2 else 0;return s.w(o[0],f'({s.r(o[0])}&{hx(~(0xffff<<k),W)})|{hx(imm(o[1])<<k,W)}')
@table('adr','adrp')
def _(s,mn,o):return s.w(o[0],f'B+{hx(imm(o[1]))}')
@table('add','sub')
def _(s,mn,o):
    if isv(o[0]) or isf(o[0]):return vbin(s,mn,o)
    return s.w(o[0],f'{s.r(o[1])}{"+" if mn=="add" else "-"}{s.op2(o[2:],s.W(o[0]))}')
def flags(s,kind,d,a,b,W):
    t=f'u{W}';A,Bv=s.setfl(kind,a,b,t);pre=f'{A}={a};'+(f'{Bv}={b};' if kind!='log' else '')
    r={'sub':f'{A}-{Bv}','add':f'{A}+{Bv}','log':A}[kind];return pre+'@FL@'+(s.w(d,r) if d else '')
@table('adds','subs')
def _(s,mn,o):W=s.W(o[0]);return flags(s,mn[:3],o[0],s.r(o[1]),s.op2(o[2:],W),W)
@table('cmp','cmn')
def _(s,mn,o):W=s.W(o[0]);return flags(s,'sub' if mn=='cmp' else 'add',None,s.r(o[0]),s.op2(o[1:],W),W)
@table('negs')
def _(s,mn,o):W=s.W(o[0]);return flags(s,'sub',o[0],hx(0,W),s.op2(o[1:],W),W)
@table('neg','mvn')
def _(s,mn,o):
    if isv(o[0]) or isf(o[0]):return vun(s,mn,o)
    return s.w(o[0],('0-' if mn=='neg' else '~')+s.op2(o[1:],s.W(o[0])))
@table('and','orr','eor','bic','orn','eon')
def _(s,mn,o):
    if isv(o[0]):return vbin(s,mn,o)
    return s.w(o[0],f'{s.r(o[1])}{ {"and":"&","bic":"&~","orr":"|","orn":"|~","eor":"^","eon":"^~"}[mn]}{s.op2(o[2:],s.W(o[0]))}')
@table('ands','bics')
def _(s,mn,o):W=s.W(o[0]);return flags(s,'log',o[0],f'{s.r(o[1])}&{"~" if mn=="bics" else ""}{s.op2(o[2:],W)}',None,W)
@table('tst')
def _(s,mn,o):W=s.W(o[0]);return flags(s,'log',None,f'{s.r(o[0])}&{s.op2(o[1:],W)}',None,W)
@table('adc','sbc','ngc')
def _(s,mn,o):
    s.last=None;s.i.cc=True;W=s.W(o[0])
    if mn=='ngc':return s.w(o[0],f'~{s.r(o[1])}+CF')
    return s.w(o[0],f'{s.r(o[1])}+{"~" if mn=="sbc" else ""}{s.r(o[2])}+CF')
@table('adcs','sbcs','ngcs')
def _(s,mn,o):
    s.i.cc=True;W=s.W(o[0]);T=f'u{W}'
    if mn=='ngcs':o=[o[0],'xzr' if W==64 else 'wzr',o[1]]
    s.i.fl=('gen',None,None,None);b=s.r(o[2]);return s.w(o[0],f'ADCFL({T},i{W},{"u128" if W==64 else "u64"},{s.r(o[1])},{"~" if mn!="adcs" else ""}{b},CF)')
@table('lsl','lsr','asr','ror')
def _(s,mn,o):
    W=s.W(o[0]);a=s.r(o[1]);n=str(imm(o[2])) if o[2][0]=='#' else f'({s.r(o[2])}&{W-1})'
    return s.w(o[0],{'lsl':f'{a}<<{n}','lsr':f'{a}>>{n}','asr':f'(u{W})((i{W}){a}>>{n})','ror':f'ror{W}({a},{n})'}[mn])
@table('extr')
def _(s,mn,o):W=s.W(o[0]);n=imm(o[3]);return s.w(o[0],f'({s.r(o[2])}>>{n})|({s.r(o[1])}<<{W-n})' if n else s.r(o[2]))
@table('ubfx','sbfx','ubfiz','sbfiz','bfi','bfxil')
def _(s,mn,o):
    W=s.W(o[0]);a=s.r(o[1]);l,w=imm(o[2]),imm(o[3]);m=hx((1<<w)-1,W)
    if mn=='ubfx':return s.w(o[0],f'({a}>>{l})&{m}')
    if mn=='sbfx':return s.w(o[0],f'(u{W})((i{W})({a}<<{W-l-w})>>{W-w})')
    if mn=='ubfiz':return s.w(o[0],f'({a}&{m})<<{l}')
    if mn=='sbfiz':return s.w(o[0],f'(u{W})((i{W})({a}<<{W-w})>>{W-w})<<{l}')
    if mn=='bfi':return s.w(o[0],f'({s.r(o[0])}&{hx(~(((1<<w)-1)<<l),W)})|(({a}&{m})<<{l})')
    return s.w(o[0],f'({s.r(o[0])}&{hx(~((1<<w)-1),W)})|(({a}>>{l})&{m})')
@table('bfc')
def _(s,mn,o):W=s.W(o[0]);l,w=imm(o[1]),imm(o[2]);return s.w(o[0],f'{s.r(o[0])}&{hx(~(((1<<w)-1)<<l),W)}')
@table('sxtb','sxth','sxtw','uxtb','uxth','uxtw')
def _(s,mn,o):W=s.W(o[0]);c={'b':'8','h':'16','w':'32'}[mn[3]];return s.w(o[0],f'(u{W})({"i" if mn[0]=="s" else "u"}{c}){s.r(o[1])}')
@table('mul','mneg','madd','msub')
def _(s,mn,o):
    if isv(o[0]):return vbin(s,mn,o)
    p=f'{s.r(o[1])}*{s.r(o[2])}';return s.w(o[0],p if mn=='mul' else f'0-{p}' if mn=='mneg' else f'{s.r(o[3])}{"+" if mn=="madd" else "-"}{p}')
@table('umull','smull','umnegl','smnegl','umaddl','smaddl','umsubl','smsubl')
def _(s,mn,o):
    if isv(o[0]):return vlong(s,mn,o)
    if mn[0]=='u':p=f'(u64){s.r(o[1])}*(u64){s.r(o[2])}'
    else:p=f'(u64)((i64)(i32){s.r(o[1])}*(i64)(i32){s.r(o[2])})'
    return s.w(o[0],p if 'mull' in mn else f'0-{p}' if 'neg' in mn else f'{s.r(o[3])}{"+" if "add" in mn else "-"}{p}')
@table('umulh','smulh','udiv','sdiv')
def _(s,mn,o):return s.w(o[0],f'{mn}{"" if mn[-1]=="h" else s.W(o[0])}({s.r(o[1])},{s.r(o[2])})')
@table('clz','rbit','rev','rev16','rev32','rev64','cls')
def _(s,mn,o):
    if isv(o[0]):return vun(s,mn,o)
    if mn=='cls':return None
    W=s.W(o[0]);return s.w(o[0],{'clz':f'clz{W}','rbit':f'rbit{W}','rev':f'bs{W}','rev16':f'rev16_{W}','rev32':'rev32_64'}[mn]+f'({s.r(o[1])})')
@table('crc32b','crc32h','crc32w','crc32x','crc32cb','crc32ch','crc32cw','crc32cx')
def _(s,mn,o):return s.w(o[0],f'crc_({s.r(o[1])},{s.r(o[2])},{ {"b":1,"h":2,"w":4,"x":8}[mn[-1]]},{"0x82f63b78u" if mn[5]=="c" else "0xedb88320u"})')
@table('csel','csinc','csinv','csneg')
def _(s,mn,o):
    e=s.r(o[2]);e={'csel':e,'csinc':f'{e}+1','csinv':f'~{e}','csneg':f'0-{e}'}[mn];a=s.r(o[1]);W=s.W(o[0]);return s.w(o[0],f'({s.cond(o[3])})?{a}:(u{W})({e})')
@table('cset','csetm')
def _(s,mn,o):W=s.W(o[0]);return s.w(o[0],f'({s.cond(o[1])})?{hx(1 if mn=="cset" else -1,W)}:{hx(0,W)}')
@table('cinc','cinv','cneg')
def _(s,mn,o):a=s.r(o[1]);W=s.W(o[0]);return s.w(o[0],f'({s.cond(o[2])})?(u{W})({ {"cinc":a+"+1","cinv":"~"+a,"cneg":"0-"+a}[mn]}):{a}')
@table('ccmp','ccmn')
def _(s,mn,o):
    W=s.W(o[0]);c=s.cond(o[3]);s.i.fl=('gen',None,None,None);b=s.op2(o[1:2],W);return f'if({c}){{(void){"SUBFL" if mn=="ccmp" else "ADDFL"}(u{W},i{W},{s.r(o[0])},{b});}}else IMMFL({imm(o[2])});'
# ---------- 内存 ----------
LS={'ldr':0,'ldur':0,'ldrb':8,'ldurb':8,'ldrh':16,'ldurh':16,'ldrsb':-8,'ldursb':-8,'ldrsh':-16,'ldursh':-16,'ldrsw':-32,'ldursw':-32}
SZ={'b':8,'h':16,'s':32,'d':64,'q':128}
def wrap(pre,body,post):return f'{{{pre}{body}{post}}}' if pre or post else body
@table(*LS)
def _(s,mn,o):
    if len(o)<2 or o[1][0]!='[':                           # 从代码段里取常数
        a=f'B+{hx(imm(o[1]))}'
        if isf(o[0]):return vload(s,o[0],a,True)
        return s.w(o[0],f'(u{s.W(o[0])})({"i32" if mn=="ldrsw" else "u%d"%s.W(o[0])})SL{32 if mn=="ldrsw" else s.W(o[0])}({a})')
    a,pre,post,st=s.addr(o,1);L='SL' if st else 'LD'
    if isf(o[0]):return wrap(pre,vload(s,o[0],a,st),post)
    k=LS[mn];W=s.W(o[0]);e=f'{L}{W}({a})' if k==0 else f'{L}{k}({a})' if k>0 else f'(u{W})(i{-k}){L}{-k}({a})'
    if post:return f'{{{pre}u64 t={"(u32)" if W==32 else ""}{e};{post}{s.w(o[0],"t")}}}'
    return s.w(o[0],e)
def vload(s,r,a,st):
    k=r[0];L='SL' if st else 'LD'
    if k=='q':return f'{s.vw(r)}=LD128({a});'
    return s.sw(r,f'{L}{SZ[k]}({a})')
@table('str','stur','strb','sturb','strh','sturh')
def _(s,mn,o):
    if isf(o[0]):
        v=s.vr(o[0]);a,pre,post,st=s.addr(o,1);k=o[0][0]
        return wrap(pre,f'ST128({a},{v});' if k=='q' else f'{"SL" if st else "LD"}{SZ[k]}({a})={v}.{k}[0];',post)
    v=s.r(o[0]);a,pre,post,st=s.addr(o,1);W=8 if mn[-1]=='b' else 16 if mn[-1]=='h' else s.W(o[0]);return wrap(pre,f'{"SL" if st else "LD"}{W}({a})=(u{W}){v};',post)
@table('ldp','ldnp','ldpsw')
def _(s,mn,o):
    a,pre,post,st=s.addr(o,2);L='SL' if st else 'LD'
    if isf(o[0]):
        k=o[0][0];n=SZ[k]//8
        if pre:body=vload(s,o[0],a,st)+vload(s,o[1],f'{a}+{n}',st)
        else:body=vload(s,o[0],a,st)+vload(s,o[1],f'{a}+{n}',st)
        return wrap(pre,body,post)
    if mn=='ldpsw':x=[f'(u64)(i32){L}32({a}+{k})' for k in(0,4)]
    else:W=s.W(o[0]);x=[f'{L}{W}({a})',f'{L}{W}({a}+{W//8})']
    return f'{{{pre}u64 t={x[0]},u={x[1]};{post}{s.w(o[0],"t")}{s.w(o[1],"u")}}}'
@table('stp','stnp')
def _(s,mn,o):
    if isf(o[0]):
        k=o[0][0];n=SZ[k]//8;v=[s.vr(x) for x in o[:2]];a,pre,post,st=s.addr(o,2)
        if k=='q':return wrap(pre,f'ST128({a},{v[0]});ST128({a}+16,{v[1]});',post)
        L='SL' if st else 'LD';return wrap(pre,f'{L}{n*8}({a})={v[0]}.{k}[0];{L}{n*8}({a}+{n})={v[1]}.{k}[0];',post)
    W=s.W(o[0]);v=[s.r(x) for x in o[:2]];a,pre,post,st=s.addr(o,2);L='SL' if st else 'LD'
    return wrap(pre,f'{L}{W}({a})={v[0]};{L}{W}({a}+{W//8})={v[1]};',post)
def exsz(mn,r,s):return 8 if mn[-1]=='b' else 16 if mn[-1]=='h' else s.W(r)
@table('ldaxr','ldxr','ldaxrb','ldxrb','ldaxrh','ldxrh')
def _(s,mn,o):W=exsz(mn,o[0],s);return s.w(o[0],f'LDX(u{W},{s.addr(o,1)[0]})')
@table('stlxr','stxr','stlxrb','stxrb','stlxrh','stxrh')
def _(s,mn,o):W=exsz(mn,o[1],s);v=s.r(o[1]);a=s.addr(o,2)[0];return s.w(o[0],f'port_stx{W}(c,{a},{v})')
@table('ldar','ldarb','ldarh','ldapr','ldaprb','ldaprh')
def _(s,mn,o):W=exsz(mn,o[0],s);return s.w(o[0],f'ALD(u{W},{s.addr(o,1)[0]})')
@table('stlr','stlrb','stlrh')
def _(s,mn,o):W=exsz(mn,o[0],s);v=s.r(o[0]);return f'AST(u{W},{s.addr(o,1)[0]},{v});'
def swp(s,W,a,b,m):v=s.r(a);return s.w(b,f'__atomic_exchange_n((u{W}*)({s.addr([m],0)[0]}),(u{W}){v},__ATOMIC_SEQ_CST)')
@table('swp','swpa','swpl','swpal')
def _(s,mn,o):return swp(s,s.W(o[0]),o[0],o[1],o[2])
@table('swpalb','swpab','swplb','swpb')
def _(s,mn,o):return swp(s,8,o[0],o[1],o[2])
@table('swpalh')
def _(s,mn,o):return swp(s,16,o[0],o[1],o[2])
# ---------- 跳 ----------
def jump(s,kind,to=None,reg=None):s.i.kind=kind;s.i.to=to;s.i.reg=reg
@table('b')
def _(s,mn,o):jump(s,'b',imm(o[0]));return ''
@table('bl')
def _(s,mn,o):jump(s,'call',imm(o[0]));s.i.wr|=1<<30;return ''
@table('blr')
def _(s,mn,o):jump(s,'icall',reg=s.r(o[0]));s.i.wr|=1<<30;return ''
@table('br')
def _(s,mn,o):jump(s,'ibr',reg=s.r(o[0]));return ''
@table('ret')
def _(s,mn,o):jump(s,'ret' if not o or o[0] in('x30','lr') else 'ibr',reg=s.r(o[0]) if o else None);return ''
@table('cbz','cbnz')
def _(s,mn,o):jump(s,'bc',imm(o[1]));return f'{s.r(o[0])}{"==" if mn=="cbz" else "!="}0'
@table('tbz','tbnz')
def _(s,mn,o):jump(s,'bc',imm(o[2]));return f'{"!" if mn=="tbz" else ""}({s.r(o[0])}>>{imm(o[1])}&1)'
for cc in GEN:
    def _(s,mn,o,cc=cc):jump(s,'bc',imm(o[0]));return s.cond(cc)
    TABLE['b.'+cc]=_
@table('udf','brk')
def _(s,mn,o):jump(s,'trap');s.i.trap=f'{mn} {o[0]}';return ''
@table('svc')
def _(s,mn,o):return None
@table('mrs')
def _(s,mn,o):
    e={'tpidrro_el0':'port_tsd()','cntpct_el0':'port_ticks()','cntvct_el0':'port_ticks()','cntfrq_el0':'19200000ull','ctr_el0':'0x8444c004ull','fpcr':'c->fpcr','fpsr':'port_fpsr(c)'}.get(o[1])
    if o[1]=='nzcv':s.last=None;s.i.cc=True;e='(u64)N<<31|(u64)Z<<30|(u64)CF<<29|(u64)VF<<28'
    return s.w(o[0],e) if e else None
@table('msr')
def _(s,mn,o):
    v=s.r(o[1])
    if o[0]=='fpsr':return f'port_fpsr_put(c,(u32){v});'
    if o[0]=='fpcr':return f'port_fpcr(c,(u32){v});'
    if o[0]=='nzcv':s.i.fl=('gen',None,None,None);return f'{{u32 t=(u32)({v}>>28);IMMFL(t);}}'
    return None
# ---------- 浮点标量 ----------
FB={'fadd':'add','fsub':'sub','fmul':'mul','fdiv':'div','fnmul':'nmul','fmax':'max','fmin':'min','fmaxnm':'maxnm','fminnm':'minnm','fabd':'abd','frsqrts':'rsp'}
@table(*FB)
def _(s,mn,o):
    if isv(o[0]):return vbin(s,mn,o)
    t='f' if o[0][0]=='s' else 'd'
    if isv(o[2]):v,k,i=s.lane(o[2]);b=f'{v}.{FL[k]}[{i}]'      # fmul s0, s1, v2.s[1]
    else:b=s.fr(o[2])
    return s.fw(o[0],f'{FB[mn]}{t}({s.fr(o[1])},{b})')
@table('fmadd','fmsub','fnmadd','fnmsub')
def _(s,mn,o):
    t='f' if o[0][0]=='s' else 'd';n,m,a=[s.fr(x) for x in o[1:]]
    if mn in('fnmadd',):n=f'neg{t}({n})';a=f'neg{t}({a})'
    if mn=='fmsub':n=f'neg{t}({n})'
    if mn=='fnmsub':a=f'neg{t}({a})'
    return s.fw(o[0],f'ma{t}({a},{n},{m})')
RND={'frintp':'rp','frintm':'rm','frintz':'rz','frintn':'rn','frinta':'ra','frintx':'rx','frinti':'ri'}
F1={'fneg':'neg','fabs':'abs','fsqrt':'sqr',**RND}
@table(*F1)
def _(s,mn,o):
    if isv(o[0]):
        f,n,w=s.arr(o[0]);a=s.vr(o[1]);t='f' if f=='s' else 'd';return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{FL[f]}[i]={F1[mn]}{t}({a}.{FL[f]}[i]);{s.vw(o[0])}=r;}}'
    return s.fw(o[0],f'{F1[mn]}{"f" if o[0][0]=="s" else "d"}({s.fr(o[1])})')
@table('frsqrte')
def _(s,mn,o):
    if isv(o[0]):
        f,n,w=s.arr(o[0]);a=s.vr(o[1]);t='f' if f=='s' else 'd';return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{FL[f]}[i]=port_rsqrte{t}({a}.{FL[f]}[i]);{s.vw(o[0])}=r;}}'
    return s.fw(o[0],f'port_rsqrte{"f" if o[0][0]=="s" else "d"}({s.fr(o[1])})')
@table('fcmp','fcmpe')
def _(s,mn,o):
    t='float' if o[0][0]=='s' else 'double';A,Bv=s.setfl('fp',None,None,t);b='0' if o[1][0]=='#' else s.fr(o[1]);return f'{A}={s.fr(o[0])};{Bv}={b};@FL@'
@table('fccmp','fccmpe')
def _(s,mn,o):c=s.cond(o[3]);s.i.fl=('gen',None,None,None);return f'if({c})FCMPFL({s.fr(o[0])},{s.fr(o[1])});else IMMFL({imm(o[2])});'
@table('fcsel')
def _(s,mn,o):k=o[0][0];a,b=s.vr(o[1]),s.vr(o[2]);return s.sw(o[0],f'({s.cond(o[3])})?{a}.{k}[0]:{b}.{k}[0]')
@table('fcvt')
def _(s,mn,o):
    p=o[1][0]+o[0][0]
    if p=='sd':return s.fw(o[0],f'cvtsd({s.fr(o[1])})')
    if p=='ds':return s.fw(o[0],f'cvtds({s.fr(o[1])})')
    if p=='hs':return s.fw(o[0],f'port_h2f({s.vr(o[1])}.h[0])')
    if p=='sh':return s.sw(o[0],f'port_f2h({s.fr(o[1])})')
    return None
CV={'fcvtzs':'z','fcvtzu':'z','fcvtps':'p','fcvtpu':'p','fcvtms':'m','fcvtmu':'m','fcvtas':'a','fcvtau':'a','fcvtns':'n','fcvtnu':'n'}
@table(*CV)
def _(s,mn,o):
    S='i' if mn[-1]=='s' else 'u';R=CV[mn];fb=imm(o[2]) if len(o)>2 else 0
    def one(e,ft,W):
        t='f' if ft=='s' else 'd'
        if fb:e=f'({e}*{float(1<<fb)!r}{"f" if t=="f" else ""})'
        if R!='z':e=f'r{R}{t}({e})'
        return f'f2{S}{W}{t}({e})'
    if isv(o[0]):
        f,n,w=s.arr(o[0]);a=s.vr(o[1]);return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{f}[i]=(u{w}){one(f"{a}.{FL[f]}[i]",f,w)};{s.vw(o[0])}=r;}}'
    if isf(o[0]):k=o[0][0];return s.sw(o[0],f'(u{BITS[k]}){one(s.fr(o[1]),k,BITS[k])}')
    W=s.W(o[0]);return s.w(o[0],f'(u{W}){one(s.fr(o[1]),o[1][0],W)}')
@table('scvtf','ucvtf')
def _(s,mn,o):
    S='i' if mn[0]=='s' else 'u';fb=imm(o[2]) if len(o)>2 else 0
    def one(e,ft,W):
        C='float' if ft=='s' else 'double';e=f'({C})({S}{W}){e}';return f'{e}*{(1/(1<<fb))!r}{"f" if ft=="s" else ""}' if fb else e
    if isv(o[0]):
        f,n,w=s.arr(o[0]);a=s.vr(o[1]);return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{FL[f]}[i]={one(f"{a}.{f}[i]",f,w)};{s.vw(o[0])}=r;}}'
    if isf(o[1]):k=o[1][0];return s.fw(o[0],one(f'{s.vr(o[1])}.{k}[0]',o[0][0],BITS[k]))
    return s.fw(o[0],one(s.r(o[1]),o[0][0],s.W(o[1])))
@table('fmov')
def _(s,mn,o):
    d,a=o
    if a[0]=='#':
        v=float(a[1:])
        if isv(d):f,n,w=s.arr(d);return f'{s.vw(d)}=(V){{.{FL[f]}={{{",".join([repr(v)+("f" if f=="s" else "")]*n)}}}}};'
        return s.fw(d,repr(v)+('f' if d[0]=='s' else ''))
    if isv(d):v,k,i=s.lane(d);x=s.r(a);s.vw(d);return f'{v}.{k}[{i}]={x};'
    if isv(a):v,k,i=s.lane(a);return s.w(d,f'{v}.{k}[{i}]')
    if isf(d) and isf(a):return s.sw(d,f'{s.vr(a)}.{a[0]}[0]')
    if isf(d):return s.sw(d,s.r(a))
    return s.w(d,f'{s.vr(a)}.{a[0]}[0]')
# ---------- 向量 ----------
def vmov(s,o):
    d,a=o
    if isv(d) and '[' in d:
        v,k,i=s.lane(d)
        if isv(a):b,k2,j=s.lane(a);e=f'{b}.{k2}[{j}]'
        else:e=f'(u{BITS[k]}){s.r(a)}'
        s.vw(d);return f'{v}.{k}[{i}]={e};'
    if isv(a) and '[' in a:
        b,k,j=s.lane(a)
        if isf(d):return s.sw(d,f'{b}.{k}[{j}]')
        return s.w(d,f'{b}.{k}[{j}]')
    if isv(d):f,n,w=s.arr(d);a=s.vr(a);return f'{s.vw(d)}={a};' if n*w==128 else f'{s.vw(d)}=(V){{.d={{{a}.d[0]}}}};'
    return None
TABLE['ins']=lambda s,mn,o:vmov(s,o)
@table('umov')
def _(s,mn,o):b,k,j=s.lane(o[1]);return s.w(o[0],f'{b}.{k}[{j}]')
@table('smov')
def _(s,mn,o):b,k,j=s.lane(o[1]);W=s.W(o[0]);return s.w(o[0],f'(u{W})(i{BITS[k]}){b}.{k}[{j}]')
@table('dup')
def _(s,mn,o):
    if '[' in o[1]:b,k,j=s.lane(o[1]);e=f'{b}.{k}[{j}]'
    else:e=None
    if isf(o[0]):return s.sw(o[0],e)
    f,n,w=s.arr(o[0]);e=e or f'(u{w}){s.r(o[1])}';return f'{{u{w} t={e};V r=VZ;for(int i=0;i<{n};i++)r.{f}[i]=t;{s.vw(o[0])}=r;}}'
@table('movi','mvni')
def _(s,mn,o):
    if isf(o[0]):return s.sw(o[0],hx(imm(o[1])))
    f,n,w=s.arr(o[0]);v=imm(o[1])
    if len(o)>2:
        k=o[2].split();v=v<<imm(k[1]) if k[0]=='lsl' else (v+1<<imm(k[1]))-1
    if mn=='mvni':v=~v
    v&=(1<<w)-1;return f'{s.vw(o[0])}=(V){{.{f}={{{",".join([hx(v,64 if w==64 else 32)]*n)}}}}};'
def loop(s,d,expr,extra=''):
    """逐格算。expr(i 的写法) → 一格的值；结果先放 r，免得输入输出是同一个"""
    if isf(d):f,n=d[0],1
    else:f,n,w=s.arr(d)
    return f,n
VOP={'add':'{a}+{b}','sub':'{a}-{b}','mul':'{a}*{b}','and':'{a}&{b}','orr':'{a}|{b}','eor':'{a}^{b}','bic':'{a}&~{b}','orn':'{a}|~{b}'}
def vbin(s,mn,o):
    d=o[0]
    if isf(d):f,n,w=d[0],1,BITS[d[0]]
    else:f,n,w=s.arr(d)
    if mn in('bic','orr') and o[1][0]=='#':                # 和立即数
        v=imm(o[1])<<(imm(o[2].split()[1]) if len(o)>2 else 0);a=s.vr(d);v&=(1<<w)-1
        return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{f}[i]=(u{w})({a}.{f}[i]{"&~" if mn=="bic" else "|"}{hx(v)});{s.vw(d)}=r;}}'
    a,bo=s.vr(o[1]),o[2]
    ix='i'
    if '[' in bo:b,_,ix=s.lane(bo)
    else:b=s.vr(bo)
    if mn in FB:
        t='f' if f=='s' else 'd';return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{FL[f]}[i]={FB[mn]}{t}({a}.{FL[f]}[i],{b}.{FL[f]}[{ix}]);{s.vw(d)}=r;}}'
    e=VOP.get(mn)
    if e is None:return None
    e=e.format(a=f'{a}.{f}[i]',b=f'{b}.{f}[{ix}]');return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{f}[i]=(u{w})({e});{s.vw(d)}=r;}}'
@table('mla','mls','fmla','fmls')
def _(s,mn,o):
    d=o[0];f,n,w=s.arr(d) if isv(d) else (d[0],1,BITS[d[0]]);a,c=s.vr(o[1]),s.vr(d);ix='i'
    if '[' in o[2]:b,_,ix=s.lane(o[2])
    else:b=s.vr(o[2])
    if mn[0]=='f':
        t='f' if f=='s' else 'd';F=FL[f];x=f'{a}.{F}[i]';x=f'neg{t}({x})' if mn=='fmls' else x
        return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{F}[i]=ma{t}({c}.{F}[i],{x},{b}.{F}[{ix}]);{s.vw(d)}=r;}}'
    return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{f}[i]=(u{w})({c}.{f}[i]{"+" if mn=="mla" else "-"}{a}.{f}[i]*{b}.{f}[{ix}]);{s.vw(d)}=r;}}'
@table('bsl','bit','bif')
def _(s,mn,o):
    d,a,b=[s.vr(x) for x in o];n=2 if o[0].endswith('16b') else 1
    e={'bsl':'({d}.d[i]&{a}.d[i])|(~{d}.d[i]&{b}.d[i])','bit':'({d}.d[i]&~{b}.d[i])|({a}.d[i]&{b}.d[i])','bif':'({d}.d[i]&{b}.d[i])|({a}.d[i]&~{b}.d[i])'}[mn].format(d=d,a=a,b=b)
    return f'{{V r=VZ;for(int i=0;i<{n};i++)r.d[i]={e};{s.vw(o[0])}=r;}}'
def shp(s,d):return s.arr(d) if isv(d) else (d[0],1,BITS[d[0]])
CMPS={'cmeq':('u','=='),'cmhi':('u','>'),'cmhs':('u','>='),'cmgt':('i','>'),'cmge':('i','>='),'cmlt':('i','<'),'cmle':('i','<='),'fcmeq':('f','=='),'fcmgt':('f','>'),'fcmge':('f','>='),'fcmlt':('f','<'),'fcmle':('f','<=')}
@table(*CMPS)
def _(s,mn,o):
    f,n,w=shp(s,o[0]);k,q=CMPS[mn];F={'u':f,'i':SIGN[f],'f':FL.get(f)}[k];a=s.vr(o[1]);b='0' if o[2][0]=='#' else f'{s.vr(o[2])}.{F}[i]'
    return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{f}[i]={a}.{F}[i]{q}{b}?(u{w})~0ull:0;{s.vw(o[0])}=r;}}'
@table('cmtst')
def _(s,mn,o):f,n,w=shp(s,o[0]);a,b=s.vr(o[1]),s.vr(o[2]);return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{f}[i]={a}.{f}[i]&{b}.{f}[i]?(u{w})~0ull:0;{s.vw(o[0])}=r;}}'
VTWO={'smax':('S','a>b?a:b'),'smin':('S','a<b?a:b'),'umax':('U','a>b?a:b'),'umin':('U','a<b?a:b'),'uabd':('U','a>b?a-b:b-a'),'sabd':('S','a>b?a-b:b-a'),'uhadd':('U','(u64)a+b>>1'),'urhadd':('U','(u64)a+b+1>>1'),'shadd':('S','(i64)a+b>>1'),
      'sqadd':('S','sat((i128)a+b,W)'),'sqsub':('S','sat((i128)a-b,W)'),'uqadd':('U','usat((i128)a+b,W)'),'uqsub':('U','usat((i128)a-b,W)')}
@table(*VTWO)
def _(s,mn,o):
    f,n,w=shp(s,o[0]);k,e=VTWO[mn];F=SIGN[f] if k=='S' else f;t=('i' if k=='S' else 'u')+str(w);a,b=s.vr(o[1]),s.vr(o[2])
    return f'{{V r=VZ;for(int i=0;i<{n};i++){{{t} a={a}.{F}[i],b={b}.{F}[i];r.{f}[i]=(u{w})({e.replace("W",str(w))});}}{s.vw(o[0])}=r;}}'
@table('ushl','sshl')
def _(s,mn,o):
    f,n,w=shp(s,o[0]);a,b=s.vr(o[1]),s.vr(o[2]);F=f if mn[0]=='u' else SIGN[f];return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{f}[i]=(u{w}){mn}_({a}.{F}[i],(i8){b}.{f}[i],{w});{s.vw(o[0])}=r;}}'
def vun(s,mn,o):
    f,n,w=shp(s,o[0]);a=s.vr(o[1])
    if mn in('neg','mvn'):e=('0-' if mn=='neg' else '~')+f'{a}.{f}[i]'
    elif mn=='rbit':e=f'rbit32({a}.b[i])>>24'
    elif mn=='clz':e=f'clz32({a}.{f}[i])-{32-w}'
    elif mn in('rev64','rev32','rev16'):k=int(mn[3:])//w;e=f'{a}.{f}[i^{k-1}]'
    else:return None
    return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{f}[i]=(u{w})({e});{s.vw(o[0])}=r;}}'
@table('not')
def _(s,mn,o):return vun(s,'mvn',o)
@table('cnt','abs')
def _(s,mn,o):f,n,w=shp(s,o[0]);a=s.vr(o[1]);e=f'__builtin_popcount({a}.b[i])' if mn=='cnt' else f'({a}.{SIGN[f]}[i]<0?0-{a}.{f}[i]:{a}.{f}[i])';return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{f}[i]=(u{w})({e});{s.vw(o[0])}=r;}}'
SH={'shl':('u','a<<K'),'sshr':('i','K>=W?(a<0?-1:0):a>>K'),'ushr':('u','K>=W?0:a>>K'),'ssra':('i','a>>(K>=W?W-1:K)'),'usra':('u','K>=W?0:a>>K'),'urshr':('u','(u64)(((u128)a+((u128)1<<(K-1)))>>K)'),'srshr':('i','(i64)(((i128)a+((i128)1<<(K-1)))>>K)')}
@table(*SH)
def _(s,mn,o):
    f,n,w=shp(s,o[0]);a=s.vr(o[1]);K=imm(o[2]);k,e=SH[mn];F=f if k=='u' else SIGN[f];e=e.replace('W',str(w)).replace('K',str(K));acc=f'{s.vr(o[0])}.{f}[i]+' if mn[-2:]=='ra' else ''
    if K>=w:e={'u':'0','i':'a<0?-1:0'}[k]
    return f'{{V r=VZ;for(int i=0;i<{n};i++){{{k}{w} a={a}.{F}[i];r.{f}[i]=(u{w})({acc}(u{w})({e}));}}{s.vw(o[0])}=r;}}'
@table('sli','sri')
def _(s,mn,o):
    f,n,w=shp(s,o[0]);a,d=s.vr(o[1]),s.vr(o[0]);K=imm(o[2]);F=(1<<w)-1
    if mn=='sli':m=(F<<K)&F;e=f'({a}.{f}[i]<<{K})'
    else:m=F>>K;e=f'({a}.{f}[i]>>{K})' if K<w else '0'
    return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{f}[i]=(u{w})(({d}.{f}[i]&{hx(F&~m)})|({e}&{hx(m)}));{s.vw(o[0])}=r;}}'
# 加宽：低半边或（带 2 的）高半边
@table('sshll','ushll','sshll2','ushll2','sxtl','uxtl','sxtl2','uxtl2','shll','shll2')
def _(s,mn,o):
    f,n,w=s.arr(o[0]);sf,sn,sw_=s.arr(o[1]);a=s.vr(o[1]);k=imm(o[2]) if len(o)>2 else 0;off=n if mn[-1]=='2' else 0;F=SIGN[sf] if mn[0]=='s' and mn[:4]!='shll' else sf
    return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{f}[i]=(u{w})((u{w})({"i" if F!=sf else "u"}{w}){a}.{F}[i+{off}]<<{k});{s.vw(o[0])}=r;}}'
LONG={'mull':'{x}*{y}','mlal':'{d}+{x}*{y}','mlsl':'{d}-{x}*{y}','addl':'{x}+{y}','subl':'{x}-{y}','abdl':'{x}>{y}?{x}-{y}:{y}-{x}'}
def vlong(s,mn,o):
    sg=mn[0];m=mn[1:];hi=m.endswith('2');m=m.rstrip('2');f,n,w=s.arr(o[0]);sf,sn,sw_=ARR[re.sub(r'\[.*','',o[1].split('.')[1])];a=s.vr(o[1]);off=n if hi else 0;F=SIGN[sf] if sg=='s' else sf;t=('i' if sg=='s' else 'u')+str(w);iy=f'i+{off}'
    if '[' in o[2]:b,_,iy=s.lane(o[2])
    else:b=s.vr(o[2])
    dd=f'{s.vr(o[0])}.{f}[i]' if '{d}' in LONG[m] else ''
    return f'{{V r=VZ;for(int i=0;i<{n};i++){{{t} x={a}.{F}[i+{off}],y={b}.{F}[{iy}];r.{f}[i]=(u{w})({LONG[m].format(x="x",y="y",d=dd)});}}{s.vw(o[0])}=r;}}'
for g in 'su':
    for m in LONG:
        for t in('','2'):
            if g+m+t not in TABLE:TABLE[g+m+t]=vlong
@table('uaddw','saddw','uaddw2','saddw2','usubw','ssubw','usubw2','ssubw2')
def _(s,mn,o):
    f,n,w=s.arr(o[0]);sf,_,sw_=s.arr(o[2]);a,b=s.vr(o[1]),s.vr(o[2]);off=n if mn[-1]=='2' else 0;F=SIGN[sf] if mn[0]=='s' else sf
    return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{f}[i]=(u{w})({a}.{f}[i]{"+" if "add" in mn else "-"}(u{w})({"i" if mn[0]=="s" else "u"}{w}){b}.{F}[i+{off}]);{s.vw(o[0])}=r;}}'
# 收窄：带 2 的写高半边、低半边不动
NARR={'xtn':('u','a'),'shrn':('u','a>>K'),'rshrn':('u','a+R>>K'),'sqxtn':('i','sat(a,N)'),'uqxtn':('u','usat(a,N)'),'sqxtun':('i','usat(a,N)'),'sqshrn':('i','sat(a>>K,N)'),'sqrshrn':('i','sat(((i128)a+R)>>K,N)'),'uqshrn':('u','usat(a>>K,N)'),'uqrshrn':('u','usat(((i128)a+R)>>K,N)'),'sqshrun':('i','usat(a>>K,N)'),'sqrshrun':('i','usat(((i128)a+R)>>K,N)')}
def vnarrow(s,mn,o):
    hi=mn.endswith('2');k,e=NARR[mn.rstrip('2')];f,n,w=shp(s,o[0]);sf=o[1].split('.')[1][-1] if isv(o[1]) else o[1][0];W=BITS[sf];a=s.vr(o[1]);K=imm(o[2]) if len(o)>2 else 0;cnt=n//2 if hi else n;off=cnt if hi else 0
    e=re.sub(r'\bN\b',str(w),re.sub(r'\bR\b',f'((i{W})1<<{K-1})' if K else '0',re.sub(r'\bK\b',str(K),e)));F=sf if k=='u' else SIGN[sf];init=s.vr(o[0]) if hi else 'VZ'
    return f'{{V r={init};for(int i=0;i<{cnt};i++){{{k}{W} a={a}.{F}[i];r.{f}[i+{off}]=(u{w})({e});}}{s.vw(o[0])}=r;}}'
for m in NARR:TABLE[m]=vnarrow;TABLE[m+'2']=vnarrow
@table('fcvtl','fcvtl2')
def _(s,mn,o):
    f,n,w=s.arr(o[0]);a=s.vr(o[1]);off=n if mn[-1]=='2' else 0
    e=f'cvtsd({a}.f[i+{off}])' if f=='d' else f'port_h2f({a}.h[i+{off}])';return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{FL[f]}[i]={e};{s.vw(o[0])}=r;}}'
@table('fcvtn','fcvtn2')
def _(s,mn,o):
    f,n,w=s.arr(o[0]);a=s.vr(o[1]);hi=mn[-1]=='2';c=n//2 if hi else n;off=c if hi else 0;init=s.vr(o[0]) if hi else 'VZ'
    e=f'r.f[i+{off}]=cvtds({a}.g[i])' if f=='s' else f'r.h[i+{off}]=port_f2h({a}.f[i])';return f'{{V r={init};for(int i=0;i<{c};i++){e};{s.vw(o[0])}=r;}}'
# 横着合成一个
ACR={'addv':('u','t+x'),'smaxv':('i','x>t?x:t'),'umaxv':('u','x>t?x:t'),'sminv':('i','x<t?x:t'),'uminv':('u','x<t?x:t')}
@table(*ACR)
def _(s,mn,o):f,n,w=s.arr(o[1]);a=s.vr(o[1]);k,e=ACR[mn];F=f if k=='u' else SIGN[f];return f'{{{k}{w} t={a}.{F}[0];for(int i=1;i<{n};i++){{{k}{w} x={a}.{F}[i];t=({k}{w})({e});}}{s.sw(o[0],f"(u{w})t")}}}'
@table('uaddlv','saddlv')
def _(s,mn,o):f,n,w=s.arr(o[1]);a=s.vr(o[1]);F=f if mn[0]=='u' else SIGN[f];return f'{{i64 t=0;for(int i=0;i<{n};i++)t+={a}.{F}[i];{s.sw(o[0],f"(u{BITS[o[0][0]]})t")}}}'
@table('fmaxnmv','fminnmv','fmaxv','fminv')
def _(s,mn,o):a=s.vr(o[1]);g=mn[1:-1];return s.fw(o[0],f'{g}f({g}f({a}.f[0],{a}.f[1]),{g}f({a}.f[2],{a}.f[3]))')
@table('faddp','addp','fmaxp','fminp','fmaxnmp','fminnmp','smaxp','umaxp','sminp','uminp')
def _(s,mn,o):
    g=mn[1:-1] if mn!='addp' else 'add'
    if len(o)==2:
        f,n,w=s.arr(o[1]);a=s.vr(o[1])
        if mn[0]=='f':return s.fw(o[0],f'{g}{"f" if f=="s" else "d"}({a}.{FL[f]}[0],{a}.{FL[f]}[1])')
        return s.sw(o[0],f'{a}.{f}[0]+{a}.{f}[1]')
    f,n,w=s.arr(o[0]);a,b=s.vr(o[1]),s.vr(o[2]);h=n//2;F=FL[f] if mn[0]=='f' else SIGN[f] if mn[0]=='s' else f
    def e(v):
        x,y=f'{v}.{F}[2*i]',f'{v}.{F}[2*i+1]'
        return f'{g}{"f" if f=="s" else "d"}({x},{y})' if mn[0]=='f' else f'(u{w})({x}+{y})' if mn=='addp' else f'({x}{">" if "max" in mn else "<"}{y}?{x}:{y})'
    return f'{{V r=VZ;for(int i=0;i<{h};i++){{r.{F}[i]={e(a)};r.{F}[i+{h}]={e(b)};}}{s.vw(o[0])}=r;}}'
@table('uaddlp','saddlp','uadalp','sadalp')
def _(s,mn,o):
    f,n,w=s.arr(o[0]);sf,_,_2=s.arr(o[1]);a=s.vr(o[1]);k='u' if mn[0]=='u' else 'i';F=sf if k=='u' else SIGN[sf];acc=f'{s.vr(o[0])}.{f}[i]+' if 'dalp' in mn else ''
    return f'{{V r=VZ;for(int i=0;i<{n};i++)r.{f}[i]=(u{w})({acc}(u{w})(({k}{w}){a}.{F}[2*i]+({k}{w}){a}.{F}[2*i+1]));{s.vw(o[0])}=r;}}'
@table('ext')
def _(s,mn,o):n=s.arr(o[0])[1];a,b=s.vr(o[1]),s.vr(o[2]);k=imm(o[3]);return f'{{V r=VZ;for(int i=0;i<{n};i++)r.b[i]=i+{k}<{n}?{a}.b[i+{k}]:{b}.b[i+{k}-{n}];{s.vw(o[0])}=r;}}'
@table('zip1','zip2','uzp1','uzp2','trn1','trn2')
def _(s,mn,o):
    f,n,w=s.arr(o[0]);a,b=s.vr(o[1]),s.vr(o[2]);h=n//2;p=int(mn[3])-1
    e={'zip':f'r.{f}[2*i]={a}.{f}[i+{p*h}];r.{f}[2*i+1]={b}.{f}[i+{p*h}];','uzp':f'r.{f}[i]={a}.{f}[2*i+{p}];r.{f}[i+{h}]={b}.{f}[2*i+{p}];','trn':f'r.{f}[2*i]={a}.{f}[2*i+{p}];r.{f}[2*i+1]={b}.{f}[2*i+{p}];'}[mn[:3]]
    return f'{{V r=VZ;for(int i=0;i<{h};i++){{{e}}}{s.vw(o[0])}=r;}}'
def regs(o):return [x.strip() for x in o[1:o.index('}')].split(',')]
@table('tbl','tbx')
def _(s,mn,o):
    n=s.arr(o[0])[1];t=[s.vr(x) for x in regs(o[1])];b=s.vr(o[2]);init=s.vr(o[0]) if mn=='tbx' else 'VZ'
    return f'{{V r={init},t[{len(t)}]={{{",".join(t)}}};for(int i=0;i<{n};i++){{u8 k={b}.b[i];if(k<{16*len(t)})r.b[i]=t[k>>4].b[k&15];else{"{}" if mn=="tbx" else " r.b[i]=0;"}}}'+(f'if({n}<16)r.d[1]=0;')+f'{s.vw(o[0])}=r;}}'
def vmem(s,mn,o):
    """ld1–ld4、st1–st4、ld1r 这一族"""
    L=regs(o[0]);ld=mn[0]=='l';rep=mn.endswith('r') and mn!='str';k=int(mn[2]);idx=re.search(r'\}\[(\d+)\]',o[0]);a,pre,post,st=s.addr(o,1)
    if not pre:pre=f'u64 A={a};'
    out=[]
    if idx or rep:
        f=L[0].split('.')[1];q=ARR.get(f);f=q[0] if q else f;w=BITS[f]//8
        for j,r in enumerate(L):
            if rep:n=q[1];out.append(f'{{u{w*8} t=LD{w*8}(A+{j*w});V r=VZ;for(int i=0;i<{n};i++)r.{f}[i]=t;{s.vw(r)}=r;}}')
            elif ld:v=s.vr(r);s.vw(r);out.append(f'{v}.{f}[{idx[1]}]=LD{w*8}(A+{j*w});')
            else:out.append(f'LD{w*8}(A+{j*w})={s.vr(r)}.{f}[{idx[1]}];')
    else:
        f,n,wb=ARR[L[0].split('.')[1]];w=wb//8;sz=n*w
        if k==1:
            for j,r in enumerate(L):
                if ld:out.append(f'{s.vw(r)}=LD128(A+{j*16});' if sz==16 else f'{s.vw(r)}=(V){{.d={{LD64(A+{j*8})}}}};')
                else:out.append(f'ST128(A+{j*16},{s.vr(r)});' if sz==16 else f'LD64(A+{j*8})={s.vr(r)}.d[0];')
        else:
            if ld:out.append(f'V t[{k}]={{0}};for(int i=0;i<{n};i++)for(int j=0;j<{k};j++)t[j].{f}[i]=LD{wb}(A+(i*{k}+j)*{w});'+''.join(f'{s.vw(r)}=t[{j}];' for j,r in enumerate(L)))
            else:out.append(f'V t[{k}]={{{",".join(s.vr(r) for r in L)}}};for(int i=0;i<{n};i++)for(int j=0;j<{k};j++)LD{wb}(A+(i*{k}+j)*{w})=t[j].{f}[i];')
    return f'{{{pre}{"".join(out)}{post}}}'
for k in '1234':TABLE['ld'+k]=vmem;TABLE['st'+k]=vmem;TABLE[f'ld{k}r']=vmem
# ---------- 加密、校验 ----------
@table('aese','aesd')
def _(s,mn,o):e=f'port_aes({s.vr(o[0])},{s.vr(o[1])},{int(mn=="aesd")})';return f'{s.vw(o[0])}={e};'
@table('aesmc','aesimc')
def _(s,mn,o):e=f'port_mc({s.vr(o[1])},{int(mn=="aesimc")})';return f'{s.vw(o[0])}={e};'
@table('sha256h','sha256h2')
def _(s,mn,o):e=f'port_sha256h({s.vr(o[0])},{s.vr(o[1])},{s.vr(o[2])},{int(mn[-1]=="2")})';return f'{s.vw(o[0])}={e};'
@table('sha256su0')
def _(s,mn,o):e=f'port_sha256su0({s.vr(o[0])},{s.vr(o[1])})';return f'{s.vw(o[0])}={e};'
@table('sha256su1')
def _(s,mn,o):e=f'port_sha256su1({s.vr(o[0])},{s.vr(o[1])},{s.vr(o[2])})';return f'{s.vw(o[0])}={e};'
@table('sha1c','sha1p','sha1m')
def _(s,mn,o):e=f'port_sha1({s.vr(o[0])},{s.vr(o[1])}.s[0],{s.vr(o[2])},{"cpm".index(mn[-1])})';return f'{s.vw(o[0])}={e};'
@table('sha1h')
def _(s,mn,o):return s.sw(o[0],f'ror32({s.vr(o[1])}.s[0],2)')
@table('sha1su0')
def _(s,mn,o):e=f'port_sha1su0({s.vr(o[0])},{s.vr(o[1])},{s.vr(o[2])})';return f'{s.vw(o[0])}={e};'
@table('sha1su1')
def _(s,mn,o):e=f'port_sha1su1({s.vr(o[0])},{s.vr(o[1])})';return f'{s.vw(o[0])}={e};'
@table('pmull','pmull2')
def _(s,mn,o):
    k=int(mn[-1]=='2');a,b=s.vr(o[1]),s.vr(o[2]);return f'{s.vw(o[0])}=port_pmull{"" if o[0].endswith("1q") else "8"}({a}.d[{k}],{b}.d[{k}]);'
