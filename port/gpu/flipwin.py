"""进船厂来回翻、退出、再进：flipwin.py 输出目录 几趟。每趟慢翻两下、手快连翻六下、收页；看停不停机，有没有“还错了”的红字"""
import re,sys,time;from pathlib import Path
趟=int(sys.argv[2]);H=Path(__file__).resolve().parent;s=(H/'yardwin.py').read_text(encoding='utf-8');sys.argv=[sys.argv[0],sys.argv[1],'窗'];exec(compile(s[:s.index("try:\n    T.arrive(")],'yardwin.py','exec'))
进=翻=0
try:
    T.arrive(g,50,0);time.sleep(3)
    for k in range(趟):
        n=g.log().count('[船台]')
        for _ in range(8):
            if g.log().count('[船台]')>n:break
            g.tap(at(1308,286) if T.state(g.shot())=='street' else 'A',2.2)
        进+=g.log().count('[船台]')>n;[g.tap(x,.9) for x in('Right','Left')];[g.tap(x,.06) for x in 'Right Right Left Right Left Left'.split()];翻+=8
        if k in(0,趟-1):time.sleep(1.5);pic(f'第{k+1}趟')
        for _ in range(8):
            g.tap('B',.7)
            if T.state(g.shot())=='street':break
    x=g.log();print('过　' if g.p.poll() is None and '[崩]' not in x and 进==趟 else '不对',f'进了 {进} 趟、翻了 {翻} 下，程序',g.p.poll(),'红字',len(re.findall(r'\[RED\]',x)),*re.findall(r'.*\[RED\].*',x)[:3],flush=True)
except BaseException as e:print('没走完',repr(e)[:200],'程序',g.p.poll(),re.findall(r'\[崩\].*',g.log())[:1],flush=True)
finally:g.close()
print('走完',flush=True)
