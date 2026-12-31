#!/usr/bin/env python3
"""采样结果换成函数名看卡顿。prof.py 文件 [函数名片段]：每条线程里那个函数一口气待了多久（>=80 毫秒的），那段里最常见的几条栈"""
import collections,re,sys;from pathlib import Path;sys.path[:0]=[str(Path(__file__).resolve().parents[1]/'win')];import where
f=where.names(str(Path(__file__).resolve().parents[1]/'gen/gpu/game/小航海时代.exe'));memo={}
def nm(x):
    if x not in memo:memo[x]=re.sub(r'\+0x.*','',f(x))[:70]
    return memo[x]
want=sys.argv[2] if len(sys.argv)>2 else 'town_texture';T=collections.defaultdict(list)
for l in open(sys.argv[1]):
    p=l.split();T[p[1]].append((int(p[0]),[nm(int(x,16)) for x in p[2:]]))
for t,L in T.items():
    run=[]
    def out():
        if run and run[-1][0]-run[0][0]>=80:
            c=collections.Counter(' ← '.join(s[:12]) for _,s in run);print(f'线程 {t}：{run[0][0]}～{run[-1][0]} 毫秒，待了 {run[-1][0]-run[0][0]}，{len(run)} 次采样');[print(f'   {k:4} {s[:560]}') for s,k in c.most_common(7)]
    for x in L:
        if any(want in s for s in x[1]):run.append(x)
        else:out();run=[]
    out()
