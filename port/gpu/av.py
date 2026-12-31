#!/usr/bin/env python3
"""声音和视频替身：取依赖、编、和 Mac 对数。
av.py 取　从 ffmpeg.org、nasm.us 下源码，编出 port/dl/av/ff（三个 dll、导入库、头文件；LGPL 2.1，只带用到的解码器）
av.py 编　av_out、av、av_vid 和三个测试程序
av.py 对音 ｜ 对片 ｜ 真卡　两边各跑一遍逐项比；真卡是开那台 Windows 的声卡送全零，看回调准不准时，再开几条线程乱打。都不出声、不开窗口
别的脚本要编进去：jobs() 给 [(名字, 源文件, 参数)]，LIBS 是链接参数，DLLS 是要跟着程序走的文件"""
import os,shutil,subprocess as sp,sys,tempfile
from pathlib import Path
HERE=Path(__file__).resolve().parent;sys.path[:0]=[str(HERE)]
import win
PORT=win.PORT;MAIN=win.MAIN;AV=PORT/'dl/av';FF=AV/'ff';O=PORT/'gen/gpu/av';FAR='uw4-av'
FFV,NV='8.1.4','3.02'
DLLS=[FF/'bin'/n for n in('avcodec-62.dll','avformat-62.dll','avutil-60.dll')]
LIBS=[str(FF/'lib'/n) for n in('libavformat.dll.a','libavcodec.dll.a','libavutil.dll.a')]+['-lole32','-luuid','-lavrt']
def jobs():I=['-I',str(FF/'include')];return [('av_out',HERE/'av_out.cpp',['-std=c++20','-fblocks']),('av',HERE/'av.mm',[*win.OBJC,*I]),('av_vid',HERE/'av_vid.mm',[*win.OBJC,*I])]
def fetch():
    """路径里有空格和中文，FFmpeg 的脚本认不了，借一个临时目录编"""
    S=AV/'src';S.mkdir(parents=True,exist_ok=True)
    for u in(f'https://ffmpeg.org/releases/ffmpeg-{FFV}.tar.xz',f'https://www.nasm.us/pub/nasm/releasebuilds/{NV}/nasm-{NV}.tar.xz'):
        if not (S/u.split('/')[-1]).exists():sp.run(['curl','-fLO',u],cwd=S,check=True)
    T=Path(tempfile.mkdtemp(prefix='av',dir='/tmp'));(T/'mingw').symlink_to(win.BIN.parent);[sp.run(['tar','xf',str(p),'-C',str(T)],check=True) for p in S.glob('*.tar.xz')]
    go=lambda c,d:sp.run(['sh','-c',c],cwd=d,check=True,stdout=sp.DEVNULL,env={**os.environ,'PATH':f'{T}/nasm-{NV}:{T}/mingw/bin:'+os.environ['PATH']})
    go('./configure -q && make -j12 nasm',T/f'nasm-{NV}');x='x86_64-w64-mingw32-'
    go(f'./configure --prefix={T}/out --enable-cross-compile --target-os=mingw32 --arch=x86_64 --cross-prefix={x} --cc={x}clang --cxx={x}clang++ --pkg-config=false --enable-shared --disable-static --disable-programs --disable-doc --disable-autodetect --disable-everything --disable-avdevice --disable-avfilter --disable-swscale --disable-swresample --disable-network --disable-debug --enable-w32threads --enable-decoder=hevc,aac,mjpeg,pcm_s16le,pcm_s24le,pcm_f32le --enable-encoder=mjpeg --enable-demuxer=mov,wav --enable-protocol=file --extra-ldflags=-static-libgcc && make -j16 && make install',T/f'ffmpeg-{FFV}')
    shutil.rmtree(FF,ignore_errors=True);(FF/'bin').mkdir(parents=True);(FF/'lib').mkdir();[shutil.copy(p,FF/'bin') for p in(T/'out/bin').glob('*.dll')];[shutil.copy(p,FF/'lib') for p in(T/'out/lib').glob('*.dll.a')];shutil.copytree(T/'out/include',FF/'include');shutil.copy(T/f'ffmpeg-{FFV}/COPYING.LGPLv2.1',FF);shutil.rmtree(T);print('编好',*[f'{p.name} {p.stat().st_size/1e6:.1f} MB' for p in DLLS])
def build():
    O.mkdir(parents=True,exist_ok=True);win.O=O;win.D=O/'over';V=win.over();T=win.load('winover',PORT/'win/over.py').text;src=[]
    for f in('melee/ear.mm','melee/foley.mm'):p=O/f.split('/')[-1];t=T((MAIN/f).read_text());p.write_text(t);src.append((p.stem,p,[*win.OBJC,*V,'-iquote',str(MAIN/'melee')]))
    # 眼下 fnd.mm 的 NSString 有七个属性实现写在分类里，编译器替它们在类里各补一个变量，把字面量的 data 顶偏 56 字节，中文字面量一读就崩。测试用的这份先补上 @dynamic；那边改了这里自动不动
    f=O/'fnd.mm';t=(HERE/'fnd.mm').read_text();f.write_text(t if '@dynamic' in t else t.replace('@implementation NSString\n','@implementation NSString\n@dynamic longLongValue,capitalizedString,stringByResolvingSymlinksInPath,stringByExpandingTildeInPath,precomposedStringWithCanonicalMapping,pathComponents,absolutePath;\n',1))
    z=O/'dsp.cpp';t=(HERE/'odds.mm').read_text();a=t.index('// ---------- 信号处理');z.write_text('#include "Accelerate/Accelerate.h"\n#include <complex>\n#include <vector>\n#include <cmath>\n'+(t[a:]+'// ----------').split('\n// ----------')[0])      # 单挑配音要的变换，只摘这一段来测
    C=[x for x in win.OBJC if x!='-std=c++20'];one='-DPORT_WIN_POSIX';AST=win.AS
    J=jobs()+src+[('crest',MAIN/'play/crest/sound.m',[*C,*V]),('sound',HERE/'avtest/sound.mm',[*win.OBJC,*V,'-I',str(MAIN)]),('film',HERE/'avtest/film.mm',[*win.OBJC,*V,'-I',str(MAIN)]),('card',HERE/'avtest/card.cpp',['-std=c++20']),('dsp',z,['-std=c++20']),('stub',HERE/'avtest/stub.mm',[*win.OBJC,'-I',str(HERE)]),('fnd',f,[*win.OBJC,'-I',str(HERE),'-I',str(HERE/'inc')]),('ui',HERE/'ui.mm',win.OBJC),('mtl',HERE/'mtl.mm',[*win.OBJC,'-DVK_NO_PROTOTYPES','-I',str(AST)]),('apple',PORT/'win/apple.c',['-x','c',one,'-DPORT_OBJC','-fblocks']),('posix',PORT/'win/posix.c',['-x','c',one])]
    J+=[(x[:-2],win.LZ/x,['-x','c']) for x in('lzfse_decode.c','lzfse_decode_base.c','lzfse_encode.c','lzfse_encode_base.c','lzfse_fse.c','lzvn_decode_base.c','lzvn_encode_base.c')]+[(p.stem,p,['-x','c++','-std=c++14','-DASTCENC_DECOMPRESS_ONLY','-DASTCENC_SSE=41','-DASTCENC_AVX=2','-DASTCENC_POPCNT=1','-DASTCENC_F16C=1']) for p in sorted(AST.glob('astcenc_*.cpp'))]
    from concurrent.futures import ThreadPoolExecutor
    dep=max(p.stat().st_mtime for p in[*(HERE/'inc').rglob('*.h'),*(PORT/'win').rglob('*.h'),HERE/'av.h',HERE/'fnd_more.inc',Path(__file__)] if p.exists())
    def go(j):
        n,s,a=j;o=O/f'{n}.o'
        if o.exists() and o.stat().st_mtime>s.stat().st_mtime and(n.startswith(('astcenc','lz')) or o.stat().st_mtime>dep):return n,0,''
        r=sp.run([win.CXX if s.suffix!='.m' else win.CXX[:-2],*win.F,*a,'-c',str(s),'-o',str(o)],cwd=MAIN,capture_output=True,text=True);r.returncode and o.unlink(missing_ok=True);return n,r.returncode,r.stderr
    with ThreadPoolExecutor(8) as p:R=list(p.map(go,J))
    for n,e,t in R:
        if e:print('==',n,'\n'+'\n'.join('  '+l[-260:] for l in t.splitlines() if 'error:' in l)[:5000])
    if any(e for _,e,_ in R):return False
    TEST=('sound','film','card');
    for who,skip in(('sound',()),('film',('ear','foley','crest')),('card',('ear','foley','crest'))):
        r=sp.run([win.CXX,*[str(O/f'{j[0]}.o') for j in J if j[0]==who or(j[0] not in TEST and j[0] not in skip)],str(win.OB.parents[1]/'b/libobjc.a'),*LIBS,'-lpthread','-lsynchronization','-lwinmm','-lgdi32','-luser32','-static','-Wl,--stack,67108864','-o',str(O/f'{who}.exe')],capture_output=True,text=True)
        if r.returncode:print('没链上',who,'\n'.join(l for l in r.stderr.splitlines() if 'error' in l));return False
    return True
FW='-framework Metal -framework AVFoundation -framework AudioToolbox -framework VideoToolbox -framework CoreMedia -framework CoreVideo -framework QuartzCore -framework Accelerate -framework AppKit -framework Foundation -lcompression'.split()
def mac(who):
    e=O/f'mac_{who}';S={'sound':['../port/gpu/avtest/sound.mm','melee/ear.mm','melee/foley.mm'],'film':['../port/gpu/avtest/film.mm']}[who];X=[]
    if who=='sound':sp.run(['clang','-fobjc-arc','-O2','-w','-c','play/crest/sound.m','-o',str(O/'mac_crest.o')],cwd=MAIN,check=True);X=[str(O/'mac_crest.o')]
    sp.run(['clang++','-std=c++20','-fobjc-arc','-O2','-w','-I.',*S,*X,*FW,'-o',str(e)],cwd=MAIN,check=True);return str(e)
def far(cmd,t=120):w=win.FAR;win.FAR=FAR;r=win.ps(cmd,t);win.FAR=w;return r[1]
def put(L):
    """要送的 {那边的名字: 本机文件}；没变的不送"""
    import hashlib,json,tarfile
    sp.run(['ssh',*win.SSH,win.HOST,f'if not exist {FAR} mkdir {FAR}'],check=True);n=O/'sent.json';k={a:hashlib.md5(p.read_bytes()).hexdigest() for a,p in L.items()};was=json.loads(n.read_text()) if n.exists() and far('Test-Path avutil-60.dll').strip()=='True' else {}
    new=[a for a in L if was.get(a)!=k[a]]
    if new:
        t=O/'send.tgz'
        with tarfile.open(t,'w:gz',compresslevel=1) as z:[z.add(L[a],a) for a in new]
        sp.run(['scp','-q',*win.SSH,str(t),f'{win.HOST}:{FAR}/'],check=True);far('tar xzf send.tgz;del send.tgz');t.unlink();n.write_text(json.dumps({**was,**k}))
def back(names,to):
    far('tar czf back.tgz '+names);sp.run(['scp','-q',*win.SSH,f'{win.HOST}:{FAR}/back.tgz',str(to)],check=True);sp.run(['tar','xzf','back.tgz'],cwd=to,check=True);(to/'back.tgz').unlink();far('del back.tgz')
BASE={p.name:p for p in DLLS}|{n:win.OB/'bin'/n for n in('libSPIRV-Tools.dll','libSPIRV-Tools-opt.dll')}
SND=['model/battle19.m4a','play/homeport/sound/bell.m4a','play/homeport/sound/work.m4a','melee/spell/sound/manuel0.clean.m4a','melee/spell/sound/lihua1.clean.m4a','figure/art/gain.m4a','figure/art/rite.m4a','play/lantern/art/rain.m4a','figure/art/relic/bamboo.m4a','coasts/sailing/assets/report/horn.wav','play/lantern/art/step.wav','play/crest/art/sounds.pack']
def sound():
    import numpy as np
    a,b=O/'音mac',O/'音win'
    for d in(a,b):shutil.rmtree(d,ignore_errors=True);d.mkdir()
    sp.run([mac('sound'),str(a),str(MAIN)],check=True,env={**os.environ,'SILENT':'1'})
    put(BASE|{'sound.exe':O/'sound.exe'}|{'main/'+f:MAIN/f for f in SND}|{'main/'+str(p.relative_to(MAIN)):p for p in(MAIN/'melee/sfx').glob('*.wav')})
    print(far('rm -r out -EA 0;mkdir out|Out-Null;cmd /c "sound.exe out main > run.log 2>&1";"退出 $LASTEXITCODE";Get-Content run.log -Encoding UTF8 -Tail 40'));back('out',b)
    for p in sorted(a.glob('*.f32')):
        x=np.fromfile(p,'<f4').astype(float);q=b/'out'/p.name
        if not q.exists():print(f'{p.stem:28} 那边没有');continue
        y=np.fromfile(q,'<f4').astype(float)
        if len(x)!=len(y):print(f'{p.stem:28} 长度不同 {len(x)} {len(y)}');n=min(len(x),len(y));x=x[:n];y=y[:n]
        d=np.abs(x-y);r=np.sqrt((x*x).mean());e=np.sqrt((d*d).mean());print(f'{p.stem:24} {len(x):8d} 个样本 最大差 {d.max():.2e} 误差比信号 {20*np.log10(e/r) if e else -999:7.1f} 分贝')
    A,B=(a/'say.txt').read_text().splitlines(),(b/'out/say.txt').read_text().splitlines();print(f'话：{len(A)} 行，不同 {sum(x!=y for x,y in zip(A,B))+abs(len(A)-len(B))} 行')
    for x,y in zip(A,B):
        if x!=y:print('  Mac',x,'\n  Win',y)
FILM=[('mov','play/casino/art/havana/callBluff.mov','v'),('mov','play/casino/art/elmina/talkA.mov','v'),('mov','play/casino/art/osaka/caught.mov','v'),('mov','figure/art/hands.mov','b'),('mov','figure/art/mallet.mov','b'),('pack','melee/fig/huamei.pack','1'),('pack','melee/fig/huamei.pack','2'),('pack','melee/fig/adiken.pack','1'),('pack','melee/fig/sailor.pack','1'),('pack','melee/spell/reel/snow.pack','1'),('pack','melee/spell/reel/rum.pack','1'),('loop','play/casino/art/havana/callBluff.mov','6'),('duo','melee/fig/huamei.pack','melee/fig/adiken.pack')]
def film(gpu='Intel'):
    a,b=O/'片mac',O/'片win'
    for d in(a,b):shutil.rmtree(d,ignore_errors=True);d.mkdir()
    L=[f'{k}={f}={x}' for k,f,x in FILM];r=sp.run([mac('film'),str(a/'list.txt'),str(a),*L],cwd=MAIN,capture_output=True,text=True,env={**os.environ,'STREAM_LOG':'1'});print('Mac',r.stdout,r.stderr[-300:])
    put(BASE|{'film.exe':O/'film.exe'}|{'main/'+f:MAIN/f for _,f,_ in FILM})
    print('Windows',far(f'$env:STREAM_LOG="1";$env:STEP="{os.environ.get('STEP','')}";$env:GPU="{gpu}";rm -r film -EA 0;mkdir film|Out-Null;cd main;cmd /c "..\\film.exe ../film/list.txt ../film {" ".join(L)} > ../run.log 2>&1";"退出 $LASTEXITCODE";Get-Content ../run.log -Encoding UTF8 -Tail 40'));back('film',b);diff()
def diff():
    import numpy as np,re
    a,b=O/'片mac',O/'片win';R=lambda p:{l.split(' ',1)[0]+' '+re.split(r' (?=\d+x\d+:)',l.split(' ',1)[1],maxsplit=1)[0]:re.findall(r'\d+x\d+:\w+',l) for l in p.read_text().splitlines() if ':' in l};A,B=R(a/'list.txt'),R(b/'film/list.txt');W={}
    for k,v in A.items():
        n=k.split(' ')[0];w=W.setdefault(n,[0,0,{}]);w[0]+=1
        if k not in B:w[1]+=1;continue
        for i,(x,y) in enumerate(zip(v,B[k])):w[2][i]=w[2].get(i,0)+(x!=y)
    for n,(c,miss,d) in W.items():print(f'{n:16} {c} 格，那边缺 {miss}，平面不同的格数 {d}')
    odd=[l for f in(a/'list.txt',b/'film/list.txt') for l in f.read_text().splitlines() if '不一样' in l or '没取成' in l or '打不开' in l];print('贴图读回来不对的',len(odd));print('没解全：Mac',sum('没解全' in l for l in(a/'list.txt').read_text().splitlines()),'Win',sum('没解全' in l for l in(b/'film/list.txt').read_text().splitlines()))
    S={}
    for p in sorted(a.glob('*.raw')):
        q=b/'film'/p.name
        if not q.exists():continue
        x,y=(np.fromfile(z,np.uint8).astype(int) for z in(p,q));m=re.match(r'(.*?)(?:-(\d+)-(\d+)-(\d+))?\.(\d+)\.(\d+)\.raw',p.name);k=(m[1],m[4] or '-',m[6]);d=np.abs(x-y);s=S.setdefault(k,[0,0,0,0]);s[0]+=len(d);s[1]+=int((d>0).sum());s[2]=max(s[2],int(d.max()));s[3]+=int(d.sum())
    print('头三格逐字节：');[print(f'  {k[0]:14} 路 {k[1]} 平面 {k[2]}：{s[0]} 字节，不同 {s[1]}，最大差 {s[2]}，平均差 {s[3]/s[0]:.4f}') for k,s in S.items()]
def card():put(BASE|{'card.exe':O/'card.exe','sound.exe':O/'sound.exe'}|{'main/'+f:MAIN/f for f in SND});print(far('$env:SILENT="1";cmd /c "card.exe > run.log 2>&1 & sound.exe main >> run.log 2>&1";"退出 $LASTEXITCODE";Get-Content run.log -Encoding UTF8 -Tail 40'))
if __name__=='__main__':
    k=sys.argv[1] if len(sys.argv)>1 else ''
    if k=='取':fetch()
    elif k=='编':sys.exit(not build())
    elif k in('对音','对片','真卡'):build() or sys.exit(1);{'对音':sound,'对片':lambda:film(*sys.argv[2:]),'真卡':card}[k]()
    elif k=='比片':diff()
    elif k=='收':print(sp.run(['ssh',*win.SSH,win.HOST,f'rmdir /s /q {FAR}'],capture_output=True,text=True).returncode);(O/'sent.json').unlink(missing_ok=True)
    else:print(__doc__)
