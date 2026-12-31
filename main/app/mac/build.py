"""出能单独拿走的 Mac 版：app/bin/mac/小航海时代.app。程序和着色器用 ./main-build all 编好的那份，大的素材在资源包里，放在应用旁边就认（交接/分包.md）。
只做了本机签名，没有公证：别的 Mac 上头一次打开，系统会拦一下。
build.py 试：素材里有自己做的、还没交进主仓的也打，只给自己看；不写就当是给玩家的，有就停"""
import ctypes,os,plistlib,shutil,subprocess as sp,sys
from pathlib import Path
MAIN=Path(__file__).resolve().parents[2];sys.path.insert(0,str(MAIN/'pack'));import res
sys.path.insert(0,str(MAIN/'app'))
from stamp import ID,hooked,stamp
import leak
hooked();os.environ['HAILU_FORMAL']='0' if sys.argv[1:]==['试'] else '1'
if os.environ['HAILU_FORMAL']=='1' and sp.run([MAIN/'main-build','check'],stdout=sp.DEVNULL).returncode:sys.exit('给玩家的包不打：程序、着色器没照现在的源码编，见上。先跑 ./main-build town、./main-build all')
B=MAIN/'coasts/sailing/build/bin';out=MAIN/'app/bin/mac';app=out/'小航海时代.app';inside=app/'Contents';game=inside/'Resources/game';clone=ctypes.CDLL(None,use_errno=True).clonefile
def put(a,b):
    b.parent.mkdir(parents=True,exist_ok=True);a=a.resolve()
    if clone(os.fsencode(a),os.fsencode(b),0):shutil.copy2(a,b)
shutil.rmtree(app,ignore_errors=True);out.mkdir(parents=True,exist_ok=True);L,need,told=res.split(work=out)
for f in (*(B/n for n in('ocean.metallib','duel.metallib','ocean_own.metallib','duel_own.metallib')),MAIN/'bin/melee.metallib',*(MAIN/'towns/assets/shaders').iterdir(),*(MAIN/'towns/host/baked').glob('*.bin')):      # 最后一样是烤好的原版机器码，iPhone 是嵌在程序里
    assert f.exists(),('先 ./main-build all',f);L['main/'+(f.relative_to(MAIN).as_posix())]=f
for n,p in L.items():put(p,game/n)
(game/'res.txt').write_text(need);put(B/'world',inside/'MacOS/world');put(B/'海路.app/Contents/Resources/海路.icns',inside/'Resources/海路.icns');old=plistlib.loads((B/'海路.app/Contents/Info.plist').read_bytes())
(inside/'Info.plist').write_bytes(plistlib.dumps(dict(old,CFBundleVersion=stamp()[0],CFBundleShortVersionString='0.1',HailuVersion=stamp()[1],CFBundleIdentifier=ID+'.play',CFBundleName='小航海时代',CFBundleDisplayName='小航海时代',
    NSDocumentsFolderUsageDescription='存档备份放在“文稿”里，方便你自己找到、拷走。',NSDownloadsFolderUsageDescription='看看游戏旁边有没有资源包。',NSDesktopFolderUsageDescription='看看游戏旁边有没有资源包。',NSRemovableVolumesUsageDescription='看看游戏旁边有没有资源包。',
    UTExportedTypeDeclarations=[dict(UTTypeIdentifier=ID+'.res',UTTypeDescription='小航海时代资源包',UTTypeConformsTo=['public.data'],UTTypeTagSpecification={'public.filename-extension':['hailu']}),dict(UTTypeIdentifier=ID+'.save',UTTypeDescription='小航海时代存档备份',UTTypeConformsTo=['public.data'],UTTypeTagSpecification={'public.filename-extension':['hlsave']})],
    CFBundleDocumentTypes=[dict(CFBundleTypeName='小航海时代存档备份',CFBundleTypeRole='Viewer',LSHandlerRank='Owner',LSItemContentTypes=[ID+'.save'])]      # 双击备份就开游戏、问要不要恢复（start.inc）
    )))
# 链接时记下的调试信息里有 90 处本机路径（目标文件在哪），不许带出门。函数名不在里头，留着：崩溃记录照样写得出是哪个函数。
# 要查到第几行，用本机留的这份带符号的：atos -o …/world.dSYM/Contents/Resources/DWARF/world -arch arm64 -l 装在哪 地址。两份的编号（UUID）一样才对得上
exe=inside/'MacOS/world'      # Intel 试验版也执行这一段（port/mac/app.py），带符号的从包里这份取
if stamp()[0].isdigit():
    keep=Path(sp.run(['git','-C',MAIN,'rev-parse','--path-format=absolute','--git-common-dir'],check=True,capture_output=True,text=True).stdout.strip()).parent/f'build/符号/{app.stem}-{stamp()[0]}';shutil.rmtree(keep,ignore_errors=True);keep.mkdir(parents=True)
    sp.run(['dsymutil',exe,'-o',keep/'world.dSYM'],check=True,capture_output=True);print('带符号的留在',keep)
sp.run(['strip','-S',exe],check=True,capture_output=True);leak.check(app)
sp.run(['codesign','--force','--sign','-',app],check=True,capture_output=True);sp.run(['codesign','--verify','--strict',app],check=True);size=lambda d:sum(p.stat().st_size for p in d.rglob('*') if p.is_file())/1e6
print('出好了',app,f'{size(app):.0f} MB');print(told)
