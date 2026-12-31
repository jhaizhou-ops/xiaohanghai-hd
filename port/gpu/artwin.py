"""老存档读进新包，七件珍宝有没有图：artwin.py 输出目录 航程夹（人停在城里的老档）。读自动存档上街，HP_TEST 把七件记到手，翻情报的宝物页，一件一张"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir();d=O/'局';d.mkdir();shutil.copytree(H/sys.argv[2],d/'voyage',ignore=shutil.ignore_patterns('save.lock'));(d/'ctl.txt').write_text('');os.environ['HP_TEST']='late;gold 90000;gems 127;go'
src=H/'src/main/qa/长跑/城里存.py';sys.argv=[str(src),str(O/'x'),'x'];ns={'__file__':str(src),'__name__':'cun'};exec(compile(src.read_text(encoding='utf-8').split("if what=='杀进程':")[0],str(src),'exec'),ns)
def g_():return ns['titled'](d)
g=g_()
try:
    ns['resume'](g);w=T.Walk(g);print([l[:120] for l in g.log().splitlines() if '[账本]' in l][:3],flush=True)
    if '[账本] 起来' in g.log():                                # 存在海上：按 B 进港
        for _ in range(30):
            g.tap('B',1.2)
            if '[出海] 到港' in g.log():break
    w.until('street',ask='B',t=90);time.sleep(2);z=time.time()+30
    while '[验] 交还' not in g.log() and time.time()<z:time.sleep(.5)
    g.tap('T.3198x.953',2);[g.tap('R',1.2) for _ in range(3)];g.shot(O/'宝物页.png')
    for i in range(12):g.shot(O/f'{i:02}.png');g.tap('Right',.9)
    print('过　' if g.p.poll() is None else '不对','翻完',[l[:140] for l in g.log().splitlines() if 'RED' in l or '缺图' in l][:4],flush=True)
except BaseException as e:
    print('没走完',repr(e)[:300],flush=True)
    try:g.shot(O/'卡.png')
    except Exception:pass
try:g.close()
except Exception:pass
print('走完',flush=True)
