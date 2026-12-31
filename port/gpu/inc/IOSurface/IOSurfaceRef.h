// 共享内存的图：Windows 上没有，造不出来就回空，画面代码会改交原图（hudcost.h 的 hudShare）
#pragma once
#include "../ui.h"

#ifndef PORT_IOSREF
#define PORT_IOSREF
typedef struct __IOSurface *IOSurfaceRef;
#endif
typedef uint32_t IOSurfaceLockOptions;enum{kIOSurfaceLockReadOnly=1,kIOSurfaceLockAvoidSync=2};
#define kIOSurfaceWidth CFSTR("w")
#define kIOSurfaceHeight CFSTR("h")
#define kIOSurfaceBytesPerElement CFSTR("e")
#define kIOSurfaceBytesPerRow CFSTR("r")
#define kIOSurfaceAllocSize CFSTR("a")
#define kIOSurfacePixelFormat CFSTR("p")
#define kIOSurfaceColorSpace CFSTR("c")
static inline size_t IOSurfaceAlignProperty(CFStringRef k,size_t v){return (v+63)&~(size_t)63;}static inline IOSurfaceRef IOSurfaceCreate(CFDictionaryRef d){return 0;}static inline void IOSurfaceSetValue(IOSurfaceRef s,CFStringRef k,CFTypeRef v){}static inline int IOSurfaceLock(IOSurfaceRef s,uint32_t o,uint32_t *n){return -1;}static inline int IOSurfaceUnlock(IOSurfaceRef s,uint32_t o,uint32_t *n){return -1;}static inline void *IOSurfaceGetBaseAddress(IOSurfaceRef s){return 0;}static inline size_t IOSurfaceGetBytesPerRow(IOSurfaceRef s){return 0;}static inline size_t IOSurfaceGetWidth(IOSurfaceRef s){return 0;}static inline size_t IOSurfaceGetHeight(IOSurfaceRef s){return 0;}
