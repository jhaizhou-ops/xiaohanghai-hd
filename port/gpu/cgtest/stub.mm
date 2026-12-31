// 对图程序不带窗口那份（kit.mm），补上 Foundation 要的那一个；再加一个崩了报位置的
#include "fnd.h"
#define Rect Rect_
#include <windows.h>
void kit_onThread(id t,void(^b)(void),bool wait){b();}
static LONG WINAPI fell(EXCEPTION_POINTERS *e){const uintptr_t b=(uintptr_t)GetModuleHandle(NULL);printf("[崩] %lx 碰 %llx\n",e->ExceptionRecord->ExceptionCode,(unsigned long long)e->ExceptionRecord->ExceptionInformation[1]);CONTEXT c=*e->ContextRecord;for(int i=0;i<24&&c.Rip;i++){HMODULE m=0;char n[260]="";GetModuleHandleExA(6,(LPCSTR)c.Rip,&m);GetModuleFileNameA(m,n,260);const char *s=strrchr(n,'\\');printf("  %s+0x%llx\n",s?s+1:"?",(unsigned long long)(c.Rip-(uintptr_t)m));DWORD64 base;auto f=RtlLookupFunctionEntry(c.Rip,&base,0);if(!f){c.Rip=*(DWORD64*)c.Rsp;c.Rsp+=8;continue;}void *h;DWORD64 g;RtlVirtualUnwind(0,base,c.Rip,f,&c,&h,&g,0);}fflush(stdout);TerminateProcess(GetCurrentProcess(),3);return 1;}
__attribute__((constructor)) static void watch(){SetUnhandledExceptionFilter(fell);SetConsoleOutputCP(65001);}
