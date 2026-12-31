# 小航海时代 2+4 HD

《大航海时代 IV》的高清重制。规则照原版：原程序的机器码在后台当规则内核跑，存档格式一个字节都没动。海面、船、港城、街道、单挑、群战、页面全是重新做的，原版的贴图不再上屏。

代码以 MIT 许可公开，见 [LICENSE](LICENSE) 和 [NOTICE](NOTICE)。**原版的程序、图文、音乐不在这里**，也不在许可范围内；所以只拿这份代码，编不出能玩的游戏，见“缺哪几样”。

这是爱好者做的，和光荣特库摩没有关系，也没有得到它的授权。喜欢这个游戏，请买正版。

> **2026-12-31 晚：代码在更新。** 有十几个文件里还夹着原版的台词和数据，先拿掉了，清理好以后和最后一版代码一起放回来。这会儿下载的不全，编不通。

## 目录

| 在哪 | 是什么 |
|---|---|
| `main/` | 游戏本身。`*.mm`、`*.inc`、`*.metal` 是海面和海战；`towns/` 城镇；`melee/` 单挑和群战；`play/` 赌场、酒馆、大本营这些玩法；`ui/logbook/` 页面，以及和原版规则对接的地方（`bridge.c`、`hooks.h`） |
| `main/coasts/sailing/` | 世界航行：海岸、港城、航线。Mac 版的程序也在这里编 |
| `main/kernel/` | 宿主层：让原版程序在别的系统上直接跑。`host/` 系统接口、线程、存档；`gfx/` 图形接口 |
| `main/app/` | 各平台共用的外壳逻辑；`ios/` 是 iPhone 版的打包 |
| `main/pack/` | 把素材压成随包的样子，`manifest.py` 是手机包的素材单子 |
| `main/model/` | 船模脚本和船型数据 |
| `main/qa/` | 只留了编译会调用的几个脚本，和 34 条船的登记 |
| `port/android/` | 安卓版：编译、打包、外壳 |
| `port/gpu/` | 让照苹果接口写的画面，在 Vulkan 上原样能编能跑；安卓和 Windows 共用 |
| `port/win/`、`port/xlate/`、`port/rt/` | Windows 电脑版：把原版的 ARM 机器码翻成 C |

注释里提到的 `交接/…`、`界面/…`、`qa/…` 多是制作过程的记录，没有放进来，不影响编译。

## 缺哪几样

下面四样里有原版游戏的程序和数据，**不在这里，也不提供**，请不要来要：

| 文件 | 里头是什么 |
|---|---|
| 编译用零件 | 装好挂钩的原版代码、对账用的标准答案、整批原版台词（`main/talk119.inc`、`main/roster105.h`） |
| 从原版数据里取出来的表 | 海流和风：`main/coasts/sailing/source/` 的 `seaflow.inc`、`tradewind.inc`；各型船的帆、桅和数值：`main/model/` 的 `sails34.h`、`stockrig.h`、`hd41.json`；港口的名字和坐标：`main/coasts/reference/atlas/` 的 `game.csv`、`ports.js`；货物和各港特产：`main/towns/ports/atlas/` 的 `products.json`、`survey.json` |
| 资源包 `.hailu` | 原版数据，和重做的图、声音、船模 |
| `苹果/` 夹子 | 编 Mac、iPhone 版要的原始网格和原版数据 |

从自己买的那份游戏里导入原版部分的工具，眼下还没有。下面几节的编译步骤是照四样齐全写的，留着给读代码的人看清整条流程。`port/铺资源.py` 是把它们铺到原位的脚本。

## 编 Mac 版

要 Apple 芯片的 Mac、Xcode 27（Metal 工具链要另下：`xcodebuild -downloadComponent MetalToolchain`）、Python 3.15。头一次先备好 Python：

```bash
python3 -m venv .venv
```

```bash
.venv/bin/pip install numpy scipy pillow fonttools capstone
```

编，从零约三四分钟，最后几行都是 PASS 就对了：

```bash
./main/main-build all
```

开：

```bash
./main/启航.command
```

不带参数，没有存档就先到标题；带港名直接到那座港外，如 `./main/启航.command 里斯本`。存档在 `main/save/`。

## 编 iPhone 版

先编过一遍 Mac 版（素材和表由那边备齐），再：

```bash
.venv/bin/python -B main/app/ios/build.py phone
```

出在 `main/app/bin/phone/海路.app`。模拟器版把 `phone` 换成 `sim`。

装到手机要自己的签名证书和一份含这台手机的描述文件，描述文件放在 Xcode 的老地方。包名是 `com.hailu.game`，要改就改 `build.py` 和 `install.py` 里的那一处。

```bash
SIGN_CERT=证书的SHA-1 .venv/bin/python -B main/app/ios/install.py 手机的UDID
```

## 编安卓版

Windows、Mac、Linux 都行，不用 Gradle。要：

- Python 3.12 以上，装好 `pillow`
- JDK 21，设好 `JAVA_HOME`
- 安卓 SDK：`platforms/android-36`、`build-tools/36.1.0`、`platform-tools`、NDK `29.0.14206865`。不在默认位置就设 `ANDROID_HOME`

```bash
python3 -B port/android/apk.py 包
```

出在 `port/gen/android/小航海时代.apk`，装上：

```bash
adb install -r port/gen/android/小航海时代.apk
```

头一次打开会请你选资源包：先把 `.hailu` 传到手机的“下载”里，在那一页上选它。导入以后手机上只占一份，往后更新只换 apk。开发时嫌麻烦，可以直接送进去：

```bash
python3 -B port/android/apk.py 资源 小航海时代-资源包-几.hailu
```

手机要 ARM64、安卓 13 以上、Vulkan 1.3。骁龙 888 这一代玩不了。

着色器是在 Mac 上转好、放在零件里的。改了 `.metal` 或它引用的文件，要回 Mac 上转，脚本会提醒。

## 鸿蒙版

这份代码里没有。想先看看一台鸿蒙手机的显卡够不够用，可以跑 [port/显卡检查](port/显卡检查/说明.md)。

## Windows 电脑版

代码在 `port/`，入口是 `port/gpu/game.py`。它另要一批第三方库，不在这份零件里。
