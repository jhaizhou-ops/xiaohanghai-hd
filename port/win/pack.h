// 素材在哪读（格式和分法见 交接/分包.md）：常改的散放在程序旁边的 game/ 里，大的在一个资源包里，直接在包里读，不解开。
#pragma once
#include <stdint.h>
#ifdef __cplusplus
#include <atomic>
#include <string>
struct PackNeed{int version=-1;std::string sum;};extern PackNeed pack_need;       // 这版程序要第几版资源包，那版清单的 SHA-256；-1 是没写，素材全带在身上
bool pack_app(const std::string &home,const std::string &cwd);                   // home：game/ 在哪；cwd：程序的运行目录。都用斜杠
// 核不过、接不上是为什么。别的失败不许说成“坏了”：网盘软件攥着写句柄，曾经报成坏了，玩家重下了三回（2026-12-27）
enum PackWhy{PACK_OK,PACK_BUSY,PACK_SHUT,PACK_DISK,PACK_CUT,PACK_TORN,PACK_BAD,PACK_MAP};      // 别的程序占着；打不开；读到一半读不出；大小不对，没下完；解开的夹子少东西；内容坏了；这块盘不让映射（网络盘、虚拟盘），能核不能直接用
struct PackSaid{PackWhy why=PACK_OK;std::string file,note;bool piecemeal=false;};       // file：哪一个文件；note：给日志，哪一步、错误号、多大、放在哪种盘上；piecemeal：没映射上，是一段段读着核的
PackSaid pack_check(const std::string &at,std::atomic<float> *done);             // 每个文件的内容都核一遍
bool pack_mount(const std::string &at,PackSaid *said=nullptr);                   // 接上一个资源包，也认解压开的夹子。只核清单和大小，内容要先核过
extern "C"{
#endif
// posix.c、apple.c 里那几样自己写的，先问这里。回 0（或空）是不归它管，照旧
int pack_stat(const char *p,void *st);const void *pack_view(int fd,size_t *n);int pack_ours(const void *p);
const char *pack_route(const char *p,char *o,size_t n);                          // 盘上的 coasts/sailing/bin、model、shore 换成真路径，别的原样回 p
const char *pack_list(const char *dir,int i,int *isdir);                         // 资源包在这个夹子里比盘上多出来的第 i 样
const char *pack_real(const char *p,char *o,size_t n);                           // 解压开的夹子里的，换成真路径；包里的写成素材夹里的名字
#ifdef __cplusplus
}
#endif
