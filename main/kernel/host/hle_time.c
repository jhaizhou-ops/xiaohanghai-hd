// 时间：主机的用户时钟、时区由时间服务给，这里照系统的。
// 布局照公开的说明：PosixTime 是 1970 年起的秒，八字节；CalendarTime 是年（两字节）、月日时分秒（各一字节）；
// CalendarAdditionalInfo 是星期、年内第几天、时区名（八字节）、是不是夏令时、和世界时差几秒；SteadyClockTimePoint 是秒加一个十六字节的钟号。
#include "hle.h"
#include <time.h>
typedef struct { int16_t year; int8_t month, day, hour, minute, second, pad; } CalendarTime;
typedef struct { uint32_t weekday, yearday; char zone[8]; uint32_t summer; int32_t offset; } CalendarInfo;
_Static_assert(sizeof(CalendarTime) == 8 && sizeof(CalendarInfo) == 24, "nn::time 的布局");
static CalendarTime calendar(const struct tm *t) { return (CalendarTime){(int16_t)(t->tm_year + 1900), (int8_t)(t->tm_mon + 1), (int8_t)t->tm_mday, (int8_t)t->tm_hour, (int8_t)t->tm_min, (int8_t)t->tm_sec, 0}; }
// DM_FIXED_TIME=秒：对账时把钟钉住，存档里的时刻才一样
static int64_t today(void) { static int64_t pin = -2; if (pin == -2) { const char *e = getenv("DM_FIXED_TIME"); pin = e && *e ? strtoll(e, NULL, 0) : -1; } return pin >= 0 ? pin : (int64_t)time(NULL); }
HLE_FORCE("_ZN2nn4time10InitializeEv", "时间服务", Result, time_init, void) { return RES_OK; }
HLE_FORCE("_ZN2nn4time8FinalizeEv", "时间服务", Result, time_end, void) { return RES_OK; }
HLE_FORCE("_ZN2nn4time23StandardUserSystemClock14GetCurrentTimeEPNS0_9PosixTimeE", "现在几点", Result, time_now, int64_t *out) { *out = today(); return RES_OK; }
HLE_FORCE("_ZN2nn4time14ToCalendarTimeEPNS0_12CalendarTimeEPNS0_22CalendarAdditionalInfoERKNS0_9PosixTimeE", "换成当地的年月日", Result, time_local, CalendarTime *out, CalendarInfo *more, const int64_t *posix) {
    const time_t at = (time_t)*posix; struct tm t; localtime_r(&at, &t); if (out) *out = calendar(&t);
    if (more) { *more = (CalendarInfo){(uint32_t)t.tm_wday, (uint32_t)t.tm_yday, "", t.tm_isdst > 0, (int32_t)t.tm_gmtoff}; strlcpy(more->zone, t.tm_zone ? t.tm_zone : "UTC", sizeof more->zone); }
    return RES_OK;
}
HLE_FORCE("_ZN2nn4time19ToCalendarTimeInUtcERKNS0_9PosixTimeE", "换成世界时的年月日", CalendarTime, time_utc, const int64_t *posix) { const time_t at = (time_t)*posix; struct tm t; gmtime_r(&at, &t); return calendar(&t); }
// 下面几样只有 sdk 里头提到，这个游戏走不到：时钟没人拨过，差是零，没有校过时
HLE_FORCE("_ZN2nn4time23StandardUserSystemClock21GetSystemClockContextEPNS0_18SystemClockContextE", "时钟被拨过没有", Result, time_context, uint8_t *out) { memset(out, 0, 32); return RES_OK; }
HLE_FORCE("_ZN2nn4time20CalculateSpanBetweenEPNS_8TimeSpanERKNS0_13ClockSnapshotES5_", "两次快照隔多久", Result, time_span, int64_t *out, const void *a, const void *b) { (void)a; (void)b; *out = 0; return RES_OK; }
HLE_FORCE("_ZN2nn4time48CalculateStandardUserSystemClockDifferenceByUserERKNS0_13ClockSnapshotES3_", "用户把钟拨了多少", int64_t, time_moved, const void *a, const void *b) { (void)a; (void)b; return 0; }
HLE_FORCE("_ZN2nn4time6detail35GetDeviceLocationNameAndUpdatedTimeEPNS0_12LocationNameEPNS0_20SteadyClockTimePointE", "机器设在哪个时区", Result, time_place, char *name, uint8_t *when) { memset(name, 0, 36); strlcpy(name, "UTC", 36); memset(when, 0, 24); return RES_OK; }
HLE_FORCE("_ZN2nn4time6detail56GetStandardUserSystemClockAutomaticCorrectionUpdatedTimeEPNS0_20SteadyClockTimePointE", "上次联网校时", Result, time_synced, uint8_t *when) { memset(when, 0, 24); return RES_OK; }
