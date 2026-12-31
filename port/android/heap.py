#!/usr/bin/env python3
"""普通内存的账：大块是谁要的。heap.py 文件（am dumpheap -n 出来的那份）[几行]。显存另见 mem.py。
模拟器把“处理器能写的显存”也记成驱动要的普通内存（libvulkan、vulkan.ranchu 那几条），真机不会算两份"""
import collections,re,sys
import apk
def main(f,top=30):
    t=open(f,errors='replace').read();M=[];lib=0
    for m in re.finditer(r'^([0-9a-f]+)-([0-9a-f]+) (\S+) ([0-9a-f]+) \S+ \d+ +(\S.*)$',t,re.M):M.append((int(m[1],16),int(m[2],16),int(m[4],16),m[5]))
    M.sort();vo=[x for x in M if 'libvoyage' in x[3] or x[3].endswith('.apk')]
    import bisect;B=[x[0] for x in M]
    def at(a):
        i=bisect.bisect_right(B,a)-1
        return M[i] if i>=0 and a<M[i][1] else None
    R=[]
    for m in re.finditer(r'^z (\d) +sz +(\d+) +num +(\d+) +bt (.*)$',t,re.M):R.append((int(m[2])*int(m[3]),int(m[3]),[int(x,16) for x in m[4].split()]))
    # 库都不解出来，直接从安装包里映射：同一个安装包里的几个库，靠各自第一段的地址分
    names=re.findall(r'(\S+\.so)',t);want=set()
    segs=[x for x in M if x[3].endswith('base.apk')];libs=apk_libs();own={}
    for lo,hi,off,p in segs:
        for n,a,b in libs:
            if a<=off<b:own[lo]=(n,a)
    def who(a):
        s=at(a)
        if not s:return ('?',a)
        if s[0] in own:
            n,a0=own[s[0]];return (n,s[2]-a0+a-s[0])
        return (s[3].split('/')[-1],a-s[0]+s[2])
    F=sorted({who(a-4) for _,_,bt in R for a in bt});V=[f'{o:x}' for n,o in F if n=='libvoyage.so'];V=[v for v in V]
    N=dict(zip(V,vma(V)));C=collections.Counter();K=collections.Counter()
    for n,k,bt in R:
        L=[]
        for a in bt:
            m,o=who(a-4);s=N.get(f'{o:x}') if m=='libvoyage.so' else m
            if s and (not L or L[-1]!=s):L.append(s)
        L=[x.replace(':0:','').split(':0')[0][:52] for x in L if not re.search('libc.so|libc_malloc|operator new|std::|__split|linker|^\\?',x)][:5];C[' ← '.join(L)]+=n;K[' ← '.join(L)]+=k
    drv=sum(n for w,n in C.items() if re.match(r'vulkan|libvulkan|libOpengl|libEGL|libGLES|lib_renderControl|libgfxstream',w));print(f'合计 {sum(C.values())/1e6:.0f} MB，{sum(K.values())} 块；其中模拟器驱动 {drv/1e6:.0f}，游戏自己 {(sum(C.values())-drv)/1e6:.0f}')
    for w,n in C.most_common(top):print(f'{n/1e6:7.1f} MB ×{K[w]:<4d} {w}')
def apk_libs():
    import struct,zipfile;f=open(apk.C.GEN/'小航海时代.apk','rb');o=[]
    for i in zipfile.ZipFile(f).infolist():
        if i.filename.endswith('.so'):f.seek(i.header_offset);n,e=struct.unpack('<HH',f.read(30)[26:30]);a=i.header_offset+30+n+e;o.append((i.filename.split('/')[-1],a,a+i.file_size))
    return o
def vma(V):
    """文件里的位置 → 装载后的位置 → 名字"""
    import subprocess as sp;so=apk.U.OUT/'libvoyage.so';r=sp.run([str(apk.C.NDK/'llvm-readelf'),'-lW',str(so)],capture_output=True,text=True).stdout;P=[[int(x,16) for x in l.split()[1:6]] for l in r.splitlines() if l.strip().startswith('LOAD')]
    def up(o):
        for off,va,_,fs,_ in P:
            if off<=o<off+fs:return va+o-off
        return o
    return apk.names([hex(up(int(v,16))) for v in V],so) if V else []
if __name__=='__main__':main(sys.argv[1],*map(int,sys.argv[2:3]))
