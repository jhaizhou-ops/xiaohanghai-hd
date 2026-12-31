#!/usr/bin/env python3
"""走查那趟的日志取回来看重点：校验层每条规矩报了几次、头一次的原话；崩在哪儿（换成函数名）；别的红字。vuid.py [那边的日志，默认 game/walk/log.txt]"""
import collections,re,subprocess as sp,sys;from pathlib import Path;H=Path(__file__).resolve().parent;sys.path[:0]=[str(H)];import win
at=sys.argv[1] if len(sys.argv)>1 else 'walkbox/walk/log.txt';to=win.PORT/'gen/gpu/game/walk.log';sp.run(['scp','-q','-C',*win.SSH,f'{win.HOST}:{win.FAR}/{at}',str(to)],check=True)
L=to.read_text(errors='replace').splitlines();n=collections.Counter();first={}
for i,l in enumerate(L):
    m=re.search(r'(VUID-[\w-]+|UNASSIGNED[\w-]+|SYNC-[\w-]+)',l)
    if m and ('Error' in l or 'Warn' in l):n[m[1]]+=1;first.setdefault(m[1],' '.join(L[i+1:i+3]))
for k,c in n.most_common():print(c,k,'\n    ',first[k][:600])
R=[l for l in L if re.search(r'^\[崩\]|\[显卡\]|render error|缺图|缺字|没转好|missing|\[没绑\]|CRASH|\[根\]|\[图层\]|PASS|assert',l) and not l.startswith('FRAME')];S=set()
for l in R:
    if l.startswith('[崩]'):print('[崩]',' ← '.join(x.split('(')[0][-60:] for x in sp.run(['zsh',str(H/'sym.sh'),*re.findall(r'\b[0-9a-f]{5,8}\b',l)[1:9]],capture_output=True,text=True).stdout.split('\n') if x));continue
    if l not in S and len(S)<30:S.add(l);print(l[:260])
