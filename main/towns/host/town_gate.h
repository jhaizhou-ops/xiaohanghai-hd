// 城镇代码和画图后端（easel.m）之间的全部接头。
#pragma once
extern __strong id<MTLDevice> *const gate_dev;
extern __strong id<MTLSharedEvent> *const gate_event;
extern _Atomic uint64_t *const gate_frame;
extern __strong id<MTLCommandQueue> *const gate_queue;
#define g_dev (*gate_dev)
#define g_queue (*gate_queue)                               // 城里画图全走这一条，先交的先画。每条队列驱动都要另备几十 MB
#define g_ext_ev (*gate_event)
#define g_cur_frame (*gate_frame)
#define MLOG(...) dm_log("[dm] [nvn-mtl] " __VA_ARGS__)
id<MTLCommandBuffer> gate_page(void);                       // 上屏这一帧要画的都攒在这一张里，最后和送上屏幕那一趟一起交
void gate_page_done(int wait);                              // 现在就交；wait：等到最近交出去的那张画完（处理器要改显卡正在读的贴图之前）
int gate_same(void);                                        // 原程序这一格和上一格画的一模一样
int gate_asked(void);                                       // 这一帧要截图
void gate_blank(id<MTLTexture> t);                          // 告诉画架这张是全透明的，叠上来等于没画
void gate_finish_gpu(void);                                 // 等交出去的都画完
void gate_present_shot(id<MTLTexture> src, const char *path, const int crop[4], uint64_t ev_val, int *ready);
// 老接口的显卡指令自己拿着用到的贴图，不用登记常驻，也不用等画完再放
#define res_add(r) ((void)(r))
#define res_remove(r) ((void)(r))
#define res_commit() ((void)0)
#define defer_obj_release(o) ((void)(o))
#define mtl_finish_gpu gate_finish_gpu
#define present_shot gate_present_shot
