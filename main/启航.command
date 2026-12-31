#!/bin/zsh
# Default to a port with scheduled traffic. Honor specific destinations.
set -euo pipefail
keep=0
cd "${0:A:h}"
case "${1:-}" in
  --help) print '启航.command [港号、补给站号或中文名] [00–33 船号]。不带参数接着上次的航程走，没有存档就先到标题选主角；带参数是另开一趟临时的，不留进度，也不动上次的航程。M 海图，回车进出港，P 进城，看见敌船后 J 追击（靠近即在原海面开战），F 赏景，Esc 设置。两艘僚舰一直随行。
--new [港号] [船号] 从头开一趟，旧航程改名留在 save/ 里。不写港号就先到标题选主角。
--mates 14,13,6 [港号] [船号] 指定随行僚舰，最多四艘。
--duel [我舰] [敌舰] [0 演示|1 手动|2 原厂武装] [我方僚舰] [敌方僚舰] 直接打一场，僚舰以逗号分隔、各最多四艘，如 --duel 15 22 0 14,13 23,8。
--town [港名] 直接进城。'; exit 0 ;;
  --mates)
    if [[ ! ${2:-} =~ '^[0-9]{1,2}(,[0-9]{1,2}){0,3}$' ]]; then print -u2 '僚舰请写成 14,13,6 这样的船号，最多四艘。'; exit 2; fi
    for code in ${(s:,:)2}; do if (( 10#$code > 33 )); then print -u2 '船号请使用 00 至 33。'; exit 2; fi; done
    export MATES=$2; shift 2 ;;
  --new) shift; if [[ -d save/voyage ]]; then mv save/voyage "save/voyage-$(date +%m%d-%H%M%S)"; fi; keep=1 ;;
  --town) shift; exec ./towns/全港口·试玩.command "$@" ;;
  --duel) shift; exec ./34型·逐炮海战.command "$@" ;;
  --fleet) shift; exec ./原生4K风暴护航.command "$@" ;;
  --ships) shift; exec ./34型·全船试航.command "$@" ;;
esac
# 海陆一本账和这趟航程都在这里。
if (( keep || $# == 0 )) && [[ -z ${MATES:-} ]]; then export SEA_VOYAGE=$PWD/save/voyage; fi
if (( $# == 0 )) && [[ -z ${MATES:-} ]]; then export TITLE_FIRST=1; fi      # 没有存档就先到标题选主角
port=${1:-P18}
ship=${2:-${SHIP_CODE:-15}}
if [[ ! $ship =~ '^[0-9]{1,2}$' ]] || (( 10#$ship > 33 )); then
    print -u2 '船号请使用 00 至 33。'; exit 2
fi
export SHIP_CODE=$((10#$ship))
if (( $# > 0 )); then shift; fi
if (( $# > 0 )); then shift; fi
exec ./coasts/全港整船试航.command "$port" "$@"
