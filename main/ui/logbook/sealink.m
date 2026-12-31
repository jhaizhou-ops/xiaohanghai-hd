// 内核这一侧的海陆交接（app/link.h）。出港以后画面归高清海面，原程序在自己的线程上睡着，等海面递指令：进港、登岸、值班、重来。
// 城里的台子（towns/host/bench.m）没有海面，townBooted 一直是 0，这里除了记事什么都不做。
#import <Foundation/Foundation.h>
#include "bridge.h"
#include "../../app/options.h"
#include <errno.h>
#include <time.h>
#include <unistd.h>
void gate_asleep(void);void dm_audio_mute_set(int);void dm_press(uint64_t);void dm_input_hold(int);
extern _Atomic int lbOpen;LBWatch lbWatchNow;CoreAir coreAir={.loud=1000,.tune=1000};CoreMurmur coreMurmur;
static pthread_mutex_t gate=PTHREAD_MUTEX_INITIALIZER;static pthread_cond_t bell=PTHREAD_COND_INITIALIZER;
// ---------- 清单和回条 ----------
static char *hunt;static CoreReport report;static bool reported;
void hunt_put(const char *t){char *now=t?strdup(t):NULL;pthread_mutex_lock(&gate);char *was=hunt;hunt=now;pthread_mutex_unlock(&gate);free(was);}
char *core_hunt(void){pthread_mutex_lock(&gate);char *t=hunt?strdup(hunt):NULL;pthread_mutex_unlock(&gate);return t;}
void logbook_report(const CoreReport *r){pthread_mutex_lock(&gate);report=*r;reported=true;pthread_mutex_unlock(&gate);logbook_tell(CORE_REPLY,-1);}
bool core_report(CoreReport *to){pthread_mutex_lock(&gate);const bool any=reported;if(any)*to=report;reported=false;pthread_mutex_unlock(&gate);return any;}
// ---------- 指令和消息：先来先办 ----------
enum{ORDER_ENTER=1,ORDER_LAND,ORDER_WATCH,ORDER_RELOAD};    // 前三个就是 logbook_handover 的返回值
typedef struct{int kind,at,ticks;LBWatch watch;}Order;
enum{ROOM=8};static Order order[ROOM];static unsigned orderIn,orderOut;static CoreNews news[ROOM];static unsigned newsIn,newsOut;
static void give(Order o){pthread_mutex_lock(&gate);if(orderIn-orderOut<ROOM)order[orderIn++%ROOM]=o;else fprintf(stderr,"[出海] 指令积压，丢了一条 %d\n",o.kind);pthread_cond_signal(&bell);pthread_mutex_unlock(&gate);}
void core_enter(int port,int ticks){give((Order){ORDER_ENTER,port,ticks});}
void core_land(int trove,int ticks){give((Order){ORDER_LAND,trove,ticks});}
void core_watch(const LBWatch *w){Order o={ORDER_WATCH};o.watch=*w;give(o);}
void core_reload(void){give((Order){ORDER_RELOAD});}
static int dozing;                                          // 睡着，或者马上就睡下：记账的单子可以递了
static double upAt;                                         // 几时醒的，0 是睡着；upAt 和 dozing 都在 gate 里改
static double sinceNow(void){return clock_gettime_nsec_np(CLOCK_UPTIME_RAW)*1e-9;}
static void doze(int on){if(on)dozing=1,upAt=0;else dozing=0,upAt=sinceNow();}      // 叫的人先拿着 gate
double core_awake(void){pthread_mutex_lock(&gate);const double t=upAt;pthread_mutex_unlock(&gate);return t?sinceNow()-t:0;}
int logbook_dozing(void){pthread_mutex_lock(&gate);const int d=dozing;pthread_mutex_unlock(&gate);return d;}      // 看门的来问：睡着不出画，不是卡死（kernel/host/crash.c）
static bool stirred;void core_stir(void){pthread_mutex_lock(&gate);stirred=true;pthread_cond_signal(&bell);pthread_mutex_unlock(&gate);}
void logbook_tell(int kind,int port){pthread_mutex_lock(&gate);if(kind==CORE_ASLEEP||kind==CORE_REPLY)doze(1);if(newsIn-newsOut<ROOM)news[newsIn++%ROOM]=(CoreNews){kind,port};pthread_mutex_unlock(&gate);}
CoreNews core_news(void){CoreNews n={0};pthread_mutex_lock(&gate);if(newsOut!=newsIn)n=news[newsOut++%ROOM];pthread_mutex_unlock(&gate);return n;}
static BookAsk *asked;                                      // 正等着办的一张记账单子
static Order next(bool beat){                              // 一直睡到有指令、有单子、或者海面说场合变了。beat：曲子正在淡出衔接，60 毫秒走一拍
    struct timespec t;clock_gettime(CLOCK_REALTIME,&t);t.tv_nsec+=60000000;if(t.tv_nsec>=1000000000)t.tv_nsec-=1000000000,t.tv_sec++;
    Order o={0};pthread_mutex_lock(&gate);
    if(!beat&&orderOut==orderIn&&!asked&&!stirred)gate_asleep();
    while(orderOut==orderIn&&!asked&&!stirred)if(!beat)pthread_cond_wait(&bell,&gate);else if(pthread_cond_timedwait(&bell,&gate,&t))break;
    stirred=false;if(orderOut!=orderIn)o=order[orderOut++%ROOM];pthread_mutex_unlock(&gate);return o;
}
// ---------- 记账的单子：海面等着，内核睡着时当场办完 ----------
static int serving;static pthread_cond_t served=PTHREAD_COND_INITIALIZER;
static bool askOnce(BookAsk *k){
    struct timespec t;clock_gettime(CLOCK_REALTIME,&t);t.tv_sec+=3;pthread_mutex_lock(&gate);
    if(!dozing){pthread_mutex_unlock(&gate);fprintf(stderr,"[RED] 记账单子 %d 没递进去：内核醒着\n",k->kind);return false;}
    asked=k;pthread_cond_signal(&bell);while(asked==k)if(pthread_cond_timedwait(&served,&gate,&t)&&!serving)break;   // 已经动手办了就等到底：单子在这边的栈上
    const bool ok=asked!=k;if(!ok){asked=NULL;fprintf(stderr,"[账] 单子 %d 三秒没办完\n",k->kind);}pthread_mutex_unlock(&gate);return ok;
}
// 一张一张来：新船队在后台造着，玩家正好点了起锚，后一张等前一张
static bool ask(BookAsk *k){static pthread_mutex_t line=PTHREAD_MUTEX_INITIALIZER;pthread_mutex_lock(&line);const bool ok=askOnce(k);pthread_mutex_unlock(&line);return ok;}
static bool serve(void){                                   // 有单子就办一张
    pthread_mutex_lock(&gate);BookAsk *k=asked;serving=k!=NULL;pthread_mutex_unlock(&gate);if(!k)return false;
    logbook_book(k);pthread_mutex_lock(&gate);asked=NULL;serving=0;pthread_cond_signal(&served);pthread_mutex_unlock(&gate);logbook_booked();return true;
}
bool core_fleet(const int *types,int n){BookAsk k={BOOK_FLEET,n};k.types=types;return ask(&k)&&k.result;}
bool core_settle(int foe,const RulesOutcome *q,CoreSpoils *to){BookAsk k={BOOK_SETTLE,foe};k.q=q;k.to=to;return ask(&k);}
bool core_beast(int map,bool won,bool ate,bool gift){BookAsk k={BOOK_BEAST,map,won,ate,gift};return ask(&k);}
int core_unmoor(int port){BookAsk k={BOOK_SUPPLY,port};return ask(&k)?k.result:-1;}
static _Atomic int plotting;void logbook_plot(int on){atomic_store(&plotting,on);}int core_plot(void){return atomic_exchange(&plotting,0);}
bool core_routes(int from,CoreRoutes *to){BookAsk k={BOOK_ROUTES,from};k.routes=to;return ask(&k);}
bool core_seas(struct LBSeas *to){BookAsk k={BOOK_SEAS};k.seas=to;return ask(&k);}
// 在城里内核醒着，不收单子：人停在街上、店里的主选单上，就等下一帧顺手存；说着话、讲着价，手上有半截的事，不存，最近一份是上回停着时的
static int wished=-1;void logbook_wished(int ok){pthread_mutex_lock(&gate);wished=ok;pthread_cond_broadcast(&served);pthread_mutex_unlock(&gate);}
int dm_fs_save_wait(int ms);
// 等后台那份最多多久。手机：系统切走以后只给几秒，过了照旧放行，落盘那条线多半还能接着做完；真被收掉，正本是整份旧的，日志里留一句“没落完”。
// 电脑：没人催，等到落完；硬盘死住了也不能永远不退，十秒封顶
#if TARGET_OS_IPHONE||defined(__ANDROID__)
enum{SAVE_PATIENCE=1500};
#else
enum{SAVE_PATIENCE=10000};
#endif
static bool saveAshore(void){
    pthread_mutex_lock(&gate);wished=-1;pthread_mutex_unlock(&gate);if(!logbook_wish()){fprintf(stderr,"[账] 正说着话或办着事，这会儿不存\n");return false;}
    struct timespec t;clock_gettime(CLOCK_REALTIME,&t);t.tv_sec+=SAVE_PATIENCE/1000+1;pthread_mutex_lock(&gate);while(wished<0)if(pthread_cond_timedwait(&served,&gate,&t))break;const int ok=wished;pthread_mutex_unlock(&gate);
    fprintf(stderr,ok>0?"[账] 停着，存好了\n":"[RED] 停着，没存成 %d\n",ok);return ok>0;
}
int logbook_told(int set){if(set&&!option_get(OPTION_FOE_TOLD))option_set(OPTION_FOE_TOLD,true);return option_get(OPTION_FOE_TOLD);}
static _Atomic int quitting;void logbook_quit(void){atomic_store(&quitting,1);logbook_tell(CORE_QUIT,-1);}      // 存不存刚问过、办过了，关的时候不再存一回
// 手上有半截的事、这会儿不存的，也要等自动存的那份在后台落完盘：退出、切后台都从这儿过，出了这一步程序随时会没
bool core_save(void){
    if(atomic_load(&quitting)){dm_fs_save_wait(SAVE_PATIENCE);return true;}
    pthread_mutex_lock(&gate);const bool asleep=dozing;pthread_mutex_unlock(&gate);BookAsk k={BOOK_SAVE};const bool ok=asleep?ask(&k)&&k.result:saveAshore();dm_fs_save_wait(SAVE_PATIENCE);return ok;}
// ---------- 起来和重来 ----------
// 标题、读档都有现成的一条路，没人看见，替玩家按过去：读的是最近存的那一格（ledgerPick），读完直接从码头出海，到 logbook_handover 睡下。这一段不出声
static _Atomic int booted,adrift,knocking,landfall,hushed;                           // landfall：-1 标题里选完了，等下一页
int lb_pump(void);void logbook_title_rush(void);
int logbook_atsea(void){return atomic_load(&booted);}
int logbook_afloat(void){return atomic_load(&adrift);}     // 船本来就在外面：从起来（或重来）到头一次把画面接过来之前
static void knock(void){if(!atomic_load(&knocking))return;dm_press(1);dispatch_after(dispatch_time(DISPATCH_TIME_NOW,300*NSEC_PER_MSEC),dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{knock();});}
void logbook_drift(void){atomic_store(&adrift,1);}           // 一开局船就在海上
void logbook_knock(int on){if(!on){atomic_store(&knocking,0);atomic_store(&adrift,0);}else if(!atomic_exchange(&knocking,1))knock();}      // 换到港里存的档：替玩家按到街上为止
void logbook_boot(void){atomic_store(&booted,1);atomic_store(&adrift,1);atomic_store(&hushed,1);dm_audio_mute_set(1);if(!atomic_exchange(&knocking,1))knock();}
// 没有档可读，或者从游戏里结束回标题：替玩家按过公司标志和片头，不出声也不上屏；到了标题就停手，等海面那边备好（core_curtain），再出声，等人选
static _Atomic int titling,curtain,picked=-1,dark;_Atomic int streetLit;static CoreTitle board;
void core_curtain(void){atomic_store(&curtain,1);}
void core_title(CoreTitle *to){pthread_mutex_lock(&gate);*to=board;pthread_mutex_unlock(&gate);}
void core_pick(int i){atomic_store(&picked,i);}
int logbook_title_put(const CoreTitle *t){pthread_mutex_lock(&gate);board=*t;pthread_mutex_unlock(&gate);if(!t->up)atomic_store(&landfall,-1),atomic_store(&curtain,0);return atomic_exchange(&picked,-1);}      // 还回海面那边点了第几项
// 选了存档（标题里、城里的「功能」都一样）：日记那一页留在屏幕上，内核在后头读完档、按过“正在加载进度”，城里头几帧画好了再放出来
void logbook_reading(void){if(!logbook_atsea())return;atomic_store(&landfall,0);atomic_store(&dark,1);if(!atomic_exchange(&knocking,1))knock();}
void logbook_street(void){if(atomic_load(&dark)&&atomic_load(&landfall)==0&&!logbook_afloat()){atomic_store(&knocking,0);atomic_store(&streetLit,0);atomic_store(&landfall,-2);}}
int logbook_dark(void){return atomic_load(&dark);}          // 去标题的路上和停在标题时，内核画的都不上屏
void logbook_title_first(void){atomic_store(&booted,1);logbook_title_rush();}
void logbook_title_rush(void){atomic_store(&titling,1);atomic_store(&dark,1);atomic_store(&hushed,1);dm_audio_mute_set(1);if(!atomic_exchange(&knocking,1))knock();}
void logbook_title_here(void){if(!logbook_atsea()||logbook_afloat())return;if(atomic_exchange(&titling,0))atomic_store(&knocking,0);atomic_store(&dark,1);atomic_store(&picked,-1);logbook_tell(CORE_TITLE,-1);while(!atomic_load(&curtain)&&lb_pump())usleep(30000);if(atomic_exchange(&hushed,0))dm_audio_mute_set(getenv("SILENT")!=NULL);}
// ---------- 画面什么时候摆上来 ----------
// 海面盖着，内核交了班往岸上走：头一帧城景，或者翻开任何一页（剧情话、揭幕、登岸、黑市……），画好了就叫海面让开。只有这一处管，各页自己什么都不用写。
// 以前靠每一页自己记得叫，漏过两回：海上得的宝物进港揭幕、佐伯头一回停亚历山大，话说在海面底下，玩家看着是卡死在“正在进城”（2026-12-26、27 内测）
static _Atomic double ashoreAt;static _Atomic int landFrames,landMost;      // 内核几时上的岸，0 是在海上；到了以后上屏几帧，一帧最多贴几张图
void logbook_landfall(void){if(logbook_atsea())atomic_store(&dark,0),atomic_store(&landFrames,0),atomic_store(&landMost,0),atomic_store(&ashoreAt,sinceNow()),atomic_store(&landfall,1);}   // 「别上屏」到这里必须关：在海上读城里存的档，没有别处来关它
void logbook_frame(int draws){                             // 这一帧还没上屏，那一层里留着上回的画面：再等三帧才露面，不然会先闪一下旧的
    atomic_fetch_add(&landFrames,1);if(draws>atomic_load(&landMost))atomic_store(&landMost,draws);
    static int stale;const int k=atomic_load(&landfall);if(k==-2){if(atomic_load(&streetLit)>12||++stale>300)stale=0,atomic_store(&dark,0),atomic_store(&landfall,0);return;}
    if(k==-1){if(atomic_load(&lbOpen)||++stale>120)stale=0,atomic_store(&dark,0),logbook_landfall();return;}      // 标题里选完：等下一页真翻开
    const int page=atomic_load(&lbOpen);if(k==1&&(draws>2||page))atomic_store(&landfall,2);else if(k>1&&k<4)atomic_store(&landfall,k+1);
    else if(k==4&&atomic_exchange(&landfall,0)){fprintf(stderr,"[出海] 上岸 %.1f 秒露面，%s%s\n",sinceNow()-atomic_load(&ashoreAt),page?"先翻开一页 ":"画面有东西了",page?atomic_load(&lbWho):"");logbook_tell(CORE_SHOWN,-1);}
}
enum{STRANDED=5};                                           // 秒。量过的机器进城 0.3 秒上下；慢机器先到了这个数，也只是早一点看见黑底
void crash_dump_now(const char*);                           // kernel/host/crash.c：不是我们的页、是原程序自己停住的，看主线程那一行
bool core_stranded(bool seen){                             // 只累计程序真在跑的时间：切到后台、被整个停住再回来，中间那段不算
    static int told;static double was,late;const double now=sinceNow(),d=now-was;was=now;if(seen||!atomic_load(&ashoreAt)){told=0;late=0;return false;}late+=d<.5?d:0;if(late<STRANDED||told)return false;told=1;
    fprintf(stderr,"[RED] 上岸 %.0f 秒了还没露面，先把画面交出来：信号数到 %d（0 是发过了），上岸以后上屏 %d 帧，一帧最多贴 %d 张图，翻开着页 %d（%s），黑 %d，透 %d，海面还有 %u 条消息没收\n",late,atomic_load(&landfall),atomic_load(&landFrames),atomic_load(&landMost),atomic_load(&lbOpen),atomic_load(&lbWho),atomic_load(&dark),atomic_load(&lbGlass),newsIn-newsOut);
    crash_dump_now("上岸没露面");atomic_store(&landfall,0);atomic_store(&dark,0);return true;
}
// ---------- 睡下，等指令 ----------
static int again,home;                                      // again：值完一班接着睡，出海的手续不重做；home：刚从大本营的店里出来，船没进过哪座城
void logbook_ended(void){again=home=0;atomic_store(&adrift,0);logbook_tell(CORE_ENDED,-1);logbook_title_rush();}      // 在海上回了主菜单
void logbook_leave(void){again=home=0;logbook_tell(CORE_LOADING,-1);}   // 在海上读了别的档：眼下这一局作罢，下回睡下要从头报
int logbook_handover(int here,int *port,int *ticks){        // 1 该进港了；2 放下小艇去登岸，port 是要找的那一处；3 值一班；4 从存档重来；0 程序要退出
    static LBWatch watchIn;
    if(!again){
        char want[12000];lb_targets(want,sizeof want);char *t=NULL;NSString *carved=CFBridgingRelease(CFStringCreateWithCString(NULL,lb_figure(),kCFStringEncodingGB_18030_2000));
        asprintf(&t,"%s%s%s%s",carved.length?"figure ":"",carved.length?carved.UTF8String:"",carved.length?"\n":"",want);hunt_put(t);free(t);
        atomic_store(&knocking,0);atomic_store(&landfall,0);atomic_store(&ashoreAt,0);const int out=logbook_afloat();logbook_tell(CORE_ASLEEP,home?LAND_HOME:out?-1:here);      // -1：船在海上；靠着泊位却收到 -1，海面当是读了海上存的档，会把船挪走，所以从自己家出来另报
        lb_sayWarm();if(out||home)fprintf(stderr,"[出海] 船在海上，睡下\n");else fprintf(stderr,"[出海] 离开 %d\n",here);
    }
    again=home=0;int go=0;bool beat=true;double since=sinceNow();pthread_mutex_lock(&gate);doze(1);pthread_mutex_unlock(&gate);dm_input_hold(1);      // 睡下前先走一拍：该存的存，该放的曲子放上。睡着时按的键不归它：攒着不清，下回一翻开页就被那一下「返回」合上
    for(;;){
        const Order o=next(beat);watchIn=o.watch;*port=o.at;*ticks=o.ticks;while(serve());
        if(o.kind){atomic_store(&lbStay,2);atomic_store(&dark,0);go=o.kind;break;}      // 读了海上的档，没有城里头几帧来关「别上屏」；接下来登岸的话不经过 logbook_landfall，所以这里也要关
        logbook_idle();if(lb_score(here)&&atomic_exchange(&hushed,0))dm_audio_mute_set(getenv("SILENT")!=NULL);
        if(!lb_pump())break;                               // 走一整格，声音引擎的吩咐才送得出去。出的那张画没人看，所以没事就别走
        beat=lb_scoreBusy();if(!beat)since=0;else if(!since)since=sinceNow();else if(sinceNow()-since>10)fprintf(stderr,"[醒着] 内核在海上一拍一拍走了 10 秒，曲子还没衔接完\n"),since=sinceNow();
    }
    dm_input_hold(0);pthread_mutex_lock(&gate);doze(0);pthread_mutex_unlock(&gate);while(serve());
    if(go==ORDER_WATCH){lbWatchNow=watchIn;again=1;}else if(go==ORDER_RELOAD)logbook_boot();
    else if(go){home=go==ORDER_LAND&&*port<=LAND_HOME;atomic_store(&adrift,0);logbook_landfall();fprintf(stderr,go==ORDER_LAND?"[出海] 登岸 %d，过了 %.1f 天\n":"[出海] 进 %d，过了 %.1f 天\n",*port,*ticks/48.);}
    return go;
}
