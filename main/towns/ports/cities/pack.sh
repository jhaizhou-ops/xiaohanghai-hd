#!/bin/zsh
set -euo pipefail
cd "${0:A:h}/.."
for name in "$@";do
  ffmpeg -y -v error -i "cities/$name.png" -vf scale=1672:941 -pix_fmt rgba -f rawvideo "cities/$name.tmp"
  mv "cities/$name.tmp" "cities/$name.rgba"
done
../../../.venv/bin/python -B probes.py
../../../.venv/bin/python -B coast/index.py
clang -O2 -I. cities/qa/paths.c -o cities/qa/paths
