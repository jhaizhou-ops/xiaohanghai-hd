#!/usr/bin/env python3
"""第四关：启动几秒、一格规则几毫秒、每帧几毫秒、占多少内存。原生和译文交替跑三趟取中位数。旁边有活时绝对值会偏大，看倍数。"""
import re,sys,time
from pathlib import Path
PORT=Path(__file__).resolve().parents[1];sys.path[:0]=[str(PORT),str(PORT/'check')]
import go,host,month
def boot(who,tag):
    p=go.start(who,'title',tag=tag);r=p.wait();s=(go.RUN/f'{tag}.log').read_text(errors='replace');m=re.search(r'\[剧本 ([\d.]+)\] 消息 16',s);return float(m[1]) if m and not r else None
def main(quiet=False):
    if not quiet and host.link('voyage.m','voyage'):sys.exit('没链上')
    K=['到标题 秒','一格规则（半小时），一百天平均 毫秒','规则最重的一天（48 格） 毫秒','一帧：游戏线程 毫秒','一帧：全程序 毫秒','帧率','占用 MB'];D={w:[[] for _ in K] for w in('native','x86')}
    for i in range(3):
        for w in D:
            t=f'p-{w}';D[w][0].append(boot(w,t));p=month.one(w,t,0,1);p.wait();m=re.search(r'量 格 ([\d.]+) 最重一天 ([\d.]+) 帧主线程 ([\d.]+) 帧全程序 ([\d.]+) 帧率 ([\d.]+) 占用 (\d+)',(go.RUN/f'{t}.log').read_text(errors='replace'))
            if not m:print(w,'没量到');return 1
            for k in range(6):D[w][k+1].append(float(m[k+1]))
    print('| 量什么 | 原生 | x86 译文（Rosetta 下） | 几倍 | 三趟 |\n|---|---|---|---|---|')
    for k,n in enumerate(K):
        a,b=[sorted(D[w][k])[1] for w in('native','x86')];print(f'| {n} | {a:g} | {b:g} | {b/a:.2f} | {D["native"][k]} / {D["x86"][k]} |')
    return 0
if __name__=='__main__':sys.exit(main())
