// 规则内核对外的唯一接口：读状态、下指令、收事件。日期、钱货、船队、人物、剧情、骰子、存档只在内核里。
// 内核在自己的线程上跑原程序；这里的函数都在主线程调，不等人：指令排队办，办完状态整份换新，再报事件。
// 每一项从原程序哪里来，见 交接/接口.md。C、C++、Objective-C 都能包含。
#pragma once
#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
enum{RULES_FLEET=5,RULES_PORTS=97,RULES_SITES=121,RULES_HANDS=32,RULES_TROVES=232,RULES_WHALE=62};   // 一队最多几条船；城；城加补给村；旗舰舱位；宝物加一张古老地图；白鲸的舰队号

// ---------- 状态 ----------
typedef struct{
    int id,type,hp,hpMax,crew,need,cap,water,food,stores,gun,banks,flags,figure,mast[3];   // type 0–33；flags、mast 的位照 gunnery101.h 的 Fit103；figure 13 是没有船首像
    char name[40];                                         // 船名
    int captain,gunnery,fight,luck,steer,lead;                        // 谁管这条船，-1 没有；开战时用的炮术、裸剑术、运气，旗舰另有舵手的本事 steer；lead 是船上起火时管扑火那位的统率力。照原程序取人
    int order;                                             // 上一仗布阵时给她定的打法，0 没定过，见 order_pack
}RulesShip;                                                // 我方、敌方、友军、路过的，都是原程序里那条真船
typedef struct{
    int id,bust,berth,post;                                // 原版人物编号；像号；旗舰舱位 0–31，-1 不在舱位上；岗位：0 没有 1 了望手 2 甲板主管 7 冲锋队长
    int hp,hpMax,health,quick,levels;                      // health：0 健康 1 疲劳 2 轻伤 3 重伤 4 濒死 5 疾病；quick 裸运气；levels 两种等级之和
    int sword[6],lead[6],aim[6];                           // 剑术、统率力、命中力在六种伤病下各是多少，含随身物
    int nerve,dazed[6];                                    // 战斗等级，头一回挨炮扛不扛得住；吓懵了（心情 5）以后的剑术
    char name[96];
}RulesPerson;
typedef struct{
    int id;double dx,dy;                                   // 舰队号；离我方多远，原版单位，从最近一张 rules_sail 的位置量
    int port,way,prey,crest,fatigue;                       // 母港；提督的打法、先打谁；商会×2，主舰队不加、别的加 1，没有商会 -1；疲劳
    char house[48];RulesPerson lord;                       // 商会名；提督
    int nShips;RulesShip ship[RULES_FLEET];                // 头一艘是旗舰
}RulesFleet;
typedef struct{int id;double x,y,w,h;int beast;}RulesTrove;   // 宝物 0–230，古老地图 1000 起；原版单位；w、h 半宽半高，0 是一个点；beast：守着的海怪 0xca–0xcd，0 没有
enum{RULES_TITLE,RULES_TOWN,RULES_SEA};
typedef struct{
    unsigned done;                                         // 办完的最后一张指令
    int where,port;                                        // 此刻在哪：RULES_*；城里是所在城，海上是出发的那座城，-1 没有
    int date;int64_t gold;int fatigue;                     // date 半小时一格
    int me,nHands;RulesPerson hand[RULES_HANDS];           // 旗舰上的人；me 是主角在里面的序号
    char house[48];
    int nShips;RulesShip ship[RULES_FLEET];
    double x,y,course;                                     // 海面最近一次交来的位置和航向
    uint8_t seen[RULES_SITES];                             // 海图上已经找到的城和村
    struct{int port,repair,hire,room,lack;}moored;         // 停靠在哪座港，-1 没有停靠；全队修好、募集一次各要多少钱，-1 是本港办不了；还能住几人；开船还缺几人
    struct{int plate,place,focus,leaving;}town;            // 城里：城镇底图第几张；停在哪座建筑；街上的焦点，-1 没有；刚选中一座正在进去
    int event,eventFrom;                                   // 海上正有什么事（原版事件号，0x1b 没有）、从哪一格起
    int nPerils;struct{int kind;double dx,dy;}peril[6];    // 气泡、龙卷风、漩涡、暗礁
    bool whale;double whaleX,whaleY;                       // 白鲸，离我方多远
    int nPass;RulesFleet pass[3];                          // 望得见的别家船队
    struct{int port,arms,nerve;}fort;                      // 最近的敌港：城号，-1 没有；武装；守军硬气
    int reach,nTroves;RulesTrove trove[RULES_TROVES];      // 探索半径；听说过、还没到手的
    int trophies;bool idol;                                // 打赢过的海怪，按位；白鲸像还没主
    float loud;                                            // 日记页「音效」的音量 0–1
    struct{int64_t gold;int casks,joined,exp;bool wiped,gift;}spoils;   // 上一仗的所得：钱、水粮桶数、入伙的水手、打海怪的经验；全军覆没；得了白鲸像
}RulesView;
const RulesView *rules_view(void);                         // 整份只读，到下一次 rules_next 之前不变，别存指针

// ---------- 事件 ----------
enum{FIGHT_FLEET,FIGHT_BEAST,FIGHT_FORT};
typedef struct{
    int kind;RulesFleet foe,ally;                          // ally.nShips 为 0 是没有友军；打海怪、打港口时 foe 不用
    int beast,trove;char figure[48];                       // 哪种海怪；它守着的那件，-1 是随机撞见的；我方旗舰的船首像，可能被它咬掉
    int port,arms,nerve;
}RulesFight;
enum{
    RULES_NONE,
    RULES_TO_SEA,                                          // 到了海上：出港、续航、退回上次出海
    RULES_TO_TITLE,                                        // 回到标题：没有场景，只有页面
    RULES_TO_TOWN,                                         // 进了城：rules_enter 办完，或剧情把人带进去
    RULES_TO_FIGHT,                                        // 要打仗，fight 到 rules_settle 为止有效
    RULES_PAGE,                                            // 对话、插图、日志页、登岸：up 1 摆上来 0 收走
    RULES_QUIT,
};
typedef struct{int kind,up;const RulesFight *fight;}RulesEvent;
RulesEvent rules_next(void);                               // 应用外壳每帧取到 RULES_NONE 为止，场景不调

// ---------- 指令 ----------
// 返回指令号，rules_view()->done 不小于它就是办完了。办的途中原程序可能说话（RULES_PAGE），玩家答完才算完。
unsigned rules_sail(int ticks,double x,double y,double course,bool shore);   // 船走了几个半小时、到了哪、朝哪；shore 岸在 48 原版单位以内。上一张没办完就先攒着
unsigned rules_seen(int site);                             // 海图上找到一处
unsigned rules_explore(void);                              // 派人上岸探索
unsigned rules_land(int trove);                            // 放小艇登岸寻宝
unsigned rules_village(void);                              // 靠近的村庄再问一次停不停
unsigned rules_chase(int fleet);                           // 追上去先动手；RULES_WHALE 是白鲸
unsigned rules_beast(int trove);                           // 迎战守宝的海怪
unsigned rules_fort(int port);                             // 进了敌港炮台的射程
unsigned rules_moor(int port);                             // 抛锚停靠，没进城
unsigned rules_repair(void);                               // 停靠时全队修好，过一天
unsigned rules_hire(void);                                 // 停靠时募集一次
unsigned rules_unmoor(void);                               // 不进城直接离港，水粮照价补到半舱
unsigned rules_enter(int port);                            // 进城
unsigned rules_info(void);                                 // 摊开航海日志：人物、宝物、船队，道具也在这里用
unsigned rules_title(void);                                // 收起这趟航程回标题，从那里开新航程或读档，不用重启应用

// 打完一仗交回的结果。mine、foe、ally 的次序和开战时一样。打海怪、打港口时 foe[0] 是它，hp 是剩下的耐久或武装
enum{FIGHT_WON,FIGHT_LOST,FIGHT_LEFT,FIGHT_FLED};           // 敌旗舰拿下或击沉；我旗舰没了；我方脱离；敌旗舰走脱
enum{SHIP_AFLOAT,SHIP_SUNK,SHIP_TAKEN,SHIP_AWAY};
typedef struct{int fate,hp,hpMax,crew,hits,tells,sunk,aided,order;}RulesEnd;   // aided 是友军俘下的，不填就算玩家俘的：只有拖船和挑货分，赔偿金、战利品的钱、水粮、俘虏不分（原版 dff90 不看）。hits 打中几轮、tells 其中重炮、sunk 击沉几条：原程序照这个给经验。海怪的 hits 是咬了几口
// order：这一仗布阵时签的打法，0 是没布过阵（海怪、友军、没上阵的），账上照旧。way 同 tactics111.h：-1 跟着旗舰 0 散开打 1 贴上去 3 打了就退；prey 0 敌旗舰 1 最弱的 2 最近的
static inline int order_pack(int way,int prey){return (way+2)|(prey+1)<<4;}
static inline int order_way(int v){return (v&15)-2;}static inline int order_prey(int v){return (v>>4)-1;}
static inline bool order_sound(int v){const int w=order_way(v),p=order_prey(v);return !v||((w==-1||w==0||w==1||w==3)&&p>=0&&p<=2);}
typedef struct{int id,hp,health,dazed;}RulesHurt;          // dazed 1 吓懵了，心情变成混乱
typedef struct{
    int result;RulesEnd mine[RULES_FLEET],foe[RULES_FLEET],ally[RULES_FLEET];
    int duels;                                             // 这一仗里玩家自己打了几场单挑
    int prisoners,tired[2];                                // 俘来的船上有多少水手；单挑输了添的疲劳，0 我方 1 敌方
    int nHurts;RulesHurt hurt[RULES_HANDS+1];              // 单挑过的人现在怎样
    bool sniped;                                           // 敌旗舰是了望手狙击拿下的，甲板主管另得经验
    bool eaten,gone;                                       // 海怪：咬掉了船首像；白鲸自己走了
}RulesOutcome;
unsigned rules_settle(const RulesOutcome*);                // 除名、战利品、经验、份额、剧情都由内核办，结果在 spoils

// ---------- 声音 ----------
enum{MUSIC_SAIL,MUSIC_FIGHT,MUSIC_HUSH,MUSIC_WON};         // 航行；海战；胜负已分，曲子停；战报上的号角
void rules_music(int what,bool mute);

// ---------- 只给应用外壳 ----------
void rules_start(const char *saves);                       // 存档目录：有档就接着最近的一格，没有就停在标题
void rules_hold(uint32_t buttons);                         // 页面摆着时的输入：按着的键（原程序的键位）
void rules_touch(float x,float y,bool down);               // 从中间那块 1920×1080 的左上角量，外壳换算好。会超出那一块：只有我们自己的整页认，原程序收不到
#ifdef __cplusplus
}
#endif
