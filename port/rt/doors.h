// 换宏。故意没有 pragma once：bridge.h 自己也定义这几个宏，要在它后面再来一遍（port/host.py 给它的映射副本末尾加了这一行）
#if defined(__x86_64__)
#undef PORT_DOOR
#undef PORT_CC
#undef CALL
#undef VT
#if defined(_WIN32)                                        // Windows：宏里的调用标成和 Mac 一样的约定，走专门的门
#define PORT_CC __attribute__((sysv_abi))
#define PORT_DOOR(R) (sizeof(R)>16?10:5)
#undef CALLP
#define CALLP(R,off,...) ((R(*)(__VA_ARGS__))(lbBase+(off)))      // 只取地址不当场调的（port/win/over.py 会改过来）
#else
#define PORT_CC
#define PORT_DOOR(R) (sizeof(R)>16?8:0)
#endif
#define CALL(R,off,...) ((R(PORT_CC *)(__VA_ARGS__))(lbBase+(off)+PORT_DOOR(R)))
#define VT(R,obj,slot,...) ((R(PORT_CC *)(__VA_ARGS__))((uint8_t*)(*(void***)(obj))[slot]+PORT_DOOR(R)))
#endif
