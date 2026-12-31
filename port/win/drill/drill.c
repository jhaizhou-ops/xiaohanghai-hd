// 学反外挂钻进来：在游戏里开一条线程，反复弄出自己接得住的小异常。走查用，不进包。改名 xinput1_4.dll 放在程序旁边，游戏找手柄库时自己就装上了，不用往进程里硬塞。用法见 port/gpu/drillwin.py
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <tlhelp32.h>
static volatile LONG caught;static DWORD tid;
static LONG CALLBACK own(EXCEPTION_POINTERS *e){if(GetCurrentThreadId()!=tid||e->ExceptionRecord->ExceptionCode!=EXCEPTION_ACCESS_VIOLATION||e->ExceptionRecord->ExceptionInformation[1]!=0x20)return EXCEPTION_CONTINUE_SEARCH;InterlockedIncrement(&caught);e->ContextRecord->Rip+=2;return EXCEPTION_CONTINUE_EXECUTION;}      // 有的不用 __try，用自己的向量处理
__attribute__((noinline)) static void fault(int k){switch(k){case 0:*(volatile int*)0x10=1;break;case 1:__debugbreak();break;case 2:__asm__ volatile("ud2");break;case 3:__asm__ volatile("cli");break;case 4:{volatile int z=0;z=1/z;}break;case 5:RaiseException(0xE0001234,0,0,0);break;}}      // 单独一个函数：编译器只认“叫出去的函数”里出的事
__attribute__((noinline)) static void one(int k){__try{fault(k);}__except(EXCEPTION_EXECUTE_HANDLER){InterlockedIncrement(&caught);}}
static DWORD WINAPI run(void *p){
    tid=GetCurrentThreadId();AddVectoredExceptionHandler(0,own);char at[MAX_PATH];GetModuleFileNameA((HMODULE)p,at,MAX_PATH);strcat(at,".txt");
    if(getenv("DRILL_DIE")){Sleep(atoi(getenv("DRILL_DIE")));fault(0);}      // 没人接的：到点真崩一下
    if(getenv("DRILL_ROUND"))for(long done=0;;Sleep(1)){          // DRILL_ROUND=1：把别的线程的浮点取整一条条改成往下取，不停地改。系统起线程时会重置取整，所以只能从旁边改现场
        HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);THREADENTRY32 e={sizeof e};for(BOOL k=Thread32First(s,&e);k;k=Thread32Next(s,&e))if(e.th32OwnerProcessID==GetCurrentProcessId()&&e.th32ThreadID!=tid){HANDLE q=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT|THREAD_SET_CONTEXT,0,e.th32ThreadID);if(!q)continue;CONTEXT c;c.ContextFlags=CONTEXT_FLOATING_POINT;
            if(SuspendThread(q)!=~0u){if(GetThreadContext(q,&c)&&!(c.MxCsr&0x6000)){c.MxCsr|=0x2000;c.FltSave.MxCsr=c.MxCsr;if(SetThreadContext(q,&c))done++;}ResumeThread(q);}CloseHandle(q);}
        CloseHandle(s);FILE *f=fopen(at,"w");if(f){fprintf(f,"改了 %ld 回取整",done);fclose(f);}}
    for(int n=0;;n++){for(int k=0;k<6;k++)one(k);__asm__ volatile("movl (%%rcx),%%eax"::"c"((void*)0x20):"eax");if(n%20==0){FILE *f=fopen(at,"w");if(f){fprintf(f,"%d 轮，接住 %ld",n+1,caught);fclose(f);}}Sleep(20);}
}
__declspec(dllexport) HANDLE WINAPI AvSetMmThreadCharacteristicsW(LPCWSTR a,LPDWORD b){return 0;}      // 改名 avrt.dll 就在程序启动时装上（游戏静态引它这一个函数）
BOOL WINAPI DllMain(HINSTANCE h,DWORD why,void *x){if(why==DLL_PROCESS_ATTACH){DisableThreadLibraryCalls(h);CloseHandle(CreateThread(0,0,run,h,0,0));}return TRUE;}
