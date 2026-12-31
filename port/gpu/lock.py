"""存档锁：同一份存档只许开一个。lock.py ——在本机跑，那头用测试目录里的存档 home/lock。照 交接/交付/存取文件.md“Windows 的锁”的四步。"""
import subprocess as sp,sys,re,time
from pathlib import Path
sys.path[:0]=[str(Path(__file__).resolve().parent)];import game;win=game.win
E={'GPU':'Intel','SILENT':'1','GAME_HOME':r'%~dp0home','SEA_VOYAGE':r'%~dp0home/lock'}      # 停在标题，那时存档已经挂上
MARK='混音器开了|别的程序正开着|退出'
def up(n,secs=100,**more):                                  # 开第 n 个，等它挂上存档（换过着色器头一次开要现编，会慢），返回它的日志
    c=game.O/f'lock{n}.cmd';v=game.O/f'lock{n}.vbs';e={**E,'REMOTE':rf'%~dp0lock{n}.txt',**more}
    c.write_text('@echo off\r\nchcp 65001>nul\r\ncd /d %~dp0\r\n'+''.join(f'set "{a}={b}"\r\n' for a,b in e.items() if b)+f'"小航海时代.exe" > lock{n}.log 2>&1\r\n>>lock{n}.log echo 退出 %errorlevel%\r\n',newline='')
    v.write_text('CreateObject("WScript.Shell").Run Chr(34) & Replace(WScript.ScriptFullName,".vbs",".cmd") & Chr(34),0,True\r\n',newline='');sp.run(['scp','-q',*win.SSH,str(c),str(v),f'{win.HOST}:{win.FAR}/{game.FAR}/'],check=True)
    win.ps(f'cd {game.FAR};$v="$pwd\\lock{n}.vbs";schtasks /create /tn uw4lock{n} /tr "wscript.exe $v" /sc once /st 23:59 /it /f 2>&1|Out-Null;schtasks /run /tn uw4lock{n}|Out-Null;$t=Get-Date;while(((Get-Date)-$t).TotalSeconds -lt {secs} -and !(Select-String -Path lock{n}.log -Pattern "{MARK}" -Encoding UTF8 -Quiet -EA 0)){{Start-Sleep -Milliseconds 300}};Start-Sleep 16;schtasks /delete /tn uw4lock{n} /f|Out-Null',150);return log(n)
def log(n):return win.ps(f'cd {game.FAR};Get-Content lock{n}.log -Encoding UTF8',60)[1]
def ids():return win.ps(f'cd {game.FAR};Get-Process 小航海时代 -EA 0|?{{(Split-Path $_.Path) -eq "$pwd"}}|Sort-Object StartTime|%{{$_.Id}}',60)[1].split()
def quit_(n):win.ps(f'cd {game.FAR};Set-Content lock{n}.txt quit;Start-Sleep 14',60)
bad=0
def say(ok,t):
    global bad;bad+=not ok;print('过　' if ok else '不对',t,flush=True)
pick=lambda t:[l[:170] for l in t.splitlines() if re.search('RED|mount save|save commit|锁|退出|崩|CRASH',l)][-7:]
game.shut();time.sleep(1);[win.ps(f'Stop-Process -Id {i} -Force',30) for i in ids()];time.sleep(6)      # 这个目录里我自己先前开的，先关掉，不然数不清
win.ps(f'cd {game.FAR};Remove-Item home/lock -Recurse -Force -EA 0;del lock*.log,lock*.txt -EA 0',60)
a=up(1);p=ids();say(len(p)==1,f'头一个开着：{p}');print(*pick(a),sep='\n')
b=up(2);q=ids();say('别的程序正开着这份存档' in b,'第二个看见有人开着，自己停');say(q==p,f'只剩头一个：{q}');print(*pick(b),sep='\n')
a=log(1);say('退出' not in a and 'RED' not in a,'头一个照常，没有红字')
win.ps(f'Stop-Process -Id {p[0]} -Force',30);c=up(3);say(len(ids())==1 and '锁攥不上' not in c and '别的程序正开着' not in c,'强行结束后马上再开，进得去');print(*pick(c),sep='\n')
quit_(3);say(not ids(),'正常退出');c=log(3);say('退出 0' in c,'退出码 0');d=up(4);say(len(ids())==1 and '锁攥不上' not in d and '别的程序正开着' not in d,'再开，进得去');print(*pick(c),'--',*pick(d),sep='\n');quit_(4)
win.ps(f'cd {game.FAR};del lock*.log -EA 0',30);up(5,ONE_ONLY='1');p=ids();b=up(6,ONE_ONLY='1');say(ids()==p and len(p)==1 and '退出 0' in b and '[启航]' not in b,'图标双击两回：第二个不开，安静退出');quit_(5)
win.ps(f'cd {game.FAR};Remove-Item home/lock -Recurse -Force -EA 0;del lock*.* -EA 0',60);sys.exit(bad)
