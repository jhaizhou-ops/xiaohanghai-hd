"""装作素材读不出来：readfail.py 输出目录 [出海,打仗] [只走这几样,…]。海上（五条船）、打仗（五对五）各走一遍：平常、遮光头一回读不出、遮光三回都读不出、船模头一回、船模回回读不出。真窗口，不出声。
过：能读回来的照走、一条红字没有；遮光读不出的照画、有那条红字、不退；船模读不出的存过档、说过人话、自己正常退"""
import concurrent.futures as cf,os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);坏=0
战=dict(WORLD_TEST='1',SHOT='3',SEA='1',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',STREAM_LOG='1',SHIP_CODE='29',ENEMY_CODE='14',MATES='15,28,14,5',FOES='14,8,25,14',ORIGIN='18',DEST='47',HOUR='14.5',AT97='94560,37920,2.0',SEA_DUEL='1',STEADY='1',DUEL_DEMO='1',TITLE_FIRST='',AT_ANCHOR='',TOWN_TEST='',HP_TEST='')
def ok(y,t):
    global 坏;坏+=not y;print('过　' if y else '不过',t,flush=True)
红=lambda x:[l[:150] for l in x.splitlines() if re.search(r'\[RED\]|\[崩\]|CRASH|三秒没做完|\[掉线\]',l)]
def 走(a):
    场,说,e=a
    d=O/f'{场}{说}';d.mkdir()
    if 场=='出海':shutil.copytree(H/'csN/档/捏旧',d/'voyage',ignore=shutil.ignore_patterns('save.lock'))
    g=T.Game(d,2,**(dict(ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',STREAM_LOG='1',RATE='1') if 场=='出海' else 战),**({'READ_FAIL':e} if e else {}));t=time.time()
    while time.time()-t<150 and g.p.poll() is None:
        x=g.log()
        if x.count('gpu_ms=')>300 and (场!='出海' or re.search(r'\[账本\] (起来|上街)',x)):break
        场=='出海' and '[存档] 载入' not in x and g.tap('A',.4);time.sleep(.5)
    if 说[-1]!='断':time.sleep(8)
    else:
        z=time.time()+30
        while g.p.poll() is None and time.time()<z:time.sleep(.5)
    x=g.log();r=红(x);读=[l[:140] for l in x.splitlines() if '[读盘]' in l or '船身遮光' in l or '[弹框]' in l];备=re.findall(r'BREW120.*',x)[:2];活=g.p.poll() is None
    if 活:runwin_.snap(g.p.pid,d/'屏.png')
    回=any('第 2 回读出来了' in l for l in 读)
    if 说=='平常':ok(活 and not r and not 读,f'{场} {说}：没停、没红字 {r[:3]} {备}')
    elif 说[-1]=='一':ok(活 and not r and 回,f'{场} {说}：第二回读回来，照走 {读} {r[:2]}')
    elif 说=='遮光三':ok(活 and any('船身遮光' in l for l in r) and all('读' in l for l in r),f'{场} {说}：顶白照画，没停 {读}')
    else:ok(not 活 and g.p.poll()==0 and any('存过档' in l or '造不成海' in l for l in 读) and any('读不到素材' in l for l in 读),f'{场} {说}：存档、说话、自己退，退出码 {g.p.poll()} {读} {r[-2:]}')
    if 活:g.p.kill()
    g.p.wait()
样=(('平常',''),('遮光一','model/ao,1'),('遮光三','model/ao,3'),('船模一','Open.pack,1'),('船模断','Open.pack,99'),('材质断','craft.pack,99'),('徽记断','marco.r8,99'),('异象断','omen.bin,99'),('海图一','world.bin,1'),('海图断','world.bin,99'),('泥沙断','plumes.bin,99'),('着色一','metallib,1'),('着色断','metallib,99'))
if __name__=='__main__':
    份=3 if 'NVIDIA' in os.environ.get('GPU','') else 2
    with cf.ThreadPoolExecutor(份) as P:list(P.map(走,[(场,*x) for 场 in (sys.argv[2].split(',') if len(sys.argv)>2 else ['出海','打仗']) for x in 样 if (场=='出海' or x[0]!='异象断') and (len(sys.argv)<4 or x[0] in sys.argv[3].split(','))]))      # 打仗不读异象那份
print('不过',坏);print('走完')
