// 编辑器的画面：一条船，要么立在船厂空地上，要么漂在海上。船身、帆、海用游戏那一套（gen/，见 graft.py）。
#pragma once
#include "build.h"
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#include <memory>
namespace forge {
struct Eye{float turn=.75f,lift=.16f,reach=1,x=0,y=0,z=0,far=0,raise=0;};  // 船转到哪个角度、眼睛抬多高（弧度）、多远（1 是整条船正好装下）、看着船上哪一点（格）；far 直接给几米，盖过 reach；raise 画面往上挪几成，给底下那条纸让地方
struct Show{bool sea=false;int bones=1;float planks=0;bool rest=true;float sails=1,oars=0,way=0;int weather=0;float hour=10.2f,lean=1;bool snap=false;};   // bones：骨架画不画；planks：板蒙到几成；rest：舱、桅、炮这些画不画；sails 张开几成；way 船走多快；lean 该歪的歪到几成了
struct Stud{float x,y;int look;};                                        // 铜把手画在画面的几分之几；look 0 平常 1 正抓着 2 小的
class Stage{
public:
  Stage(int w,int h,bool open=true);~Stage();                               // open：还能开到海上去
  void resize(int w,int h);int width()const,height()const;
  void art(const Art&);                                                    // 帆上手绘那幅画换了
  void ship(std::shared_ptr<const Built> near,std::shared_ptr<const Built> far);
  // 画一张。drawable 给了就上屏；back 给了就把像素抄进去
  id<MTLCommandBuffer> draw(const Eye&,const Show&,double dt,id<MTLTexture> out,id<CAMetalDrawable> drawable=nil,id<MTLBuffer> back=nil);
  float fit(float turn,bool hull=false)const;                                              // 正好装下要多远，米。hull：只管船身，桅杆出画不要紧
  void aim(const Eye &e);                                                  // 不画，只把镜头摆过去，好拿 place 先量一量
  bool place(float x,float y,float z,float at[2])const;                    // 船上一点落在画上哪儿（像素，左上角是原点）
  void ray(float px,float py,float from[3],float way[3])const;             // 反过来：画上一点看出去的那条线，船身坐标
  void marks(const std::vector<Stud>&,const std::vector<std::pair<float,float>> &trace);      // 把手和手指划过的一道，画在船台那一张的最上头
  id<MTLDevice> device()const;
private:struct Guts;std::unique_ptr<Guts> g;
};
}
