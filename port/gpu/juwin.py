"""main/qa/修这批/局.py 在 Windows 上要的那个“验证台”：补一个有 shot 的类，别的照 runwin_.game_。import juwin 之后再 import 局。直接跑：juwin.py 脚本（修这批/ 底下的名字） 输出目录 参数…"""
import contextlib,os,sys;from pathlib import Path
import runwin_;from runwin_ import M,townwalk as T
import session
class Bench(T.Game):
    def __init__(self):pass
    def shot(self,name=None):pass
session.Bench=Bench;起=session.game
@contextlib.contextmanager
def game(name,out,save=None,**more):      # 不走标题读档：那样步骤赶在读档页还没收的时候就做，画面交不出来。直接到港的起法，页面看得见
    d=Path(out)/'直';d.mkdir(parents=True,exist_ok=True);os.environ['HP_TEST']='idle;'+os.environ['HP_TEST'].replace('street -1;','')
    g=T.Game(d,2,ORIGIN='7',HOUR='14.5',**more);b=Bench();b.__dict__.update(g.__dict__)
    try:yield b
    finally:
        if g.p.poll() is None:g.p.kill()
        g.p.wait(200)
session.game=game;sys.path[:0]=[str(M/'qa/修这批'),str(M/'play/homeport/qa')];import 局
def shot(self,name=None):
    to=Path(name) if name else self.dir/'live.png';to.unlink(missing_ok=True);runwin_.snap(self.p.pid,to)
    from PIL import Image
    return Image.open(to).convert('RGB') if to.exists() else None
局.CLASS.shot=shot
if __name__=='__main__':
    f=M/f'qa/修这批/{sys.argv[1]}.py';import shutil;o=Path(sys.argv[2]).resolve();shutil.rmtree(o,ignore_errors=True);o.mkdir();shutil.copytree(Path(__file__).with_name('prep')/'局',o/'局');sys.argv=[str(f),str(o),*sys.argv[3:]]
    try:exec(compile(f.read_text(encoding='utf-8'),str(f),'exec'),{'__name__':'__main__','__file__':str(f)})
    except SystemExit as e:print('退出码',e.code)
    except BaseException:
        import traceback;traceback.print_exc()
    print('走完',flush=True)
