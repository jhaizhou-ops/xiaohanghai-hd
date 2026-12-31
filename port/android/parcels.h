// 素材在哪读、资源包怎么进来：pack.cpp 认两个包，bring.cpp 导入，bring.inc 是导入那一页
#pragma once
#include <CommonCrypto/CommonDigest.h>
#include <stdint.h>
#include <atomic>
#include <functional>
#include <string>
struct PackNeed{int version=-1;std::string sum;};extern PackNeed pack_need;      // 这版 app 要第几版资源包，那版清单的 SHA-256
int pack_open(const std::string &apk,const std::string &res,const std::string &home,const std::string &cwd);
std::string pack_res(const std::string &dir);bool pack_whole(const char *file);
inline std::string pack_hex(const uint8_t *h){std::string s;char b[3];for(int i=0;i<32;i++){snprintf(b,3,"%02x",h[i]);s+=b;}return s;}
extern std::atomic<bool> bring_ours;      // 没导成，但不怪选来的那份：没空间、没写进去、网盘断了线。下回打开还拿它接着抄；不是这些，就是那份文件自己不行，不再自动试
extern std::atomic<float> bring_done;std::string bring(int from,int64_t size,const std::string &dir);      // 回空字符串是好了，不然是给玩家看的话
std::string bring_loose(const std::function<int(const char*)> &open,const std::string &dir);      // 玩家自己解压开的夹子：照清单一样一样要来，拼回一个包再导。open 按清单上的路径回文件号，没有回 -1

