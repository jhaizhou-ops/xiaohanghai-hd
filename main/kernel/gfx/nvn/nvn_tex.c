// 贴图占多大。Tegra X1 不按行存图，按块存：64 字节宽、8 行高是一格（512 字节），竖着 1、2、4、8、16 格摞成一块，一行块从左排到右。
// 摞几格的规矩照 tegra_swizzle 的公开说明（github.com/ScanMountGoat/tegra_swizzle）：行数加一半，够 128、64、32、16 行的各摞 16、8、4、2 格。
// 这个游戏只建两种：二维、一层、一级的图，和当一长条用的缓冲区。走遍 97 座港、海上、存档，一共问过 48 种尺寸，全在这里头。别的样子没写，碰到就报红字
#include "dm.h"
#include "nvn_tex.h"
#include "nvn.h"

// 每种格式一格多少字节，按 nvn.h 的编号排，从 0 到 BPTC_UFLOAT；0x41 起是压缩的，一格 4×4 个像素
static const uint8_t bytes[] = {
    0, 1, 1, 1, 1, 2, 2, 2, 2, 2, 4, 4, 4, 2, 2, 2,  2, 4, 4, 4, 4, 4, 8, 8, 8, 3, 3, 3, 3, 6, 6, 6,
    6, 6, 12, 12, 12, 4, 4, 4, 4, 8, 8, 8, 8, 8, 16, 16,  16, 1, 2, 4, 4, 4, 8, 4, 4, 2, 2, 2, 2, 4, 4, 4,
    4, 8, 8, 16, 16, 8, 8, 16, 16, 8, 8, 16, 16, 16, 16, 16,  16,
};
void nvn_tex_layout(const nvn_texdesc *d, nvn_texlayout *o) {
    const unsigned f = d->format, known = f < sizeof bytes ? bytes[f] : 0, packed = f >= NVN_FORMAT_RGB_DXT1;
    const int strip = d->target == NVN_TEXTURE_TARGET_BUFFER, flat = d->target == NVN_TEXTURE_TARGET_2D && d->levels <= 1 && d->depth <= 1 && d->samples <= 1 && !(d->flags & (NVN_TEXTURE_FLAGS_LINEAR | NVN_TEXTURE_FLAGS_SPARSE | NVN_TEXTURE_FLAGS_LINEAR_RENDER_TARGET));
    *o = (nvn_texlayout){.layers = 1, .bpb = known};
    if (!known || !(strip || flat)) { LOG("RED 没写过的贴图：样子 %d 格式 %d 标志 %#x %ux%ux%u 级 %u 采样 %d", d->target, f, d->flags, d->width, d->height, d->depth, d->levels, d->samples); return; }
    if (strip) { o->size = o->layer_size = (uint64_t)d->width * known; o->align = known; return; }
    const uint32_t wide = packed ? (d->width + 3) / 4 : d->width, rows = packed ? (d->height + 3) / 4 : d->height, half = rows + rows / 2;
    o->tileH = half >= 128 ? 4 : half >= 64 ? 3 : half >= 32 ? 2 : half >= 16 ? 1 : 0;
    const uint64_t across = ((uint64_t)wide * known + 63) / 64, tall = 8u << o->tileH, down = (rows + tall - 1) / tall;
    o->size = o->layer_size = across * 64 * down * tall; o->align = 512;
}
