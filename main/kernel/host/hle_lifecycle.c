// 退出：把声音、画面、要落盘的一样样收好再走。系统叫停（SIGTERM）和原程序自己退出都走这里。
#include "hle.h"
#include <dispatch/dispatch.h>
#include <signal.h>
#include <stdatomic.h>
void hlecount_flush(void);
void crash_left(void);                                       // 日志里记一笔“正常退出”
enum { MOST = 15 };                                          // 秒。画面那头最多等三秒
void dm_host_shutdown(const char *why) {
    static atomic_flag once = ATOMIC_FLAG_INIT; if (atomic_flag_test_and_set(&once)) { for (;;) pause(); }      // 头一个来的在收，后来的等着
    crash_left(); const uint64_t t = now_ns(); LOG("received %s: graceful exit", why);
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, MOST * NSEC_PER_SEC), dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{ LOG("[RED] 收尾 %d 秒还没完，直接退出", MOST); _exit(0); });
    dm_fs_save_settle(); hlecount_flush(); dm_audio_suspend(1); dm_gfx_suspend(1);
    LOG("graceful exit done (%.3f s)", (now_ns() - t) / 1e9); _exit(0);
}
void dm_term_install(void) {                                 // 信号来了在普通线程上收，信号处理函数里什么都不能做
    static dispatch_source_t s; signal(SIGTERM, SIG_IGN);
    s = dispatch_source_create(DISPATCH_SOURCE_TYPE_SIGNAL, SIGTERM, 0, dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0));
    dispatch_source_set_event_handler(s, ^{ dm_host_shutdown("SIGTERM"); }); dispatch_resume(s);
}
