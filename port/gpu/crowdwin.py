"""海面上摆几支船队（CROWD104），各每秒几张、显卡每张多少毫秒：crowdwin.py 多远 支数,支数…。五条一支，和我们同向同速，每趟一样；末尾拍一张"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
H=Path(__file__).resolve().parent;O=H/'船队';shutil.rmtree(O,ignore_errors=True);O.mkdir();远=sys.argv[1]
for s in(sys.stdout,sys.stderr):s.reconfigure(encoding='utf-8',line_buffering=True)
SEA=dict(WORLD_TEST='1',TEST_STEER='1',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14.5',SHOT='3',SEA='1',ORIGIN='50',RATE='1',STREAM_LOG='1',SILENT='1',DAY_CYCLE='0',AT97='110400,37400,0',MATES='14,8,20,4')      # 开阔海面，和 main/qa/海上世道 那两支同一处；贴着港摆，船队大半在镜头外
for n in sys.argv[2].split(','):
    d=O/n;d.mkdir();(d/'v').mkdir();r=d/'remote.txt';e=dict(os.environ,GAME_HOME=(H/'home').as_posix(),REMOTE=str(r),SEA_VOYAGE=(d/'v').as_posix(),**SEA,**({'CROWD104':f'{n},{远},900'} if n!='0' else {}));p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=(d/'log.txt').open('wb'),stderr=sp.STDOUT);L=lambda:(d/'log.txt').read_text(encoding='utf-8',errors='replace');t=time.time()
    while 'STEP 1 ' not in L() and p.poll() is None and time.time()-t<240:time.sleep(.3)
    def pic(m):
        q=H/f'game/main/coasts/sailing/CW{os.getpid()}';q.unlink(missing_ok=True);(d/'r.tmp').write_text(f'shot CW{os.getpid()}\n');os.replace(d/'r.tmp',r);time.sleep(1.5)
        if q.exists():
            from PIL import Image
            b=q.read_bytes();W,h=int.from_bytes(b[:4],'little'),int.from_bytes(b[4:8],'little');im=Image.frombytes('RGB',(W,h),b[8:],'raw','BGRX');im.thumbnail((960,540));im.save(O/f'{n}{m}.png');q.unlink()
    while not re.search(r'GPU_BUDGET tick=9[2-9]\d',L()) and p.poll() is None and time.time()-t<300:time.sleep(.1)      # 第 900 帧摆上，摆上就量：船快，久了会把它们甩没
    pic('头');k=len(L());time.sleep(8);x=L()[k:];pic('尾')
    m=[(int(a),float(g),float(b)) for a,g,b in re.findall(r'GPU_BUDGET tick=(\d+) gpu_ms=([\d.]+) .*?end=([\d.]+)',x)];ms=sorted(g for _,g,_ in m);gap=sorted(b[2]-a[2] for a,b in zip(m,m[1:]) if b[0]==a[0]+1)
    码=p.poll();p.kill();p.wait()
    print(f'{n} 支：每秒 {(m[-1][0]-m[0][0])/(m[-1][2]-m[0][2]):.0f} 张，显卡每张中位 {ms[len(ms)//2]:.1f}、九成五 {ms[len(ms)*95//100]:.1f} 毫秒；两张隔得最久 {gap[-1]*1e3:.0f} 毫秒｜程序 {码}' if len(m)>50 else f'{n} 支：没读数，程序 {码}',*[l[:120] for l in L().splitlines() if '[RED]' in l and '欠料' not in l or '[崩]' in l][:2],flush=True)
print('走完',flush=True)
