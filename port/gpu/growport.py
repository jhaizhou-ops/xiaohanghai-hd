"""城里把港养大一档、当场从码头出海（内测 某位玩家，淡水）：growport.py 输出目录 [发展度，默认 1105]。main/qa/出海/升档出海.py 原样跑，摆局那步用 prep/淡水摆 现成的"""
import sys;from pathlib import Path
import runwin_;from runwin_ import M
f=M/'qa/出海/升档出海.py';t=f.read_text(encoding='utf-8') if f.exists() else Path(__file__).with_name('升档出海.py').read_text(encoding='utf-8');a=t.index("台.run(d,'摆'");b=t.index("g=T.Game.__new__");t=t[:a]+f"shutil.copytree({str(Path(__file__).with_name('prep')/'淡水摆')!r},d/'摆')\n"+t[b:]
sys.argv=[str(f),str(Path(sys.argv[1]).resolve()),'89','200',sys.argv[2] if len(sys.argv)>2 else '1105'];t=t.replace("read_text()","read_text(encoding='utf-8',errors='replace')")
try:exec(compile(t,str(f),'exec'),{'__name__':'__main__','__file__':str(f)})
except SystemExit as e:print('退出码',e.code)
except BaseException:
    import traceback;traceback.print_exc()
print('走完',flush=True)
