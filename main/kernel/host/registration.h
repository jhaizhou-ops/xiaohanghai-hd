// 登记表：各文件把自己接管的名字放进可执行文件的同一段，开机时当数组走一遍。各条要紧挨着，所以对齐写死成这个类型自己的
#pragma once
#include <mach-o/getsect.h>
#define DM_REGISTER(sect, type, name, ...) static const type name __attribute__((used, section("__DATA," sect), aligned(_Alignof(type)))) = __VA_ARGS__
extern const struct mach_header_64 __dso_handle;             // 链接器放在每个可执行文件、动态库开头的记号，getsectiondata 要它
#define DM_HOST_IMAGE (&__dso_handle)
