// 编整个游戏时用的 CoreFoundation：字串、数字、偏好设置都是真的对象，C 和 Objective-C 两边是同一样东西。实现在 fnd.mm
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
CFTypeRef cf_text(const char *s,uint32_t code);Boolean cf_chars(CFTypeRef s,char *b,CFIndex n,uint32_t code);Boolean cf_width(CFTypeRef s,Boolean back);CFTypeID cf_kind(CFTypeRef x);CFTypeRef cf_number(int t,const void *v);Boolean cf_value(CFTypeRef n,int t,void *v);
CFTypeRef cf_pref(CFTypeRef k);void cf_setPref(CFTypeRef k,CFTypeRef v);extern const CFTypeRef cf_yes,cf_no;CFTypeRef cf_literal(const char *s);
CFTypeRef cg_retain(CFTypeRef);void cg_release(CFTypeRef);
#ifdef __cplusplus
}
#endif
#define CFStringCreateWithCString(a,s,e) ((CFStringRef)cf_text(s,e))
#define CFStringGetCString(s,b,n,e) cf_chars((CFTypeRef)(s),b,n,e)
#define CFStringConvertEncodingToNSStringEncoding(e) ((unsigned long long)(e))
#define kCFStringTransformFullwidthHalfwidth ((CFStringRef)1)
#define CFStringTransform(s,r,k,b) cf_width((CFTypeRef)(s),b)
typedef void *CFMutableStringRef;
#define CFGetTypeID(x) cf_kind((CFTypeRef)(x))
#define CFNumberCreate(a,t,v) ((CFNumberRef)cf_number(t,v))
#define CFNumberGetValue(n,t,v) cf_value((CFTypeRef)(n),t,v)
#define CFPreferencesCopyAppValue(k,a) cf_pref((CFTypeRef)(k))
#define CFPreferencesSetAppValue(k,v,a) cf_setPref((CFTypeRef)(k),(CFTypeRef)(v))
static inline Boolean cf_flag(CFTypeRef k,Boolean *ok){CFTypeRef v=cf_pref(k);long long i=0;if(ok)*ok=v!=0;if(v){cf_value(v,kCFNumberSInt64Type,&i);cg_release(v);}return i!=0;}
#define CFPreferencesGetAppBooleanValue(k,a,ok) cf_flag((CFTypeRef)(k),ok)
static inline CFIndex cf_count(CFTypeRef k,Boolean *ok){CFTypeRef v=cf_pref(k);long long i=0;const Boolean got=v&&cf_value(v,kCFNumberSInt64Type,&i);if(v)cg_release(v);if(ok)*ok=got;return (CFIndex)i;}
#define CFPreferencesGetAppIntegerValue(k,a,ok) cf_count((CFTypeRef)(k),ok)
#undef kCFBooleanTrue
#undef kCFBooleanFalse
#define kCFBooleanTrue ((CFBooleanRef)cf_yes)
#define kCFBooleanFalse ((CFBooleanRef)cf_no)
#ifndef __OBJC__
#undef CFSTR
#define CFSTR(s) ((CFStringRef)cf_literal(s))
#define CFRelease cg_release
#define CFRetain cg_retain
#endif
