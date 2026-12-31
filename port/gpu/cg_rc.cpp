// 引用计数的四个入口。单放一个不开 ARC 的文件：写在 ARC 文件里，编译器会把手写的 retain、autorelease 和它自己插的凑成对删掉，图还在用就没了
#include <stdint.h>
extern "C"{
void *objc_retain(void*);void objc_release(void*);void *objc_autorelease(void*);void CFRelease(const void*);
static bool old(const void *x){return !((uintptr_t)x&7)&&*(const uint64_t*)x==0x53744331;}      // port/win/apple.c 自己的字串，不是对象
const void *cg_retain(const void *x){if(x&&!old(x))objc_retain((void*)x);return x;}
void cg_release(const void *x){if(!x)return;if(old(x))CFRelease(x);else objc_release((void*)x);}
const void *cg_autorelease(const void *x){if(x&&!old(x))objc_autorelease((void*)x);return x;}
}
