"""“老电脑”那档关一样省多少：leanab.py 输出目录 场面,场面 项[,项…]。显卡喂满（FPS=300），一张的时间钉在三十分之一秒（DT），画面缩到最小（STEP=3），照内测 某位玩家 的样子。
项是数：FINE=3 全开，每四十张关一回这一样，同一局里对拍，报关掉和开着各多少毫秒；“全”：FINE=0 和 FINE=3 各开一局；“老机”：照某位玩家 的真节奏，性能模式一张当 75 毫秒过，老电脑当 50 毫秒过，看改前改后差几成；“慢”：FINE=0，一张当六十毫秒过，看原来一慢画得更多多少。毫秒按这四十张从头到尾用了多久摊，头八张不算（换过来要缓一缓）。
场面：外海、近岸、港边；海战＝五条对五条"""
import os,re,shutil,sys,time,statistics as st;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True)
档={'外海':H/'csN/档/捏旧','近岸':H/'prep/岸6/save','港边':H/'prep/港43旧/save'}
战=dict(WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',SHIP_CODE='29',ENEMY_CODE='14',MATES='15,28,14,5',FOES='14,8,25,14',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1',TITLE_FIRST='',AT_ANCHOR='',TOWN_TEST='',HP_TEST='')
def 开(名,号,**加):
    d=O/f'{名}-{号}';打=名=='海战';(d if 打 else d/'voyage').mkdir(parents=True);外=名=='外海'
    if not 打:shutil.rmtree(d/'voyage') if 外 else None;shutil.copytree(档[名],d/('voyage' if 外 else 'voyage/save'),ignore=shutil.ignore_patterns('save.lock'))
    g=T.Game(d,2,**(战 if 打 else dict(ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',RATE='1')),STREAM_LOG='1',STEP='3',VIEW_FREE='99999',FPS='300',**加);t=time.time()
    def say(w,s=.3):
        z=time.time()+12
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
        (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
    say('size 1920 1148')
    if 名=='海战':
        while time.time()-t<150 and g.log().count('BATTLE_MS clock')<3 and g.p.poll() is None:time.sleep(.5)
    else:
        while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<float(os.environ.get('WAIT','240')) and g.p.poll() is None and not ('三秒没做完' in g.log() and not os.environ.get('CRUMB')):'[存档] 载入' in g.log() or g.tap('A',.4);time.sleep(.5)
        for _ in range(4):g.tap('A',.5)
        time.sleep(4)
    m=len(g.log());time.sleep(float(os.environ.get('SECS','14')));x=g.log()[m:];runwin_.snap(g.p.pid,O/f'{名}-{号}.png');g.p.kill();g.p.wait();return x
for 名 in sys.argv[2].split(','):
    for 项 in sys.argv[3].split(','):
        if 项[0]=='开':                                        # 只开这几样，看起不起得来
            x=开(名,项,FINE='3',DT='.0333',LEAN=项[1:]);print('==',名,项,len(re.findall('gpu_ms=',x)),'张',flush=True);continue
        if 项 in('全','慢','老机'):
            for 说,k in((('性能模式，一张 60 毫秒',dict(FINE='0',DT='.06')),('性能模式，一张 33 毫秒',dict(FINE='0',DT='.0333')),('性能模式，一张 17 毫秒',dict(FINE='0',DT='.01667'))) if 项=='慢' else (('性能模式，一张 75 毫秒',dict(FINE='0',DT='.075')),('老电脑，一张 50 毫秒',dict(FINE='3',DT='.05'))) if 项=='老机' else (('性能模式',dict(FINE='0',DT='.0333')),('老电脑',dict(FINE='3',DT='.0333')))):
                E=[float(a) for a in re.findall(r'gpu_ms=[\d.]+ status=\d+ end=([\d.]+)',开(名,说.split('，')[-1].replace(' ',''),**k))];print('==',名,说,f'每张 {1000*(E[-1]-E[0])/(len(E)-1):.2f} 毫秒，{len(E)} 张' if len(E)>9 else '没画起来',flush=True)
            continue
        块={}
        for n,o,ms,e in re.findall(r'AB120 (\d+) (\d) ([\d.]+) ([\d.]+)',开(名,项,FINE='3',DT='.0333',LEAN_AB=项,**({'LEAN':os.environ['LEAN']} if os.environ.get('LEAN') else {}))):块.setdefault((int(n)//40,int(o)),[]).append((int(n),float(e)))
        C={0:[],1:[]}
        for (b,o),v in 块.items():
            v=[a for a in sorted(v) if a[0]%40>=8]
            if len(v)>28:C[o].append(1000*(v[-1][1]-v[0][1])/(len(v)-1))
        if len(C[0])>2 and len(C[1])>2:
            a,b=st.median(C[1]),st.median(C[0]);print('==',名,'项',项,f'关掉这样省法 {a:.2f}，开着 {b:.2f}，省 {a-b:.2f} 毫秒（{100*(a-b)/a:.0f}%），{len(C[1])}＋{len(C[0])} 段，段与段差 {st.pstdev(C[0]):.2f}',flush=True)
        else:print('==',名,'项',项,'没量成',{k:len(v) for k,v in C.items()},flush=True)
print('走完')
