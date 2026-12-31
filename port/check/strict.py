#!/usr/bin/env python3
"""加严版译文跑一遍第三关的剧本：每次调用回来都查原程序是不是从该回的地方回来的。报一处就停。strict.py [主角]"""
import os,re,sys
from pathlib import Path
PORT=Path(__file__).resolve().parents[1];sys.path[:0]=[str(PORT),str(PORT/'check')]
import go,host,month
if host.link('voyage.m','voyage',strict=True):sys.exit('没链上')
h=int(sys.argv[1]) if len(sys.argv)>1 else 2;r=month.one('strict','strict',h,30).wait();L=(go.RUN/'strict.log').read_text(errors='replace').splitlines()
bad=[l for l in L if '该回' in l];done=any('剧本做完' in l for l in L);print(*[l[:240] for l in L if re.search('该回|FATAL|bt:',l)][:4],sep='\n');print(f'返回地址逐次查：期望 0 处不对、剧本做完 → 真结果 {len(bad)} 处、{"做完" if done else f"没做完（{r}）"}');sys.exit(bool(bad) or not done)
