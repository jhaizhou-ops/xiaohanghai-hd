// 爱情线：走到哪一步、下一步去哪儿、存在哪儿。规矩见 交接/创新/女招待.md，剧本在 lines.inc。
// 这里只有规则，不碰原程序、不画画：要知道的都由 LoveNow 递进来，所以能单独编、单独走完每条线（qa/走线.c）。
// 一局只有一位主角，一条线。只有赫德拉姆有两条：弗兰西斯卡（1 号）和原版就有戏的塞拉（7 号），各走各的，谁先答应求婚就定下谁，另一条改走友谊的收尾。
// 原版的三档交情和那件礼物照旧由原程序管，这里从“知心”以后接着走。
#pragma once
#include <stdint.h>
enum{LS_OPEN,LS_GOT0,LS_BACK1,LS_GOT1,LS_GOT2,LS_BACK2,LS_LAST,LS_TIP,LS_VOW,LS_ABOARD,LS_WED,LS_NEW,LS_HEARD,LS_TOLD,LS_PAL,LOVE_SCENES};
// 开头；第一样拿到；带回来，再托两样；第二、三样拿到；都带回来，约下次；表白；有人指路去赌场；求婚；上船；婚礼。定下了别人，这一位的四幕：还没开头、走到一半、已经表白过（三幕只演一幕）；朋友的收尾
enum{LOVE_LINES=8,LOVE_TALK=8,LOVE_REST=10,LOVE_MEET=3,LOVE_HOME=4,LOVE_NEXT=480};    // 几条线；一幕最多几句；表白前要隔几天；没有原版交情的掌柜，见过几回才开头；大本营几级能办婚礼；“下一步”那句话最多几个字节
enum{LP_TAVERN=1,LP_DOCK,LP_HOME};                         // 人在哪儿：酒馆、码头、大本营
typedef struct{const char *who,*say;int pic,when;}LoveSay;      // when：1 这句要 loveTurn 才说，2 不是 loveTurn 才说； who："M" 对象，"H" 主角，"" 旁白，别的是名字；pic 从这一句起换成这一幕的第几张画，0 是第一张；say 空着就是只看画，不出纸条
typedef struct{int town;const char *what;}LoveTask;        // 去哪座城的码头，找什么
typedef struct{int item;const char *name;struct{int town;const char *place,*what;}step[3];}LoveWish;   // 原版里她心里想要的那件东西：几号物品、叫什么、一步步去哪儿拿
typedef struct{const char *hero,*mate,*title;int bust,town,years,place,who,story,also,male,gem,gemTown;const char *gemName;LoveTask task[3];LoveSay say[LOVE_SCENES][LOVE_TALK];const char *again[4];LoveWish wish;}LoveLine;
// bust 是对象的立绘号，-1 是还没有；place 在城里哪儿见面，不写是酒馆；who 原版伙伴里的几号，人不在船队里就一幕也不演；story 要等原版第几件剧情演过才开头，在酒馆的还得照旧见过几回；also 演过这一件也算；years 开局后过几年才满二十岁；gem 是珍宝的位序，同赌徒；male：新添的男掌柜，原版没有交情档
typedef struct{int hero,line,town,place,tier,ready,away,day,years,home,site,held;unsigned gems;}LoveNow;   // line 问的是这位主角的第几条，0 起；ready 原版的那件戏演过了；away 这一位不在船队里；day 从开局数起的天数；home 大本营几级，0 没有；site 买在哪一处，次序同 guests.h 的 home_site()，有大本营才作数；held 她想要的那件在不在手里；gems 到手的珍宝，一位一件
typedef struct{uint32_t version;int8_t step,got,meet,hero;int32_t since,met;}LoveBook;   // 随档存的就这 16 个字节；hero 是主角号加一，0 还没开始；got 的 2、4 是后两样，8 是已经知道他定下了别人
typedef struct{int town;const char *place,*what;int done;}LoveTodo;               // 日志“托付”页的一行

extern int loveTurn;                                       // 原版剧情走到了哪一边，开演前由 door.h 看好：蒂雅是埃斯康特倒了没有，伍丁是那三位在不在船上
int love_on(void);                                         // 平常开着；测试用 LOVE=0 关掉，关着时下面几个都当没有这回事
const LoveLine *love_line(int id);                          // 0–6 是七位主角的头一条，7 是塞拉
int love_id(int hero,int line);                            // 这位主角的第几条是几号；没有是 -1
int love_mate(void);                                       // 定下了几号（求婚答应起），还没有是 -1
int love_next(const LoveNow *w);                           // 此时此地该演哪一幕，-1 没有。演完叫 love_done，再问一次：有的幕是连着的
void love_done(const LoveNow *w,int scene);
void love_visit(const LoveNow *w);                         // 每进一次酒馆叫一回，数新掌柜见过几面
const char *love_again(const LoveNow *w);                  // 托付没办完时又去问，那人再说一遍；没有就是 NULL
const LoveWish *love_wish(const LoveNow *w);              // 已经认识、还没知心：她想要的那件；别的时候是 NULL
int love_todo(const LoveNow *w,LoveTodo to[3],char next[LOVE_NEXT]);   // 日志用：还要去的地方有几处；next 是一句话的下一步。返回 -1：没有这一页
int love_gift(void);                                       // 伴侣身上那件珍宝的位序 0–6，没送过是 -1
int love_host(const LoveNow *w);                          // 这家酒馆台后该站谁：新添的男掌柜是 300＋主角号，不归我们管就是 -1；跟人上了船就不在这儿了
int love_aboard(void),love_wed(void);                      // 伴侣在船上了没有；成亲了没有
const char *love_shore(int k,int by);                     // 能买下做大本营的六处，次序同 ranks.h 的 HSITE：叫什么；by 是 1 说在哪座城的哪边
const char *love_town(int id);                             // 托付里会提到的城名
LoveBook love_book(int line);void love_set(int line,LoveBook b);      // 存档读档用
void love_slot_saved(int slot),love_slot_loaded(int slot),love_slot_none(void);   // 原版第几格旁边放一个 love_几，第二条另放一个 love2_几，原版存档一个字节不动。旧档没有就算没开始
