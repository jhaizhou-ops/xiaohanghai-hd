// 片子对数：同一份源码，Mac 用苹果的解码器，Windows 用 port/gpu/av*.mm 的替身。每格每个平面出一个校验数，两边逐行比（av.py 对片）。
// film <清单> <落盘目录或 -> <项目…>；项目：mov=路径=制式(v 双平面 | b 四通道)、pack=路径=缩几倍、loop=宽x高=格数（压一圈再解回来）；落盘目录给了就把每段头三格的原始字节存下来
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <AVFoundation/AVFoundation.h>
#import <VideoToolbox/VideoToolbox.h>
#import <CoreVideo/CoreVideo.h>
#include <algorithm>
#include <map>
#include <mutex>
#include <string>
#include <vector>
#define PACK_MOVIE
#include "pack/pack.h"
#include "loop105.h"
static FILE *out;static std::string dir;static id<MTLDevice> dev;static CVMetalTextureCacheRef cache;static double spent;static int frames;
static uint64_t sum(const uint8_t *p,size_t row,size_t w,size_t h){uint64_t a=1469598103934665603ull;for(size_t y=0;y<h;y++)for(size_t x=0;x<w;x++)a=(a^p[y*row+x])*1099511628211ull;return a;}
static std::string look(CVPixelBufferRef p,const std::string &name,int n,bool gpu){
 char t[256];std::string o;CVPixelBufferLockBaseAddress(p,kCVPixelBufferLock_ReadOnly);const size_t planes=CVPixelBufferGetPlaneCount(p);
 for(size_t i=0;i<(planes?planes:1);i++){const size_t w=planes?CVPixelBufferGetWidthOfPlane(p,i):CVPixelBufferGetWidth(p),h=planes?CVPixelBufferGetHeightOfPlane(p,i):CVPixelBufferGetHeight(p),row=planes?CVPixelBufferGetBytesPerRowOfPlane(p,i):CVPixelBufferGetBytesPerRow(p),b=planes?1+i:4;auto q=(const uint8_t*)(planes?CVPixelBufferGetBaseAddressOfPlane(p,i):CVPixelBufferGetBaseAddress(p));
  const uint64_t s=sum(q,row,w*b,h);snprintf(t,sizeof t," %zux%zu:%016llx",w,h,(unsigned long long)s);o+=t;
  if(dir!="-"&&n<3){FILE *f=fopen((dir+"/"+name+"."+std::to_string(n)+"."+std::to_string(i)+".raw").c_str(),"wb");for(size_t y=0;y<h;y++)fwrite(q+y*row,1,w*b,f);fclose(f);}
  if(gpu&&planes){      // 贴图那条路：取成显卡的贴图，再读回来，得和内存里的一样
   CVMetalTextureRef r=nullptr;if(CVMetalTextureCacheCreateTextureFromImage(nullptr,cache,p,nullptr,i?MTLPixelFormatRG8Unorm:MTLPixelFormatR8Unorm,w,h,i,&r)||!r){o+=" 贴图没取成";continue;}
   id<MTLTexture> x=CVMetalTextureGetTexture(r);std::vector<uint8_t> v(w*b*h);[x getBytes:v.data() bytesPerRow:w*b fromRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0];if(sum(v.data(),w*b,w*b,h)!=s)o+=" 贴图和内存不一样";CFRelease(r);}}
 CVPixelBufferUnlockBaseAddress(p,kCVPixelBufferLock_ReadOnly);return o;}
static void mov(const std::string &path,char kind,const std::string &name){
 AVURLAsset *a=[AVURLAsset URLAssetWithURL:[NSURL fileURLWithPath:@(path.c_str())] options:nil];AVAssetTrack *k=[a tracksWithMediaType:AVMediaTypeVideo].firstObject;if(!k){fprintf(out,"%s 打不开\n",name.c_str());return;}
 AVAssetReader *r=[AVAssetReader assetReaderWithAsset:a error:nil];const int f=kind=='b'?kCVPixelFormatType_32BGRA:kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange;AVAssetReaderTrackOutput *o=[AVAssetReaderTrackOutput assetReaderTrackOutputWithTrack:k outputSettings:@{(id)kCVPixelBufferPixelFormatTypeKey:@(f)}];[r addOutput:o];[r startReading];
 for(int n=0;;n++)@autoreleasepool{const double t=CACurrentMediaTime();CMSampleBufferRef s=[o copyNextSampleBuffer];spent+=CACurrentMediaTime()-t;if(!s){fprintf(out,"%s 共 %d 格\n",name.c_str(),n);break;}frames++;fprintf(out,"%s %d%s\n",name.c_str(),n,look(CMSampleBufferGetImageBuffer(s),name,n,n<2).c_str());CFRelease(s);}}
static void pack(const std::string &path,int cut,const std::string &name){
 PackMovie m;if(!pack_movie_open(&m,path.c_str())){fprintf(out,"%s 打不开\n",name.c_str());return;}
 for(int v=0;v<int(m.moves);v++)for(int g=0;g*m.move[v].gop<m.move[v].frames;g++)for(int track=0;track<3;track++){
  // 奥义片只有两路，解码参数段里第三路长度对不上：和游戏一样只走前两路
  if(name.find("reel")==0&&track==2)continue;auto all=std::make_shared<std::map<int,CVPixelBufferRef>>();auto gate=std::make_shared<std::mutex>();const double t=CACurrentMediaTime();
  // STEP=几：一节分几格一回地喂，游戏里的人就是这么播的。解码器要是每回清空，下一回缺参考帧，悄悄从头重解：画面不错，时间翻几倍
  static const int step=getenv("STEP")?atoi(getenv("STEP")):0;auto take=^(int f,CVPixelBufferRef im){std::lock_guard<std::mutex> l(*gate);(*all)[f]=CVPixelBufferRetain(im);};int ok=1;
  PackStream w;ok=pack_stream_open(&w,&m,v,g,track,cut);for(uint32_t i=step?step:w.n;ok&&w.at<w.n;i+=step)ok=pack_stream_feed(&w,MIN(i,w.n),take);if(ok)pack_stream_close(&w);spent+=CACurrentMediaTime()-t;frames+=int(all->size());if(!ok)fprintf(out,"%s 段%d 节%d 路%d 没解全\n",name.c_str(),v,g,track);
  for(auto &[f,p]:*all){const std::string who=name+"-"+std::to_string(v)+"-"+std::to_string(g)+"-"+std::to_string(track);fprintf(out,"%s 段%d 路%d 格%d%s\n",name.c_str(),v,track,f,look(p,who,(v|g)?9:f,!v&&!g&&f<2).c_str());CVPixelBufferRelease(p);}}
 pack_decoder_rest();pack_movie_close(&m);}
// 活动画面压一圈：拿赌场片子的画面当素材画进空白图，走 loop105.h 原样那套压、解、绕圈，看解回来差多少
static void loop(const std::string &path,int lead){
 AVURLAsset *a=[AVURLAsset URLAssetWithURL:[NSURL fileURLWithPath:@(path.c_str())] options:nil];AVAssetTrack *k=[a tracksWithMediaType:AVMediaTypeVideo].firstObject;AVAssetReader *r=[AVAssetReader assetReaderWithAsset:a error:nil];AVAssetReaderTrackOutput *o=[AVAssetReaderTrackOutput assetReaderTrackOutputWithTrack:k outputSettings:@{(id)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange)}];[r addOutput:o];[r startReading];
 std::vector<std::vector<uint8_t>> want;auto film=std::make_shared<Loop105>(dev,1152,768,lead);const int N=30;
 auto put=[&](id<MTLTexture> t,const std::vector<uint8_t> &v,size_t at,size_t w,size_t h,size_t b){[t replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:v.data()+at bytesPerRow:w*b];};
 for(int n=0;n<N;n++)@autoreleasepool{CMSampleBufferRef s=[o copyNextSampleBuffer];CVPixelBufferRef p=CMSampleBufferGetImageBuffer(s);CVPixelBufferLockBaseAddress(p,1);std::vector<uint8_t> v;for(int i=0;i<2;i++)for(size_t y=0;y<CVPixelBufferGetHeightOfPlane(p,i);y++){auto q=(const uint8_t*)CVPixelBufferGetBaseAddressOfPlane(p,i)+y*CVPixelBufferGetBytesPerRowOfPlane(p,i);v.insert(v.end(),q,q+1152);}CVPixelBufferUnlockBaseAddress(p,1);CFRelease(s);auto g=film->blank();if(!g){printf("没拿到空白图\n");return;}put(g->y,v,0,1152,768,1);put(g->c,v,1152*768,576,384,2);want.push_back(std::move(v));film->take(g,n==N-1);}
 const double t=CACurrentMediaTime();if(!film->finish()){printf("压不成\n");return;}const double pressed=CACurrentMediaTime()-t;double worst=99,sum=0;int k0=0;const int lap=N-lead;for(int n=0;n<lap*2;n++){auto g=film->page(n,true);if(!g){printf("第 %d 格没有\n",n);return;}std::vector<uint8_t> v(1152*768*3/2);[g->y getBytes:v.data() bytesPerRow:1152 fromRegion:MTLRegionMake2D(0,0,1152,768) mipmapLevel:0];[g->c getBytes:v.data()+1152*768 bytesPerRow:1152 fromRegion:MTLRegionMake2D(0,0,576,384) mipmapLevel:0];double e=0;auto &w=want[lead+n%lap];for(size_t i=0;i<v.size();i++)e+=(v[i]-w[i])*(v[i]-w[i]);const double q=10*log10(255*255/(e/v.size()+1e-9));worst=fmin(worst,q);sum+=q;k0++;}
 printf("压一圈 %d 格绕两圈：和原图比平均 %.1f 分贝，最差 %.1f 分贝；等压完 %.0f 毫秒\n",lap,sum/k0,worst,1000*pressed);}
// 单挑同屏两人：两人各三路一起解一节、取成贴图，量这一节从开始到能画要多久
static void duo(const std::string &a,const std::string &b){PackMovie *m=new PackMovie[2];if(!pack_movie_open(m,a.c_str())||!pack_movie_open(m+1,b.c_str()))return;std::vector<double> all;
 for(int v=0;v<int(MIN(m[0].moves,m[1].moves))&&all.size()<60;v++)for(int g=0;g*12<MIN(m[0].move[v].frames,m[1].move[v].frames);g++)@autoreleasepool{const double t=CACurrentMediaTime();__block std::vector<CVMetalTextureRef> *own=new std::vector<CVMetalTextureRef>[6];dispatch_apply(6,DISPATCH_APPLY_AUTO,^(size_t k){auto *mine=own+k;pack_movie_read(m+k/3,v,g,int(k%3),^(int f,CVPixelBufferRef im){for(int i=0;i<2;i++){CVMetalTextureRef r=nullptr;CVMetalTextureCacheCreateTextureFromImage(nullptr,cache,im,nullptr,i?MTLPixelFormatRG8Unorm:MTLPixelFormatR8Unorm,CVPixelBufferGetWidthOfPlane(im,i),CVPixelBufferGetHeightOfPlane(im,i),i,&r);mine->push_back(r);}});});all.push_back(CACurrentMediaTime()-t);for(int k=0;k<6;k++)for(auto r:own[k])CFRelease(r);delete[] own;CVMetalTextureCacheFlush(cache,0);[[[dev newCommandQueue] commandBuffer] commit];}
 std::sort(all.begin(),all.end());if(!all.empty())printf("两人同屏 %d 节，一节十二格半秒：中位 %.1f 毫秒，最慢 %.1f 毫秒，合每格 %.2f\n",int(all.size()),1000*all[all.size()/2],1000*all.back(),1000*all[all.size()/2]/12);pack_decoder_rest();}
int main(int c,char **v){@autoreleasepool{out=fopen(v[1],"wb");dir=v[2];dev=MTLCreateSystemDefaultDevice();CVMetalTextureCacheCreate(nullptr,nullptr,dev,nullptr,&cache);
 for(int i=3;i<c;i++){std::string s=v[i];const auto a=s.find('='),b=s.rfind('=');const std::string k=s.substr(0,a),p=s.substr(a+1,b-a-1),x=s.substr(b+1),q=p.substr(0,p.rfind('.')),n=q.substr(q.rfind('/')+1);spent=0;frames=0;if(k=="mov")mov(p,x[0],n);else if(k=="loop")loop(p,atoi(x.c_str()));else if(k=="duo")duo(p,x);else if(k=="pack")pack(p,atoi(x.c_str()),(p.find("/reel/")!=p.npos?"reel-":"")+n+"x"+x);if(frames)printf("%s：%d 格，每格 %.2f 毫秒\n",s.c_str(),frames,1000*spent/frames);}
 fclose(out);}return 0;}
