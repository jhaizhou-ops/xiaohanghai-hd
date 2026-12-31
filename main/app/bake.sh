#!/bin/zsh
# 录着色器的单子 bin/pipes.json：把航行、海战、船厂这些各跑一帧，记下真正用到哪些管线。每次打开照它先备好再进标题（warm.inc），没有它，头一次遇敌要现译三十秒。
# 不收机器码：那只认一款显卡。着色器和程序都没变就不重录；末了照玩家那样备一遍，单子有译不出的当场失败，这台机器上接着跑的走查也不用现译了。
set -eu
cd "${0:A:h}/.."
B=coasts/sailing/bin
work=$(mktemp -d);trap 'rm -rf $work' EXIT
clang -O1 -fobjc-arc -dynamiclib app/bake.m -framework Metal -framework Foundation -framework QuartzCore -o $work/bake.dylib
ready(){ (cd $B/..;EVERY=1 DYLD_INSERT_LIBRARIES=$work/bake.dylib bin/world warm 2>&1 | grep -E "先译|备着色器";exit $pipestatus[1]); }      # 顺带核一遍：成品里的函数是不是都备到了
fresh=1;for f in $B/{ocean,duel}.metallib bin/melee.metallib towns/assets/shaders/casino.metallib $B/world app/bake.m app/bake.sh app/pipes_more.json;do [[ $B/pipes.json -nt $f ]] || fresh=0;done
(( fresh )) && { ready;exit; }
rm -f $B/*.binaryarchive(N) $B/pipes.json;cd coasts/sailing
export SHIP_CODE=14 PORT_SCENE=1 OCEAN_CAPE=1 INSIGNIA=1 HOUR=14.25 SHOT=3 SEA=1 ORIGIN=50 WORLD_TEST=1 ENEMY_CODE=22
# 哪一路没成：报名字、怎么退的、日志末几行。程序跑完才往日志里写字，半路被杀日志就是空的，所以空的也要明说；整份日志留在 bin/没录成/，临时目录退出时就删了
fell(){ local n=$1 how=$2 log=$work/$1.log why="退 $2";(( how>128 )) && why="被信号 $signals[how-127] 停掉";(( how==0 )) && why="程序说跑完了，日志里却没有录成那一行"
    mkdir -p bin/没录成;cp $log bin/没录成/$n-$(date +%m%d-%H%M%S).log 2>/dev/null
    { print "[备着色器] $n 这一路没录成：$why，跑了 $((SECONDS-began)) 秒，机器负载$(sysctl -n vm.loadavg)";if [[ -s $log ]];then tail -8 $log;else print "[备着色器] $n 的日志是空的：没跑到头就没了";fi; } >&2;return 1; }
began=$SECONDS
kept(){ grep 备着色器 $work/$1.log || fell $1 0; }
one(){ local n=$1 how=(raw 1 1280x720 1 60 2);shift;[[ $n == yard ]] && how=(yard);env DYLD_INSERT_LIBRARIES=$work/bake.dylib BAKE=$work/$n.json $@ bin/world $how 2>$work/$n.log >/dev/null || { fell $n $?;return 1; }; kept $n; }
# 只要单子的：群战一场（白刃战的着色器全在里头，单挑也用这些），赌桌一张，大本营盖到一半的岸边
fray(){ env DYLD_INSERT_LIBRARIES=$work/bake.dylib BAKE=$work/fray.json LOOSE=1 SILENT=1 SHIP_CODE=15 ORIGIN=18 DEST=47 HOUR=14.5 AT97=94560,37920,2.0 SEA_DUEL=1 STEADY=1 DUEL_DEMO=1 SOLO_RAM=1 FULL_DECK=1 SOLO_ALL=1 bin/world raw 1 1280x720 1300 60 4 2>$work/fray.log >/dev/null || echo "[备着色器] 群战那趟收尾没走完（$?），单子够数就照用"; }
bet(){ local t=$PWD/../../play/casino;clang -O1 -fobjc-arc -w $t/try.m $t/book.c -o $work/bet -framework Cocoa -framework Metal -framework MetalKit -framework AVFoundation -framework CoreMedia -framework CoreVideo -framework CoreText -framework QuartzCore -framework ImageIO -lcompression 2>$work/bet.log && mkdir $work/casino && ln -s $t/art $work/casino/art && ln -s $PWD/../../towns/assets/shaders/casino.metallib $work/casino/casino.metallib && env DYLD_INSERT_LIBRARIES=$work/bake.dylib BAKE=$work/bet.json LOOSE=1 $work/bet $work/casino 录 640 360 1 7 /dev/null 2>$work/bet.log >/dev/null || { fell bet $?;return 1; }; kept bet; }
home(){ one home LOOSE=1 SILENT=1 HOMEPORT=40,0 HOMEPORT_AT=narvik ORIGIN=112 AT_ANCHOR=1; }
raid(){ one raid LOOSE=1 SILENT=1 HOMEPORT=40,0 HOMEPORT_AT=narvik ORIGIN=112 SEA_DUEL=1; }      # 在自己家门口开战：大本营的房子换海战那份着色器画
one world & a=$!; one battle SEA_DUEL=1 & b=$!; one yard & c=$!; fray & d=$!; bet & e=$!; home & f=$!; raid & g=$!; bad=();for n j in world $a battle $b yard $c fray $d bet $e home $f raid $g;do wait $j || bad+=$n;done;(( $#bad )) && { print -u2 "[备着色器] 七路里没成的：$bad";exit 1; }      # 都等完再退：先退会把临时目录删掉，还在跑的几路跟着报找不到 bet.log，盖住真正的错
# pipes_more.json：只有真窗口里才用到的（战报数字、换场、进城那几样），素材包线 2026-12-24 边玩边录的，手工并在这里
# w 是先后：玩家最快会碰到的在前。0 航行 1 海战 2 单挑群战 4 船厂、大本营 5 赌桌；3 是城里，warm.inc 自己数。几张单子里一样的只留最前一条
/usr/bin/python3 - $work <<'E'
import json,sys
all=[];have=[]
for n,w in('world',0),('battle',1),('fray',2),('yard',4),('home',4),('raid',4),('bet',5):
    new=json.load(open(f'{sys.argv[1]}/{n}.json'))
    if n=='fray' and sum((x.get('v') or ['']) [0]=='melee' for x in new)<40:sys.exit('[备着色器] 白刃战的没录全')
    for x in new:
        if n=='bet':                                    # 单开的那张桌子画在 BGRA 上，游戏里和别的层一样是 RGBA
            for c in x['c']:c[1]=70
        if x not in have:have.append(x);all.append(dict(x,w=w))
    print(f'[备着色器] {n} 到此 {len(all)} 条')
for x in json.load(open('../../app/pipes_more.json')):
    if {k:v for k,v in x.items() if k!='w'} not in have:all.append(x)
all.sort(key=lambda x:x['w'])
open('bin/pipes.json','w').write('[\n'+',\n'.join(json.dumps(x,sort_keys=True,separators=(',',':')) for x in all)+'\n]\n');print(f'[备着色器] 单子 {len(all)} 条')
E
cd ../..;ready || { rm -f $B/pipes.json;exit 1; }
