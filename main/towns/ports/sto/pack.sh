#!/bin/zsh
set -euo pipefail
cd "${0:A:h}"
for plate in spire roadstead guild market;do
 ffmpeg -v error -y -i "$plate.png" -vf scale=1672:941 -pix_fmt rgba -f rawvideo "$plate.rgba"
done
cd ../..
clang++ -std=c++17 -fobjc-arc -O2 -framework AppKit -framework CoreText square/letter.mm -o ports/sto/qa/letter
ports/sto/qa/letter sto
