"""数字串：每个目标文件里的常量字符串（@"…"）在链好的程序里还在不在、指没指对。x86 上链接器合错过一回，一千多句字串了位，画面、日志都不报错。"""
import struct
def strings(f):
    """目标文件里每个常量字符串最终指到哪段字：按重定位解"""
    d=open(f,'rb').read();n=struct.unpack_from('<I',d,16)[0];o=32;S=[];sy=None
    for _ in range(n):
        c,z=struct.unpack_from('<II',d,o)
        if c==0x19:
            k=struct.unpack_from('<I',d,o+64)[0]
            for i in range(k):
                q=o+72+80*i;S.append((d[q:q+16].rstrip(b'\0').decode(),*struct.unpack_from('<QQIIII',d,q+32)))
        if c==2:sy=struct.unpack_from('<IIII',d,o+8)
        o+=z
    if not sy:return []
    so,ns,st,_=sy;sym=[struct.unpack_from('<IBBHQ',d,so+16*i) for i in range(ns)];R=[]
    for name,addr,size,off,al,ro,nr in S:
        if name!='__cfstring':continue
        rel={}
        for i in range(nr):
            a,b=struct.unpack_from('<iI',d,ro+8*i);rel[a]=b
        for k in range(size//32):
            isa,fl,p,L=struct.unpack_from('<QQQQ',d,off+32*k);b=rel.get(32*k+16)
            if b is None:R.append((k,None));continue
            e=b>>27&1;x=b&0xffffff
            if e:t=sym[x][4]+p
            else:t=p
            sec=next((s for s in S if s[1]<=t<s[1]+s[2]),None)
            if not sec:R.append((k,'?'));continue
            q=sec[3]+t-sec[1];u=fl&0x10 
            R.append((k,d[q:q+2*L].decode('utf-16le','replace') if sec[0]=='__ustring' else d[q:q+L].decode('utf-8','replace')))
    return R
def final(f,arch=None):
    d=open(f,'rb').read();n=struct.unpack_from('<I',d,16)[0];o=32;seg=[];sec=[]
    for _ in range(n):
        c,z=struct.unpack_from('<II',d,o)
        if c==0x19:
            va,vs,fo,fs=struct.unpack_from('<QQQQ',d,o+24);k=struct.unpack_from('<I',d,o+64)[0];seg.append((va,vs,fo))
            for i in range(k):
                q=o+72+80*i;sec.append((d[q:q+16].rstrip(b'\0').decode(),*struct.unpack_from('<QQI',d,q+32)))
        o+=z
    at=lambda a:next(fo+a-va for va,vs,fo in seg if va<=a<va+vs);base=next(va for va,vs,fo in seg if fo==0 and vs and va)
    R=[]
    for name,a,s,off in sec:
        if name!='__cfstring':continue
        for k in range(s//32):
            isa,fl,p,L=struct.unpack_from('<QQQQ',d,off+32*k);t=base+(p&0xfffffffff);q=at(t);w=next(x[0] for x in sec if x[1]<=t<x[1]+x[2]);R.append(d[q:q+2*L].decode('utf-16le','replace') if w=='__ustring' else d[q:q+L].decode('utf8','replace'))
    return R
def lost(program,objects):
    """回（成品里几种，丢了哪些）"""
    have={x for o in objects for _,x in strings(o)};got=set(final(program));return len(got),sorted(map(str,have-got))
