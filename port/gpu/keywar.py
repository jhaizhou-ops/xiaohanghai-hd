"""被城先开炮拉进战，键盘灵不灵（内测 某位玩家）：keywar.py 输出目录 [拉进,按着进,快进]。只用键盘（窗口真消息），连点对话也用回车。按着进：右方向键一直按着被拉进去；快进：十二倍速开进去
量：刚开打先照原样按左右（停着布阵时本来不转），再按回车开战；右一秒、左一秒船头转几度；下、上调帆，帆令变没变、船速变没变"""
import math,os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
import runwin_
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();坏=0
for 样 in (sys.argv[2] if len(sys.argv)>2 else '拉进,按着进,快进').split(','):
    d=O/样;(d/'voyage').mkdir(parents=True);shutil.copytree(H/'炮台拉进/save',d/'voyage/save',ignore=shutil.ignore_patterns('save.lock'));(d/'ctl.txt').write_text('');f=d/'log.txt'
    e=dict({a:b for a,b in os.environ.items() if a not in('TOWN_TEST','HP_TEST')},GAME_HOME=(H/'home').as_posix(),REMOTE=str(d/'remote.txt'),SILENT='1',DM_AUDIO_MUTE='1',SEA_VOYAGE=(d/'voyage').as_posix(),DM_CTL=(d/'ctl.txt').as_posix(),TITLE_FIRST='1',OPENING='0',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14.5',SHOT='3',SEA='1',ORIGIN='18',STREAM_LOG='1',NAV_LOG='1',STICK_LOG='1',RATE='12' if 样=='快进' else '1')
    p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(d/'remote.txt'),p);L=lambda:f.read_text(encoding='utf-8',errors='replace')
    def say(w,t=.2):
        z=time.time()+15
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.02)
        (d/'q').write_text(w+'\n');os.replace(d/'q',d/'remote.txt')
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.02)
        time.sleep(t)
    # 时间 头 l 去向… 停 掌得 快
    S=lambda:[tuple(map(float,x)) for x in re.findall(r'^STICK ([\d.]+) (-?[\d.]+) .* 推 (-?[\d.]+) 停 (\d) 不动 \d 掌得 (\d) 快 (-?[\d.]+)',L(),re.M)]
    角=lambda R:math.degrees(math.remainder(R[-1][1]-R[0][1],2*math.pi)) if len(R)>1 else 0
    def 按(v,s=1.):n=len(S());say(f'key {v} {s}',.1);time.sleep(s+.8);R=S()[n:];return R
    try:
        z=time.time()+400
        while time.time()<z and p.poll() is None and not S():
            t=L()
            if '[账本] 起来' not in t and '[账本] 上街' not in t:
                if '[存档] 载入' not in t:
                    with (d/'ctl.txt').open('a') as o:o.write('A\n')
                time.sleep(1)
            elif 样=='按着进':say('key 39 1',0);say('key 13 .08',0)
            else:say('key 13 .08',.6)
        if not S():坏+=1;print('不对',样,'没打起来',p.poll(),flush=True);runwin_.snap(p.pid,O/f'{样}-没打起来.png');continue
        time.sleep(1.5);runwin_.snap(p.pid,O/f'{样}-开打.png');q=S()[-1];print('     ',样,'一开打：停',int(q[3]),'掌得',int(q[4]),'快',q[5],flush=True)
        if q[3]:
            R=按(39);print('      停着时按右，船头转',round(角(R)),'度（停着本来不转）',flush=True);say('key 13 .08',1.5);runwin_.snap(p.pid,O/f'{样}-开战.png')
        for 名,v,lo,hi in (('右一秒',39,-150,-8),('左一秒',37,8,150)):
            R=按(v);a=角(R);ok=lo<=a<=hi;坏+=not ok;print('过　' if ok else '不对',样,名,f'船头转 {a:.0f} 度，停 {int(R[-1][3]) if R else None} 掌得 {int(R[-1][4]) if R else None}',flush=True)
        for 名,vs,好 in (('按下收帆',(40,40),lambda a,b:b<a*.6),('按上升帆',(38,38),lambda a,b:b>a+3)):
            a=S()[-1][5];[say(f'key {v} .08',.4) for v in vs];time.sleep(7);b=S()[-1][5];ok=好(a,b);坏+=not ok;print('过　' if ok else '不对',样,名,f'船速 {a:.1f} → {b:.1f}',flush=True)
        if 样=='按着进':                                      # 顶在岸边了：键盘转不转得开、鼠标点海面走不走得开
            for 名,v in (('顶着岸按右一秒',39),('顶着岸按左一秒',37),('再按右一秒',39),('再按右一秒',39),('再按右一秒',39)):
                R=按(v);print('      ',样,名,f'船头转 {角(R):.0f} 度，船速 {R[0][5]:.1f} → {R[-1][5]:.1f}，最快 {max(r[5] for r in R):.1f}',flush=True)
            say('key 38 .08',5);print('      ',样,'再按上，五秒后船速',S()[-1][5],flush=True);n=len(S());runwin_.snap(p.pid,O/f'{样}-顶岸.png');say('click .5 .3',9);R=S()[n:];print('      ',样,'鼠标点外海，九秒',f'船头转 {角(R):.0f} 度，船速 → {R[-1][5]:.1f}，最快 {max(r[5] for r in R):.1f}',flush=True)
        runwin_.snap(p.pid,O/f'{样}-末.png');print('     ',*[l[:120] for l in L().splitlines() if re.search(r'^SIEGE|\[崩\]|^END |RED',l)][:4],flush=True)
    except BaseException as x:坏+=1;print('没走完',样,repr(x)[:200],flush=True)
    finally:
        p.kill()
        try:p.wait(60)
        except Exception:pass
print('不对',坏);print('走完',flush=True)
