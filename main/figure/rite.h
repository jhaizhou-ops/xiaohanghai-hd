// 造船厂换船首像的那一幕：近看船头，吊装、落位、打木钉、收工亮相。实时画的，垫在城里整页的底下（present.inc），字由 page.h 画在上面。
// 只是演出：开演时账已经记好了，按键随时能走。
#pragma once
#define RITE_BLOWS 4.02,5.19                                       // 两下木槌各在第几秒打中，和 mallet 那段片子对着
#define RITE_NAME 6.5                                               // 字从第几秒起出来
#define RITE_END 12.0                                               // 没人按键，演到这里自己收
int rite_has(int ship,int kind);                                    // 这条船装这件像有没有落点。三艘终极船的船头雕像和船身长在一起，没有
void rite_open(int ship,int kind,int land);                         // 船型 0–33，像 0–11，这座城属于哪一地（roomOf 的十地，船匠照它换人）。马上就回，后台去读
double rite_clock(void);                                            // 演到第几秒；还没读好是 -1，读不出来是 RITE_END
void rite_close(void);
