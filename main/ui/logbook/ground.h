// 每格都在动的整屏场景：底图、沙土、黑影、光晕在显卡上合，处理器只画字和小东西。C 和着色器共用这一份数。眼下只有登岸寻宝（landing.h）用。
// 次序：底图 → 罩一层颜色（可以照开两个洞）→ 两团光 → under 那层东西 → 两团光 → 整屏加亮 → add 那层光点 → 右边压暗一片 → 上头那页字 → 整屏压黑
#pragma once
#ifdef __METAL_VERSION__
struct LBGround{float4 base,shade,hole[2],glow[4],plus,under,add,edge,top;int4 has;};
#else
typedef struct{float base[4],shade[4],hole[2][4],glow[4][4],plus[4],under[4],add[4],edge[4],top[4];int has[4];}LBGround;
#endif
// 位置都是这一页的像素，左上角起。base：底图左上角在哪、放大几倍；shade：颜色和浓淡；hole：圆心、全亮的半径（第二个洞）或 0.8 亮的半径（第一个洞）、照到多远；glow：圆心、半径、多亮；under、add：那一层占的框，宽是 0 就没有；edge：从哪压到哪、最浓多少；top：字显出几成、整屏黑几成
// has：有没有用上 [0] 整个 [2] 洞
