#!/bin/zsh
set -eu
cd "${0:A:h}"
# Native order is square, trade, yard, port, tavern, guild, palace, inn,
# office. The nine paintings already include their individual mounts.
: > edo.tmp
for i in 0 1 2 3 4 5 6 8 7;do
 x=$((418*(i%3)))
 y=$((418*(i/3)))
 ffmpeg -v error -i edo.png -vf "crop=418:418:$x:$y,format=gbrap,premultiply=inplace=1,scale=166:166:flags=lanczos,pad=180:180:7:7:color=black@0" -f rawvideo -pix_fmt rgba - >> edo.tmp
done
[[ $(stat -f%z edo.tmp) == 1166400 ]]
mv edo.tmp edo.rgba
