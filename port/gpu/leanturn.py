"""“老电脑”转镜头、停着看浪，录下每一张：leanturn.py 输出目录。外海，按住右键一秒半横着拖过大半屏，再停两秒。片子是一张张 NV12（宽、高看日志 [录]），取回来逐张看云雾拖不拖影、浪接不接得顺；性能模式同样来一遍"""
import os,re,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True)
for 画 in '30':
    d=O/画;d.mkdir();shutil.copytree(H/'csN/档/捏旧',d/'voyage',ignore=shutil.ignore_patterns('save.lock'))
    g=T.Game(d,2,ORIGIN='18',TITLE_FIRST='1',OPENING='0',AT_ANCHOR='',TOWN_TEST='',HP_TEST='',HOUR='11',STREAM_LOG='1',RATE='1',FINE=画);t=time.time()
    while not re.search(r'\[账本\] (起来|上街)',g.log()) and time.time()-t<120 and g.p.poll() is None:'[存档] 载入' in g.log() or g.tap('A',.4);time.sleep(.5)
    for _ in range(4):g.tap('A',.5)
    time.sleep(6);(d/'q.tmp').write_text(f'rec {(d/"r.nv12").as_posix()} 1\nturn .3 .35 .85 .3 1.5\nwait 2\n');os.replace(d/'q.tmp',d/'remote.txt');time.sleep(7);print('==',画,re.findall(r'\[录\].*',g.log()),(d/'r.nv12').stat().st_size,flush=True);g.p.kill();g.p.wait()
print('走完')
