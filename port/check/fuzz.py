#!/usr/bin/env python3
"""第一关（甲）：两个模块的全部函数，随机参数，原生和译文各跑一遍，比返回寄存器、保留寄存器、栈指针、假函数收到的参数、改过的全部内存。
用法：fuzz.py [main|sdk] [每个函数几遍] [只看某个偏移] [--填：主程序的全局变量先填上数]。跑崩、进系统调用、超时的例子不算进分母，单独报数。"""
import collections,os,struct,subprocess as sp,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[1];sys.path[:0]=[str(ROOT/'port'),str(ROOT/'port/xlate')]
import build,xlate
OUT=ROOT/'port/gen/fuzz';OUT.mkdir(parents=True,exist_ok=True);BAKED=ROOT/'main/towns/host/baked'
def tools():
    H=[HERE/'bare.h',HERE/'fuzz.c',HERE/'bare_arm.S',ROOT/'port/rt/port.h',ROOT/'port/rt/run.h'];lib=build.lib();I=['-w','-I',str(ROOT/'port/rt'),'-I',str(HERE)]
    build.run([(OUT/'arm',H,['clang','-O2',*I,str(HERE/'fuzz.c'),str(HERE/'bare_arm.S'),'-o',str(OUT/'arm')]),(OUT/'x86',H+[lib],['clang',*build.OPT,'-O2',*I,str(HERE/'fuzz.c'),str(lib),'-o',str(OUT/'x86')])])
def shards(exe,mod,lst,ents,runs,J,fill):
    # 随机指针偶尔会写坏测试程序自己（原生那头多见）：那一个函数记成“踩到外面”，从下一个接着跑
    def one(k):
        r=sp.run([str(OUT/exe),str(BAKED),str(xlate.MODS.index(mod)),str(lst),str(k),str(J),str(runs)],stdout=sp.PIPE,stderr=sp.DEVNULL,env={**os.environ,'MS':'20' if exe=='arm' else '120',**({'FILL':'7'} if fill else {})});return r.stdout[:len(r.stdout)//24*24]
    def go(k):
        out=b'';left=len(ents[k::J])*runs*24
        while len(out)<left:
            r=one(k+J*(len(out)//24//runs));out+=r[:left-len(out)];odd=len(out)//24%runs
            if len(out)<left:out+=struct.pack('<QQQ',5,0,0)*((runs-odd) if odd or not r else 0) or struct.pack('<QQQ',5,0,0)*runs
        return 0,out
    with ThreadPoolExecutor(min(J,os.cpu_count()-2)) as pool:return list(pool.map(go,range(J)))
def entries(mod):M=xlate.Mod(mod);return [a for a in M.entries if M.fn(a) and M.fn(a)[0]==a]
ST=['算完','跑崩','系统调用','超时','停住','踩到外面']
def main():
    A=[x for x in sys.argv[1:] if x[0]!='-'];mod=A[0] if A else 'main';runs=int(A[1]) if len(A)>1 else 16;one=int(A[2],0) if len(A)>2 else None
    tools();ents=[one] if one is not None else entries(mod);lst=OUT/f'{mod}.txt';lst.write_text('\n'.join(f'{a:x}' for a in ents));J=min(os.cpu_count()-2,len(ents))
    fill='--填' in sys.argv;R=shards('arm',mod,lst,ents,runs,J,fill)+shards('x86',mod,lst,ents,runs,J,fill)
    return compare(R,mod,ents,runs,J)
def compare(R,mod,ents,runs,J,fill=None):
    # 不符的先单独重跑一遍原生再判：随机指针可能在这之前就写坏了原生那头的测试程序
    fill='--填' in sys.argv if fill is None else fill;L=OUT/'again.txt'
    for k in range(J):
        a,b=bytearray(R[k][1]),R[J+k][1];Z=runs*24
        for i,f in enumerate(ents[k::J]):
            if a[i*Z:(i+1)*Z]!=b[i*Z:(i+1)*Z] and any(3 not in(a[i*Z+24*r],b[i*Z+24*r]) and a[i*Z+24*r:i*Z+24*r+24]!=b[i*Z+24*r:i*Z+24*r+24] and 0 in(a[i*Z+24*r],b[i*Z+24*r]) for r in range(runs)):L.write_text(f'{f:x}');a[i*Z:(i+1)*Z]=shards('arm',mod,L,[f],runs,1,fill)[0][1]
        R[k]=(0,bytes(a))
    c=collections.Counter();bad=collections.defaultdict(list);good=set();n=0
    for k in range(J):
        (ra,a),(rb,b)=R[k],R[J+k];mine=ents[k::J]
        if ra or rb or len(a)!=len(b):print(f'第 {k} 份没跑完：原生 {ra} {len(a)//24}，译文 {rb} {len(b)//24}，应有 {len(mine)*runs}')
        for i in range(min(len(a),len(b))//24):
            s,h,g=struct.unpack_from('<QQQ',a,24*i);t,p,q=struct.unpack_from('<QQQ',b,24*i);f=mine[i//runs]
            if 3 in(s,t):c['超时']+=1
            elif s==t==0:
                n+=1;good.add(f)
                if h!=p or g!=q:bad[f].append((i%runs,('内存' if h!=p else '')+('寄存器' if g!=q else '')))
            elif 5 in(s,t) and 0 in(s,t):c['一边踩到摆好的内存外面']+=1
            elif 0 in(s,t):bad[f].append((i%runs,f'原生{ST[s]} 译文{ST[t]}'))
            else:c['两边都没算完：'+ST[s]+'/'+ST[t]]+=1
    for f,l in list(bad.items())[:int(os.environ.get('SHOW','25'))]:print(f'  {mod}+{f:#x} 不符 {len(l)}/{runs}：第 {l[0][0]} 遍 {l[0][1]}')
    print(f'{mod} 全函数对拍：期望不符 0 → 真结果 {sum(map(len,bad.values()))} 例、{len(bad)} 个函数（两边都算完的 {n} 例，盖到 {len(good)}/{len(ents)} 个函数）；不算数的：{dict(c)}');return bool(bad)
if __name__=='__main__':sys.exit(main())
