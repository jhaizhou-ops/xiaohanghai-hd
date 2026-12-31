#!/bin/zsh
# 选路对比。race.sh <dynarmic 源码目录> <dynarmic 构建目录>。没给就只比原生和事先译好的
cd ${0:A:h}; G=../gen; mkdir -p $G/race; I=(-w -O2 -std=c++20 -I../rt -I.); X=(-arch x86_64 -march=x86-64-v2)
clang++ $I -DWAY=0 race.cc -o $G/race/0 && clang++ $X $I -DWAY=1 race.cc $G/xl.a -o $G/race/1 || exit 1
clang++ $X $I -DWAY=4 race.cc $G/xl.a -o $G/race/4 && ../../.venv/bin/python -B ../build.py --arm >/dev/null && clang++ $I -DWAY=3 -DXLARM race.cc $G/xl_arm.a -o $G/race/3 || exit 1
W=(0 1 4 3)
if [[ -n ${2:-} ]]; then clang++ $X $I -DWAY=2 -I$1/src race.cc $G/xl.a $2/src/dynarmic/libdynarmic.a $2/externals/fmt/libfmt.a $2/externals/zydis/libZydis.a $2/externals/zydis/zycore/libZycore.a $2/externals/mcl/src/libmcl.a -o $G/race/2 || exit 1; W+=2; fi
for i in $W; do $G/race/$i ../../main/towns/host/baked 2>/dev/null >$G/race/$i.txt || print "$i 没跑完 $?"; done
python3 - $G/race $W <<'P'
import sys
d=sys.argv[1];w=sys.argv[2:];T=[[l.rstrip('\n').split('\t') for l in open(f'{d}/{i}.txt')] for i in w];N={'0':'原生','1':'事先译好','2':'运行时翻译','3':'译文编成 ARM','4':'译文 x86 直接叫'}
print('| 函数 | '+' | '.join(f'{N[i]} 纳秒' for i in w)+' | '+' | '.join(f'{N[i]}是原生的几倍' for i in w[1:])+' | 头一次调用 微秒 | 结果一致 |')
for r in zip(*T):
    if len(r[0])<4:print('  '.join([r[0][0]]+[x[1] for x in r]));continue
    b=float(r[0][1]);print('|',r[0][0],'|',' | '.join(x[1] for x in r),'|',' | '.join(f'{float(x[1])/b:.1f}' for x in r[1:]),'|',' / '.join(x[2] for x in r),'|','是' if len({x[3] for x in r})==1 else '否 '+' '.join(x[3] for x in r),'|')
P
