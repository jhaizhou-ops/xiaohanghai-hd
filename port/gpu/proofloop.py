"""霸者之证：刚挖出一件（手里那幕）→ 紧跟着放上海图桌，一遍遍走，看显卡停不停（内测 某位玩家，RTX 4090）。proofloop.py 输出目录 几遍 [宽x高] [查3|查4] [慢]。慢：真拿手指抹；不写就按“跳过”，最快换幕"""
import collections,os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();N=int(sys.argv[2]);大=next((a for a in sys.argv[3:] if re.fullmatch(r'\d+x\d+',a)),'3840x2160');查=next((a[1:] for a in sys.argv[3:] if a[0]=='查'),'');慢='慢' in sys.argv;停=0;总=collections.Counter();档=next((a[1:] for a in sys.argv[3:] if a[0]=='档'),'伦敦外').split(',');证=[int(x) for x in next((a[1:] for a in sys.argv[3:] if a[0]=='证'),'149,148,150,151,152,153,154').split(',')]
for n in range(N):
    d=O/str(n);(d/'voyage').mkdir(parents=True);shutil.copytree(H/'prep'/档[n%len(档)]/'save',d/'voyage/save',ignore=shutil.ignore_patterns('save.lock'));os.environ['HP_TEST']=('merge 156;' if '合图' in sys.argv else '')+f'proof {证[n%len(证)]} {(2,0,5)[n%3]}'
    g=T.Game(d,2,STREAM_LOG='1',CRUMB='1',FINE='2',**(dict(VKCHECK=查,VK_LAYER_PATH=str(H.parent),VK_LAYER_DUPLICATE_MESSAGE_LIMIT='1000000') if 查 else {}));L=g.log;活=lambda:g.p.poll() is None
    def say(w,s=.3):
        z=time.time()+12
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
        (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
    def 等_(w,s):
        z=time.time()+s*(6 if 查 else 1)
        while 活() and time.time()<z and w not in L():time.sleep(.1)
        return w in L()
    w,h=大.split('x');say(f'size {w} {h}');z=time.time()+(900 if 查 else 120)
    while 活() and time.time()<z and '[证] 开场 1' not in L() and '[验] 完' not in L():g.tap('A',.5)
    一='[证] 开场 1' in L();time.sleep(1.4);z=time.time()+60
    if 慢 and 活():
        for k in range(8):g.tap(f'drag .35 {.3+.05*k:.2f} .65 {.35+.05*k:.2f} .5',.55)
    while 活() and time.time()<z and '[证] 开场 2' not in L():g.tap('X',.35);g.tap('A',.35)
    二='[证] 开场 2' in L();time.sleep(3);n==0 and 活() and runwin_.snap(g.p.pid,O/'桌上.png');活() and g.tap('A',4);n==0 and 活() and runwin_.snap(g.p.pid,O/'放下.png')
    x=L();码=g.p.poll();g.p.kill();g.p.wait();坏=[l[:260] for l in x.splitlines() if re.search(r'三秒没做完|出错|半路停|\[掉线\]|\[崩\]|\[RED\]',l) and 'audio' not in l];停+=码 not in(None,0) or any('半路停' in b or '出错' in b for b in 坏);C=collections.Counter()
    if 查:
        Z=x.splitlines()
        for k,l in enumerate(Z):
            if 'Validation Error' in l:v=re.findall(r'\[ (\S+) \]',l);C[(v[0] if v else '',re.sub(r'0x[0-9a-f]+|Index \d+','#',Z[k+1][:330]))]+=1
        总+=C
    print(n,档[n%len(档)],os.environ['HP_TEST'],'手里',一,'桌上',二,re.findall(r'\[证\] 开场[^\n]*',x),'程序',码,坏[:4],'查错',sum(C.values()),flush=True)
print('停了',停,'遍，共',N);[print(k,v) for v,k in 总.most_common(14)];print('走完',flush=True)
