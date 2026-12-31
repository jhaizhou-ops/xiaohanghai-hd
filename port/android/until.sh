#!/bin/zsh
# until.sh 要等的字 最多几秒：等游戏日志里出现这句，或者它没了
cd ${0:A:h:h:h};for i in $(seq 1 $(( $2/2 )));do L=$(.venv/bin/python -B port/android/apk.py 看 3000 2>/dev/null);print -r -- "$L" | grep -qE "$1|没在跑" && break;sleep 2;done;print -r -- "$L" | grep -v '缺 Skia\|慢编' | tail -${3:-25} | cut -c1-260
