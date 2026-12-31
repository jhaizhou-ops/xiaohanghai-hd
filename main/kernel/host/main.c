// 开机：装好原版的两个模块（main、sdk），照主机上的次序把 sdk 叫起来，再进游戏的主函数。front.m 在自己的线程上叫 dm_main
#include "dm.h"
#include "front.h"
#include <sys/resource.h>
void hid_keys_init(void);void stubs_report(void);void crash_install(void);
void crash_set_dump_hook(void (*fn)(void));void svc_thread_dump(void);void dm_term_install(void);void logbook_install(void);
struct dm_flags g_flag;                                      // 调试开关，平常全关
uint64_t g_t0_ns;                                            // 开机时刻，日志里的时间从这里算
static void *entry(const char *name){void *p=guest_sym(name);if(!p)die("missing symbol %s",name);return p;}
static void step(const char *name){LOG(">>> %s",name);((void (*)(void))entry(name))();}
static void guest_main(void){
    static char *args[]={"game",NULL};
    guest_thread_init();guest_gate_stack();                 // 原版代码就在这条线程自己的栈上跑，系统调用另有一块栈
    const uint32_t self=svc_thread_main_init();              // 主线程的句柄，sdk 存着它管线程
    step("_init_libc0");
    LOG(">>> nnosInitialize");((void (*)(uint64_t,uint64_t))entry("nnosInitialize"))(self,0);
    step("_init_libc1");                                     // 初始化 C 库的几把锁，漏了它头一次打字就自己锁死自己
    step("nninitInitializeSdkModule");
    ((void (*)(int))entry("_ZN2nn2os11SetHostArgcEi"))(1);((void (*)(char **))entry("_ZN2nn2os11SetHostArgvEPPc"))(args);
    step("nninitStartup");step("_init_libc2");
    logbook_install();                                       // 挂钩要的指针在各模块的全局构造之前就得填好
    run_module_inits();
    step("nnMain");LOG("nnMain returned");
}
int dm_main(int argc,char **argv){
    if(argc<2)die("usage: <folder of the rewritten modules>");
    g_t0_ns=now_ns();
    g_flag.thr=!!getenv("DM_THR");g_flag.svc=!!getenv("DM_SVC");g_flag.fs=!!getenv("DM_FS");g_flag.dbg=!!getenv("DM_DBG");g_flag.imports=!!getenv("DM_IMPORTS");g_flag.bootprof=!!getenv("DM_BOOTPROF");
    struct rlimit r;if(!getrlimit(RLIMIT_NOFILE,&r)&&r.rlim_cur<4096){r.rlim_cur=r.rlim_max<4096?r.rlim_max:4096;setrlimit(RLIMIT_NOFILE,&r);}      // 系统默认只给 256 个
    crash_install();dm_term_install();crash_set_dump_hook(svc_thread_dump);
    const char *names[]={"main","sdk"};load_modules(argv[1],names,2);
    hid_keys_init();stubs_report();
    front_run(guest_main);return 0;
}
