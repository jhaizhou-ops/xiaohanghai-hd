// 贴图在内存里占多大。外头要两样：总字节数（原程序拿它去要内存），对齐到多少
#pragma once
#include <stdint.h>

// 原程序用 nvnTextureBuilderSet… 一样一样填进来的，数值照 nvn.h 里那几个枚举
typedef struct {
    int target, format, flags, samples;
    uint32_t width, height, depth, levels, stride;
} nvn_texdesc;

typedef struct {
    uint64_t size, layer_size;            // 一共多少字节；一层多少字节（只有一层，两个数相等）
    uint32_t align, layers, bpb;          // 对齐、层数、一格多少字节（不压缩的一格是一个像素，压缩的是 4×4）
    unsigned tileH;                       // 竖着几格摞成一块：2 的几次方
} nvn_texlayout;

void nvn_tex_layout(const nvn_texdesc *d, nvn_texlayout *o);
