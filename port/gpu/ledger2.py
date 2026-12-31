"""旧账作废：拿一本记了二十条的老账（驱动号照实），开一局，看整本作废没有；再拿一本只记五条的，看留没留"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();头=''
for n in(0,20,5):
    家=O/f'家{n}';家.mkdir();[shutil.copy(p,家) for p in (H/'home').iterdir() if p.is_file() and p.name.startswith(('pipes-','shapes')) and not p.name.endswith('.no')];n and (家/'pipes-intel.no').write_bytes(('\n'.join([头]+[f'duel.vk/x{i}.108=0 {i:016x}' for i in range(n)])+'\n').encode())
    f=O/f'{n}.txt';p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=dict(os.environ,GAME_HOME=家.as_posix(),SILENT='1',DM_AUDIO_MUTE='1'),stdout=f.open('wb'),stderr=sp.STDOUT);t=time.time()
    while p.poll() is None and time.time()-t<60 and '[准备]' not in f.read_text(encoding='utf-8',errors='replace'):time.sleep(.4)
    x=f.read_text(encoding='utf-8',errors='replace');p.kill();p.wait();头=头 or (家/'pipes-intel.no').read_text().splitlines()[0];print(头,n,'条的账，开过以后剩',len((家/'pipes-intel.no').read_text().splitlines())-1,re.findall(r'\[显卡\] 上回[^\n]*',x)[:3],flush=True);shutil.rmtree(家,ignore_errors=True)
print('走完')
