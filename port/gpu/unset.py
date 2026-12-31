#!/usr/bin/env python3
"""找“没赋值就用”的变量：苹果编译器优化完，凡是某条路上没给过值的，中间码里写成 undef。编译器自己拆分支造出来的不算，这里只看还没理跳转之前的那份。unset.py <中间码 b.ll…>"""
import re,sys,subprocess as sp
O='/opt/homebrew/opt/llvm@15/bin/opt'
for f in sys.argv[1:]:
    t=sp.run([O,'-opaque-pointers','-S','-passes=globaldce,function(sroa,early-cse)',f],capture_output=True,text=True).stdout;R=[]
    for m in re.finditer(r'^define[^\n]*@([\w.]+)\(.*?^}',t,re.M|re.S):
        for l in m[0].splitlines():
            if re.search(r' phi ',l) and re.search(r'\[ (undef|poison),',l):R.append((m[1],'有一条路没赋值',l.strip()[:150]))
            elif re.search(r' = (tail call|call|f?(add|mul|sub|div)|fcmp|icmp|select|store)',l) and re.search(r'[ ,(](?:float|i32|half|<\d x \w+>|ptr|i1)?(?: noundef)? ?(undef|poison)[,)\s]',re.sub(r'shufflevector.*|insertelement.*','',l)):R.append((m[1],'直接拿没赋值的算',l.strip()[:150]))
    print(f,len(R));[print('  ',*r) for r in R[:25]]
