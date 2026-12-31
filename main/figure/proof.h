// 霸者之证的三处立体场面，实时画，垫在整页底下，字由 ui/logbook/proof.h 画在上面：
// 一、刚出土的那一件拿在手里：手指转着看，把最后一层土抹掉。二、铺着世界海图的桌子：已经找到的都立在各自的海上，手上这件由玩家放过去；第七件放下，天亮，日光从东到西扫过七片海。
#pragma once
enum{PROOF_HAND=1,PROOF_TABLE,PROOF_DESK};
#define PROOF_RATIO (1560/2720.f)                            // 海图多高：宽
typedef struct{int item;float x,y;}ProofSeat;                // 哪一件、立在图上哪里（图的左上角 0,0，右下角 1,1）
void proof_open(int scene,const char *room,const ProofSeat *seat,int n);   // room：背景那张画（main 下的路径）。桌子：最后一个是手上这件。马上就回，后台去读
double proof_clock(void);                                    // 演到第几秒；没读好 -1，读不出来 -2
void proof_close(void);
// 手里：手指从屏幕的一处划到另一处（0..1）；转多少；抹干净了几成；收尾那一下
void proof_rub(float x0,float y0,float x1,float y1,float wide);
void proof_turn(float yaw,float pitch);
float proof_bare(void);                                      // 看得见的这些面抹干净了几成
void proof_shine(void);                                      // 剩下的土落尽，灯光走一遍
void proof_aside(float k);                                   // 0 居中 1 让到右边，左边写字
// 桌子：手上这件在图上哪里、离桌面多高（0 立稳）；要去的那片海有多亮；日光走到第几件（0..n，-1 夜里）
void proof_hold(float x,float y,float up,float near);
void proof_dawn(float k);
int proof_spot(float sx,float sy,float *x,float *y);          // 屏幕上这一点落在图上哪里
// 合图的桌子：两件小物合成一张海域地图，七张七种手法，照原版码头上那段台词。先 proof_lay 说是哪一张，再 proof_open(PROOF_DESK,…,小物,件数)
//   155 红染料抹在空白羊皮纸上　156 灯火把花布烤出图　157 两半断石板对上　158 干莲叶放进盛水的大盘　159 乳液化掉钱币上的锈　160 竹器拆开摊平　161 小刀插进刀鞘
typedef struct{int map;double x,y;float unit,line[3],land[3],tint,cut;}ProofSheet;      // x y：那件证埋在哪（世界坐标）；unit：图上一像素多少单位；后面是刻线、陆地的颜色和深浅，见 ui/logbook/plate.h
void proof_lay(const ProofSheet *s);
// 桌面坐标：图纸中心是 0,0，图高 1，x 往右、y 往人这边。proof_hold 摆手上那件（或那半块、那片叶子）；159、156 的灯和壶跟着它走
void proof_work(float x,float y,float amount);               // 在图纸上这一点抹、烤、浇一下
void proof_step(float k);                                    // 收尾走到哪：0 还没成，1 全显出来
void proof_flash(void);                                      // 合上那一下
