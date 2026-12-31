"""遗迹那一屏点右键能退：ruinwin.py 输出目录 [步骤，默认 ruin 9]。右键、Esc 各一局，退完日志要有“在店”"""
import os,re,shutil,sys,time;from pathlib import Path
from PIL import ImageChops,ImageStat;import runwin_;from runwin_ import townwalk as T
H=Path(__file__).resolve().parent;O=H/sys.argv[1];步=sys.argv[2] if len(sys.argv)>2 else 'ruin 9';shutil.rmtree(O,ignore_errors=True);O.mkdir();坏=0
for 名,句 in (('右键','right .5 .5'),('Esc','key 27 .08')):
    d=O/名;d.mkdir();g=T.Game(d,2,HP_TEST=f'idle;gold 3000000;{步};report;go',ORIGIN='19');done=lambda:'[验] 在店' in g.log()
    def say(w,t):
        z=time.time()+20
        while (d/'remote.txt').exists() and time.time()<z:time.sleep(.05)
        (d/'r.tmp').write_text(w+'\n');os.replace(d/'r.tmp',d/'remote.txt');time.sleep(t)
    z=time.time()+110
    while time.time()<z and '[街景]' not in g.log() and not re.search(r'\[(遗迹|名胜|验)\]',g.log()):time.sleep(.3)
    time.sleep(9);a=g.shot(d/'进.png');早=done();n=0
    say(句,2);b=g.shot(d/'退.png');差=sum(ImageStat.Stat(ImageChops.difference(a.resize((480,270)).convert('RGB'),b.resize((480,270)).convert('RGB'))).mean)/3;字=ImageStat.Stat(b.convert('RGB').crop((int(b.width*.05),int(b.height*.76),int(b.width*.9),int(b.height*.95)))).mean[0]
    while n<12 and not done():g.tap('A',1);n+=1      # 退了画，后头还有几句话，按确定点过去
    good=not 早 and 字>150 and done();坏+=not good;print('过　' if good else '不对','遗迹',名,f'一下退了画（底下换成说话那张纸，亮 {字:.0f}），再点 {n} 句话','早退' if 早 else '',f'差 {差:.0f}',[l[:90] for l in g.log().splitlines() if '[验]' in l][-4:],flush=True);g.close()
print('不对',坏);print('走完',flush=True)
