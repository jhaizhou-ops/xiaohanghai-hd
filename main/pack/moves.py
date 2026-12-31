"""白刃战走位表 → 素材箱。melee/moves/<人>.moves → 同目录 <人>.pack，无损，解开逐字节一致。用法：moves.py [--root main目录] [--check]。bake_moves.py 重出了表就跑一遍。
原件＝表头长度、JSON 表头、一串数组。标签 1 是轮廓图以外的全部，连着放，取出来就是原件的前半截；两张大表（change、moves）和贴身表（near…）按列差分。
标签 2 是轮廓图（zip），本来就压过，原样存着，程序直接指到文件里，不占内存。原件没动过的跳过（pack/moves.sum 记着）。"""
import argparse,json,struct
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
import box
def parts(b):
    n=struct.unpack('<I',b[:4])[0];A=json.loads(b[4:4+n])['arrays'];base=4+n;L=sorted((v[0],k,v[1:]) for k,v in A.items());assert L[-1][1]=='zip' and base+L[-1][0]+A['zip'][1]==len(b)
    ints=lambda k:np.frombuffer(b,'<i4',A[k][1],base+A[k][0]).tolist();out=[(1,b[:base],0)];at=base
    for (o,k,shape),end in zip(L,[base+x[0] for x in L[1:]]+[len(b)]):
        o+=base;assert o==at,k;at=end;use=o                 # 数组后面可能有几个补齐的字节，跟着原样收
        if k in('change','moves'):                          # 先是“每格到各段目标”的一整张，再是每段自己的方阵；各有各的宽
            F,W=ints('base'),ints('width');E=[0,*F,shape[0]];W=[W[-1],*W[:-1]];assert len(E)==len(W)+1 and all(y>=x and (y-x)%w==0 for x,y,w in zip(E,E[1:],W)),k
            out+=[(1,b[o+2*x:o+2*y],w|box.HALF) for x,y,w in zip(E,E[1:],W) if y>x];use=o+2*shape[0]
        elif k.startswith('near') and shape[0]*shape[1]:use=o+2*shape[0]*shape[1];out.append((1,b[o:use],shape[1]|box.HALF))
        assert use<=end,k
        if use<end:
            tag=2 if k=='zip' else 1
            if out[-1][0]==tag and not out[-1][2]:out[-1]=(tag,out[-1][1]+b[use:end],0)
            else:out.append((tag,b[use:end],0))
    return out
def one(a):
    f,t,check,fresh=a;b=f.read_bytes()
    if not check and not fresh:
        box.write(t,box.BYTES,0,0,[(tag,0,0,0,0,raw,None if tag==2 else row) for tag,raw,row in parts(b)])
    G=box.read(t)[3] if check else [];return f.stem,len(b),t.stat().st_size,not check or b''.join(p[5] for p in G)==b and b.endswith(t.read_bytes()[-len(G[-1][5]):])
def main():
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1]);p.add_argument('--check',action='store_true');o=p.parse_args()
    d=o.root/'melee/moves';book=box.Ledger(o.root/'pack/moves.sum')
    with ThreadPoolExecutor(6) as e:L=list(e.map(one,[(f,f.with_suffix('.pack'),o.check,book.fresh(f.with_suffix('.pack'),[f],2)) for f in sorted(d.glob('*.moves'))]))
    if not o.check:book.save()
    bad=[x[0] for x in L if not x[3]];print(f'{len(L)} 个人的走位表，{sum(x[1] for x in L)/1e6:.1f} → {sum(x[2] for x in L)/1e6:.1f} MB'+(f'；和原件不同的 {bad}' if o.check else ''));raise SystemExit(bool(bad))
if __name__=='__main__':main()
