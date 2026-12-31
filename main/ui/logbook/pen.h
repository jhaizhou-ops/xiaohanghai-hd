// 写字的那支笔（pen.m）：城里的起名、海面上大本营的城名都用它
#pragma once
#import <Foundation/Foundation.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct{float x,y,w,size,wide;int max,center;const void *font;}LBPen;   // 画布坐标，wide 是画布多宽；y 是基线
enum{PEN_DONE=1,PEN_QUIT,PEN_NEXT,PEN_BACK,PEN_HIDE};      // PEN_HIDE：玩家把屏上的键盘收了
void lb_pen_open(const LBPen *p,NSString *text,NSString *hint,unsigned ink,NSString *(*fit)(NSString*,int));
int lb_pen_said(void);NSString *lb_pen_text(int finish);void lb_pen_close(void);void lb_pen_desk(void *view);
#ifdef __cplusplus
}
#endif
