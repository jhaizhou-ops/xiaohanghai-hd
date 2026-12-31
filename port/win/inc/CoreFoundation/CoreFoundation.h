// CoreFoundation：字符串换编码（国标 ↔ UTF-8）是真的，在 port/win/apple.c；查包里的说明、系统时区、磁盘余量一律回“没有”
#pragma once
#include "../apple.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef const void *CFTypeRef,*CFStringRef,*CFURLRef,*CFNumberRef,*CFDictionaryRef,*CFTimeZoneRef,*CFErrorRef,*CFBundleRef,*CFArrayRef,*CFDataRef,*CFAllocatorRef,*CFBooleanRef;typedef void *CFMutableDictionaryRef;typedef long long CFIndex;typedef unsigned long long CFTypeID;typedef unsigned char Boolean;typedef double CFAbsoluteTime,CFTimeInterval;
enum{kCFStringEncodingUTF8=65001,kCFStringEncodingGB_18030_2000=54936,kCFNumberSInt64Type=4,kCFNumberSInt32Type=3,kCFNumberIntType=9};
#define kCFAllocatorDefault NULL
#define CFSTR(s) ((CFStringRef)(s))
#define kCFURLVolumeAvailableCapacityForImportantUsageKey CFSTR("room")
void CFRelease(CFTypeRef);static inline CFTypeRef CFRetain(CFTypeRef x){return x;}CFTypeID CFGetTypeID(CFTypeRef);static inline CFTypeID CFStringGetTypeID(void){return 1;}static inline CFTypeID CFNumberGetTypeID(void){return 2;}Boolean CFStringGetCString(CFStringRef,char*,CFIndex,uint32_t);static inline CFBundleRef CFBundleGetMainBundle(void){return 0;}static inline CFTypeRef CFBundleGetValueForInfoDictionaryKey(CFBundleRef b,CFStringRef k){return 0;}
static inline CFURLRef CFURLCreateFromFileSystemRepresentation(CFAllocatorRef a,const uint8_t *p,CFIndex n,Boolean d){return 0;}static inline Boolean CFURLCopyResourcePropertyForKey(CFURLRef u,CFStringRef k,void *v,CFErrorRef *e){return 0;}static inline Boolean CFNumberGetValue(CFNumberRef n,int t,void *v){return 0;}CFStringRef CFStringCreateWithCString(CFAllocatorRef,const char*,uint32_t);static inline CFTimeZoneRef CFTimeZoneCreateWithName(CFAllocatorRef a,CFStringRef s,Boolean t){return 0;}static inline CFTimeZoneRef CFTimeZoneCopySystem(void){return 0;}static inline CFStringRef CFTimeZoneGetName(CFTimeZoneRef t){return 0;}static inline CFTimeInterval CFTimeZoneGetSecondsFromGMT(CFTimeZoneRef t,CFAbsoluteTime a){return 0;}
static inline CFTypeRef CFDictionaryGetValue(CFDictionaryRef d,const void *k){return 0;}
static inline CFMutableDictionaryRef CFDictionaryCreateMutable(CFAllocatorRef a,CFIndex n,const void *k,const void *v){return 0;}static inline void CFDictionarySetValue(CFMutableDictionaryRef d,const void *k,const void *v){}static inline void CFDictionaryRemoveValue(CFMutableDictionaryRef d,const void *k){}static inline Boolean CFEqual(CFTypeRef a,CFTypeRef b){return a==b;}static inline CFNumberRef CFNumberCreate(CFAllocatorRef a,int t,const void *v){return 0;}
#define kCFTypeDictionaryKeyCallBacks (*(int*)0)
#define kCFTypeDictionaryValueCallBacks (*(int*)0)
#define kCFPreferencesCurrentApplication NULL
typedef const void *CFPropertyListRef;enum{kCFNumberDoubleType=13};static inline CFPropertyListRef CFPreferencesCopyAppValue(CFStringRef k,CFStringRef a){return 0;}
#define kCFBooleanTrue ((CFBooleanRef)1)
#define kCFBooleanFalse ((CFBooleanRef)0)
static inline CFIndex CFPreferencesGetAppIntegerValue(CFStringRef k,CFStringRef a,Boolean *ok){if(ok)*ok=0;return 0;}static inline Boolean CFPreferencesGetAppBooleanValue(CFStringRef k,CFStringRef a,Boolean *ok){if(ok)*ok=0;return 0;}static inline void CFPreferencesSetAppValue(CFStringRef k,CFTypeRef v,CFStringRef a){}static inline Boolean CFPreferencesAppSynchronize(CFStringRef a){return 1;}
#ifdef __cplusplus
}
#endif
#ifdef PORT_GAME
#include "../../../gpu/cf.h"
#endif
