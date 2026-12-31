// 运行环境：语言、掌机还是底座、性能档、前后台。
#include "hle.h"
// nn::settings::LanguageCode：八个字节的字符串，放在一个寄存器里还
HLE_FORCE("_ZN2nn2oe18GetDesiredLanguageEv", "系统语言", uint64_t, oe_language, void) {
    const char *e = getenv("DM_LANG"); char code[8] = {0}; strncpy(code, e && *e ? e : "zh-Hans", 7); uint64_t v; memcpy(&v, code, 8); return v;
}
HLE_FORCE("_ZN2nn2oe17FinishStartupLogoEv", "收起开机画面；没有开机画面", void, oe_logo, void) {}
HLE_FORCE("_ZN2nn2oe27SetPerformanceConfigurationENS0_15PerformanceModeEi", "主频档位；由系统自己调", void, oe_clock, int mode, int config) { (void)mode; (void)config; }
HLE_FORCE("_ZN2nn2oe22SetCpuOverclockEnabledEb", "处理器超频；由系统自己调", void, oe_overclock, int on) { (void)on; }
HLE_FORCE("_ZN2nn2oe44SetPerformanceModeChangedNotificationEnabledEb", "插拔底座的通知；不会插拔", void, oe_notify, int on) { (void)on; }
HLE_FORCE("_ZN2nn6applet23GetAppletResourceUserIdEv", "这个程序在系统里的号", uint64_t, oe_applet, void) { return DM_APPLET_RESOURCE_USER_ID; }
