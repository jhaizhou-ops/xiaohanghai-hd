#!/usr/bin/env python3
"""把编好的程序摆成一个能拷到 Windows 上双击的夹子：lay.py 出到哪个空夹。给只拿到公开代码、编译用零件和资源包的人用（步骤见仓库根目录 README 的“编 Windows 电脑版”）。
素材取 铺资源.py 铺在根目录的 素材/，里头的着色器是手机那套，这里换成电脑那套；原版机器码取 main/towns/host/baked。资源包不进这个夹子，放在它旁边。
game.py 包 是作者出正式包用的，要和主仓逐份比，别人用不上"""
import shutil,sys
from pathlib import Path
import game
ROOT=game.ROOT;F=ROOT/'素材';D=Path(sys.argv[1]).resolve();B=ROOT/'main/towns/host/baked'
if not (F/'res.txt').exists():sys.exit('没有 素材/：先跑 port/铺资源.py')
if D.exists() and any(D.iterdir()):sys.exit(f'{D} 不是空的')
if bad:=game.stale():sys.exit('程序和素材对不上：'+bad)
L={('' if p.relative_to(F).parts[0]=='许可' else 'game/')+p.relative_to(F).as_posix():p for p in F.rglob('*') if p.is_file() and '.vk/' not in p.as_posix() and p.name!='shaders.tag'}
L|={'game/main/towns/host/baked/'+p.name:p for p in B.iterdir()}|{'game/main/coasts/sailing/build/bin/shapes.txt':game.HERE/'shapes.txt'}|game.papers()|game.free()
for d,N in game.SHADE.items():
    for n,o in N:
        at=game.PORT/'gen/gpu/all'/o;L|={f'game/main/{d}/{n}.vk/{p.name}':p for p in at.iterdir() if p.suffix in('.spv','.json','.bin')}|{f'game/main/{d}/{n}.vk/own/{p.parent.name}/{p.name}':p for p in (at/'own').glob('*/*')}
        q=D/f'game/main/{d}/{n}.metallib';q.parent.mkdir(parents=True,exist_ok=True);q.write_text('Vulkan');L.pop(f'game/main/{d}/{n}.metallib',None)      # 程序先问这个文件在不在，内容不读
L|={p.name:p for p in(game.O/'小航海时代.exe',*game.CGP.SHIP,*game.AVP.DLLS)}
if lost:=[n for n,p in L.items() if not p.exists()]:sys.exit(f'缺 {len(lost)} 个：'+' '.join(lost[:12]))
for n,p in L.items():(D/n).parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,D/n)
(D/'game/stamp.txt').write_text('0.1.0（自己编的）',encoding='utf-8');print(D,len(L),'个文件，旁边再放上',(F/'res.txt').read_text(encoding='utf-8').split('\t')[2].join(('小航海时代-资源包-','.hailu')))
