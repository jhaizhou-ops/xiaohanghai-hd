"""城镇和规则内核的自检：素材齐不齐，编出来的是不是最新。./main-build check 会跑。"""
from pathlib import Path
import re,sys
root=Path(__file__).resolve().parents[2];towns=root/'towns';ports=towns/'ports'
table=re.search(r'townSaves\[\d+\]=\{(.*?)\};',(root/'coasts/sailing/build/tables.h').read_text())[1].split(',')
for k,t in enumerate(table[:97]):
    save=root/t.strip('"');assert t!='nullptr' and (save/'system').is_file() and any(save.glob('sc_slot*')),('缺开局档',k,t)
for f in ('Portrait','bustup','FirstGrp'):   # 缺了宿主只会悄悄显示原版立绘
    assert (towns.parent/f'portraits/romfs/{f}.dk4').stat().st_size>5e6,('缺重制立绘',f)
for f in [f'EventBG{i}' for i in (*range(1,9),'EX')]:   # 剧情插图同理
    assert (towns.parent/f'story/romfs/{f}.dk4').stat().st_size>5e6,('缺重制剧情插图',f)
for f in ('InfoBox.dk4','InfoBox2.dk4','CmScreen.dk4','DeckScrn.dk4','EvFrame.dk4','GoldRoad.dk4','IconSC.dk4','NxIcon.dk4','OcFrm.DK4','OldMap.dk4','Plaza.dk4','RouteFrm.dk4','TradeWin.dk4','startup.dk4',
          'mainbox.dk4','DeckShip.dk4','StlShip.dk4','Item56.dk4','Item32.dk4','TItem48.dk4','TItem24.dk4','Gun.dk4','Search.DK4','RouteMkr.dk4','OldMapStill.dk4','RouteMap.dk4','Remains.dk4','EvItem.dk4',
          'TitleSC.dk4','Weather.dk4','Zodiac.dk4','ScEffect.dk4'):
    assert (towns.parent/f'ui/romfs/{f}').is_file(),('缺重制界面，跑 界面/装包.py 主线',f)
box=towns.parent/'romfs.pack'      # 游戏只读这一个：原版包和四个 romfs 目录合成的
assert box.is_file() and all(f.stat().st_mtime_ns<=box.stat().st_mtime_ns for f in towns.parent.glob('*/romfs/**/*') if f.is_file()),'romfs.pack 没有或比素材旧，跑 pack/rom.py'
sys.path.insert(0,str(towns.parent/'pack'));import rom;assert rom.sound(box),'romfs.pack 和旁边的小账不是同一回写的，或者写坏了，跑 pack/rom.py'
assert (towns/'romfs/TownGrp.DK4').is_file(),'缺底图占位包，跑 towns/ports/plates.py'
assert (towns/'romfs/mappoint.dk4').is_file(),'缺抽空的原版招牌包，跑 towns/ports/plates.py'
for f in ('breeze','transition','plaza','north','glass'):   # 缺了城镇画面整个出不来
    assert (towns/f'assets/shaders/{f}.metallib').is_file(),('缺编好的着色器，跑 ./main-build town',f)
art=towns.parent/'ui/logbook/art'   # 缺了日志页只会显示空框
for d,n in (('bust',220),('item',231),('goods',105),('ship',34)): assert len([*(art/d).iterdir()])>=n,('缺日志素材，跑 界面/日志素材.py 和 界面/船图/大图船.py',d)
if '"pics.h"' in (root/'ui/logbook/bridge.c').read_text():     # 装图按“字库只存透明度”取色，字库没换，对话文字会变黑块
    font=root/'ui/romfs/SC/font.g1t';assert font.is_file() and 2e7<font.stat().st_size<3e7,('缺只存透明度的字库，在 界面/ 跑 字库.py',font)
if '.pack' in (ports/'assets.inc').read_text():     # 行人图读素材箱：哪套人物有制作说明，就得有压好的箱子
    crowd={f.stem for f in (ports/'crowd').glob('*.json')};absent=[n for n in sorted(crowd) if not (ports/f'crowd/{n}.pack').is_file() or (ports/f'crowd/{n}.pack').stat().st_size<1e5]
    assert len(crowd)>=20 and not absent,('缺行人素材箱，跑 pack/crowd.py',absent)
host=root/'kernel/host';gen=host/'gen'
def reads(folder):                                       # 编译器记下的依赖里，凡是我们自己的文件
    return {(host/x).resolve() for d in folder.rglob('*.d') for x in d.read_text().replace('\\\n',' ').split() if x[:1]!='/' and not x.endswith(':')}
inputs=reads(gen/'obj');assert inputs,'缺依赖记录，跑 ./main-build town'
looks={f for d in ('assets','hero','square','passage','navigation','ports') for f in (towns/d).rglob('*.metal')
         if not {'qa','backup','bench','yard'}&set(f.relative_to(towns).parts)}|{towns.parent/'ui/logbook/glass.metal'}
made=min(f.stat().st_mtime_ns for f in (towns/'assets/shaders').glob('*.metallib'))
stale=[str(f.relative_to(root)) for f in inputs if f.stat().st_mtime_ns>(host/'town.o').stat().st_mtime_ns]+[str(f.relative_to(towns.parent)) for f in looks if f.stat().st_mtime_ns>made]
assert not stale,('run ./main-build town',stale)
assert (host/'town.o').stat().st_mtime_ns<=(root/'coasts/sailing/bin/world').stat().st_mtime_ns,'内核比航行程序新，跑 ./main-build world'
print('PASS 97 座港的开局档，',len(inputs|looks),'个内核和城镇源文件都已编进去')
