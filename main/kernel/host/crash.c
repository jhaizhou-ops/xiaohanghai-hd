// 崩溃现场、卡住不动。
// 崩溃分两段写。头一段只用 write(2)，不碰分配内存、标准输出和任何锁：崩的那条线程可能正攥着它们。后一段把地址换成名字、把各线程在等什么列出来，
// 三秒没写完就直接退。长跑脚本（qa/长跑/soak.py）认 CRASH、退出码 128＋信号，还认 “bt: abort… -[OceanView testTown]”：bt: 后头要紧跟着叫 abort 的那几层，出错那一点另写一行。
#include "dm.h"
#include <dlfcn.h>
#include <mach/mach.h>
#include <signal.h>
#include <stdatomic.h>
#include <sys/ucontext.h>
#include <TargetConditionals.h>
#if TARGET_OS_OSX && !defined(_WIN32)                        // Windows 那边的头文件把自己报成 Mac
#define FILE_OF_ADDRESS
#include <libproc.h>
#include <mach/mach_vm.h>
#include <sys/stat.h>
#endif
int logbook_dozing(void);                                    // 船在海上时内核睡着，本来就不出画（ui/logbook/sealink.m）
#ifdef __x86_64__
#define PC(u) ((uint64_t)(u)->uc_mcontext->__ss.__rip)
#define SP(u) ((uint64_t)(u)->uc_mcontext->__ss.__rsp)
#define FP(u) ((uint64_t)(u)->uc_mcontext->__ss.__rbp)
#else
#define PC(u) ((uint64_t)(u)->uc_mcontext->__ss.__pc)
#define SP(u) ((uint64_t)(u)->uc_mcontext->__ss.__sp)
#define FP(u) ((uint64_t)(u)->uc_mcontext->__ss.__fp)
#endif
// ---------- 头一段用的笔 ----------
typedef struct { char b[400]; int n; } Pen;
static void out(Pen *p) { for (int i = 0; i < p->n;) { const ssize_t k = write(2, p->b + i, (size_t)(p->n - i)); if (k > 0) i += (int)k; else if (errno != EINTR) break; } p->n = 0; }
static void put(Pen *p, const char *s) { for (; *s; s++) { if (p->n == (int)sizeof p->b) out(p); p->b[p->n++] = *s; } }
static void num(Pen *p, uint64_t v, unsigned base) { char t[24]; int i = 23; t[i] = 0; do t[--i] = "0123456789abcdef"[v % base]; while (v /= base); if (base == 16) put(p, "0x"); put(p, t + i); }
static void place(Pen *p, const char *tag, uint64_t a) {     // 原版模块里的写成“模块+偏移”，别处的写原数
    put(p, " "); put(p, tag); const module_t *m = module_of((void *)a); if (m) { put(p, m->name); put(p, "+"); a -= (uint64_t)m->base; } num(p, a, 16);
}
// ---------- 回溯：顺着帧指针往上走。内存经系统读，读不到就停，不会崩在这儿 ----------
static int climb(uint64_t *fp, uint64_t *ret) {
    uint64_t two[2]; vm_size_t got = 0; if (!*fp || *fp & 7 || vm_read_overwrite(mach_task_self(), *fp, sizeof two, (vm_address_t)two, &got) || got != sizeof two) return 0;
    *ret = two[1]; *fp = two[0] != *fp ? two[0] : 0; return two[1] != 0;
}
static void name(uint64_t a) {
    const module_t *m = module_of((void *)a); Dl_info d; if (m) { fprintf(stderr, " %s+%#llx", m->name, (unsigned long long)(a - (uint64_t)m->base)); return; }
    if (!dladdr((void *)a, &d) || !d.dli_fname) { fprintf(stderr, " %#llx", (unsigned long long)a); return; }
    if (d.dli_sname) { fprintf(stderr, " %s+%#llx", d.dli_sname, (unsigned long long)(a - (uint64_t)d.dli_saddr)); return; }
    const char *s = strrchr(d.dli_fname, '/'); fprintf(stderr, " %s+%#llx", s ? s + 1 : d.dli_fname, (unsigned long long)(a - (uint64_t)d.dli_fbase));
}
void dm_backtrace(uint64_t fp) { uint64_t ret; flockfile(stderr); fputs("[dm] bt:", stderr); for (int i = 0; i < 40 && climb(&fp, &ret); i++) name(ret); fputc('\n', stderr); funlockfile(stderr); }
// 出错的地址落在哪份映着的文件里，映的时候多长、眼下多长。文件正映着被别的程序截短，一读就是 SIGBUS，崩的地方却在别人的代码里：
// 2026-12-29 查到，macOS 的着色器磁盘缓存（…/C/com.apple.metal/…/functions*.data）就会这样，同名的程序一起开才碰得上
static void whose(uint64_t at) {
#ifdef FILE_OF_ADDRESS
    char f[PROC_PIDPATHINFO_MAXSIZE] = {0}; if (!at || proc_regionfilename(getpid(), at, f, sizeof f) <= 0 || !*f) return;
    mach_vm_address_t a = at; mach_vm_size_t n = 0; vm_region_basic_info_data_64_t b; mach_msg_type_number_t c = VM_REGION_BASIC_INFO_COUNT_64; mach_port_t o = MACH_PORT_NULL; struct stat s = {0};
    if (mach_vm_region(mach_task_self(), &a, &n, VM_REGION_BASIC_INFO_64, (vm_region_info_t)&b, &c, &o) || a > at) return;
    const int there = !stat(f, &s); const uint64_t need = b.offset + (at - a); fprintf(stderr, "[dm] 崩的地址映着文件 %s，读到第 %llu 字节，文件眼下 %lld 字节%s\n", f, (unsigned long long)need, there ? (long long)s.st_size : -1LL, there && need >= (uint64_t)s.st_size ? "：映着的时候被截短了" : "");
#else
    (void)at;
#endif
}
// ---------- 崩溃 ----------
static void (*threads)(void);                                // 各线程在等什么（hle_svc.c）
void crash_set_dump_hook(void (*fn)(void)) { threads = fn; }
void crash_dump_now(const char *why) { LOG("现场（%s）", why); if (threads) threads(); }
static volatile sig_atomic_t dying;
static void late(int sig) { (void)sig; static const char s[] = "[dm] CRASH 后一段三秒没写完，直接退出\n"; if (write(2, s, sizeof s - 1) < 0) {} _exit(128 + dying); }
static void crashed(int sig, siginfo_t *si, void *context) {
    ucontext_t *u = context; const uint64_t at = (uint64_t)si->si_addr;
    static atomic_flag once = ATOMIC_FLAG_INIT; if (atomic_flag_test_and_set(&once)) for (;;) pause();      // 两条线程一起崩：写头一条的
    Pen p = {.n = 0}; put(&p, "[dm] CRASH sig="); num(&p, (uint64_t)sig, 10); place(&p, "addr=", at); place(&p, "pc=", PC(u)); put(&p, " sp="); num(&p, SP(u), 16); put(&p, "\n");
#ifdef __aarch64__
    place(&p, "lr=", u->uc_mcontext->__ss.__lr); for (int i = 0; i < 29; i++) { put(&p, i % 8 ? " x" : "\n x"); num(&p, (uint64_t)i, 10); put(&p, "="); num(&p, u->uc_mcontext->__ss.__x[i], 16); } put(&p, "\n");
#endif
    put(&p, "[dm] 路上"); uint64_t fp = FP(u), ret; for (int i = 0; i < 40 && climb(&fp, &ret); i++) place(&p, "", ret); put(&p, "\n"); out(&p);
    dying = sig; struct sigaction a = {.sa_handler = late}; sigaction(SIGALRM, &a, NULL); sigset_t s; sigemptyset(&s); sigaddset(&s, SIGALRM); pthread_sigmask(SIG_UNBLOCK, &s, NULL); alarm(3);
    fputs("[dm] 崩在", stderr); name(PC(u)); fputc('\n', stderr); whose(at); dm_backtrace(FP(u)); if (threads) threads(); fflush(stderr); _exit(128 + sig);
}
// 栈冲破了的时候原来的栈不能用，处理函数要另有一块。每条线程各一块，线程走了就还
static pthread_key_t spare;
static void drop(void *p) { const stack_t off = {.ss_flags = SS_DISABLE, .ss_size = 1 << 16}; sigaltstack(&off, NULL); free(p); }
static void sparesUp(void) { if (pthread_key_create(&spare, drop)) die("线程私有的格子不够了"); }
void crash_thread_init(void) {
    static pthread_once_t once = PTHREAD_ONCE_INIT; pthread_once(&once, sparesUp); if (pthread_getspecific(spare)) return;
    const stack_t s = {.ss_sp = malloc(1 << 16), .ss_size = 1 << 16}; if (s.ss_sp && !sigaltstack(&s, NULL)) pthread_setspecific(spare, s.ss_sp); else free(s.ss_sp);
}
// ---------- 卡住 ----------
// 两秒看一眼。连着十秒（DM_STALL_LOG=秒数能改，0 是不看）一张画也没出，就把各线程在等什么记下来：一次卡住只记一回，不退出。
// 三种不算：钟停着（在后台）；船在海上、内核睡着；这条线自己醒晚了两秒以上，那是整个程序叫系统停过，从头数。
// 长跑脚本认 “[RED] freeze:” 这个开头
static _Atomic uint64_t shown;
void crash_watch_frame(void) { atomic_fetch_add_explicit(&shown, 1, memory_order_relaxed); }
static void *watch(void *most) {
    pthread_setname_np("看门"); const uint64_t limit = (uint64_t)(intptr_t)most * 1000000000ull; uint64_t was = 0, since = now_ns(), last = since; int told = 0;
    for (;;) {
        sleep(2); const uint64_t n = atomic_load(&shown), t = now_ns(), late_ = t - last; last = t;
        if (n != was || !n || late_ > 4000000000ull || guest_clock_frozen() || logbook_dozing()) { was = n; since = t; told = 0; }
        else if (t - since >= limit && !told++) { LOG("[RED] freeze: %.0f 秒没出一张画，第 %llu 张", (t - since) / 1e9, (unsigned long long)n); crash_dump_now("卡住"); }
    }
    return NULL;
}
static void crash_catch(void) {
    crash_thread_init(); struct sigaction a = {.sa_sigaction = crashed, .sa_flags = SA_SIGINFO | SA_ONSTACK};
    static const int S[] = {SIGSEGV, SIGBUS, SIGILL, SIGTRAP, SIGFPE, SIGABRT}; for (int i = 0; i < (int)(sizeof S / sizeof *S); i++) sigaction(S[i], &a, NULL);
}
// 外壳一开日志就叫：还没进游戏、卡在导入页也写得出崩在哪；正常退出时回叫一声 left
static void (*left_)(char);
void core_catch(void (*left)(char)) { left_ = left; crash_catch(); }
void crash_left(void) { if (left_) left_('Q'); }
void crash_install(void) {
    crash_catch();
    const char *e = getenv("DM_STALL_LOG"); const int most = e && *e ? atoi(e) : 10; pthread_t t;
    if (most > 0 && !pthread_create(&t, NULL, watch, (void *)(intptr_t)most)) pthread_detach(t);
}
__attribute__((weak)) void dm_gfx_addr_note(uint64_t a, char *note, size_t n) { (void)a; if (n) *note = 0; }      // 按键文件里的 addr（hle_hid.c）问的，画架不答
