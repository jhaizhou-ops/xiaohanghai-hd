// 零散几样：追加内容、脏话过滤。这个游戏没有追加内容，名字也只有自己看见。
#include "hle.h"
HLE_FORCE("_ZN2nn3aoc17CountAddOnContentEv", "追加内容有几份：没有", int, aoc_count, void) { return 0; }
HLE_FORCE("_ZN2nn3aoc16ListAddOnContentEPiii", "追加内容列出来：没有", int, aoc_list, int *out, int from, int most) { (void)out; (void)from; (void)most; return 0; }
// 词库在主机的系统存档里，这里没有：检查的一律干净，要遮的原样不动
HLE_FORCE("_ZN2nn3ngc15ProfanityFilter17GetContentVersionEv", "词库版本", uint32_t, ngc_version, void *self) { (void)self; return 0; }
HLE_FORCE("_ZN2nn3ngc15ProfanityFilter19CheckProfanityWordsEPjjPPKcm", "查一串词", Result, ngc_check, void *self, uint32_t *hit, uint32_t langs, const char **words, uint64_t n) {
    (void)self; (void)langs; (void)words; memset(hit, 0, n * sizeof *hit); return RES_OK;
}
#define MASK(name, fn) HLE_FORCE(name, "遮掉脏话", Result, fn, void *self, int *hits, void *text, uint32_t langs) { (void)self; (void)text; (void)langs; if (hits) *hits = 0; return RES_OK; }
MASK("_ZN2nn3ngc15ProfanityFilter24MaskProfanityWordsInTextEPiPcj", ngc_mask8)
MASK("_ZN2nn3ngc15ProfanityFilter24MaskProfanityWordsInTextEPiPtj", ngc_mask16)
MASK("_ZN2nn3ngc15ProfanityFilter24MaskProfanityWordsInTextEPiPDsj", ngc_mask16c)
