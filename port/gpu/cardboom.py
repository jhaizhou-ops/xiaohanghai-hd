"""数显卡时有一块问不得（内测 某位玩家）：cardboom.py 输出目录。CARD_TWIN 把头一块登记成两遍，CARD_BOOM=3 第三块一问就跳空地址，带叹号是整个程序没了。
过：平常照旧选那块；一问就崩的，头一回就进得了标题；整个没了的，第二回跳过它进得了标题；换了账上的签名，又去问它；全都问不得，说人话再退"""
import os,re,shutil,subprocess as sp,sys,time;from pathlib import Path
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);坏=0
def ok(y,t):
    global 坏;坏+=not y;print('过　' if y else '不过',t,flush=True)
def 开(名,家,等=25,**e):
    d=O/名;d.mkdir();h=O/家
    if not h.exists():h.mkdir()
    v={k:x for k,x in os.environ.items() if k not in('GPU','HP_TEST','TOWN_TEST','GPU_SKIP')};v.update(GAME_HOME=h.as_posix(),SILENT='1',DM_AUDIO_MUTE='1',REMOTE=str(d/'r.txt'),SEA_VOYAGE=(d/'v').as_posix(),TITLE_FIRST='1',OPENING='0',ORIGIN='18',SHIP_CODE='15',PORT_SCENE='1',OCEAN_CAPE='1',INSIGNIA='1',HOUR='14',SHOT='3',SEA='1',STREAM_LOG='1',**e)
    f=d/'log.txt';p=sp.Popen([str(H/'小航海时代.exe')],cwd=H,env=v,stdout=f.open('wb'),stderr=sp.STDOUT);L=lambda:f.read_text(encoding='utf-8',errors='replace');t=time.time()
    while time.time()-t<等 and p.poll() is None and L().count('gpu_ms=')<30:time.sleep(.2)
    x=L();进=x.count('gpu_ms=')>=30;码=p.poll();码 is None and (p.kill(),p.wait());print('  ',[l[:110] for l in x.splitlines() if re.search(r'^\[显卡\] (第|问|共|上回)|弹框|走查|\[崩\]',l)],flush=True);return 进,码,x
用=lambda x:(re.findall(r'\[显卡\] 共 \d+ 块，用第 \d+ 块 (.*)',x) or [''])[-1]
a,_,x=开('平常','甲');原=用(x);ok(a and 原,f'平常：用 {原}');b,_,x=开('两遍','甲',CARD_TWIN='1');ok(b and 用(x)==原 and '和前头那块一样' in x,f'头一块登记两遍：只认一份，还用 {用(x)}')
a,c,x=开('一问就崩','乙',CARD_TWIN='1',CARD_BOOM='3');ok(a and 用(x) and '一问就崩' in x,f'第三块一问就崩：头一回就进得了标题，用 {用(x)}，退出码 {c}')
a,c,x=开('整个没了一','丙',CARD_TWIN='1',CARD_BOOM='3!');ok(not a and c==9,f'整个程序没了，退出码 {c}');a,c,x=开('整个没了二','丙',CARD_TWIN='1',CARD_BOOM='3!');ok(a and '这回不碰它' in x and 用(x),f'第二回跳过它，进得了标题，用 {用(x)}')
a,c,x=开('再一回','丙',CARD_TWIN='1',CARD_BOOM='3!');ok(a and '上回问不得，跳过' in x,'第三回照旧跳过')
a,c,x=开('换了版本','丙',CARD_TWIN='1',CARD_BOOM='3!',APP_VERSION='0.1.9999');ok(a and '上回问不得，跳过' in x,'换了游戏版本：账还认，不白停一回')
k=O/'丙/gpu-skip.txt';s=k.read_text(encoding='utf-8').split('\n');s[0]='旧驱动';k.write_text('\n'.join(s),encoding='utf-8');a,c,x=开('换了驱动','丙',CARD_TWIN='1');ok(a and '跳过' not in x.replace('和前头那块一样，跳过','') and 用(x)==原,f'换了驱动：账作废，又用 {用(x)}')
a,c,x=开('全问不得','丁',CARD_BOOM='*');ok(not a and '[弹框]' in x and c is not None,f'每块都问不得：说了人话再退，退出码 {c} '+str(re.findall(r'\[弹框\] .*',x)[:1])[:90]);a,c,x=开('全问不得以后','丁');ok(a and 用(x)==原,f'下回照常再问，用 {用(x)}')
a,c,x=开('点名核显','甲',100,GPU='Intel');ok(a and 'Intel' in 用(x),f'点名核显：用 {用(x)}')
print('不过',坏);print('走完')
