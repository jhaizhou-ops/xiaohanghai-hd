#!/bin/zsh
# 试编几条管线要多久：try.sh Intel|NVIDIA 随便一个没用过的数 "目录/顶点+像素 目录/计算 …"（目录在 uw4-gpu/var 里）
cd "${0:A:h:h:h}"; .venv/bin/python -B - "$@" <<'P'
import sys;sys.path[:0]=['port/gpu'];import game
g,cold,what=sys.argv[1:4];v='$HOME/uw4-gpu/var/';import re;print(re.sub(r'\S*uw4-gpu.var.','',game.win.ps(f'cd game;$env:GPU="{g}";$env:COLD="{cold}";$env:TRYSPV="'+' '.join(v+x for x in what.split())+'";cmd /c "小航海时代.exe > self.log 2>&1";Get-Content self.log -Encoding UTF8|?{$_ -match "试编|出错|崩"}',400)[1]))
P
