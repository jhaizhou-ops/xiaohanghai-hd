// 玩家捏的船在游戏里：图纸从哪儿来、长成什么样。哪一格是谁见 play/shells/shells.h 的 SHELL_OWN 往后。
// 内核那边（船籍、存档）认的是图纸这段文字，交进来就不管了；海面、船台要画的时候来取，取的时候还没长好就等它长好
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
void forge_put(int shell,const char *plan);                 // 这一格换成这张图纸，空的是不用了。同一张再交一遍不重做
const char *forge_start(int type,int shell,int crest);       // 这种船的起手图纸：船型和新船型的壳号（没有是 0）。没配过的回空。crest：玩家画过自己的纹章，原船的徽就不带了，和原船一样每面帆都印玩家那枚。图纸在 starts.inc，由 starts/造.py 造
void forge_trial(void);                                     // 走查用，造海时叫一回
unsigned forge_seq(int shell);                              // 换一次加一，0 是空着
void forge_warm(void);                                      // 画捏船的着色器在后台译起来，叫几回都只办一回（app/warm.inc）
int forge_lost(void);                                       // 图纸不管怎样都照存。0 能画；1 着色器编不动（或者一开捏船台就停过），都照底船画，台子也不出；2 画着捏的船掉过线，海上、海战照底船画，台子照样能进。开着游戏时会从 0 变 1；从 2 回到 0 只有 forge_again
void forge_again(void);                                     // 玩家在台子上点了“再试一回”：掉过线那笔擦掉，海上又画捏的船
int forge_shut(void);                                       // 手机上停过的联发科：捏船先整个关着，forge_lost 这时是 1。进船厂说一句
int forge_tell(void);                                       // 这回起动知道画不了，还没告诉玩家：是就回 1，问过一回就回 0
#ifdef __cplusplus
}
#include "build.h"
#include <memory>
namespace forge {
struct Own{Plan plan;std::shared_ptr<const Built> near,far,tiny;unsigned seq=0;};
std::shared_ptr<const Own> own(int shell);                  // 空着的格子给一条现成的，不会是空
bool ready(int shell);                                       // 长好了没有，不等
float metre(int shell);                                     // 一格几米
// 船形表压进海战瞄准那六十格的前三十格：每个数 16 位，千分之一一档。读的那头在 own.metal.inc
inline void pack(float *to,const float *form,int from=0,int count=240){auto *q=reinterpret_cast<int16_t*>(to);for(int i=from;i<from+count;i++)q[i]=int16_t(std::lround(std::fmin(32.7f,std::fmax(-32.7f,form[i-from]))*1000));}
}
#endif
