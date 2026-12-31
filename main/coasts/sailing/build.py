"""编航行、航行里的海战和它们的着色器。源码就是 main/ocean.mm、main/ocean.metal，用编译开关分：
VOYAGE97 是有海图、有岸的海；再加 BATTLE97 是在这片海上打仗。先备好海岸和港口的数据，再编。"""
from pathlib import Path
import os,re,sys,subprocess as sp
work=Path(__file__).resolve().parent
sys.path.insert(0,str(work.parent/'kit'))
from base import link,REF
src=work/'source';d=work/'build';out=d/'bin'
sys.path.insert(0,str(src))
from sites import SITES
out.mkdir(exist_ok=True,parents=True)
(d/'shore').mkdir(exist_ok=True)
for key,target in [('shore',REF/'shore'),('bin',out),('atlas',work.parent/'atlas')]:link(work/key,target)
# Rebuild the optional coast-safe direct-leg cache on input changes.
assets=work/'assets'
# 四座专属场景：民居换成构件房，公共建筑收尾（cityfront.py、wards.py）
faces=[assets/f'fronts/P{k}'/f for k in (11,12,13,55) for f in ('cape.p32','cape.idx','tiles.bin','casters.idx','casters.tiles','mirror.idx','mirror.tiles','trees.idx','trees.tiles','harbour.pack')]+[assets/'wards.pack']
faceInputs=[src/f for f in ('cityfront.py','wards.py','streets.py','buildkit.py','elevations.py','ports1700.tsv')]+[assets/f'ports/P{k}'/f for k in (11,12,13,55) for f in ('cape.p32','cape.idx','casters.idx','mirror.idx','trees.idx','tide.bin','berths.bin','harbour.rgba')]
if any(not f.exists() for f in faces) or min(f.stat().st_mtime_ns for f in faces)<max(f.stat().st_mtime_ns for f in faceInputs):sp.run([sys.executable,'-B',src/'cityfront.py'],check=True)
# Natural groves have a separate packed canopy atlas, shared by all regions.
crowns=assets/'crowns.rgba'
if not crowns.exists() or crowns.stat().st_size!=1280*1920*4 or crowns.stat().st_mtime_ns<(src/'crowns.py').stat().st_mtime_ns:
    sp.run([sys.executable,'-B',src/'crowns.py'],check=True)
relief=assets/'relief.rgba'
if not relief.exists() or relief.stat().st_size!=1024**2*20 or relief.stat().st_mtime_ns<max((src/f).stat().st_mtime_ns for f in ('relief103.py','erosion103.cpp')):
    sp.run([sys.executable,'-B',src/'relief103.py'],check=True)
wetland=assets/'wetland.rgba'
if not wetland.exists() or wetland.stat().st_size!=1280**2*4 or wetland.stat().st_mtime_ns<max((src/f).stat().st_mtime_ns for f in ('wetland.py','crowns.py')):
    sp.run([sys.executable,'-B',src/'wetland.py'],check=True)
# 民居：立面和表面材质，房屋构件
for stem,made in (('elevations',('fronts.rgba','frontdeep.rgba')),('buildkit',('kit.pack',))):
    if any(not (assets/f).exists() for f in made) or min((assets/f).stat().st_mtime_ns for f in made)<(src/(stem+'.py')).stat().st_mtime_ns:
        sp.run([sys.executable,'-B',src/(stem+'.py')],check=True)
# 开峡：几处窄海峡，盖在冻住的 world.bin 上（straits.py）
straits=assets/'straits.bin'
if not straits.exists() or straits.stat().st_mtime_ns<max(f.stat().st_mtime_ns for f in (work/'straits.py',work/'harbours/straits.tsv',work/'harbours/canals.tsv',assets/'world.bin')) or not all((assets/f'canal{k}.bin').exists() for k in(7,8)):
    sp.run([sys.executable,'-B',work/'straits.py'],check=True)
# The new districts are derived from the previous immutable port survey.
plains=assets/'district-relief.u8'
relief_inputs=[src/'plains.py']+[assets/f for f in ('landforms.u8','world.bin','ports.tsv','terrain.csv')]
if not plains.exists() or plains.stat().st_mtime_ns<max(f.stat().st_mtime_ns for f in relief_inputs):
    sp.run([sys.executable,'-B',src/'plains.py'],check=True)
plans=[assets/f for f in ('districts.bin','districts.idx','district-ground.bin','district-lots.bin','district-wings.bin','district-size.bin','district-grown.bin','streets.pack')]
inputs=[src/'districts.py',src/'sites.h',src/'anchorages.py',src/'quarters.py',src/'forts.py',src/'port_studies.py',src/'mediterranean.py',src/'trade_coasts.py',src/'island_ports.py',src/'eastern_ports.py',src/'streets.py',src/'monuments.py',src/'batteries.py',src/'growth.py',src/'buildkit.py',src/'elevations.py',src/'ports1700.tsv']+[assets/f for f in ('waterfront.bin','waterfront.idx','lots.bin','world.bin','ports.tsv')]
if any(not f.exists() for f in plans) or min(f.stat().st_mtime_ns for f in plans)<max(f.stat().st_mtime_ns for f in inputs):
    sp.run([sys.executable,'-B',src/'districts.py'],check=True)
# Rebuild auxiliary geometry from current survey records only. No retessellation during flight.
for stem,output,deps in [('strand','joinery.pack',[*plans,src/'civic.py']),('handwork','handwork.rgba',[])]:
    script=src/(stem+'.py')
    dest=assets/output
    if not dest.exists() or not dest.stat().st_size or dest.stat().st_mtime_ns<max(f.stat().st_mtime_ns for f in [script,*deps]):
        sp.run([sys.executable,'-B',script],check=True)
lanes=assets/'district-lanes.rgba'
if not lanes.exists() or lanes.stat().st_mtime_ns<max(f.stat().st_mtime_ns for f in (src/'lanes.py',*plans)):
    sp.run([sys.executable,'-B',src/'lanes.py'],check=True)
gardens=assets/'district-gardens.bin'
gardenInputs=[src/'gardens.py',src/'ports1700.tsv',lanes,*plans]
if not gardens.exists() or gardens.stat().st_mtime_ns<max(v.stat().st_mtime_ns for v in gardenInputs):
    sp.run([sys.executable,'-B',src/'gardens.py'],check=True)
tracks=assets/'direct.bin'
track_inputs=[src.parents[2]/'play/landmark/ground.h']+[src/f for f in ('pilot.hpp','rail.hpp','compass.hpp','walls.hpp','batteries.tsv','bake_tracks.cpp')]+[assets/f for f in ('world.bin','straits.bin','ports.tsv','patches.bin','patches.ids','edges.tsv','itineraries.bin')]
if not tracks.exists() or max(f.stat().st_mtime_ns for f in track_inputs)>tracks.stat().st_mtime_ns:
    sp.run(['clang++','-std=c++17','-O3',src/'bake_tracks.cpp','-o',d/'bake_tracks'],check=True)
    temp=d/'direct.tmp'
    sp.run([d/'bake_tracks',temp,src/'batteries.tsv'],cwd=work,check=True)
    temp.replace(tracks)
# Sample actual autopilot corridors once. This never changes the navigation chart.
corridor=d/'fairways.bin'
if not corridor.exists() or corridor.stat().st_mtime_ns<max(f.stat().st_mtime_ns for f in [*track_inputs,tracks,src/'fairways.cpp',*plans]):
    sp.run(['clang++','-std=c++17','-O3',src/'fairways.cpp','-o',d/'fairways'],check=True)
    tmp=d/'fairways.pending'
    sp.run([d/'fairways',tmp,src/'batteries.tsv'],cwd=work,check=True)
    tmp.replace(corridor)
# 港里的船：先出船的网格和表面，再排泊位和航线
craft=[assets/'craft.pack',assets/'craftskin.pack'];moor=assets/'traffic.pack'
if any(not f.exists() for f in craft) or min(f.stat().st_mtime_ns for f in craft)<max(f.stat().st_mtime_ns for f in (src/'harbour_craft.py',src/'strand.py')):
    sp.run([sys.executable,'-B',src/'harbour_craft.py'],check=True)
fort=assets/'forts.pack'
if not fort.exists() or fort.stat().st_mtime_ns<max(f.stat().st_mtime_ns for f in (src/'batteries.py',src/'fortress.py',src/'harbour_craft.py',src/'strand.py')):
    sp.run([sys.executable,'-B',src/'batteries.py'],check=True)
if not moor.exists() or moor.stat().st_mtime_ns<max(f.stat().st_mtime_ns for f in [src/'roadstead.py',src/'harbour_craft.py',src/'calls.py',src/'ports1700.tsv',src/'batteries.tsv',assets/'berth-water.npz',corridor,*plans]):
    sp.run([sys.executable,'-B',src/'roadstead.py'],check=True)
# 每座港的开局档：哪一格、在哪个目录（从 main 算起）。海图上的名字和城镇那份名单要对得上。
root=work.parents[1];sys.path.insert(0,str(root/'towns/ports/atlas'));import play
named={r['id']:r['name'] for r in play.catalog()};slots=[0]*SITES;saves=[None]*SITES
for line in (assets/'ports.tsv').read_text().splitlines():
    key,name=line.split('\t')[:2]
    if named.get(key)!=name:continue
    folder,slot,_=play.source(key)
    if (folder/f'sc_slot{slot-1:02}').is_file() and (folder/'system').is_file():n=int(key[1:]);slots[n]=slot;saves[n]=str(folder.relative_to(root))
assert all(slots[:97]),('缺开局档',[n for n in range(97) if not slots[n]])
# 原程序的数据写成表：各家提督和商会。
from importlib import util
spec=util.spec_from_file_location('atlas_source',root/'towns/ports/atlas/source.py');world=util.module_from_spec(spec);spec.loader.exec_module(world)
sys.path.insert(0,str(src));import commanders,farms
lords=commanders.fleets(world.base);known,houses=commanders.names(world.base)
row=lambda v:'{'+','.join(map(str,v))+'}';quote=lambda s:'"'+s+'"'
tables='\n'.join(['#pragma once',f'static constexpr int townSlots[{SITES}]={row(slots)};','static constexpr const char *townSaves['+str(SITES)+']='+row(quote(s) if s else 'nullptr' for s in saves)+';',
    f'static constexpr int lords102[][6]={row(map(row,lords))};','static constexpr struct{int bust;const char *name;} faces102[]='+row('{%d,%s}'%(b,quote(n)) for b,n in known)+';',
    f'static constexpr const char *clans103[25]={row(map(quote,houses))};',
    # 各港炮台的位置（离锚地多远，朝哪边），见 source/batteries.tsv
    *farms.table(),                                         # 野地里的农庄怎么摆，见 source/farms.py
    'static constexpr double sites104[97][4]='+row('{'+','.join(l.split('\t')[2:])+'}' for l in (src/'batteries.tsv').read_text().splitlines()[1:])+';',''])
if not (d/'tables.h').exists() or (d/'tables.h').read_text()!=tables:(d/'tables.h').write_text(tables)
forms=assets/'omen.bin'
if not forms.exists() or forms.stat().st_mtime_ns<(src/'omenforms.py').stat().st_mtime_ns:sp.run([sys.executable,'-B',src/'omenforms.py'],check=True)
# 屋瓦、墙、铺地的料：从实料原图做
stuff=src/'material';skins=assets/'skins.rgba';scans=sorted((stuff/'原图').glob('*.webp'));assert len(scans)==16,'缺材质原图 source/material/原图'
if not skins.exists() or skins.stat().st_size!=16*4<<20 or skins.stat().st_mtime_ns<max(f.stat().st_mtime_ns for f in (stuff/'料.py',*scans)):sp.run([sys.executable,'-B',stuff/'料.py',stuff/'原图'],check=True)
# 程序只读素材箱：上面哪样网格、贴图重出过，箱子跟着重装。都新就只看一眼时间，不到一秒。
sp.run([sys.executable,'-B',root/'pack/mesh.py'],check=True)
sp.run([sys.executable,'-B',root/'pack/moves.py'],check=True)      # 白刃战走位表
sp.run([sys.executable,'-B',root/'pack/rom.py'],check=True)        # 原版包和 main/*/romfs 合成 romfs.pack，都没变就不动
# 编译。分块编，每块旁边留一份 .d，记着它读过哪些文件；都没变就不重编。
MAC='-mmacosx-version-min=14.0';NEW='-Werror=unguarded-availability'      # 最低 macOS 14；用了更新的系统接口又没先问版本，编译就停，和手机版一样
own=out.relative_to(root);paths=[x for p in (src,root/'.',root/'ui/logbook',d) for x in ('-iquote',os.path.relpath(p,root))]
def fresh(made,note):
    if not made.exists() or not note.exists():return False
    read=[f.replace('\\ ',' ') for f in re.findall(r'(?:[^\s\\]|\\ )+',note.read_text().split(':',1)[1])]
    return all((root/f).exists() and (root/f).stat().st_mtime_ns<=made.stat().st_mtime_ns for f in [*read,'coasts/sailing/build.py'])
def shader(name,*flags):
    made=out/f'{name}.metallib';note=out/f'{name}.metal.d'
    if fresh(made,note):return []
    air,new=own/f'{name}.air',own/f'{name}.new.metallib';metal=['xcrun','-sdk','macosx']
    return [([*metal,'metal',MAC,'-std=metal3.1','-O3','-DVOYAGE97=1',*flags,*paths,'-MMD','-MF',note,'-c','ocean.metal','-o',air],[*metal,'metallib',air,'-o',new],(root/new,made))]
def slim(name,which,*flags):                               # 捏船那两份：先只留用得着的入口（forge/trim.py），再编
    made=out/f'{name}.metallib';note=out/f'{name}.metal.d';src=own/f'{name}.metal'
    if fresh(made,note) and made.stat().st_mtime_ns>(root/'forge/trim.py').stat().st_mtime_ns:return []
    air,new=own/f'{name}.air',own/f'{name}.new.metallib';metal=['xcrun','-sdk','macosx'];cc=[*metal,'metal',MAC,'-std=metal3.1']
    sp.run([sys.executable,'-B','forge/trim.py',src,note,which,*map(str,cc),'-DVOYAGE97=1','-DFORGE_SHIP=1',*flags,*paths],cwd=root,check=True)
    return [([*cc,'-O3','-w','-c',src,'-o',air],[*metal,'metallib',air,'-o',new],(root/new,made))]
def part(name):                                            # 程序的一块，见 sea.h 开头；forge/ 里的是捏船
    unit=name;name=Path(name).stem;made=out/f'{name}.o';note=out/f'{name}.d'
    if fresh(made,note):return []
    # -fno-c++-static-destructors：退出时后台的线程可能还在用全局的锁和表，不拆就不会崩
    return [(['clang++',MAC,NEW,'-std=c++17','-O3','-fno-c++-static-destructors','-fobjc-arc','-DVOYAGE97=1',*paths,'-MMD','-MF',note,'-c',unit,'-o',own/f'{name}.new.o'],None,(out/f'{name}.new.o',made))]
# 航海和海战的仪表和城里的日志同一套画法。那是 C，单独编。
if not fresh(out/'instruments.o',out/'instruments.d'):
    sp.run(['clang',MAC,NEW,'-O2','-fobjc-arc','-fvisibility=hidden','-Wall','-Wno-unused-function','-Wno-unused-variable','-I','ui/logbook','-I',src,'-iquote','.','-MMD','-MF',out/'instruments.d','-c',src/'instruments.m','-o',out/'instruments.o'],cwd=root,check=True)
# 单挑的播放器和着色器自成一份，海战和航行都接它。
sp.run(['zsh','melee/build.sh'],cwd=root,check=True)
units=[*(f'{n}.mm' for n in ('ocean','sea_make','sea_step','sea_draw','sea_shapes','sea_battle','sea_voyage','sea_slip')),*(f'forge/{n}' for n in ('plan.cpp','build.cpp','clay.cpp','own.cpp','paint.mm','share.mm','stage.mm','bench.mm'))];parts=[Path(n).stem for n in units]
jobs=[*shader('ocean'),*shader('duel','-DDUEL_DAMAGE=1'),*slim('ocean_own','ocean'),*slim('duel_own','duel','-DDUEL_DAMAGE=1'),      # 后两份：海上有玩家捏的船时才用（forge/own.metal.inc）
      *(j for n in units for j in part(n))]
running=[sp.Popen(j[0],cwd=root) for j in jobs]
if any([r.wait() for r in running]):raise SystemExit('航行联编失败')
for _,then,_ in jobs:
    if then:sp.run(then,cwd=root,check=True)
for *_,(new,made) in jobs:new.replace(made)
objects=[*(own/f'{n}.o' for n in parts),own/'instruments.o',Path('bin/melee.o'),Path('bin/melee_scene.o'),Path('kernel/host/town.o')]     # 最后一块是规则内核，towns/host/build.sh 收的
if not (out/'world').exists() or (out/'world').stat().st_mtime_ns<max((root/o).stat().st_mtime_ns for o in objects):
    frames=[x for f in ('Foundation','Metal','AVFAudio','AppKit','MetalKit','QuartzCore','IOSurface','CoreText','ImageIO','MetalPerformanceShaders','AVFoundation','CoreGraphics',
        'Cocoa','Security','UserNotifications','GameController','CoreBluetooth','IOBluetooth','CoreHaptics','IOKit','IOUSBHost','AudioToolbox','CoreAudio','CoreFoundation','VideoToolbox','CoreMedia','CoreVideo','UniformTypeIdentifiers','Network') for x in ('-framework',f)]
    sp.run(['clang++',MAC,*frames,'-lcompression','-lz',*objects,'-o',own/'world.tmp'],cwd=root,check=True);(out/'world.tmp').replace(out/'world')
    (out/'world.d').write_text('world: '+' '.join((out/f'{n}.d').read_text().split(':',1)[1].replace('\\\n','') for n in parts)+'\n')      # 整个程序读过哪些源文件，自检用
# 给玩家开的那个包成应用：系统只认应用，裸程序开不了游戏模式（gamepolicyctl game-mode status 查得到）。里头是同一个文件的硬链接，测试照旧直接跑 bin/world
wrap=out/'海路.app/Contents';inside=wrap/'MacOS/world'
if not inside.exists() or not inside.samefile(out/'world') or not (wrap/'Resources/海路.icns').exists():
    import plistlib,shutil
    shutil.rmtree(wrap.parent,ignore_errors=True);(wrap/'Resources').mkdir(parents=True);inside.parent.mkdir();inside.hardlink_to(out/'world')
    faces=out/'海路.iconset';faces.mkdir(exist_ok=True)
    for z in (16,32,128,256,512):
        for k in (1,2):sp.run(['sips','-z',str(z*k),str(z*k),root/'app/icon/AppIcon.appiconset/icon.png','--out',faces/f'icon_{z}x{z}{"@2x" if k==2 else ""}.png'],check=True,capture_output=True)
    sp.run(['iconutil','-c','icns',faces,'-o',wrap/'Resources/海路.icns'],check=True)
    shutil.rmtree(faces)
    (wrap/'Info.plist').write_bytes(plistlib.dumps(dict(plistlib.loads((root/'app/game.plist').read_bytes()),CFBundleIdentifier='com.作者.hailu.mac',CFBundleName='小航海时代',CFBundleDisplayName='小航海时代',CFBundleExecutable='world',CFBundlePackageType='APPL',CFBundleShortVersionString='0.1',CFBundleVersion='1',NSHighResolutionCapable=True,CFBundleIconFile='海路',LSMinimumSystemVersion=MAC.split('=')[1])))
link(work/'model',root/'model')
