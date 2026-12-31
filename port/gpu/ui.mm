// 窗口、图层那几类的空壳：海面出帧用不到，留着能编能链。真要开窗口时在这里接
#include "ui.h"
#ifndef PORT_GAME
@implementation CALayer @synthesize bounds,cornerRadius,borderWidth,backgroundColor,borderColor,position,opacity;+(instancetype)layer{return [self new];}-(CALayer*)superlayer{return nil;}-(void)addSublayer:(CALayer*)l{}@end
@implementation CATransaction +(void)begin{}+(void)commit{}+(void)setDisableActions:(BOOL)b{}@end
#endif
// 崩的时候报出在哪：程序里的偏移，对着 llvm-symbolizer 查
#ifdef _WIN32                                              // 安卓的崩溃报告在 port/android/crash.cpp
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <signal.h>
#include <stdlib.h>
#include <process.h>
extern "C" void (*w_ended)(void);
extern "C" LONG WINAPI hailu_fell(EXCEPTION_POINTERS*);extern "C" void hailu_note(const wchar_t*);      // gate.c：日志建好以前崩的，它来说人话
static LONG WINAPI fell(EXCEPTION_POINTERS *e){hailu_fell(e);const auto r=e->ExceptionRecord;const char *b=(const char*)GetModuleHandleW(0);fprintf(stderr,"[崩] %08lx 在 +%llx",(unsigned long)r->ExceptionCode,(unsigned long long)((const char*)r->ExceptionAddress-b));if(r->NumberParameters>1)fprintf(stderr," %s %llx",r->ExceptionInformation[0]?"写":"读",(unsigned long long)r->ExceptionInformation[1]);
 CONTEXT c=*e->ContextRecord;for(int i=0;i<24&&c.Rip;i++){DWORD64 at;auto f=RtlLookupFunctionEntry(c.Rip,&at,0);{HMODULE m=0;char n[260]="?";GetModuleHandleExA(6,(const char*)c.Rip,&m);if(m)GetModuleFileNameA(m,n,260);const char *z=strrchr(n,92);fprintf(stderr," %s+%llx",z?z+1:n,(unsigned long long)(c.Rip-(DWORD64)m));}if(!f){c.Rip=*(DWORD64*)c.Rsp;c.Rsp+=8;continue;}void *h;DWORD64 fr;RtlVirtualUnwind(UNW_FLAG_NHANDLER,at,c.Rip,f,&c,&h,&fr,0);}fputc('\n',stderr);fflush(stderr);if(w_ended)w_ended();return EXCEPTION_CONTINUE_SEARCH;}
// 自己叫停的（abort、断言）也报一声从哪儿叫的，不然日志里只剩一个退出码
static void quit_(int){void *t[24];const int n=RtlCaptureStackBackTrace(1,24,t,0);const char *b=(const char*)GetModuleHandleW(0);fprintf(stderr,"[崩] 自己叫停");for(int i=0;i<n;i++){const long long d=(const char*)t[i]-b;if(d>0&&d<0x10000000)fprintf(stderr," 小航海时代.exe+%llx",d);}fputc('\n',stderr);fflush(stderr);hailu_note(L"自己叫停");if(w_ended)w_ended();_exit(3);}
__attribute__((constructor)) static void watch(){SetUnhandledExceptionFilter(fell);signal(SIGABRT,quit_);}
#endif
