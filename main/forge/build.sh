#!/bin/zsh
# 编小船厂的 Mac 自查程序：forge/bin/try（造船自查）、forge/bin/shot（离屏出图）、forge/bin/film（宣传片）。海和船用游戏自己的源码，没动过的不重编
set -eu
cd "${0:A:h}/.."; mkdir -p forge/bin/bin; B=forge/bin
old(){ [[ -s $1 && -s $2 ]] || return 0; local d; for d in ${(f)"$(tr ' ' '\n' <$2 | grep -v ':$' | grep -v '^\\*$')"};do [[ $d -nt $1 ]] && return 0;done; return 1; }
C=(-std=c++20 -O2 -Wall -Wextra -Wno-missing-field-initializers -Wno-missing-braces -Wno-misleading-indentation)
S=(-std=c++20 -O2 -w -fobjc-arc -fno-c++-static-destructors -iquote . -iquote coasts/sailing/source -iquote ui/logbook)
J=()
if old $B/bin/ocean.metallib $B/ocean.d;then (xcrun -sdk macosx metal -std=metal3.1 -O3 -w -DFORGE_SHIP=1 -iquote . -MMD -MF $B/ocean.d -c ocean.metal -o $B/ocean.air && xcrun -sdk macosx metallib $B/ocean.air -o $B/bin/ocean.metallib && ln -f $B/bin/ocean.metallib $B/bin/ocean_own.metallib) & J+=$!;fi
for f in plan build clay own try;do if old $B/$f.o $B/$f.d;then clang++ $C -iquote . -MMD -MF $B/$f.d -c forge/$f.cpp -o $B/$f.o & J+=$!;fi;done
for f in sea_make sea_step sea_draw sea_shapes forge/stage forge/paint forge/shot forge/film;do o=$B/${f:t};if old $o.o $o.d;then clang++ $S -MMD -MF $o.d -c $f.mm -o $o.o & J+=$!;fi;done
for j in $J;do wait $j || { print -u2 编译没过; exit 1; };done
X=($(for x in Foundation Metal AppKit MetalKit QuartzCore IOSurface CoreText ImageIO CoreGraphics MetalPerformanceShaders UniformTypeIdentifiers GameController AVFAudio;do echo -framework $x;done) -lcompression)
for f in model ui forge;do ln -sfn ../../$f $B/$f;done      # 从 forge/bin 里跑：素材照游戏的摆法找
clang++ $B/{plan,build,clay,try}.o -o $B/try
for t in shot film;do clang++ $B/{plan,build,clay,own,sea_make,sea_step,sea_draw,sea_shapes,stage,paint,$t}.o -fobjc-arc $X -o $B/$t;done
