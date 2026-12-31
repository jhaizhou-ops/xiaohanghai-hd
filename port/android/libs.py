#!/usr/bin/env python3
"""安卓要的几个现成库，从本机源码交叉编成静态库，放 gen/android/lib。libs.py [名字…]。源码和 Windows 版同一份（port/dl），dav1d 在 main/kernel/third_party"""
import os,re,shutil,subprocess as sp,sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from importlib.util import spec_from_file_location as sf,module_from_spec as mf
HERE=Path(__file__).resolve().parent;q=sf('a_core',HERE/'core.py');C=mf(q);q.loader.exec_module(C)
PORT=C.PORT;DL=PORT/'dl';LIB=C.GEN/'lib';AR=str(C.NDK/'llvm-ar');NDKROOT=C.tools.NDKROOT;BARE=f'-ffile-prefix-map={PORT.parent}=.'      # 库里不留本机的路径
def pack(name,J,flags):
    """[(源文件, 额外参数)] → lib<name>.a"""
    a=LIB/f'lib{name}.a';o=LIB/name;o.mkdir(parents=True,exist_ok=True)
    if a.exists() and a.stat().st_mtime>max(Path(__file__).stat().st_mtime,*(s.stat().st_mtime for s,_ in J)):return a
    def go(k):
        s,x=J[k];t=o/f'{k}_{s.name}.o';r=sp.run([C.CXX if s.suffix in('.cc','.cpp','.mm') else C.CC,*C.T,'-O2','-fPIC','-w',BARE,*flags,*x,'-c',str(s),'-o',str(t)],capture_output=True,text=True)
        if r.returncode:sys.exit(f'{name} 没编过 {s.name}\n'+'\n'.join([l for l in r.stderr.splitlines() if 'error' in l][:8]))
        return str(t)
    with ThreadPoolExecutor(12) as p:L=list(p.map(go,range(len(J))))
    a.unlink(missing_ok=True);sp.run([AR,'qcs',str(a),*L],check=True);shutil.rmtree(o);print(f'{a.name} {a.stat().st_size/1e6:.1f} MB');return a
def objc():
    """libobjc2：苹果那套对象系统的开源实现。只有它用自己的 cmake"""
    a=LIB/'libobjc.a';S=DL/'objc/libobjc2-2.3';X=DL/'objc/x/clang64'
    if a.exists() and a.stat().st_mtime>Path(__file__).stat().st_mtime:return a
    # 它对还在栈上的代码块“攥一下”就复制一份到堆上，还不告诉人；苹果的什么都不做。编译器照苹果的规矩来，于是每传一个代码块漏一份，连它带走的东西一起
    was=S;S=LIB/'objc.src';shutil.rmtree(S,ignore_errors=True);shutil.copytree(was,S);q=S/'arc.mm';x=q.read_text();k='\t\treturn Block_copy(obj);';assert x.count(k)==1;x=x.replace(k,'\t\tif (cls == static_cast<void*>(&_NSConcreteStackBlock)) return obj;\n'+k)
    # 放掉代码块时，它照普通对象去看前头那 8 个字节的计数；代码块前头没有这一格，读写到别人的内存去了（值不变），系统的内存检查会报（2026-12-28）。代码块跳过这一步。Windows 的在 port/gpu/objc.py，两处一样
    k="if (objc_test_class_flag(classForObject(obj), objc_class_flag_fast_arc))\n\t{\n\t\t// Don't proceed";assert x.count(k)==1;q.write_text(x.replace(k,k.replace('if (','if (!objc_test_class_flag(classForObject(obj), objc_class_flag_is_block) && ')))
    B=LIB/'objc';shutil.rmtree(B,ignore_errors=True);B.mkdir(parents=True);I=LIB/'tsl';shutil.copytree(X/'include/tsl',I/'tsl',dirs_exist_ok=True);t=f'aarch64-none-linux-android{C.API}'
    sp.run(['cmake','-S',str(S),'-B',str(B),'-G','Ninja',f'-DCMAKE_TOOLCHAIN_FILE={NDKROOT}/build/cmake/android.toolchain.cmake','-DANDROID_ABI=arm64-v8a',f'-DANDROID_PLATFORM=android-{C.API}','-DANDROID_STL=c++_static',f'-DCMAKE_OBJC_COMPILER_TARGET={t}',f'-DCMAKE_OBJCXX_COMPILER_TARGET={t}','-DCMAKE_BUILD_TYPE=Release',*[f'-DCMAKE_{k}_FLAGS="{BARE}"' for k in('C','CXX','OBJC','OBJCXX','ASM')],'-DBUILD_STATIC_LIBOBJC=ON','-DEMBEDDED_BLOCKS_RUNTIME=ON','-DOLDABI_COMPAT=OFF','-DTESTS=OFF','-DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=BOTH',f'-Dtsl-robin-map_DIR={X}/share/cmake/tsl-robin-map','-DCMAKE_POSITION_INDEPENDENT_CODE=ON'],check=True,stdout=sp.DEVNULL)
    r=sp.run(['ninja','-C',str(B)],capture_output=True,text=True,env={**os.environ,'CPLUS_INCLUDE_PATH':str(I)})
    if r.returncode:sys.exit(r.stdout[-3000:])
    shutil.copy(B/'libobjc.a',a);sp.run([AR,'q',str(a),str(next(B.rglob('arc.mm.o')))],check=True);sp.run([str(C.NDK/'llvm-strip'),'--strip-unneeded',str(a)],check=True);a.write_bytes(re.sub(re.escape(os.fsencode(PORT.parent))+rb'[^\0]*/([^/\0]+)\0',lambda m:m[1].ljust(len(m[0]),b'\0'),a.read_bytes()));shutil.copytree(S/'objc',LIB/'include/objc',dirs_exist_ok=True);shutil.copy(next(B.rglob('objc-config.h')),LIB/'include/objc');shutil.rmtree(B);shutil.rmtree(I);shutil.rmtree(S);print(f'{a.name} {a.stat().st_size/1e6:.1f} MB');return a
def dav1d():
    """解 AVIF 图片。手写汇编先不带（那份是照苹果的写法配的），只在读图时用一下"""
    D=C.MAIN/'kernel/third_party/dav1d';I=LIB/'dav1d.inc';shutil.rmtree(I,ignore_errors=True);I.mkdir(parents=True);t=(D/'config/config.h').read_text();t=re.sub(r'(?m)^#define (HAVE_ASM|PREFIX) .*$',r'#define \1 0',t);(I/'config.h').write_text(t.replace('#define PREFIX 0','').replace('ARCH_AARCH64 1','ARCH_AARCH64 0'))
    S=[p for p in (D/'src').glob('*.c') if not p.name.endswith('_tmpl.c')]+[p for p in (D/'config/tmpl').glob('*.c')];return pack('dav1d',[(p,[]) for p in S],['-I',str(I),'-I',str(D),'-I',str(D/'include'),'-I',str(D/'config'),'-fvisibility=hidden','-D_GNU_SOURCE'])
def harfbuzz():return pack('harfbuzz',[(DL/'cg/harfbuzz-15.2.0/src/harfbuzz.cc',[])],['-std=c++17','-fno-exceptions','-fno-rtti','-DHB_NO_WIN1256','-DHB_NO_PAINT','-DHB_NO_COLOR','-DHB_NO_VAR','-DHB_NO_MATH'])
def avif():
    A=DL/'cg/libavif-1.4.2';N='alpha avif codec_dav1d colr colrconvert diag exif gainmap io mem obu properties rawdata read reformat reformat_libsharpyuv reformat_libyuv sampletransform scale stream utils write'.split()      # 名单照 port/gpu/cg.py
    return pack('avif',[(A/f'src/{n}.c',[]) for n in N]+[(A/f'third_party/libyuv/source/{n}.c',[]) for n in('planar_functions','row_common','scale','scale_any','scale_common')],['-DAVIF_CODEC_DAV1D=1','-I',str(A/'include'),'-I',str(A/'src'),'-I',str(A/'third_party/libyuv/include'),'-I',str(C.MAIN/'kernel/third_party/dav1d/include')])
def skia():
    """画板用的 Skia（SkiaSharp 编好的那份，要 linux-bionic-arm64＝安卓）。和 Windows 同一版的在 dl/cg/skia/android/，没有就先用本机 NuGet 缓存里的旧一版顶着：少“路径搭建”九个函数，用老写法接上。
    旧的这份按 4K 页对齐，开发够用，16K 页的新手机装不上，发布前要换"""
    O=LIB/'skia';O.mkdir(parents=True,exist_ok=True);so=O/'libSkiaSharp.so';new=DL/'cg/skia/android/libSkiaSharp.so'
    if new.exists():shutil.copy(new,so);return [so]
    if not C.tools.MAC and so.exists():return [so,*bridge(O)]      # 库随编译用零件带来，接头现编
    old=Path.home()/'.nuget/packages/skiasharp.nativeassets.linux/3.119.4/runtimes/linux-bionic-arm64/native/libSkiaSharp.so';assert old.exists(),'没有安卓版的 Skia'
    b=old.read_bytes();n=b'libSkiaSharp.so.119.0.0\0';assert b.count(n)==1;so.write_bytes(b.replace(n,b'libSkiaSharp.so'.ljust(len(n),b'\0')))        # 安卓只认以 .so 结尾的库名
    return [so,*bridge(O)]
def bridge(O):
    """老 Skia 少的那几个函数"""
    ways=''.join(f'void sk_path_{f}(P*{",float"*k});void sk_pathbuilder_{f}(P *b{"".join(f",float a{i}" for i in range(k))}){{sk_path_{f}(b{"".join(f",a{i}" for i in range(k))});}}\n' for f,k in(('move_to',2),('line_to',2),('quad_to',4),('cubic_to',6),('close',0),('delete',0)))      # 搭建器就是老的路径本身：旧版描边转轮廓（get_fill_path）收的也是它
    f=C.write(O/'builder.c','typedef struct sk_path_t P;P *sk_path_new(void);P *sk_path_clone(const P*);void sk_path_reset(P*);void sk_path_set_filltype(P*,int);\nP *sk_pathbuilder_new(void){return sk_path_new();}\nP *sk_pathbuilder_detach_path(P *b){P *p=sk_path_clone(b);sk_path_reset(b);return p;}\nvoid sk_pathbuilder_set_filltype(P *b,int t){sk_path_set_filltype(b,t);}\n'+ways)
    f.write_text(f.read_text()+'typedef struct{void *cs;int w,h,ct,at;}Info;void *__real_sk_canvas_new_from_raster(const Info*,void*,unsigned long,const void*);\n'
        'void *__wrap_sk_canvas_new_from_raster(const Info *i,void *p,unsigned long row,const void *q){Info n=*i;if(n.ct==14)n.ct=13;return __real_sk_canvas_new_from_raster(&n,p,row,q);}\n'
        'void *__real_sk_pixmap_new_with_params(const Info*,const void*,unsigned long);void *__wrap_sk_pixmap_new_with_params(const Info *i,const void *p,unsigned long row){Info n=*i;if(n.ct==14)n.ct=13;return __real_sk_pixmap_new_with_params(&n,p,row);}\n')      # 灰度在新版头文件里是 14 号，这份旧库里是 13 号
    o=O/'builder.o';sp.run([C.CC,*C.T,'-fPIC','-c',str(f),'-o',str(o)],check=True);return [str(o),*[f'-Wl,--wrap=sk_{n}' for n in('canvas_new_from_raster','pixmap_new_with_params')]]
def ffmpeg():
    """读 mp4、解声音和视频。同一版源码，同一组解码器，只换机器；动态库，许可证 LGPL 要求能替换"""
    O=LIB/'ff'
    if (O/'lib/libavcodec.so').exists():return
    import tempfile
    T=Path(tempfile.mkdtemp(prefix='ff'));(T/'bin').symlink_to(C.NDK);sp.run(['tar','xf',str(next((DL/'av/src').glob('ffmpeg-*.tar.xz'))),'-C',str(T)],check=True);S=next(T.glob('ffmpeg-*'));cc=f'{T}/bin/aarch64-linux-android{C.API}-clang'      # 它的脚本认不了带空格的路径
    go=lambda c:sp.run(['sh','-c',c],cwd=S,check=True,stdout=sp.DEVNULL)
    go(f"./configure --prefix={T}/out --enable-cross-compile --target-os=android --arch=aarch64 --cc={cc} --cxx={cc}++ --ar={T}/bin/llvm-ar --nm={T}/bin/llvm-nm --ranlib={T}/bin/llvm-ranlib --strip={T}/bin/llvm-strip --pkg-config=false --enable-shared --disable-static --disable-programs --disable-doc --disable-autodetect --disable-everything --disable-avdevice --disable-avfilter --disable-swscale --disable-swresample --disable-network --disable-debug --enable-pthreads --enable-decoder=hevc,aac,mjpeg,pcm_s16le,pcm_s24le,pcm_f32le --enable-encoder=mjpeg --enable-demuxer=mov,wav --enable-protocol=file --extra-ldflags='-Wl,-z,max-page-size=16384'")
    go('make -j12 && make install');shutil.rmtree(O,ignore_errors=True);O.mkdir(parents=True);shutil.copytree(T/'out/include',O/'include');(O/'lib').mkdir();[shutil.copy(p,O/'lib') for p in (T/'out/lib').glob('*.so')];shutil.rmtree(T);print('ffmpeg',*[f'{p.name} {p.stat().st_size/1e6:.1f}MB' for p in (O/'lib').iterdir()])
def main(which):
    F={'objc':objc,'ffmpeg':ffmpeg,'dav1d':dav1d,'harfbuzz':harfbuzz,'avif':avif}
    for n in which or F:F[n]()
if __name__=='__main__':main(sys.argv[1:])
