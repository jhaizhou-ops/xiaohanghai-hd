"""开机到画出海，连开多少回，停几回：startloop.py 输出目录 几回 [说法:环境=值;环境=值 …]。几种说法轮着来，一回一回交错，免得赶上机器忙闲不同。BOX=夹子：这种说法用旁边那个夹子里的整份游戏；每回从日志里认真跑的是哪个夹子，对不上就停（2026-12-30：起程序的是 walkwin 那个 HERE，只换了 runwin_ 的，两版白比了 84 回）。EXE=文件名：这种说法换那份程序跑，两份交错着比。看到第一张海（gpu_ms）就算起来了，日志写了“三秒没做完”、或一分钟还没画出来，算停"""
import collections,os,re,shutil,sys,time;from pathlib import Path
import runwin_,walkwin;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);C=collections.defaultdict(lambda:[0,0,[],0,0,set()])
法=[(a.split(':')[0],dict(b.split('=') for b in a.split(':')[1].split(';') if b)) for a in sys.argv[3:]]
for i in range(int(sys.argv[2])):
    for 名,加 in 法:
        加=dict(加);runwin_.HERE=walkwin.HERE=夹=H.parent/加.pop('BOX',H.name);(夹/'home').mkdir(exist_ok=True);换=加.pop('EXE',0);换 and shutil.copy2(夹/换,夹/'小航海时代.exe');d=O/f'{名}{i}';d.mkdir();shutil.copytree(H/'csN/档/捏旧',d/'voyage',ignore=shutil.ignore_patterns('save.lock'))
        g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',STREAM_LOG='1',RATE='1',**加);t=time.time()
        while time.time()-t<60 and not re.search('gpu_ms=|三秒没做完',g.log()) and g.p.poll() is None:time.sleep(.1)
        if '三秒没做完' in g.log():time.sleep(6)
        熬=float(os.environ.get('HOLD','0'));熬 and time.sleep(熬);x=g.log();熬 and '[崩]' in x and print('崩',名,i,[l[:110] for l in x.splitlines() if '[崩]' in l or '崩在' in l][:2],flush=True);好='gpu_ms=' in x and '三秒没做完' not in x and '[崩]' not in x;真=re.search(r'启航\] 素材 .*?uw4-gpu[\\/]([^\\/]+)',x);assert 真 and 真[1]==夹.name,f'{名} 本该跑 {夹.name}，日志里是 {真 and 真[1]}';c=C[名];c[5].add(f"{真[1]} {(夹/'game/stamp.txt').read_text(encoding='utf-8').strip()} {(夹/'小航海时代.exe').stat().st_size}");c[0]+=1;c[1]+=not 好;c[3]+='[管线] 存盘' in x;等='没把画布让出来' in x;c[4]+=等;等 and (time.sleep(1.5),runwin_.snap(g.p.pid,O/f'{名}{i}.png'),print('等过',名,i,f'{time.time()-t:.1f} 秒',[l[:90] for l in g.log().splitlines() if '画布' in l or '卡了' in l or '以后好了' in l],'后来画了',g.log().count('gpu_ms='),'张',flush=True));c[2].append(time.time()-t);码=g.p.poll();g.p.kill();g.p.wait();time.sleep(float(os.environ.get('REST','.3')))
        if 好:shutil.rmtree(d,ignore_errors=True)
        else:print('停',名,i,'退出码',码,[l[:260] for l in x.splitlines()[-9:]],flush=True)
for 名,(n,停,秒,存,等,哪) in C.items():print('==',名,*哪,f'{n} 回停 {停} 回，{等} 回等画布等过一秒，{存} 回开头存了画法缓存，起来中位 {sorted(秒)[len(秒)//2]:.1f} 秒')
print('走完')
