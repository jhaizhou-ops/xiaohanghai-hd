// 全局开关：跟着应用的设置走，不进存档，换一局、换存档、重开应用都还在。C、C++、ObjC 都能包含，Mac 和 iOS 一份。
// 现在就能用，不等外壳。存在系统给每个应用的偏好里；取一次只查内存，画每一帧时读也行。
#pragma once
#include <stdbool.h>
#include <CoreFoundation/CoreFoundation.h>
// OPTION_FOE_TOLD：说过“可以自己向别家船队宣战”了，或者已经打过仗，不用再说（ui/logbook/watch.h 的 foeHint）
// OPTION_CHASE_DONE：海战里真挑过敌船（手指、鼠标点，键盘 Tab，手柄 RB），不用再教（frayhud.inc、duel50.inc）。从前记的 chaseTold 是喊过就算，分不出点没点过，不认
// OPTION_SKY_HELD：海上的天色停在此刻，没设过是自己走（sea.h 的 skyHeld）
// OPTION_AIR_OFF：平时的曲子不放，剧情和海战的照放（ui/logbook/score.h 的 tuned）
// OPTION_TURN_BACK：电脑上按住拖转头，往哪边拖看哪边；没设过是画面跟着手走（app/display.h 的 display_drag）
// OPTION_STEADY：少晃，镜头转得慢、不抖、不随船速升降（sea.h 的 steadyView）。没设过先看系统开没开“减弱动态效果”，见 option_known
typedef enum{OPTION_MELEE_AUTO,OPTION_MELEE_FAST,OPTION_VIEW_FREE,OPTION_VIEW_FAR,OPTION_FULL,OPTION_TRIM_HAND,OPTION_FOE_TOLD,OPTION_SKY_HELD,OPTION_CHASE_DONE,OPTION_STEADY,OPTION_AIR_OFF,OPTION_TURN_BACK}Option;     // 单挑：自动打（没设过是手动）；2 倍速（没设过是原速）。航行和海战：自由视角（没设过是跟随，镜头挂在船后）；镜头推到多远，0 到 1（没设过是 0，最近）。航行：自己调帆（没设过是自动），海战改成同一套时并进来，SAIL_HAND 到时删
static inline CFStringRef option_name(Option o){return o==OPTION_MELEE_AUTO?CFSTR("meleeAuto"):o==OPTION_MELEE_FAST?CFSTR("meleeFast"):o==OPTION_VIEW_FAR?CFSTR("viewFar"):o==OPTION_FULL?CFSTR("fullScreen"):o==OPTION_TRIM_HAND?CFSTR("trimHand"):o==OPTION_FOE_TOLD?CFSTR("foeTold"):o==OPTION_SKY_HELD?CFSTR("skyHeld"):o==OPTION_CHASE_DONE?CFSTR("chaseDone"):o==OPTION_STEADY?CFSTR("steady"):o==OPTION_AIR_OFF?CFSTR("airOff"):o==OPTION_TURN_BACK?CFSTR("turnBack"):CFSTR("viewFree");}
static inline bool option_get(Option o){return CFPreferencesGetAppBooleanValue(option_name(o),kCFPreferencesCurrentApplication,NULL);}
static inline bool option_known(Option o){CFPropertyListRef v=CFPreferencesCopyAppValue(option_name(o),kCFPreferencesCurrentApplication);if(v)CFRelease(v);return v!=NULL;}      // 玩家动过没有
static inline void option_set(Option o,bool on){             // 当场写下，应用随后崩了也不丢
    CFPreferencesSetAppValue(option_name(o),on?kCFBooleanTrue:kCFBooleanFalse,kCFPreferencesCurrentApplication);CFPreferencesAppSynchronize(kCFPreferencesCurrentApplication);
}
static inline int option_fresh(void){                        // “有新版了”那张纸，替第几版摊开过
    CFPropertyListRef v=CFPreferencesCopyAppValue(CFSTR("freshSeen"),kCFPreferencesCurrentApplication);double x=0;if(v){if(CFGetTypeID(v)==CFNumberGetTypeID())CFNumberGetValue((CFNumberRef)v,kCFNumberDoubleType,&x);CFRelease(v);}return x>0&&x<1e9?(int)x:0;
}
static inline void option_setFresh(int n){
    const double x=n;CFNumberRef v=CFNumberCreate(NULL,kCFNumberDoubleType,&x);CFPreferencesSetAppValue(CFSTR("freshSeen"),v,kCFPreferencesCurrentApplication);CFRelease(v);CFPreferencesAppSynchronize(kCFPreferencesCurrentApplication);
}
static inline int option_gear(void){                         // 航行的倍速档位（pilot.hpp 的 gear）。没动过是 -1：头一回在海图上起航，替他拨到快进
    Boolean ok=false;const CFIndex v=CFPreferencesGetAppIntegerValue(CFSTR("sailGear"),kCFPreferencesCurrentApplication,&ok);return ok&&v>=0&&v<8?(int)v:-1;
}
static inline void option_setGear(int k){
    CFNumberRef v=CFNumberCreate(NULL,kCFNumberIntType,&k);CFPreferencesSetAppValue(CFSTR("sailGear"),v,kCFPreferencesCurrentApplication);CFRelease(v);CFPreferencesAppSynchronize(kCFPreferencesCurrentApplication);
}
static inline double option_far(void){                       // 认不得的数当没设过
    CFPropertyListRef v=CFPreferencesCopyAppValue(option_name(OPTION_VIEW_FAR),kCFPreferencesCurrentApplication);double x=0;if(v){if(CFGetTypeID(v)==CFNumberGetTypeID())CFNumberGetValue((CFNumberRef)v,kCFNumberDoubleType,&x);CFRelease(v);}return x>0&&x<=1?x:0;
}
static inline void option_setFar(double x){
    CFNumberRef v=CFNumberCreate(NULL,kCFNumberDoubleType,&x);CFPreferencesSetAppValue(option_name(OPTION_VIEW_FAR),v,kCFPreferencesCurrentApplication);CFRelease(v);CFPreferencesAppSynchronize(kCFPreferencesCurrentApplication);
}
