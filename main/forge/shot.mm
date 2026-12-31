// 离屏出图，自查用。shot 出.png 船（起手号或图纸文件） 场面 宽x高 转 抬 远近 [看 x y z]…　场面：bones planks whole sea，后面可带 :小时:天气:张帆
#include "stage.h"
#import <Foundation/Foundation.h>
#import <ImageIO/ImageIO.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include <fstream>
#include <sstream>
NSString* shell_path(NSString *asset){return asset;}                    // 素材都从工作目录找
using namespace forge;
int main(int n,char **a){@autoreleasepool{
  if(n<8){fprintf(stderr,"用法见文件头\n");return 1;}int W=1280,H=590;sscanf(a[4],"%dx%d",&W,&H);const double t0=CACurrentMediaTime();Stage s(W,H);const double t1=CACurrentMediaTime();
  Plan p;if(strlen(a[2])==1)p=starter(atoi(a[2]));else{std::ifstream f(a[2]);std::stringstream b;b<<f.rdbuf();if(!read(b.str(),p)){fprintf(stderr,"图纸读不了\n");return 1;}}
  std::string mode=a[3],m=mode.substr(0,mode.find(':'));Show w;float set=1;if(mode.find(':')!=std::string::npos)sscanf(mode.c_str()+mode.find(':'),":%f:%d:%f",&w.hour,&w.weather,&set);
  const auto st=m=="bones"?BONES:m=="planks"?PLANKED:WHOLE;w.bones=st!=WHOLE;w.planks=st==BONES?0:st==PLANKED?.62f:1;w.rest=st!=BONES;w.sea=m=="sea";w.sails=set;w.oars=w.sea?1:0;w.way=w.sea?.55f:0;
  Eye e;e.turn=atof(a[5]);e.lift=atof(a[6]);e.reach=atof(a[7]);auto near=std::make_shared<Built>(build(p,st)),far=std::make_shared<Built>(build(p,st,true,false));e.x=n>8?atof(a[8]):0;e.y=n>9?atof(a[9]):(near->height+near->form[4])*.5f;e.z=n>10?atof(a[10]):0;s.ship(near,far);s.art(p.art);
  auto *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:W height:H mipmapped:NO];d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;d.storageMode=MTLStorageModePrivate;id<MTLTexture> out=[s.device() newTextureWithDescriptor:d];id<MTLBuffer> back=[s.device() newBufferWithLength:size_t(W)*H*4 options:MTLResourceStorageModeShared];
  id<MTLCommandBuffer> c;const int turns=w.sea?90:set<1?75:8;for(int i=0;i<turns;i++)@autoreleasepool{c=s.draw(e,w,1/30.,out,nil,i==turns-1?back:nil);if(i%8==7)[c waitUntilCompleted];}[c waitUntilCompleted];if(c.error)NSLog(@"%@",c.error);
  CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);CGContextRef g=CGBitmapContextCreate(back.contents,W,H,8,W*4,cs,kCGImageAlphaNoneSkipFirst|kCGBitmapByteOrder32Little);CGImageRef im=CGBitmapContextCreateImage(g);auto *u=[NSURL fileURLWithPath:@(a[1])];auto o=CGImageDestinationCreateWithURL((__bridge CFURLRef)u,(__bridge CFStringRef)UTTypePNG.identifier,1,nil);CGImageDestinationAddImage(o,im,nil);CGImageDestinationFinalize(o);
  if(getenv("HANDS")){Shape h(p.hull);auto say=[&](const char *w,V3 q){float at[2];if(s.place(q.x,q.y,q.z,at))printf("@%s %.0f %.0f\n",w,at[0],at[1]);};for(int i=1;i<RIBS-1;i++){const float t=i/float(RIBS-1);for(float z:{-1.f,1.f})say(z>0?"r":"l",h.at(t,h.top(t),z,.1f)),say(z>0?"rb":"lb",h.at(t,h.keel+(h.top(t)-h.keel)*.5f,z,.1f));}say("bow",{h.bow(h.top(1)),h.top(1),0});say("stern",{h.stern(h.top(0)),h.top(0),0});say("keel",{0,h.keel,0});for(auto &c:p.clay)for(auto &l:c.at)say("clay",{l.x/h.metre,l.y/h.metre,l.z/h.metre});}
  printf("%s 三角 %d 显卡 %.2f 毫秒，开场 %.1f 秒\n",a[1],near->triangles,1e3*(c.GPUEndTime-c.GPUStartTime),t1-t0);return 0;}}
