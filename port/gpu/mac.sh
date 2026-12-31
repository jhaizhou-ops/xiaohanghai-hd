#!/bin/zsh
# Mac 真 Metal 那头的标准件：mac.sh 编；mac.sh 跑 <shot 的参数…>。航行整幕：mac.sh 编航行；SCENE='ORIGIN=11 HOUR=14' mac.sh 航行 <参数…>（着色器和素材用 main-build world 出的那份）
set -e; R=${0:A:h:h:h}; O=$R/port/gen/gpu; mkdir -p $O; cd $R/main
if [[ $1 == 编 ]]; then
 (xcrun -sdk macosx metal -std=metal3.1 -O3 -c ocean.metal -o $O/ocean.air && xcrun -sdk macosx metallib $O/ocean.air -o bin/ocean.metallib) &
 clang++ -std=c++17 -O2 -fno-c++-static-destructors -fobjc-arc -w -I coasts/sailing/source -iquote . -I . -c $R/port/gpu/shot.mm -o $O/shot.o &
 clang++ -std=c++17 -O2 -fobjc-arc -c $R/port/gpu/probe.mm -o $O/probe.o & wait
 F=(Foundation Metal AVFAudio AppKit MetalKit QuartzCore IOSurface CoreText ImageIO MetalPerformanceShaders CoreGraphics GameController); clang++ $O/shot.o $O/probe.o -framework ${^F/ /} -lcompression -o $O/shot_mac 2>/dev/null || clang++ $O/shot.o $O/probe.o $(printf -- '-framework %s ' $F) -lcompression -o $O/shot_mac
elif [[ $1 == 编航行 ]]; then
 clang -dynamiclib $R/port/gpu/opens.c -o $O/opens.dylib &
 clang++ -std=c++17 -O2 -fno-c++-static-destructors -fobjc-arc -w -DVOYAGE97=1 -iquote coasts/sailing/source -iquote . -iquote ui/logbook -iquote coasts/sailing/build -c $R/port/gpu/shot.mm -o $O/voyage.o &
 clang++ -std=c++17 -O2 -fobjc-arc -c $R/port/gpu/probe.mm -o $O/probe.o & wait
 clang++ $O/voyage.o $O/probe.o $(printf -- '-framework %s ' Foundation Metal MetalFX AVFAudio AppKit MetalKit QuartzCore IOSurface CoreText ImageIO MetalPerformanceShaders CoreGraphics GameController) -lcompression -o $O/voyage_mac
elif [[ $1 == 航行 ]]; then                               # 顺手记下读过的文件，win.py 照单送
 cd coasts/sailing; L=$(mktemp); env SILENT=1 WORLD_TEST=1 ${=SCENE} OPENS=$L DYLD_INSERT_LIBRARIES=$O/opens.dylib $O/voyage_mac ${@:2}
 until mkdir $O/files.锁 2>/dev/null; do sleep .1; done; touch $O/files.txt; { cat $O/files.txt; grep -v '^/' $L; } | sort -u > $L.2; mv $L.2 $O/files.txt; rm $L; rmdir $O/files.锁      # 几场并行时一个一个记
else exec $O/shot_mac ${@:2}; fi
