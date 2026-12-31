// 只读素材全程序只留一份。航行、海战各有一片海，船模、图集、海图装的是同样的东西：谁先装谁放上来，后来的直接用；都不用了自动放掉。
// 只放装好以后再也不改的。每帧在算的（烟、浪、画布）不许放。
// 白刃战演着的时候画面上没有海，架子上的东西可以先寄存出去（shelf_rest）：对象还在、谁也不用重接，只是内容抄到临时文件里、显存还给系统；回来时原样抄回（shelf_wake）。
// 寄存着的时候谁来取，当场先抄回来再给，不会拿到空的。
#pragma once
#import <Metal/Metal.h>
#include <algorithm>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include <cstring>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
struct Shelf{
 struct Room{char *p;size_t n;Room(void *p_,size_t n_):p((char*)p_),n(n_){}Room(const Room&)=delete;~Room(){munmap(p,n);}};         // 映射着临时文件的一块：系统不算在程序头上，盘上的名字一开就删了
 struct Row{__weak id thing;std::shared_ptr<Room> room;size_t at=0;bool out=false;};      // room、at：抄在哪，内容不会再变，抄一次往后都用它
 std::mutex gate;std::map<std::string,Row> all;static Shelf& one(){static Shelf *s=new Shelf;return *s;}
 // 一样东西的内容从头到尾走一遍；p 是寄存处，空就只数大小，back 是抄回。回总字节数；处理器碰不到的、认不得格式的回 0，不动它
 static size_t walk(id thing,char *p,bool back){
  if([thing conformsToProtocol:@protocol(MTLBuffer)]){id<MTLBuffer> b=thing;if(b.storageMode!=MTLStorageModeShared||b.heap)return 0;if(p)back?memcpy(b.contents,p,b.length):memcpy(p,b.contents,b.length);return b.length;}
  if(![thing conformsToProtocol:@protocol(MTLTexture)])return 0;id<MTLTexture> t=thing;if(t.storageMode!=MTLStorageModeShared||t.heap||t.iosurface||t.buffer||t.parentTexture||t.sampleCount>1)return 0;
  size_t edge=1,one=0;switch(t.pixelFormat){case MTLPixelFormatASTC_4x4_LDR:edge=4;one=16;break;case MTLPixelFormatR8Unorm:one=1;break;case MTLPixelFormatRG8Unorm:case MTLPixelFormatR16Float:one=2;break;
   case MTLPixelFormatRGBA8Unorm:case MTLPixelFormatBGRA8Unorm:case MTLPixelFormatRG16Float:case MTLPixelFormatR32Float:one=4;break;case MTLPixelFormatRGBA16Float:one=8;break;default:return 0;}
  const size_t slices=t.arrayLength*(t.textureType==MTLTextureTypeCube?6:1);size_t at=0;
  for(size_t l=0;l<slices;l++)for(size_t m=0;m<t.mipmapLevelCount;m++){const size_t w=std::max<size_t>(1,t.width>>m),h=std::max<size_t>(1,t.height>>m),d=std::max<size_t>(1,t.depth>>m),row=(w+edge-1)/edge*one,image=row*((h+edge-1)/edge);
   if(p){const MTLRegion r=MTLRegionMake3D(0,0,0,w,h,d);if(back)[t replaceRegion:r mipmapLevel:m slice:l withBytes:p+at bytesPerRow:row bytesPerImage:image];else [t getBytes:p+at bytesPerRow:row bytesPerImage:image fromRegion:r mipmapLevel:m slice:l];}
   at+=image*d;}
  return at;}
 static void fetch(Row &r){if(!r.out)return;r.out=false;id t=r.thing;if(!t)return;[(id<MTLResource>)t setPurgeableState:MTLPurgeableStateNonVolatile];walk(t,r.room->p+r.at,true);}
 id take(NSString *key){auto i=all.find(key.UTF8String);if(i==all.end())return nil;id t=i->second.thing;if(!t){all.erase(i);return nil;}fetch(i->second);return t;}
};
inline id shelf_find(NSString *key){auto &s=Shelf::one();std::lock_guard<std::mutex> l(s.gate);return s.take(key);}
// 放上去；别人抢先放了同名的，拿回架上那份
inline id shelf_put(NSString *key,id thing){auto &s=Shelf::one();std::lock_guard<std::mutex> l(s.gate);if(id was=s.take(key))return was;auto &r=s.all[key.UTF8String];r={};r.thing=thing;return thing;}
// 说好装上就不改的，偏有一样会改（城升了档，街面图换一层）：改它的人说一声，抄出去的旧样作废，下回重抄
inline void shelf_changed(id thing){auto &s=Shelf::one();std::lock_guard<std::mutex> l(s.gate);if(thing)for(auto &i:s.all)if(i.second.thing==thing){Shelf::fetch(i.second);i.second.room=nullptr;}}
// 都寄存出去。叫的人要保证显卡手上没有在用它们的活。盘上占不到地方就不寄存。回还了多少字节
inline size_t shelf_rest(){
 auto &s=Shelf::one();std::lock_guard<std::mutex> l(s.gate);std::vector<std::pair<Shelf::Row*,id>> go;size_t fresh=0,all=0;
 for(auto i=s.all.begin();i!=s.all.end();){auto &r=i->second;id t=r.thing;if(!t){i=s.all.erase(i);continue;}++i;if(r.out)continue;const size_t n=Shelf::walk(t,nullptr,false);if(n<65536)continue;all+=n;go.push_back({&r,t});if(!r.room)r.at=fresh,fresh+=n+vm_page_size-1&~size_t(vm_page_size-1);}
 if(fresh){
  std::string name=[NSTemporaryDirectory() stringByAppendingPathComponent:@"shelfXXXXXX"].fileSystemRepresentation;const int file=mkstemp(name.data());if(file<0)return 0;unlink(name.c_str());
  fstore_t want={F_ALLOCATEALL,F_PEOFPOSMODE,0,off_t(fresh),0};void *p=MAP_FAILED;if(fcntl(file,F_PREALLOCATE,&want)!=-1&&!ftruncate(file,fresh))p=mmap(nullptr,fresh,PROT_READ|PROT_WRITE,MAP_SHARED,file,0);close(file);if(p==MAP_FAILED)return 0;
  auto room=std::make_shared<Shelf::Room>(p,fresh);for(auto &g:go)if(!g.first->room)Shelf::walk(g.second,room->p+g.first->at,false),g.first->room=room;}
 for(auto &g:go)g.first->out=true,[(id<MTLResource>)g.second setPurgeableState:MTLPurgeableStateEmpty];return all;
}
// 都抄回来。几条线一起抄；谁都可以叫，已经在的不动
inline void shelf_wake(){
 auto &s=Shelf::one();std::lock_guard<std::mutex> l(s.gate);std::vector<Shelf::Row*> back;for(auto &i:s.all)if(i.second.out)back.push_back(&i.second);if(back.empty())return;
 auto rows=back.data();const size_t n=back.size();dispatch_apply(n,DISPATCH_APPLY_AUTO,^(size_t i){Shelf::fetch(*rows[i]);});
}
// 内存里的一块：内容一个字节不差才算同一份
inline NSString *shelf_name(const void *bytes,size_t n){
 const auto *p=static_cast<const unsigned char*>(bytes);uint64_t h[4]={1,2,3,4};size_t i=0;
 for(;i+32<=n;i+=32)for(int k=0;k<4;k++){uint64_t v;memcpy(&v,p+i+8*k,8);h[k]=(h[k]^v)*0x9e3779b97f4a7c15ull;h[k]^=h[k]>>29;}
 for(;i<n;i++)h[0]=(h[0]^p[i])*0x100000001b3ull;
 return [NSString stringWithFormat:@"%zu %llx %llx",n,(unsigned long long)(h[0]^h[1]*31),(unsigned long long)(h[2]^h[3]*31)];
}
// 装素材一律走这里：先拿内容去架上比，有就直接用，没有才开显存。先开再比，每造一片海都要白占一整份
inline id<MTLBuffer> shelf_bytes(id<MTLDevice> dev,const void *p,size_t n){
 const auto fresh=[&]{return [dev newBufferWithBytes:p length:n options:MTLResourceStorageModeShared];};if(n<65536)return fresh();
 NSString *key=shelf_name(p,n);id<MTLBuffer> was=shelf_find(key);if(was)return was.length==n&&!memcmp(was.contents,p,n)?was:fresh();
 id<MTLBuffer> b=fresh();return b?shelf_put(key,b):b;
}
// 已经在显存里、装好又改过的（船身切小格）：改完再比，有同样的就用架上那块
inline id<MTLBuffer> shelf_same(id<MTLBuffer> b){
 if(!b||b.length<65536)return b;
 id<MTLBuffer> on=shelf_put(shelf_name(b.contents,b.length),b);return on==b||(on.length==b.length&&!memcmp(on.contents,b.contents,b.length))?on:b;
}
