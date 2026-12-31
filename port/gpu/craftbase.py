"""同一张图纸捏在每一种底船上，各开一次海、造一次海战：craftbase.py 输出目录 型号(29,28 或 0-46) [海,断,沉] [图纸] [几份同时] [每样几遍]
海：五条同一型，旗舰捏过，从 43 号城外开起。断：开战六秒旗舰的主桅断。沉：开战六秒旗舰断成两截沉下去。要窗口，不出声。每份自己一个 GAME_HOME，记号互不串。
过：没停机、没掉线、没红字，捏船的画法真绑上了，断的真断、沉的真沉。旧包（5184 以前）要先点开，加 旧=1。壳N：不捏，五条都换成 N 号壳（1 是郑和宝船，29 型做底；1 到 16 见 play/shells/shells.h）。全捏：五条都捏，壳号 17 到 21。查3、查4：开查错层（它报不出读到表外那种停机，见 结论.md）"""
import collections,concurrent.futures as cf,os,re,shutil,subprocess as sp,sys,threading,time;from pathlib import Path
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();import runwin_;sys.stdout.reconfigure(encoding='utf-8',line_buffering=True)
A=sys.argv[2:]+['']*5;型=[k for x in A[0].split(',') for k in (range(int(x.split('-')[0]),int(x.split('-')[1])+1) if '-' in x else [int(x)])];样=(A[1] or '海,断,沉').split(',');图=H/f"src/main/qa/捏船/图纸/{A[2] or '写字'}.ship";份=int(A[3] or 2);遍=int(A[4] or 1);旧='旧=1' in sys.argv;全='全捏' in sys.argv;查=next((a[1:] for a in sys.argv if a in('查3','查4')),'');长=8 if 查 else 1;壳=next((int(a[1:]) for a in sys.argv if re.fullmatch(r'壳\d+',a)),0)
驱='9a4c0000' if 'NVIDIA' in os.environ.get('GPU','') else '196344';own=lambda s:(s&3)<<16|(s>>2&7)<<28;家=[];锁=threading.Lock();assert 图.exists(),图
for i in range(份):
    h=O/f'家{i}';shutil.copytree(H/'home',h,ignore=shutil.ignore_patterns('logs','*.log','save*','gpu-*','crash*'));家.append(h)
def 报(x):                                                    # 查错层说了什么，一样归一行
    C=collections.Counter();Z=x.splitlines()
    for i,l in enumerate(Z):
        if 'Validation Error' in l:v=re.findall(r'\[ (\S+) \]',l);C[(v[0] if v else '',re.sub(r'0x[0-9a-f]+|Index \d+','#',' '.join(Z[i+1:i+3])[:420]))]+=1
    print('  查错',sum(C.values()));[print('   ',n,*k) for k,n in C.most_common(8)]
def 走(t):
    k,名,n=t
    with 锁:h=家.pop()
    try:
        d=O/f'{k}{名}{n}';d.mkdir();(d/'ctl.txt').write_text('');战=名!='海';记=h/'gpu-own';记.unlink(missing_ok=True);旧 and 记.write_text(f'{驱} 3 1\n')
        (d/'voyage').write_text('last 43\nat 28248 8424 1.92 1\ntime 28\ngold 9000\nfatigue 0\n'+''.join(f'ship {i} {k} 90 90 130 126 176 200 200 4 4 4 {(own(17+n_) if 全 or not n_ else 0)|244} {2 if i==11 else 13} 11 11 1\n' for n_,i in enumerate((11,12,8,10,9)))+'found '+'1'*128+'\ntowns '+'3'*97+'\n')
        e=dict(os.environ,GAME_HOME=h.as_posix(),REMOTE=str(d/'r.txt'),DM_CTL=(d/'ctl.txt').as_posix(),SEA_VOYAGE=d.as_posix(),SILENT='1',DM_AUDIO_MUTE='1',HOUR='14',FORGE_TEST=','.join(f'{q}={图.as_posix()}' for q in range(17,22 if 全 else 18)),FAME34='17,18,19,20,21,0,0' if 全 else '17,0,0,0,0,0,0',SHIP_CODE=str(k),STREAM_LOG='1',NAV_LOG='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',SHOT='3',SEA='1',RATE='1',OWN_LOG='1',WORLD_TEST='1',ORIGIN='43',DEST='47',AT_ANCHOR='0')
        if 壳:e.pop('FORGE_TEST');e['FAME34']=','.join([str(壳)]*5+['0','0'])       # 不捏，看终极船、船厂的新船
        if not 战:e.pop('WORLD_TEST')
        if 查:e.update(VKCHECK=查,VK_LAYER_PATH=str(H.parent),VK_LAYER_DUPLICATE_MESSAGE_LIMIT='1000000')
        if 战:e.update(SEA_DUEL='1',DUEL_DEMO='1',STEADY='1',PACE85='60',ENEMY_CODE='14',MATES=','.join([str(k)]*(4 if 全 else 2)),ENEMY_MATES='14,14',SAILORS='220',SAILORS_2='220',SAILORS_3='220',**({'SAILORS_4':'220','SAILORS_5':'220'} if 全 else {}),**({'FORGE_SNAP':'0,1,6'} if 名=='断' else {'FORGE_SPLIT':'0,6'}))
        f=d/'log.txt';p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(d/'r.txt'),p);L=lambda:f.read_text(encoding='utf-8',errors='replace');活=lambda:p.poll() is None;z=time.time()+150*长
        while 活() and time.time()<z and not re.search('GPU_BUDGET' if 战 else r'GPU_BUDGET tick=[3-9]\d\d',L()):time.sleep(.4)
        if 战 and 活():
            time.sleep(1);(d/'q').write_text('key 13 .08\n');os.replace(d/'q',d/'r.txt');钟=lambda:float((re.findall(r'BATTLE_MS clock=([\d.]+)',L()) or ['0'])[-1]);z=time.time()+90*长
            while 活() and time.time()<z and 钟()<(14 if 名=='断' else 18):time.sleep(.3)
        x=L();码=p.poll();n==0 and 码 is None and k in(9,27,28,29,32) and runwin_.snap(p.pid,O/f'{k}{名}.png');p.kill();p.wait();绑=len(re.findall(r'\[捏船\] 绑了 .*在海上',x));坏=[l[:170] for l in x.splitlines() if re.search(r'\[RED\]|\[崩\]|出错 -|\[掉线\]|三秒没做完|多半半路停',l) and 'audio' not in l and '备战' not in l];钟数=float((re.findall(r'BATTLE_MS clock=([\d.]+)',x) or ['0'])[-1]);到=钟数>=(14 if 名=='断' else 18) if 战 else bool(re.search(r'GPU_BUDGET tick=[3-9]\d\d',x))
        r=码 is None and not 坏 and (绑>0 or 壳) and 到;停=码 is not None or any('掉线' in b or '出错' in b or '半路停' in b for b in 坏);print('过　' if r else '不对',k,名,n,'程序',码,'绑',绑,'钟',钟数,坏[:2],flush=True);查 and 报(x)
        r and shutil.rmtree(d,ignore_errors=True);return 名,k,r,停
    finally:
        with 锁:家.append(h)
活儿=[(k,名,n) for n in range(遍) for k in 型 for 名 in 样]
with cf.ThreadPoolExecutor(份) as X:R=list(X.map(走,活儿))
C=collections.Counter((名,r) for 名,k,r,s in R);print('一共',len(R),'局，过',sum(r for *_,r,s in R),'，显卡停或退出',sum(s for *_,s in R),'；各样不对的',{名:C[名,False] for 名 in 样},'没过的',[(k,名) for 名,k,r,s in R if not r][:40]);print('走完',flush=True)
for h in list(家):shutil.rmtree(h,ignore_errors=True)
