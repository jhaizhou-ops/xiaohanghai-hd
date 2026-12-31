#!/usr/bin/env python3
"""测试用的机器叫什么名字：不写进代码。先看环境变量，再看 .git 公共目录里的 machines（一行一个 名字=值，不入库，各工作区共用）。
machine.py WINHOST ｜ STUDIO"""
import os,subprocess as sp,sys
from pathlib import Path
def name(k):
    if os.environ.get(k):return os.environ[k]
    H=Path(__file__).resolve().parent;r=sp.run(['git','rev-parse','--path-format=absolute','--git-common-dir'],cwd=H,capture_output=True,text=True).stdout.strip();f=Path(r or H)/'machines'
    for l in f.read_text().splitlines() if f.exists() else []:
        a,_,b=l.partition('=')
        if a==k and b:return b
    print(f'不知道 {k} 是哪台机器：设环境变量 {k}=…，或者写进 {f}',file=sys.stderr);return f'{k}-not-set'      # 不退出：只编不连的时候用不着它
if __name__=='__main__':n=name(sys.argv[1]);print(n);sys.exit(n.endswith('-not-set'))
