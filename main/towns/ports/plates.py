"""城镇的两个原版图包换成占位：底图包 TownGrp、招牌包 mappoint。

城镇画面全由我们画，原程序只拿它们当记号：进了哪张底图、哪块招牌摆在哪，都按图号认（ui/logbook/bridge.c 的来历账），不看画面。
底图是往一张整屏画布上贴的，缩成 8×8 的空图也照样认得出。招牌不行：原程序照图的尺寸摆牌子，缩了整块牌子就没了，
所以招牌和其余小图只抽空内容、留着尺寸。进城少读 118 MB，占用少约 360 MB。
换城镇底图、天气、行人都不用再跑它；只有原包变了才要。

plates.py           重写 towns/romfs 里的两个包
plates.py --check   核对两个包里一张原版图都没有
"""
import struct,sys
from pathlib import Path
towns=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(towns.parents[1]/'界面'))
import 包
PACKS={'TownGrp':(1920,1080),'mappoint':None}               # 包名 → 哪种尺寸的图可以缩小

def blank(name,big):
    file,raw=包.原包(name);items=包.条目(raw);base,n=struct.unpack_from('<II',raw,12)
    at=[base+struct.unpack_from('<I',raw,base+4*i)[0] for i in range(n)]+[len(raw)]
    out=bytearray(raw[:base+4*n])
    for i,(p,fmt,w,h) in enumerate(items):
        head=bytearray(raw[at[i]:p])
        if (w,h)==big:
            w=h=8;head[2]=0x33                              # 宽高的对数，和后面的实际宽高一起改
            struct.pack_into('<II',head,20,w,h)
        struct.pack_into('<I',out,base+4*i,len(out)-base)
        out+=head+bytes(包.长(fmt,w,h))
    struct.pack_into('<I',out,8,len(out))
    return file,bytes(out)

def check():
    for name in PACKS:
        file,raw=包.原包(name);new=(towns/'romfs'/file).read_bytes();items=包.条目(new)
        assert len(items)==len(包.条目(raw)),(file,'图的张数变了')
        for i,(p,fmt,w,h) in enumerate(items):
            data=new[p:p+包.长(fmt,w,h)]
            assert len(data)==包.长(fmt,w,h) and not any(data),(file,i,'还有内容')
        print(f'PASS {file} {len(items)} 张全是占位，{len(raw)/1e6:.1f} → {len(new)/1e6:.1f} MB')

if __name__=='__main__':
    if sys.argv[1:]!=['--check']:
        for name,big in PACKS.items():
            file,data=blank(name,big);(towns/'romfs'/file).write_bytes(data)
    check()
