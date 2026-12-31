// 时钟、随机数。
#include "hle.h"
#include <mach/mach_time.h>
#include <stdatomic.h>
void crash_watch_frame(void);
uint64_t now_ns(void) { static mach_timebase_info_data_t b; if (!b.denom) mach_timebase_info(&b); return mach_absolute_time() * b.numer / b.denom; }
// ---------- 原程序看见的钟 ----------
// 平常就是 now_ns 减去停过的时间。退到后台时停住，回来从停的那一刻接着走，不跳。停的理由有几样，全撤了才走
static pthread_mutex_t clockLock = PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t clockGoes = PTHREAD_COND_INITIALIZER;
static unsigned why; static _Atomic uint64_t stopped, slept;      // stopped：停在几点，0 是在走；slept：一共停过多久
uint64_t guest_ns(void) { const uint64_t at = atomic_load(&stopped); return at ? at : now_ns() - atomic_load(&slept); }
int guest_clock_frozen(void) { return atomic_load(&stopped) != 0; }
void guest_clock_freeze_for(int reason, int on) {
    pthread_mutex_lock(&clockLock); const unsigned was = why; why = on ? why | 1u << reason : why & ~(1u << reason);
    if (!was && why) atomic_store(&stopped, now_ns() - atomic_load(&slept));
    else if (was && !why) { const uint64_t at = atomic_load(&stopped); atomic_store(&slept, now_ns() - at); atomic_store(&stopped, 0); pthread_cond_broadcast(&clockGoes); }
    pthread_mutex_unlock(&clockLock);
}
// 钟停着的时候来读钟的，就停在这儿等钟再走：两次读到一样的数，按时间差走的循环转不完。
void guest_clock_read_wait(void) {
    if (!guest_clock_frozen()) return;
    pthread_mutex_lock(&clockLock); while (why) pthread_cond_wait(&clockGoes, &clockLock); pthread_mutex_unlock(&clockLock);
}
uint64_t guest_ticks(void) { return guest_ns() * 12 / 625; } // 主机的计数器一秒走一千九百二十万下
// ---------- 出了几张画 ----------
static _Atomic uint64_t frames;
uint64_t dm_guest_frame(void) { return atomic_load(&frames); }
void dm_guest_frame_tick(void) { atomic_fetch_add(&frames, 1); crash_watch_frame(); }
// ---------- 随机数、环境变量 ----------
uint64_t dm_entropy64(void) { uint64_t v; arc4random_buf(&v, sizeof v); return v; }
HLE_FORCE("getenv", "主机上没有环境变量，别让原程序看见我们的", char *, os_getenv, const char *name) { (void)name; return NULL; }
