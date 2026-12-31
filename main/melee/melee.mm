// 白刃战实时播放：读一局的调度，按 stage.mm 的先后一层层画。画法见 melee.metal，奥义的编排见 spell.h。
#import <Foundation/Foundation.h>
#import <MetalPerformanceShaders/MetalPerformanceShaders.h>
#import <ImageIO/ImageIO.h>
#import <CoreGraphics/CoreGraphics.h>
#include <compression.h>
#include <vector>
#include <map>
#include <mutex>
#include <atomic>
#include <cmath>
#include "melee.h"
#include "../app/device.h"
#include "rules.h"
#include "figures.h"
#include "bout.h"
#include "spell.h"
#include "vista.h"
#import <QuartzCore/QuartzCore.h>
__asm__(".linker_option \"-framework\", \"VideoToolbox\"\n.linker_option \"-framework\", \"CoreMedia\"\n.linker_option \"-framework\", \"CoreVideo\"");      // 用到它的程序不用另写
using namespace std;using simd::float2;using simd::float3;using simd::float4;using simd::normalize;
using namespace spell;                                       // Op 和各种笔的编号
typedef id<MTLTexture> Tex;typedef id<MTLBuffer> Buf;typedef id<MTLRenderCommandEncoder> Enc;
namespace{
constexpr float K=2,LW=3520,LH=1800;
double now(){return CACurrentMediaTime();}
double val(NSDictionary*f,NSString*k){return [f[k] doubleValue];}
double at(NSArray*a,int i){return [a[i] doubleValue];}
float4 tint(int c,float a){return {((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,a};}
// ———— 和 melee.metal 同名的结构，逐字段对齐 ————
struct View{float3 mx,my,ix,iy;float2 size,fit;float at,cam,time,pad;};
struct Quad{float3 mx,my,mw;float4 rect,tint,misc;};      // mw：地面这类平躺的面要除的那一行，立着的面是 0,0,1
struct Cast{float4 a,b;float2 sole[4];int soles,flip;float alpha,up;float4 leg[4];int legs,used;float bodyX,pad;};
struct Fig{float4 m0,m1,box,leg[4],tone[4],geo;int legs,flip,tones,mirror;float alpha,foot,pad0,pad1;float4 sun,sky,key,back;};
struct World{float4 img,in_,out_,how,tint,ink,flags,more;};
struct Bit{float4 at,rot,spin,more;};
struct Shape{float4 m;float2 o,half_;float4 col,p;};
struct Arc{float2 A,B,C;float w,pad;float4 col,m;float2 o,lo,hi,z;};
struct Fan{float4 m;float2 o,c;float turn[8],far[8];float n,alpha,z[2];};      // 刀抡过去的一片薄光：绕 c，一路转过的角度和半径
static_assert(sizeof(View)==96&&sizeof(Quad)==96&&sizeof(Cast)==160&&sizeof(Fig)==288&&sizeof(Op)==128&&sizeof(World)==128&&sizeof(Shape)==64&&sizeof(Arc)==96&&sizeof(Fan)==112,"和着色器对不上");
// 平面仿射，竖着看：先右乘的先做
struct Aff{double a=1,b=0,c=0,d=1,x=0,y=0;
 Aff on(Aff q)const{return {q.a*a+q.b*c,q.a*b+q.b*d,q.c*a+q.d*c,q.c*b+q.d*d,q.x*a+q.y*c+x,q.x*b+q.y*d+y};}      // 先做 q，再做自己
 Aff move(double u,double v)const{return on({1,0,0,1,u,v});}
 Aff size(double u,double v)const{return on({u,0,0,v,0,0});}
 Aff turn(double r)const{return on({cos(r),sin(r),-sin(r),cos(r),0,0});}
 Aff inverse()const{double k=1/(a*d-b*c);return {d*k,-b*k,-c*k,a*k,(c*y-d*x)*k,(b*x-a*y)*k};}
 float3 rx()const{return {float(a),float(c),float(x)};}float3 ry()const{return {float(b),float(d),float(y)};}
};
struct Side{shared_ptr<Cel> cel;Fig fig;Cast cast;bool shown,mirror;Fig refl;};
struct Ops{Buf file,dots;vector<Tex> tex;const Op*op=nullptr;uint32_t nops=0,triAt=0,moteAt=0;};      // 奥义的一格：笔、光点、三角、成群的小图排在一块显存里
// 一对人的一格：两个人、影子、尘土、火星。坐标都是单挑那块 1280×720 画布上的，站到甲板哪里由 Player::spot 摆
struct Duel{Side side[2];vector<simd_float4> contact;int nd[2]={0,0},attacker=0;vector<Shape> dust,halo,shape;vector<Arc> arc;vector<Fan> fan;float at=0;};
struct Frame{atomic<bool> ready{false};bool bad=false;vector<Duel> duel;shared_ptr<Ops> ops;float oat=0,deck=0,mood=0,ink=0;double cam[4]={0,1,0,0};
 bool scene=false,over=false,noshade=false;World world;shared_ptr<Plate> paint,front;vector<pair<Quad,Tex>> props;bool title=false;Quad card;Tex cardT;
 float flare=0;bool shatter=false;World broken;shared_ptr<Plate> brokenT;vector<Bit> back,fore;float4 core;};
struct Shards{Tex lab,rim;vector<Bit> bits;struct B{double x,y,r,dx,dy,w,tw,ax,z,late;};vector<B> b;float qx=1e9;};
double grain(int x,int y){unsigned h=x*374761393u+y*668265263u;h=(h^(h>>13))*1274126177u;return ((h^(h>>16))&65535)/65535.;}
double cloud(double x,double y){double i=floor(x),j=floor(y),u=x-i,v=y-j;u=u*u*(3-2*u);v=v*v*(3-2*v);auto g=[&](int a,int b){return grain(int(i)+a,int(j)+b);};return (g(0,0)*(1-u)+g(1,0)*u)*(1-v)+(g(0,1)*(1-u)+g(1,1)*u)*v;}

struct Player:Melee{
 id<MTLDevice> dev;id<MTLLibrary> lib;NSString*root;NSArray*score;Figures figures;Reels reels;int N=0;
 struct Place{double x,z,share=0,at=0,lo=0,hi=0;bool spread=false;};vector<Place> spots;vector<int> deep;      // 每对站在哪（米）：沿船身离正中多远、离单挑那个镜头多远；deep 是从远到近的次序
 struct{double back,eye,f,horizon;} lens;                     // 镜头：比单挑退后几米、眼高、焦距、地平线在画布第几行
 map<string,id<MTLRenderPipelineState>> pipes;mutex lock;map<string,Tex> still;vector<shared_ptr<Frame>> F;vector<char> asked;int low=0,high=0;
 dispatch_queue_t q;dispatch_group_t busy;atomic<bool> stop{false};MeleeStats st;NSDictionary*hull;vector<Tex> plate,drop;shared_ptr<vista::Theatre> theatre;Shards shards;id<MTLCommandQueue> setup;map<string,Tex> pool;map<float,MPSImageGaussianBlur*> blurs;Tex flat;
 ~Player(){stop=true;dispatch_group_wait(busy,DISPATCH_TIME_FOREVER);}
 int count()override{return N;}
 MeleeStats stats()override{lock_guard<mutex> g(lock);return st;}
 // ———— 管线 ————
 enum Mix{REPLACE,OVER,ADD,SCREEN};
 id<MTLRenderPipelineState> pipe(const char*v,const char*f,MTLPixelFormat fmt,Mix m,int samples=1){
  string k=string(v)+f+to_string(fmt)+to_string(m)+to_string(samples);auto it=pipes.find(k);if(it!=pipes.end())return it->second;
  auto d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[lib newFunctionWithName:@(v)];d.fragmentFunction=[lib newFunctionWithName:@(f)];auto c=d.colorAttachments[0];c.pixelFormat=fmt;d.rasterSampleCount=samples;
  if(m!=REPLACE){c.blendingEnabled=YES;c.sourceRGBBlendFactor=c.sourceAlphaBlendFactor=MTLBlendFactorOne;c.destinationRGBBlendFactor=c.destinationAlphaBlendFactor=m==ADD?MTLBlendFactorOne:m==SCREEN?MTLBlendFactorOneMinusSourceColor:MTLBlendFactorOneMinusSourceAlpha;}
  NSError*e=nil;auto p=[dev newRenderPipelineStateWithDescriptor:d error:&e];if(!p){NSLog(@"白刃战管线 %s/%s：%@",v,f,e);abort();}pipes[k]=p;return p;}
 Tex target(const char*name,int w,int h,MTLPixelFormat fmt,int mips=1,int samples=1){
  string k=string(name)+to_string(w)+"x"+to_string(samples);auto&t=pool[k];if(t)return t;auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt width:w height:h mipmapped:NO];d.mipmapLevelCount=mips;d.storageMode=samples>1?MTLStorageModeMemoryless:MTLStorageModePrivate;d.usage=MTLTextureUsageRenderTarget|(samples>1?0:MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite);
  if(samples>1){d.textureType=MTLTextureType2DMultisample;d.sampleCount=samples;}t=[dev newTextureWithDescriptor:d];return t;}
 Enc pass(id<MTLCommandBuffer> cb,Tex t,bool clear=true,Tex ms=nil){auto p=[MTLRenderPassDescriptor new];auto c=p.colorAttachments[0];c.texture=ms?ms:t;c.clearColor=MTLClearColorMake(0,0,0,0);c.loadAction=clear?MTLLoadActionClear:MTLLoadActionLoad;c.storeAction=ms?MTLStoreActionMultisampleResolve:MTLStoreActionStore;if(ms)c.resolveTexture=t;return [cb renderCommandEncoderWithDescriptor:p];}
 void blur(id<MTLCommandBuffer> cb,Tex a,Tex b,float s){auto&m=blurs[s];if(!m){m=[[MPSImageGaussianBlur alloc] initWithDevice:dev sigma:s];m.edgeMode=MPSImageEdgeModeZero;}[m encodeToCommandBuffer:cb sourceTexture:a destinationTexture:b];}
 // ———— 读图 ————
 Tex upload(const void*p,int w,int h,MTLPixelFormat fmt,int row,bool mips){auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt width:w height:h mipmapped:mips];d.usage=MTLTextureUsageShaderRead;d.storageMode=MTLStorageModeShared;Tex t=[dev newTextureWithDescriptor:d];[t replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:p bytesPerRow:row];
  if(mips){auto cb=[setup commandBuffer];auto b=[cb blitCommandEncoder];[b generateMipmapsForTexture:t];[b endEncoding];[cb commit];[cb waitUntilCompleted];}return t;}
 Tex picture(NSString*path,bool mips){auto s=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:path],nil);if(!s)return nil;auto im=CGImageSourceCreateImageAtIndex(s,0,nil);CFRelease(s);if(!im)return nil;int w=CGImageGetWidth(im),h=CGImageGetHeight(im);vector<uint8_t> b(size_t(w)*h*4);
  auto cs=CGImageGetColorSpace(im);bool rgb=cs&&CGColorSpaceGetModel(cs)==kCGColorSpaceModelRGB;auto sp=rgb?CGColorSpaceRetain(cs):CGColorSpaceCreateDeviceRGB();      // 用图自己的色彩空间画，等于原值照抄，离线也是这样
  auto c=CGBitmapContextCreate(b.data(),w,h,8,w*4,sp,kCGBitmapByteOrder32Little|kCGImageAlphaPremultipliedFirst);CGContextSetBlendMode(c,kCGBlendModeCopy);CGContextDrawImage(c,CGRectMake(0,0,w,h),im);CGContextRelease(c);CGColorSpaceRelease(sp);CGImageRelease(im);return upload(b.data(),w,h,MTLPixelFormatBGRA8Unorm,w*4,mips);}
 NSString*place(NSString*p){NSRange r=[p rangeOfString:@"/qa/boarding/solo/fray/"];return r.location==NSNotFound?p:[root stringByAppendingString:[p substringFromIndex:r.location]];}
 // 几格同时在备料，常要同一张图：先来的做，后来的等着用它那张，不各做一份
 map<string,shared_ptr<mutex>> gates;shared_ptr<mutex> gate(const string&k){lock_guard<mutex> g(lock);auto&m=gates[k];if(!m)m=make_shared<mutex>();return m;}
 Tex keep(string k,Tex(^make)()){auto m=gate(k);lock_guard<mutex> w(*m);{lock_guard<mutex> g(lock);auto it=still.find(k);if(it!=still.end())return it->second;}Tex t=make();lock_guard<mutex> g(lock);return still[k]=t;}
 Tex kept(NSString*path){path=place(path);return keep(path.UTF8String,^{return picture(path,true);});}
 // 逐格的背景，路径还是原图的：…/<部>/plates/<段>_<号>。不是逐格的，部是空的
 static Reels::Spot spot(NSString*path){NSArray*d=path.pathComponents;if(d.count<3||![d[d.count-2] isEqual:@"plates"])return {};const string s=path.lastPathComponent.stringByDeletingPathExtension.UTF8String;const size_t cut=s.rfind('_');return {[d[d.count-3] UTF8String],s.substr(0,cut),atoi(s.c_str()+cut+1)};}
 shared_ptr<Plate> scenery(NSString*path){                   // 奥义的世界：手绘的一张用到底；逐格的从那一部的箱子里取
  NSString*n=path.lastPathComponent.stringByDeletingPathExtension;shared_ptr<Plate> p;
  if(auto s=spot(path);!s.part.empty())p=reels.get(dev,[root stringByAppendingString:@"/melee/spell/reel"],s);
  else if(Tex t=keep(n.UTF8String,^{return pack_texture(dev,[root stringByAppendingFormat:@"/melee/spell/world/%@.pack",n].fileSystemRepresentation);}))p=make_shared<Plate>(),p->luma=t;
  if(!p)lost(path.UTF8String);return p;}
 void lost(const string&what){lock_guard<mutex> g(lock);if(!st.missing++)st.firstMissing=what;}
 // ———— 奥义：编排在 spell.h，这里把要用的图找来 ————
 map<string,shared_ptr<const Book>> books;map<string,__weak Tex> loose;      // 奥义的图很多，只留眼前这几格在用的
 Tex pic(const string&k,Tex(^make)()){auto m=gate(k);lock_guard<mutex> w(*m);{lock_guard<mutex> g(lock);if(Tex t=loose[k])return t;}Tex t=make();if(!t)lost(k);lock_guard<mutex> g(lock);loose[k]=t;return t;}
 map<string,pair<Tex,int>> swirls;map<string,vector<int>> ends;
 Tex grains(const vector<array<double,3>>&v,int until){              // 一张或四张乱流并成一张图；种子只分两种，花纹看不出重样。一张十三兆，又要现算，隔几格重算会卡：留到第 until 格，这一招最后一次用它
  string k;for(auto&q:v)k+=to_string(int(q[0])&1)+","+to_string(q[1])+","+to_string(q[2])+";";Tex t=pic(k,^{const int n=1500,c=int(v.size());vector<shared_ptr<const Grain>> w;for(auto&q:v)w.push_back(noise(int(q[0])&1,q[1],q[2]));vector<uint8_t> b(size_t(n)*n*c);for(int i=0;i<c;i++){auto p=w[i]->data();for(int j=0;j<n*n;j++)b[j*c+i]=p[j]>>8;}return upload(b.data(),n,n,c==1?MTLPixelFormatR8Unorm:MTLPixelFormatRGBA8Unorm,n*c,true);});lock_guard<mutex> g(lock);auto&w=swirls[k];w={t,max(w.second,until)};return t;}
 // 这张图这一招里最后用在第几格
 int lastly(const Book&b,const string&who,int side,bool last,uint32_t pic){lock_guard<mutex> g(lock);auto&v=ends[who+to_string(side)+to_string(last)];if(v.empty()){v.resize(pics(b).size());for(int k=0,E=last?rule(b).stop:rule(b).end;k<E;k++)for(int i:uses(b,side,last,k))v[i]=k;}return v[pic];}
 Tex rows(string k,const vector<array<double,4>>&v){return keep(k,^{const int n=1500;vector<uint8_t> b;for(auto&q:v){auto p=noise(int(q[0]),q[1],q[2]);for(int j=0;j<n;j++)b.push_back((*p)[int(q[3])*n+j]>>8);}return upload(b.data(),n,int(v.size()),MTLPixelFormatR8Unorm,n,false);});}
 Tex sheet(const Pic&p){return pic(p.name,^Tex{NSString*f=[root stringByAppendingFormat:@"/melee/spell/pics/%s",p.name.c_str()];if([f hasSuffix:@".webp"])return picture(f,true);NSData*d=[NSData dataWithContentsOfFile:f];if(!d)return nil;vector<uint8_t> b(size_t(p.w)*p.h*4);const size_t n=compression_decode_buffer(b.data(),b.size(),(const uint8_t*)d.bytes,d.length,nullptr,COMPRESSION_ZLIB),c=n/(size_t(p.w)*p.h);return upload(b.data(),p.w,p.h,c==1?MTLPixelFormatR8Unorm:MTLPixelFormatRGBA8Unorm,p.w*c,true);});}
 // 人影、镜中人：从贴图包里取那一格，只要颜色和轮廓，不打光。box 是要素材里的哪一块
 // 画完才登记：几格同时在备，登记早了，别的格会拿到还没画好的空图，幻影就少一个
 Tex melt(const string&key,int n,const Cel&c,float4 box,int w,int h){return pic(key+"/"+to_string(n),^{auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:YES];d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;d.storageMode=MTLStorageModePrivate;Tex t=[dev newTextureWithDescriptor:d];auto cb=[setup commandBuffer];
   struct{float4 want,have;}q={box,{c.box[0],c.box[1],c.box[2],c.box[3]}};Enc e=pass(cb,t);[e setRenderPipelineState:bare];[e setFragmentBytes:&q length:sizeof q atIndex:0];[e setFragmentTextures:c.tex withRange:NSMakeRange(0,3)];full(e);[e endEncoding];auto b=[cb blitCommandEncoder];[b generateMipmapsForTexture:t];[b endEncoding];[cb commit];[cb waitUntilCompleted];return t;});}
 id<MTLRenderPipelineState> bare;
 shared_ptr<const Book> book(const string&who){string why;shared_ptr<const Book> b;{lock_guard<mutex> g(lock);auto&s=books[who];if(!s)s=spell::open(root,who,&why);b=s;}if(!b)lost(why);return b;}      // 主线程和备图的几条线都来要
 dispatch_semaphore_t bench=dispatch_semaphore_create(max(2,int(NSProcessInfo.processInfo.activeProcessorCount)/3));      // 重算光点一格要几十兆的草稿，同时算几格要管住
 shared_ptr<Ops> conjure(NSDictionary*g,int n){
  auto&b=*book([g[@"who"] UTF8String]);const string tag=[g[@"foe"] UTF8String];Tune u;u.gap=val(g,@"gap");u.sky=val(g,@"sky");u.at=val(g,@"at");NSArray*l=g[@"limb"];for(int i=0;i<10;i++)u.limb[i]=at_(l,i);dispatch_semaphore_wait(bench,DISPATCH_TIME_FOREVER);auto s=paint(b,val(g,@"side"),[g[@"last"] boolValue],val(g,@"k"),u);dispatch_semaphore_signal(bench);
  auto o=make_shared<Ops>();auto&P=pics(b);map<uint32_t,uint32_t> at;
  for(auto&p:s.op)for(uint32_t*k:{&p.tex,&p.tex2}){
   if(*k==~0u)continue;auto&q=P[*k];const string key=q.kind==Pic::BODY&&!q.own?q.name+tag:q.name;shared_ptr<Cel> cel;
   if(q.kind==Pic::BODY){bool near;cel=figures.get(key,q.n,near);if(near||!cel)lost(key+"/"+to_string(q.n));
    if(cel&&!q.own){                                        // 对手换了人，那一格的框也不同：照素材坐标把四角挪过去
     const float w=q.box[2]-q.box[0],h=q.box[3]-q.box[1],dx=cel->box[0]+cel->box[2]/2-(q.box[0]+q.box[2])/2.f,dy=cel->box[1]+cel->box[3]/2-(q.box[1]+q.box[3])/2.f;for(int i=0;i<2;i++){const float x=p.a[i]*2/w,y=p.b[i]*2/h;p.c[i]+=x*dx+y*dy;p.a[i]=x*cel->box[2]/2;p.b[i]=y*cel->box[3]/2;}if(p.kind==GHOST||p.kind==WISP)p.uv[0]*=cel->box[2]/w,p.uv[1]*=cel->box[3]/h;}}
   auto [i,fresh]=at.try_emplace(*k,uint32_t(o->tex.size()));*k=i->second;if(!fresh)continue;Tex t=nil;
   switch(q.kind){case Pic::FILE:t=sheet(q);break;case Pic::NOISE:t=grains(q.noise,n-int(val(g,@"k"))+lastly(b,[g[@"who"] UTF8String],val(g,@"side"),[g[@"last"] boolValue],i->first));break;case Pic::RAYS:{const double z=q.n&1;t=rows("rays"+to_string(int(z)),{{z,3,5,7},{z+2,3,11,9},{z+4,1.2,1.2,11}});break;}case Pic::RISE:t=rows("rise",{{1,2,14,0}});break;
    case Pic::EACH:{const string f="foe/"+q.name+to_string(q.n)+tag+".webp";t=pic(f,^{return picture([root stringByAppendingFormat:@"/melee/spell/%s",f.c_str()],true);});break;}
    case Pic::BODY:if(cel){auto c=cel->box;const float4 box=q.own?float4{float(q.box[0]),float(q.box[1]),float(q.box[2]-q.box[0]),float(q.box[3]-q.box[1])}:float4{c[0],c[1],c[2],c[3]};t=melt(key,q.n,*cel,box,q.own?q.w:int(c[2]*2*bout::SCALE),q.own?q.h:int(c[3]*2*bout::SCALE));}break;}
   o->tex.push_back(t?t:flat);}
  const size_t a=s.op.size()*sizeof(Op),r=s.tri.size()*sizeof(Tri),w=s.mote.size()*sizeof(Mote);o->nops=uint32_t(s.op.size());o->triAt=uint32_t(a);o->moteAt=uint32_t(a+r);o->file=[dev newBufferWithLength:max<size_t>(16,a+r+w) options:MTLResourceStorageModeShared];auto m=(uint8_t*)o->file.contents;memcpy(m,s.op.data(),a);memcpy(m+a,s.tri.data(),r);memcpy(m+a+r,s.mote.data(),w);o->op=(const Op*)m;
  if(const size_t n=s.dot.size()){                         // 光点一格能有二十兆，不抄：算它的那块内存直接交给显卡，用完一起还
   if(Dots::allocator_type::big(s.dot.capacity())){auto own=make_shared<Dots>(std::move(s.dot));o->dots=[dev newBufferWithBytesNoCopy:own->data() length:(own->capacity()*sizeof(Dot)+vm_page_size-1)/vm_page_size*vm_page_size options:MTLResourceStorageModeShared deallocator:^(void*,NSUInteger){own->clear();own->shrink_to_fit();}];}
   else o->dots=[dev newBufferWithBytes:s.dot.data() length:n*sizeof(Dot) options:MTLResourceStorageModeShared];}
  return o;}
 // ———— 备一格：算好每样东西画在哪，图也读好 ————
 void actor(Duel&f,int s,NSDictionary*g,NSDictionary*m,double paper,double quiet){
  auto&S=f.side[s];S.shown=!m[@"alpha"]||val(m,@"alpha")>0;bool near;const string key_=[m[@"key"] UTF8String];const int cell=val(m,@"frame");S.cel=figures.get(key_,cell,near);if(near)lost(key_+"/"+to_string(cell));if(!S.cel){S.shown=false;return;}
  double x=val(m,@"x"),k=val(m,@"scale"),r=val(m,@"root"),ft=val(m,@"foot"),up=val(m,@"up"),lean=val(m,@"lean"),spin=val(m,@"spin");bool flip=[m[@"flip"] boolValue];auto R=S.cel;Fig&F=S.fig;memset(&F,0,sizeof F);
  Aff a=Aff{}.move(640+x,160+up).size(flip?-k:k,k).on({1,0,lean,1,0,0});if(spin)a=a.move(0,135).turn(spin).move(0,-135);auto put=[&](Aff a,Fig&F){a=a.move(-r,ft).size(1,-1);F.m0={float(a.a),float(a.c),float(a.x),0};F.m1={float(a.b),float(a.d),float(a.y),0};};put(a,F);
  F.box={R->box[0],R->box[1],R->box[2],R->box[3]};NSArray*L=m[@"legs"];double worst=0;for(NSArray*v in L)worst=max(worst,fabs(at_(v,1))+at_(v,2));if(worst>.4)for(NSArray*v in L)if(F.legs<4)F.leg[F.legs++]={float(at_(v,0)),float(at_(v,1)),float(at_(v,2)),0};
  F.flip=flip;F.alpha=m[@"alpha"]?val(m,@"alpha"):1;F.foot=ft;float3 key=normalize(float3{-.66,.60,.45}),bk=normalize(float3{-.62,.55,-.56});F.key={key.x,key.y,key.z,1};F.back={bk.x,bk.y,bk.z,0};F.sun={1.11,1,.87,1};F.sky={.88,.97,1.08,1};
  auto tone=[&](int c,double a){if(a>0&&F.tones<4)F.tone[F.tones++]=tint(c,a);};tone(0xfff1d7,val(m,@"flash"));if(NSArray*c=g[@"shade"])tone([c[0] intValue],at_(c,1+s));if(paper>0)tone(0x0d0c10,paper);else tone(0x1c2748,.10*quiet);
  double mir=val(g,@"mirror");S.mirror=mir>0;if(S.mirror){S.refl=F;S.refl.tones=0;S.refl.mirror=1;S.refl.alpha=F.alpha*mir;put(Aff{}.move(640+x,156).size(flip?-k:k,-k*.92),S.refl);}
  // 影子要的：鞋底每一列离地多高，接触影落在哪
  Cast&C=S.cast;memset(&C,0,sizeof C);C.used=1;C.a={float(x-f.at),float(k),float(r),float(ft)};C.b={float(lean),0,0,0};C.flip=flip;C.alpha=F.alpha;C.up=up;
  vector<double> col,lo,ra;for(int i=0;i<R->feet;i++){double c=R->foot[i*2],y=R->foot[i*2+1];if(F.legs){double z=min(1.,(y-322)/134);z=z*z*(3-2*z);double d=F.leg[0].y;for(int j=1;j<F.legs;j++)if(c>F.leg[j-1].x)d=F.leg[j-1].y+(F.leg[j].y-F.leg[j-1].y)*min(1.,max(0.,(c-F.leg[j-1].x)/max(1e-3,double(F.leg[j].x-F.leg[j-1].x))));c+=z*d;double u=0;for(int j=0;j<F.legs;j++)u=max(u,F.leg[j].z*exp(-pow((c-F.leg[j].x-F.leg[j].y)/46,4)));y-=u*z;}
   double u=min(20.,max(-8.,ft-y));col.push_back(c);lo.push_back(y);ra.push_back(u<=13?u:max(0.,13-(u-13)*.8));}
  for(size_t i=0,j;i<col.size();i=j){for(j=i+1;j<col.size()&&col[j]-col[j-1]<=12;j++){}if(j-i>6&&C.soles<4){double c=0,m=1e9;for(size_t q=i;q<j;q++)c+=col[q],m=min(m,ra[q]);C.sole[C.soles++]={float(c/(j-i)),float(m)};}}
  auto base=[&](double c){if(!C.soles)return 0.;if(c<=C.sole[0].x)return double(C.sole[0].y);for(int j=1;j<C.soles;j++)if(c<=C.sole[j].x)return C.sole[j-1].y+(C.sole[j].y-C.sole[j-1].y)*double((c-C.sole[j-1].x)/(C.sole[j].x-C.sole[j-1].x));return double(C.sole[C.soles-1].y);};
  for(size_t i=0;i<col.size();i++){double lift=(ft-lo[i])*k,b=base(col[i])*k,X=round(880+x-f.at+(flip?-1:1)*(col[i]-r)*k);if(X<0||X>=1760)continue;f.contact.push_back(simd_make_float4(float(X),float(max(0,26-int(b))),float(exp(-max(0.,lift-b-3)/6)*(lift<16?1:exp(-(lift-16)/8))),0));f.nd[s]++;}
 }
 static double at_(NSArray*a,int i){return i<(int)a.count?[a[i] doubleValue]:0;}
 void ellipse(vector<Shape>&v,double x,double y,double rx,double ry,float4 c,double r=0,double ox=0){Shape s{};float a=cos(r),b=sin(r);s.m={a,b,-b,a};s.o={float(x+ox*a),float(y+ox*b)};s.half_={float(rx+1.5),float(ry+1.5)};s.col=c;s.p={0,float(rx),float(ry),0};v.push_back(s);}
 void impact(Duel&o,NSDictionary*f,int elapsed,int frame){
  id ev=f[@"event"];if(!ev||ev==[NSNull null]||f[@"dry"])return;NSString*e=ev;bool clash=[e isEqual:@"clash"],metal=[e isEqual:@"bind"]||clash,flesh=[e isEqual:@"recoil"]||[e isEqual:@"ougi"];if(!metal&&!flesh)return;
  NSArray*p=f[@"contact"];double x=640+at_(p,0),y=160+at_(p,1),dt=elapsed/24.,dir=val(f,@"attacker")?-1:1;
  if(metal&&elapsed<5){double a=1-elapsed*.21,r=(clash?150:112)*a;Shape s{};s.m={1,0,0,1};s.o={float(x),float(y)};s.half_={float(r),float(r)};s.col={1,.68,.11,float(a)};s.p={3,float(r),0,0};o.halo.push_back(s);
   for(int j=0;j<8;j++){double t=.26+j*M_PI/4,l=(j%2?36:78)*a;Shape s{};float c=cos(t),n=sin(t);s.m={c,n,-n,c};s.o={float(x),float(y)};s.half_={float(l+1),float(4*a+1)};s.col=tint(0xfff4cd,a);s.p={1,float(l),float(4*a),0};o.shape.push_back(s);}}
  id at=f[@"attack"];double cut=[at isEqual:@"A"]?1.02:[at isEqual:@"B"]?-.95:.10;
  if(flesh&&elapsed<5){double a=1-elapsed/5.,len=elapsed<1?190:250,w=(elapsed<1?4.6:3.2)*a;for(int k=0;k<2;k++){double q=k?w*.6:w*1.9;Shape s{};float c=cos(cut),n=sin(cut);s.m={float(dir*c),n,float(-dir*n),c};s.o={float(x),float(y)};s.half_={float(len/2+1),float(q/2+1.5)};s.col=tint(k?0xfffaf2:0xc22a26,k?a:.42*a);s.p={2,float(len),float(q),0};o.shape.push_back(s);}}
  int count=metal&&!elapsed?0:clash?46:metal?32:44;
  for(int j=0;j<count;j++){double th=metal?(j*2.4+.07*frame):(cut*.7+.2+sin(17.*j)*.8),v=(metal?170:110)+fmod(j*193.+frame,metal?470.:640.),vx=cos(th)*v*dir,vy=sin(th)*v,k=1.-elapsed/(9.+j%6);if(k<=0)continue;double X=x+vx*dt,Y=y+vy*dt-560*dt*dt,r=atan2(vy-1120*dt,vx);
   if(metal){ellipse(o.shape,X,Y,17*k,2*k,tint(0xffbf45,.96*k),r);ellipse(o.shape,X,Y,6*k,1.3*k,tint(0xffffd1,k),r,2*k);}else ellipse(o.shape,X,Y,(j%7?2.2+j%5:9)*k,(j%7?1.1+(j%3)*.5:1.2)*k,tint(j%3?0x7d0d15:0xa3161e,.9*min(1.,k*2.)),r);}
 }
 static World world(NSDictionary*g){
  World w{};NSString*k=g[@"kind"];float kind=[k isEqual:@"scroll"]?0:[k isEqual:@"star"]?1:[k isEqual:@"veil"]?5:4;w.img={float(val(g,@"x")),float(val(g,@"w")),float(val(g,@"h")),float(val(g,@"hor"))};w.in_={float(val(g,@"in")),float(val(g,@"ox")),float(val(g,@"oy")),float(val(g,@"t"))};w.out_={float(val(g,@"out")),float(val(g,@"px")),float(val(g,@"py")),g[@"out"]?1.f:0.f};
  w.how={kind,float(val(g,@"dim")),float(val(g,@"flow")),float(val(g,@"dir"))};NSArray*t=g[@"tint"];w.tint={t?float(at_(t,0)):.86f,t?float(at_(t,1)):.64f,t?float(at_(t,2)):.36f,float(val(g,@"ring"))};w.ink={float(val(g,@"ink")),float(val(g,@"inkr")),float(val(g,@"inkx")),float(val(g,@"inky"))};
  w.flags={float(val(g,@"flat")),float(val(g,@"polar")),float(val(g,@"near")),float(val(g,@"cool"))};w.more={float(val(g,@"soft")),float(val(g,@"rag")),float(val(g,@"sq")),float(val(g,@"flash"))};return w;}
 // 整幅画裂成哪些块：同 stage.mm shatter，种子也一样
 void breakup(double qx,double qy){
  lock_guard<mutex> g(crack);if(shards.qx==float(qx))return;auto&b=shards.b;b.clear();unsigned short sd[3]={0x330e,7,0};auto rnd=[&]{return erand48(sd);};
  while(b.size()<180){double x=qx+rnd()*3000-1500,y=rnd()*1200-240,d=hypot(x-qx,y-qy);if(rnd()>.22+.78*exp(-d/330))continue;bool tight=false;for(auto&c:b)tight|=hypot(x-c.x,y-c.y)<64;if(tight)continue;Shards::B q;q.x=x;q.y=y;q.r=0;double l=d+60;q.dx=(x-qx)/l*(9+13*rnd());q.dy=(y-qy)/l*(7+9*rnd());q.dy+=3.5*rnd();q.w=(rnd()-.5)*.16;q.tw=.02+.07*rnd();q.ax=rnd()*M_PI;q.z=rnd()*1.4-.8;q.late=d/95+2.5*rnd();b.push_back(q);}
  sort(b.begin(),b.end(),[](auto&a,auto&c){return a.z>c.z;});const int W=1600,H=640;vector<uint16_t> lab(W*H);vector<_Float16> rim(W*H);auto L=lab.data();auto R=rim.data();auto B=b.data();int n=b.size();
  dispatch_apply(H,DISPATCH_APPLY_AUTO,^(size_t j){for(int i=0;i<W;i++){double u=qx+i*2-W,v=int(j)*2-260,a=u+26*(cloud(u/38,v/38)-.5)+9*(cloud(u/9,v/9)-.5),c=v+26*(cloud(u/38+50,v/38)-.5)+9*(cloud(u/9+50,v/9)-.5),d1=1e18,d2=1e18;int m=0;for(int k=0;k<n;k++){double p=a-B[k].x,q=c-B[k].y,d=p*p+q*q;if(d<d1){d2=d1;d1=d;m=k;}else if(d<d2)d2=d;}L[j*W+i]=m;R[j*W+i]=(sqrt(d2)-sqrt(d1))*.5;}});
  for(int j=0;j<H;j++)for(int i=0;i<W;i++){auto&q=b[lab[j*W+i]];q.r=max(q.r,hypot(qx+i*2-W-q.x,j*2-260-q.y));}
  shards.lab=upload(L,W,H,MTLPixelFormatR16Uint,W*2,false);shards.rim=upload(R,W,H,MTLPixelFormatR16Float,W*2,false);shards.qx=qx;}
 mutex crack;
 void pieces(Frame&f,NSDictionary*g){
  double t=val(g,@"t"),web=g[@"crack"]?val(g,@"crack"):t;breakup(val(g,@"px"),val(g,@"py"));f.shatter=true;f.broken=world(g);f.brokenT=scenery(g[@"img"]);NSArray*c=g[@"core"];f.core={float(at_(c,0)),float(at_(c,1)),float(at_(c,2)),float(web)};
  for(int i=(int)shards.b.size()-1;i>=0;i--){auto&b=shards.b[i];double a=max(0.,t-b.late),s=1+(b.z>0?.030*b.z*a:0),y=b.y+b.dy*a-1.05*a*a,cz=cos(b.tw*a),r=b.r*s+3;if(fabs(cz)<.05)cz=.05;if(y+r<=-420)continue;Bit o;o.at={float(b.x+b.dx*a),float(y),float(s),float(r)};o.rot={float(cos(b.w*a)),float(sin(b.w*a)),float(cos(b.ax)),float(sin(b.ax))};o.spin={float(cz),float(.62+.38*fabs(cz)+.18*sin(b.tw*a*2)),float(a),float(b.late)};o.more={float(b.x),float(b.y),float(i),0};(b.z>.12&&a>0?f.fore:f.back).push_back(o);}}
 void pair(NSArray*score,Frame&f,Duel&o,int n,int i){
  auto past=[&](int t)->NSDictionary*{return score[n-t][@"pairs"][i];};NSDictionary*g=past(0);o.at=val(g,@"at");o.attacker=val(g,@"attacker");for(int s=0;s<2;s++)actor(o,s,g,g[@"actors"][s],f.ink,f.mood);
  for(int t=0;t<9&&t<=n;t++){double u=t/9.;for(NSNumber*d in past(t)[@"dust"])for(int j=0;j<7;j++){double v=(j-3)*.33;ellipse(o.dust,640+d.doubleValue+v*(26+52*u),161+7*u*(1.2-fabs(v)),9+15*u,3+5*u,tint(0xc9a77c,.17*(1-u)));}}
  bool clash=[g[@"event"] isEqual:@"clash"];
  for(int s=0;s<2;s++){NSDictionary*m=g[@"actors"][s];double k=val(m,@"scale"),z=s?-1:1;for(NSArray*p in (m[@"trace"]?:@[])){double am=at_(p,0);if(am<=0)continue;for(int l=0;l<3;l++){Arc a{};a.A={float(at_(p,1)),float(at_(p,2))};a.B={float(at_(p,3)),float(at_(p,4))};a.C={float(at_(p,5)),float(at_(p,6))};a.w=(float[]){19,7,2.2}[l]*sqrt(am);float al=am*(float[]){.15,.32,.86}[l];a.col=clash||l==2?float4{.86,.91,1,al}:s?float4{1,.52,.15,al}:float4{.24,.68,1,al};
    a.m={float(k*z),0,0,float(-k)};a.o={float(640+val(m,@"x")-z*k*val(m,@"root")),float(160+k*val(m,@"foot"))};a.lo=simd_min(simd_min(a.A,a.B),a.C)-(a.w/2+2);a.hi=simd_max(simd_max(a.A,a.B),a.C)+(a.w/2+2);o.arc.push_back(a);}}
   if(NSArray*w=m[@"sweep"];w.count){Fan a{};a.m={float(k*z),0,0,float(-k)};a.o={float(640+val(m,@"x")-z*k*val(m,@"root")),float(160+k*val(m,@"foot"))};a.alpha=at_(w,0);a.c={float(at_(w,1)),float(at_(w,2))};a.n=min<int>(8,int(w.count-3)/2);for(int i=0;i<a.n;i++)a.turn[i]=at_(w,3+2*i),a.far[i]=at_(w,4+2*i);o.fan.push_back(a);}}
  for(int t=0;t<7&&t<=n;t++)if(NSArray*p=past(t)[@"spark"])for(int j=0;j<12;j++){double th=j*2.4+n-t,v=60+fmod(j*97.,170.),q=t/24.,k=1-t/7.;ellipse(o.shape,640+at_(p,0)+cos(th)*v*q,160+at_(p,1)+sin(th)*v*q-300*q*q,5*k,1.4*k,tint(j%2?0xffd27a:0xfff4d0,k));}
  for(int t=0;t<15&&t<=n;t++)impact(o,past(t),t,n-t); }
 void prepare(NSArray*score,int n,shared_ptr<Frame> f){@autoreleasepool{
  double t0=now();NSDictionary*g=score[n];auto&o=*f;o.oat=val(g,@"oat");o.deck=val(g,@"deck");o.mood=val(g,@"mood");o.ink=val(g,@"ink");o.noshade=g[@"noshade"]!=nil;for(int i=0;i<4;i++)o.cam[i]=at_(g[@"cam"],i);
  o.duel.resize(spots.size());for(size_t i=0;i<spots.size();i++){pair(score,o,o.duel[i],n,int(i));for(int t=0;t<8&&t<=n;t++)if(NSDictionary*q=score[n-t][@"pairs"][i];[q[@"event"] isEqual:@"clash"])o.flare=max(o.flare,.6f*powf(1-t/8.f,2));}
  if(NSDictionary*s=g[@"scene"]){o.scene=true;o.over=s[@"over"]!=nil;o.world=world(s);o.paint=scenery(s[@"img"]);if(s[@"front"]&&!o.over)o.front=scenery(s[@"front"]);if(!o.paint){o.scene=false;o.bad=true;}}
  for(NSArray*p in (g[@"props"]?:@[])){Tex t=kept(p[0]);if(!t)continue;double w=at_(p,3),h=w*t.height/t.width;Aff a=Aff{}.move(640+at_(p,1),160+at_(p,2)).turn(at_(p,4)*M_PI/180);float z=at_(p,5);auto q=standing(a,{float(-w/2),float(-h/2),float(w),float(h)},{z,z,z,z});o.props.push_back({q,t});}
  if(g[@"shatter"])pieces(o,g[@"shatter"]);
  if(NSArray*t=g[@"title"]){o.cardT=kept(t[0]);if(o.cardT){double h=318,w=h*o.cardT.width/o.cardT.height,x=o.duel[0].attacker?1280-64-w:64;o.title=true;o.card=standing(Aff{}.move(4,-4),{float(x),o.duel[0].attacker?316.f:370.f,float(w),float(h)},tint(t.count>3?[t[3] intValue]:0xeee6d2,.94*at_(t,2)),{2,float(at_(t,1)),0,0});}}
  if(NSDictionary*s=g[@"spell"])o.ops=conjure(s,n);double t1=now();
  {lock_guard<mutex> l(lock);double d=t1-t0;st.loads++;st.loadSum+=d;st.loadMax=max(st.loadMax,d);}o.ready=true;}}
 // ———— 往后预取。单挑是边打边接的，后面的格随时会换 ————
 vector<Figures::Wish> cells;Figures::Wish soon;int at=-1;     // 每一格要用哪些人物图；几条岔路开头要用的
 Figures::Wish need(NSDictionary*g){
  Figures::Wish w;for(NSDictionary*q in g[@"pairs"])for(NSDictionary*a in q[@"actors"])w.insert({[a[@"key"] UTF8String],[a[@"frame"] intValue]});
  if(NSDictionary*s=g[@"spell"]){                            // 奥义里的人影也从贴图包里取
   const string who=[s[@"who"] UTF8String],tag=[s[@"foe"] UTF8String];auto b=book(who);if(!b)return w;for(int i:uses(*b,val(s,@"side"),[s[@"last"] boolValue],val(s,@"k")))if(auto&q=pics(*b)[i];q.kind==Pic::BODY)w.insert({q.own?q.name:q.name+tag,q.n});}
  return w;}
 void lay(int from,NSArray*frames)override{
  score=[[score subarrayWithRange:NSMakeRange(0,from)] arrayByAddingObjectsFromArray:frames];N=int(score.count);F.resize(from);F.resize(N);asked.resize(from);asked.resize(N,0);cells.resize(from);for(NSDictionary*g in frames)cells.push_back(need(g));at=-1;}
 void hint(NSArray*frames)override{
  soon.clear();for(NSDictionary*g in frames){auto w=need(g);soon.insert(w.begin(),w.end());}at=-1;want(low);for(auto&w:soon)dispatch_group_async(busy,q,^{bool near;if(!stop)figures.get(w.first,w.second,near);});}
 // 奥义演过去、眼前这一秒里也没有下一次，编排、乱流、背景、道具、草稿画布全放掉；下次放再读，和头一次一样在后台备
 bool staged=false;
 void tidy(int n,int ahead){
  bool art=false;for(int i=max(0,n-1);i<min(N,n+ahead)&&!art;i++){NSDictionary*g=score[i];art=g[@"spell"]||g[@"scene"]||g[@"shatter"]||g[@"title"]||g[@"props"];}
  if(staged&&!art){{lock_guard<mutex> g(lock);still.clear();books.clear();loose.clear();gates.clear();swirls.clear();ends.clear();shards={};}reels.clear();pool.clear();}staged=art;}
 static constexpr int LEAST=8;                                // 奥义往后备几格
 void want(int n)override{
  {lock_guard<mutex> g(lock);for(auto i=swirls.begin();i!=swirls.end();)i=i->second.second<n?swirls.erase(i):next(i);}
  const int AHEAD=spots.size()>1?6:12,LOOK=spots.size()>1?12:24;tidy(n,LOOK);      // 单挑往后备半秒。几对同场备四分之一秒：十个人的图，多备一格就是十张。奥义头一回要现读大图，早看一秒
  auto art=[&](int i){return i<n+LOOK&&(score[i][@"spell"]||score[i][@"scene"]);};
  if(n!=at){at=n;std::set<Reels::Spot> keep;for(int i=max(0,n-1);i<min(N,n+LEAST+Reels::GOP);i++)if(NSDictionary*s=score[i][@"scene"])for(NSString*k in @[@"img",@"front"])if(s[k])keep.insert(spot(s[k]));reels.want(keep);
   Figures::Wish w=soon;for(int i=max(0,n-1);i<min(N,n+LOOK);i++)if(i<n+AHEAD||art(i))w.insert(cells[i].begin(),cells[i].end());Figures::Wish then;for(int i=n+AHEAD;i<min(N,n+24);i++)then.insert(cells[i].begin(),cells[i].end());figures.want(w,then);}
  for(int i=low;i<min(n,N);i++)F[i]=nullptr,asked[i]=0;low=min(n,N);      // 跳过时会倒回几格去接最后一下，放掉的格要能重新备
  int heavy=0;size_t load=0;for(int i=low;i<min(N,n+LOOK);i++){if(i>=n+AHEAD&&!art(i))continue;if(score[i][@"spell"]&&(++heavy>LEAST||(heavy>5&&load>96u<<20)))break;if(F[i]&&F[i]->ready&&F[i]->ops)load+=F[i]->ops->dots.length;if(!asked[i]){asked[i]=1;auto f=F[i]=make_shared<Frame>();NSArray*s=score;dispatch_group_async(busy,q,^{if(!stop)prepare(s,i,f);});}}}      // 奥义一格的光点能有一二十兆：最多备八格，备到九十来兆就停，至少五格
 void warm(){auto T=MTLPixelFormatBGRA8Unorm,G=MTLPixelFormatRGBA16Float,A=MTLPixelFormatR8Unorm;struct Q{const char*v,*f;MTLPixelFormat t;Mix m;int s;};
  static const char*o[][2]={{"opV","spriteF"},{"opU","creatureF"},{"opU","ghostF"},{"opV","riseF"},{"opV","shadowF"},{"opV","cloudF"},{"opV","steamF"},{"opU","wispF"},{"opU","meltF"},{"opV","shardF"},{"opV","glassF"},{"opV","wetF"},{"wholeV","sandF"},{"wholeV","copyO"},{"wholeV","sheenF"},{"swarmV","swarmF"},{"quadV","quadF"},{"quadV","shadeF"},{"shapeV","shapeF"},{"figV","figF"},{"fullV","curtainF"}};for(auto&k:o)pipe(k[0],k[1],T,OVER);
  for(auto&k:vector<Q>{{"wholeV","glowF",T,SCREEN,1},{"shapeV","shapeF",T,SCREEN,1},{"arcV","arcF",T,ADD,1},{"fanV","fanF",T,SCREEN,1},{"fullV","sceneF",T,REPLACE,1},{"fullV","hushF",T,REPLACE,1},{"quadV",drop.size()>2?"skyF":"sailF",T,REPLACE,1},{"umbraV","umbraF",MTLPixelFormatRGBA8Unorm,SCREEN,1},{"bitV","bitF",T,REPLACE,1},{"maskV","maskF",A,REPLACE,1},{"fullV","castF",A,REPLACE,1},{"dotV","dotF",G,ADD,1},{"fullV","addF",G,REPLACE,1},{"fullV","addF",G,ADD,1},{"fullV","lightF",G,ADD,1},{"triFlat","triF",MTLPixelFormatRGBA8Unorm,OVER,4}})pipe(k.v,k.f,k.t,k.m,k.s);}
 bool ready(int n)override{return n<N&&F[n]&&F[n]->ready;}
 // ———— 画 ————
 template<class T>void set(Enc e,const T&v,int i){[e setVertexBytes:&v length:sizeof v atIndex:i];[e setFragmentBytes:&v length:sizeof v atIndex:i];}
 template<class T>Buf many(const vector<T>&v){return [dev newBufferWithBytes:v.data() length:v.size()*sizeof(T) options:MTLResourceStorageModeShared];}
 void strip(Enc e,int n=1){[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:n];}
 void full(Enc e){[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];}
 float aspect=1;Tex boards=nil;
 // 按屏幕的宽窄把几对人匀开：最左最右两对离屏幕边一样远，中间的在正中。每对真走到的地方不出画面
 float2 laid={0,0};
 void spread(float r){
  r=max(1.f,r);if(laid.x==r&&laid.y==inset)return;laid={r,inset};
  for(auto&p:spots)if(p.spread){const double w=640*r*(p.z+lens.back)/lens.f,body=.6,x=p.share*max(0.,w*(1-2*inset)-1.25)-p.at;p.x=min(max(x,-w+body-p.lo),max(-w+body-p.lo,w-body-p.hi));}}
 View view(Aff m,float2 size,const Frame&f){auto i=m.inverse();View v;v.mx=m.rx();v.my=m.ry();v.ix=i.rx();v.iy=i.ry();v.size=size;float r=size.x/size.y/(1280.f/720);v.fit=r>1?float2{1/r,1}:float2{1,r};aspect=r;      // 人物大小不变：屏幕宽就多露两侧，方就多露天空和甲板
  v.at=f.oat;v.cam=f.cam[0];v.time=0;v.pad=0;return v;}
 void figure(Enc e,Side&s,const Fig&f,MTLPixelFormat fmt){[e setRenderPipelineState:pipe("figV","figF",fmt,OVER)];set(e,f,1);[e setFragmentTextures:s.cel->tex withRange:NSMakeRange(0,5)];strip(e);}
 // 几对人的影子一起画在一张图上，一行一对，行间留一道空，虚化时不串
 static constexpr int Gap=16;
 Tex cast(id<MTLCommandBuffer> cb,vector<Duel>&all){
  const int n=int(all.size()),fine=spots.size()>1?2:1,W=1024/fine,H=576/fine,S=H+Gap,R=184+Gap;      // 几对同场时人小一半，影子的底子也用一半大
  auto sheet=[&](const char*k,int w,int h,MTLPixelFormat f){return target((string(k)+"x"+to_string(n)+"x").c_str(),w,h,f);};auto row=[](Enc e,int y,int w,int h){[e setViewport:MTLViewport{0,double(y),double(w),double(h),0,1}];[e setScissorRect:MTLScissorRect{0,NSUInteger(y),NSUInteger(w),NSUInteger(h)}];};
  Tex mask=sheet("mask",W,S*n,MTLPixelFormatRG8Unorm),soft[3];Enc e=pass(cb,mask);[e setRenderPipelineState:pipe("maskV","maskF",MTLPixelFormatRG8Unorm,ADD)];
  for(int k=0;k<n;k++){row(e,S*k,W,H);for(int i=0;i<2;i++){auto&S_=all[k].side[i];S_.cast.used=S_.cel&&S_.shown;if(!S_.cel)continue;set(e,S_.fig,1);const float2 to=i?float2{0,1}:float2{1,0};[e setFragmentBytes:&to length:8 atIndex:2];[e setFragmentTexture:S_.cel->tex[2] atIndex:0];strip(e);}}[e endEncoding];
  static const char*names[]={"soft0","soft1","soft2"};for(int k=0;k<3;k++){soft[k]=sheet(names[k],W,S*n,MTLPixelFormatRG8Unorm);blur(cb,mask,soft[k],(float[]){1.6,3.4,6}[k]/fine);}
  Tex touch=sheet("touch",880,R/2*n,MTLPixelFormatRGBA16Float);e=pass(cb,touch);[e setRenderPipelineState:pipe("touchV","touchF",MTLPixelFormatRGBA16Float,ADD)];
  for(int k=0;k<n;k++){auto&f=all[k];if(f.contact.empty())continue;row(e,R/2*k,880,92);[e setVertexBuffer:many(f.contact) offset:0 atIndex:1];const simd_int4 nd={f.nd[0],f.nd[1],0,0};[e setVertexBytes:&nd length:16 atIndex:2];strip(e,int(min<size_t>(f.contact.size(),f.nd[0]+f.nd[1])));}[e endEncoding];
  Tex a=sheet("cast",1760/fine,R/fine*n,MTLPixelFormatR8Unorm),b=sheet("shadow",1760/fine,R/fine*n,MTLPixelFormatR8Unorm);e=pass(cb,a);[e setRenderPipelineState:pipe("fullV","castF",MTLPixelFormatR8Unorm,REPLACE)];for(int k=0;k<3;k++)[e setFragmentTexture:soft[k] atIndex:k];[e setFragmentTexture:touch atIndex:3];
  for(int k=0;k<n;k++){row(e,R/fine*k,1760/fine,184/fine);struct{Cast c[2];}s={{all[k].side[0].cast,all[k].side[1].cast}};[e setFragmentBytes:&s length:sizeof s atIndex:0];const float4 at={float(k)/n,float(H)/(S*n),float(k)/n,92.f/(R/2*n)};[e setFragmentBytes:&at length:16 atIndex:1];full(e);}[e endEncoding];blur(cb,a,b,1.2/fine);return b;}
 // 奥义里要先单独画好的几样：光、沙、模糊的线条
 struct Made{Tex a,b;};
 // 沙、光的画布一张三五十兆，全场各只有一张：画到哪一笔，现画那一笔的
 Made canvas(id<MTLCommandBuffer> cb,Ops&o,uint32_t i){
   auto&p=o.op[i];const bool sand=p.kind==SAND;const float part=old_phone()?.7f:1;Tex t=target(sand?"sand":"fine",int(LW*part),int(LH*part),sand?MTLPixelFormatRGBA16Float:MTLPixelFormatRG11B10Float,sand?1:3);      // 光点只加颜色，不用透明度，用省一半的格式。老手机边长只开七成
    Enc e=pass(cb,t);const uint32_t LOT=262144;const float2 s={sand?.47f:.65f,part};      // 分批画：两百多万个点一趟画完，显卡的顶点暂存区会涨到二百五十兆，而且再也不缩
    auto bind=[&]{[e setRenderPipelineState:pipe("dotV","dotF",t.pixelFormat,ADD)];[e setVertexBuffer:o.dots offset:p.first*sizeof(Dot) atIndex:0];[e setFragmentBytes:&s length:8 atIndex:0];};if(p.count){bind();for(uint32_t k=0;k<p.count;k+=LOT){if(k){[e endEncoding];e=pass(cb,t,false);bind();}[e drawPrimitives:MTLPrimitiveTypePoint vertexStart:k vertexCount:min(LOT,p.count-k)];}}[e endEncoding];
    if(sand)return {t,nil};
    auto bl=[cb blitCommandEncoder];[bl generateMipmapsForTexture:t];[bl endEncoding];Tex lo=target("lo",LW/4,LH/4,MTLPixelFormatRGBA16Float),bb[4];Enc c=pass(cb,lo);[c setRenderPipelineState:pipe("fullV","addF",MTLPixelFormatRGBA16Float,REPLACE)];float g=15;[c setFragmentBytes:&g length:4 atIndex:0];[c setFragmentTexture:t atIndex:0];full(c);[c endEncoding];
    static const char*nm[]={"g0","g1","g2","g3"};static const float r[]={1.6,5,16,44},w[]={.55,.36,.26,.16};for(int k=0;k<4;k++){bb[k]=target(nm[k],LW/4,LH/4,MTLPixelFormatRGBA16Float);if(p.count)blur(cb,lo,bb[k],r[k]);}
    Tex soft=target("soft",LW/4,LH/4,MTLPixelFormatRGBA16Float);c=pass(cb,soft);if(p.count){[c setRenderPipelineState:pipe("fullV","addF",MTLPixelFormatRGBA16Float,ADD)];for(int k=0;k<4;k++){[c setFragmentBytes:&w[k] length:4 atIndex:0];[c setFragmentTexture:bb[k] atIndex:0];full(c);}}
    [c setRenderPipelineState:pipe("fullV","lightF",MTLPixelFormatRGBA16Float,ADD)];for(uint32_t j=i+1;j<o.nops&&o.op[j].layer==p.layer&&o.op[j].kind>=ORB&&o.op[j].kind<=SHAFT;j++){auto&l=o.op[j];[c setFragmentBuffer:o.file offset:j*128 atIndex:1];[c setFragmentTexture:l.tex<o.tex.size()?o.tex[l.tex]:flat atIndex:0];[c setFragmentTexture:l.tex2<o.tex.size()?o.tex[l.tex2]:flat atIndex:1];full(c);}[c endEncoding];return {t,soft};}
 // 线条的画布六兆一张，阿芝莎一格要二十四张。照画的次序六张一批，用完一批再画下一批：一张一张现画，停下来太多次，慢一成半
 struct Lines{vector<uint32_t> all;size_t next=0;map<uint32_t,Made> made;};
 static bool line(const Op&p){return p.kind==SHEEN||p.kind==TRIS;}
 void lines(id<MTLCommandBuffer> cb,Ops&o,Lines&l){
  l.made.clear();for(int n=0;n<6&&l.next<l.all.size();n++){const uint32_t i=l.all[l.next++];auto&p=o.op[i];const bool sharp=p.kind==TRIS;const float s=sharp?0:p.p[0];const int k=sharp||s<8?2:4;auto F=MTLPixelFormatRGBA8Unorm;
   Tex to=target(("line"+to_string(n)).c_str(),LW/k,LH/k,F),t=sharp?to:target("tri",LW/k,LH/k,F),ms=target("tri",LW/k,LH/k,F,1,4);Enc e=pass(cb,t,true,ms);[e setRenderPipelineState:pipe("triFlat","triF",F,OVER,4)];[e setVertexBuffer:o.file offset:o.triAt+p.first*12 atIndex:1];[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:p.count];[e endEncoding];
   if(!sharp)blur(cb,t,to,s/k);l.made[i]={to,nil};}}
 // pause：先停下正在画的那一层，回来接着画
 template<class F>void layer(__strong Enc&e,Ops&o,Lines&l,int which,MTLPixelFormat fmt,F pause){
  for(uint32_t i=0;i<o.nops;i++){auto&p=o.op[i];if((int)p.layer!=which)continue;Made made{};if(p.kind==SAND||p.kind==DOTS)pause([&](id<MTLCommandBuffer> cb){made=canvas(cb,o,i);});if(line(p)){if(!l.made.count(i))pause([&](id<MTLCommandBuffer> cb){lines(cb,o,l);});made=l.made[i];}auto T=[&](uint32_t k){return k<o.tex.size()&&o.tex[k]?o.tex[k]:flat;};[e setVertexBuffer:o.file offset:i*128 atIndex:1];[e setFragmentBuffer:o.file offset:i*128 atIndex:1];
   const char*v="opV",*f=nullptr;Mix m=OVER;
   switch(p.kind){case SPRITE:f="spriteF";break;case CREATURE:v="opU";f="creatureF";break;case GHOST:v="opU";f="ghostF";break;case RISE:f="riseF";break;case SHADOW:f="shadowF";break;case CLOUD:f="cloudF";break;case STEAM:f="steamF";break;case WISP:v="opU";f="wispF";break;case MELT:v="opU";f="meltF";break;case SHARD:f="shardF";break;case GLASS:f="glassF";break;case WET:f="wetF";break;
    case SAND:v="wholeV";f="sandF";break;case DOTS:v="wholeV";f="glowF";m=SCREEN;break;case TRIS:v="wholeV";f="copyO";break;case SHEEN:v="wholeV";f="sheenF";break;case SWARM:v="swarmV";f="swarmF";[e setVertexBuffer:o.file offset:o.moteAt+p.first*sizeof(Mote) atIndex:2];break;default:continue;}
   [e setRenderPipelineState:pipe(v,f,fmt,m)];if(made.a){[e setFragmentTexture:made.a atIndex:0];[e setFragmentTexture:made.b?made.b:flat atIndex:1];}else{[e setFragmentTexture:T(p.tex) atIndex:0];[e setFragmentTexture:T(p.tex2) atIndex:1];}strip(e,p.kind==SWARM?p.count:1);}
 }
 // 平躺的面（地板、舱口盖、地上的影子）：图是单挑镜头站在 cam 处画的，h 是它离甲板多高。换到眼下的镜头是一次透视。slide：整片往船舷挪几米。
 // near：甲板的图只画到镜头前 5.55 米，再近的一截拿远处的木板对折过来接上
 Quad lying(double h,double cam,double U,double slide,float4 rect,bool near=false){
  const double c=(h-2.05)*1593,B=lens.back+slide;return {{float(lens.f/1593),float(lens.f*(cam-U)/c),0},{0,float(lens.f*(h-lens.eye)/c),0},{0,float((near?11.1+B:B)/c),near?-1.f:1.f},rect,{1,1,1,1},{0,0,0,0}};}
 static Quad standing(Aff a,float4 rect,float4 tint={1,1,1,1},float4 misc={0,0,0,0}){return {a.rx(),a.ry(),{0,0,1},rect,tint,misc};}
 // 画面以地平线正中为原点：横是离镜头正前方几像素，竖是离地平线几像素。单挑画布上 y=523 是地平线、y=160 是脚下、每米 177 像素
 Aff spot(const Place&p,double U,double deck)const{const double r=lens.f/(p.z+lens.back);return Aff{}.move((p.x-U)*r,(2.05-lens.eye)*r).size(r/177,r/177).move(-640-deck,-523);}
 // 第一对的画布 ↔ 画面（0–1，左上起）。不算船身的晃，差不到一根手指
 Aff stand(int n,int pair=0){auto&f=*F[n];const double U=(f.cam[0]-f.deck)/177,z=f.cam[1]*lean;return Aff{}.move(640+f.cam[2],340+f.cam[3]).size(z,z).move(0,380-lens.horizon).on(spot(spots[pair],U,f.deck));}
 float2 world(int n,float2 uv)override{if(!ready(n))return {};const float2 fit=aspect>1?float2{1/aspect,1}:float2{1,aspect};auto a=stand(n).inverse();const double x=(uv.x*2-1)/fit.x*640+640,y=(1-uv.y*2)/fit.y*360+360;return {float(a.a*x+a.c*y+a.x)-640,float(a.b*x+a.d*y+a.y)-160};}
 float3 place(int n,float2 p,int pair)override{if(!ready(n))return {};const float2 fit=aspect>1?float2{1/aspect,1}:float2{1,aspect};auto a=stand(n,pair);const double u=p.x+640,v=p.y+160,x=a.a*u+a.c*v+a.x,y=a.b*u+a.d*v+a.y;return {float((x-640)/640*fit.x+1)/2,float(1-(y-360)/360*fit.y)/2,float(a.a/720*fit.y)};}
 void draw(id<MTLCommandBuffer>cb,Tex out,int n,const Vista&v)override{paint_(cb,out,n,&v,nullptr);}
 void over(id<MTLCommandBuffer>cb,Tex out,int n,float3 spot)override{paint_(cb,out,n,nullptr,&spot);}
 // 混战的帆：先把人影叠在一张小图上（近的一排记在红里，远的绿，掠过去的巨影蓝），画帆的时候再虚、再投上去
 Tex umbra(id<MTLCommandBuffer>cb,const Vista&v,float*flare){
  Tex t=target("umbra",680,228,MTLPixelFormatRGBA8Unorm);Enc e=pass(cb,t);vector<vista::Umbra> all;if(auto h=atomic_load(&theatre))all=h->cast(v.time,v.told,flare);      // 开场头一两格可能还没排好，帆上先空着
  if(!all.empty()){[e setRenderPipelineState:pipe("umbraV","umbraF",MTLPixelFormatRGBA8Unorm,SCREEN)];const float4 f={vista::WIDE,vista::TALL,vista::TOP,0};[e setVertexBytes:&f length:16 atIndex:0];[e setVertexBuffer:many(all) offset:0 atIndex:1];[e setFragmentTexture:drop[1] atIndex:0];strip(e,int(all.size()));}[e endEncoding];return t;}
 // 几点火星从帆的破洞里飘出来
 void embers(vector<Shape>&s,const Vista&v){
  static const float2 hole[]={{-644,187},{449,209},{537,22},{-865,50},{675,-97}};for(int j=0;j<16;j++){const double life=2.6+1.8*vista::toss(j,1,3),q=v.time/life+vista::toss(j,2,3),n=floor(q),f=q-n;auto r=[&](int k){return vista::toss(unsigned(n)*31+j,k,v.seed);};const float2 h=hole[int(r(1)*5)];
   const double a=sin(M_PI*min(1.,f*1.15))*.75,k=1.1+1.5*r(2);ellipse(s,h.x+(r(3)-.5)*70+f*(r(4)-.35)*130+7*sin(f*9+j),h.y+(r(5)-.5)*40+f*(60+90*r(6)),k*1.5,k,tint(0xff9a3c,max(0.,a)),1.1);}}
 void paint_(id<MTLCommandBuffer>cb,Tex out,int n,const Vista*vista_,const float3*on){
  const simd_float4 sway=vista_?vista_->sway:simd_float4{};
  if(!ready(n))return;double t0=now();
  auto held=F[n];auto&f=*held;auto fmt=out.pixelFormat;float2 size={float(out.width),float(out.height)};spread(size.x/size.y/(1280.f/720));Tex sh=cast(cb,f.duel);Lines strokes;if(f.ops){for(int k:{AURA,UNDER,MID,FRONT,GLOW})for(uint32_t i=0;i<f.ops->nops;i++)if(line(f.ops->op[i])&&(int)f.ops->op[i].layer==k)strokes.all.push_back(i);lines(cb,*f.ops,strokes);}
  const double off=f.cam[0]-f.deck,U=off/177,zoom=f.cam[1]*lean,cx=640+f.cam[0],line=lens.f/(9+lens.back),feet=(2.05-lens.eye)*line-363*line/177;      // line：主线那一排每米多少像素
  Aff shot=Aff{}.move(640+f.cam[2],340+f.cam[3]).size(zoom,zoom).move(0,380-lens.horizon);if(const double unit=min(size.x/1280,size.y/720);on)shot=Aff{}.move(640+(on->x-size.x/2)/unit,360+(size.y/2-on->y)/unit).size(on->z/177/unit,on->z/177/unit).move(0,363);const Aff ship=shot.move(0,feet+sway.y).turn(sway.x).move(0,-feet);Enc e=nil;
  auto quad=[&](const Quad&q,Tex t){set(e,q,1);[e setFragmentTexture:t atIndex:0];strip(e);};auto P=[&](const char*a,const char*b,Mix m){[e setRenderPipelineState:pipe(a,b,fmt,m)];};Aff eye;auto look=[&](Aff a){eye=a;set(e,view(a,size,f),0);};
  auto layer=[&](int which){this->layer(e,*f.ops,strokes,which,fmt,[&](auto draw){[e endEncoding];draw(cb);e=pass(cb,out,false);look(eye);});};
  auto stand=[&](int i){look(ship.on(spot(spots[i],U,f.deck)));};
#if defined(PLAIN_GPU)
  auto under=[&]{[e endEncoding];Tex t=target(("under"+to_string(out.height)).c_str(),int(out.width),int(out.height),fmt);auto b=[cb blitCommandEncoder];[b copyFromTexture:out toTexture:t];[b endEncoding];e=pass(cb,out,false);look(eye);[e setFragmentTexture:t atIndex:5];};      // 画到这里抄一份，见 melee.metal 的 BENEATH
#define COPIED under(),
#else
#define COPIED
#endif
  auto planks=[&]{int i=0;
  for(NSDictionary*l in hull[@"layers"]){NSString*k=l[@"kind"];Tex t=plate[i++];const bool broad=lens.back&&l[@"ww"];const double h_=val(l,broad?@"wh":@"h_"),rate=val(l,@"rate");float4 r={float(val(l,broad?@"wx":@"x")),float(204.15-val(l,broad?@"wy":@"y")-h_),float(val(l,broad?@"ww":@"w")),float(h_)};      // 全景用宽的那张
   if([k isEqual:@"flat"]){if(lens.back&&val(l,@"h"))r.w=-.2f*r.y;      // 舱口盖的画没按真透视画：全景里照“远边比近边窄两成”定它有多深
    quad(lying(val(l,@"h"),val(l,@"cam"),U,0,r),t);if(!val(l,@"h")&&!broad)quad(lying(0,val(l,@"cam"),U,0,r,true),t);}      // 近处照镜子接一段；自带深地面的（龟船的铁甲片，照镜子会接出木道来）不用
   else if([k isEqual:@"stand"]){const double m=lens.f/(1593/rate+lens.back),q=m/rate;quad(standing(Aff{}.move(-U*m,(2.05-lens.eye)*m).size(q,q),r),t);}
   else if(!lens.back)quad(standing(Aff{}.size((val(l,@"wall")-U)/(val(l,@"wall")-val(l,@"cam")),1),r),t);}      // 船头船尾的隔墙：退到全景的位置就看不见了
  };
  // 全景的镜头钉死，甲板各层拼一次，存成一张比画面大一圈的图；往后只当一张图随船身晃
  constexpr double Rim=1.07,Sill=1.25;      // 上下多留些：船身最多歪 1.8 度，宽屏的角上差得远，再加起伏
  const bool whole=lens.back&&!on&&!plate.empty();const float rr=size.x/size.y/(1280.f/720);const float2 fit=rr>1?float2{1/rr,1}:float2{1,rr};const double shotY=340+(380-lens.horizon)*zoom;
  if(whole&&(!boards||boards.width!=NSUInteger(size.x*1.5))){boards=target("boards",int(size.x*1.5),int(size.y*1.75),fmt);e=pass(cb,boards);look(Aff{}.move(640,360).size(1/Rim,1/Sill).move(-640,-360).move(640,shotY).size(zoom,zoom));P("quadV","quadF",OVER);planks();[e endEncoding];}
  float glint=0;Tex shade_=vista_&&drop.size()==2?umbra(cb,*vista_,&glint):nil;e=pass(cb,out,!on);
  if(vista_&&!drop.empty()){                                 // 背景：以地平线正中为原点铺，跟着船身轻轻晃；镜头横移时它只挪一成多
   auto&v=*vista_;const double k=lens.f/1593;look(shot.move(0,sway.w).turn(sway.z).size(k,k));P("quadV",shade_?"sailF":"skyF",REPLACE);struct{float4 box,now;}g={{vista::WIDE,vista::TALL,vista::TOP,float(-off*.13)-(shade_?95:0)},{float(fmod(v.time,4096)),v.omen,v.hold,max({v.flare,f.flare,glint})}};
   [e setFragmentBytes:&g length:sizeof g atIndex:2];for(size_t i=0;i<drop.size();i++)[e setFragmentTexture:drop[i] atIndex:i+1];if(shade_)[e setFragmentTexture:shade_ atIndex:2];quad(standing({},{-1500,-480,3000,1100}),drop[0]);
   if(shade_){vector<Shape> s;embers(s,v);P("shapeV","shapeF",OVER);Buf b=many(s);[e setVertexBuffer:b offset:0 atIndex:1];[e setFragmentBuffer:b offset:0 atIndex:1];strip(e,int(s.size()));}}
  look(ship);P("quadV","quadF",OVER);if(whole)quad(standing({},{float(640/fit.x*Rim*-1/zoom),float((360-shotY-360/fit.y*Sill)/zoom),float(1280/fit.x*Rim/zoom),float(720/fit.y*Sill/zoom)}),boards);else planks();
  auto shade=[&]{look(ship);P("quadV","shadeF",OVER);const size_t n=f.duel.size();for(size_t i=0;i<n;i++){auto&d=f.duel[i];const float2 row={float(i)/n,184.f/((184+Gap)*n)};[e setFragmentBytes:&row length:8 atIndex:2];quad(lying(0,spots[i].x+(d.at-f.deck)/177,U,spots[i].z-9,{-880,-523,1760,184}),sh);}};
  auto shapes=[&](vector<Shape>&s,Mix m){if(s.empty())return;P("shapeV","shapeF",m);Buf b=many(s);[e setVertexBuffer:b offset:0 atIndex:1];[e setFragmentBuffer:b offset:0 atIndex:1];strip(e,s.size());};
  auto world=[&](const char*fn,World&w,const Plate&t,Mix m){P("fullV",fn,m);[e setFragmentBytes:&w length:sizeof w atIndex:1];[e setFragmentTexture:t.luma atIndex:0];[e setFragmentTexture:t.hue?t.hue:flat atIndex:1];[e setFragmentTexture:t.edge?t.edge:flat atIndex:2];full(e);};
  auto bits=[&](vector<Bit>&b){if(b.empty())return;P("bitV","bitF",REPLACE);[e setFragmentBytes:&f.broken length:sizeof(World) atIndex:1];Buf q=many(b);[e setVertexBuffer:q offset:0 atIndex:2];[e setFragmentBuffer:q offset:0 atIndex:2];[e setFragmentBytes:&f.core length:16 atIndex:3];[e setFragmentTexture:f.brokenT->luma atIndex:0];[e setFragmentTexture:shards.lab atIndex:1];[e setFragmentTexture:shards.rim atIndex:2];strip(e,b.size());};
  if(!f.scene)shade();for(int i:deep){stand(i);shapes(f.duel[i].dust,OVER);}
  // 收声、铺纸、换景、道具都是奥义用的，只有单挑有，跟着第一对的画布走
  stand(0);
  if(f.mood>0){COPIED P("fullV","hushF",REPLACE);float4 h={f.mood,float(cx-640),0,0};[e setFragmentBytes:&h length:16 atIndex:1];full(e);}
  if(f.ink>0){P("quadV","quadF",OVER);quad(standing({},{-600+f.duel[0].at,-300,2480,1400},tint(0xe4ddca,f.ink),{3,0,0,0}),flat);}
  if(f.scene&&!f.over)COPIED world("sceneF",f.world,*f.paint,REPLACE);
  if(f.over||(f.scene&&!f.noshade)){shade();stand(0);}
  if(!f.props.empty()){P("quadV","quadF",OVER);for(auto&p:f.props)quad(p.first,p.second);}
  if(f.shatter)bits(f.back);
  if(f.ops)layer(AURA),layer(UNDER);
  for(int i:deep){auto&d=f.duel[i];stand(i);
   for(int j=0;j<2;j++){int s=j?d.attacker:1-d.attacker;auto&S=d.side[s];if(j&&f.ops)layer(MID);if(!S.shown)continue;if(S.mirror)figure(e,S,S.refl,fmt);figure(e,S,S.fig,fmt);}
   if(f.shatter)bits(f.fore);
   if(f.over)COPIED world("sceneF",f.world,*f.paint,REPLACE);else if(f.front)world("curtainF",f.world,*f.front,OVER);
   if(f.ops)layer(FRONT),layer(GLOW);
   if(!d.fan.empty()){P("fanV","fanF",SCREEN);Buf b=many(d.fan);[e setVertexBuffer:b offset:0 atIndex:1];[e setFragmentBuffer:b offset:0 atIndex:1];strip(e,d.fan.size());}
   if(!d.arc.empty()){P("arcV","arcF",ADD);Buf b=many(d.arc);[e setVertexBuffer:b offset:0 atIndex:1];[e setFragmentBuffer:b offset:0 atIndex:1];strip(e,d.arc.size());}
   shapes(d.halo,SCREEN);shapes(d.shape,OVER);}
  if(f.title){look({});P("quadV","quadF",OVER);quad(f.card,f.cardT);}
  [e endEncoding];[cb addCompletedHandler:^(id<MTLCommandBuffer>){(void)held;}];double d=now()-t0;lock_guard<mutex> g(lock);st.frames++;st.cpuSum+=d;st.cpuMax=max(st.cpuMax,d);}
};
}
unique_ptr<Melee> meleeOpen(id<MTLDevice>dev,NSString*root,NSDictionary*s,NSString**error){
 auto fail=[&](NSString*s){if(error)*error=s;return unique_ptr<Melee>();};auto p=make_unique<Player>();p->busy=dispatch_group_create();p->q=dispatch_queue_create("melee",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_CONCURRENT,QOS_CLASS_USER_INITIATED,0));
 if(!s)return fail(@"没有排好的一局");
 p->dev=dev;p->root=root;p->score=@[];p->setup=[dev newCommandQueue];NSError*e=nil;NSString*lib=[root stringByAppendingPathComponent:@"bin/melee.metallib"];p->lib=[dev newLibraryWithURL:[NSURL fileURLWithPath:lib] error:&e];if(!p->lib)return fail([@"读不到着色器：" stringByAppendingString:lib]);
 NSMutableSet*cast=[NSMutableSet set];for(NSDictionary*q in s[@"pairs"]){{Player::Place a={[q[@"at"][0] doubleValue],[q[@"at"][1] doubleValue]};if(NSArray*w=q[@"reach"];w.count)a={0,a.z,a.x,[w[0] doubleValue],[w[1] doubleValue],[w[2] doubleValue],true};p->spots.push_back(a);}p->deep.push_back(int(p->deep.size()));[cast addObjectsFromArray:q[@"who"]];}sort(p->deep.begin(),p->deep.end(),[&](int a,int b){return p->spots[a].z>p->spots[b].z;});
 p->figures.small=p->spots.size()>1&&val(s[@"lens"],@"back")>0;
 for(NSString*w in cast)if(!p->figures.open(dev,[root stringByAppendingFormat:@"/melee/fig/%@.pack",w]))return fail([@"没有人物贴图包：" stringByAppendingString:w]);
 NSDictionary*z_=s[@"lens"];p->lens={val(z_,@"back"),val(z_,@"eye"),val(z_,@"f"),val(z_,@"horizon")};p->spread(1);
 NSString*deck=[root stringByAppendingPathComponent:s[@"deck"]],*home=[deck stringByDeletingLastPathComponent];NSData*h=[NSData dataWithContentsOfFile:deck];p->hull=![s[@"deck"] length]?@{}:h?[NSJSONSerialization JSONObjectWithData:h options:0 error:nil]:nil;if(!p->hull)return fail([@"没有甲板：" stringByAppendingString:deck]);
 NSArray*L=p->hull[@"layers"];p->plate.resize(L.count);auto P=p.get();auto V=p->plate.data();dispatch_apply(L.count,DISPATCH_APPLY_AUTO,^(size_t i){V[i]=pack_texture(dev,[home stringByAppendingPathComponent:L[i][P->lens.back?@"wide":@"file"]].fileSystemRepresentation);});for(Tex t:p->plate)if(!t)return fail(@"甲板缺图层");
 if(L.count)for(NSString*n in p->lens.back?@[@"sail",@"shade"]:[s[@"night"] boolValue]?@[@"night0",@"night1",@"night2"]:@[@"day0",@"day1",@"day2"]){Tex t=pack_texture(dev,[root stringByAppendingFormat:@"/melee/vista/%@.pack",n].fileSystemRepresentation);if(!t)return fail([@"没有背景：" stringByAppendingString:n]);p->drop.push_back(t);}      // 街上单挑没有甲板，也没有背景
 uint32_t z=0;p->flat=p->upload(&z,1,1,MTLPixelFormatRGBA8Unorm,4,false);p->bare=p->pipe("fullV","bareF",MTLPixelFormatRGBA8Unorm,Player::REPLACE);p->warm();p->lay(0,s[@"frames"]);p->want(0);
 if(p->drop.size()==2){const unsigned dice=[s[@"seed"] unsignedIntValue];const int n=p->N+120;dispatch_group_async(p->busy,p->q,^{auto t=make_shared<vista::Theatre>();const double t0=now();if(t->open(root,dice,n))atomic_store(&P->theatre,t);else NSLog(@"帆上的影子排不出来");if(getenv("STREAM_LOG"))fprintf(stderr,"VISTA %d 格排了 %.0f 毫秒\n",n,(now()-t0)*1e3);});}      // 开场不等它
 return p;}
