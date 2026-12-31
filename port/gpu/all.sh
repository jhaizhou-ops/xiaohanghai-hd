#!/bin/zsh
# 全部着色器过一遍转换器，看还有哪些写法没认得。all.sh
R=${0:A:h:h:h}; cd $R; O=port/gen/gpu/${SHADERS:-all};      # SHADERS=low SPLIT=1：安卓那套，不用 64 位整数
mkdir -p $O; rm -f $O/转.tag; K=$(.venv/bin/python -B main/pack/metals.py) || exit 1      # 转之前先记源码的指纹，转完才写下，打包时拿它核
V="-DVOYAGE97=1 -iquote coasts/sailing/source -iquote . -iquote ui/logbook -iquote coasts/sailing/build"
[[ -n ${SPLIT:-} ]] && V+=" -DPHONE_SEA=1"      # 手机没有“老电脑”那档，水面里那几样不编进去（ocean.metal）
one(){ local n=$1 f=$2; shift 2; .venv/bin/python -B port/gpu/air.py main/$f $O/$n $@ > $O/$n.txt 2>&1; }
one 航行 ocean.metal ${=V} & one 海战 ocean.metal ${=V} -DDUEL_DAMAGE=1 &
# 玩家捏的船：海上有这种船才装的那两份。源码先裁再转（main/forge/trim.py），裁出来是展开过的，转的时候不用再给开关
own(){ local to=$O/$1 from=$O/$1.metal; shift; (cd main && ../.venv/bin/python -B forge/trim.py $R/$from $R/$from.d $1 xcrun -sdk macosx metal -std=metal3.1 -DFORGE_SHIP=1 ${=V} ${@:2}) > $to.txt 2>&1 && .venv/bin/python -B port/gpu/air.py $from $to > $to.txt 2>&1; }
own 捏航行 ocean & own 捏海战 duel -DDUEL_DAMAGE=1 &
# 城镇、对话框、小游戏那些：照 main/towns/host/shaders.sh 的编法，港城的零件拼成一个文件
W=$(mktemp -d); T=main/towns; for f in $T/assets/breeze $T/passage/transition $T/host/lisbon main/ui/logbook/glass main/ui/logbook/games/games $T/square/plaza main/figure/rite main/figure/proof $T/host/easel main/play/crest/crest main/play/casino/casino main/melee/melee; do cp $f.metal $W/; done
for f in north sto/weather eng/weather coast/{traffic,weather,indies,pine,settlements} cities/{folk,crowd,paint,littoral,monsoon,east,caribbean}; do cat $T/ports/$f.metal; echo; done > $W/north.metal
part(){ .venv/bin/python -B port/gpu/air.py $1 $O/${1:t:r} -I $R/$T -I $R/main -I $R/main/melee -I $R/main/figure > $O/${1:t:r}.txt 2>&1; }
[[ -n ${SPLIT:-} ]] && { cp port/gpu/kit.metal $W/; for f in plaza north; do .venv/bin/python -B port/gpu/lite.py $f >> $W/$f.metal || exit 1; done; }      # 城里的简单画法，只有手机带着
k=0; for f in $W/*.metal; do part $f & (( ++k % 6 )) || wait; done; wait; rm -r $W
for t in $O/*.txt; do head -1 $t | cut -c1-150; sed -n '2,$p' $t | cut -c1-230 | head -8; done
print -rn -- $K > $O/转.tag
