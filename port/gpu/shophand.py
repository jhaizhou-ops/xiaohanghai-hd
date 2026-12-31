"""船厂“全部修好”原处按两下，键盘、手柄各走：shophand.py 输出目录 键盘,手柄 [隔几秒…]。main/qa/修这批/慢两下.py 原样跑，手柄走假手柄库 pad.dll"""
import os,shutil,sys,time;from pathlib import Path
import runwin_;from runwin_ import M
H=Path(__file__).resolve().parent;f=M/'qa/修这批/慢两下.py';t=f.read_text(encoding='utf-8');os.environ['ONLY']=sys.argv[2];柄=H/'柄.txt';库=H/'xinput1_4.dll';原=runwin_.fed
def 写(b):
    q=H/'柄.tmp';q.write_text(f'{b} 0 0 0 0\n')
    for _ in range(200):
        try:os.replace(q,柄);return
        except OSError:time.sleep(.005)
def 念(x):
    if not x.startswith('pad '):return 原(x)
    写({'X':0x4000,'A':0x1000}[x[4]]);time.sleep(.1);写(0)
runwin_.fed=念;写(0)
for a,b in (("sp.run(['clang'","0 and sp.run(['clang'"),("env=dict(DYLD_INSERT_LIBRARIES=str(LIB),","env=dict(PAD_FILE=PAD_FILE,"),("        finally:g.close()","        finally:\n            try:g.close()\n            except Exception:pass")):assert t.count(a)==1,a;t=t.replace(a,b)
sys.argv=[str(f),str(Path(sys.argv[1]).resolve()),*sys.argv[3:]];'手柄' in os.environ['ONLY'] and shutil.copy(H/'pad.dll',库)
try:exec(compile(t,str(f),'exec'),{'__name__':'__main__','__file__':str(f),'PAD_FILE':str(柄)})
except SystemExit as e:print('退出码',e.code)
except BaseException:
    import traceback;traceback.print_exc()
finally:time.sleep(1);库.unlink(missing_ok=True)
print('走完',flush=True)
