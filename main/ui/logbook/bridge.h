// 航海日志：把原程序里的界面函数换成我们自己的。只换表现，数值一律由原函数算。
#pragma once
#include <stdint.h>
#include <stdatomic.h>
#include <pthread.h>
#include "../../app/link.h"
#include "../../play/lantern/lamp.h"
#define WORLD 0x3774190
extern uint8_t *lbBase;                                   // 主程序在内存里的起点
#define AT(T,off) ((T)(lbBase+(off)))                     // 按偏移取原程序里的东西
#define CALL(R,off,...) ((R(*)(__VA_ARGS__))(lbBase+(off)))
#define VT(R,obj,slot,...) ((R(*)(__VA_ARGS__))(*(void***)(obj))[slot])
enum{NOITEM=0xe8,NOGOODS=0x6a,LB_PEOPLE=48,LB_SHIPS=100,LB_ITEMS=231,LB_HEIR=300,LB_FLEETS=69};
typedef struct{int id,sex,level,hp,hpmax,bust,sign,health,mood,own,fleet;int st[6],skill[10],base[10],item[5];char name[96],post[96],healthName[24],moodName[24],signName[24];unsigned able;}LBPerson;
typedef struct{int skill,need;char name[32],cabin[32];}LBPost;       // 船室岗位：用哪项技能、要多少
extern LBPost lbPost[21];
typedef struct{int id,type,face,group,water,food,stores,guns,marines,cargo,crew,need,cap,sailA[2],sailB[2],dur,durMax,gun,gunCount,figure;char figureName[48],name[48],typeName[48],gunName[24],where[48];struct{int id;char name[32];}goods[5];}LBShip;     // 船结构里只有 5 个货位
typedef struct{int id,kind,skill,bonus,owner;uint64_t value;char name[48],kindName[32],text[640],skillName[24],post[32],holder[96];int used;char usedAt[64];int ship;char fleet[96],dock[64];}LBItem;    // post：派在这个岗位上才生效；used：这张图用过了，1 遗迹去过 2 证挖到了，usedAt 是哪处遗迹（UTF-8）；ship：装在哪条船上的船首像，-1 不在船上；fleet：带着它的人正领着自家哪支船队在外，空的是没有，船首像是装着它的船编在哪支舰队里；dock：装着它的船停在哪座城的船坞
typedef struct{int id,leader,bust,mine,ships;char name[64],leaderName[96],where[48];struct{int type,dur,durMax,crew,cap;char name[48],typeName[48];}ship[10];}LBFleet;
typedef struct{
    int nPeople,nShips,nItems,nFleets;
    int year,month,day;uint64_t gold;
    LBPerson people[LB_PEOPLE];LBShip ships[LB_SHIPS];LBItem items[LB_ITEMS+8];LBFleet fleets[LB_FLEETS];
    int nWorn;LBItem worn[LB_ITEMS];                      // 上面这些人身上、不在 items 里的：items 只收宝物页该列的，人身上有什么要问人
    int owed;char owedTo[48];                             // 手上这件委托要交的宝物（没有是 NOITEM），和托的那座城：一进那儿的行会，原版当场收走
}LBState;
extern LBState lb;
void lb_read(void);                                       // 游戏线程上取一份快照
int lb_equip_list(int person,int slot,int *out);          // 该格可换的宝物，规则照原窗口
int lb_equip(int person,int slot,int item);               // 0 成；1 现持有者靠它任职，不能转走；2 本人靠格内那件任职，不能换下
int lb_unequip(int person,int slot);                      // 收回仓库，返回值同上
enum{LB_DEMON=0x79};int lb_unship(int item);               // 把船首像从船上拆下来，哪儿都行，不用进船厂。0 不在船上；1 收回仓库；2 是恶魔的像，拆下来就毁了
int lb_can_mount(int item);int lb_mount(int item,int ship);int lb_hull(int ship);      // 仓库里的船首像装到船上，不进船厂、不花钱，船上原有的先拆下来；船身在 rite 里是哪一号
void lb_preview(int person,int slot,int item,int *skill); // 换上后的十项技能（原函数现算，算完还原）
int lb_can_take(int item);int lb_active(int person,int slot,int item);               // 此人现任岗位能否让它生效
int lb_can_change(int person);
int lb_slot_for(int person,int item);                     // 交给此人会进哪一格；6=饰品格已满
enum{LB_QUEST,LB_ROUTE,LB_OLDMAP,LB_FLEET,LB_LOVE,LB_DUES};
int lb_original_ok(int which);                            // 原窗口此刻是否开放，条件照原菜单
void lb_original(int which,int index);                    // 打开原窗口，关掉后回来
void lb_filter(uint64_t *buttons,int32_t *stick);
int lb_touch(float x,float y,int down);int lb_holds(void);      // lb_holds：有一页翻开着、或正在画，手指按键都归它
void lb_gesture(int kinds,int row);                      // 这一页收哪些手势：1 竖拖滚列表 2 横甩翻页 4 正拿着东西拖，从屏幕左边起手也不算返回 16 上面几样都不要，只要等抬起才算点中；row 一行多高（画布单位）。进页时说一声，出页还原成 0
int lb_rolled(void);void lb_roll(int rows);
// 有一张能推拉的图（lb_gesture 带 8，页里再说图占到屏幕横着几分之几）：捏、拖、滚轮、右摇杆都攒着，页一圈来取一回。x、y 是屏幕的几分之几；x 小于 0 是照选中的那处放大
typedef struct{float grow,x,y,dx,dy;int side;}LBMap;      // side：这一拖是从图外头（右边那张纸上）起手的
void lb_map_room(float right);int lb_map_over(float x);void lb_map_grow(float by,float x,float y),lb_map_drag(float dx,float dy);int lb_map_take(LBMap *to);
void lb_spent(void);                                      // 手指这一拖已经办了事，剩下的不算，到抬手为止
void lb_let(void);                                        // 第二根手指落下：头一根这一下不算点
int lb_pump(void);                                        // 走一帧；返回 0 表示游戏要退出
unsigned lb_pad(void);                                    // 这一帧新按下的键
unsigned lb_pad_as(unsigned back);void lb_back(void);extern _Atomic int lbStroll;      // 鼠标右键，见 bridge.c
void lb_untap(float x,float y);
extern struct LBSpent{uint64_t wait,paint,worst;int pages,beats;}lbSpent;extern _Atomic uint64_t lbUpAt;      // 一班里：走帧等着的、画页的纳秒，最久一页；lbUpAt 露面的时刻。只为日志里那一行（watch.h）
int lb_tap(float *x,float *y);uint64_t lb_tap_at(void);       // 这一下是哪一刻点的（页忙着画，收到时会晚）
void lb_seed(void);                                       // 测试宿主会换成造局面的版本，平时是空函数
void logbook_install(void);
int logbook_info(void);
void lb_draw(void);                                       // 按当前状态重画
extern const char *_Atomic lbWho;extern _Atomic int lbPainting,lbStolen;extern _Atomic int lbOpen,lbStay,lbBrief;      /* lbBrief：毫秒，这一句没人点多久自己收，0 是一直等；自己收了写成 -1 */                         // lbStay：1 出港了，码头整页留着，海面直接从它化过去；2 换过场了，留下的作废；3 一句话说完，紧接着多半还有下一句，纸先不收
// 通用选择菜单（设施、功能、剧情选项、是/否……全走原程序的同一个函数）
typedef struct{int n,at,cancel,dim,talk,mid,side,own;const char *title;struct{int id,on;char text[128];}item[64];}LBMenu;   // cancel：按 B 等于选哪一项，-1 不能取消；talk：下方有对话框；mid：画面右侧没有情报栏，放正中；side：问话框的样子，-1 旁白、0 头像在左、1 头像在右；own：剧情里轮到主角开口
int logbook_title(LBMenu *m);
typedef struct{const char *age;char name[96],story[1200];int points,known,open,more,first;}LBSitter;   // 摄影沙龙里的一位。known、open：来历、另外的画买过没有；more 张，从第 first 张起
void lb_sitter(int i,LBSitter *s);int lb_sitter_buy(int i,int extra);
const char *lb_song(int i,int *ours);void lb_tune(int i),lb_noise(int i);     // 音乐厅：第几首，-1 是停
void logbook_songs(void),logbook_salon(void);int logbook_album(const unsigned char *won),logbook_album_rest(int ticks);
int logbook_menu(LBMenu *m);                              // 返回选中的 item[].id，-1 没有选
// 交易：原程序的交易对象照常建立、照常记账，只是它的窗口不上屏；买卖都翻成原窗口的按钮指令
typedef struct{int id,grade,fresh,gold;int64_t price,cost;char name[32],kindName[24];}LBHold;   // price 在此地的卖价（刚买的是买价），cost 进价，0 是战利品；gold：卖了就评得上黄金航线，有会计才算
typedef struct{int type,cargo;char name[48],typeName[48];LBHold hold[5],tray[5];}LBTradeShip;   // tray：待卖
typedef struct{int id,grade,left,rate,star,dear;int64_t price;char name[32],kindName[24];}LBWare;      // dear：自家的份额买完了，会计替你匀别家的，单价加倍（原函数 157e90）
       // rate：这类货在本地的行情 %
typedef struct{int nWares,nShips,clerk;char town[48];LBWare ware[5];LBTradeShip ship[5];int64_t gold,buy,sell,bonus;char hint[256];}LBTrade;   // clerk：有会计才看得到进价，照原规则
extern LBTrade tr;
void lb_trade_read(void);
void lb_trade_do(int ship,int cmd);                       // cmd：T_SELL+k 卖出或退货，T_BACK+k 从待卖放回，T_BUY+i 买一舱
enum{T_SELL=5,T_BACK=10,T_BUY=15};
void lb_trade_reset(void);
int lb_trade_close(int deal);                             // 1 成交 0 放弃；返回 0 表示店主没谈拢，还留在页里
void lb_own_slip(SlipAsk *to);
void logbook_rite(int hull,int item);                     // 验证台用：直接演换船首像那一幕
int lb_room(void);                                        // 眼下这座城属于哪一地，0–9，见 tavernrules.h 的 roomOf
void logbook_pinch(int id);                               // 给这一号船捏样子，捏完才回来。船厂的台子点它
void lb_craft_slip(SlipAsk *q,int id);
void logbook_crest(void);                                 // 画纹章，画完才回来。船厂的画架点它
void logbook_trade(void);
// 存档格：原程序的“选一格”函数整个换掉；读写存档、确认与提示仍是原流程
typedef struct{int slot,used,hero,power,level,cheat,year,month,day;int64_t when;char name[64],family[64],where[48];}LBSlot;   // slot：第几格，从 0 数，50 是自动存的那一份，52 是上次进港时那一份，只有这两份带游戏里的年月日；cheat：这份航程用过金手指
int logbook_slots(LBSlot *s,int n,int saving,int at);     // 返回选中的是第几行，-1 取消，-2 去看备份。玩家在里头删掉的，那一行的 used 清成 0
int lb_slot_drop(int slot);                               // 存档页上删一格，连同小账。0 删掉了
// 物价情报：哪些城市能看、看一次收多少钱、每件货的卖价买价都照原规则算
enum{LB_KINDS=19};
typedef struct{int id,area,fee,hot,here,paid;char name[48];}LBPort;    // hot：这里有几种货正流行，原来是地图上的跳动标记（148c00：两格里有几样，不管涨没涨价）；还没问世、单子上列不出来的不算；paid：这回进来已经付过钱
typedef struct{int id,stock,trend,star,held;int64_t sell,buy;char name[32];}LBQuote;   // sell：店里卖给你的价，没货为 0；trend：流行走到哪儿了，0 没有，20 起涨价，原窗口标红
typedef struct{
    int nPorts,area,town,n;char areaName[7][32];LBPort port[97];   // town：付过钱、正在看的城市，-1 还没看
    int rate[LB_KINDS],dev,arms,share[3],special[5];char kindName[LB_KINDS][24],when[LB_KINDS][40],typeName[64],mood[24],who[3][64],name[48];
    LBQuote good[LB_KINDS][12];int nGood[LB_KINDS];
}LBMarket;
extern LBMarket mk;
int lb_market_open(int town);                             // 付钱翻开这座城市的行情，这回进来付过的不再收；0 钱不够
void logbook_market(void);
// 人事甲板：岗位表、能否胜任、编制套用都调原函数，改动当场生效，照原窗口
typedef struct{int slot,duty,x,y,who,post,rats;}LBRoom;    // x、y：原窗口 1920×1080 里的位置；post：能派人的岗位；who：-1 空着
typedef struct{int hull,n,nIdle,idle[LB_PEOPLE],plan[4];char name[48],typeName[48],rats[96];LBRoom room[31];}LBDeck;   // plan：四套编制是否存过
typedef struct{int id,value,from,swap;}LBHand;             // from：现在的岗位（格号），-1 待命；swap：和这格的人对调
extern LBDeck dk;
void lb_deck_read(void);
int lb_deck_hands(int slot,LBHand *out,int max);          // 能胜任这格的人，按本事从高到低
int lb_deck_fits(int slot,int who);                       // 这人能不能去这格，原程序自己的判定
int lb_deck_put(int slot,int who);                        // who<0 是撤下
void lb_deck_plan(int plan);                              // 套用编制；前三套没存过就按原算法自动派
int lb_roster_on(void);                                  // 开战会不会自动换成“战斗”那套：存过它，又另外存过一套
void lb_deck_keep(int plan);                              // 把现在的安排存成编制
const char *lb_deck_word(int who);                        // 此人此刻会说的话
void logbook_deck(void);
// 航线图：标记、航线、归属、谁看得见谁，全部按原窗口的条件取
enum{LB_HOUSES=26};
typedef struct{int id,area,big;unsigned who;float x,y;char name[48];}LBMark;       // who：在此有份额的商会，一位一家；x、y：海图世界坐标
typedef struct{int known,told;float x,y,fog[2][4],hx,hy;char name[48];}LBSite;    // 补给村等；told：还没找到，可听人说起过，1 只说了在哪一带，2 说了名字，海图上以 hx、hy 为心圈一片；没找到的，世界图上那两块还蒙着
typedef struct{int n,a,b,t0,t1;unsigned who;float p[9][2];}LBLane;                  // a、b：两端所在海域；t0、t1：两端城市
typedef struct{int id,kind,me,order,info,seen,n,leader,bust,type[5];float x,y;int64_t in,out,put,last,due,toll;int cash;char name[64],leaderName[96],purpose[32],to[48],ship[5][48],tie[24];}LBSail;   // last：上个月结余；due、toll：独占的城市每月上缴、过河税，只有自己这支写。kind：0 敌对 1 自己 2 本商会 3 友好 4 主君 5 麾下 6 普通 7 无所属；order 能下命令；seen 行踪已知，或就在同一座城里
typedef struct{int id,known,rich,leader,bust,power[7],total,tie,love,fleets;int64_t gold;char name[64],base[48],tieName[24];}LBHouse;   // known 0 只知道根据地；tie：0 自己 1 麾下 2 主君 3 友好 4 敌对 5 普通
typedef struct{int nPorts,nLanes,nSails,start,here,me,tired,nIn[7],in[7][LB_HOUSES];char areaName[8][32];double rect[9][4];int next[7][8];LBMark port[97];LBSite site[24];LBLane lane[200];LBSail sail[LB_FLEETS];LBHouse house[LB_HOUSES];}LBChart;   // 第 8 张（7）是全世界，第 9 张（8）是我们加的太平洋；next：八个方向通往哪片海
extern LBChart ch;
void lb_chart_read(void);
typedef struct{int id,dev,arms,share[3],special[5];char name[48],typeName[64],mood[24],who[3][64],good[5][32],kind[5][24];int known,big,sea,grade[5],star[5],tone[3];}LBTown;   // tone：占份额的那三家，1 自家 2 跟我交战 0 别家；known：到过或望见过（存档里就有这一位），没有的只知道名字、方位；sea：在哪片海
typedef struct LBSeas{LBChart ch;LBTown town[97];}LBSeas;   // 海上那张航线图要的，和城里这张是同一份（core_seas）
void lb_town(int id,LBTown *t);                           // 城市概况，不收钱
void lb_card(int who);                                    // 看某人的人物页
void lb_order(int fleet);                                 // 变更命令：选命令、选目的地，条件与原窗口一致
int logbook_chart(int area,int pick);                     // pick：选一座城市，返回城市号，-1 不选
typedef struct{int to,from,code,shareFrom,shareTo,nVia,n,food,water;float p[180][2];char here[48],need[32],via[28][48];}LBVoyage;   // code 照原函数 116800：0 能走 1 缺份额或航线不通 2、3 缺人担职 4 正在走；p 是真实要走的折线
void lb_voyage(int to,LBVoyage *v);
enum{SA_DECK=8,SA_INFO,SA_CREW,SA_MENU,SA_PORT,SA_FLEET,SA_GO};
void logbook_plot(int on);int logbook_afloat(void);void logbook_drift(void);int logbook_atsea(void);int logbook_handover(int here,int *port,int *ticks);int lb_score(int here);int lb_scoreBusy(void);  // sealink.m：海上归高清海面管
int logbook_sail(int first,int *arg);                     // 自动航行选港；返回要做的事
void logbook_card(LBPerson *p);                           // 单独一张人物页
// 黄金航线、委托：都是一张海图加一块说明牌
typedef struct{int id,area;float x,y;char name[48];}LBSpot;                         // 一座城市在海图上的位置；id<0 没有
typedef struct{int id;LBSpot from,to;int64_t cost,sell,prize;char name[32];}LBGold;
typedef struct{int n,fresh;LBGold g[NOGOODS];}LBRoads;    // fresh：刚发现的，一条一页给玩家看
void logbook_roads(LBRoads *r);
typedef struct{int accept,state,goods,item,known,hand;LBSpot home,to;int64_t pay;char name[96],text[512],sea[32];}LBQuest;   // sea：讨伐海盗，他在哪片海出没，没办妥才写； accept：酒馆公会里决定接不接；state 0 待接 1 委托中 2 已达成；to：文字里点了名的城市才有；hand：找宝物的委托，交差时东西归行会，1 还没到手 2 在手上了
int logbook_quest(LBQuest *q);
// 还没办完的事：委托、奇观要的料、剧情里有人开口要的、伴侣托的、手里有图的宝物。字都是 UTF-8
enum{DUE_QUEST,DUE_WONDER,DUE_TALE_,DUE_LOVE,DUE_HUNT,DUE_MAPS,DUE_GIFT,DUE_OLDMAP,DUES_MAX=60};
typedef struct{int kind,ready,good,item,bust,have,need,days,wide;LBSpot to;char who[96],by[48],what[96],left[64],where[48],place[48],say[640];}LBDue;      // ready：现在去就能办；days 还要等几天，-1 没有期限；wide：只知道在这片海里
typedef struct{int n,heard;LBDue d[DUES_MAX];}LBDues;      // heard：光听说过、手里没图的宝物有几件
void logbook_dues(const LBDues *q);
// 分占有率给麾下，见 grantrules.h。own、his：自家、他们各占几成；most：最多能分几成；due：分了就没有了的每月上缴
enum{GRANT_STEP=10,GRANT_KEEP=10};                         // 一成一成地拨；自家至少留一成
typedef struct{LBSpot at;int own,his,most,due;}LBGrantTown;typedef struct{int house,n,towns;char name[64],mine[64];LBGrantTown c[97];}LBGrant;
int logbook_grant(const LBGrant *g,int *town,int *give);void lb_grant(int house);
// 船只详细 / 选一艘船：造船厂买卖、修理、改造，舰队里看船都走这一页
typedef struct{int choose,buy,n,at;LBShip ship[LB_SHIPS];int64_t price[LB_SHIPS];char state[LB_SHIPS][64];}LBPick;   // price<0 不谈价钱；state：系留在哪、谁当舰长
int logbook_ships(LBPick *p);                             // 返回选中的序号，-1 不选
enum{LF_SHIPS=1,LF_CARD,LF_ORDER};
int logbook_fleet(LBFleet *f,int order);                  // 单独一页舰队；返回要做的事，0 离开
// 城镇右侧情报牌
typedef struct{int good,up,fall,days;char name[32];}LBVogue;        // 正流行的一样货：价钱涨了百分之几（0 是还没涨）、是不是在往回落、大概还有几天散
typedef struct{LBTown t;int full,fleet,tired,hot,flags[3],nShips,shipType[5];float x,y;char ship[5][48];int nVogue;LBVogue vogue[2];}LBPanel;   // full：到过才有的内容；fleet：下半写舰队；flags：以此为根据地的商会有几支舰队
typedef struct{int64_t gold;int year,month,day;char mid[48];}LBStrip;   // 右上角日期条：中间写景气
void logbook_panel(const LBPanel *p);
void logbook_strip(const LBStrip *p);
// 分配水手
typedef struct{int n,total,extra;struct{int type,need,cap,crew,bust;char name[48],captain[64];}ship[5];}LBCrew;   // extra：刚招来、还没上船的
void lb_crew_auto(int how,LBCrew *c);                     // 0 重视旗舰 1 平均化 2 最低人数，照原算法
int logbook_crew(LBCrew *c);                              // 1 确定 0 不改
enum{SE_OK=1,SE_MOVE=0xe,SE_PAGE=0xf,SE_BACK=0x10};
void lb_item(LBItem *t,int id);                            // 一件宝物的名字、说明、功效
void lb_sound(int id);                                    // 原程序的界面音效，音量随游戏设置
// 广场：原程序的状态直接从视图对象读，城镇层据此换上整屏造景；不靠画面颜色，换皮不会断
typedef struct{int port,count,focus,talk,errand;int goods[5],kind[5];}LBPlaza;   // 店铺按画面从左到右；focus 1 起，5 离开，6 别的按钮，8 路人，9 寻求支持，10 发放交易品；errand：后两个按钮这会儿有没有（1、2）
int lb_plaza(LBPlaza *p);                                 // 不在广场返回 0
int lb_plaza_soon(LBPlaza *p);                            // 刚进城时算好的：这会儿去广场会摆什么店。每座城只交一回，没有返回 0
int lb_hero(void);                                        // 这一局的主角：0 拉斐尔 1 赫德拉姆 2 莉露 3 李华梅 4 佐伯 5 伍丁 6 蒂雅
// 广场的路人（brawl.h）。画面每帧来取一次，同时报第几位走完了几成（0–1），原程序的小人跟着
typedef struct{int on,serial,woman,fighter,hero;}LBPasser;   // serial 每来一个加一；出战的人和主角是原版人物编号
void lb_passer(LBPasser *p,int serial,float along);
enum{LB_MEET=1,LB_BYE,LB_OPEN,LB_FOE,LB_COME,LB_STAY,LB_WON,LB_LOST,LB_LEAVE,LB_SHUT};   // 主角走到他跟前；谈完了；要打了；他换架势；出战的人到位；等前面的演完；赢一局、输一局；收场；散了
int lb_play(void);                                       // 眼下该演哪一样，0 没有。原程序在等，演完叫一次 lb_played
void lb_played(void);
unsigned lb_top(void);                                    // 当前最上层界面的类（虚表相对主程序的偏移），没有返回 0
// 选项：声音两路与两个名字放在一页；音量当场生效
typedef struct{int on[2],level[2];char name[96],house[48];}LBOptions;   // 0 背景音乐 1 音效；level 0～7，照原窗口的八档
// 功能：日记摊开，左页是能做的事，右页是这趟航程；音量在这一页上直接调
enum{FN_SAVE,FN_LOAD,FN_END,FN_OPT,FN_MANUAL,FN_BACK,FN_NAME,FN_HOUSE,FN_KEEP,FN_CHEAT,FN_QUIT};   // 前六个是原菜单的编号；在线说明书（FN_MANUAL）只会打开厂商网页，已从页上删掉（作者 定）
typedef struct{int on[6],bust,year,month,day,at,cheats;int64_t gold;char name[96],family[64],where[48],note[128];LBOptions o;}LBFunc;
int logbook_part(int to,int over,int quit);                         // 回主菜单、退出游戏（quit）之前问要不要存档：1 是 0 否 -1 不走了。to：答“是”存到第几格，从 0 数，-1 是都满了；over：盖在日记上。见 part.h
int logbook_can_restore(void);                            // 这个外壳备份得了存档没有
void logbook_asked(void);                                       // 常有人问，见 asked.h
void logbook_keep(int restore);                                  // 存档和日志，标题页和功能页都能进，见 keep.h
int logbook_func(LBFunc *f);                              // 返回上面的编号；存、载之前不收起日记。cheats：开着几样金手指
#include "../../play/cheat/cheat.h"
void lb_volume(int which,int on,int level);
int lb_air(int set);                                      // 平时的曲子放不放，见 score.h
// 起名：船名、势力名、主人公三段姓名共用
typedef struct{const char *title;int n;struct{const char *label;char text[32];int max,must;}f[3];}LBName;   // max：最多几个字节，一个字两个
int logbook_name(LBName *n);                              // 1 定下 0 放弃
#ifdef __OBJC__
#include "pen.h"
#endif
// 生日
int logbook_birthday(int *month,int *day,const int *days,const char *(*sign)(int month,int day,int *which));   // 都从 0 数起
// 古老地图：四块残片拼一张，得到的那块背后写着一段话
typedef struct{int id,got[4],fresh,found;float x,y;char note[4][256];int plate,item;char name[48],text[640];}LBOldMap;   // fresh：刚拿到的那块，-1 没有；found：海岸已经对上；x、y 是藏宝海域的中心
void logbook_oldmap(LBOldMap *m);void lb_located(int id);
void lb_aboard(int what,int arg);int logbook_atsea(void);         // 海上翻开一页，见 watch.h
int lb_usable(int id);int lb_remedy(int id);              // 这件宝物有没有「使用」；船上的四件药和祈祷，用了返回 1
int lb_plate(int id,LBOldMap *m);void lb_plated(int item);   // 海域地图、藏宝图指着哪件宝物（plate 是图的编号，item 是宝物），0 不指什么；对上海岸后记一笔
unsigned lb_held(void);                                   // 正按着的键
extern _Atomic uint64_t lbPen;                            // 手指现在在哪：最高位是按着，低 32 位是坐标
// 传闻：听说过、还没得到的宝物，连同听来的原话
enum{LB_RUMORS=231};                                     // 宝物一共这么多件，全听说过也装得下
typedef struct{int item,area,when,n,plate,found;double x,y,rect[4];char name[48],kindName[32],areaName[32];struct{char who[48],town[48],say[300];int year,month,day;}said[3];}LBRumor;
typedef struct{int n,map,got,found;char piece[4];double x,y;LBRumor list[LB_RUMORS];}LBRumors;   // map：正在凑的古老地图，-1 没有
extern LBRumors lbRumors;
void lb_rumors(void);
// 登岸寻宝：地貌、挖到什么、势力值涨了多少、当初那句话
typedef struct{int place,map,n,fame,hull;LBItem item[3];char who[48],clue[300];int proof;char areaName[32],sayer[48],say[300];int seats,seat[7],sea[7];}LBFind;   // map：古老地图的编号，-1 是传闻里的宝物；seat sea：已经到手的霸者之证和各自的海，这一件排最后
void logbook_gift(int k,LBItem *t);                       // 剧情里的宝物卡片、得到普通物品时那句话旁边的小图：gift.h
int logbook_gain(int item,const char *how);              // 得到船首像、珍贵物品那一屏；how：原程序那句话，国标码，可以没有
#include "../../play/landmark/sights.h"
int logbook_ruin(const SVSight *p);                       // 头一回走进遗迹那一屏，见 play/landmark/plate.h
int logbook_landing(LBFind *f);void lb_fanfare(int on);   // proof：霸者之证，挖开以后接着演 relic.h 那三幕
int logbook_relics(const int *item,const int *area,int n,const char *sea,const char *name);      // 只演海图桌那一幕
int logbook_merge(LBItem *map,double x,double y);         // 合图：玩家亲手把两件小物合成这张海域地图，证埋在 x,y。规则在 merge.h
int lb_targets(char *to,int size);                        // 出海时交给海面的清单
void lb_beast(int map,int won,int ate,int gift);const char *lb_figure(void);   // 海上打过海怪之后的账
int lb_land(int what);                                    // 登岸：演三幕、按原版记账；0 程序要退出
void logbook_dirty_now(void);void logbook_dirty(void);                                 // 有东西变了，可原版的账看不出来（画了纹章）：下回停着的时候就存
int logbook_wish(void);void logbook_wished(int ok);        // 人在城里，海面那边要存一份：先问人是不是停着等点选，是就等那一帧存好
void logbook_moved(const char *save);                      // 内核起来之前：老存档的“上次出海”挪出玩家的格
enum{BOOK_FLEET=1,BOOK_SETTLE,BOOK_BEAST,BOOK_SUPPLY,BOOK_SAVE,BOOK_ROUTES,BOOK_SEAS};typedef struct{int kind,a,b,c,d;const int *types;const RulesOutcome *q;CoreSpoils *to;int result;CoreRoutes *routes;struct LBSeas *seas;}BookAsk;
void logbook_book(BookAsk *k);void logbook_booked(void);void logbook_idle(void);    // 记账的单子；手上没活时存档。bridge.c
void lb_sayWarm(void);void lb_sayNext(const int *bust,int n);      // 说话那张纸、接着要说话的人，后台先画好。say.h
void lb_tidy(void);                                        // 把解开的图都放掉，用到再解。canvas.h
void lb_rest(void);                                        // 日志页的底稿也放掉，下回翻开重开。pages.m
void logbook_tell(int kind,int port);void logbook_report(const CoreReport *r);void hunt_put(const char *text);void logbook_boot(void);void logbook_title_first(void);void logbook_ended(void);void logbook_title_here(void);void logbook_title_rush(void);int logbook_title_put(const CoreTitle *t);int logbook_dark(void);void logbook_reading(void);void logbook_street(void);void logbook_leave(void);void logbook_quit(void);int logbook_told(int set);      // 说没说过“可以自己宣战”，set 是记下
void logbook_knock(int on);void logbook_landfall(void);void logbook_frame(int draws);   // sealink.m
// 造船厂改造：在船的副本上改，造价、工期、确认、落实都调原函数；page 只管摆
enum{RF_UP=32,RF_SIDE=36,RF_GEAR=40,RF_FIGURE=44,RF_GUN=45};                  // 0–30 桅与舱室；其余是桅上加帆、船首尾与装甲、船首像、火炮
typedef struct{int id,x,y,img,can,changed,empty;char name[40];}LBPart;        // img：<100 舱室与部件图，100 起是炮，200 起是物品
typedef struct{int v,img,now,was;int64_t cost;char name[40],note[96];}LBOption;
typedef struct{int hull,n,days,mount,smith;int64_t cost,was;LBShip a,b;char name[48],typeName[48],smithName[64];LBPart part[64];}LBRefit;      // cost：真要付的；was：船匠打折以前的，smith 打几折（百分数，0 是没有）；mount：船首像落点表里的号，换了整副船壳的是 34 + 船壳号
extern LBRefit rf;
int lb_refit_options(int id,LBOption *o,int max);
const char *lb_refit_why(int id);                         // 为什么动不得；空串＝能动
void lb_refit_set(int id,int v);
void lb_refit_slip(int id,int v,SlipAsk *to);             // 这一处换成 v，整条船是什么样
void lb_refit_name(void);
int lb_refit_done(void);                                  // 走原来的付款确认；1＝已动工
void logbook_refit(void);

// 造船厂：自己的船停在船台上，买、卖、修、改、编组都对着船做
enum{LB_YARD=128,YD_FIX=0,YD_REFIT,YD_CREW,YD_CAPTAIN,YD_JOIN,YD_SAME,YD_SELL,YD_BUY,YD_ACTS};
enum{YG_DO=1,YG_ALL,YG_SQUAD,YG_NAME,YG_LOCAL};             // YG_LOCAL 起三项：组建、编组、解散地方舰队
typedef struct{int shown,on,days;int64_t pay;char why[96];}LBDeed;                // pay：卖出是到手的钱，其余是要付的；why：不能做的原因（UTF-8）
typedef struct{LBShip s;SlipAsk slip;int group,flag;char captain[64];LBDeed deed[YD_ACTS];}LBBerth;   // group：0 随行 1 停坞 2 船厂现货
typedef struct{int n,count[3],fleet,room,fixN,fixOk,smith,keeper,local[3],guild,at,act,fresh,done,sayBust;int64_t fixAll,fixWas;char town[48],keeperName[64],smithName[64],name[32],sayWho[64],say[512];LBBerth b[LB_YARD];char tick[LB_YARD];int sold;int64_t soldFor;}LBYard;   // guild：这里办地方舰队（自己家的船坞不办）：1 能带队的人和闲船都有 2 没人够统率力 3 没有闲船；smith：船匠打的折（%）；fixWas：打折前；tick：卖船那张单子上勾了哪几条；sold、soldFor：刚一起卖了几条、到手多少
extern LBYard yard;
int logbook_yard(LBYard *y);                              // 返回要做的事，0 离开；做哪艘、做什么记在 at、act
void lb_yard_say(int act);                                // 店主照原句问一声
// ---- 酒馆 ----
enum{TV_DRINK=0,TV_HER,TV_TREAT,TV_CREW,TV_PLOT,TV_LOVE,TV_CASINO,TV_ACTS,TV_LEAVE,TV_YES,TV_NO};     // 喝一杯、请女招待、请全场、募水手、拟计策
enum{TG_NEED,TG_FULL,TG_ONCE};                             // 募到能开船、募满、只募一轮
enum{TP_NONE,TP_POUR,TP_TALK,TP_GIFT};                     // 女招待在跟前：斟酒、交心、收礼
enum{LB_SAID=40};
typedef struct{char who[64],say[512];int bust,her,ask;}LBWord;
typedef struct{char who[64],text[512];int bust,side,art,dark;}LBSay;     // 弹出来的一句话。bust -1 是旁白；side：1 人在右边；art：底下是剧情插图，脸印在纸上，不站出来；dark：戏刚收场，整屏垫黑（宽屏上原程序只黑中间那块，两边的街景还亮着）
int lb_tale(void),lb_taleRush(void),lb_taleGlow(void);void lb_taleSet(int r);extern _Atomic int lbTaleLift,lbTaleTurn;extern _Atomic unsigned lbDown;      // 剧情按住跳过、快进：tale.h
void logbook_say(const LBSay *s,int (*ask)(void*),void *with,int *got);int lb_sage(int item,LBSay *q);      // 懂行的人讲一件宝物，见 hunt.h；请不到返回 0
typedef struct{LBPerson p;char say[300];int back;}LBEnlist;      // 伙伴入队：是谁、刚说的那句原话（可以没有）、是不是离开过又回来
int logbook_enlist(const LBEnlist *q);
typedef struct{int room,keeper,her,mate,tier,rich,treated,crew,need,cap,act,goal,fresh,asking,pose,more,nSaid,from,gift,shown[TV_ACTS],on[TV_ACTS];int64_t pay[TV_ACTS],cup;   // asking：1 正问一句 2 问要不要再喝一杯 3 问礼物送不送；from：眼下这件事从第几句说起；cup：再请她一杯；gift：她看中的宝物
    char town[48],keeperName[64],herName[64],mateName[64],giftName[48],why[TV_ACTS][96],love[64],loveAside[64],game[32],gameAside[64];LBWord said[LB_SAID];}LBTavern;   // love：爱情线那一行（play/tavern）；game：里头那桌赌什么（play/casino）
extern LBTavern tavern;
typedef struct{int n,wed,done[3],nShore,own;LBSpot home,to[3],shore[6];char mate[48],title[48],town[3][32],place[3][24],what[3][96],next[800];}LBLove;   // 日志里的“托付”，一位一份，字都是 UTF-8；shore 等着办婚礼时：能买下做大本营的岸，own 就是已经买下的那一处
enum{LH_FIRST=1,LH_LAST=2,LH_RAIN=4};void logbook_lamp(int town,int hero,const LampSay *say,int n,int how);void logbook_lamp_close(void);   // 地下黑市（play/lantern）：演一段。how：LH_FIRST 刚翻开 LH_LAST 演完收页 LH_RAIN 下着雨
int logbook_lamp_ware(int good,long long gold,int own);void logbook_lamp_got(int good,int own);   // 摆出那件，返回 1 买；到手那一屏。own 买了几件
extern LampSeen lbSeen;extern int lbFlag;                        // 收藏那一页：走过哪些地方；旗舰是哪艘终极船
void logbook_love(int id,int scene,int room,const char *again),logbook_love_book(LBLove *q,int n);int lb_love_ok(void);
int logbook_tavern(LBTavern *t);                          // 返回 TV_*；asking 时返回 TV_YES / TV_NO
int logbook_tavern_pick(LBTavern *t,LBMenu *m);           // 参谋那几问：在纸上选一项，返回 item[].id
// ---- 王宫、总督府；中国、朝鲜的两样都叫衙门 ----
enum{BUST_YAMEN=221};                                     // 衙门里坐堂的那位，原版没有（界面/东亚招牌/官.py）
enum{CT_SIGN=0,CT_ARMS,CT_LETTER,CT_SHOW,CT_GIFT,CT_WONDER,CT_ACTS,CT_LEAVE,CT_YES,CT_NO};     // 签合约、军事投资、递信、陈列宝物、送礼、奇观（play/landmark/wonder.h）
enum{CP_SIT,CP_GRANT,CP_GLAD,CP_NO};                       // 坐着听、当场授契、端详宝物、不准
enum{LB_SHOWN=64};
typedef struct{int room,mayor,ming,act,fresh,asking,pose,nSaid,from,full,mine,was,gain,free,parties,shut,letter,bags,home,n,nLent,at,shown[CT_ACTS],on[CT_ACTS];int64_t pay[CT_ACTS],paid;   // free：没人占的份额；shut：一定签不成；it：前 nLent 件正陈列着，其余在手上；at：选中的那件
    char town[48],lordName[64],gift[64],why[CT_ACTS][96];int rebate,get[21],cut[21][3];LBTown t;LBItem it[LB_SHOWN*2];LBWord said[LB_SAID];int wonder,wState,wStep;char wWord[64],wAside[96];}LBCourt;      // get、cut：投几袋，自家多百分之几、占份额的那三家各少百分之几（次序同 t）
extern LBCourt court;
int logbook_court(LBCourt *c);                            // 返回 CT_*；asking 时返回 CT_YES / CT_NO
// ---- 交易所、行会、旅馆、码头、广场店铺：同一种一屏，纸上一条条写着能办的事 ----
enum{HL_MART,HL_GUILD,HL_INN,HL_DOCK,HL_SHOP};
enum{GD_TAKE,GD_BUY,GD_SELL,GD_LETTER,GD_QUIT,GD_JOB};     // 行会：接一件委托、买宝物、卖宝物、送信、中断委托、看手上的委托
enum{DK_SAIL,DK_AUTO,DK_RATIO,DK_SHIPS,DK_LOAD};           // 码头：出港、自动移动、水粮比例、船坞、分配货物；ref 1 是先补足水粮
enum{HL_ROWS=80,LB_JOBS=70,HL_LEAVE=-1,HL_YES=-2,HL_NO=-3};
typedef struct{int act,ref,on;int64_t pay,earn;char name[96],note[96];}LBLine;   // note：旁注；办不到时是原因
typedef struct{int place,room,keeper,fresh,asking,pose,act,ref,nSaid,from,told,n,bags,tired,ill,mine;      // ill：旅馆，几个人带着伤
         // pose 1：事情办妥（旅馆是夜里）；told：台面上那个框正写着第几句，后头还有就按一下听下一句
    int job,jobDone,sale,nSale,saleId[3],goods,nights,slept,was;                                         // 行会：手上有委托、摆着的宝物；旅馆：住几天、住了几天、来时的疲劳
    int ratio,hold,water,food,wantW,wantF,getW,getF,part,low,days,daysFull,short_,worn,empty,nShips,shipType[5];int64_t fill,jobPay;   // 码头：水粮、补足要多少、能走几天、几艘缺人、几艘该修
    char town[48],keeperName[64],jobName[96],jobHome[48],kindName[24],ship[5][48];char hint[320];int grow[21];char next[2][200];LBCourt c;LBLine row[HL_ROWS];LBWord said[LB_SAID];}LBHall;      // hint：选单底下一句提醒，平时是空的；grow：交易所投几袋，下月初发展度到多少；next：柜台上还能多出哪样货、差什么
extern LBHall hall;
void logbook_ahead(int room,int keeper,const int *type,int n);   // 刚进城，后台先把码头要用的图解好
int logbook_hall(LBHall *h);                              // 返回第几条，HL_LEAVE 离开；asking 时返回 HL_YES / HL_NO
int logbook_hall_pick(LBHall *h,LBMenu *m);               // 接着问的几问：在纸上选一项，返回 item[].id
int logbook_hall_night(LBHall *h);                        // 住店时每过一夜画一次；返回 1 是按了键要起身
int logbook_yard_ask(LBYard *y);                          // 原程序真要问的一句，1 是

// 开新游戏：七位主角站在海图上，点开看证书，姓名、商会、生日当场改
typedef struct{int month,day,sign;char first[20],mid[20],last[20],house[24],signName[24],quip[256],about[512];}LBHero;
typedef struct{int at,view,nArts,arts[3];char artName[10][24];LBHero h[7];}LBHeroes;   // view：0 海图 1 证书 2 选擅长；arts：拉斐尔挑的三样擅长
int logbook_heroes(LBHeroes *q);                          // 0 返回 1 启程 2 改姓名 3 改商会 4 改生日
// 挑宝物
typedef struct{int mode,n,at,tab;LBItem *item;}LBGoods;     // mode：0 挑 1 买 2 卖 3 只看 4 标题里的博物馆；tab：0 全部，1～6 照原窗口的六类
int logbook_goods(LBGoods *g);                            // 返回第几件，-1 不选
// 挑人：名单先放进 lb.people；rank 是十二种排法各自的分数
typedef struct{int n,key,at,helm,fire,lead;char say[512];int rank[LB_PEOPLE][12];}LBFolk;      // helm：正给一条船挑舰长时是主角的编号，挑自己就等于换旗舰，页上要写明；别的时候 -1。fire：正挑舰长的这条船已经有舰长，可以撤下；点了撤下变 2。lead：正给地方舰队挑提督，页上写明东西跟着人走。say：刚点的那位（at）不肯去，说的话
int logbook_people(LBFolk *f);                            // 返回人物编号，-1 不选
// 编组船队：in 是船队次序，out 是停在港里的，都指向 ship[]
typedef struct{int mode,was,n,m,in[5],out[LB_SHIPS+5];const char *title;char fleet[64],town[48];LBShip ship[LB_SHIPS+5];}LBSquad;   // mode：0 换船 1 换次序 2 地方舰队；was：原来的旗舰是哪艘，-1 不管
int logbook_squad(LBSquad *q);                            // 0 不改 1 定下 2 去分配水手
// 分配货物
typedef struct{uint8_t raw[16];int id,grade;int64_t cost;char name[32],kindName[24];}LBCase;
typedef struct{int kind,n,tow;LBCase none,pool[25];struct{int type,cargo;char name[48],typeName[48];LBCase hold[5];}ship[5];}LBLoad;   // kind：1 刚得来的货 2 在广场发样品 3 打赢后从俘来的船上搬的；tow：拖着的船还装得下几舱
int logbook_load(LBLoad *q);                              // 1 定下 0 不改

#include "packs.h"
extern LBWatch lbWatchNow;                                // 海面递来的一班，见 watch.h
