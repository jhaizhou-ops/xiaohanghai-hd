// 替人兜着：叫别人的库，它自己崩了不带走我们。单独一个文件，要开 -fms-extensions 才认 __try
#include <windows.h>
__attribute__((noinline)) static void callOut(void(*f)(void*),void *x){f(x);__asm__ volatile("");}      // 单独一个函数：编译器只认“叫出去的函数”里出的事
unsigned long w_guarded(void(*f)(void*),void *x){__try{callOut(f,x);return 0;}__except(EXCEPTION_EXECUTE_HANDLER){return GetExceptionCode();}}
