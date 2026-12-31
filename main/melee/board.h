// 单挑、全员一对一的界面：顶条、手动/自动、2 倍速、跳过，火绳、铜环、他身上三处、飘字。样子照 交接/试玩/看招，摆放照 交接/满屏.md。
#pragma once
#include "../app/screen.h"
#include "brawl.h"
#include "spar.h"
namespace board{
enum Key{NONE,AUTO,FAST,SKIP};
constexpr double CROSS=.62,PART=2.1,MEET=2.7;               // 开场亮相：第几秒两剑相撞、开始收、收完
struct Board{
 virtual ~Board(){}
 virtual void draw(id<MTLRenderCommandEncoder>e,id<MTLTexture>to,spar::Duel&,const Screen&,bool automatic,bool fast,double dt,float light=1)=0;      // 叠在已经画好的一格上，接着 e 往下画，画完替它收尾；light 切进切出时压暗
 virtual void meet(id<MTLRenderCommandEncoder>e,id<MTLTexture>to,spar::Duel&,const Screen&,bool automatic,bool fast,double t,double dt,float light=1)=0;      // 单挑开打以前：两人立绘逼近，两把剑相撞，再收上去变成血条
 virtual void draw(id<MTLRenderCommandEncoder>e,id<MTLTexture>to,brawl::Brawl&,const Screen&,bool fast,double dt,float light=1)=0;      // 全员一对一的
 virtual Key touch(const Screen&,float x,float y)=0;};       // 画布坐标，点着哪个开关
std::unique_ptr<Board> open(id<MTLDevice>dev,NSString*root,NSString*me,NSString*foe,int bustMe,int bustFoe,std::string*why);      // bust：两人立绘的号，-1 没有
}
