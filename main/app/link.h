// 海面和规则内核在同一个程序里，两边只通过这几个函数说话。内核（原程序）在自己的线程上跑，海面这一侧全在主线程调，谁也不等谁。
// 海面递指令，内核办完报消息；账本只有内核那一份，海面看的是它的快照。
// 实现在 ui/logbook/sealink.m（指令、消息、清单）和 towns/host/front.m（起内核、画面、按键）。C、C++、Objective-C 都能包含。
#pragma once
extern _Atomic unsigned long long streetAt;               // 街上正停着等玩家选店，每拍记一次时刻（ui/logbook/ledger.h 的 streetBeat）；演着戏、翻着页、在店里都不记
int town_rack(int n);                                      // M、U、L、Esc：城里底条的航线图、甲板、情报、功能，和海上同一套键（compose.inc）
// 海图的推拉：城里的航线图（ui/logbook/chart.h）、海上那张（coasts/sailing/source）同一套手感，数只写在这里
#define CHART_ZOOM 3.f                                    // 最多放大几倍
#define CHART_WHEEL(dy,fine) expf(fminf(.5f,fmaxf(-.5f,(float)(dy)*((fine)?.006f:.144f))))      // 滚轮、触控板滚一下放大几倍；fine：按像素给的
#define CHART_STICK(y,dt) expf((y)*fabsf(y)*2.2f*(dt))      // 手柄右摇杆推着 dt 秒
// 船、一处地方在哪片海，海上的航线图、城里的势力图、功能页都照这一处算。七片海的框 r（左上右下，原版世界坐标）有好些叠着；原函数 111230 按固定的次序取头一个，热那亚外海算北海、马六甲外海算印度洋、蒙巴萨外海算印度洋（内测 某位玩家）。
// 叠着的地方看最近的那座港归哪片：和从各港沿水漫开的结果对过，两万格里只差正中间两头一样远的两百来格（coasts/sailing/qa/航行/认海.cpp）。port 是 97 座港的位置，home 各归哪片；都不在是 7
static inline int sea_here(double x,double y,const double (*r)[4],const double (*port)[2],const signed char *home){
    static const int T[7]={0,1,3,2,4,5,6};int in=0,one=7;for(int k=6;k>=0;k--){const double *q=r[T[k]];if(x>=q[0]&&x<q[2]&&y>=q[1]&&y<q[3])in|=1<<T[k],one=T[k];}
    if(!(in&(in-1)))return one;double least=1e18;for(int i=0;i<97;i++)if(home[i]>=0&&home[i]<7&&in>>home[i]&1){const double dx=port[i][0]-x,dy=port[i][1]-y,d=dx*dx+dy*dy;if(d<least)least=d,one=home[i];}return one;
}
int town_key(int n);                                       // 数字键 1～9：替玩家点那块招牌，进门照原来那一套。没有这块牌子、街上没在等人，还回 0（towns/host/compose.inc）
#include <stdint.h>
#include <stdbool.h>
#include "rules.h"
#ifdef __cplusplus
extern "C" {
#endif
// ---------- 海面 → 内核 ----------
typedef struct{int ticks,x,y,what,arg,arg2,arg3;char more[512],place[32];int near,site,sx,sy,seen,sails,leapt,own,glide;}LBWatch;   // 一班，见 ui/logbook/watch.h。place：最近一处我们加在海图上的站，site 是它的号，sx、sy 是村子的位置；near：船在哪处补给站跟前，0 没有；seen：刚看过哪几张全幅画，低七位是落成的奇观，第 8 位起是名胜；leapt：刚瞬间移动过来；own：玩家自己掌着舵，不是照航线自动走；glide：正照航线自动走
void core_boot(const char *saves,bool title);              // 起内核，整个程序只起一次。saves 是存档目录：读最近存的那一份，船在海上，睡下等着。title：还没有存档，停在标题让玩家选主角
// ---------- 标题 ----------
// 标题是活的：底下是大洋上开着的船，logo 和选单由海面画。内核到了标题报 CORE_TITLE，等海面说画面备好了（core_curtain）才出声、给出选单；选中以后它的下一页画好了报 CORE_SHOWN
typedef struct{int up,n,at;struct{int id,on;char name[48];}item[12];char note[160],fresh[3][168],version[16];}CoreTitle;   // up：正等人选；at：光标在第几项；note：右上角小钮底下那句话；fresh：“有新版了”那张纸摊开着时，写在上头的几条；version：角上那行版号，自己编的包是空的
void core_curtain(void);
void core_title(CoreTitle *to);
void core_pick(int i);                               // 点了第几项
enum{CORE_TITLE=16};
void core_enter(int port,int ticks);                       // 进这座港；上次交班以后又过了几个半小时
void core_land(int trove,int ticks);                       // 放小艇登岸，找这一处
enum{LAND_GIFT=-7,LAND_HOME=-32};                          // core_land 也收这些号：LAND_GIFT 不登岸，画面交回来演刚得的那件东西；LAND_HOME-k 船停在大本营，上岸进 k 号店（1 交易所 2 造船厂 4 酒馆 8 旅馆），出了店再睡下，CORE_ASLEEP 的 port 是 -1。停在大本营歇着的那一班，arg 也填 LAND_HOME
void core_watch(const LBWatch *w);                         // 值一班
bool core_pen(int finger,int kind,float x,float y,float force,double t);   // 手机：画纹章那一页开着时，每根手指、每个点都直接给它；还回 false 是没开着。kind 1 按下 2 移动 3 抬起 5 被系统收走，0 只问开着没有，x、y 是画面的几分之几
void core_catch(void (*left)(char how));                    // 日志一开就叫：崩了写得出崩在哪，正常退出时回叫 left('Q')（app/box.h）
void core_door(void *go,void *bags,void *restore,void *can,const char *version);      // “存档和日志”那一页要的几样（carry_do.h 的四个函数）和写在页上的版本；没给就不出这一页
void core_photos(void *pick,void *give);      // 捏船的“收图纸”“晒船图”、画架的“收纹章”“晒纹章”：pick 是 void(^then)(NSString *path)，挑一张图，抄到 path 交回来，没挑回 nil；give 是 (NSString *path, void(^then)(NSString *words))，把图交到玩家手上。都在主线程叫。没给就不出这两个钮
void core_fresh(void *get,void *open,const char *who);      // “有新版”要的两样（fresh_do.h）和这是哪个平台（fresh.h）；没给就不查
void core_away(bool away);                                 // 手机：退到后台就停声、停画、停钟，回来接着（系统不许后台用显卡）。电脑上不用
void core_reload(void);                                    // 全军覆没：从上次出海那一份重来，还是船在海上
// ---------- 账本 ----------
// 钱、日期、疲劳、每条船的耐久水手粮水，只在内核里。每办完一件事内核换一份快照；海面想改账，只能递下面这几张单子
typedef struct{
    unsigned seq;                                          // 第几份快照，0 是内核还没起来
    unsigned life;                                         // 这份账是第几位主人：读一份档、回一次标题就换。和手上那片海的对不上，海面就停下来不判、不记，照新账另造一片（course.h）
    int date;int64_t gold;int fatigue;                     // date 半小时一格
    int port;double x,y;                                   // 在哪座城，或者上次离开的是哪座；船队在哪，原版单位
    int blind;                                             // 日志上写不写经纬度，照 c9260：0 写；1 没派测量员；2 派了，测量术没过两百，又出了海图上的七片海
    int helm;                                              // 赶路的本事：三名操帆手、舵手的驾驶，加测量员的测量（57580）
    int reach;                                             // 了望看得多远，原版单位（dac30）：近到这么多就算发现那座港
    int bust,lookout;char name[96],house[48];              // 主角的像号、名字、商会；狙击用的了望手命中力，0 没有
    int nShips;RulesShip ship[RULES_FLEET];                // 按编队次序，头一艘是旗舰
    int nTows;RulesShip tow[2];                            // 俘来拖着走的：一共几条，头两条的样子。进了有造船厂的城就停进船坞，不在这儿了
    unsigned known;                                        // 补给站发现过没有，从第 97 处起一处一位。没发现的海图上不画
    bool homeCall;                                         // 推门进家之前内核有戏要演：婚礼、最后一桌
    bool homeTable;                                        // 最后一桌打过了，屋里那张桌子随时能再开
    int homeGift;char homeMate[32];                        // 架子上哪件跟着伴侣走了（位子＋1，0 没有）、伴侣叫什么
    int homeLevel,homeOwed,homeHave,homeDev,homeArms;char homeName[32];     // 大本营盖到第几级、税箱里多少、架子上摆得出哪几件（位子同 play/homeport/guests.h）、发展度、武装度、城名
    struct{int item,day;char sea[24],name[64];}proof[7];  // 七片海的霸者之证：到手的是几号宝物＋1、第几天得的（0 没记下），没到手的只有海名
    struct{int state,left;float part;}wonder[9];           // 七座奇观、两条运河：到哪一步（wonders.h 的 WS_*）、还要盖几天、盖到几成
    unsigned sights;                                       // 名胜望见过哪几处，一处一位，次序同 play/landmark/sights.h
    int far,deep;                                          // 天涯、太平洋两条线走到哪一步，见 play/lantern/lamp.h 的 FAR_*、DEEP_*
    bool stars;                                            // 有牵星板：没去过的名胜、遗迹，海图上也标出来
    int home;                                              // 大本营在哪一处＋1（次序同 play/homeport/swap.h 的 HP_LIKE），0 还没有
    struct{bool open,ours,met,big;signed char ruin,sea;uint16_t grown,arms;}town[97];   // met：到过或望见过；big：大港，没到过也认得；sea：在哪片海（0–6）； ruin：城里那处遗迹看过了，是第几处（play/landmark/ruins.h），没有是 -1；开港了没有（剧情会开，没开的城靠不了、海图上没有）；有没有自家份额；发展度、武装度
    int duels;                                             // 这一局自己打过几场单挑
    unsigned cheats;                                       // 开着哪几样金手指，一样一位（play/cheat/cheat.h 的 CH_*）
}CoreBooks;
void core_books(CoreBooks *to);                            // 抄一份最新的
void core_course(unsigned life,const char *text);          // 船怎么停、发现过哪些港（ledger.inc 的 page103），跟着每一格存。life 不是眼下这份账的就不收
char *core_course_kept(void);                              // 刚读的那份档里的，用完 free；没有是 NULL
typedef struct{int64_t gold,extra,paid;int casks,joined,saved[5],towed;bool wiped;}CoreSpoils;   // paid 国家的赔偿金；towed 敌方第几条拖走了，按位；缴获的钱，extra 是里头珍宝多带来的；saved 每条船靠手镯保下几个人，次序同 mine；补进的水粮桶数；入伙的俘虏；全军覆没，账没动，等 core_reload
// 下面几张当场办完才返回：内核睡着时不到一帧。它不在（没起来、在城里、正在说话）就不办，返回 false
bool core_fleet(const int *types,int n);                   // 新航程：开局那条船换成这几型，照标准图纸造，水手配到够开船，水粮各半舱
bool core_settle(int foe,const RulesOutcome *q,CoreSpoils *to);   // 打完一仗。foe 是对手的舰队号，-1 是海怪或港口。只记账，不说话；战功、交情、剧情随后由 what 2、7 那一班办
bool core_beast(int map,bool won,bool ate,bool gift);      // 打过海怪：哪张图（负数是随机撞见的那一种），经验、船首像、白鲸像
int core_unmoor(int port);                                 // 没进城直接离港：水粮照价补到半舱，返回付了多少，-1 是不用补；随后存一份“上次出海”
enum{ROUTE_OPEN,ROUTE_NONE,ROUTE_NO_CAPTAIN,ROUTE_NO_SURVEYOR};      // 原函数 116800 的返回值
typedef struct{signed char code[97];unsigned char n[97],leg[97][28];char say[4][160];int crew;}CoreRoutes;   // 从一座城出发，海图上选别的城能不能自动航行；能走的依次停哪几座，末一个是终点；走不通时船上的人怎么说。crew：缺舰长、缺测量员就是那个号，和去哪儿没关系，名胜奇观只看这一条
bool core_routes(int from,CoreRoutes *to);                 // 门槛照原版：舰长、测量员都在岗，起点、终点和沿途都有自家份额
struct LBSeas;bool core_seas(struct LBSeas *to);            // 海图摊开时抄一份：哪些港露面、各港的份额、航线、没探明的地方，和城里那张势力图同一份（ui/logbook/bridge.h）
int core_plot(void);                                       // 码头点的是“自动移动”：出了港要替玩家摊开海图选城。只答一次“是”
bool core_save(void);                                      // 存一份，退出前用。没存成是 false
// ---------- 内核 → 海面 ----------
enum{CORE_NONE,CORE_LEAVING,CORE_ASLEEP,CORE_REPLY,CORE_SHOWN,CORE_QUIT,CORE_LOADING,CORE_QUAY,CORE_UNSAVED,CORE_ENDED};   // 码头点了出港，城已经放掉，还没走成；睡下了；一班值完，回条写好了；城里的画面出来了，可以摆上来；内核自己结束了；在海上读了别的档，正在换过去
typedef struct{int kind,port;}CoreNews;                    // CORE_ENDED：玩家在海上答过要不要存档，回主菜单了。CORE_UNSAVED：自己存的那一份没写成（port 2 是空间满了，1 是别的；0 是又存上了）。CORE_QUAY：码头页翻开了（port 1）、没出港就合上了（0），海面先造起来等着。port：睡下时船从哪座城出来，-1 是一直在海上（刚起来、刚重来）
CoreNews core_news(void);                                  // 取一条，没有是 CORE_NONE
bool core_stranded(bool seen);                             // 交班的保底，每拍问一次，seen 是街景露面了没有：内核上岸 5 秒了还没露面，就把断在哪一环、停在哪一屏写成红字，返回 true，该自己把街景摆上来
// ---------- 值完一班的回条 ----------
enum{SAIL_FOE,SAIL_ALLY,SAIL_PASS};                        // 要打的；赶来助战的；附近路过的
// 和我们的八种关系，分法和次序照原版那八只小船（RouteMkr 4–11，原函数 4d3f0 的返回值）。交战朱红、自己靛青，跟海战的旗号同一个颜色（insignia.inc 的 warCloth）；本商会浅靛、同盟青绿，都归在自家这一边又分得开；主君橙、麾下紫、普通白、海盗黑照原版。势力图、海上的小海图同用这一张
static const unsigned TIE_INK[8]={0xcb342a,0x286e7a,0x86c5cf,0x2f9a6e,0xe8851c,0x8a4fb0,0xf4f1e8,0x17130f};
typedef struct{int as,kind,tie,tale,now,pace;char hail[768];RulesFleet fleet;}CoreSail;   // pace 眼下半小时走几个原版单位，原函数 57580 按她自己的船、人、风向算的，不在原版船队表里的是 0；kind 0 敌对，碰上就打；tale 剧情引出来的仗，敌人不会被吓逃；now 剧情说好当场就打的，一露面就接战；hail 了望手怎么喊，方位留着 %s。fleet 里 port 是出发港，lord.id -1 没有提督，每条船都是原程序里那条真船
typedef struct{
    char omen[32];                                         // 正闹着什么，原版侧栏上的叫法，没有事是空的
    int event,eventFrom;                                   // 海上正有什么事（原版事件号，0x1b 没有）、从哪一格起
    int nSouls,hero;RulesPerson soul[RULES_HANDS+1];       // 我方旗舰上的人；主角是几号
    int nSails;CoreSail sail[4];
    int leave,leaveTo;                                     // what 16 问的结果：1 可以打 2 不打，0 没问；问的是哪支船队
    int nPerils;struct{int kind;double dx,dy;}peril[6];    // 气泡、龙卷风、漩涡、暗礁，离我方多远，原版单位
    bool whale;double whaleX,whaleY;
    int beast,dock;                                        // 撞见的海怪，0 没有；剧情把人带进哪座城，-1 没有
    int roster;                                            // 1 开战换上了“战斗”那套编制，2 打完换回来了，0 没动
    struct{int port,arms,nerve;bool open;}fort;            // 最近的敌港，-1 没有；武装；守军硬气；它开火了
}CoreReport;
bool core_report(CoreReport *to);                          // 取走最近一张，没有是 false
// ---------- 要找的宝物 ----------
char *core_hunt(void);                                     // 抄一份，用完 free，没有是 NULL。内核出海时整张换新，格式见 hunt.inc 的 readTroves
// ---------- 随手看的几个数 ----------
enum{SEA_SAIL,SEA_FIGHT,SEA_HUSH,SEA_WON};                 // 航行；海战；胜负已分，曲子停；战报上号角响过
typedef struct{
    volatile uint32_t up;                                  // 内核写：海上有对话、插图、日志要给人看
    volatile uint32_t loud;                                // 内核写：日记页「音效」的音量，千分之几；海面自己的炮声、纸声跟着它
    volatile uint32_t tune;                                // 内核写：日记页「背景音乐」的音量，千分之几。关了音乐，海声就放开些
    volatile uint32_t hide;                                // 内核写：海上那一层眼下是一整页，处处不透，底下的海看不见，不用画。要揭开时先清掉
    volatile uint32_t rest;                                // 海面写：正因为 hide 停着没画；重新画出一张、上了屏才清掉。揭页的等它清掉再揭，免得露一格旧的
    volatile uint32_t lamp;                                // 海面写：上岸时地下黑市的暗号对上了，城号＋1；内核看过就清掉
    volatile uint32_t scene,port,mute;                     // 海面写：此刻在做什么（SEA_*）；最近离开的城＋1，0 还没说，98 没有离开过哪座城；海战里按了 M。音乐归内核放，见 score.h
}CoreAir;
extern CoreAir coreAir;
// 平常航行的海声，海面每拍写，出声那边照着跟（coasts/sailing/sounds/murmur.h）。都是乘在素材上的响度，0 是没有
typedef struct{
    volatile float bow,surf,wind;                          // 船头浪和船边的水；拍岸；风
    volatile float far;                                    // 镜头升得多高，0–1：越高水声越闷
    volatile float creak,groan,gull;                       // 船身吱呀有多勤、多响；海鸥多响
    volatile uint32_t beat;                                // 写一回加一，停了就淡掉
}CoreMurmur;
extern CoreMurmur coreMurmur;
// ---------- 升级 ----------
typedef struct{int bust,level,gain[6];char name[64],what[6][16];}CoreRisen;      // 谁、几级、涨了哪几样各多少。内核记下，窗口最上头那一层来取（ui/logbook/risen.h、risen.inc）
int core_risen(CoreRisen *to,int most);
int core_risen_left(void);
int core_risen_drop(void);
int core_risen_street(void);
// ---------- 还没办完的事 ----------
int core_due(int *ready);                                  // 手上几件，ready 其中几件去了就能办（ui/logbook/duerules.h）
void core_due_open(void);                                  // 街上停着时翻开那一页；海上走 openPage:24
int core_rack(int n,float *x,float *y);                    // 城里底条第几格的正上方，占屏幕几分之几；这会儿没有底条回 0
void core_due_box(float x,float y,float w,float h);        // 城里那张签摆在哪，占屏幕几分之几，左上角起；w 是 0 就是没挂。点在上头的不往下传
bool core_murmur(const char *pack);                         // 装上那一份录音，缺了返回 false；NULL 是放掉。出了海才装，进城放掉
void core_stir(void);                                      // scene、port、mute 改过了：内核平时一直睡，不叫它不会来看
double core_awake(void);                                   // 在海上醒了几秒，睡着是 0
// ---------- 船台上的船 ----------
// 船厂和改造页上的整条船由海面那边画：和海上同一套船模、同一份着色。程序一开海面就交来这两个函数，内核在自己的线程上叫
enum{SLIP_WHOLE,SLIP_BOW,SLIP_STERN,SLIP_SIDE,SLIP_GUNS,SLIP_FIGURE,SLIP_MAST};          // 看哪一处；SLIP_MAST 起是三根桅
typedef struct{
    int type,gun,banks,flags,figure,mast[3];               // 同 RulesShip；mast[0] 填 -1 就照这一型出厂的装配
    float time;                                            // 0 定在一刻，换件转身只有该变的变；大于 0 是第几秒，每张往后走一点，帆和旗就真的在飘
    int afloat;                                            // 停在水上：不画墩木和影子，水线以下不要
    float turn,unit,x,y;                                   // 船头朝哪，弧度；一个设计单位几个点；龙骨墩落地处在画上的哪一点
    unsigned crest;                                        // 自己的船填 1，画的时候换成纹章的序号，纹章改了就会重画；船厂现货填 0，不带纹章
    float room;                                            // 落地处往上最多占几个点高，桅高的船自己缩小些；0 不管
    int look;float close,near,lookX,lookY;                 // 看哪一处；凑近了几成，0–1；凑到头放大几倍；那一处落在画上的哪一点
    unsigned craft;                                        // 玩家捏的船：船号加一，再加 256 乘第几版图纸；0 不是
    float reef,top,slack;                                  // 下层帆收起几成，上层帆和三角帆收起几成，帆瘪几成；都是 0 就是满帆
}SlipAsk;
typedef struct{const void *(*paint)(const SlipAsk *q,int w,int h);void (*clear)(void),(*rest)(void);int (*badge)(float at[4]);}SlipYard;   // badge 紧跟在 paint 后面问：刚画的那张上，最大又没被挡住的横帆（没有横帆就挑别的）的纹章圆心 x、y，横着、竖着的半径，都是画上的点，鼓风和转角算在内；帆都侧对着人、或者找不到，还回 0。
                                                          // paint 返回 w×h 个点，预乘的 RGBA，下次画以前有效，画不出来是 NULL；clear 看完了，全放掉；rest 停着不动了，画完就没用的先放掉，那些点还在
void core_slipway(SlipYard y);
// ---------- 画面和输入 ----------
#ifdef __OBJC__
#if TARGET_OS_IPHONE
@class UIView;typedef UIView CorePane;
#else
@class NSView;typedef NSView CorePane;
#endif
// 系统画图有个毛病：两条线程同时画带抗锯齿的半透明纯色，颜色会互相串（重现程序在 交接/未完/城镇/串色.m）。海面的仪表、城里的页面各排各的队，
// 队列都从这里领，归到同一条上落笔，就不会同时画。在上面画着的时候别去等另一条领来的队列，会等死
dispatch_queue_t core_brush(const char *name);
CorePane *core_street(void);                               // 城里，不透明，铺满窗口
CorePane *core_sheet(void);                                // 海上摊开的对话和整页，透明底子。两块都由海面摆进自己的窗口，露面时让它当第一响应者，键和点击它自己收
#endif
#ifdef __cplusplus
}
#endif
