// 海、船、城、海战的源码原样并进来，和规则内核不在时的几个空口子。shot.mm（出帧）、stage.mm（开窗口）共用
#include "sea_make.mm"
#include "sea_step.mm"
#include "sea_draw.mm"
#include "sea_shapes.mm"
#ifdef VOYAGE97
// 航行整幕：规则内核不在这儿，测试场面也不查它的账。船台、纹章设计页不带
extern "C" void core_books(CoreBooks *b){memset(b,0,sizeof *b);}
extern "C" bool core_settle(int,const RulesOutcome*,CoreSpoils*){return false;}
extern "C" int lamp_dark(double){return 0;}
void Sea::slipMake(){}
#endif
NSString *shell_path(NSString *n){NSString *up=[@"../../" stringByAppendingString:n];return ![NSFileManager.defaultManager fileExistsAtPath:n]&&[NSFileManager.defaultManager fileExistsAtPath:up]?up:n;}      // 航行在 main/coasts/sailing 里跑，单船在 main/ 里跑
