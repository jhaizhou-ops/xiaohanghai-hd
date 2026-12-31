// Windows：告诉运行时某个函数怎么收参数。"s" 是 System V 约定；像 "fpi" 这样的是 Windows 约定、浮点（f）和整数（别的字母）混着来
#pragma once
#ifdef __cplusplus
extern "C"
#endif
void port_say_abi(void *f,const char *how);
