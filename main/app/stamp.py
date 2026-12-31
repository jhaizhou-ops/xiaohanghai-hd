"""版本号：0.1.第几笔提交，后头带提交号。玩家照着念，我们照着找得到是哪一份程序。有没提交的改动就在末尾加“改”。各平台打包脚本都用它。
stamp.py 单独跑就打印出来。包名也写在这儿，只此一处；安卓的在 port/android/AndroidManifest.xml，要一样。"""
import os,subprocess as sp
from pathlib import Path
ID='com.example.xhh'      # 包名，换成你自己的。Mac 单独版后头加 .play
# HAILU_TRIAL=1：给一位玩家的试用包。名字里带“，改”，游戏就不查新版（fresh.h 的 fresh_mine）：不然下一版正式的会催 TA 换掉，换了那处改动就没了。正式版收进去以后，由官网在回复里叫 TA 换
def stamp():                                                   # (给系统看的数字, 给人看的一句)
    g=lambda *a:sp.run(['git','-C',str(Path(__file__).parent),*a],capture_output=True,text=True).stdout.strip()
    n=g('rev-list','--count','HEAD') or '0';return n,f'0.1.{n}（{g("rev-parse","--short=8","HEAD") or "没有版本库"}{"，改，试用" if os.environ.get("HAILU_TRIAL") else "，改" if g("status","--porcelain","-uno","--",":/main") else ""}）'
def hooked():                                                  # 安卓线的办法
    """原版机器码是不是照现在的挂钩烤的，不是就不打包：忘了 ./main-build town，包照样出，玩家一开就停。
    比的是内容，和 ui/logbook/bridge.c 开机时比的同一个指纹；比时间会漏，备料从主仓拷来的可能时间新、挂钩却旧"""
    import sys,tempfile;M=Path(__file__).resolve().parents[1];b=M/'towns/host/baked/main.patched.bin'
    with tempfile.TemporaryDirectory() as t:
        c=Path(t)/'a.c';c.write_text(f'#include <stdio.h>\n#include "{M}/ui/logbook/hookbase.h"\nint main(void){{printf("%llu %u",(unsigned long long)hook_stamp(),(unsigned)HOOK_ROOM_END);}}\n');sp.run(['clang','-w',str(c),'-o',f'{t}/a'],check=True);want,end=map(int,sp.run([f'{t}/a'],capture_output=True,text=True,check=True).stdout.split())
    was=None
    if b.exists():
        with b.open('rb') as f:f.seek(end-8);was=int.from_bytes(f.read(8),'little')
    if was!=want:sys.exit('不打包：原版机器码没照现在的挂钩重烤，这样的包一开就停。先在 main 里跑 ./main-build town')
if __name__=='__main__':print(*stamp())
