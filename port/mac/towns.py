#!/usr/bin/env python3
"""城里的画面，两版各走一遍、逐张并排：靠港上街、牌子转一圈、进头一家店。人在走、水在动，没法逐点比，出图给人看。towns.py 港号…；图在 port/gen/mac/towns"""
import os,sys,time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import shutil
H=Path(__file__).resolve().parent;sys.path[:0]=[str(H),str(H.parents[1]/'main/coasts/sailing')];os.environ.pop('APP',None)
import walk,townwalk as T
from PIL import Image
O=H.parent/'gen/mac/towns'
def go(j):
    port,who=j;d=O/f'{port}-{who}';shutil.rmtree(d,ignore_errors=True);d.mkdir(parents=True);T.sp=type('sp',(),dict(vars(walk.sp),Popen=walk.Popen if who=='intel' else walk.real));g=T.Game(d,2,ORIGIN=str(port));n=0
    try:
        end=time.time()+90
        while '[street] sign' not in g.log() and time.time()<end:n+=1;g.tap('B' if n%14>11 else 'A',.5)
        g.tap('B',1.2);g.tap('B',1.2);time.sleep(1);g.shot(d/'街上.png')
        for i,k in enumerate(('Right','Down','Left','Up')):g.tap(k,.7);g.shot(d/f'牌{i}.png')
        g.tap('A',3);g.shot(d/'进店.png');g.tap('A',2);g.shot(d/'店里.png')
    except BaseException as e:print(port,who,'没走完',repr(e)[:120],flush=True)
    finally:g.close()
def main():
    P=[int(x) for x in sys.argv[1:]] or [50,11,18,70];O.mkdir(parents=True,exist_ok=True)
    for who in('intel','apple'):
        with ThreadPoolExecutor(3) as p:list(p.map(go,[(k,who) for k in P]))
    N=('街上','牌1','牌3','进店','店里')
    for k in P:
        o=Image.new('RGB',(1280,360*len(N)))
        for i,n in enumerate(N):
            for x,w in enumerate(('apple','intel')):
                f=O/f'{k}-{w}/{n}.png'
                if f.exists():o.paste(Image.open(f).convert('RGB').resize((640,360)),(640*x,360*i))
        o.save(O/f'并排{k}.png');print(O/f'并排{k}.png',flush=True)
main()
