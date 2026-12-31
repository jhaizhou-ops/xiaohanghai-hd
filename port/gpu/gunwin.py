"""开炮的火光、硝烟、命中、落水的水花画没画出来：gunwin.py 输出目录 档,档（0 性能 1 1080P 2 4K）。每档打一局，日志里一有齐射、命中、落水就拍，图名带着是哪一样、过了几毫秒"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path;from PIL import Image
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();A=H/'game/main/coasts/sailing'
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
for fine in sys.argv[2].split(','):
    d=O/fine;d.mkdir();(d/'v').mkdir();rem=d/'remote.txt';f=d/'log.txt';e=dict(os.environ,GAME_HOME=(H/'home').as_posix(),REMOTE=str(rem),SEA_VOYAGE=(d/'v').as_posix(),SILENT='1',FINE=fine,WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',SHIP_CODE='15',ENEMY_CODE='15',MATES='14,8',ENEMY_MATES='14,8',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1',DUEL_TRACE='1')
    p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);L=lambda:f.read_text(encoding='utf-8',errors='replace');t=time.time()
    while 'SALVO' not in L() and p.poll() is None and time.time()-t<120:time.sleep(.01)
    n=0;seen=len(L());got=[]
    while n<14 and p.poll() is None and time.time()-t<200:
        x=L()[seen:];m=re.findall(r'^(SALVO|HIT|WATER)\b',x,re.M)
        if not m and n%3:time.sleep(.004);
        elif m or not n%3:
            seen=len(L());name=f'GW_{fine}_{n:02}';(d/'r.tmp').write_text(f'shot {name}\n');os.replace(d/'r.tmp',rem);q=A/name;a=time.time()
            while not q.exists() and time.time()-a<3:time.sleep(.004)
            time.sleep(.08);got.append((name,'+'.join(sorted(set(m))) or '平'));n+=1
    time.sleep(.5);x=L();码=p.poll();p.kill();p.wait()
    for name,w in got:
        q=A/name
        if q.exists():b=q.read_bytes();W,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');Image.frombytes('RGB',(W,h),b[8:],'raw','BGRX').save(O/f'{name}_{w}.png');q.unlink()
    print('档',fine,'程序',码,'图',len(got),{k:len(re.findall('^'+k+r'\b',x,re.M)) for k in('SALVO','HIT','WATER')},*re.findall(r'\[显卡\] (?:没编成|驱动不收).*|\[启航\] 画质.*',x)[:4],flush=True)
print('走完',flush=True)
