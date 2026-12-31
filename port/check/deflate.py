"""解压那份（port/win/inc/compression.h）对账：全部奥义编排、图、遮片，和 Python 的 zlib 逐字节比；再造随机的，三种块、截短的、坏的都喂。deflate.py"""
import ctypes,json,random,subprocess as sp,sys,tempfile,time,zlib
from pathlib import Path
R=Path(__file__).resolve().parents[2];M=R/'main/melee';T=Path(tempfile.mkdtemp());c=T/'d.cpp'
c.write_text('#include "%s"\nextern "C" size_t go(uint8_t*o,size_t n,const uint8_t*s,size_t m){return deflate_open(o,n,s,m);}'%(R/'port/win/inc/compression.h'))
sp.run(['clang++','-O2','-shared','-o',str(T/'d.so'),str(c)],check=True);go=ctypes.CDLL(str(T/'d.so')).go;go.restype=ctypes.c_size_t
def mine(s,n):o=ctypes.create_string_buffer(n+16);o.raw=b'\xaa'*(n+16);k=go(o,ctypes.c_size_t(n),s,ctypes.c_size_t(len(s)));assert o.raw[n:]==b'\xaa'*16,'写过界';return o.raw[:k]
n=bad=size=0;a=b=0.
def one(s,raw=None):
    global n,bad,size,a,b
    t=time.perf_counter();w=zlib.decompressobj(-15).decompress(s);a+=time.perf_counter()-t;t=time.perf_counter();g=mine(s,len(w));b+=time.perf_counter()-t;n+=1;size+=len(w);bad+=g!=w or (raw is not None and len(w)!=raw)
for f in sorted((M/'spell').glob('*.spell')):
    d=f.read_bytes();k=int.from_bytes(d[:4],'little');h=json.loads(d[4:4+k]);B=d[4+k:];L=[q['at'] for q in h['blobs']]+h.get('swarms',[])
    for s in h['shots']:
        for q in s:L+=[q['lens'],*q['frames']]
    for x in L:one(B[x[0]:x[0]+x[1]],x[2])
print('奥义编排',n,'段');m=n
for f in sorted((M/'spell/pics').iterdir()):
    if f.is_file() and f.suffix!='.webp':
        try:one(f.read_bytes())
        except zlib.error:pass
print('奥义的图',n-m,'张');m=n;r=random.Random(5)
for i in range(3000):
    q=r.choice((0,1,40,5000,70000));raw=bytes(r.choices(range(r.choice((1,3,256))),k=q)) if q else b'';z=zlib.compressobj(r.choice((0,1,6,9)),zlib.DEFLATED,-15,9,r.choice((zlib.Z_DEFAULT_STRATEGY,zlib.Z_FIXED,zlib.Z_HUFFMAN_ONLY)));s=z.compress(raw)+z.flush();one(s,len(raw));g=mine(s,len(raw)//2);bad+=g!=raw[:len(raw)//2]
    t=bytearray(s)
    if t:t[r.randrange(len(t))]^=1<<r.randrange(8);mine(bytes(t),len(raw)+9);mine(bytes(s[:r.randrange(len(s))]),len(raw))
print('随机造的',n-m,'段，另各喂一回截短、改坏的，没越界');print(f'共 {n} 段 {size/1e6:.0f} MB，不同 {bad}；zlib {size/1e6/a:.0f} MB/秒，这份 {size/1e6/b:.0f} MB/秒');sys.exit(bad>0)
