"""编安卓版用的工具在哪。Mac、Windows、Linux 都行：安卓 SDK 按 ANDROID_HOME 或各系统的老地方找，Java 按 JAVA_HOME 或 PATH。
想换一套编译器（别家的 clang、鸿蒙的 SDK），设 CLANG_DIR 指它的 bin，CLANG_ARGS 给多出来的参数，用 | 隔开。"""
import os,shutil,subprocess as sp,sys
from pathlib import Path
if sys.platform=='win32' and not sys.flags.utf8_mode:sys.exit(sp.run([sys.executable,'-X','utf8',*sys.argv]).returncode)      # 源码和路径都有中文，Windows 默认的编码读不了
MAC=sys.platform=='darwin';X='.exe' if sys.platform=='win32' else ''
SDK=Path(os.environ.get('ANDROID_HOME') or os.environ.get('ANDROID_SDK_ROOT') or (Path.home()/'Library/Android/sdk' if MAC else Path(os.environ['LOCALAPPDATA'])/'Android/Sdk' if X else Path.home()/'Android/Sdk'))
NDKROOT=SDK/'ndk/29.0.14206865';NDK=Path(os.environ.get('CLANG_DIR') or NDKROOT/'toolchains/llvm/prebuilt'/('darwin-x86_64' if MAC else 'windows-x86_64' if X else 'linux-x86_64')/'bin')
CC=str(NDK/f'clang{X}');CXX=str(NDK/f'clang++{X}');MORE=[a for a in os.environ.get('CLANG_ARGS','').split('|') if a]
BT=SDK/'build-tools/36.1.0';JAR=SDK/'platforms/android-36/android.jar';ADB=str(SDK/f'platform-tools/adb{X}')
def java(n):
    """java、javac、keytool"""
    H=[Path(os.environ['JAVA_HOME'])/'bin'] if os.environ.get('JAVA_HOME') else []
    if MAC:H.append(Path('/opt/homebrew/opt/openjdk@21/bin'))
    for h in H:
        if (h/f'{n}{X}').exists():return str(h/f'{n}{X}')
    p=shutil.which(n);return p or sys.exit(f'没找到 {n}：装 JDK 21，设好 JAVA_HOME')
def key():
    """安卓开发人人都有的那把测试签名，没有就造一把"""
    k=Path.home()/'.android/debug.keystore'
    if not k.exists():k.parent.mkdir(exist_ok=True);sp.run([java('keytool'),'-genkeypair','-keystore',str(k),'-storepass','android','-keypass','android','-alias','androiddebugkey','-keyalg','RSA','-keysize','2048','-validity','10000','-dname','CN=Android Debug,O=Android,C=US'],check=True,capture_output=True)
    return k
def slash(p):return Path(p).as_posix()                       # 给编译器读的文件里，路径一律正斜杠：反斜杠在那里头是转义
