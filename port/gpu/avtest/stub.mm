// 测试程序不开窗口：mtl.mm、fnd.mm 要的那几个窗口函数在这儿垫上
#include "inc/ui.h"
#include "stage.h"
double stage_now(void){return CACurrentMediaTime();}void stage_until(double){}
void kit_onThread(id,void(^f)(void),bool){f();}
