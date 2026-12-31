// 离线核对：把一局按格画出来存图或存视频，顺便记每格毫秒。
// 用法：melee main目录 局.json 输出目录(或 -) [宽 高 起 止 步长]
#import <Cocoa/Cocoa.h>
#include <vector>
#include <algorithm>
#include "melee.h"
#include "vista.h"
extern "C" int hand_now(void){return 0;}
extern "C" const char*hand_word(int){return "";}      // 核对工具没有输入层：一律按触屏写提示
int main(int argc,char**argv){@autoreleasepool{
 if(argc<4)return 1;auto dev=MTLCreateSystemDefaultDevice();auto q=[dev newCommandQueue];NSString*err=nil;double t0=CACurrentMediaTime();NSData*j=[NSData dataWithContentsOfFile:@(argv[2])];auto m=meleeOpen(dev,@(argv[1]),j?[NSJSONSerialization JSONObjectWithData:j options:0 error:nil]:nil,&err);if(!m){fprintf(stderr,"%s\n",err.UTF8String);return 2;}double t1=CACurrentMediaTime();
 int W=argc>4?atoi(argv[4]):1280,H=argc>5?atoi(argv[5]):720,a=argc>6?atoi(argv[6]):0,b=argc>7?atoi(argv[7]):m->count(),step=argc>8?atoi(argv[8]):1;b=std::min(b,m->count());NSString*out=@(argv[3]);bool raw=[out isEqual:@"raw"],save=!raw&&![out isEqual:@"-"];
 auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:W height:H mipmapped:NO];d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;d.storageMode=MTLStorageModeShared;id<MTLTexture> t=[dev newTextureWithDescriptor:d];
 std::vector<double> gpu,first;std::vector<uint8_t> px(size_t(W)*H*4);
 for(int n=a;n<b;n+=step)@autoreleasepool{
  m->want(n);double w=CACurrentMediaTime();while(!m->ready(n))usleep(200);if(n==a)fprintf(stderr,"打开 %.0f 毫秒，第一格到齐 %.0f 毫秒\n",(t1-t0)*1e3,(CACurrentMediaTime()-w)*1e3);
  auto cb=[q commandBuffer];Vista v;v.time=n/24.;v.sway=vista::rock(v.time,.3f);v.omen=2.f*(n-a)/std::max(1,b-a);m->draw(cb,t,n,v);[cb commit];[cb waitUntilCompleted];if(cb.error)NSLog(@"%@",cb.error);gpu.push_back((cb.GPUEndTime-cb.GPUStartTime)*1e3);
  if(raw||save){[t getBytes:px.data() bytesPerRow:W*4 fromRegion:MTLRegionMake2D(0,0,W,H) mipmapLevel:0];if(raw)fwrite(px.data(),1,px.size(),stdout);else{auto c=CGColorSpaceCreateDeviceRGB();auto x=CGBitmapContextCreate(px.data(),W,H,8,W*4,c,kCGBitmapByteOrder32Little|kCGImageAlphaNoneSkipFirst);auto im=CGBitmapContextCreateImage(x);auto r=[[NSBitmapImageRep alloc] initWithCGImage:im];[[r representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:[out stringByAppendingFormat:@"/%04d.png",n] atomically:YES];CGImageRelease(im);CGContextRelease(x);CGColorSpaceRelease(c);}}
 }
 auto s=m->stats();auto z=gpu;std::sort(z.begin(),z.end());double sum=0;for(double v:z)sum+=v;fprintf(stderr,"%zu 格 %dx%d 显卡毫秒 平均 %.1f 中位 %.1f 九成五 %.1f 最大 %.1f（第 %d 格）；录命令 平均 %.2f 最大 %.2f；备料 平均 %.1f 最大 %.1f；缺图 %d %s\n",z.size(),W,H,sum/z.size(),z[z.size()/2],z[size_t(z.size()*.95)],z.back(),a+step*int(std::max_element(gpu.begin(),gpu.end())-gpu.begin()),s.cpuSum/std::max(1,s.frames)*1e3,s.cpuMax*1e3,s.loadSum/std::max(1,s.loads)*1e3,s.loadMax*1e3,s.missing,s.firstMissing.c_str());
}}
