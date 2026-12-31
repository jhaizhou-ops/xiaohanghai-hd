"""炮台战里手柄灵不灵（内测 某位玩家），走 Windows 自己读手柄那条路：padwin.py 输出目录 [进攻,拉进,推着进,两只]。旁边要有 pad.dll（port/win/drill/pad.c 编的）和存档 炮台进攻/save、炮台拉进/save（main/qa/输入/推杆炮台.py 摆的）
进攻：手柄按左，自己打过去；拉进：进了射程，城先开炮；推着进：左杆一直推着被拉进去；两只：第二个口上另有一只没人碰、杆子自己抖的（手柄软件多造出一只就是这样）
量：推右、推左一秒船头转几度，按住 B 一秒船停不停"""
import math,os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
import runwin_
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();坏=0;库=H/'xinput1_4.dll';shutil.copy(H/'pad.dll',库);A,B,LEFT=4096,8192,4
try:
    for 样 in (sys.argv[2] if len(sys.argv)>2 else '进攻,拉进,推着进,两只').split(','):
        d=O/样;(d/'voyage').mkdir(parents=True);shutil.copytree(H/('炮台进攻' if 样=='进攻' else '炮台拉进')/'save',d/'voyage/save',ignore=shutil.ignore_patterns('save.lock'));(d/'ctl.txt').write_text('');f=d/'log.txt';柄=d/'pad.txt'
        def pad(b=0,x=0,y=0):
            q=d/'p.tmp';q.write_text(f'{b} {x} {y} 0 0\n'+('0 0 0 0 0 1\n' if 样=='两只' else ''))
            for _ in range(200):
                try:os.replace(q,柄);return
                except OSError:time.sleep(.005)
        def hit(b,t=.12):pad(b);time.sleep(t);pad();time.sleep(.1)
        pad();e=dict({a:b for a,b in os.environ.items() if a not in('TOWN_TEST','HP_TEST')},PAD_FILE=str(柄),GAME_HOME=(H/'home').as_posix(),REMOTE=str(d/'remote.txt'),SILENT='1',DM_AUDIO_MUTE='1',SEA_VOYAGE=(d/'voyage').as_posix(),DM_CTL=(d/'ctl.txt').as_posix(),TITLE_FIRST='1',OPENING='0',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14.5',SHOT='3',SEA='1',ORIGIN='18',STREAM_LOG='1',NAV_LOG='1',STICK_LOG='1',VIEW_FREE='99999',RATE='1')
        p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(d/'remote.txt'),p);L=lambda:f.read_text(encoding='utf-8',errors='replace')
        S=lambda:[tuple(map(float,x)) for x in re.findall(r'^STICK ([\d.]+) (-?[\d.]+) .* 推 (-?[\d.]+) 停 (\d) 不动 \d 掌得 (\d) 快 (-?[\d.]+)',L(),re.M)]
        try:
            上街=代=0;z=time.time()+400      # 换过程序头一回开，着色器要现编几分钟
            while time.time()<z and p.poll() is None and not S():
                t=L()
                if '[账本] 起来' not in t and '[账本] 上街' not in t:
                    if '[存档] 载入' not in t:
                        with (d/'ctl.txt').open('a') as o:o.write('A\n')
                    time.sleep(1)
                else:
                    if 样=='进攻' and (re.findall(r'^NAV .* 页 (\d+) ',t,re.M) or ['0'])[-1]=='0':      # 没人说话时按 A 是入港，只按“进攻”
                        '进攻港口' in t or hit(LEFT);time.sleep(.8);continue
                    if 样=='推着进':
                        if 'SIEGE' not in t:pad(0,.3,.95);time.sleep(.5);pad(A,.3,.95);time.sleep(.12);pad(0,.3,.95)      # 开打以后一个新数都不报
                        time.sleep(.5)
                    else:hit(A);time.sleep(.8)
                    if 样=='两只' and time.time()-(上街:=上街 or time.time())>70:          # 说话点不掉：换键盘那条路点，好接着看战里
                        坏+=not 代;代=1
                        with (d/'ctl.txt').open('a') as o:o.write('A\n')
            if not S():坏+=1;print('不对',样,'没打起来',p.poll(),[l[:140] for l in L().splitlines() if re.search('当值|SIEGE',l)][-4:],flush=True);runwin_.snap(p.pid,O/f'{样}-没打起来.png');continue
            if 代:print('不对',样,'手柄点不掉说话，是键盘那条路代点的',flush=True)
            time.sleep(1.5);runwin_.snap(p.pid,O/f'{样}-开打.png')
            if 样=='推着进':x=S()[-1][2];ok=x>.2;坏+=not ok;print('过　' if ok else '不对',样,'手没松，战里还认这根杆',f'读到 {x}，期望 0.3',flush=True);pad();time.sleep(.5)
            if S()[-1][3]:hit(A);time.sleep(1.5)
            for 名,x,lo,hi in (('右到底一秒',1,-150,-20),('左到底一秒',-1,20,150)):
                n=len(S());pad(0,x,0);time.sleep(1);pad();time.sleep(.8);R=S()[n:];转=math.degrees(math.remainder(R[-1][1]-R[0][1],2*math.pi)) if R else 0;ok=lo<=转<=hi;坏+=not ok;print('过　' if ok else '不对',样,名,f'船头转了 {转:.0f} 度，杆读到 {max((abs(r[2]) for r in R),default=0):.2f}，掌得 {R[-1][4] if R else None}',flush=True)
            a=S()[-1][5];pad(B);time.sleep(1);pad();time.sleep(8);b=S()[-1][5];ok=a>8 and b<a*.4;坏+=not ok;print('过　' if ok else '不对',样,'按住 B 停船',*(['本来就快停了，不算'] if a<=8 else []),f'船速 {a:.1f} → {b:.1f}','程序',p.poll(),*[l[:110] for l in L().splitlines() if re.search(r'^SIEGE|\[崩\]|^END ',l)][:3],flush=True);runwin_.snap(p.pid,O/f'{样}-停船.png')
        finally:
            p.kill()
            try:p.wait(60)
            except Exception:pass
finally:
    time.sleep(1);库.unlink(missing_ok=True)
print('不对',坏);print('走完',flush=True)
