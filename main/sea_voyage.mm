// 航行的窗口
#include "sea.h"
#ifdef VOYAGE97
static void check(Cmd cb){
 [cb waitUntilCompleted];if(cb.error){NSLog(@"%@",cb.error);exit(2);}
}
#include "app/warm.inc"
#include "play/cheat/lane.hpp"
#include "voyage.inc"
#endif
