#!/bin/zsh
set -eu
cd "${0:h}/.."; mkdir -p bin
xcrun -sdk macosx metal -std=metal3.1 -O3 -MMD -MF bin/ocean.metal.d -c ocean.metal -o bin/ocean.air
xcrun -sdk macosx metallib bin/ocean.air -o bin/ocean.metallib
zsh qa/naval34/fast.sh
