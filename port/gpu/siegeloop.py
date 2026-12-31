"""照某位玩家 摆：旗舰捏过，停在 37 号城外，一读进来城先开炮，造海战画头一张。siegeloop.py 输出目录 档 几局 [查3|查4] [宽x高]。每局打 20 秒，报停没停、三秒没做完、备战卡没卡、查错层说了什么。末尾加“海”：不等打仗，海上跑到开打或一百秒就算一局。
档在 Mac 上用 台.run 摆（CRAFT_FILE 指 main/qa/捏船/图纸/起手2.ship）：report;fill 型;scrap 0;fill 型;brave;crew 90;sighted 2147483647;craft 6 0;craft 3;own 37 10;war 10;town 37 5000 2795;moor 37 1;save 1。底船型号要紧：29、28 会停，15 不停"""
import collections,os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();档=sys.argv[2];N=int(sys.argv[3]);查=next((a[1:] for a in sys.argv[4:] if a[0]=='查'),'');大=next((a for a in sys.argv[4:] if 'x' in a),'3840x2160');记=H/'home/gpu-own';停=0;总=collections.Counter()
for n in range(N):
    d=O/str(n);(d/'voyage').mkdir(parents=True);shutil.copytree(H/'prep'/档/'save',d/'voyage/save',ignore=shutil.ignore_patterns('save.lock'))
    记.write_text(('9a4c0000' if 'NVIDIA' in os.environ.get('GPU','') else '196344')+' 3 1\n')                      # 点开着
    g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='14.5',STREAM_LOG='1',NAV_LOG='1',VIEW_FREE='99999',RATE='1',OWN_LOG='1',**(dict(VKCHECK=查,VK_LAYER_PATH=str(H.parent),VK_LAYER_DUPLICATE_MESSAGE_LIMIT='1000000') if 查 else {}));L=g.log;活=lambda:g.p.poll() is None
    def say(w,s=.3):
        z=time.time()+12
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
        (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
    w,h=大.split('x');say(f'size {w} {h}');t=time.time();等=900 if 查 else 240
    海='海' in sys.argv
    while 活() and time.time()-t<(100 if 海 else 等) and 'SIEGE port' not in L() and not (海 and '画稳了十秒' in L()):
        if '[存档] 载入' not in L():g.tap('A',.4);time.sleep(.6)
        else:g.tap('A',.5);say('key 13 .08',.3)
    t1=time.time()
    while not 海 and 活() and time.time()-t1<(400 if 查 else 60) and L().count('BATTLE_MS clock')<(12 if 查 else 15):g.tap('A',.4);time.sleep(.6)
    x=L();码=g.p.poll();n==0 and 码 is None and runwin_.snap(g.p.pid,O/'头一局.png');g.p.kill();g.p.wait();战=x.count('BATTLE_MS clock');绑=len(re.findall('绑了 .*在海上',x));坏=[l[:200] for l in x.splitlines() if re.search(r'三秒没做完|卡在|出错|半路停|\[掉线\]|\[RED\]',l)];停+=码 is not None or bool(坏)
    C=collections.Counter()
    if 查:
        Z=x.splitlines()
        for k,l in enumerate(Z):
            if 'Validation Error' in l:v=re.findall(r'\[ (\S+) \]',l);C[(v[0] if v else '',re.sub(r'0x[0-9a-f]+|Index \d+','#',Z[k+1][:300]))]+=1
        总+=C
    print('量桁',[l[:110] for l in x.splitlines() if '[桁] 量完' in l][-4:],'画稳' if '画稳了十秒' in x else '没画稳') if 海 else 0
    print(n,'围城' if 'SIEGE port' in x else '没打起来','战中秒',战,'绑',绑,'程序',码,坏[:3],'查错',sum(C.values()),re.findall(r'RESOLUTION.*',x)[-1:],flush=True)
    if not 坏 and 码 is None and n:shutil.rmtree(d,ignore_errors=True)
print('停了',停,'局，共',N);[print(k,v) for v,k in 总.most_common(12)];print('走完',flush=True)
