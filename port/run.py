#!/usr/bin/env python3
"""一条命令重跑四关，打印“期望 → 真结果”表。run.py [快]：快的那档函数对拍每个 4 遍、主角只跑一位、不量性能，约 1 分半；全跑约 5 分钟。
要先在本工作区跑过 zsh 交接/工具/备料.sh 和 cd main && ./main-build town（原生参照版从那里来）。不开窗口、不出声、不碰玩家存档（用仓库里的测试档的副本）。"""
import re,subprocess as sp,sys,time
from pathlib import Path
PORT=Path(__file__).resolve().parent;PY=str(PORT.parent/'.venv/bin/python');fast='快' in sys.argv;T=[]
def go(gate,what,cmd,find,want):
    t=time.time();r=sp.run([PY,'-B',*map(str,cmd)],capture_output=True,text=True,cwd=PORT.parent);o=r.stdout+r.stderr;m=re.findall(find,o);got=m[-1].replace(' | ',' / ') if m else '没跑完：'+' / '.join(o.strip().splitlines()[-3:])[:300]
    ok=bool(m) and not r.returncode;T.append((gate,what,want,got,ok));print(f'{"过" if ok else "没过"}  {gate} {what}：期望 {want} → {got}（{time.time()-t:.0f} 秒）',flush=True);return o
C=PORT/'check'
go('一','指令对拍',[C/'ops.py',*(['3','150'] if fast else ['6','300'])],r'真结果 (.*)','0 个编码不符')
go('一','舍入边角，标准答案用精确分数算',[C/'ties.py'],r'真结果 (.*)','不符 0')
go('一','点名函数',[C/'named.py',*(['800'] if fast else [])],r'真结果 (\d+)','不符 0')
go('一','原子操作和内存次序',[C/'atoms.py'],r'真结果 (.*)','0 项不对')
n='4' if fast else '16'
go('一','主程序全函数',[C/'fuzz.py','main',n],r'真结果 (.*?)；不算数','不符 0')
go('一','主程序全函数（全局量填上数）',[C/'fuzz.py','main',n,'--填'],r'真结果 (.*?)；不算数','不符 0')
go('一','系统库全函数',[C/'fuzz.py','sdk','3' if fast else '8'],r'真结果 (.*?)；不算数','不符 0')
go('二','x86 无画面走到标题，点新游戏',[PORT/'go.py','x86','boot'],r'(下一页 翻开了)','下一页翻开')
go('三','开局到过一个月，逐字节',[C/'month.py',*(['0'] if fast else ['all'])],r'真结果 (\d+ 份)','不同 0 份')
if not fast:go('三','标题点“开始新游戏”，演完开场进城，再做同一剧本',[C/'month.py','真开局'],r'真结果 (\d+ 份)','不同 0 份')
if not fast:go('三','加严版：每次调用从该回的地方回来',[C/'strict.py'],r'真结果 (.*)','0 处、做完')
if not fast:print(go('四','性能',[C/'perf.py'],r'一百天平均 毫秒 \| ([^|]+ \| [^|]+ \| [^|]+) \|','有数'))
print('\n| 关 | 量什么 | 期望 | 真结果 | 过没过 |\n|---|---|---|---|---|');[print('|',' | '.join((a,b,c,d,'过' if e else '**没过**')),'|') for a,b,c,d,e in T];sys.exit(not all(x[4] for x in T))
