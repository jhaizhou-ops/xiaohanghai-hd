"""奥义的逐格背景 → melee/spell/reel/<部>.pack。用法：reel.py [--root main目录] [--spell 编排目录] [--out 目录] [部 …]。
图在 qa/boarding/solo/fray/<部>/plates/<段>_<号>.jpg，只收 .spell 里点了名的。和人物动作同一种箱子（movie.py、pack.h 的 pack_movie_*）：一段是一段动作，格号就是文件名里的号，6 格一节。
第 0 路  颜色，HEVC，全范围、BT.709
第 1 路  前景轮廓，亮度＝透明度，颜色和同号的底图是同一张，不另存。只有编排里点了 <段>_<号>.png 的段才有，没有的段这一路是空的
第 2 路  没有，空着
都是 2048×1152。图没变过的跳过（reel/.sum 记着）。"""
import argparse,collections,os,re,subprocess,tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
from PIL import Image
import box,movie,plate
movie.GOP=6;CRF=(18,16);EMPTY=[b'',b'',b'']
def named(root,spell):
    """{(部, 段): (底图的号, 前景的号)}"""
    G=collections.defaultdict(lambda:(set(),set()))
    for f in sorted(spell.glob('*.spell')):
        for t in plate.texts(f):
            for k,s,n,e in set(re.findall(rb'"(?:img|front)":\s*"(?:[^"]*/)?(\w+)/plates/(\w+?)_(\d+)\.(jpg|png)"',t)):G[k.decode(),s.decode()][e==b'png'].add(n.decode())
    return {q:(sorted(j|p,key=int),p) for q,(j,p) in G.items()}
half=lambda v:(v[0::2,0::2]+v[1::2,0::2]+v[0::2,1::2]+v[1::2,1::2])/4
def yuv(f):
    r,g,b=np.moveaxis(np.asarray(Image.open(f).convert('RGB'),np.float32)/255,2,0);Y=.2126*r+.7152*g+.0722*b;return Y,half((b-Y)/1.8556+.5),half((r-Y)/1.5748+.5)
def blank(h,w):z=np.full((h//2,w//2),.5,np.float32);return z,z
def alpha(f):a=np.asarray(Image.open(f))[...,3].astype(np.float32)/255;return a,*blank(*a.shape)
def one(a):
    d,(k,s),J,P=a;C=[yuv(d/f'{s}_{n}.jpg') for n in J];n=len(J);h,w=C[0][0].shape;t=[movie.encode([np.stack(v) for v in zip(*C)],CRF[0],True)]
    if P:A=[alpha(d/f'{s}_{q}.png') if q in P else (np.zeros((h,w),np.float32),*blank(h,w)) for q in J];t.append(movie.encode([np.stack(v) for v in zip(*A)],CRF[1],False))
    G=[[g,t[1][1][i] if P else [],[]] for i,g in enumerate(t[0][1])]
    return s,n,(0,0,w,h),[t[0][0],t[1][0] if P else EMPTY,EMPTY],G,[[] for _ in J],[int(q) for q in J]
def main():
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1]);p.add_argument('--spell',type=Path);p.add_argument('--out',type=Path);p.add_argument('who',nargs='*');o=p.parse_args()
    G=named(o.root,o.spell or o.root/'melee/spell');out=o.out or o.root/'melee/spell/reel';out.mkdir(parents=True,exist_ok=True);art=o.root/'qa/boarding/solo/fray';sums=out/'.sum';book=box.Ledger(sums)
    with ThreadPoolExecutor(int(os.environ.get('JOBS',3))) as e:
        for k in o.who or sorted({q[0] for q in G}):
            d=art/k/'plates';S=[(d,q,*G[q]) for q in sorted(G) if q[0]==k];src=[d/f'{q[1]}_{n}.{x}' for _,q,J,P in S for x,L in (('jpg',J),('png',sorted(P))) for n in L];t=out/f'{k}.pack'
            if book.fresh(t,src,[*CRF,movie.GOP]):continue
            z=movie.write(t,list(e.map(one,S)),(*CRF,0,0));book.save();print(f'{k}：{len(S)} 段 {sum(len(q[2]) for q in S)} 格，前景 {sum(len(q[3]) for q in S)} 格，{sum(f.stat().st_size for f in src)/1e6:.0f} → {z/1e6:.1f} MB',flush=True)
if __name__=='__main__':main()
