"""炮台战里键盘灵不灵（内测 某位玩家：索法拉被炮击、开战后左右和升降帆都按不动，鼠标点得动），走 Windows 自己收键那条路（remote.mm 往窗口发真的按下、抬起）：keywin.py 输出目录 [方向键,字母键]。旁边要有存档 炮台拉进/save（main/qa/输入/推杆炮台.py 摆的，padwin.py 用的同一份）
方向键：← → ↑ ↓；字母键：A D W S
量：按左、按右一秒船头转几度；船头先转离岸边，按两下降帆船停不停，按两下升帆走不走"""
import math,os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
import runwin_
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();坏=0
try:
    for 样 in (sys.argv[2] if len(sys.argv)>2 else '方向键,字母键').split(','):
        d=O/样;(d/'voyage').mkdir(parents=True);shutil.copytree(H/'炮台拉进'/'save',d/'voyage/save',ignore=shutil.ignore_patterns('save.lock'));(d/'ctl.txt').write_text('');f=d/'log.txt'
        def do(c,t=0):
            with (d/'remote.txt').open('a') as o:o.write(c+'\n')
            time.sleep(t)
        左,右,升,降=(65,68,87,83) if 样=='字母键' else (37,39,38,40)
        e=dict({a:b for a,b in os.environ.items() if a not in('TOWN_TEST','HP_TEST')},GAME_HOME=(H/'home').as_posix(),REMOTE=str(d/'remote.txt'),SILENT='1',DM_AUDIO_MUTE='1',SEA_VOYAGE=(d/'voyage').as_posix(),DM_CTL=(d/'ctl.txt').as_posix(),TITLE_FIRST='1',OPENING='0',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14.5',SHOT='3',SEA='1',ORIGIN='18',STREAM_LOG='1',NAV_LOG='1',STICK_LOG='1',VIEW_FREE='99999',RATE='1')
        p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(d/'remote.txt'),p);L=lambda:f.read_text(encoding='utf-8',errors='replace')
        S=lambda:[tuple(map(float,x)) for x in re.findall(r'^STICK ([\d.]+) (-?[\d.]+) .* 推 (-?[\d.]+) 停 (\d) 不动 \d 掌得 (\d) 快 (-?[\d.]+)',L(),re.M)]
        try:
            z=time.time()+400      # 换过程序头一回开，着色器要现编几分钟
            while time.time()<z and p.poll() is None and not S():
                t=L()
                if '[账本] 起来' not in t and '[账本] 上街' not in t:
                    if '[存档] 载入' not in t:
                        with (d/'ctl.txt').open('a') as o:o.write('A\n')
                    time.sleep(1)
                else:
                    if 'SIEGE' not in t:do('key 13 .1')
                    time.sleep(1.2)
            if not S():坏+=1;print('不对',样,'没打起来',p.poll(),[l[:140] for l in L().splitlines() if re.search('当值|SIEGE',l)][-4:],flush=True);runwin_.snap(p.pid,O/f'{样}-没打起来.png');continue
            time.sleep(1.5);runwin_.snap(p.pid,O/f'{样}-开打.png')
            if S()[-1][3]:do('key 13 .1',1.5)
            for 名,k,lo,hi in (('按左一秒',左,4,150),('按右一秒',右,-150,-4)):
                n=len(S());do(f'key {k} 1',2.2);R=S()[n:];转=math.degrees(math.remainder(R[-1][1]-R[0][1],2*math.pi)) if R else 0;ok=lo<=转<=hi;坏+=not ok;print('过　' if ok else '不对',样,名,f'船头转了 {转:.0f} 度',flush=True)
            for _ in range(3):do(f'key {右} 1',1.05)
            time.sleep(8);a=S()[-1][5];do(f'key {降} .1',.6);do(f'key {降} .1',7);b=S()[-1][5];do(f'key {升} .1',.6);do(f'key {升} .1',5);c=S()[-1][5];ok=a>5 and b<a*.4 and c>a*.5;坏+=not ok;print('过　' if ok else '不对',样,'降帆、升帆',f'船速 {a:.1f} → {b:.1f} → {c:.1f}','程序',p.poll(),*[l[:110] for l in L().splitlines() if re.search(r'^SIEGE|\[崩\]|^END ',l)][:3],flush=True);runwin_.snap(p.pid,O/f'{样}-末了.png')
        finally:
            p.kill()
            try:p.wait(60)
            except Exception:pass
finally:pass
print('不对',坏);print('走完',flush=True)
