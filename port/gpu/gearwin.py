"""三档倍速各在外海开一段，再各进一回港：gearwin.py 输出目录 [每档几秒=25]。报日志里的倍数、船真走多快、每秒几张、有没有红字"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);秒=float(sys.argv[2]) if len(sys.argv)>2 else 25;坏=0;走=[]
红=lambda x:[l[:130] for l in x.splitlines() if re.search(r'\[RED\]|\[崩\]|三秒没做完|\[掉线\]',l)]
for k in '012':
    d=O/f'档{k}';d.mkdir();g=T.Game(d,2,ORIGIN='11',DEST='50',AT97='36700,40000,3.6',GEAR=k,RATE='0',AT_ANCHOR='0',HOUR='10',MATES='14,15',LOFT_LOG='1',NAV_LOG='1',STREAM_LOG='1',QA_SEE='1',TOWN_TEST='',HP_TEST='',OPENING='0',TITLE_FIRST='0',QA_MONITOR='1',VIEW_FREE='999');t=time.time()      # TITLE_FIRST=0：不经标题，直接在海上；空着会停在标题
    while 'gpu_ms=' not in g.log() and time.time()-t<120:time.sleep(.3)
    for _ in range(6):g.tap('A',.3)
    time.sleep(8);m=len(g.log());time.sleep(秒);x=g.log()[m:];f=x.count('gpu_ms=')/秒;L=[(float(a),float(b),float(t)) for a,b,t in re.findall(r'^LOFT \d+ (\S+) (\S+) .* (\S+)$',x,re.M)];N=re.findall(r'^NAV .*',x,re.M);runwin_.snap(g.p.pid,O/f'外海{k}.png');y=红(g.log());好=g.p.poll() is None and not y and f>25;坏+=not 好
    r=[float(a) for a in re.findall(r'rate=([\d.]+)',x)];走.append(max(r) if r else 0);print('过　' if 好 else '不过',f'第 {k} 档　每秒 {f:.0f} 张　倍数 {走[-1]}　LOFT 头尾 {L[:1]} {L[-1:]}　{N[-1:][0][:120] if N else ""}　红字 {y[:3]}',flush=True);g.p.kill();g.p.wait()
坏+=not 走[0]<走[1]<走[2];print('过　' if 走[0]<走[1]<走[2] else '不过','一档比一档快',走,flush=True)
for k in '012':
    d=O/f'进{k}';d.mkdir();g=T.Game(d,2,GEAR=k,RATE='0',STREAM_LOG='1',NAV_LOG='1');到=1
    try:T.arrive(g,50,0)
    except BaseException as e:到=0;print(repr(e)[:120])
    runwin_.snap(g.p.pid,O/f'进港{k}.png');y=红(g.log());坏+=not(到 and not y);print('过　' if 到 and not y else '不过',f'第 {k} 档进港',re.findall(r'\[出海\] 进 .*',g.log())[-1:],'红字',y[:3],flush=True);g.p.kill();g.p.wait()
print('不过',坏);print('走完')
