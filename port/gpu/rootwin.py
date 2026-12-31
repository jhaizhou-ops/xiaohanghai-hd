"""捏的船在弱核显上贵在哪：rootwin.py 输出目录 [场面…]。照某位玩家 的窗口 1440×812、画幅最低一档、读不了没写明格式的图；逐道量毫秒（GPU_COST=2），单独超过 PEAK 毫秒的当场报。旧＝五条都不捏，混＝只有旗舰捏，新＝五条都是最费的"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir()
均='均' in sys.argv[2:];查=next((a[1:] for a in sys.argv[2:] if a[0]=='查'),'')
for 名 in [a for a in sys.argv[2:] if a!='均' and a[0]!='查'] or ['捏旧','捏混','捏新']:
    d=O/名;d.mkdir();港=名 in('港混','港旧');口=名.startswith('港43');(d/'voyage').mkdir() if 口 else None;shutil.copytree(H/('prep/'+名+'/save') if 口 else H/('港档/'+名) if 港 else H/'csN/档'/名,d/('voyage/save' if 口 else 'voyage'),ignore=shutil.ignore_patterns('save.lock'))
    g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',STREAM_LOG='1',STEP='3',NO_FEAT='shaderStorageImageReadWithoutFormat',**(dict(GAUGE='1') if 均 else dict(LACK='1') if 查 else dict(GPU_COST='2',GPU_PEAK=os.environ.get('PEAK','2'),LACK='1')),**(dict(VKCHECK=查,VK_LAYER_PATH=str(H.parent),VK_LAYER_DUPLICATE_MESSAGE_LIMIT='1000000',GPU_COST='') if 查 else {}));t=time.time()
    def say(w,s=.5):
        z=time.time()+12
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.03)
        (d/'q.tmp').write_text(w+'\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(s)
    say('size 1440 812',.5)
    while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<(1500 if 查 else 300) and g.p.poll() is None:'[存档] 载入' in g.log() or g.tap('A',.4);time.sleep(.5)
    if 港:
        n=g.log().count('TOWN asleep');z=time.time()+150
        while g.log().count('TOWN asleep')<=n and time.time()<z and g.p.poll() is None:
            say('key 27 .08',.8);say('key 51 .08',1.2)
            for _ in range(8):
                if g.p.poll() is not None or g.log().count('TOWN asleep')>n:break
                g.tap('A',.7)
    if 查:                                                      # 等海面真画出来，再多画一阵，点掉弹的话
        z=time.time()+420
        while time.time()<z and g.p.poll() is None:
            x=g.log();k=x.rfind('[账本] 起来')
            if k>=0 and x[k:].count('GPU_BUDGET')>=150:break
            g.tap('A',.3);time.sleep(2)
        print('海面画了',g.log()[g.log().rfind('[账本] 起来'):].count('GPU_BUDGET'),'张',flush=True)
    time.sleep(30 if 均 else 12);runwin_.snap(g.p.pid,O/f'{名}.png');say('quit',0)
    try:g.p.wait(60)
    except Exception:g.p.kill();g.p.wait()
    L=g.log().splitlines();print('==',名,'程序',g.p.poll(),[l[:120] for l in L if l.startswith('RESOLUTION')][-1:]);耗=[l for l in L if l.startswith('[耗时]')];print('\n'.join(l[:150] for l in (耗[-25:] if 均 else 耗[:26])));重=[l for l in L if l.startswith('[重]')];print('单独重的',len(重));[print(l[:110]) for l in sorted(重,key=lambda l:-float(re.findall(r'，([\d.]+) 毫秒',l)[0]))[:24]];错=[l for l in L if '[验证]' in l or 'VUID' in l or 'Validation' in l];print('验证层',len(错),__import__('collections').Counter(m for l in 错 for m in re.findall(r'(?:VUID|SYNC)-[\w-]+',l)).most_common(14));print('没绑的',sorted({l[:110] for l in L if l.startswith('[没绑]')})[:12],flush=True)
print('走完',flush=True)
