#!/bin/zsh
# 编规则内核和城镇：内核源码在 main/kernel，城镇和界面的源文件从原处直接编，收成一块 kernel/host/town.o
set -eu
cd "${0:A:h}"
ROOT=${PWD:h:h:h} K=../../kernel/host
zsh shaders.sh & shaders=$!
zsh ../../melee/build.sh        # 陆上单挑在城里演，播放器链进来
for goal in prune town.o; do make -s -j8 -C $K $goal PYTHON="$ROOT/.venv/bin/python"; done >compile.log 2>&1 || { tail -20 compile.log; exit 1; }
# 挂钩烤进一份代码副本，Mac 和手机都用它
B=../../../build/patched_v131072
if [[ ! baked/main.patched.bin -nt bake.c || ! baked/main.patched.bin -nt ../../ui/logbook/hooks.h || ! baked/main.patched.bin -nt ../../ui/logbook/hookbase.h || ! baked/main.patched.bin -nt $B/main.patched.bin ]]; then
    clang -O1 -Wall -Wno-format bake.c -o $K/gen/bake && $K/gen/bake $B baked
fi
wait $shaders
