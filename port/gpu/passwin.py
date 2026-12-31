"""驱动在“开始画一趟”里崩了（内测 某位玩家，UHD 630）：passwin.py 输出目录 第几趟。直接开一场海战，PASS_CRASH=n 让第 n 趟在系统库里真崩一下：该写下这一趟画的是什么、记住这块显卡、自己重开；重开的那份走老式画布通道，接着画得出来。记号留在 home/old-pass.txt，后头接着走别的"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();sys.stdout.reconfigure(encoding='utf-8',line_buffering=True);home=H/'home';记=home/'old-pass.txt';记.unlink(missing_ok=True);坏=0
def ok(w,good,got):global 坏;坏+=not good;print('过　' if good else '不对',w,'→',str(got)[:600],flush=True)
WAR=dict(WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',SHIP_CODE='15',ENEMY_CODE='15',MATES='14,8',ENEMY_MATES='14,8',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1')
(O/'v').mkdir();f=O/'log.txt';old={p.name for p in (home/'logs').glob('*')} if (home/'logs').exists() else set();e=dict(os.environ,GAME_HOME=home.as_posix(),REMOTE=str(O/'remote.txt'),SEA_VOYAGE=(O/'v').as_posix(),SILENT='1',PASS_CRASH=sys.argv[2],BOX='1',**WAR);p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);t=time.time()
夹=lambda:[p for p in (home/'logs').glob('*') if p.name not in old] if (home/'logs').exists() else []
文=lambda:{q:q.read_text(encoding='utf-8',errors='replace') for d in 夹() for q in ([d] if d.is_file() else d.rglob('*')) if q.is_file()}
全=lambda:f.read_text(encoding='utf-8',errors='replace')+'\n'.join(文().values())
while time.time()-t<400 and p.poll() is None:time.sleep(.5)
ok('头一份自己收了',p.poll() is not None,f'{time.time()-t:.0f} 秒，退出码 {p.poll()}');x=全();m=re.search(r'\[显卡\] 驱动在开画的时候崩了.*',x);ok('写下这一趟是什么',bool(m),m and m[0]);ok('记住这块显卡',记.exists(),记.exists() and 记.read_text(encoding='utf-8',errors='replace').strip())
z=time.time()+420;拍=lambda:max([int(a) for v in list(文().values())[-1:]+[全()] if '走老式画布通道' in v for a in re.findall(r'GPU_BUDGET tick=(\d+)',v[v.rfind('走老式画布通道'):])] or [0])
while time.time()<z and 拍()<600:time.sleep(2)
x=全();ok('重开的那份走老通道',"走老式画布通道" in x,re.findall(r'\[显卡\] 走老式画布通道.*',x)[-1:]);ok('接着打，画得出来',拍()>=600,f'{拍()} 拍，崩 {len(re.findall(r"崩在",x))} 回')
q=O/'r.tmp';n=f'PW{os.getpid()}';q.write_text(f'shot {n}\n');os.replace(q,O/'remote.txt');time.sleep(3);r=H/'game/main/coasts/sailing'/n
if r.exists():
    from PIL import Image
    b=r.read_bytes();w,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');Image.frombytes('RGB',(w,h),b[8:],'raw','BGRX').resize((960,540)).save(O/'重开以后.png');r.unlink()
sp.run(['powershell','-NoProfile','-Command',f"Get-Process|?{{$_.Path -eq '{H/'小航海时代.exe'}'}}|Stop-Process -Force"]);print('不对',坏);print('走完',flush=True)
