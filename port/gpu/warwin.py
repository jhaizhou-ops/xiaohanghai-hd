"""照内测来信把两队船原样摆出来，真遇敌、真备战（后台造海战、画头一张），再打一阵：warwin.py 输出目录 局名,局名 每样几局 [几份同时] [打几秒] [显卡,显卡…] [断|沉]
局：姓:自家型号-壳… 对 敌家型号-壳…，见 局 那张表。每局另起一份程序、自己的 GAME_HOME（画法缓存从 home 抄来；加 冷 就不抄，头一张现编）。报：备战卡没卡、造好用了几秒、显卡停没停、炮口不对几行、画到第几拍"""
import collections,concurrent.futures as cf,os,re,shutil,subprocess as sp,sys,threading,time;from pathlib import Path
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();import runwin_;sys.stdout.reconfigure(encoding='utf-8',line_buffering=True)
局={'某位玩家':('28,28','8,8,8,8,8'),'某位玩家新':('28,28','29-6,4-11,29,15,14'),'某位玩家':('29,29,29,29,29','14,14,8-9,25,14'),'某位玩家':('29-1,15,15,15,5-2','22-13,15,14'),'荷':('5-2,5-2,29-1,15-3','14,14,14')}
A=sys.argv[2:]+['']*6;名=A[0].split(',');遍=int(A[1] or 1);份=int(A[2] or 1);秒=float(A[3] or 25);卡=(A[4] or os.environ.get('GPU','NVIDIA')).split(',');断=next((a for a in sys.argv if a in('断','沉')),'');冷='冷' in sys.argv;家=[];锁=threading.Lock();单=lambda s:[(x.split('-')+['0'])[:2] for x in s.split(',')]
for i in range(份):
    h=O/f'家{i}';h.mkdir()
    if (H/'home').is_dir() and not 冷:[shutil.copy(p,h) for p in (H/'home').iterdir() if p.is_file() and p.name.startswith(('pipes-','shapes')) and not p.name.endswith('.no')]
    家.append((h,卡[i%len(卡)]))
家名=lambda i:'ab'[i]
def 走(t):
    名_,n,(h,c)=t
    try:
        d=O/f'{名_}{n}';d.mkdir();(d/'ctl.txt').write_text('');我,敌=map(单,局[名_])
        # 座位次序：旗舰、敌旗舰、自家僚舰、敌家僚舰
        壳=[我[0][1],敌[0][1]]+[x[1] for x in 我[1:]]+[x[1] for x in 敌[1:]]
        e=dict(os.environ,GPU=c,GAME_HOME=h.as_posix(),REMOTE=str(d/'r.txt'),DM_CTL=(d/'ctl.txt').as_posix(),SEA_VOYAGE=d.as_posix(),SILENT='1',DM_AUDIO_MUTE='1',HOUR='14',STREAM_LOG='1',NAV_LOG='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',SHOT='3',SEA='1',RATE='1',WORLD_TEST='1',CRUMB='1',ORIGIN='43',DEST='47',AT_ANCHOR='0',DUEL_DEMO='1',DUEL_TRACE='1',SHIP_CODE=我[0][0],ENEMY_CODE=敌[0][0],FAME34=','.join(壳),SAILORS='220')
        if len(我)>1:e['MATES']=','.join(x[0] for x in 我[1:])
        if len(敌)>1:e['ENEMY_MATES']=','.join(x[0] for x in 敌[1:])
        e.update({'TEST_ENCOUNTER':'1','BATTLE_SECONDS':'300'} if '遇' in sys.argv else {'SEA_DUEL':'1','STEADY':'1'})
        if 断:e.update({'FORGE_SNAP':'0,1,8'} if 断=='断' else {'FORGE_SPLIT':'0,8'})
        if '贴' in sys.argv:e.update(SOLO_RAM='1',FULL_DECK='1',SAILORS_2='220',SAILORS_3='220')
        f=d/'log.txt';p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=e,stdout=f.open('wb'),stderr=sp.STDOUT);runwin_.afar[p.pid]=(str(d/'r.txt'),p);L=lambda:f.read_text(encoding='utf-8',errors='replace');活=lambda:p.poll() is None;z=time.time()+130;钟=lambda x:float((re.findall(r'BATTLE_MS clock=([\d.]+)',x) or ['0'])[-1]);t0=time.time();敲=0
        while 活() and time.time()<z:
            x=L()
            if 钟(x)>=秒:break
            if 'GPU_BUDGET' in x and 敲<4 and time.time()-t0>敲*4+2:(d/'q').write_text('key 13 .08\n');os.replace(d/'q',d/'r.txt');敲+=1
            time.sleep(.4)
        x=L();码=p.poll();n[0]=='0' and len(n)==2 and 码 is None and runwin_.snap(p.pid,O/f'{名_}{n}.png');p.kill();p.wait();坏=[l[:190] for l in x.splitlines() if re.search(r'出错 -|\[崩\]|三秒没做完|半路停|\[掉线\]|卡在|接战了还在等|停了 \d{4,}|Invalid',l)];停=码 is not None or any('出错' in b or '半路' in b or '三秒' in b for b in 坏)
        k=钟(x);混=len(re.findall('海战露',x)),len(re.findall('VISTA|排不出来',x));好=not 停 and k>=秒 and not any('卡在' in b for b in 坏);print('过　' if 好 else '不对',名_,n,c[:6],'程序',码,'打了',k,'秒；造',re.findall(r'BATTLE97 built ([\d.]+)',x)[:3],'炮口不对',len(re.findall('炮口不对',x)),'行，混战回来',混,坏[:4],flush=True);好 and n[0]!='0' and shutil.rmtree(d,ignore_errors=True);return 名_,c,停,好,len(re.findall('炮口不对',x))
    except BaseException as x:print('没走完',名_,n,repr(x)[:200],flush=True);return 名_,c,True,False,0
with runwin_.pool_(min(份,2)) as X:R=sum(X.map(lambda i:[走((m,f'{n}{家名(i)}',家[i])) for n in range(遍) for m in 名],range(min(份,2))),[])      # runwin_ 把平常的池子压成一份（那台有人用）；这儿最多两份，两块卡各一份
for m in 名:
    for c in dict.fromkeys(卡):q=[r for r in R if r[0]==m and r[1]==c];q and print('一共',m,c,len(q),'局，停',sum(r[2] for r in q),'，不对',sum(not r[3] for r in q),'，炮口不对',sum(r[4] for r in q),'行')
print('走完');[shutil.rmtree(h,ignore_errors=True) for h,_ in 家]
