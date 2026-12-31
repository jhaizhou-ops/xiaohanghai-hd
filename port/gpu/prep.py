"""量准备页：prep.py Intel|NVIDIA。单独的测试目录，不碰玩家的。头一次开、原样再开、改一条着色器再开；每次报：准备页出没出、认出来几条、真译几条、从双击到能操作几秒。
头一次要真的是头一次：驱动自己也存译文，所以用 COLD 改掉每条着色器里“谁生成的”那个字，它就认不出。改一条是真改盘上那一条，量完还原。"""
import sys,time,random
from pathlib import Path
sys.path[:0]=[str(Path(__file__).resolve().parent)];import game;win=game.win
g=sys.argv[1];n=random.randrange(100,30000);H=f'prep{n}';SPV='game/main/coasts/sailing/build/bin/ocean.vk/'+(sys.argv[2] if len(sys.argv)>2 else 'waterF')+'.spv'
def run(what,most=240):
    game.os.environ['NAP']='1';t=time.time();game.go({'GAME_HOME':rf'%~dp0{H}','COLD':str(n)},g)
    r=win.ps(f'''cd {game.FAR};for($i=0;$i -lt {most*5};$i++){{if(Select-String -Path run.log -Pattern "\\[先译\\]" -Encoding UTF8 -Quiet){{if(Select-String -Path run.log -Pattern "\\[准备\\]" -Encoding UTF8 -Quiet){{break}}}};Start-Sleep -Milliseconds 200}};Start-Sleep 3;Get-Content run.log -Encoding UTF8|?{{$_ -match "\\[(准备|先译|现译|崩)\\]|RED|CRASH"}};"存着的 "+[int]((gci {H}/pipes-*.bin).Length/1KB)+" KB"''',most+60)[1]
    print('==',what);print(r.strip()[:1800],flush=True);game.shut();return r
run('头一次开');run('原样再开');k=f'$f="$pwd\\{game.FAR}\\{SPV}".Replace("/","\\");'
b=(game.PORT/'gen/gpu/all/航行'/Path(SPV).name).read_bytes();print('改一条：',Path(SPV).name,len(b),'字节')
try:win.ps(k+f'$b=[IO.File]::ReadAllBytes($f);[IO.File]::WriteAllBytes("$f.old",$b);$b[8]=$b[8] -bxor {n%251+1};[IO.File]::WriteAllBytes($f,$b)');run('改一条着色器再开')
finally:print(win.ps(k+f'if(Test-Path "$f.old"){{Move-Item "$f.old" $f -Force}};(Get-FileHash $f).Hash;Remove-Item {game.FAR}/{H} -Recurse -Force')[1].strip().lower()==__import__('hashlib').sha256(b).hexdigest() and '着色器还原了，测试目录清了' or '没还原，看看')
