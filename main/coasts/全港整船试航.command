#!/bin/zsh
set -euo pipefail
cd "${0:A:h}/sailing"
if (( $# )); then
    choice=$1
    shift
else
    print '全港整船试航　·　约 1700 年　·　15 号战列舰'
    print '96 座港城和 24 个补给站。可输入中文名、P21 或 S02。'
    print '回车进入马六甲。输入 S13 看亚速尔，S18 看北海道，P46 看下缅甸河口。'
    read -r 'choice?输入港口或补给站　'
    choice=${choice:-P47}
fi
case "$choice" in
    亚速尔|英雄港) choice=S13 ;;
    卡亚俄) choice=S17 ;;
    丁茵|阿瓦) choice=P46 ;;
    拉瓜伊拉) choice=P96 ;;
    拉纳卡) choice=P21 ;;
esac
port=$(awk -F '\t' -v word="$choice" 'BEGIN {
    gsub(/^[[:space:]]+|[[:space:]]+$/,"",word)
    if(word~/^[sS][0-9]+$/) word=sprintf("S%02d",substr(word,2)+0)
    else if(word~/^[pP]?[0-9]+$/){sub(/^[pP]/,"",word);word=sprintf("P%02d",word+0)}
}
($1==word || $2==word) && $1!="P88" {print NR-1;exit}' assets/ports.tsv)
[[ -n "$port" ]] || { print -u2 '未找到对应港口或补给站。P88 保留为历史水域。'; exit 2; }
unset DEST OFFING_WATCH
export SHIP_CODE=${SHIP_CODE:-15} ORIGIN="$port" HOUR=14.5 DAY_CYCLE=${DAY_CYCLE:-240} RATE=1 SEA=1 AT_ANCHOR=1
exec ./run "$@"
