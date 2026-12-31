"""城镇底图 → 同目录同名 .pack（ASTC 6×6，个别瓦片太密的留 5×5）；遮挡图 crowd/cover/*.a8 → 同名 .pack（R8，无损）；
招牌 260×504（各港 shops.rgba、coast/signs/*.rgba、assets/shops.rgba）→ 同名 .pack（RGBA8，无损，整张一段，可以用 pack_bytes 按行取）；
海鸥、船、摊位货品五张大图（LOOSE）→ 同名 .pack（ASTC 5×5）。
用法：town.py [--root main目录] [--out main目录] [--tier 6] [名 …]（名写成 rows/bazaar_3 这样，不写就是全部）。
只收 1672×941、整张不透明的底图；.rgba 是制作原稿，留在电脑里。原稿没动过、档位没变的跳过（pack/town.sum 记着）。"""
import argparse,os
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
import box
W,H=1672,941
LOOSE={'assets/roost':(3584,4480),'assets/flight':(2048,3072),'assets/skiff':(1536,1024),'ports/coast/boats':(3072,2560),'ports/coast/stalls':(800,5600),'assets/errands':(260,440)}     # 海鸥、船、摊位货品
FINE=set()          # 6×6 放大 2 倍看得出软的，留 5×5
IDLE=set('arsenale atarazanas canopus careen elbe gulfworks jiangnan kuraworks malabarworks palmworks shallowyard teakworks tersane tidalworks zeas'.split())     # cities 里没人用的，不出
def main():
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1]);p.add_argument('--out',type=Path);p.add_argument('--tier',type=int);p.add_argument('who',nargs='*');o=p.parse_args();out=o.out or o.root
    book=box.Ledger(out/'pack/town.sum');T=o.root/'towns';plates={};odd=[]
    for f in sorted([*T.glob('ports/*/*.rgba'),*T.glob('square/*.rgba')]):
        if f.parent.name!='crowd' and f.stem not in IDLE and f.stat().st_size==W*H*4:plates[f'{f.parent.name}/{f.stem}']=f
    def plate(n):
        f=plates[n];b=o.tier or (5 if n in FINE else 6);fmt=box.ASTC5 if b==5 else box.ASTC6 if b==6 else box.ASTC8;t=out/f.relative_to(o.root).with_suffix('.pack')
        if book.fresh(t,[f],fmt):return n,t.stat().st_size,0
        a=np.fromfile(f,np.uint8).reshape(H,W,4)
        if a[...,3].min()<255:return n,0,0                                    # 有透明的不是底图
        t.parent.mkdir(parents=True,exist_ok=True)
        return n,box.write(t,fmt,W,H,[(0,0,0,W,H,box.astc(np.pad(a,((0,-H%b),(0,-W%b),(0,0)),'edge'),b))]),1
    def loose(n):
        f=T/f'{n}.rgba';w,h=LOOSE[n];t=out/f.relative_to(o.root).with_suffix('.pack');t.parent.mkdir(parents=True,exist_ok=True)
        if not book.fresh(t,[f],box.ASTC5):a=np.fromfile(f,np.uint8).reshape(h,w,4);box.write(t,box.ASTC5,w,h,[(0,0,0,w,h,box.astc(np.pad(a,((0,-h%5),(0,-w%5),(0,0)),'edge'),5))])
        return t.stat().st_size
    def cover(f):
        t=out/f.relative_to(o.root).with_suffix('.pack');t.parent.mkdir(parents=True,exist_ok=True)
        assert f.stat().st_size==W*H,f
        return box.write(t,box.R8,W,H,[(0,0,0,W,H,f.read_bytes())])
    def sign(f):
        t=out/f.relative_to(o.root).with_suffix('.pack');t.parent.mkdir(parents=True,exist_ok=True)
        assert f.stat().st_size==260*504*4,f
        return box.write(t,box.RGBA8,260,504,[(0,0,0,260,504,f.read_bytes())])
    with ThreadPoolExecutor(int(os.environ.get('JOBS',4))) as e:
        got=list(e.map(plate,o.who or plates))
        for n,z,new in got:
            if not z:odd.append(n)
        C=sorted((T/'ports/crowd/cover').glob('*.a8'));small=[] if o.who else list(e.map(cover,C))
        G=[] if o.who else list(e.map(loose,LOOSE))
        B=[] if o.who else list(e.map(sign,[*(T/'ports'/k/'shops.rgba' for k in ('ams','sto','eng')),*sorted((T/'ports/coast/signs').glob('*.rgba')),T/'assets/shops.rgba']))
    book.save();ok=[z for _,z,_ in got if z]
    print(f'底图 {len(ok)} 张（这次新压 {sum(x[2] for x in got)}），{len(ok)*W*H*4/1e6:.0f} → {sum(ok)/1e6:.1f} MB；有透明没压的 {odd}；遮挡图 {len(small)} 张 {len(small)*W*H/1e6:.0f} → {sum(small)/1e6:.1f} MB；招牌 {len(B)} 张 {len(B)*260*504*4/1e6:.0f} → {sum(B)/1e6:.1f} MB；海鸥船货 {len(G)} 张 {sum(w*h*4 for w,h in LOOSE.values())/1e6:.0f} → {sum(G)/1e6:.1f} MB')
if __name__=='__main__':main()
