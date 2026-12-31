#!/bin/zsh
set -euo pipefail
cd "${0:A:h}/../.."
ffmpeg -v error -y -i ports/coast/governor.png -pix_fmt rgba -f rawvideo ports/coast/governor.rgba
clang++ -std=c++17 -O2 -fobjc-arc -framework AppKit -framework CoreText square/letter.mm -o ports/atlas/letter
ports/atlas/letter --governor
cat assets/porcelain.rgba ports/common/office.rgba ports/common/ruin.rgba >ports/common/porcelain.rgba
cat assets/names.rgba ports/common/office-name.rgba ports/common/ruin-name.rgba ports/common/yamen-name.rgba >ports/common/names.rgba
