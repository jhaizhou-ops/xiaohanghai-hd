#!/bin/zsh
set -eu
cd "${0:h}"
# Fail here if a new export silently reverted to a solid shell or legacy fittings.
xcrun -sdk macosx metal -std=metal3.1 -O3 -MMD -MF bin/ocean.metal.d -c ocean.metal -o bin/ocean.air
xcrun -sdk macosx metallib bin/ocean.air -o bin/ocean.metallib
# Keep discard paths, per-shot damage and the sinking solver out of the cruise renderer.
xcrun -sdk macosx metal -DDUEL_DAMAGE=1 -std=metal3.1 -O3 -MMD -MF bin/duel.metal.d -c ocean.metal -o bin/duel.air
xcrun -sdk macosx metallib bin/duel.air -o bin/duel.metallib
zsh melee/build.sh
clang -O2 -fobjc-arc -fvisibility=hidden -Wno-unused-function -Wno-unused-variable -DLB_BASE='@"../towns"' -I ui/logbook -iquote . -c coasts/sailing/source/instruments.m -o bin/instruments.o
clang -O2 -fobjc-arc -I kernel/host -c app/input.m -o bin/input.o
clang++ -std=c++17 -O3 -fno-c++-static-destructors -fobjc-arc -I coasts/sailing/source -iquote . -framework Foundation -framework Metal -framework AVFAudio -framework AppKit -framework MetalKit -framework QuartzCore -framework IOSurface -framework CoreText -framework ImageIO -framework MetalPerformanceShaders -framework CoreGraphics -framework GameController -lcompression -MMD -MF bin/ocean.d ocean.mm forge/{plan,build,clay,own}.cpp forge/{paint,share}.mm bin/instruments.o bin/input.o bin/melee.o bin/melee_scene.o -o bin/ocean

unset SHIP_CODE OCEAN_ATLAS ALT_RIG SUE TEKKO ATAKE SEKI GALLEASS GALIOT REAL GALLEY REDONDA NAO LIGHT CARRACK JUNK COASTER TRADER

