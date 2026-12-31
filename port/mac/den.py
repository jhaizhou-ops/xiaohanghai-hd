#!/usr/bin/env python3
"""赌场八张桌子，两版用同一个种子各录一帧，逐点比。并排图 port/gen/mac/den/比.png"""
import os,re,subprocess as sp,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np
from PIL import Image
H=Path(__file__).resolve().parent;PORT=H.parent;from importlib.util import spec_from_file_location as sf,module_from_spec as mf
q=sf('macbuild',H/'build.py');B=mf(q);q.loader.exec_module(B)      # 和 port/build.py 同名，点着路径拿
M=B.MAIN;C=M/'play/casino';D=B.OUT/'den';D.mkdir(parents=True,exist_ok=True);AT=3.;W,HH=1280,720
TOWN=re.search(r'^TOWN=(.*)$',(PORT/'gpu/den.py').read_text(),re.M);TOWN=eval(TOWN[1].split(';')[0])
FW=[x for f in 'Cocoa Metal MetalKit AVFoundation CoreMedia CoreVideo CoreText QuartzCore ImageIO IOSurface'.split() for x in('-framework',f)]
def exe(who):
    o=D/who;(o/'casino').mkdir(parents=True,exist_ok=True)
    for n,s in(('art',C/'art'),('casino.metallib',(B.SHADE/'town' if who=='intel' else M/'towns/assets/shaders')/'casino.metallib')):
        q=o/'casino'/n;q.unlink(missing_ok=True);q.symlink_to(s)
    if who=='intel':sp.run(['clang',*B.F,'-O1','-fobjc-arc','-c',str(C/'try.m'),'-o',str(o/'try.o')],check=True,cwd=C);sp.run(['clang',*B.F,'-O1','-c',str(C/'book.c'),'-o',str(o/'book.o')],check=True,cwd=C);src=['-arch','x86_64',B.MIN,str(o/'try.o'),str(o/'book.o'),*map(str,(B.O/'plain.o',B.O/'guard.o',*sorted(B.O.glob('astcenc_*.o'))))]
    else:src=['-O1','-fobjc-arc','-w',str(C/'try.m'),str(C/'book.c')]
    sp.run(['clang++' if who=='intel' else 'clang',*src,*FW,'-lcompression','-o',str(o/'try')],check=True);return o
def shot(j):
    who,t=j;o=D/who;f=o/f'{t}.bgra';r=sp.run([str(o/'try'),str(o/'casino'),'录',str(W),str(HH),str(AT+.04 if t!='last' else AT),'7',str(f)],env={**os.environ,'SILENT':'1','CASINO_TOWN':t,'CASINO_FROM':str(AT-.03),**({'INTEL':'1'} if who=='intel' else {})},capture_output=True,text=True)
    b=f.read_bytes()[-4*W*HH:] if f.exists() else b'';f.unlink(missing_ok=True)
    return np.asarray(Image.frombuffer('RGB',(W,HH),b,'raw','BGRX',0,1)) if len(b)==4*W*HH else print(who,t,'没录成',r.returncode,r.stderr[-300:])
for w in('intel','apple'):exe(w)
with ThreadPoolExecutor(4) as p:R=dict(zip([(w,t) for t in TOWN for w in('apple','intel')],p.map(shot,[(w,t) for t in TOWN for w in('apple','intel')])))
out=Image.new('RGB',(1280,360*len(TOWN)))
for i,t in enumerate(TOWN):
    a,b=R['apple',t],R['intel',t]
    if a is None or b is None:continue
    d=np.abs(a.astype(int)-b).max(-1);print(f'{t}：差不到 3 级 {100*(d<3).mean():.1f}%，超过 32 级 {100*(d>32).mean():.2f}%，平均 {d.mean():.2f}',flush=True)
    for k,x in enumerate((a,b)):out.paste(Image.fromarray(x).resize((640,360)),(640*k,360*i))
out.save(D/'比.png')
