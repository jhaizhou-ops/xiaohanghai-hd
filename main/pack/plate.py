"""奥义的手绘世界 → melee/spell/world/<名>.pack（ASTC 6×6）。用法：plate.py [--root main目录] [--out 目录]。
只收 melee/spell/*.spell 里当整张底图点了名的；keys/scene/ 其余的是绿幕原稿和落选图，成品已经在 spell/pics/，不进包。
当道具画的（props）要用缩小版贴图，箱子里不带缩小版，留原 PNG。"""
import argparse,re,zlib
from pathlib import Path
import numpy as np
from PIL import Image
import box
def texts(p):
    d=p.read_bytes();n=int.from_bytes(d[:4],'little');yield d[4:4+n]
    b=memoryview(d)[4+n:];at=0
    while at<len(b):
        z=zlib.decompressobj(-15);out=[];q=at
        while not z.eof:assert q<len(b),f'{p} 截断';out.append(z.decompress(b[q:q+65536]));q+=65536
        at=min(q,len(b))-len(z.unused_data);yield b''.join(out)
def main():
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1]);p.add_argument('--out',type=Path);o=p.parse_args()
    out=o.out or o.root/'melee/spell/world';out.mkdir(parents=True,exist_ok=True);want=set()
    for s in sorted((o.root/'melee/spell').glob('*.spell')):
        for t in texts(s):want|={m.decode() for m in re.findall(rb'"(?:img|front)":\s*"[^"]*?(keys/[\w./-]+)"',t)}
    b=6;was=now=0
    for k in sorted(want):
        f=o.root/'qa/boarding/solo/fray'/k;a=np.asarray(Image.open(f).convert('RGBA'));h,w=a.shape[:2];assert a[...,3].min()==255,f'{k} 有透明'
        z=box.astc(np.pad(a,((0,-h%b),(0,-w%b),(0,0)),'edge'),b);n=box.write(out/f'{f.stem}.pack',box.ASTC6,w,h,[(0,0,0,w,h,z)]);was+=f.stat().st_size;now+=n
        print(f'{k}：{w}×{h}，{f.stat().st_size/1e6:.1f} → {n/1e6:.1f} MB',flush=True)
    print(f'{len(want)} 张，{was/1e6:.1f} → {now/1e6:.1f} MB')
if __name__=='__main__':main()
