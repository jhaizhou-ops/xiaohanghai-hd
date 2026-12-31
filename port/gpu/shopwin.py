"""船厂那几条走查（main/qa/修这批）在 Windows 真包上原样跑，只走电脑那几组：shopwin.py 全修|船牌|改船名|慢两下 输出目录 [慢两下：隔几秒…]"""
import sys;from pathlib import Path
import runwin_;from runwin_ import M
名=sys.argv[1];f=M/f'qa/修这批/{名}.py';t=(f if f.exists() else Path(__file__).with_name(名+'.py')).read_text(encoding='utf-8')
if 名=='慢两下':      # 只走鼠标；不编 Mac 的小库；两下之间由游戏那头掐时间
    import os;os.environ['ONLY']='鼠标'
    for a,b in (("sp.run(['clang'","0 and sp.run(['clang'"),("点(p,隔);点(p,1.5)","两下(p,隔,1.5)"),("点(p,隔);点(p,1.2)","两下(p,隔,1.2)"),("        finally:g.close()","        finally:\n            try:g.close()\n            except Exception as e:print('     这局的进程收得慢',局,repr(e)[-40:])"),("        def 页():","        def 两下(p,隔,t):\n            with F.open('a') as f:f.write(f'twice {p[0]:.4f} {p[1]:.4f} {隔}\\n')\n            time.sleep(隔+.4+t)\n        def 页():")):
        assert t.count(a)==1,a;t=t.replace(a,b)
换={'全修':("(('鼠标',2,None),('触屏',0,'2868x1320@956'),('小屏',0,'1334x750@667'),('平板',0,'2752x2064@1376'))","(('鼠标',2,None),)"),'船牌':("(('触屏',0,'2868x1320@956'),('小屏',0,'1334x750@667'),('鼠标',2,None),('手柄',1,None))","(('鼠标',2,None),)"),'改船名':(",('触屏点别处算写好',0,'2868x1320@956','别处'))",")")}.get(名)
if 换:assert t.count(换[0])==1;t=t.replace(*换)
sys.argv=[str(f),str(Path(sys.argv[2]).resolve()),*sys.argv[3:]]
try:exec(compile(t,str(f),'exec'),{'__name__':'__main__','__file__':str(f)})
except SystemExit as e:print('退出码',e.code)
except BaseException:
    import traceback;traceback.print_exc()
print('走完',flush=True)
