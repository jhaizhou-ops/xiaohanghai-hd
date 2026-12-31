#!/bin/zsh
# 阿姆斯特丹四张底图和招牌
set -euo pipefail
cd "${0:A:h}"
for plate in canal quay yards market; do
 ffmpeg -v error -y -i ams/$plate.png -vf scale=1672:941 -pix_fmt rgba -f rawvideo ams/$plate.rgba
done
cd ..
clang++ -std=c++17 -fobjc-arc -O2 -framework AppKit -framework CoreText square/letter.mm -o ports/qa/letter && ports/qa/letter ams
