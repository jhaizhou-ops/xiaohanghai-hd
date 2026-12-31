#!/bin/zsh
# 放大逐件看：look.sh 出图目录 船 [场面]。船头、船尾、舷侧、甲板、桅顶、整条，六张并着出，拼成一张
cd "${0:A:h}/.."; O=$1; P=$2; M=${3:-whole}; mkdir -p $O; S=1200x700
t(){ forge/bin/shot $O/$1.png $P $M $S ${@:2} >/dev/null 2>$O/$1.log & }
t 1整 .62 .13 1; t 2头 -.75 .13 .36 14 3 0; t 3尾 1.95 .10 .36 -15 4 0; t 4舷 .05 .05 .34 0 1.5 4; t 5甲板 .6 .50 .42 -4 4 0; t 6桅 .5 .05 .40 1 20 0; wait
../.venv/bin/python - $O <<'P'
import sys;from pathlib import Path;from PIL import Image
o=Path(sys.argv[1]);L=[Image.open(p).convert('RGB') for p in sorted(o.glob('[1-6]*.png'))];w,h=L[0].size;a=Image.new('RGB',(w*2,h*3))
for i,x in enumerate(L):a.paste(x,(i%2*w,i//2*h))
a.save(o/'全.png')
P
