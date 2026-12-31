#!/usr/bin/env python3
"""城里的画面两边对：Mac 上照 townwalk 起同样几座港，街上、广场各拍一张内核合成好的整图，和 Windows 那边拍的比。人、鸟、云在动，看的是不动的部分。
same.py mac 港… ｜ same.py 比 港…"""
import os,re,shutil,sys,time;from pathlib import Path
H=Path(__file__).resolve().parent;O=H.parent/'gen/gpu/game/same'
def walk(T,g,port,to,say=print):
    end=time.monotonic()+200
    while '[出海] 到港 ' not in g.log():
        time.sleep(.3)
        if time.monotonic()>end:raise TimeoutError('到港')
        if time.monotonic()>end-180:g.tap('A',.6)
    n=0
    while '[street] sign' not in g.log():n+=1;g.tap('B' if n%14>11 else 'A',.5)
    g.tap('B',1.2);g.tap('B',1.2);time.sleep(1);g.shot(to/f'{port:02}街.png')
    for k in('Up','Up','Right'):                              # 上头一排牌子里找广场，进去拍一张
        g.tap(k,.6)
        if re.findall(r'\[street\] sign (\d+)',g.log())[-1:]==['2']:break
    g.shot(to/f'{port:02}牌.png');g.tap('A',1.5);time.sleep(1.5);g.shot(to/f'{port:02}里.png')
if __name__=='__main__' and sys.argv[1]=='mac':
    M=H.parents[1]/'main/coasts/sailing';O.mkdir(parents=True,exist_ok=True);sys.path[:0]=[str(M)];import tempfile,townwalk as T;(O/'mac').mkdir(exist_ok=True)
    for p in map(int,sys.argv[2:]):
        with tempfile.TemporaryDirectory(prefix='same-') as d:
            g=T.Game(Path(d),2,ORIGIN=str(p))
            try:walk(T,g,p,O/'mac');print(p,'好')
            finally:g.close()
if __name__=='__main__' and sys.argv[1]=='比':
    import numpy as np;from PIL import Image
    for p in map(int,sys.argv[2:]):
        for k in '街牌里':
            a,b=[O/w/f'{p:02}{k}.png' for w in('mac','win')]
            if not a.exists() or not b.exists():print(p,k,'缺');continue
            x,y=[np.asarray(Image.open(f).convert('RGB').resize((1920,1080))).astype(int) for f in(a,b)];d=np.abs(x-y).max(-1);print(f'{p:02}{k} 一样（差≤3）{(d<=3).mean():.1%}，差>30 {(d>30).mean():.2%}，中位 {np.median(d):.0f}')
