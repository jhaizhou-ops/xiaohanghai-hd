// 输入层：谁最后动过就按谁的样子来。画面和页面只说「动作」，键名、手柄钮名都从这里拿，别处不许写死。
// 三种样子：触屏一个键名都不写；手柄写手柄上印的字；键鼠写键盘上的键。排法大小另归 screen.h（机器是不是用手指的），和这里无关：手机接上手柄，钮还是那么大，只换提示。
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum{HAND_TOUCH,HAND_PAD,HAND_KEYS};
int hand_now(void);                                          // 眼下是哪种
int hand_turns(void);                                        // 换过几回：画着提示的页看它变了就重画
void hand_used(int kind);                                    // 入口报数：刚收到这一种
int hand_fixed(void);                                        // 设置里固定成了哪一种，-1 是自动
void hand_fix(int kind);
// 动作。前八个和手柄上的钮一一对应，页面里照旧用字母点名：A 确定 B 返回 X 主操作 Y 次操作 L 上一页 R 下一页 + 菜单 - 放弃
enum{ACT_OK,ACT_BACK,ACT_MAIN,ACT_SIDE,ACT_PREV,ACT_NEXT,ACT_MENU,ACT_DROP,ACT_CHART,ACT_LOG,ACT_SPEED,ACT_PAUSE,ACT_LOCK,ACT_VIEW,ACT_HELP,ACT_TOWN,ACT_CAST,ACT_SET,ACT_STEER,ACT_LOOK,ACT_DECK,ACT_OMEN,ACT_SWAP,ACT_SPIN,ACT_TRIM,ACT_HAUL,ACT_RESUME,ACT_HUNT,ACT_MOOR,ACT_AUTO,ACT_FAST,ACT_SKIP,ACT_N};      // 末三个是单挑右上角那三块牌，次序和牌一致
const char *hand_word(int act);                              // 眼下这个动作写成什么；触屏是空串
int hand_act(const char *letter);                            // "A"、"L" → 动作；不认识的 -1
// 手柄。全程序只有这里听手柄，内核和海上各登记一个收的地方。down 的位和内核的 DM_BTN_* 一致
enum{PAD_A=1,PAD_B=2,PAD_X=4,PAD_Y=8,PAD_LS=16,PAD_RS=32,PAD_L=64,PAD_R=128,PAD_ZL=256,PAD_ZR=512,PAD_PLUS=1024,PAD_MINUS=2048,PAD_LEFT=4096,PAD_UP=8192,PAD_RIGHT=16384,PAD_DOWN=32768};
typedef struct{uint64_t down;float lx,ly,rx,ry;}HandPad;
// 键盘上 W A S D 和方向键一样用（有的小键盘没有方向键）。全程序只在这里换：给键号，还回该当哪个键；按着 Shift、Command 不换。打字的地方不许问它。plain：这一下是不是光按着它自己
int hand_key(int code,int down,int plain);
void hand_listen(void);                                      // 开机一次
void hand_pad_to(void(*sink)(const HandPad*));               // 最多四处
void hand_again(void);                                       // 换了一层收键：把手柄此刻的样子再递一遍。手柄只在有变化时报数，杆子推着不动的时候换过来，不递就当没推
#ifdef __cplusplus
}
#endif
