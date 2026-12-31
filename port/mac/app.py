#!/usr/bin/env python3
"""出 Mac（Intel）试验版的 app：port/gen/mac/app/小航海时代（Intel 试验版）.app。先 build.py 编好。
做法就是 main/app/mac/build.py 那份原样执行，只换程序、着色器、名字和放的地方；它改了写法、对不上，这里当场停。资源包用同一个，一个字节不改。"""
import sys
from pathlib import Path
HOW=sys.argv[1:]                       # 试：照 build.py 的规矩，只给自己看
PORT=Path(__file__).resolve().parents[1];MAIN=PORT.parent/'main';OUT=PORT/'gen/mac';S=MAIN/'app/mac/build.py';t=S.read_text()
for a,b in [("out=MAIN/'app/bin/mac'",f"out=Path({str(OUT/'app')!r})"),("app=out/'小航海时代.app'","app=out/'小航海时代（Intel 试验版）.app'"),
  # 着色器换成 PLAIN_GPU 那份，放进去的位置不变
  ("(*(B/n for n in('ocean.metallib','duel.metallib','ocean_own.metallib','duel_own.metallib')),MAIN/'bin/melee.metallib',*(MAIN/'towns/assets/shaders').iterdir(),*(MAIN/'towns/host/baked').glob('*.bin'))","(MAIN/'towns/host/baked').glob('*.bin')"),
  ("for n,p in L.items():put(p,game/n)",f"M=Path({str(OUT/'shade')!r});L.update({{'main/bin/melee.metallib':M/'melee.metallib',**{{f'main/coasts/sailing/build/bin/{{n}}.metallib':M/f'{{n}}.metallib' for n in('ocean','duel','ocean_own','duel_own')}},**{{'main/towns/assets/shaders/'+f.name:f for f in (M/'town').iterdir()}}}})\nfor n,p in L.items():put(p,game/n)\nput(Path({str(PORT/'dl/astc/astc-encoder-5.1.0/LICENSE.txt')!r}),inside/'Resources/许可/astc-encoder.txt')"),
  ("put(B/'world',inside/'MacOS/world')",f"put(Path({str(OUT/'world')!r}),inside/'MacOS/world')"),
  ("CFBundleIdentifier=ID+'.play'","LSArchitecturePriority=['x86_64'],NSSupportsAutomaticGraphicsSwitching=True,CFBundleIdentifier=ID+'.play.intel'"),
  ("CFBundleName='小航海时代',CFBundleDisplayName='小航海时代'","CFBundleName='小航海时代 Intel 试验版',CFBundleDisplayName='小航海时代 Intel 试验版'")]:
    assert t.count(a)==1,('main/app/mac/build.py 改了写法，这里要跟着改',a);t=t.replace(a,b)
sys.path[:0]=[str(PORT/'mac')];import forge
sys.argv=['forge','intelgpu_kbl_gt2r0']
if forge.main():sys.exit('有管线在真 Intel 编译器上没过，不出包')      # 约一分钟
sys.argv=[str(S),*HOW];exec(compile(t,str(S),'exec'),{'__file__':str(S),'__name__':'__main__'})
