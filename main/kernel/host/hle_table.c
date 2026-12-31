// C 库直通表：参数、返回值两边一样，又不牵涉结构布局的，直接交给系统的 C 库（名单同 d2r-mobile）。sdk 自己有定义的不走这里
#include "hle.h"
#include <math.h>
#include <time.h>
#define C(f) DM_REGISTER("swhle", hle_ent, libc_##f, {#f, (void *)f});
// string.h
C(memcpy) C(memmove) C(memset) C(memcmp) C(memchr) C(strlen) C(strnlen) C(strcpy) C(strncpy) C(strcat) C(strncat) C(strcmp) C(strncmp) C(strcasecmp) C(strncasecmp)
C(strchr) C(strrchr) C(strstr) C(strpbrk) C(strspn) C(strcspn)
// stdlib.h、time.h
C(atoi) C(atof) C(strtol) C(strtoll) C(strtoul) C(strtoull) C(strtof) C(strtod) C(timegm) C(gmtime_r) C(strftime)
// math.h
C(sin) C(cos) C(pow) C(exp2) C(log) C(log2) C(log10) C(atan2) C(ldexp) C(frexp)
C(sinf) C(cosf) C(tanf) C(asinf) C(acosf) C(atanf) C(atan2f) C(powf) C(sqrtf) C(cbrtf) C(expf) C(exp2f) C(logf) C(log2f) C(log10f) C(fmodf) C(modff) C(ldexpf) C(lroundf)
