"""main/qa/捏船 里那几条在 Windows 真包上原样跑：craftmore.py 强停|近身|断|混战|晒 输出目录 参数…。强停去掉“退后台”那三回（Mac 的信号，这边没有）"""
import re,sys;from pathlib import Path
import runwin_;from runwin_ import M
名=sys.argv[1];f=M/f'qa/捏船/{名}.py';t=f.read_text(encoding='utf-8')
if 名=='强停':
    a="+[(i,'退后台') for i in range(3)]";assert t.count(a)==1;t=t.replace(a,'').replace('for i in range(4)','for i in range(2)').replace("for i in range(3)]\n","for i in range(2)]\n").replace('time.time()+45','time.time()+200').replace('t=90)','t=240)')
sys.argv=[str(f),str(Path(sys.argv[2]).resolve()),*sys.argv[3:]]
try:exec(compile(t,str(f),'exec'),{'__name__':'__main__','__file__':str(f)})
except SystemExit as e:print('退出码',e.code)
except BaseException:
    import traceback;traceback.print_exc()
print('走完',flush=True)
