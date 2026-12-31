#!/usr/bin/env python3
"""main/ 里任何一支走查脚本，原样拿来跑 Intel 版：walk.py 脚本 参数…。它起的 bin/world 换成 Intel 版那份（Rosetta 下跑 x86，INTEL=1 装成 Intel 显卡），别的一个字不改。
窗口看不见、不挡鼠标、不出声，存档在临时目录。APP=应用 APP_HOME=数据夹：不跑开发用的那棵树，跑出好的 app，资源包从头导。AT=目录：脚本写明要在哪个目录里跑的（捏船那几支要 main）。CHECK=1 连 Metal 的查错层一起开。例：walk.py main/coasts/sailing/townwalk.py 1"""
import os,re,runpy,subprocess as sp,sys
from pathlib import Path
PORT=Path(__file__).resolve().parents[1];MAIN=PORT.parent/'main';TREE=PORT/'gen/mac/tree/main';real=sp.Popen;APP=os.environ.get('APP')
def env(e):
    e=dict(os.environ if e is None else e,INTEL='1',**({'HAILU_HOME':os.environ['APP_HOME'],'TITLE_FIRST':(e or os.environ).get('TITLE_FIRST','0')} if APP else {'HAILU_TREE':str(TREE)}),DM_AUDIO_MUTE='1',**({} if Path(sys.argv[0]).name=='开关账.py' else {'SILENT':'1'}))      # 开关账.py 自己把送出去的声音压成 0，要的是游戏想放多响
    if os.environ.get('CHECK'):e.update(MTL_DEBUG_LAYER='1',MTL_DEBUG_LAYER_ERROR_MODE='nslog',MTL_DEBUG_LAYER_WARNING_MODE='nslog')
    return e
class Popen(real):
    def __init__(s,a,*l,**k):
        name=os.path.normpath(str(a[0])) if isinstance(a,(list,tuple)) else ''
        if name.endswith(('bin/world','bin/world-walk')):      # world-walk：有的走查先把程序拷一份换个名字再开（免得动到玩家的窗口设置）
            a=[f'{APP}/Contents/MacOS/world' if APP else str(TREE/'coasts/sailing/bin/world'),*a[1:]];k['env']=env(k.get('env'));w=Path(k.get('cwd') or os.getcwd()).resolve()
            if w.is_relative_to(MAIN):k['cwd']=str(TREE/w.relative_to(MAIN))
        elif name.endswith('kernel/host/bench'):      # 城里的台子：build.py 台子
            a=[str(PORT/'gen/mac/bench'),*map(str,a[1:])];k['env']=env(k.get('env'));w=Path(k.get('cwd') or os.getcwd()).resolve()
            if w.is_relative_to(MAIN):k['cwd']=str(TREE/w.relative_to(MAIN))
        elif name in('clang','clang++') and '-dynamiclib' in a:a=[a[0],'-arch','x86_64','-arch','arm64',*a[1:]]      # 走查自己编的挂件，两种机器都带上
        super().__init__(a,*l,**k)
sp.Popen=Popen
_read=Path.read_text
def read_text(s,*l,**k):return re.sub(r'\[装成 Intel\] 显卡[^\n]*\n','',_read(s,*l,**k))      # 这一行会插进别的日志一行当中，把数字断开
Path.read_text=read_text
if __name__=='__main__':
    f=Path(sys.argv[1]).resolve();sys.argv=[str(f),*sys.argv[2:]];sys.path[0]=str(f.parent);os.chdir(os.environ.get('AT',f.parent));runpy.run_path(str(f),run_name='__main__')
