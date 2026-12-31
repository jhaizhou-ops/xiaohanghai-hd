#!/bin/zsh
# run_voyage.sh <native|x86> <剧本> <存档目录> <写到哪>。不开窗口、不出声；缓存目录另放一份，不碰玩家的
R=${0:A:h:h:h}; P=$R/port/gen; W=$1; T=$P/home-$W-$$; mkdir -p $T/Library/Caches ${3} ; case $W in native) X=$P/native/voyage;; strict) X=$P/voyage-strict;; *) X=$P/voyage;; esac
cd $R/main/coasts/sailing && CFFIXED_USER_HOME=$T HOME=$T SILENT=1 DM_AUDIO_MUTE=1 $X ${@:2}; r=$?; rm -rf $T; exit $r
