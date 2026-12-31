#!/usr/bin/env python3
"""海面加一条船编成 Windows 程序。源码就是 main/ 里那份，经 long → long long 的副本（同 port/win/over.py），苹果接口换成 port/gpu/inc 的替身。win.py 编 ｜ win.py 跑 <参数…>"""
import json,os,re,subprocess as sp,sys
from concurrent.futures import ThreadPoolExecutor
from importlib.util import spec_from_file_location as sf,module_from_spec as mf
from pathlib import Path
HERE=Path(__file__).resolve().parent;PORT=HERE.parent;ROOT=PORT.parent;MAIN=ROOT/'main';O=PORT/'gen/gpu/w';D=PORT/'gen/gpu/over';O.mkdir(parents=True,exist_ok=True)
def load(n,p):q=sf(n,p);m=mf(q);q.loader.exec_module(m);return m
BIN=next((PORT/'dl/mingw').glob('llvm-mingw-*'))/'bin';CXX=str(BIN/'x86_64-w64-mingw32-clang++');OB=PORT/'dl/objc/x/clang64';AS=PORT/'dl/astc/astc-encoder-5.1.0/Source';LZ=PORT/'dl/lzfse/lzfse-lzfse-1.0/src'
# v3：带 FMA，乘加一次舍入，和苹果芯片一样算；不然仗里的土随机数越走越不同。要 2013 年以后的处理器
F=['-march=x86-64-v3','-D_WIN32_WINNT=0x0A00','-DPORT_GPU=1','-D_FILE_OFFSET_BITS=64','-D_USE_MATH_DEFINES','-O2','-w','-fno-strict-aliasing','-ffp-contract=on','-mno-ms-bitfields','-ferror-limit=0','-I',str(HERE/'inc'),'-I',str(PORT/'win'),'-isystem',str(PORT/'win/inc'),'-isystem',str(OB/'include'),'-include',str(PORT/'win/unix.h')]
OBJC=['-fobjc-runtime=gnustep-2.0','-fobjc-arc','-fblocks','-fno-c++-static-destructors','-std=c++20']
import functools
@functools.lru_cache(1)
def over_(d):
    OV=load('winover',PORT/'win/over.py');T=OV.text;R=[];S=set()
    for g in('*.h','*.inc','*.mm','app/*.h','app/*.inc','pack/*.h','play/**/*.h','play/**/*.inc','figure/*.h','figure/*.inc','melee/*.h','melee/*.mm','melee/*.inc','model/*.h','model/*.inc','coasts/sailing/source/*.h','coasts/sailing/source/*.hpp','coasts/sailing/source/*.inc','ui/logbook/*.h'):S|=set(MAIN.glob(g))
    for p in sorted(S):
        if p.stat().st_size>3e6:continue
        t=p.read_text(errors='surrogateescape');u=OV.game(p.name,T(t))
        if u==t:continue
        o=D/p.relative_to(MAIN)
        if not o.exists() or o.read_text(errors='surrogateescape')!=u:o.parent.mkdir(parents=True,exist_ok=True);o.write_text(u,errors='surrogateescape')
        R.append({'type':'file','name':str(p),'external-contents':str(o)})
    y=D/'over.yaml';j=json.dumps({'version':0,'case-sensitive':'false','roots':R})
    if not y.exists() or y.read_text()!=j:y.write_text(j)
    return ('-ivfsoverlay',str(y))
def over():return list(over_(str(D)))      # 一趟只改写一次；换了目录（av.py）另算
def build(only=None):
    V=over();J=[('shot',HERE/'shot.mm',[*OBJC,*V,'-I','coasts/sailing/source','-iquote','.','-I','.']),('voyage',HERE/'shot.mm',[*OBJC,*V,'-DVOYAGE97=1','-iquote','coasts/sailing/source','-iquote','.','-iquote','ui/logbook','-iquote','coasts/sailing/build']),('stage',HERE/'stage.mm',[*OBJC,*V,'-DVOYAGE97=1','-iquote','coasts/sailing/source','-iquote','.','-iquote','ui/logbook','-iquote','coasts/sailing/build','-I',str(HERE)]),('window',HERE/'window.cpp',['-std=c++20','-I',str(HERE),'-iquote','.']),('fnd',HERE/'fnd.mm',OBJC),('ui',HERE/'ui.mm',OBJC),('mtl',HERE/'mtl.mm',[*OBJC,'-DVK_NO_PROTOTYPES','-I',str(AS)]),('apple',PORT/'win/apple.c',['-x','c','-DPORT_WIN_POSIX','-DPORT_OBJC','-fblocks']),('posix',PORT/'win/posix.c',['-x','c','-DPORT_WIN_POSIX'])]+[(x[:-2],LZ/x,['-x','c']) for x in('lzfse_decode.c','lzfse_decode_base.c','lzfse_encode.c','lzfse_encode_base.c','lzfse_fse.c','lzvn_decode_base.c','lzvn_encode_base.c')]+[(p.stem,p,['-x','c++','-std=c++14','-DASTCENC_DECOMPRESS_ONLY','-DASTCENC_SSE=41','-DASTCENC_AVX=2','-DASTCENC_POPCNT=1','-DASTCENC_F16C=1']) for p in sorted(AS.glob('astcenc_*.cpp'))]
    fl=[O/'flags.txt'];y=repr(F)+repr(J)      # 编译选项变了也要重编
    if not fl[0].exists() or fl[0].read_text()!=y:fl[0].write_text(y)
    dep=max(p.stat().st_mtime for p in [*(HERE/'inc').rglob('*.h'),*(PORT/'win').rglob('*.h'),*D.rglob('*'),*fl]);J=[j for j in J if (not only or j[0] in only) and j[1].exists()]
    def go(j):
        n,s,a=j;o=O/f'{n}.o'
        if o.exists() and o.stat().st_mtime>max(s.stat().st_mtime,dep):return n,0,''
        r=sp.run([CXX,*F,*a,'-c',str(s),'-o',str(o)],cwd=MAIN,capture_output=True,text=True)
        if r.returncode:o.unlink(missing_ok=True)
        return n,r.returncode,r.stderr
    with ThreadPoolExecutor(8) as p:R=list(p.map(go,J))
    bad=[r for r in R if r[1]]
    for n,_,e in bad:
        L=[l for l in e.splitlines() if 'error:' in l];print(f'== {n} {len(L)} 处');print('\n'.join('  '+re.sub(r'^.*/(main|port)/','',l)[:230] for l in L[:int(os.environ.get('N',40))]))
    if bad or only:return not bad
    M=('shot','voyage','stage')
    for who in M:                                               # 单船、航行整幕、开窗口开船各一个程序
     e=O/f'{who}.exe';r=sp.run([CXX,*[str(O/f'{j[0]}.o') for j in J if j[0]==who or j[0] not in M],str(OB.parents[1]/'b/libobjc.a'),'-lpthread','-lsynchronization','-lwinmm','-lgdi32','-luser32','-static','-Wl,--stack,67108864','-o',str(e)],capture_output=True,text=True)
     if r.returncode:print('没链上',who,sorted(set(re.findall(r'undefined symbol: (.*)',r.stderr))) or r.stderr[-1500:]);return False
     print('编好',e,f'{e.stat().st_size/1e6:.1f} MB')
    return True
FAR='uw4-gpu';HOST=load('machine',PORT/'machine.py').name('WINHOST');SSH=['-o','BatchMode=yes','-o','LogLevel=ERROR']
def ps(t,timeout=300,queue=False):
    import base64
    t='$ProgressPreference="SilentlyContinue";[Console]::OutputEncoding=[Text.Encoding]::UTF8;Set-Location $env:USERPROFILE\\'+FAR+';'+t;c=['ssh',*SSH,HOST,'powershell -NoProfile -EncodedCommand '+base64.b64encode(t.encode('utf-16le')).decode()]
    if queue:c=[sys.executable,'-B',str(MAIN/'gpuq.py'),'low','海面移植','--',*c]      # 5090 是出图机的卡，排队用；核显不用排
    r=sp.run(c,stdout=sp.PIPE,stderr=sp.DEVNULL,timeout=timeout);return r.returncode,r.stdout.decode(errors='replace')
def push(all_=False):
    """程序、着色器、素材送到真机的 uw4-gpu。没变的不送"""
    L={'shot.exe':O/'shot.exe','libSPIRV-Tools.dll':OB/'bin/libSPIRV-Tools.dll','libSPIRV-Tools-opt.dll':OB/'bin/libSPIRV-Tools-opt.dll',**{n:O/n for n in('libc++.dll','cxxw.dll','libunwind.dll','libwinpthread-1.dll') if (O/n).exists()},'VkLayer_khronos_validation.dll':OB/'bin/VkLayer_khronos_validation.dll','VkLayer_khronos_validation.json':OB/'bin/VkLayer_khronos_validation.json'}
    for f in 'ao0.pack ao1.pack ao2.pack ao3.pack ao4.pack craft.pack hullOpen.pack smallOpen.pack lookouts.pack lookoutsEast.pack lookoutsJP.pack watch.pack watchEast.pack watchJP.pack marco.r8 rig.json'.split():L['model/'+f]=MAIN/'model'/f
    for p in (PORT/'gen/gpu/ocean').iterdir():
        if p.suffix in('.spv','.json','.bin'):L['bin/ocean.vk/'+p.name]=p
    if (O.parent/'files.txt').exists() and (O/'voyage.exe').exists():      # 航行整幕：目录照 main/ 摆，放在 w/ 底下
        L['voyage.exe']=O/'voyage.exe';L['stage.exe']=O/'stage.exe';sail=MAIN/'coasts/sailing'
        for f in (O.parent/'files.txt').read_text().split('\n'):
            if f and (sail/f).is_file():L['w/'+os.path.normpath('coasts/sailing/'+f)]=sail/f
        if all_:                                                # 开窗口给人玩：开到哪儿、遇上什么船说不准，整套都送
            for p in [*(sail/'assets').rglob('*'),*(sail/'shore').rglob('*.pack'),*(MAIN/'model').glob('*.pack'),*(MAIN/'model/naval34').glob('*.pack'),*(MAIN/'play/landmark').glob('*.pack')]:
                if p.is_file():L['w/'+os.path.normpath(str(p.relative_to(MAIN)))]=p
        for lib,d in(('ocean','航行'),('duel','海战')):
            for p in (PORT/'gen/gpu/all'/(d+('护栏' if os.environ.get('GUARD') else ''))).glob('*'):
                if p.suffix in('.spv','.json','.bin'):L[f'w/coasts/sailing/bin/{lib}.vk/{p.name}']=p
    M=PORT/'dl/mesa/x64'
    if (M/'vulkan_lvp.dll').exists():L['vulkan_lvp.dll']=M/'vulkan_lvp.dll';L['lvp.json']=M/'lvp_icd.x86_64.json'
    import hashlib,tarfile
    k={n:hashlib.md5(p.read_bytes()).hexdigest() for n,p in L.items()};note=O/'sent.json';was=json.loads(note.read_text()) if note.exists() else {}
    if ps('Test-Path shot.exe',60)[1].strip()!='True':was={}
    new=[n for n in L if was.get(n)!=k[n]]
    if new:
        t=O/'send.tgz'
        with tarfile.open(t,'w:gz',compresslevel=1) as z:
            for n in new:z.add(L[n],n)
        sp.run(['ssh',*SSH,HOST,f'if not exist {FAR} mkdir {FAR}'],check=True);sp.run(['scp','-q',*SSH,str(t),f'{HOST}:{FAR}/'],check=True);ps('tar xzf send.tgz;del send.tgz');t.unlink();note.write_text(json.dumps(k));print('送了',len(new),'个')
def run(args,env={},queue=False,timeout=200,sail=False):
    push();e=';'.join(f'$env:{a}="{b}"' for a,b in env.items());up='..\\..\\..\\' if sail else '';args=re.sub(r'(\S+\.raw)',lambda m:up+m[1],args)
    r,o=ps(f'{e};cd {"w/coasts/sailing" if sail else "."};cmd /c "{"start /low /b /wait " if env.get("GPU")=="llvmpipe" else ""}{up}{"voyage" if sail else "shot"}.exe {args} > {up}run.log 2>&1";"退出 $LASTEXITCODE";Get-Content {up}run.log -Encoding UTF8 -Tail {os.environ.get("TAIL",200)}',timeout,queue)
    return o
def play(g,env={},queue=False):
    """在那台电脑的桌面上弹窗口。远程登录进去的程序看不见桌面，所以借计划任务拉起来，拉起就删"""
    push(True);e=''.join(f'set "{a}={b}"\r\n' for a,b in {**env,'GPU':g}.items());c=O/'stage.cmd';v=O/'stage.vbs'
    c.write_text(f'@echo off\r\nchcp 65001>nul\r\n{e}cd /d %~dp0w\\coasts\\sailing\r\n..\\..\\..\\stage.exe > ..\\..\\..\\stage.log 2>&1\r\n>>..\\..\\..\\stage.log echo 退出 %errorlevel%\r\n',newline='')
    v.write_text('CreateObject("WScript.Shell").Run Chr(34) & Replace(WScript.ScriptFullName,".vbs",".cmd") & Chr(34),0,True\r\n',newline='');sp.run(['scp','-q',*SSH,str(c),str(v),f'{HOST}:{FAR}/'],check=True)
    wait='while(Get-Process stage -EA 0){Start-Sleep 1};' if queue else ''
    return ps('del stage.log -EA 0;$v="$pwd\\stage.vbs";schtasks /create /tn uw4stage /tr "wscript.exe $v" /sc once /st 23:59 /it /f 2>&1|Out-Null;schtasks /run /tn uw4stage|Out-Null;Start-Sleep 3;schtasks /delete /tn uw4stage /f|Out-Null;'+wait+'"在跑 "+@(Get-Process stage -EA 0).Count;Get-Content stage.log -Encoding UTF8 -Tail 30',3000,queue)[1]
def reel(to,w=1280):
    """把 REC=reel.nv12 录的那段取回来压成 mp4；声音没有"""
    p=O/'reel.nv12';get('w/coasts/sailing/reel.nv12',p);sp.run(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','nv12','-s',f'{w}x720','-r','30','-i',str(p),'-c:v','libx264','-crf','19','-preset','medium','-pix_fmt','yuv420p','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-movflags','+faststart',str(to)],check=True);p.unlink();ps('del w/coasts/sailing/reel.nv12');return to
def get(n,to):sp.run(['scp','-q',*SSH,'-r',f'{HOST}:{FAR}/{n}',str(to)],check=True)
if __name__=='__main__':
    if sys.argv[1]=='编':sys.exit(not build(set(sys.argv[2:]) or None))
    if sys.argv[1]=='开船':                                          # 开船 [Intel|NVIDIA]；SCENE='SHIP_CODE=14|DRIVE=…' 带场面，竖线隔开。5090 要排队，占到关窗口为止
        g=sys.argv[2] if len(sys.argv)>2 else 'Intel';print(play(g,dict(x.split('=',1) for x in os.environ.get('SCENE','').split('|') if x),g=='NVIDIA'))
    if sys.argv[1]=='看':print(ps('"在跑 "+@(Get-Process stage -EA 0).Count;Get-Content stage.log -Encoding UTF8 -Tail 90',60)[1])
    if sys.argv[1] in('跑','航行'):                                  # 跑 [显卡名] 参数…；环境变量原样带过去
        a=sys.argv[2:];g=a.pop(0) if a[0] in('Intel','NVIDIA','llvmpipe') else 'Intel';E={k:v for k,v in os.environ.items() if k in('SHIP_CODE','SEA','WIND','YAW','SHOT','PROBE','VKCHECK','GPU_COST','GRID','NO_MSAA','THROTTLE','LACK','NO_FIRST','WALLS','TRACE','WARM','DIRTY','TALLY','SLOW','CRUMB','GUARD_TEST')};E['GPU']=g;sail=sys.argv[1]=='航行'
        if sail:E|={'WORLD_TEST':'1'}|dict(x.split('=',1) for x in os.environ.get('SCENE','').split())
        if g=='llvmpipe':E|={'VK_ICD_FILENAMES':'$env:USERPROFILE\\'+FAR+'\\lvp.json','LP_NUM_THREADS':'8'}      # 处理器模拟的显卡：慢，但错了也弄不崩真显卡。没把握的先在这上头跑
        if 'VKCHECK' in E:E['VK_LAYER_PATH']='$env:USERPROFILE\\'+FAR
        print(run(' '.join(a),E,queue=g=="NVIDIA",timeout=3000 if g=="NVIDIA" else 200,sail=sail))
