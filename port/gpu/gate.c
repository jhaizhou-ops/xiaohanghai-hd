// 程序的真入口，比 main、比各处的初始化都早。三件事（2026-12-30 内测 某位玩家：双击弹 0xc0000005，一行日志也没有）：
// 一、先往 存档夹\起动.txt 记一行，往后每过一关记一笔。日志是 main 里才建的，在它以前崩了，只有这儿看得出走到哪
// 二、处理器够不够格。整个游戏按 x86-64-v3 编，连 main 以前的初始化都用得到 AVX2，老处理器上一开就停、什么也不说（2026-12-28 内测 某位玩家，E3-1230 v2）
// 三、程序文件从头核一遍（打包时算好写在文件头里，game.py 的 sealed）。坏了一段的，有的照样起得来，走到坏的那段才崩
// 文件坏在系统加载要用的那几处，Windows 自己就弹 0xc0000005，一行也跑不到这儿，只能请玩家重新解压：见 结论.md“双击打不开”
// 这一份单独按最老的 x86-64 编（game.py 的 gate），不许挪进别的文件，不许用运行库：它们还没起来
// 走查：CPU_OLD=1 装作处理器太老；GATE_CRASH=1 一进门就崩，2 进了 main 再崩（start.mm）；GATE_QUIET=1 不弹框，字记在 起动.txt 里
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cpuid.h>
void WinMainCRTStartup(void);
static wchar_t home_[600],text_[2400];static volatile LONG done_;
static int has(const wchar_t *n){wchar_t t[4];return GetEnvironmentVariableW(n,t,4)!=0;}
void hailu_note(const wchar_t *s){                           // 记一行，写完就关：后头随时可能没了
    static wchar_t w[2600];static char u[7800];SYSTEMTIME t;GetLocalTime(&t);if(!home_[0])return;
    int n=wsprintfW(w,L"%04d-%02d-%02d %02d:%02d:%02d 〔%lu〕",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,GetCurrentProcessId());
    while(*s&&n<2590){w[n++]=*s=='\n'?L'／':*s;s++;}w[n++]=L'\r';w[n++]=L'\n';
    const int k=WideCharToMultiByte(CP_UTF8,0,w,n,u,sizeof u,0,0);HANDLE f=CreateFileW(home_,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,0,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    if(f!=INVALID_HANDLE_VALUE){DWORD d;WriteFile(f,u,k,&d,0);CloseHandle(f);}
}
static void put(wchar_t *to,int cap,const wchar_t *s){int n=lstrlenW(to);while(*s&&n<cap-1)to[n++]=*s++;to[n]=0;}
static void say(const wchar_t *s){text_[0]=0;put(text_,2300,L"弹框：");put(text_,2300,s);hailu_note(text_);if(!has(L"GATE_QUIET"))MessageBoxW(0,s,L"小航海时代",MB_OK|MB_ICONWARNING|MB_SETFOREGROUND);}
static int fits(void){
    if(has(L"CPU_OLD"))return 0;
    unsigned a,b,c,d,lo,hi;if(!__get_cpuid(1,&a,&b,&c,&d))return 0;
    const unsigned one=1u<<12|1u<<22|1u<<27|1u<<28|1u<<29;if((c&one)!=one)return 0;      // FMA、MOVBE、系统管着 AVX、AVX、F16C
    __asm__ volatile(".byte 0x0f,0x01,0xd0":"=a"(lo),"=d"(hi):"c"(0));if((lo&6)!=6)return 0;      // xgetbv：系统真存着那几个宽寄存器
    if(!__get_cpuid_count(7,0,&a,&b,&c,&d))return 0;const unsigned two=1u<<3|1u<<5|1u<<8;if((b&two)!=two)return 0;      // BMI1、AVX2、BMI2
    return __get_cpuid(0x80000001,&a,&b,&c,&d)&&c>>5&1;                                        // LZCNT
}
static void opened(const wchar_t *exe){                      // 头一行：谁、多大、什么机器
    static wchar_t w[2200];wchar_t p[600];DWORD n=GetEnvironmentVariableW(L"GAME_HOME",p,480);
    if(!n||n>=480){n=GetEnvironmentVariableW(L"LOCALAPPDATA",p,440);if(!n||n>=440)return;put(p,600,L"\\小航海时代");}
    CreateDirectoryW(p,0);put(p,600,L"\\起动.txt");WIN32_FILE_ATTRIBUTE_DATA a;if(GetFileAttributesExW(p,GetFileExInfoStandard,&a)&&a.nFileSizeLow>200000)DeleteFileW(p);      // 不让它一直长
    put(home_,600,p);unsigned b[13];for(int i=0;i<13;i++)b[i]=0;unsigned m,x,y,z;if(__get_cpuid(0x80000000,&m,&x,&y,&z)&&m>=0x80000004)for(int i=0;i<3;i++)__get_cpuid(0x80000002+i,b+4*i,b+4*i+1,b+4*i+2,b+4*i+3);
    wchar_t cpu[60];int k=0;for(const char *s=(const char*)b;*s&&k<48;s++)cpu[k++]=(unsigned char)*s;cpu[k]=0;
    const DWORD *u=(const DWORD*)0x7ffe0000;const unsigned big=GetFileAttributesExW(exe,GetFileExInfoStandard,&a)?a.nFileSizeLow:0;      // 系统版本从共享页上读：问函数的话，兼容模式会说假话
    wsprintfW(w,L"进门，程序 %u 字节，Windows %u.%u.%u，处理器 %s，",big,u[0x26c/4],u[0x270/4],u[0x260/4]&0xffff,cpu);put(w,2200,exe);hailu_note(w);
}
// 文件头里的校验和，算法是 Windows 自己那一套（两个字节两个字节加，进位绕回来，再加文件长）。没写的（自己编着玩的）不核
static int intact(const wchar_t *exe){
    HANDLE f=CreateFileW(exe,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,0,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,0);if(f==INVALID_HANDLE_VALUE)return 1;const DWORD n=GetFileSize(f,0);int ok=1;
    HANDLE m=CreateFileMappingW(f,0,PAGE_READONLY,0,0,0);const unsigned char *b=m?MapViewOfFile(m,FILE_MAP_READ,0,0,0):0;
    if(b&&n>0x400){const DWORD pe=*(const DWORD*)(b+0x3c);if(pe<0x300){const DWORD at=pe+24+64,want=*(const DWORD*)(b+at);if(want){unsigned long long s=0;const unsigned short *w=(const unsigned short*)b;for(DWORD i=0;i<n/2;i++)if(i!=at/2&&i!=at/2+1)s+=w[i];if(n&1)s+=b[n-1];while(s>>16)s=(s&0xffff)+(s>>16);ok=(DWORD)s+n==want;}}}
    if(b)UnmapViewOfFile(b);if(m)CloseHandle(m);CloseHandle(f);return ok;
}
LONG WINAPI hailu_fell(EXCEPTION_POINTERS *e){            // ui.mm 在初始化时会换上自己那个，它头一句也先问这儿
    if(done_)return EXCEPTION_CONTINUE_SEARCH;done_=1;       // 日志建好以后归 main 那套管
    static wchar_t mod[600],w[1400];HMODULE h=0;void *at=e->ExceptionRecord->ExceptionAddress;mod[0]=0;if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)at,&h)&&h)GetModuleFileNameW(h,mod,599);
    wsprintfW(w,L"崩了 0x%08x，在 %s +0x%x",(unsigned)e->ExceptionRecord->ExceptionCode,mod[0]?mod:L"不知道哪儿",(unsigned)((char*)at-(char*)h));hailu_note(w);
    wchar_t win[300];const UINT l=GetWindowsDirectoryW(win,299);wchar_t was=mod[l];mod[l]=0;const int theirs=h&&h!=GetModuleHandleW(0)&&lstrcmpiW(mod,win);mod[l]=was;const wchar_t *name=mod;for(const wchar_t *s=mod;*s;s++)if(*s==L'\\')name=s+1;
    w[0]=0;put(w,1400,L"小航海时代没能打开。\n\n");
    if(theirs){put(w,1400,L"出错的是别的软件带进来的文件：");put(w,1400,name);put(w,1400,L"\n请先把那个软件退掉，再打开游戏。常见的是杀毒、录屏、加速、改键这几类。\n\n还打不开，");}
    else put(w,1400,L"请先这样试：\n1. 重新解压：右键点压缩包，选“全部解压缩”，解到一个新的文件夹，再打开。\n2. 退掉杀毒、录屏、加速这类软件，再打开。\n\n还打不开，");
    put(w,1400,L"请把下面这个文件发给我们：\n");put(w,1400,home_);say(w);ExitProcess(5);
}
void hailu_in(void){hailu_note(L"日志建好");done_=1;}       // main 里日志一建好就叫
void hailuGate(void){
    static wchar_t exe[1200];GetModuleFileNameW(0,exe,1199);opened(exe);SetUnhandledExceptionFilter(hailu_fell);
    if(!fits()){say(L"这台电脑的处理器太老，玩不了：要 2013 年以后、支持 AVX2 的。");ExitProcess(3);}
    if(!intact(exe)){say(L"游戏的程序文件坏了，打不开。\n\n多半是压缩包没有下全，或者解压的时候出了错。\n请重新下载压缩包，右键点它，选“全部解压缩”，解到一个新的文件夹，再打开。\n\n如果还是这样，请看看是不是杀毒软件动过它。");ExitProcess(4);}
    if(has(L"GATE_CRASH")){wchar_t t[4];GetEnvironmentVariableW(L"GATE_CRASH",t,4);if(t[0]==L'1')*(volatile int*)0=1;}
    WinMainCRTStartup();
}
