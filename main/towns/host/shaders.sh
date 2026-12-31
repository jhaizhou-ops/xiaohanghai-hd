#!/bin/zsh
# 城镇着色器提前编好，放进 ../assets/shaders。以前每次开游戏第一次进城才现编源码，画面要停 1.7 秒，机器忙时停过 9 秒。
# 手机版：SDK=iphoneos MIN=-miphoneos-version-min=17.0 OUT=… shaders.sh
set -eu
cd "${0:A:h}/.."
SDK=${SDK:-macosx} MIN=${MIN:--mmacosx-version-min=14.0} OUT=${OUT:-assets/shaders}
work=$(mktemp -d); trap 'rm -rf $work' EXIT
mkdir -p $OUT
cp assets/breeze.metal $work/breeze.metal
cp passage/transition.metal $work/transition.metal
cp host/lisbon.metal $work/lisbon.metal
cp ../ui/logbook/glass.metal $work/glass.metal
cp ../ui/logbook/games/games.metal $work/games.metal
cp square/plaza.metal $work/plaza.metal
cp ../figure/rite.metal $work/rite.metal
cp ../figure/proof.metal $work/proof.metal
cp host/easel.metal $work/easel.metal
cp ../play/crest/crest.metal $work/crest.metal
cp ../play/casino/casino.metal $work/casino.metal
for f in north sto/weather eng/weather coast/{traffic,weather,indies,pine,settlements} cities/{folk,crowd,paint,littoral,monsoon,east,caribbean}; do cat ports/$f.metal; echo; done >$work/north.metal
jobs=()
for f in $work/*.metal; do xcrun -sdk $SDK metal $=MIN -w -I. -o $work/${f:t:r}.metallib $f & jobs+=$!; done
for j in $jobs; do wait $j; done
for f in $work/*.metallib; do cmp -s $f $OUT/${f:t} && touch $OUT/${f:t} || mv $f $OUT/; done
for f in $OUT/*.metallib; do [[ -e $work/${f:t:r}.metal ]] || rm $f; done      # 源码已经没有的旧成品
rm -f $OUT/town.binaryarchive
