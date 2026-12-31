"""压缩包出好以后，在 Windows 上像玩家头一回那样走一遍：firstrun.py 图放哪。拿最新那个包，约 40 秒；做什么见 firstrun.ps1"""
import sys,subprocess as sp,time;from pathlib import Path
HERE=Path(__file__).resolve().parent;PORT=HERE.parent;sys.path[:0]=[str(HERE)];import win
Z=sorted((PORT/'gen/发布').glob('*.zip'),key=lambda p:p.stat().st_mtime)[-1];W='发布试';O=PORT/'gen/gpu/game'
print(win.ps(f'mkdir {W} -Force|Out-Null;Remove-Item {W}\\* -Recurse -Force -EA 0;(Get-ChildItem {W}).Count')[1])
c=O/'fr.cmd';v=O/'fr.vbs';c.write_text(f'@echo off\r\nchcp 65001>nul\r\ncd /d %~dp0\r\npowershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0firstrun.ps1" "%~dp0{Z.name}" "%USERPROFILE%\\{win.FAR}\\{W}" > "%~dp0out.txt" 2>&1\r\n',newline='')
v.write_text('CreateObject("WScript.Shell").Run Chr(34) & Replace(WScript.ScriptFullName,".vbs",".cmd") & Chr(34),0,True\r\n',newline='')
sp.run(['scp','-q',*win.SSH,str(Z),str(HERE/'firstrun.ps1'),str(c),str(v),f'{win.HOST}:{win.FAR}/{W}/'],check=True)
print(win.ps(f'''cd {W};(Get-FileHash "{Z.name}").Hash.ToLower();schtasks /create /tn uw4first /tr "wscript.exe $pwd\\fr.vbs" /sc once /st 23:59 /it /f 2>&1|Out-Null;schtasks /run /tn uw4first|Out-Null;for($i=0;$i -lt 200;$i++){{Start-Sleep 1;if((Get-Content log.txt -Encoding UTF8 -EA 0) -contains "走完"){{break}}}};schtasks /delete /tn uw4first /f|Out-Null;Get-Content log.txt -Encoding UTF8;"---";Get-Content out.txt -Encoding UTF8 -Tail 30;(Get-ChildItem *.png).Name''',540)[1])
D=Path(sys.argv[1]);D.mkdir(exist_ok=True)
sp.run(['scp','-q',*win.SSH,f'{win.HOST}:{win.FAR}/{W}/*.png',str(D)])
