// 画图命令这一层（nvn.c、nvn_queue.c）和画架（towns/host/easel.m，空显卡是 port/win/easel.c）之间的约定：贴图、程序这些东西长什么样，记下来的命令怎么排，画架要给哪些函数。
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "nvn.h"
#include "nvn_tex.h"
// ---------- 直接放在原程序的对象里的 ----------
// 对象的地方是原程序给的，后面紧挨着它自己的东西，多占一个字节就写坏它
#define FITS(mine,theirs) _Static_assert(sizeof(mine)<=sizeof(theirs),#mine " 放不进 " #theirs)
// 记号和编号的位置钉死：ui/logbook/bridge.c 的 picId 从原程序的内存里直接读这两处，认这张画布装的是哪幅画
enum{TEX_MARK='T'|'E'<<8|'X'<<16};
typedef struct{uint32_t mark;nvn_texdesc d;uint64_t size;uint8_t gap[0x78-0x30];uint64_t serial;}tex_t;
FITS(tex_t,NVNtexture);_Static_assert(offsetof(tex_t,mark)==0&&offsetof(tex_t,serial)==0x78,"picId 照这两处读");
typedef struct{uint8_t set_swizzle,swz[4];uint8_t level,levels,layer,layers;int format,target;}view_t;     // 换颜色通道：0 零、1 一、2 红、3 绿、4 蓝、5 透明。后几样只拿来核对，0 是没设
FITS(view_t,NVNtextureView);
typedef struct{int minf,magf,ws,wt;}samp_par;
FITS(samp_par,NVNsampler);
typedef struct{uint64_t serial;int nstage;uint8_t key[6][8];uint8_t has;}prog_t;                           // key：各段的指纹；has：哪几段有
FITS(prog_t,NVNprogram);
int prog_key(const prog_t *p,unsigned stage,uint8_t key[8]);                                                // 没有这一段还回 0
// 各种状态，原程序当成一个数，按值绑。混合那 8 个字节画架整个当管线的钥匙，最低 4 位它要占用，所以那里只放“第几张”，别的往上排
typedef struct{uint64_t target:4,src_rgb:7,dst_rgb:7,src_a:7,dst_a:7,eq_rgb:3,eq_a:3,rest:26;}blend_st;
typedef struct{uint32_t blend_en;}color_st;                                                                  // 一张一位
typedef struct{uint32_t mask;}chmask_st;                                                                     // 一张四位
typedef struct{uint8_t dt,dw,df,st,rest[4];}ds_st;                                                           // 深度测试、写不写、怎么比、模板测试
_Static_assert(sizeof(blend_st)==8,"正好 8 个字节");FITS(blend_st,NVNblendState);FITS(color_st,NVNcolorState);FITS(chmask_st,NVNchannelMaskState);FITS(ds_st,NVNdepthStencilState);
// ---------- 记下来的命令 ----------
// 一条接一条，头八个字节是哪种、连头多长（8 的倍数），末尾一条 OP_END。用到的贴图抄一份在里头：原程序交完就收摊是常事
typedef struct{uint32_t op,size;}op_hdr;
enum{OP_END,OP_SET_RT,OP_CLEAR_COLOR,OP_VIEWPORT,OP_SCISSOR,OP_BIND_PROGRAM,OP_BIND_STATE,OP_BIND_VBUF,OP_BIND_VSTREAM,OP_BIND_UBO,OP_BIND_TEX,OP_DRAW,OP_COPY_B2T,OP_COPY_B2B};
enum{STATE_BLEND=0,STATE_COLOR=1,STATE_MASK=2,STATE_DEPTH=5};
typedef struct{int n;tex_t to;}p_set_rt;                                                                    // n 是 0：眼下没地方画
typedef struct{int index;float rgba[4];}p_clear_color;
typedef struct{float v[4];}p_viewport;                                                                       // 横、竖、宽、高
typedef struct{int x,y,w,h;}p_scissor;
typedef struct{const prog_t *prog;uint32_t stages;}p_bind_program;                                           // 1 顶点，2 像素
typedef struct{int kind;uint8_t bytes[8];}p_bind_state;
typedef struct{uint64_t addr;}p_bind_addr;                                                                   // 顶点从哪读、常量从哪读。只记地址，画的时候才读：原程序等我们画完了才改
typedef struct{int stride;}p_bind_vstream;
typedef struct{uint64_t handle;}p_bind_tex;                                                                  // 低 20 位贴图号，往上 12 位取样号
typedef struct{int prim,itype,count,base;uint64_t ibuf;}p_draw;                                              // itype -1：没有序号，挨着画
typedef struct{uint64_t src;tex_t tex;NVNcopyRegion r;int flags;}p_copy_b2t;                                 // 源紧挨着排
typedef struct{uint64_t from,to,n;}p_copy_b2b;
// ---------- 画架给的 ----------
void mtl_tex_init(const tex_t *t);int mtl_tex_release(tex_t *t);                                             // 原程序线程
void mtl_tex_pin(uint64_t serial);void mtl_tex_unpin(uint64_t serial);                                       // 排着队还要用，先别扔。成对
void mtl_reg_tex(int n,const tex_t *t,const view_t *v);void mtl_reg_samp(int n,const samp_par *p);           // 当场抄走
const prog_t *own_prog_record(const prog_t *p);
void mtl_set_frame(uint64_t f);void mtl_sub_begin(void);void mtl_exec(const uint8_t *p);uint64_t mtl_sub_commit(void);      // 这一行和下一行只在画图线上叫
uint64_t mtl_present(const tex_t *t,double period,const int crop[4],unsigned flags,uint64_t *copy);
uint64_t mtl_last_fence(void);int mtl_wait(uint64_t fence,uint64_t ns);
void mtl_present_wait(uint64_t ticket);void mtl_present_flush(void);
void mtl_set_present_suspended(int on);void mtl_suspend_drain(void);
// ---------- nvn.c 和 nvn_queue.c 两份之间 ----------
typedef struct tape{uint8_t *p;size_t n,room;uint64_t *pin;int pins,pinRoom,ready;struct tape *next;}tape_t;      // 一录：命令，和替它钉住的贴图。ready：录完了还没交。内存一直留着，下一录接着用
tape_t *tape_take(void);                                                                                     // 拿一盘空的。画完自己回去
uint64_t line_ink(tape_t *t),line_canvas(int i);void line_show(const tex_t *t,int i,const int crop[4]);       // 排进队伍：画一录、等第几张画布上回送完屏、上屏。还回排在第几
uint64_t line_last(void);int line_done(uint64_t k,uint64_t ns);                                              // 第几件做完、显卡也画完没有，最多等 ns
void line_pace(void);void line_owner(const char *who);                                                       // 取画布时等拍子；核对是不是一直在同一条线程上
