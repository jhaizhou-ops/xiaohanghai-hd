#!/usr/bin/env python3
"""航行整幕的对照：scenes.txt 里每个场面，Mac 出一张、Windows 出一张，逐张比。scenes.py [Intel|NVIDIA] [宽x高] [名字里带的字]；图留在 gen/gpu/s/。第一个参数写成 海战Intel、海战NVIDIA 就换成 battles.txt 那些仗"""
import os,subprocess as sp,sys
from pathlib import Path
import numpy as np
from PIL import Image
HERE=Path(__file__).resolve().parent;sys.path[:0]=[str(HERE)];import win
G=sys.argv[1] if len(sys.argv)>1 else 'Intel';war='海战' in G;G=G.replace('海战','');Z=sys.argv[2] if len(sys.argv)>2 else '1280x720';K=sys.argv[3] if len(sys.argv)>3 else '';w,h=map(int,Z.split('x'));O=HERE.parent/'gen/gpu/s';O.mkdir(exist_ok=True)
J=[l.split(None,1) for l in (HERE/('battles.txt' if war else 'scenes.txt')).read_text().splitlines() if K in l]
BASE='SEA_DUEL=1 STEADY=1 DUEL_DEMO=1 LOCK_4K=1 ' if war else ''
def args(e):                                               # 仗跳到第几格才画，多画一格；航行画一格
    k=[x.split('=')[1] for x in e.split() if x.startswith('NAVAL_SKIP=')];return f'{Z} {int(k[0])+1} 60 0' if k else f'{Z} 1 30 2'
J=[(n,BASE+e) for n,e in J]
def mac(j):return sp.run(['zsh',str(HERE/'mac.sh'),'航行',*args(j[1]).split(),str(O/f'{j[0]}.raw')],env={**os.environ,'SCENE':j[1]},capture_output=True,text=True,errors='replace').stderr
from concurrent.futures import ThreadPoolExecutor
with ThreadPoolExecutor(3) as pool:list(pool.map(mac,J))
win.push();c=f'[Console]::OutputEncoding=[Text.Encoding]::UTF8;$env:GPU="{G}";$env:WORLD_TEST="1";cd w/coasts/sailing;'
for i,(n,e) in enumerate(J):
    v=dict(x.split('=',1) for x in e.split());c+=''.join(f'$env:{a}="{b}";' for a,b in v.items())+f'cmd /c "..\\..\\..\\voyage.exe {args(e)} ..\\..\\..\\s{i}.raw > ..\\..\\..\\s{i}.log 2>&1";"@{i} 退出 $LASTEXITCODE";Get-Content ..\\..\\..\\s{i}.log -Encoding UTF8|?{{$_ -match "崩|出错|UNAVAIL|没转|备不齐|船姿|毫秒"}};if($LASTEXITCODE -ne 0){{"没跑成，后面的不跑了";exit}};'+''.join(f'Remove-Item env:{a};' for a in v)
t=O/'s.ps1';t.write_text('\ufeff'+c);sp.run(['scp','-q',*win.SSH,str(t),f'{win.HOST}:{win.FAR}/'],check=True)      # 命令行最长八千字，放文件里跑
o=win.ps('powershell -NoProfile -ExecutionPolicy Bypass -File s.ps1',900,queue=G=='NVIDIA')[1].split('@')[1:]
for i,(n,e) in enumerate(J):
    t=' '.join(o[i].split()[1:])[:420] if i<len(o) else '没跑'
    try:
        win.get(f's{i}.raw',O/'w.raw');a,b=[np.fromfile(O/f,'u1').reshape(-1,h,w,4)[-1][...,2::-1].astype(int) for f in(f'{n}.raw','w.raw')];d=np.abs(a-b).max(-1);m=np.abs(a-b).mean()
        Image.fromarray(np.concatenate([a.astype('u1'),b.astype('u1'),np.repeat(np.clip(d*8,0,255).astype('u1')[...,None],3,2)])).save(O/f'{n}.png');print(f'{n}：平均差 {m:.3f} 级，超过 8 级 {(d>8).mean():.2%}，超过 30 级 {(d>30).mean():.3%}｜{t}',flush=True)
    except Exception as x:print(n,'没图',str(x)[:80],t,flush=True)
