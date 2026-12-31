// 高清海面上的操作界面，与城里的「航海手记」共用同一套构件（main/ui/logbook）。
// 这里只有数据和画图的入口：航行程序把看得见的数填进来，instruments.m 负责画，hud.inc 负责摆进图层。
#pragma once
#include <CoreGraphics/CoreGraphics.h>
#include "app/screen.h"
#include "app/link.h"
#ifdef __cplusplus
extern "C" {
#endif
// 各件按中间 1920×1080 设计，画的时候整组贴到自己那个角上：日志和小海图左上（靠了港，左下是港务页），罗经右下，工具右上，纸条居中靠底。安全边距和界面倍数见 app/screen.h。
enum { SV_LOG, SV_MINI, SV_ROSE, SV_WANT, SV_SHIP, SV_SAIL, SV_WIND, SV_NOTE, SV_CUE, SV_PLATE, SV_CHART, SV_TOOLS, SV_MENU, SV_ROOM, SV_DEED, SV_WORK, SV_RANK, SV_VIEW, SV_SAID, SV_SELF, SV_BAND, SV_FLOOR, SV_CTOP, SV_HAIL, SV_BOAT, SV_DOOR, SV_PARTS=SV_DOOR+6 };   // SV_DOOR 起六块：大本营房子上的牌子
#include "sites.h"
enum { SV_PATH = 600 };
enum { SEA_HEAD = CHART_SITES+32, SAIL_HEAD = SEA_HEAD+16, SAIL_OFF = SAIL_HEAD+99, GOOD_HEAD = SAIL_OFF+1 };      // 名册上的题头：SEA_HEAD＋第几片海；图上的舰队：SAIL_HEAD＋几号，SAIL_OFF 把牌子收起来
enum { SV_SPOTS = CHART_SITES+32 };                     // 城和补给站之后，接着是名胜和奇观：第几处＋CHART_SITES
typedef struct { char id[8], name[48], ruin[48]; float x, y; int kind; signed char area, big, seen, own; float dug, ex, ey; } SVPort;          // own 自家的大本营； x、y 是海图格；kind 0 城市 1 补给站，往后见 play/landmark/sign.h；ruin 城里看过的遗迹；-1 还没开港、没发现，不画；area 在哪片海（0–6，7 是七海之外）；big 大港；seen 到过或望见过；dug、ex、ey 只有运河用：挖到几成，2 是通了；另一头在哪儿
typedef struct {
    int land;                                            // 岸边有宝藏，小艇放得下去
    int hull, day, hour, zoom, automatic, berthed, blocked, fixed, held;      // hour：天上这会儿几点，0 到 23
    int from, to, via, leg, legs, off;                    // off：0 近岸 1 沿岸 2 外海
    float rate, left, sailed, all;                        // all<0：全程未知
    int water, food, tired, crew, need;
    float x, y;                                           // 海图格
    int foes, hunting, mates, sight, fled;                      // hunting：1 我们追着，2 正叫他们追着；sight：米；fled：打散的残船，看得见，不能打
    char foe[40];                                         // 附近不止一支时，说的是哪一家的
    int dock;                                             // 能入港的港口，没有是 -1
    int docking;                                          // 0 就在锚地 1 还在外头，按了自己开进去 2 正开进去
    int wind, knots, set, resume;                         // wind：0 顺 1 侧顺 2 横 3 侧逆 4 逆 5 没有风；set 帆量百分比；resume：有航线可续
    char note[200];int unsaved;                             // unsaved：存档没写成，见 sv_unsaved
    int spy;                                              // 望远镜看得了眼前这支船队
    int raid;                                             // 点过的那座城眼下攻得动：港号加一，没有是 0
    int slow;                                             // 这台电脑跑得很慢，提一句可以换“老电脑”画质
    int probe;                                            // 够得着岸，能派人上去探索
    int leap;                                             // 正往点中的地方开，金手指的瞬间移动也开着：纸条上多给一项
    int lamp;                                             // 那座港的岸上这会儿亮着黑市商人的灯（play/lantern/sea.inc）
    int lost;                                             // 写不出经纬度：1 没有测量员 2 测量术不够
    int pin;float px,py;                                  // 方位标是图上随手点的一处，海图格
    char omen[80];                                        // 正闹着什么，没有事是空的
} SVSea;
typedef struct { int on, hand, share, low, high; } SVTrim;       // 自己调帆：on 开关；hand 此刻归玩家；share 吃到几成风，按二十分之几；low、high 是从最好的角度往两头，吃得满的有多宽，一圈 256
typedef struct { float head, want, wind, yard, set, best; int gain, hull, still; SVTrim trim; } SVHelm;   // 角度都是弧度，北为 0、顺时针；wind 是吹去的方向；gain 风力百分比；best 自动会把帆摆在哪，和 yard 一样对船头量
enum { SV_TABLE = 54 };                               // 屋里那张桌子：SVHit 的 code
typedef struct { int site, have, look, table, gone; char name[64], mate[32]; struct { int item, day; char sea[24], name[64]; } proof[7]; } SVRoom;        // 自己家的屋子：哪一处、架子上有哪几件（一位一件）、正看着哪件（-1 没有）、桌子能不能点、哪件在伴侣身上（位子＋1，0 没有）、家和伴侣的名字
typedef struct { int site, level, owed, naming, young; long long gold; char place[32], name[32]; } SVDeed;      // 大本营那一整页：level 0 还没买；naming 正在写名字，那一栏让给系统输入框；young 刚摊开一秒里，“买下”“动工”先淡着、不收
typedef struct { int at, night, fast; char doing[32]; } SVWork;      // 盖城时底下那一条，at 走到 200 分之几
typedef struct { char name[32], note[64]; int low; } SVRank;                  // 盖成了，天上那一行；low：写在船下方的海面上（奇观自己占着天）
#include "../../../play/landmark/sights.h"
typedef struct { int port, town, supply, home, dev, arms, plot, lamp; long long gold; char say[256], name[32]; } SVBerth;      // gold<0：没有一本账，只报价；home：自己的大本营，1 荒滩到 5 名城，name 它的名字，dev、arms 它的发展度、武装度；plot：能买的一处岸，还没买
typedef struct { float x, y, step; int foes, fled, via, track, towns; float fx[9], fy[9]; int omens; float ox[7], oy[7]; int near, lead, tie[3]; float nx[3], ny[3], na[3]; float px[SV_PATH], py[SV_PATH]; float head; int lost, pin; } SVMini;   // fled：foes 那几个叉是什么，1 打散的残船 2 白鲸 0 别的敌船；pin：航线尽头那处是图上随手点的，画个小记号；lost：没有测量员，写不出船位；step：一格画多宽；towns：开了港的城有几座，变了就重画；px、py 是还没走的航线；near：附近的船队，tie 是和我们的关系，na 朝哪边走；lead 是纸条上说的那一支加一，9 是不知道
typedef struct {
    int from, moored, to, ok, wait, book, legs, area, group, tick, nth, all, at, count, first, hull, leap, sea, sail, lost, good, quay, slim; float length, x, y, sx, sy, zoom, tx, ty, turn; char name[64];
    int via[28], row[10], far_[10];                       // row：这一页的港口；far_：段数，0 是手动，−1 还在算；wait：选中那座的航线还在算
    int path; float px[SV_PATH], py[SV_PATH]; char why[320];
} SVChart;                                               // quay：从码头点“自动移动”摊开的，还没走，收起来就回城；turn：世界图往东转了几格；sail：正看着几号舰队，加一，0 没有；zoom、tx、ty：放大几倍、挪了多少（海图自己的格）；area：翻在哪片海，7 全世界；group：名册上选中的归哪片海；nth、all：第几处、共几处；leap：金手指的瞬间移动 1 开着 2 刚点的是陆地；sea：选中的不是 to 那座港，是图上 sx、sy 这处海面，叫 name
typedef struct { float rate; int automatic, held, fixed, log, hand, dues, ready; } SVTools;           // 右上角七件：倍速、暂停、视线、调帆、赏景、日志、设置。hand 自己调帆；rate 选的是平常的几倍；automatic 这一刻真在加速，近岸自己慢下来时字退回平常的颜色。log：城里那头醒着，日志摊得开；dues 手上还没办完的有几件，ready 其中几件去了就能办，日志底下挂一张小签
typedef struct { int full, cycle, hand, book, steady, drag; char look[48]; } SVMenu;                           // 设置页：look 画质那一行的字（全屏、画质只有电脑上有，见 app/display.h）；全屏、昼夜自己走、操作方式（-1 自动，见 app/input.h）
typedef struct { char text[72]; float at; int marks; } SVCue;                    // 手势旁的小字；marks>0 时下面有一道刻度，at 是 0–1 的位置
typedef struct { char text[128]; int big, flip, side; } SVCall;                         // 牵着线的一句话：big 1 瞭望手喊话，线头在桅盘；2 房子上的牌子，挂在指着的那一点上头（big 高位是往上让多少，side 是往旁边让多少）；0 岸边的提示。flip 换到另一侧
// 战报：打完一场，一张印着两军船队的纸。fate：0 还在 1 沉没 2 被俘 3 走脱；bust 是提督像号，-1 没有
typedef struct { int hull, foe, lead, fate, hp, cap, fell, tow; } SVHand;   // tow：俘来以后拖走了
typedef struct { int kind, was, bites, exp, gift, gone, kept, adrift; char ate[48]; } SVPrey;   // 海怪：kind 0 不是 1 怪鱼 2 大墨鱼 3 鲨鱼 4 白鲸；was 开战时的耐久；gift 得了白鲸像；gone 白鲸自己走了；kept 打赢过哪几种，一种一位
typedef struct {
    int result, how, wiped, day, n;                       // result：1 胜 2 败 3 脱离 0 我方离开；how：败方旗舰的下场，同 fate
    int bust[2]; char name[2][64], from[2][48], place[64]; int heir;    // heir：接任旗舰的船型
    float x, y;
    SVHand ship[10];
    long long gold, extra, paid; int casks, joined, fallen, saved, towSeen; char purse[48];   // extra 缴获里珍宝多带来的；paid 国家另给的赔偿金；saved 手镯保下的人，已从 fallen 里去掉；towSeen 海面上看得见几条拖着的船，0 是这台机器不画
    SVPrey prey;
    char ally[64]; int allies, allySunk;                  // 赶来助战的友军：提督、几条、没了几条
    int fort, arms, armsWas;                              // 打的是港口：name[1] 是港名，arms 炮台还剩的武装，armsWas 开战时的
} SVReport;
enum { SR_SHEET, SR_TITLE, SR_PLATE, SR_FACES, SR_MINE, SR_THEIRS, SR_TAKEN, SR_SEAL, SR_PARTS };   // 依次出现的几件
enum { SW_WALL, SW_TITLE, SW_SCENE, SW_PRIZE, SW_DEED, SW_SHELF, SW_GAIN, SW_SEAL };   // 战利品墙的八件，与上面一一同时出场
// 海战：顶条、罗经扇面、小纸条、炮口对着的敌船牵的签
typedef struct { int hull, foe, lead, fate, hp, cap, men, need, fell, hurt; } SVHull;   // fate：1 沉 2 俘 3 走脱；fell 刚折了几人；hurt 刚中弹
typedef struct { int dist, reach; } SVRange;                                    // reach：0 射程内 1 太远 2 太近
typedef struct { int n, aim, beast; int bust[2]; char who[2][48]; SVHull ship[10]; } SVFray;   // ship 的次序就是海战里的船号；wind 风往画面哪边吹，上为 0、顺时针
typedef struct { char text[96], act[24], key[4]; unsigned short code; int bad, lit; } SVOrder;
typedef struct { char name[48]; int hp, men, hurt, flip, crowned; } SVTag;                // men<0：-1 海怪 -2 炮台
typedef struct { char text[128], sub[96]; int big, bad, paper; } SVNews;                 // big：战果大字，sub 是下面那行；paper 垫一条羊皮纸，天上有云也看得清
typedef struct { int full, loud, home, trim, steady, drag; char look[48]; } SVFight;                                // 设置页
typedef struct { CGPoint at[2]; } SVPlan;                                        // 图解：我方旗舰、敌船在画面哪里
typedef struct { int kind, way, prey, rise, picked; } SVMate;                            // 僚舰桅顶的小签：kind 0 按战术 1 去那里 2 炮击 3 接舷 4 起了逃意；way、prey 同 Captain102；rise 让开别的签，抬高几格；picked 正选中
typedef struct { char name[48]; int hp, men, way, prey, flip, pick, over, fall, fleet; } SVSheet;    // pick：1 给僚舰定，2 给自己这条定，3 同 2、打着时钉住不动，不牵线；展开的签，挂在船底下，底下没地方才挂到上头（over），上下都不够就离开船心往下挪 fall（负的往上）：pick 0 开战定战术 1 对敌船下令（way 0 炮击 1 接舷）；fleet：右上角那格“全队照此”，0 只有一条僚舰，不露 1 能点 2 全队已经都照这样
typedef struct { int ours, theirs, fell[2]; } SVClash;                          // 两船贴上在拼刀：各剩多少人，这一阵各倒了几个
enum { SF_ROLL, SF_NOTE, SF_TAG, SF_NEWS, SF_TOOLS, SF_MENU, SF_PLATE, SF_MATE, SF_SHEET, SF_CLASH, SF_RANGE, SF_GUST, SF_SAY, SF_DECK, SF_BAND, SF_YARD, SF_HOLD, SF_PARTS };
typedef struct { CGRect r; unsigned short code; char key[4]; int pick; } SVHit; // pick：海图上点中的港口，-1 是按键

void sv_ports(const SVPort *p, int n);
struct LBSeas;int sv_seas(bool (*ask)(struct LBSeas *));                                        // 向内核抄一份海图要的（core_seas）。内核不在、没办成是 0，照旧用上一份
int sv_areaAt(double x, double y);                        // 海图格 → 哪片海，照原版 111230 的次序认，都不在是 7。只在还没问到各港归哪片海时用
enum { SV_SEAS = 9 };                                    // 海图几张：七片海、7 全世界、8 太平洋
int sv_seaNext(int area, int by);                        // 顶上那一排往左往右翻一张
int sv_seaHere(double x, double y, const double (*port)[2], const signed char *home);      // 同上，叠着的地方看最近的港，见 app/link.h 的 sea_here。port 是原版世界坐标
int sv_inArea(double x, double y, int a);                 // 这一处在第 a 张图的画幅里
void sv_screen(const Screen *s);                          // 当前画布
dispatch_queue_t sv_desk(void);                            // 画图只有这一条队列：画布是全程序共用的一块，航行和海战的界面都排在这里画
void sv_canvas(double w, double h);                       // 只给画布大小：没有安全边距，倍数是 1
void sv_dialHold(int on);                                 // 手正按着罗盘转帆：矮屏手机上收小的罗盘放回原样
CGPoint sv_dial(double *r);                               // 罗经的圆心和半径，画布坐标
void sv_tidy(void);                                        // 把海上界面解开的图都放掉，用到再解：开战、单挑开场时叫
double sv_scale(void);                                    // 界面倍数
int sv_finger(void);                                      // 触屏：有左手舵轮
int sv_tight(void);                                       // 手机这样的小屏：日志只留三行要紧的，小海图小一号
void sv_dusk(double v);                                   // 0 白天 1 深夜，后面画的纸面按它压暗
void sv_hot(int v);                                       // 指着哪一处：0 没有，按键号 +1，港口号 +1001
CGRect sv_frame(int part);                                // 这一件占的矩形，画布坐标，原点左上
CGImageRef sv_log(const SVSea *s, const SVBerth *b, double scale) CF_RETURNS_RETAINED;     // 航行时是日志，靠港时换成港务页
CGImageRef sv_note(const SVSea *s, double scale) CF_RETURNS_RETAINED;
int sv_moorHand(const Screen*);CGRect sv_moorBox(const Screen*);CGPoint sv_moorPart(const Screen*,CGPoint c,CGFloat r,CGFloat roof,CGFloat low);void sv_moorDown(void);double sv_logFoot(int omen);CGImageRef sv_moor(const Screen*,int on,double k) CF_RETURNS_RETAINED;      // 停泊钮
CGImageRef sv_wheel(void) CF_RETURNS_RETAINED;                     // 左手舵轮
CGImageRef sv_rose(float wind, int hold, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_want(double scale) CF_RETURNS_RETAINED;                // 朱红航向标，正对北，由图层转
CGImageRef sv_ship(int hull, double scale) CF_RETURNS_RETAINED;       // 正对北，由图层转
CGImageRef sv_sail(float set, const SVTrim *t, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_band(const SVTrim *t, double scale) CF_RETURNS_RETAINED;       // 自己调帆时垫在帆底下的一圈：绿的一段吃得满风，正对北，由图层转
CGImageRef sv_wind(int gain, double scale) CF_RETURNS_RETAINED;       // 上下多出一个循环，图层匀速移过去
CGImageRef sv_self(double scale) CF_RETURNS_RETAINED;
enum { SM_PEAK, SM_HILL, SM_TREE, SM_SAND, SM_WAVE };
typedef struct { float x, y, size; int kind; } SVMark;      // 小海图上的一座山、一棵树、一道浪：底图上的位置，左上起算
CGImageRef sv_terrain(CGImageRef coast, const SVMark *m, int n) CF_RETURNS_RETAINED;
CGImageRef sv_mini(const SVMini *m, CGImageRef coast, CGRect at, double scale) CF_RETURNS_RETAINED;   // at：海岸底图落在小海图里的位置（相对中心）
CGImageRef sv_cue(const SVCue *c, double scale) CF_RETURNS_RETAINED;
NSString *sv_unsaved(int why);                             // 存档没写成时说的那一句：1 别的缘故 2 空间满了；3 是捏的船画不动，照底船画；4 手机岸上不画房子和树
CGImageRef sv_call(const SVCall *c, int part, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_room(const SVRoom *r, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_deed(const SVDeed *d, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_work(const SVWork *w, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_rank(const SVRank *r, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_plate_art(const SVSight *p, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_plate_words(const SVSight *p, double scale) CF_RETURNS_RETAINED;
CGRect sv_deedName(double *size);const void *sv_deedFont(void);NSString *sv_cityName(NSString *s,int max);      // 写城名的那一栏：左端和基线、宽，字号，字体
CGPoint sv_callAt(const SVCall *c);                       // 线头在这一件里的位置
typedef struct { float x, y; int berthed, omen; } SVGuide; // 图解：船身在画布上哪里（掌舵那条线指着它），是不是靠着港，日志底下有没有挂着出事的小签
CGImageRef sv_plate(const SVGuide *g, double scale) CF_RETURNS_RETAINED;                // 图解
CGImageRef sv_tools(const SVTools *t, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_menu(const SVMenu *m, double scale) CF_RETURNS_RETAINED;
void sv_reportScreen(double w,double h,double left,double top,double right,double bottom,double ui);      // 画布、安全边距、界面倍数；倍数大于 1.2 是手机，换手机排法
CGRect sv_reportFrame(int part);
CGImageRef sv_report(const SVReport *r, int part, double count, double scale) CF_RETURNS_RETAINED;   // count：金币滚到几成
CGRect sv_wallFrame(int part);
CGImageRef sv_wall(const SVReport *r, int part, double count, double scale) CF_RETURNS_RETAINED;     // 战利品墙：打的是海怪
CGRect sv_frayFrame(int part);
CGImageRef sv_frayTrim(int part, const SVTrim *t, int hull, float set, double scale) CF_RETURNS_RETAINED;      // 海战里自己调帆的那一件：SF_DECK 垫底和船影、SF_BAND 绿的一段、SF_YARD 帆，三层各转各的；SF_HOLD 是底下那句“按住”，不转
int sv_frayHits(int page, const SVHit **out);             // 0 打着 1 设置页 2 赏景 3 图解
CGImageRef sv_range(const SVRange *r, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_gust(double scale) CF_RETURNS_RETAINED;
double sv_risenWide(const CoreRisen *r);CGImageRef sv_risen(const CoreRisen *r,int more,double wide,double scale,CGSize *size) CF_RETURNS_RETAINED;      // 升级的小纸签；wide：一起出的几张同宽；more：没单报的还有几位
CGImageRef sv_dueSlip(int n,int ready,double scale,CGSize *size) CF_RETURNS_RETAINED;      // “还没办完的事”，城里挂的那张
CGImageRef sv_saidSlip(NSString *s,double scale,CGSize *size) CF_RETURNS_RETAINED;      // 一句话的小纸签
CGImageRef sv_fray(const SVFray *f, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_order(const SVOrder *o, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_news(const SVNews *n, double scale) CF_RETURNS_RETAINED;
typedef struct { int bust; char who[64], text[160]; } SVTalk;                    // 船上有人说话：像号、名字、原文
CGImageRef sv_talk(const SVTalk *t, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_tag(const SVTag *t, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_clash(const SVClash *t, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_sabre(double scale) CF_RETURNS_RETAINED;                // 一把弯刀，60×96，柄在下，刀柄中心在 (30,78)
CGImageRef sv_frayMenu(const SVFight *m, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_frayPlate(const SVPlan *p, double scale) CF_RETURNS_RETAINED;
const char *sv_hullName(int hull);      // 海面上写船名、贴小图都用同一个船号：0–33 是原版船型，100＋船壳号是换了整副船壳的（play/shells/shells.h）。战斗、战报、战利品、海图里的 hull 都是它
CGImageRef sv_mate(const SVMate *t, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_sheet(const SVSheet *t, double scale) CF_RETURNS_RETAINED;
CGPoint sv_mateAt(const SVMate *t);
CGRect sv_mateBox(const SVMate *t);                       // 纸面那一块，点得到的地方
CGPoint sv_sheetAt(const SVSheet *t);
CGRect sv_sheetBox(const SVSheet *t);
int sv_sheetHits(const SVSheet *t, SVHit *out);           // 展开的签上能点的几处，坐标在这一件里量
CGPoint sv_tagAt(const SVTag *t);                         // 线头在这一件里的位置
CGImageRef sv_frayTools(const SVTools *t, double scale) CF_RETURNS_RETAINED; // held 停着
void sv_scene(const unsigned char *bgra, int w, int h);   // 画框里的那一刻
// 瞬间移动的到岸页，见 play/cheat/arrive.h。x、y 到的地方，x0、y0 来的地方，都是海图格；tag 头上那行小字，name 大字，sub 底下一行。way 是从来处到去处海上怎么走（lane.hpp），海图格，n 个点，0 就画直线；r 是这一张在画布上的位置，船和火漆的 r 从它自己的落点量
enum { SV_LANE = 640 };
typedef struct { int hull; double x, y, x0, y0; char tag[48], name[64], sub[128]; int n; float way[SV_LANE][2]; } SVArrive;
// 画在画布上的那条线：east 走到这儿船头朝右；to 目的地；side 那张纸在正中（0）、靠左（-1）、靠右（1）；run 船走几秒
typedef struct { int n; CGPoint p[SV_LANE], to; unsigned char east[SV_LANE]; int side; double run; } SVWay;
CGImageRef sv_arrive_map(const SVArrive *a, double k, SVWay *w) CF_RETURNS_RETAINED;
CGImageRef sv_arrive_ship(const SVArrive *a, int east, double k, CGRect *r) CF_RETURNS_RETAINED;
CGImageRef sv_arrive_card(const SVArrive *a, int side, double k, CGRect *r) CF_RETURNS_RETAINED;
CGImageRef sv_arrive_seal(double k, CGRect *r) CF_RETURNS_RETAINED;
NSString *sv_geo(double x, double y);                      // 经纬度那几个字，x、y 是海图格
int sv_chartAt(double x, double y, double *cx, double *cy);   // 画布上这一点是眼前这张海图的哪一格；落在图外、纸上是 0
CGImageRef sv_chart(const SVChart *c, double scale) CF_RETURNS_RETAINED;      // 三层叠成一张
CGImageRef sv_chart_floor(const SVChart *c) CF_RETURNS_RETAINED;      // 底图；记号和线；标题和右边那张纸
CGImageRef sv_chart_marks(const SVChart *c, double scale) CF_RETURNS_RETAINED;
CGImageRef sv_chart_top(const SVChart *c, double scale) CF_RETURNS_RETAINED;
int sv_chartTop(void);
int sv_sails(int area, double (*to)[3]);                 // 这片海上看得见的舰队，同势力图：几号、在哪一格。主线程上问
int sv_chartOver(const Screen *s, double x);void sv_chartSlim(int on);void sv_chartShy(const Screen *s);      // 右边那张纸收着：摊开海图时回到放着
double sv_chartTurns(const Screen *s, double dx, float zoom);double sv_chartFace(double now, double at, double lo, double hi);double sv_chartSlide(const Screen *s, double from, double to, float zoom);CGRect sv_worldRect(const Screen *s, float zoom, float tx, float ty);      // 世界图左右转，见 instruments.m
CGPoint sv_chartSpot(const Screen *s, int area, double turn, double x, double y, float zoom, float tx, float ty);
CGRect sv_chartRect(const Screen *s, float zoom, float tx, float ty);
void sv_chartHold(const Screen *s, float *zoom, float *tx, float *ty);
void sv_chartGrow(const Screen *s, double x, double y, double by, float *zoom, float *tx, float *ty);
void sv_chartDrag(const Screen *s, double dx, double dy, float *zoom, float *tx, float *ty);
void sv_chartShow(const Screen *s, int area, double turn, double x, double y, float *zoom, float *tx, float *ty);
int sv_rows(const Screen *s);                              // 航线图的港口名册一页排几行
int sv_hits(int page, const SVHit **out);                 // 能点的地方；page：0 海上 1 航线图 2 图解 3 赏景（只剩提示条） 4 设置 5 战报 6 自己家 7 大本营那一页
// 标题的选单：logo 下面那一排字，和最底下一行小字。整张画布宽，只占下半截
typedef struct { int n, at; struct { int id, on; char name[48]; } item[12]; char note[160], fresh[3][168], version[16]; } SVTitle;   // fresh：“有新版了”那张纸上的几条，选单里有 TITLE_SITE 才摊开
CGRect sv_titleFrame(int nook);                             // 0 底下那排选单，1 右上角的小钮
CGImageRef sv_title(const SVTitle *t, int nook, double scale) CF_RETURNS_RETAINED;
int sv_titleHits(int nook, const SVHit **out);                       // pick 是第几项；nook：0 选单 1 右上角的小钮 2 “有新版了”那张纸
// 离屏把整套界面叠成一张，用来出图和自检
CGImageRef sv_still(const SVSea *s, const SVHelm *h, const SVMini *m, CGImageRef coast, CGRect at, const SVBerth *b, const SVChart *c, const SVCue *cue, const SVMenu *menu, const SVGuide *plate, int bare, const Screen *on, double scale) CF_RETURNS_RETAINED;
extern const float sv_dialAt[3];                          // 罗盘圆心与半径，1920×1080 坐标
#ifdef __cplusplus
}
#endif
