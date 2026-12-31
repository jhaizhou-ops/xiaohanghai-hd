// sdk 的日志、出错，语言比对，处理器加速。
#include "hle.h"
// 原程序自己打的日志，一段一段来，不一定带换行
HLE_FORCE("_ZN2nn4diag6detail7PutImplERKNS0_11LogMetaDataEPKcm", "日志服务；写到标准错误", void, diag_put, const void *meta, const char *text, uint64_t n) {
    (void)meta; while (n && (text[n - 1] == '\n' || !text[n - 1])) n--; if (n) LOG("[game] %.*s", (int)n, text);
}
// 原程序自己认出不对、要停。把它说的记下来再停，现场由 crash.c 写
HLE_FORCE("_ZN2nn4diag6detail10VAbortImplEPKcS3_S3_iPKNS_6ResultEPKNS_2os17UserExceptionInfoES3_RSt9__va_list", "把出错报给系统", void, diag_abort,
          const char *expr, const char *func, const char *file, int line, const Result *result, const void *info, const char *fmt, void *args) {
    (void)info; (void)args; LOG("[RED] 原程序自己停下：%s，%s（%s:%d），结果 %#x，%s", expr ? expr : "", func ? func : "?", file ? file : "?", line, result ? *result : 0, fmt ? fmt : "");
    abort();
}
HLE_FORCE("_ZN2nn4diag12GetBacktraceEPmi", "回溯由 crash.c 写", int, diag_trace, uint64_t *out, int most) { (void)out; (void)most; return 0; }
HLE_FORCE("_ZN2nn2oe15SetCpuBoostModeENS0_12CpuBoostModeE", "读盘时给处理器加速；由系统自己调", void, oe_boost, int mode) { (void)mode; }
// nn::settings::Language 的次序照公开的说明
static int speaks(const char *code, int lang) {
    static const char *const L[] = {"ja", "en-US", "fr", "de", "it", "es", "zh-CN", "ko", "nl", "pt", "ru", "zh-TW", "en-GB", "fr-CA", "es-419", "zh-Hans", "zh-Hant", "pt-BR"};
    return lang >= 0 && lang < (int)(sizeof L / sizeof *L) && !strncmp(code, L[lang], 8);
}
HLE_FORCE("_ZN2nn8settingseqERKNS0_8LanguageERKNS0_12LanguageCodeE", "是不是这种语言", int, lang_same, const int *lang, const char *code) { return speaks(code, *lang); }
HLE_FORCE("_ZN2nn8settingseqERKNS0_12LanguageCodeERKNS0_8LanguageE", "是不是这种语言", int, lang_same2, const char *code, const int *lang) { return speaks(code, *lang); }
