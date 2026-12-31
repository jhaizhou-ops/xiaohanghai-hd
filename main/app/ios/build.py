"""打手机版。用法：build.py sim|phone。出 app/bin/<哪种>/海路.app，只装程序、着色器、常改的素材；大的在资源包里，头一次打开时导入（交接/分包.md）。
现在的素材和冻住那版资源包不一样的，自动装进来盖住它，不用重出资源包。先 ./main-build all 过一遍，素材和表都由那边备齐。"""
import ctypes,os,plistlib,re,shutil,subprocess as sp,sys
from pathlib import Path
import kernel
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from stamp import ID,hooked,stamp
from kernel import MAIN,KINDS,run_all,target
kind=sys.argv[1];out=MAIN/f'app/bin/{kind}';out.mkdir(parents=True,exist_ok=True);SRC=MAIN/'coasts/sailing/source';BUILD=MAIN/'coasts/sailing/build';into=target(kind);sim=kind=='sim'
def fresh(made,note):
    if not made.exists() or not note.exists():return False
    t=made.stat().st_mtime;names=re.findall(r'(?:[^\s\\]|\\ )+',note.read_text().replace('\\\n',' ').split(':',1)[1]);return all((MAIN/n.replace('\\ ',' ')).exists() and (MAIN/n.replace('\\ ',' ')).stat().st_mtime<=t for n in names)
# ---------- 程序 ----------
hooked()
code,flags=kernel.build(kind)
near=[x for p in (SRC,MAIN,MAIN/'ui/logbook',BUILD) for x in ('-iquote',os.path.relpath(p,MAIN))];early=(['-include','app/ios/sim.h'] if sim else [])
cpp=['clang++',*into,*early,'-std=c++17','-O3','-fno-c++-static-destructors','-fobjc-arc',*kernel.QUIET,'-Wframe-larger-than=409600','-Werror=frame-larger-than'];objs=[];jobs=[]
# 上一行末尾：iPhone 主线程栈只有 1 MB，单个函数要是占到 400 KB 就编不过。2026-12-24 战局长到 680 KB，手机一开战就停，电脑栈 8 MB 看不出来
def obj(name,cmd,src):
    o=out/f'{name}.o';n=out/f'{name}.d';objs.append(o)
    if not fresh(o,n):jobs.append((src,[*cmd,'-MMD','-MF',str(n),'-c',src,'-o',str(o)]))
for n in ('sea_make','sea_step','sea_draw','sea_shapes','sea_slip','sea_battle','sea_voyage'):obj(n,[*cpp,'-DVOYAGE97=1',*near],f'{n}.mm')
for n in ('plan.cpp','build.cpp','clay.cpp','own.cpp','paint.mm','share.mm','stage.mm','bench.mm'):obj('forge_'+n.split('.')[0],[*cpp,'-DVOYAGE97=1',*near],f'forge/{n}')      # 玩家捏的船
for n in ('melee','bout','foley','spell','show','spar','board','ear','brawl','street','scene'):obj('melee_'+n,[*cpp,'-iquote','melee'],f'melee/{n}.mm')
obj('main',[*cpp,*near],'app/ios/main.mm');c=['clang',*into,*early,'-O2','-fobjc-arc',*kernel.QUIET];obj('view',c,'app/ios/view.m')
obj('instruments',[*c,'-fvisibility=hidden','-I','ui/logbook','-I',os.path.relpath(SRC,MAIN),'-iquote','.'],'coasts/sailing/source/instruments.m')
print('画面',len(objs),'个文件，要编',len(jobs));run_all(jobs,MAIN)
app=out/'海路.app';game=app/'game';shutil.rmtree(app,ignore_errors=True)
app.mkdir();game.mkdir()
frames=[x for f in ('Foundation UIKit Metal MetalKit AVFAudio AVFoundation QuartzCore IOSurface CoreText ImageIO PhotosUI MetalPerformanceShaders CoreGraphics Security UserNotifications GameController CoreHaptics AudioToolbox CoreFoundation VideoToolbox CoreMedia CoreVideo UniformTypeIdentifiers CoreMotion CoreBluetooth Accelerate').split() for x in ('-framework',f)]
who=[]
if sim and os.environ.get('SIGN_AS'):e=out/'sign_as.plist';e.write_bytes(plistlib.dumps({'application-identifier':os.environ['SIGN_AS']}));who=['-Wl,-sectcreate,__TEXT,__entitlements,'+str(e)]      # 只给模拟器试：装成签名编号是别的（ABCDE12345.com.other），见 carryOdd
sp.run(['clang++',*into,*objs,*code,*flags,*frames,*who,'-lcompression','-lz','-o',app/'voyage'],check=True)
# ---------- 着色器 ----------
M=['xcrun','-sdk',KINDS[kind][0]];least=f'-m{"ios-simulator" if sim else "iphoneos"}-version-min=17.0';lib=out/'metal';lib.mkdir(exist_ok=True);jobs=[]
def shade(name,src,*more):
    made=lib/f'{name}.metallib';note=lib/f'{name}.d';air=lib/f'{name}.air'
    if not fresh(made,note):jobs.append((name,['sh','-c','"$@"','sh',*M,'metal',least,'-O3','-w',*(['-DSIM_GPU=1'] if sim else []),*more,'-MMD','-MF',str(note),'-c',src,'-o',str(air)]))
    return made,air
def slim(name,which,*more):                                # 捏船那两份、给 A12 的两份，见 forge/trim.py
    made=lib/f'{name}.metallib';note=lib/f'{name}.d';air=lib/f'{name}.air';src=lib/f'{name}.metal'
    if not (fresh(made,note) and made.stat().st_mtime>(MAIN/'forge/trim.py').stat().st_mtime):sp.run([sys.executable,'-B','forge/trim.py',src,note,which,*M,'metal',least,*(['-DSIM_GPU=1'] if sim else []),'-DVOYAGE97=1','-DPHONE_SEA=1','-DFORGE_SHIP=1',*more,*near],cwd=MAIN,check=True);jobs.append((name,[*M,'metal',least,'-O3','-w','-c',str(src),'-o',str(air)]))
    return made,air
L=[shade('ocean','ocean.metal','-DVOYAGE97=1','-DPHONE_SEA=1',*near),shade('duel','ocean.metal','-DVOYAGE97=1','-DPHONE_SEA=1','-DDUEL_DAMAGE=1',*near),slim('ocean_own','ocean'),slim('duel_own','duel','-DDUEL_DAMAGE=1'),slim('ocean_a12','ocean','-DPLAIN_SUM=1'),slim('duel_a12','duel','-DDUEL_DAMAGE=1','-DPLAIN_SUM=1'),shade('melee','melee/melee.metal')];todo={j[0] for j in jobs};run_all(jobs,MAIN)
for m,a in L:
    if m.stem in todo:sp.run([*M,'metallib',a,'-o',m],check=True)
town=lib/'town';sp.run(['zsh',MAIN/'towns/host/shaders.sh'],env=dict(os.environ,SDK=KINDS[kind][0],MIN=least,OUT=str(town)),check=True)
# ---------- 素材 ----------
sys.path.insert(0,str(MAIN/'pack'));import box,res
root=game/'main';clone=ctypes.CDLL(None,use_errno=True).clonefile
def put(src,dst):
    dst.parent.mkdir(parents=True,exist_ok=True);src=src.resolve()
    if clone(os.fsencode(src),os.fsencode(dst),0):shutil.copy2(src,dst)
files,need,told=res.split(work=out)
for n,p in files.items():put(p,game/n)
(game/'res.txt').write_text(need);skins='coasts/sailing/assets/skins.pack';box.shave(MAIN/skins,out/'skins.pack');put(out/'skins.pack',root/skins)      # 屋瓦墙地的料：手机用 512 那一级，盖住资源包里全的
for n in ('ocean','duel','ocean_own','duel_own','ocean_a12','duel_a12'):shutil.copy2(lib/f'{n}.metallib',(root/'coasts/sailing/build/bin').mkdir(parents=True,exist_ok=True) or root/f'coasts/sailing/build/bin/{n}.metallib')
(root/'bin').mkdir(exist_ok=True);shutil.copy2(lib/'melee.metallib',root/'bin/melee.metallib');shutil.copytree(town,root/'towns/assets/shaders',dirs_exist_ok=True)
# ---------- 图标 ----------
# 一张 1024 的原图，各尺寸由系统工具出。手机、平板各存一份无损的，共 5.3 MB，换压法也小不了
icon=MAIN/'app/icon/AppIcon.appiconset/icon.png';assert icon.exists(),'缺图标原图，在工作区根目录跑 zsh 交接/工具/备料.sh'
part=out/'icon.plist';said=sp.run(['xcrun','actool',MAIN/'app/icon','--compile',app,'--platform',KINDS[kind][0],'--minimum-deployment-target','17.0','--target-device','iphone','--target-device','ipad','--app-icon','AppIcon','--output-partial-info-plist',part],capture_output=True,text=True)
assert (app/'Assets.car').exists() and part.exists(),said.stdout+said.stderr
# 名字写英文，桌面上显示的中文放在各语言的 InfoPlist.strings 里。自签工具拿这两项去苹果那边登记，会先滤掉中文，全中文滤完是空的，Sideloadly 报缺 appIdName（2026-12-26 玩家碰到的）
# 没列到的语言归 CFBundleDevelopmentRegion，也是中文名
for l in ('zh-Hans','zh-Hant','en','ja'):(app/f'{l}.lproj').mkdir(exist_ok=True);(app/f'{l}.lproj/InfoPlist.strings').write_bytes(plistlib.dumps(dict(CFBundleName='小航海时代',CFBundleDisplayName='小航海时代'),fmt=plistlib.FMT_BINARY))
plist=dict(CFBundleIdentifier=ID,CFBundleExecutable='voyage',CFBundleName='XiaoHangHai',CFBundleDisplayName='XiaoHangHai',CFBundleDevelopmentRegion='zh-Hans',CFBundlePackageType='APPL',CFBundleVersion=stamp()[0],CFBundleShortVersionString='0.1',HailuVersion=stamp()[1],MinimumOSVersion='17.0',UIDeviceFamily=[1,2],LSRequiresIPhoneOS=True,
    UILaunchScreen={'UIColorName':'Night'},UIRequiresFullScreen=True,UIStatusBarHidden=True,UISupportedInterfaceOrientations=['UIInterfaceOrientationLandscapeLeft','UIInterfaceOrientationLandscapeRight'],UIApplicationSceneManifest=dict(UIApplicationSupportsMultipleScenes=False,UISceneConfigurations={}),
    NSPhotoLibraryAddUsageDescription='把你造的船存进相册。',
    CFBundleSupportedPlatforms=['iPhoneSimulator' if sim else 'iPhoneOS'],CADisableMinimumFrameDurationOnPhone=True,
    # 名字、后缀改过的也收得进来，所以什么文件都列上，排在别人后面；是不是，看了内容再说
    # 资源包、存档备份认成我们的文件：在“文件”里点它、隔空投送，都交给本应用；本应用的夹子在“文件”和访达里看得见，往里放也行
    UTExportedTypeDeclarations=[dict(UTTypeIdentifier=ID+'.res',UTTypeDescription='小航海时代资源包',UTTypeConformsTo=['public.data'],UTTypeTagSpecification={'public.filename-extension':['hailu']}),dict(UTTypeIdentifier=ID+'.save',UTTypeDescription='小航海时代存档备份',UTTypeConformsTo=['public.data'],UTTypeTagSpecification={'public.filename-extension':['hlsave']})],
    CFBundleDocumentTypes=[dict(CFBundleTypeName='小航海时代资源包',CFBundleTypeRole='Viewer',LSHandlerRank='Owner',LSItemContentTypes=[ID+'.res']),dict(CFBundleTypeName='小航海时代存档备份',CFBundleTypeRole='Viewer',LSHandlerRank='Owner',LSItemContentTypes=[ID+'.save']),dict(CFBundleTypeName='资源包或存档备份',CFBundleTypeRole='Viewer',LSHandlerRank='Alternate',LSItemContentTypes=['public.zip-archive','public.data'])],LSSupportsOpeningDocumentsInPlace=True,UIFileSharingEnabled=True,**plistlib.loads((MAIN/'app/game.plist').read_bytes()),**plistlib.loads(part.read_bytes()))
(app/'Info.plist').write_bytes(plistlib.dumps(plist));size=lambda d:sum(p.stat().st_size for p in d.rglob('*') if p.is_file())/1e6;print('出好了',app,f'{size(app):.0f} MB：程序 {(app/"voyage").stat().st_size/1e6:.0f}，素材和着色器 {size(game):.0f}');print(told)
