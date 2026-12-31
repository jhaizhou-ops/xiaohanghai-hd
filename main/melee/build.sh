#!/bin/zsh
# 着色器、播放器、核对工具。没改过就不重编：航行和单独海战都接这份，白编一次会带得两边全部重编。
# 改没改过照编译器记下的真依赖（bin/melee.d）看：外头的 app/rules.h 改了字段而这边没重编，传过来的人就全错位
set -eu
cd "${0:h}"
old=(../bin/melee.metallib(N) ../bin/melee.o(N) ../bin/melee_scene.o(N) ../bin/melee(N))
src=(*.h *.mm *.metal build.sh);fresh=$(( $#old==4 ));[[ -f ../bin/melee.d ]] && src+=("${(@f)$(<../bin/melee.d)}") || fresh=0
for o in $old;do for f in $src;do [[ $f -nt $o || ! -e $f ]] && fresh=0;done;done
(( fresh )) && exit 0
mac=-mmacosx-version-min=14.0 new=-Werror=unguarded-availability      # 最低 macOS 14；用了更新的系统接口又没先问版本，编译就停
xcrun -sdk macosx metal $mac -std=metal3.1 -O3 melee.metal -o ../bin/melee.metallib
parts=(melee bout foley spell show spar board ear brawl street)
running=()
# -fno-c++-static-destructors：程序退出时后台可能还在读人物和音效，全局的锁和表要是先拆了就崩
for m in $parts;do clang++ $mac $new -std=c++17 -O3 -fno-c++-static-destructors -fobjc-arc -MMD -MF ../bin/melee.$m.dep -c $m.mm -o ../bin/melee.$m.o & running+=$!;done
clang++ $mac $new -std=c++17 -O3 -fno-c++-static-destructors -fobjc-arc -MMD -MF ../bin/melee.scene.dep -c scene.mm -o ../bin/melee_scene.o & running+=$!      # 场景要外壳才能链接，单独一份给架构线
for j in $running;do wait $j;done
ld -r -o ../bin/melee.o ../bin/melee.${^parts}.o
sed -e 's/^[^:]*: *//' -e 's/ *\\$//' ../bin/melee.${^parts}.dep ../bin/melee.scene.dep | tr ' ' '\n' | grep '^\.\./' | sort -u > ../bin/melee.d
rm ../bin/melee.${^parts}.o ../bin/melee.${^parts}.dep ../bin/melee.scene.dep
clang++ $mac $new -std=c++17 -O3 -fno-c++-static-destructors -fobjc-arc bench.mm ../bin/melee.o -framework Cocoa -framework Metal -framework MetalPerformanceShaders -framework QuartzCore -framework ImageIO -framework CoreGraphics -lcompression -o ../bin/melee
