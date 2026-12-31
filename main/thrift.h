#pragma once
#include <atomic>
#include <cstdlib>
// 画到最小还是赶不上，像素就不是病根了，再省顶点：远近不变，船、港里的小船按更小的个头挑模型。开了这一趟不收回，省得来回换。
// 只有安卓自己会开（骁龙上像素少三分之一，毫秒数不动，2026-12-26）；别处 THRIFT=1 出对照
struct Thrift {
    static std::atomic<bool>& on(){static std::atomic<bool> v{getenv("THRIFT")&&atoi(getenv("THRIFT"))};return v;}
    static float ship(){return on().load(std::memory_order_relaxed)?.4f:1.f;}
    static float craft(){return on().load(std::memory_order_relaxed)?.6f:1.f;}      // 再小，港里那几条近的船上就没人了，看得出
    static bool own(){
#ifdef __ANDROID__
        static const bool yes=!getenv("THRIFT");return yes;
#else
        return false;
#endif
    }
};
