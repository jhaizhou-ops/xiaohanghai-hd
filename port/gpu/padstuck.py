"""右摇杆松了手，镜头还转不转（内测 某位玩家）：padstuck.py 输出目录 [自动,停着,卡,出城] [档,…=0,1,2]。假的 Xbox 手柄（pad.dll）和假的索尼手柄（遥控 sony），推着右杆做一件事，中途松手，看镜头头两秒以后还动不动。
判的是手柄这层递出去的数（PAD_LOG），镜头只报不判：海上一来事就停船，拿镜头判不准。自动：从外海起自动航行，三档倍速都看；卡：一直报同一个数、断了又连回来带着旧数、左杆推到底不受影响。出城：在城里推着右杆，从码头出海。停着：停在港外，推着右杆点出港。过：推着时镜头真在转，松手（或断开）就停；跟随视角过两秒自己转回船后，六秒后也停了"""
import math,os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);坏=0
def ok(y,t):
    global 坏;坏+=not y;print('过　' if y else '不过',t,flush=True)
库=H/'xinput1_4.dll';shutil.copy(H/'pad.dll',库);柄=O/'pad.txt'
def xb(*行):                                                  # 一行一只：(钮,右横,右竖)，没有就是没插
    q=O/'p.tmp';q.write_text(''.join('空\n' if a is None else f'{a[0]} 0 0 {a[1]} {a[2] if len(a)>2 else 0}\n' for a in 行))
    for _ in range(200):
        try:os.replace(q,柄);return
        except OSError:time.sleep(.005)
def 索(x=0,键=8,肩=0):r=[0]*64;r[0]=1;r[1:5]=[128,128,round(128+x*127),128];r[8]=键;r[9]=肩;return 'sony ce6 1 '+bytes(r).hex()
松=(0,0);推=(0,.8)
try:
    for 场 in (sys.argv[2] if len(sys.argv)>2 else '自动,停着').split(','):
        d=O/场;d.mkdir();xb(松)
        if 场=='出城':                                         # 城里推着右杆，从码头出海，露出海面以后才松；另一回在出海半路松
            for 名,何时 in (('半路松',0),('到了海上再松',1)):
                e=O/f'出城-{何时}';e.mkdir();xb(松);g=T.Game(e,2,GEAR='0',RATE='0',STREAM_LOG='1',NAV_LOG='1',LOFT_LOG='1',PAD_LOG='1',HAND='-1',PAD_FILE=str(柄))
                try:T.arrive(g,50,0)
                except BaseException as x:print(repr(x)[:120])
                time.sleep(3)
                def 键(w):(e/'q.tmp').write_text(w+'\n');os.replace(e/'q.tmp',e/'remote.txt');time.sleep(.9)
                末=lambda:float(re.findall(r'\[递\] \d+ 右杆 (\S+)',g.log())[-1]);n=g.log().count('TOWN asleep');xb(推);z=time.time()
                while time.time()-z<25 and '[street] key 3' not in g.log():键('key 51 .08')
                z=time.time();抖=0
                while time.time()-z<45 and g.log().count('TOWN asleep')<=n:
                    g.tap('A',.4);抖^=1
                    if 何时 or time.time()-z<1:xb((0,.8 if 抖 else .79))      # 真手按着，数总在抖
                    else:xb(松)
                m=len(g.log());time.sleep(1.5);甲=末();xb(松);time.sleep(1);乙=末();time.sleep(7);L=[l.split() for l in re.findall(r'^LOFT .*',g.log()[-60000:],re.M)][-60:];L=[a for a in L if len(a)>14]
                转着=round(math.degrees(sum(abs(math.remainder(float(b[9])-float(a[9]),math.tau)) for a,b in zip(L,L[1:])))/(float(L[-1][14])-float(L[0][14])),1) if len(L)>9 else -1
                ok(g.log().count('TOWN asleep')>n and 乙==0 and (甲>.7)==bool(何时),f'出城 {名}：露出海面时递 {甲}，松手后递 {乙}；八秒后镜头 {转着} 度一秒（船自己也在转）');runwin_.snap(g.p.pid,O/f'出城-{何时}.png');g.p.kill();g.p.wait()
            continue
        g=T.Game(d,2,ORIGIN='11',DEST='50',RATE='0',HOUR='10',MATES='14',LOFT_LOG='1',NAV_LOG='1',STREAM_LOG='1',QA_SEE='1',TOWN_TEST='',HP_TEST='',OPENING='0',TITLE_FIRST='0',QA_MONITOR='1',HAND='-1',PAD_LOG='1',PAD_FILE=str(柄),**(dict(AT97='36700,40000,3.6',AT_ANCHOR='0',GEAR='0' if 场=='卡' else (sys.argv[3] if len(sys.argv)>3 else '0')[0]) if 场 in('自动','卡') else dict(AT_ANCHOR='1')))
        def 说(*w):
            z=time.time()+8
            while (d/'remote.txt').exists() and time.time()<z:time.sleep(.003)
            (d/'q.tmp').write_text('\n'.join(w)+'\n');os.replace(d/'q.tmp',d/'remote.txt')
        def 走着():                                          # 有人说话时画面照出、船停着，日子不走：点掉，走起来了再推
            for _ in range(25):
                m=len(g.log());time.sleep(.35);L=[l.split() for l in re.findall(r'^LOFT .*',g.log()[m:],re.M)];L=[a for a in L if len(a)>14]
                if len(L)>5 and L[-1][5]!=L[0][5]:return
                g.tap('A',.25)
        def 转(秒=.8):                                        # 这一阵镜头对着船头转了几度一秒
            for _ in range(8):                               # 有人说话会停住，点掉再量
                m=len(g.log());time.sleep(秒)
                if g.log()[m:].count('LOFT ')>8:break
                g.tap('A',.3)
            L=[l.split() for l in re.findall(r'^LOFT .*',g.log()[m:],re.M)];L=[(float(a[9])-float(a[10]),float(a[14])) for a in L if len(a)>14]
            if len(L)<8:return -1
            s=sum(abs(math.remainder(b[0]-a[0],math.tau)) for a,b in zip(L,L[1:]));return round(math.degrees(s)/(L[-1][1]-L[0][1]),1)
        t=time.time()
        while g.log().count('LOFT ')<60 and time.time()-t<120 and g.p.poll() is None:time.sleep(.3)
        for _ in range(6 if 场 in('自动','卡') else 0):g.tap('A',.3)
        场=='自动' and time.sleep(6);场=='自动' and print('  ',场,'没碰时',转(),'度一秒',flush=True)
        def 递():                                             # 每一只最后递出去的右杆；断开的不算
            Z={}
            for i,x in re.findall(r'\[递\] (\d+) (断开|右杆 \S+ \S+)',g.log()):Z[int(i)]=None if x=='断开' else max(abs(float(v)) for v in x.split()[1:])
            return {k:v for k,v in Z.items() if v is not None}
        def 看(名,放,前=lambda:xb(推),中=None):
            场=='自动' and 走着();前();time.sleep(.5);甲=递();a=转(.5);中 and 中();放();time.sleep(.9);乙=递();b=转(.6);ok(max(甲.values(),default=0)>.7 and max(乙.values(),default=0)<.02,f'{场} {名}：推着递出 {甲}，松手以后最后递出 {乙}；镜头 {a} → {b} 度一秒');xb(松);time.sleep(.3)
        if 场=='停着':
            看('推着右杆，自己出港，走起来再松',lambda:xb(松),中=lambda:time.sleep(3))
        for 档 in ((sys.argv[3] if len(sys.argv)>3 else '0,1,2').split(',') if 场=='自动' else []):
            看(f'第 {档} 档 推一下松开',lambda:xb(松))
            看(f'第 {档} 档 推着拔掉',lambda:xb());xb(松);time.sleep(1.5)
            看(f'第 {档} 档 推着翻开设置，松手再合上',lambda:(xb(松),time.sleep(.3),xb((0x2000,0)),time.sleep(.12),xb(松)),中=lambda:(xb((0x10,.8)),time.sleep(.12),xb(推),time.sleep(.8)))
            看(f'第 {档} 档 推着切走窗口，在外头松手再回来',lambda:(xb(松),time.sleep(3)),中=lambda:(说('mini 2.5'),time.sleep(1.2)))
            看(f'第 {档} 档 两只：第二只推着拔掉',lambda:xb(松),前=lambda:(xb(松,松),time.sleep(1.4),xb(松,推)))
            看(f'第 {档} 档 两只一起推，先后松',lambda:(xb(松,推),time.sleep(.3),xb(松,松)),前=lambda:(xb(松,松),time.sleep(1.4),xb(推,推)))
            看(f'第 {档} 档 索尼：推一下松开',lambda:说(索()),前=lambda:说(索(),'wait .1',索(.8)))
            看(f'第 {档} 档 索尼：推着拔掉',lambda:说('sony 0'),前=lambda:说(索(),'wait .1',索(.8)))
            看(f'第 {档} 档 索尼和另造的 Xbox 一起推，先后松',lambda:(xb(松),time.sleep(.02),说(索())),前=lambda:(说(索(),'wait .1',索(.8)),xb(推)));说('sony 0');time.sleep(.3)
            xb((0x200,0));time.sleep(.12);xb(松);time.sleep(4)      # RB 换一档
        if 场=='卡':
            左=lambda:float(re.findall(r'\[递\] \d+ 右杆 \S+ \S+ 左杆 (\S+)',g.log())[-1]);卡=lambda:g.log().count('当它卡住了');先=lambda:g.log().count('先不算')
            def 停八秒(名,报,变,松了,键):
                n=卡();报();time.sleep(3);甲=递().get(键);z=time.time()
                while time.time()-z<8:报();time.sleep(.4)
                乙=递().get(键)
                for _ in range(12):报();time.sleep(.45)      # 按没推算以后镜头先自己转回船后，等它转完再量
                走着();报();镜=转(.8);变();time.sleep(.4);丙=递().get(键);松了();time.sleep(.4);ok((甲 or 0)>.7 and 乙==0 and 镜<3 and 卡()==n+1 and (丙 or 0)>.6,f'{名} 一直报 0.8：三秒时递 {甲}，十一秒时递 {乙}、镜头 {镜} 度一秒，变一点点又递 {丙}')
            走着();停八秒('Xbox',lambda:xb(推),lambda:xb((0,.79)),lambda:xb(松),0)
            走着();说(索());time.sleep(.3);停八秒('索尼',lambda:说(索(.8)),lambda:说(索(.75)),lambda:说(索()),10)
            def 连回(名,推了,断,连,变,松了,键):
                推了();time.sleep(.8);断();time.sleep(2.5);n=先();连();time.sleep(1.5);甲=递().get(键,0);time.sleep(5);走着();镜=转(.8);变();time.sleep(.4);乙=递().get(键,0);松了();time.sleep(.4);ok(甲==0 and 镜<3 and 先()==n+1 and 乙>.6,f'{名} 推着断了，连回来还报旧数：递 {甲}、镜头 {镜} 度一秒；动一下递 {乙}')
            走着();连回('Xbox',lambda:xb(推),lambda:xb(),lambda:xb(推),lambda:xb((0,.7)),lambda:xb(松),0)
            走着();连回('索尼',lambda:说(索(),'wait .1',索(.8)),lambda:说('sony 0'),lambda:说(索(.8)),lambda:说(索(.7)),lambda:说(索()),10);说('sony 0')
            走着();q=O/'p.tmp';q.write_text('0 0.9 0.1 0 0\n');os.replace(q,柄);time.sleep(11);ok(左()>.8 and '左杆' in g.log(),f'左杆推住十一秒：还递着 {左()}');xb(松);time.sleep(.5)
            print('\n'.join('   '+l for l in g.log().splitlines() if '右杆停在' in l or '一连上' in l or '照旧' in l),flush=True)
        红=[l[:130] for l in g.log().splitlines() if re.search(r'\[RED\]|\[崩\]',l)];ok(g.p.poll() is None and not 红,f'{场}：没停、没红字 {红[:2]}');g.p.kill();g.p.wait()
finally:库.unlink(missing_ok=True)
print('不过',坏);print('走完')
