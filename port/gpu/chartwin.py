"""世界海图过太平洋，在 Windows 真包上跑 main/qa/海图/太平洋.py（或过线.py）：chartwin.py 太平洋|过线 输出目录"""
import sys;from pathlib import Path
import runwin_;from runwin_ import M
f=M/'qa/海图/走.py';t=f.read_text(encoding='utf-8');a=t.index("    mine=T.here/'bin/world-walk'");b=t.index("    g.p=sp.Popen([str(mine)]");t=t[:a]+t[b:].replace("sp.Popen([str(mine)]","sp.Popen(['bin/world']",1);f.write_text(t,encoding='utf-8')
旧=runwin_.sea_
def 念(x):
    c,_,h=x.partition(' ')
    if ',' not in h:return 旧(x)
    q=[float(v) for v in h.split(',')];p=lambda i:f'{q[i]/100:.4f} {q[i+1]/100:.4f}'
    if c in('2','7'):return f'click {p(0)}'
    if c=='6':return f'drag {p(0)} {p(2)} .4'
    if c=='5':
        import math;n=round(math.log(q[2])/math.log(1.25)) or 1;return f'move {p(0)}\n'+'\n'.join([f'wheel {1 if n>0 else -1} {p(0)}\nwait .05']*abs(n))
runwin_.keys.__defaults__=(念,)
s=M/f'qa/海图/{sys.argv[1]}.py';sys.argv=[str(s),str(Path(sys.argv[2]).resolve()),'屏=Mac'];import shutil;o=Path(sys.argv[1]);shutil.rmtree(o,ignore_errors=True);shutil.copytree(Path(__file__).with_name('prep'),o)
import builtins,io;真=Path.read_text;Path.read_text=lambda p,encoding='utf-8',errors='replace':真(p,encoding=encoding,errors=errors)
try:exec(compile(s.read_text(),str(s),'exec'),{'__name__':'__main__','__file__':str(s)})
except SystemExit as e:print('退出码',e.code)
except BaseException:
    import traceback;traceback.print_exc()
print('走完',flush=True)
