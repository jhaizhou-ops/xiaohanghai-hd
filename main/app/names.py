"""内核对外露的函数名，一行一个，给 ld -exported_symbols_list。电脑版（kernel/host/Makefile）和手机版（app/ios/kernel.py）都从这里拿，只此一份。
link.h 里的 core_*、input.h 里的 hand_*、display.h 里的 display_* 写了声明就自动算上；不在这三个头文件里的，加进 MORE。没列上的，海面那边链接时会报找不到。"""
import re
from pathlib import Path
HERE=Path(__file__).parent
MORE=['coreAir','coreMurmur','crest_look','crest_texture','lb_pen_open','lb_pen_said','lb_pen_text','lb_pen_close','lb_pen_desk',
      'lamp_on','lamp_sky','lamp_hour']      # 黑市商人：play/lantern/lamp.h
def names():
    say=lambda f,head:re.findall(rf'(?m)^[A-Za-z].*?[ *]({head}_[a-z0-9_]+)\(',(HERE/f).read_text())
    return sorted({'_'+x for x in say('link.h','core')+say('input.h','hand')+say('display.h','display')+MORE})
if __name__=='__main__':print('\n'.join(names()))
