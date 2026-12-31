#!/bin/zsh
# 单看一例：one.sh <main|sdk> <偏移> <第几遍>。两边的寄存器和改过的内存摆出来比
cd ${0:A:h}/../..; F=port/gen/fuzz; M=$([[ $1 == main ]] && echo 0 || echo 1); print ${2#0x} >$F/one.txt
for e in arm x86; do MS=300 $F/$e main/towns/host/baked $M $F/one.txt 0 1 1 $3 2>$F/$e.log >/dev/null; done
print "== 原生 $(grep -c 改 $F/arm.log) 处改动 译文 $(grep -c 改 $F/x86.log)"; grep -E '信号|状态|停在|calls' $F/arm.log | tail -3; print --; grep -E '信号|状态|停在|calls' $F/x86.log | tail -3; diff $F/arm.log $F/x86.log | head -${4:-14}
