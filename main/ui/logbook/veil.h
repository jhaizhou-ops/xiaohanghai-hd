// 城里原程序那一层画在透明底子上：底图、招牌、情报牌都由我们自己铺满屏幕，原程序只剩对话框和菜单，叠在中间。
// 由 bridge.c 包含一次。挂钩在 hooks.h；城镇主循环 street() 进出各调 veilOn()、veilOff()。
// 8720(画布, 底刷)：给画布压一层底刷，每帧先用它刷底；8890 是收掉。8240 造一支纯色底刷，颜色在 +0xc。
static void (*oldVeil)(void*,void*);static int veiled;static _Alignas(16) uint8_t veilBrush[32];
static void *veilPaint(void){static int made;if(!made)made=1,CALL(void,0x8240,void*,int,int,uint32_t)(veilBrush,0,1,0xffff00ff);return veilBrush;}
static void veilOn(void){
    if(veiled++)return;
    veilPaint();oldVeil(*AT(void**,0x5496e8),veilBrush);   // 这个紫色在原程序里就是透明
}
static void veilOff(void){if(!--veiled)CALL(void,0x8890,void*)(*AT(void**,0x5496e8));}
static void veil(void *to,void *brush){                    // 剧情对话自己又铺了一层黑底：在城里、在海上都换成透明的，街景、海面照样露在后面
    oldVeil(to,atomic_load(&denOn)==1&&!brush||(veiled||atomic_load(&lbGlass))&&brush&&*(uint32_t*)((uint8_t*)brush+0xc)==0xff000000?veilPaint():brush);   // 小游戏那一层本来没有底刷，靠自己的大图盖住；现在大图不显示
}
