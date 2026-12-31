#!/usr/bin/env python3
"""舍入的边角：随机数几乎撞不上“正好落在两个浮点数正中间”。这里专门造这种数，标准答案用精确分数算，不靠任何一家硬件。验乘加（maf、mad）和 frsqrts（rspf、rspd）。ties.py [win]"""
import random,struct,subprocess as sp,sys
from fractions import Fraction as Q
from pathlib import Path
PORT=Path(__file__).resolve().parents[1];sys.path[:0]=[str(PORT)];import build
O=PORT/'gen/ties';O.mkdir(parents=True,exist_ok=True);R=random.Random(4);N=40000
def rnd(x,p,emax,emin):                                    # 精确分数 → 最近的浮点数，平局取偶
    if not x:return 0.0
    s,x=(-1 if x<0 else 1),abs(x);e=x.numerator.bit_length()-x.denominator.bit_length();e-=x<Q(2)**e;q=max(e,emin)-p+1;m=x/Q(2)**q;k=m.numerator//m.denominator;f=m-k;k+=f>Q(1,2) or(f==Q(1,2) and k&1);v=k*Q(2)**q
    return s*float('inf') if v>=Q(2)**(emax+1) else s*float(v)
def odd(bits):return R.getrandbits(bits-1)<<1|1
def case(p,lim):                                           # a*b 刚好比目标精度多一位（平局），加数小到双精度也看不见，或者不小
    while 1:
        i=R.randrange(2,p);a=odd(i);b=odd(p+2-i) if R.random()<.7 else odd(p)
        if b.bit_length()<=p:break
    x=R.choice((-1,1))*a*Q(2)**R.randrange(-lim,lim);y=R.choice((-1,1))*b*Q(2)**R.randrange(-lim,lim);z=R.choice((-1,1))*odd(R.randrange(2,p))*Q(2)**R.randrange(-2*lim,2*lim) if R.random()<.6 else Q(R.choice((3,-3,1)))
    return x,y,z
A=[];want=[]
for p,emax,emin,f,lim in((24,127,-126,'<f',45),(53,1023,-1022,'<d',200)):
    for _ in range(N):
        x,y,z=case(p,lim)
        try:t=[struct.unpack(f,struct.pack(f,float(v)))[0] for v in(x,y,z)]
        except OverflowError:continue
        if any(abs(v)==float('inf') or not v for v in t):continue
        x,y,z=map(Q,t);A.append((p==53,*t));want.append([rnd(z+x*y,p,emax,emin),rnd((3-x*y)/2,p,emax,emin)])
(O/'in').write_bytes(b''.join(struct.pack('<Qddd',*c) for c in A))
(O/'t.c').write_text('#include "port.h"\n#include <stdio.h>\nint main(int n,char **v){FILE *f=fopen(v[1],"rb"),*o=fopen(v[2],"wb");struct{u64 d;double a,b,c;}r;while(fread(&r,32,1,f)){double q[2];if(r.d){q[0]=mad(r.c,r.a,r.b);q[1]=rspd(r.a,r.b);}else{q[0]=maf((float)r.c,(float)r.a,(float)r.b);q[1]=rspf((float)r.a,(float)r.b);}fwrite(q,16,1,o);}fclose(o);return 0;}\n')
S=[str(O/'t.c'),str(PORT/'rt/math.c')]
if 'win' in sys.argv:
    from importlib.util import spec_from_file_location as sf,module_from_spec as mf
    q=sf('wb',PORT/'win/build.py');w=mf(q);q.loader.exec_module(w);sp.run([w.CC,*w.F,*w.X,*S,'-static','-o',str(O/'ties.exe')],check=True);w.mkdir();w.put(O/'ties.exe',O/'in');w.ps('.\\ties.exe in ties.out');w.get('ties.out',to=O/'out')
else:sp.run(['clang',*build.XF,'-arch','x86_64','-I',str(PORT/'rt'),*S,'-o',str(O/'t')],check=True);sp.run([str(O/'t'),str(O/'in'),str(O/'out')],check=True)
D=(O/'out').read_bytes();assert len(D)==16*len(A),len(D);bad=[0]*4;ex=[None]*4
for i,(c,g) in enumerate(zip(A,want)):
    for k in range(2):
        r=struct.unpack_from('<d',D,16*i+8*k)[0]
        if r!=g[k]:j=2*c[0]+k;bad[j]+=1;ex[j]=ex[j] or (c[1:],g[k],r)
for n,b,e in zip(('单精度乘加','单精度 frsqrts','双精度乘加','双精度 frsqrts'),bad,ex):print(f'{n}：不符 {b}',*(e or ()))
print(f'舍入边角：期望 不符 0 → 真结果 {sum(bad)}（{2*len(A)} 例）');sys.exit(bool(sum(bad)))
