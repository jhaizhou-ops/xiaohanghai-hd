#!/usr/bin/env python3
"""第三关：同一份剧本，原生跑两遍（看尺子自己稳不稳）、译文跑一遍，每一步写出来的东西逐字节比。month.py [主角 0–6，或者 all、真开局] [天数] [--弄坏：译文那头故意多掷一次骰子，看报不报]"""
import os,re,sys
from pathlib import Path
PORT=Path(__file__).resolve().parents[1];sys.path[:0]=[str(PORT)]
import go,host
BASE=PORT.parent/'main/towns/host/run/save'                 # 仓库里的测试档（里斯本，开局），只为快点进城；进城后剧本自己开新航程
def one(who,tag,hero,days,env={}):
    p=go.start(who,'month',save=BASE,secs=100,env={'SCRIPT_LOAD':'1','SCRIPT_HERO':str(hero),'SCRIPT_DAYS':str(days),**env},tag=tag);return p
def said(tag):return [l for l in (go.RUN/f'{tag}.log').read_text(errors='replace').splitlines() if l.startswith('[剧本] ')]
def main(hero=0,days=30,quiet=False):
    if not quiet and host.link('voyage.m','voyage'):sys.exit('没链上')
    T=[('native',f'n1-{hero}'),('native',f'n2-{hero}'),('x86',f'x-{hero}')];P=[(t,one(w,t,hero,days,{'SCRIPT_SLIP':'1'} if w=='x86' and '--弄坏' in sys.argv else {})) for w,t in T];R={t:p.wait() for t,p in P}
    for t,r in R.items():
        if r or not any('剧本做完' in l for l in said(t)):print(f'{t} 没做完（{r}）：',*[l[:200] for l in (go.RUN/f'{t}.log').read_text(errors='replace').splitlines() if re.search('剧本|CRASH|FATAL|bt:',l)][-6:],sep='\n  ');return 1
    return compare(*[go.RUN/t/'out' for _,t in T],hero,quiet)
def compare(A,B,X,hero,quiet=False):
    names=sorted(os.listdir(A));bad=0
    if not quiet:print(f'主角 {hero}\n| 步 | 写出来的 | 字节 | 原生两遍自己比 | 期望不同字节 | 真结果 |\n|---|---|---|---|---|---|')
    for n in names:
        a,b,x=[(d/n).read_bytes() if (d/n).exists() else b'' for d in(A,B,X)]
        if '世界' in n:                                     # 前半原值、后半换算过指针的，一格一格看
            h=len(a)//2;df=lambda p,q:[8*i for i in range(h//8) if p[8*i:8*i+8]!=q[8*i:8*i+8] and p[h+8*i:h+8*i+8]!=q[h+8*i:h+8*i+8]]+[0]*(len(p)!=len(q));a_=a[:h]
        else:df=lambda p,q:[i for i,(c,d) in enumerate(zip(p,q)) if c!=d]+[0]*abs(len(p)-len(q));a_=a
        u,v=df(a,b),df(a,x);bad+=bool(v);first=v[0] if v else None;u,v=len(u),len(v);s,_,k=n.partition('-');(not quiet or v) and print(f'| {s} | {k} | {len(a_)} | {"同" if not u else f"差 {u}"} | 0 | {v}{"" if first is None else f"（头一处 {first:#x}）"} |')
    extra=set(os.listdir(X))-set(names);bad+=len(extra)
    print(f'第三关 主角 {hero}：{len(names)} 份、{sum((A/n).stat().st_size for n in names)} 字节，期望不同 0 份 → 真结果 {bad} 份');return bad
if __name__=='__main__':
    a=[x for x in sys.argv[1:] if x[0]!='-'];d=int(a[1]) if len(a)>1 and a[1].isdigit() else 30
    if a and a[0]=='all':
        from concurrent.futures import ThreadPoolExecutor
        import contextlib,io
        if host.link('voyage.m','voyage'):sys.exit('没链上')
        r=[]
        for i in range(0,7,2):                              # 两位两位来：每位三个进程
            with ThreadPoolExecutor(2) as p:r+=list(p.map(lambda h:main(h,d,True),range(i,min(7,i+2))))
        print(f'七位主角：期望不同 0 份 → 真结果 {sum(map(int,r))} 份');sys.exit(bool(sum(map(int,r))))
    if a and a[0]=='比':R=go.RUN;sys.exit(bool(compare(R/a[1]/'out',R/a[1]/'out',R/a[2]/'out',0)))      # 比 <甲> <乙>：两趟已经跑好的
    if a and a[0]=='真开局':                               # 不接档：标题点“开始新游戏”，选主角、演完开场剧情、进城，再做剧本。原版的片头要一分钟
        if host.link('voyage.m','voyage'):sys.exit('没链上')
        P=[go.start(w,'month',tag=t,secs=110,env={'SCRIPT_DAYS':'30'}) for w,t in(('native','r1'),('native','r2'),('x86','rx'))];[p.wait() for p in P]
        if any(not any('剧本做完' in l for l in said(t)) for t in('r1','r2','rx')):sys.exit('没做完')
        R=go.RUN;sys.exit(bool(compare(R/'r1/out',R/'r2/out',R/'rx/out',0)))
    sys.exit(bool(main(int(a[0]) if a else 0,d)))
