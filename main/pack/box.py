"""写素材箱（.pack）。格式说明在 交接/素材格式.md，读取端是同目录的 pack.h。
贴图编码用 Xcode 自带 TextureConverter 里 ARM 官方的 ASTC 编码器：同样大小，误差比系统 libate 小 6 dB。"""
import ctypes as C,json,os,struct,subprocess,tempfile
from pathlib import Path
import numpy as np
BYTES,R8,RGBA8,ASTC4,ASTC5,ASTC6,ASTC8=range(7)
BLOCK={ASTC4:4,ASTC5:5,ASTC6:6,ASTC8:8}
_Z=C.CDLL('/usr/lib/libcompression.dylib')
for n in ('compression_encode_buffer','compression_decode_buffer'):
    f=getattr(_Z,n);f.restype=C.c_size_t;f.argtypes=[C.c_void_p,C.c_size_t,C.c_char_p,C.c_size_t,C.c_void_p,C.c_int]
def squeeze(b):
    b=bytes(b);o=C.create_string_buffer(len(b)+4096);n=_Z.compression_encode_buffer(o,len(b),b,len(b),None,0x801)
    return o.raw[:n] if 0<n<len(b) else b
def unsqueeze(b,raw):
    if len(b)==raw:return bytes(b)
    o=C.create_string_buffer(raw);assert _Z.compression_decode_buffer(o,raw,bytes(b),len(b),None,0x801)==raw;return o.raw
def sift(raw,row):
    """4 字节整数排成的表，一行 row 个：换成和上一行的差，再按字节位分开放。不丢东西，只是好压；pack.h 的 pack_read 还原。"""
    v=np.frombuffer(raw,'<u4').reshape(-1,row);d=v.copy();d[1:]-=v[:-1];return np.frombuffer(d.tobytes(),np.uint8).reshape(-1,row,4).transpose(1,2,0).tobytes()
HALF=1<<31                                                  # 一行几个那一项加上它：表里是 2 字节的数（走位表的半精度小数），其余一样
def sift2(raw,row):
    v=np.frombuffer(raw,'<u2').reshape(-1,row);d=v.copy();d[1:]-=v[:-1];return np.frombuffer(d.tobytes(),np.uint8).reshape(-1,row,2).transpose(1,2,0).tobytes()
def unsift2(raw,row):return np.cumsum(np.frombuffer(np.frombuffer(raw,np.uint8).reshape(row,2,-1).transpose(2,0,1).tobytes(),'<u2').reshape(-1,row),0,'<u2').tobytes()
def unsift(raw,row):return np.cumsum(np.frombuffer(np.frombuffer(raw,np.uint8).reshape(row,4,-1).transpose(2,0,1).tobytes(),'<u4').reshape(-1,row),0,'<u4').tobytes()
def write(path,fmt,w,h,parts):
    """parts: [(标签, x, y, w, h, 原始字节[, 一行几个整数])]。数据段（BYTES）的 x y w h 填 0；写了最后一项就先 sift；最后一项是 None 就原样存不压，给 pack_peek 直接指。先写临时文件再换名，半截文件不会被读到。"""
    body=[];off=32+40*len(parts);at=0;table=b''
    for tag,x,y,pw,ph,raw,*row in parts:
        row=row[0] if row else 0;keep=row is None;row=row or 0;z=bytes(raw) if keep else squeeze(sift2(raw,row^HALF) if row&HALF else sift(raw,row) if row else raw);table+=struct.pack('<QQIIIHHHHI',off,at,len(z),len(raw),tag,x,y,pw,ph,row);body.append(z);off+=len(z);at+=len(raw)
    t=Path(f'{path}.part')
    with t.open('wb') as f:f.write(struct.pack('<4sIIIIIQ',b'UW4P',1,fmt,w,h,len(parts),at)+table);f.writelines(body)
    t.replace(path);return off
def read(path):
    b=Path(path).read_bytes();m,v,fmt,w,h,n,raw=struct.unpack_from('<4sIIIIIQ',b);assert (m,v)==(b'UW4P',1),path
    out=[]
    for i in range(n):
        off,at,ln,rw,tag,x,y,pw,ph,row=struct.unpack_from('<QQIIIHHHHI',b,32+40*i);z=unsqueeze(b[off:off+ln],rw);out.append((tag,x,y,pw,ph,unsift2(z,row^HALF) if row&HALF else unsift(z,row) if row else z))
    return fmt,w,h,out
def shave(src,dst):
    """带小图的贴图箱子，去掉最大的一级：1024 的变 512。不重编，画面和本来就读到那一级时一模一样"""
    fmt,w,h,parts=read(src);write(dst,fmt,w//2,h//2,[(p[0]-65536,*p[1:6]) for p in parts if p[0]>>16])
class Ledger:
    """记着每个箱子是照哪份原件装的（大小、时间）。对不上就要重装：只比谁新会漏掉“原件换成时间更早的一份”。"""
    def __init__(s,path):s.path=Path(path);s.old=json.loads(s.path.read_text()) if s.path.exists() else {};s.new=dict(s.old)
    def fresh(s,box_,src,how=''):
        """box_ 照 src 这几份原件、how 这个做法装过，且原件没动过"""
        k=os.path.relpath(Path(box_).resolve(),s.path.resolve().parents[1]);v=[[f.stat().st_size,f.stat().st_mtime_ns] for f in src]+[how];s.new[k]=v;return Path(box_).exists() and s.old.get(k)==v
    def save(s):s.path.write_text(json.dumps(s.new,indent=0))
# ---- ASTC：每 b×b 像素一块，一块 16 字节 ----
def _ktx(path,a):
    h,w=a.shape[:2];Path(path).write_bytes(b'\xabKTX 11\xbb\r\n\x1a\n'+struct.pack('<13I',0x04030201,0x1401,1,0x1908,0x8058,0x1908,w,h,0,0,1,1,0)+struct.pack('<I',a.nbytes)+a.tobytes())
def _load(path):
    b=Path(path).read_bytes();o=64+struct.unpack_from('<I',b,60)[0];n=struct.unpack_from('<I',b,o)[0];return b[o+4:o+4+n]
def _tool(*a):
    r=subprocess.run(['xcrun','TextureConverter',*a],capture_output=True,text=True)
    if r.returncode:raise RuntimeError(r.stdout+r.stderr)
def astc(a,b=4,quality='Highest'):
    """a：H×W×4 uint8，宽高是 b 的倍数。返回 ASTC b×b 字节。四个通道同样要紧，透明度照原样存。"""
    a=np.ascontiguousarray(a);h,w=a.shape[:2];assert w%b==0 and h%b==0 and a.dtype==np.uint8
    with tempfile.TemporaryDirectory() as d:
        _ktx(d+'/i.ktx',a);_tool('--max_mipmaps=1','--alpha_mode=Preserve','--channel_weighting=Linear',f'--compression_format=ASTC{b}x{b}','--compression_quality='+quality,'--compressor=ARM','--output='+d+'/o.ktx',d+'/i.ktx');z=_load(d+'/o.ktx')
    assert len(z)==w//b*(h//b)*16;return z
def unastc(z,w,h,b=4):
    with tempfile.TemporaryDirectory() as d:
        Path(d+'/i.ktx').write_bytes(b'\xabKTX 11\xbb\r\n\x1a\n'+struct.pack('<13I',0x04030201,0,1,0,{4:0x93B0,5:0x93B2,6:0x93B4,8:0x93B7}[b],0x1908,w,h,0,0,1,1,0)+struct.pack('<I',len(z))+z)
        _tool('--mode=decompress','--decompressor=ARM','--decompression_format=RGBA8','--output='+d+'/o.ktx',d+'/i.ktx');return np.frombuffer(_load(d+'/o.ktx'),np.uint8).reshape(h,w,4)
def flat(v):
    """一整块同一个颜色，存的是原值，解出来一个字节都不差（ASTC 的 void-extent 块）。v：4 个 0–255。"""
    return b'\xfc\xfd\xff\xff\xff\xff\xff\xff'+struct.pack('<4H',*(int(x)*257 for x in v))
