// sdk 开机时连各个系统服务的那几步。主机上每步各开一条会话，这里没有那些服务，答一声就回来；
// 各服务后头的接口谁用到谁在自己的文件里接。
#include "hle.h"
#define NOTHING(name, why, fn) HLE_FORCE(name, why, void, fn, void) {}
NOTHING("nndiagStartup", "日志服务；日志由 hle_sdk16.c 直接写出来", init_diag)
NOTHING("_ZN2nn2oe10InitializeEv", "运行环境服务；要查的几样在 hle_oe.c", init_oe)
NOTHING("_ZN2nn3aoc10InitializeEv", "追加内容服务；在 hle_misc.c", init_aoc)
NOTHING("_ZN2nn2fs24InitializeForApplicationEv", "文件服务；在 hle_fs.c", init_fs)
NOTHING("_ZN2nn4pctl10InitializeEv", "家长控制；没有", init_pctl)
NOTHING("_ZN2nn4diag34InitializeApplicationAbortObserverEv", "把出错报给系统；这里由 crash.c 写日志", init_abort)
