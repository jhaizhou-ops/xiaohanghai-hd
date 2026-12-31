#!/bin/zsh
set -eu
cd "${0:h}/../.."
xcrun -sdk macosx metal -DDUEL_DAMAGE=1 -std=metal3.1 -O3 -MMD -MF bin/duel.metal.d -c ocean.metal -o bin/duel.air
xcrun -sdk macosx metallib bin/duel.air -o bin/duel.metallib
zsh qa/fleet34/cxx.sh
