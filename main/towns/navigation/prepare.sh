#!/bin/zsh
set -euo pipefail
cd "${0:A:h}"
mkdir -p qa
ffmpeg -y -nostdin -v error -i sheet.png -pix_fmt rgba -f rawvideo qa/sheet.rgba
xcrun clang++ -std=c++17 -O3 -fobjc-arc -framework AppKit -framework CoreText press.mm -o qa/press
qa/press
