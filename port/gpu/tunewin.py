"""Windows 上跑 port/check/曲子对.py，和 Mac 同一份：tunewin.py 输出目录 城,剧情,仗。曲子对.py、平时的曲子.py 要和它放在一起"""
import os,runpy,sys;from pathlib import Path
from runwin_ import M
H=Path(__file__).resolve().parent;O=(H/sys.argv[1]).resolve();O.mkdir(parents=True,exist_ok=True);sys.argv=['曲子对.py',str(O),*sys.argv[2:]];os.chdir(M)
try:runpy.run_path(str(H/'曲子对.py'),run_name='__main__')
except SystemExit as e:print('退出码',e.code)
except BaseException:
    import traceback;traceback.print_exc()
print('走完',flush=True)
