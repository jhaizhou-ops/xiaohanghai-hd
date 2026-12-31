// 账号：主机上可以有好几位用户，这里只有一位，编号写死。没有昵称、没有联网账号，这个游戏不问。
#include "hle.h"
typedef struct { uint64_t v[2]; } Uid;                      // nn::account::Uid，十六字节，全零是“没有”
typedef struct { uint64_t v[3]; } UserHandle;               // nn::account::UserHandle，二十四字节，里头放什么由系统定
static const Uid ONE = {{1, 0}};
HLE_FORCE("_ZN2nn7account10InitializeEv", "账号服务", void, acc_init, void) {}
HLE_FORCE("_ZN2nn7account22TryOpenPreselectedUserEPNS0_10UserHandleE", "开机时选好的用户：就是这一位", int, acc_open, UserHandle *h) { *h = (UserHandle){{ONE.v[0], ONE.v[1], 0}}; return 1; }
HLE_FORCE("_ZN2nn7account9GetUserIdEPNS0_3UidERKNS0_10UserHandleE", "句柄是哪位用户", Result, acc_uid, Uid *out, const UserHandle *h) { (void)h; *out = ONE; return RES_OK; }
