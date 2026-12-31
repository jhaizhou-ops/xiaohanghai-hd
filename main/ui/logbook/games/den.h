// 剧情小游戏三处共用的一份状态：规则一侧（rules.h 和各游戏的 *.rules，在 bridge.c 里）、手势一侧（play.h，在 pages.m 里）在游戏线程上，画面一侧（scene.inc，在 town.m 里）在上屏线程上。
// 规则一侧只说“东西该在哪、怎么去”，路上的每一帧由画面自己算，所以规则走 30 拍，画面照样 60 帧。
#pragma once
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
enum{DEN_NONE,DEN_COINS,DEN_NIM,DEN_FERRY,DEN_JUGS,DEN_CLOCK,DEN_CHURCH,DEN_WALL};
// ---- 硬币：真立体，一格一个单位 ----
enum{SKIN_GOLD,SKIN_SILVER,SKIN_BOTH};                      // 两面都是头像的金币、两面都是十字的银币；一面头像一面十字的金币
enum{GO_STAY,GO_SLIDE,GO_HOP,GO_FALL,GO_POUR,GO_HELD,GO_TOSS};     // 放在那儿；贴着桌面滑；拿起来放下；滑出桌边掉下去；从钱袋里倒出来；捏在手里；抛起来，落下时 turn 是 1 就翻到背面
enum{DEN_PIECES=48};
typedef struct{int skin,how;unsigned stamp;float x,y,z,turn,wait,last,alpha;}DenPiece;   // stamp 变了就是一次新动作；x 向右、y 向上、z 往里；wait、last 几秒后动、动多久
typedef struct{float up,lean,f,scale,row;}DenView;         // 机位：lean 俯角；f 焦距（画布单位）；桌面原点那一处一格等于 scale 个画布单位、在画布正中往下 row
static const DenView DEN_TABLE={0,.593f,2289,118,262};     // 照 table.pack 桌沿的透视量的
static const float DEN_MOUTH[3]={2.71f,.90f,3.71f};           // 他倒过来的钱袋，袋口在哪
// ---- 片子：抠好的图贴进场景。坐标是底图上的像素（2560×1440） ----
enum{CARD_PIC,CARD_SHADE,CARD_POOL,CARD_LIGHT,CARD_RING,CARD_DUST};   // 照贴；地上的软影子；水里的倒影；一块斜放的四边形亮一点；红墨圈，画到几成；尘土
typedef struct{float x,y,w,h,u,v,uw,vh;float alpha,dark,turn,how,a,b,c,d;}DenCard;   // x、y 左上角；u…vh 图集里的像素；dark 压暗几成；turn 绕底边正中转；how 见上；uw 是负的就左右翻
typedef struct{float u,v,w,h,fx,fy;}DenCell;                // 图集里的一格，fx、fy 是脚下那一点（格内像素）
enum{DEN_CARDS=96};
typedef struct{float x,y,size,lean,level,full,wave,marks,alpha,glow,mark[10];}DenCup;   // 水晶杯：杯脚在底图哪里，多高，歪多少，水面多高（0–1），装了几成，水面晃几成，刻几格
typedef struct{
    int game,mood,n;unsigned moods;DenPiece p[DEN_PIECES];   // mood：底图第几张；moods：换过几次
    int lesson,talk,solo,focus,end,last,set,done;                   // end：收尾时怎么结束的，1 赢 2 输 3 放弃；last：最后一条指令是谁发的；set：过河是哪一局；done：收尾演完了；lesson：在讲玩法，镜头往下探，让出说话框；talk：原程序那一层要露出来；solo：它已经撤了，只剩我们的收尾；focus：手柄指着第几件，-1 没有
    float shake,gloom;int cards;DenCard card[DEN_CARDS];   // 晃几成；压暗几成；从远到近
    int cups,top,wet,pour;DenCup cup[3];float stream[6],dragX,dragY;   // 三只杯子，top 画在最上面的那只，wet 正在倒，pour 水正流着；水柱从哪到哪、多粗；手指把拿着的那只拖到了哪
}Den;
extern Den den;extern pthread_mutex_t denLock;extern _Atomic int denOn;       // denOn：0 没有；1 在演；2 正收场
void den_open(int game);void den_close(void);
void den_frame(double now,float dt);                        // 画面每帧来问一次：照原程序此刻的状态把东西摆好。已经锁着
#define DEN_EDIT for(int once_=(pthread_mutex_lock(&denLock),1);once_;once_=(pthread_mutex_unlock(&denLock),0))
static inline void den_go(int i,int how,float x,float y,float z,float wait,float last){DenPiece *p=den.p+i;p->how=how;p->x=x;p->y=y;p->z=z;p->wait=wait;p->last=last;p->stamp++;}
static inline float den_rnd(int i,int k){unsigned h=i*2654435761u^k*40503u*2654435761u;h^=h>>15;h*=2246822519u;h^=h>>13;return (h&0xffff)/65535.f;}
static inline float den_ease(float t){t=t<0?0:t>1?1:t;return t*t*(3-2*t);}
typedef struct{float x,y,z;}Den3;
static inline Den3 den_eye(const DenView *v){              // 相机在哪：桌面原点正好落在 (0,row)，那里一格 scale 宽
    const float d=v->f/v->scale,c=cosf(v->lean),s=sinf(v->lean),k=v->row/v->f;return (Den3){0,d*(s+c*k),-d*(c-s*k)};
}
static inline void den_ground(const DenView *v,float u,float w,float h,float *x,float *z){   // 画布上离正中 (u,w) 的一点，落在高 h 的平面上哪里
    const Den3 e=den_eye(v);const float c=cosf(v->lean),s=sinf(v->lean),dy=-s*v->f-c*w,dz=c*v->f-s*w,t=(h-e.y)/dy;*x=e.x+t*u;*z=e.z+t*dz;
}
// 底图怎么摆进画布：放大几倍，往右往下挪多少。赌桌、钟、河只露正中，四周是余量；神像、教堂、石墙整张盖满
static inline void den_fit(int game,float w,float h,float *k,float *x,float *y){
    const float least=fmaxf(w/2560,h/1440);const int whole=game==DEN_JUGS||game==DEN_CHURCH||game==DEN_WALL;*k=whole?least:fmaxf(1,least);*x=*y=0;
    if(game==DEN_WALL&&w/h>1.9f){*k=w/2820;*y=-23;}                       // 手机：墙顶到斗篷下摆都要看见，两边各补一条
    if(game==DEN_CHURCH&&w/h>1.9f){*k=fmaxf(least,1.02f);*y=-22;}      // 手机：纸尽量大，窗子一扇扇点得准
}
void den_sound(int kind,float loud,float pan);             // scene.inc 里放
enum{SND_DROP,SND_SLIDE,SND_CLINK,SND_POUR,SND_CUP,SND_STONE,SND_THUD,SND_RUMBLE,SND_PEN,SND_OAR,SND_KINDS};   // 硬币落桌、贴着桌滑、相碰；倒水；杯子搁在石台上；石头磨着抽出来、搁下、塌落；鹅毛笔；划桨
// ---- 规则一侧给手势一侧用的 ----
int den_turn(void);                                        // 走一帧；0 是程序要退出
int den_over(void);void den_do(int cmd,int who);           // 这一局完了；发一条原程序认的指令，who 是哪个子按钮发的，-1 没有
void den_say(int cmd);                                     // 同上，而且办这件事时会有人说话
void logbook_den(int game);                                // play.h：玩到完为止
int logbook_curtain(double least,double most);             // 收尾停一会儿，点一下可以早走；0 是程序要退出
typedef struct{int id[5],slot[5],pair,left,right,busy;}CoinState;   // 移硬币：id 单双就是正反；从左到右；pair 选中第几对，-1 没有；left、right 往两边各能跨过几枚；busy 还在数拍子
enum{COIN_RESET=4,COIN_QUIT,COIN_LEFT,COIN_RIGHT,COIN_DROP};         // 0–3 选第几对
void coin_read(CoinState *s);
enum{NIM_MOST=17,NIM_TAKE=0x12};
typedef struct{int n,state[NIM_MOST],mine;float x[NIM_MOST],z[NIM_MOST];}NimState;   // 拿硬币：state 1 在桌上 2 刚拿 3 收走了；mine 轮到自己
void nim_read(NimState *s);
enum{CLOCK_LEFT,CLOCK_RIGHT,CLOCK_UP,CLOCK_DOWN,CLOCK_RESET=0x14,CLOCK_QUIT};
typedef struct{int x[4],y[4],got[4],turn,busy;}ClockState;           // 追人：前两个是男木偶；got 捉住了；turn 轮到哪个男木偶，别的数是还没轮到
enum{CHURCH_SPOTS=17,CHURCH_SAY=0x14,CHURCH_QUIT};void church_read(int on[CHURCH_SPOTS]);void church_mark(int i);   // 教堂：哪几处圈上了；圈上或者擦掉
enum{FERRY_RESET=0x14,FERRY_QUIT};typedef struct{int set,n,side[6],seat[6],can[6],boat,load,busy,trips,go;}FerryState;   // 过河：第几局、几个人；各在哪边、船上第几位、能不能动；船靠哪边、坐了几个、正在渡、渡了几回、能不能开
void ferry_read(FerryState *s);void ferry_sail(void);void ferry_tick(void);void ferry_spot(int i,float *x,float *y,float *w,float *h);int ferry_still(void);   // 此刻各人站在底图哪里；都站定坐定了没有
enum{WALL_QUIT=0x14};int wall_near(float x,float y);void wall_spot(int i,float *x,float *y,float *w,float *h);int wall_step(void);   // 石墙：底图上这一点是哪块石头；它原来在哪；走对了几步
enum{JUG_RESET=0xb,JUG_QUIT};
typedef struct{int now[3],most[3],held,busy,teacher;}JugState;       // 量水：现在多少、装多少；held 拿着哪只；teacher 有人会示范，放弃时先演一遍
void jug_read(JugState *s);
void clock_read(ClockState *s);void clock_spot(float x,float y,float *px,float *py,float *wide);int clock_free(const ClockState *s,int cmd,int *x,int *y);
