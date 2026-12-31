#!/usr/bin/env python3
"""数 Metal 查错层报的错（duo.py CHECK=1 留下的日志）：一种一行，“… Validation”打头的里头，说的是绑重复了（redundant）、绑了没用（unused）的是提醒，不算。valid.py 场名…：苹果芯片版和 Intel 版并排数，Intel 版多出来的才是这条线的事"""
import collections,re,sys
from pathlib import Path
D=Path(__file__).resolve().parents[1]/'gen/mac/duo'
def count(f):
    C=collections.Counter();L=f.read_text(errors='replace').splitlines()
    for i,l in enumerate(L):
        m=re.search(r'\] (-\[.*?assertion `)?([A-Z][\w ]+Validation)$',l) or re.search(r'(failed assertion) `(.*)',l)
        if m and not all(re.search('redundant|unused',x) for x in L[i+1:i+2]):C[(m[2]+'：'+' / '.join(re.sub(r'0x[0-9a-f]+|\d+(\.\d+)?','#',x).strip() for x in L[i+1:i+3] if x.strip() and not re.match(r'\d{4}-',x)))[:230]]+=1
    return C
if __name__=='__main__':
    more=0
    for n in sys.argv[1:] or [p.name for p in D.iterdir() if (p/'intel.log').exists()]:
        a,b=(count(D/n/f'{w}.log') for w in('apple','intel'))
        for k in sorted({*a,*b},key=lambda k:-b[k]):more+=b[k]>0 and not a[k];print(f'{n}｜苹果 {a[k]}｜Intel {b[k]}{"｜**只有 Intel 有**" if b[k] and not a[k] else ""}｜{k}')
        if not a and not b:print(n,'没有')
    print('只有 Intel 版才有的',more,'种');sys.exit(bool(more))
