#!/usr/bin/env python3
"""把遥控拍下的几张拼成一张看。sheet.py 出.png 列数 名字…（port/gen/gpu/game/shots 里的）"""
import sys;from pathlib import Path;from PIL import Image
D=Path(__file__).resolve().parents[1]/'gen/gpu/game/shots';I=[Image.open(D/f'{n}.png') for n in sys.argv[3:]];c=int(sys.argv[2]);w=1800//c;h=max(round(i.height*w/i.width) for i in I);o=Image.new('RGB',(w*c,h*(-(-len(I)//c))))
for k,i in enumerate(I):o.paste(i.resize((w,round(i.height*w/i.width)),Image.LANCZOS),(k%c*w,k//c*h))
o.save(sys.argv[1])
