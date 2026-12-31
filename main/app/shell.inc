// 应用外壳里已经用上的几样（shell.h）：显卡资源架、素材路径、着色器、屏幕、白刃战交结果。海战和航行联编各包含一次（sea_battle.mm）。
// 换场景眼下还是海战自己管（stage105.inc）；第 4 步四个场景都走这里。
#include "app/shell.h"
#include "app/pipes.h"
NSString* shell_path(NSString *asset){                      // main 目录：从工作目录往上找，应用和单独出海的程序都成立
 static NSString *root;static dispatch_once_t once;dispatch_once(&once,^{NSString *here=NSFileManager.defaultManager.currentDirectoryPath;for(NSString *up in @[@"",@"..",@"../..",@"../../.."]){NSString *p=[here stringByAppendingPathComponent:up].stringByStandardizingPath;if(!root&&[NSFileManager.defaultManager fileExistsAtPath:[p stringByAppendingPathComponent:@"melee/deck"]])root=p;}if(!root)NSLog(@"从 %@ 往上找不到 main 目录",here);});
 return asset.length?[root stringByAppendingPathComponent:asset]:root;
}
static Screen shellScreen={1920,1080,0,0,0,0,1,0,1920,1080};
const Screen *shell_screen(void){return &shellScreen;}
static float shellLoud=1;float shell_loud(void){return shellLoud;}
static bool shellQuiet=false;bool shell_quiet(void){return shellQuiet;}
id<MTLLibrary> shell_library(NSString *lib){
 static NSMutableDictionary *all=[NSMutableDictionary new];@synchronized(all){id<MTLLibrary> l=all[lib];if(!l){NSError *e=nil;l=[MTLCreateSystemDefaultDevice() newLibraryWithURL:[NSURL fileURLWithPath:shell_path([NSString stringWithFormat:@"bin/%@.metallib",lib])] error:&e];if(!l){NSLog(@"着色器 %@ 打不开 %@",lib,e.localizedDescription);return nil;}all[lib]=l;}return l;}
}
id<MTLRenderPipelineState> shell_render(MTLRenderPipelineDescriptor *d){NSError *e=nil;auto s=[MTLCreateSystemDefaultDevice() newRenderPipelineStateWithDescriptor:d error:&e];if(!s)NSLog(@"%@",e);return s;}
@implementation Stock{NSMapTable<id,NSString*> *held;NSMutableSet *kept;}
@synthesize device=device,queue=queue;
-(instancetype)initWithQueue:(id<MTLCommandQueue>)q{if((self=[super init])){queue=q;device=q.device;held=[NSMapTable weakToStrongObjectsMapTable];kept=[NSMutableSet new];}return self;}
-(id)hold:(id)r name:(NSString*)n{if(r){@synchronized(self){[held setObject:n forKey:r];[kept addObject:r];}[(id<MTLResource>)r setLabel:n];}return r;}
-(id<MTLTexture>)texture:(MTLTextureDescriptor*)d name:(NSString*)n{return [self hold:[device newTextureWithDescriptor:d] name:n];}
-(id<MTLBuffer>)buffer:(NSUInteger)b options:(MTLResourceOptions)o name:(NSString*)n{return [self hold:[device newBufferWithLength:b options:o] name:n];}
-(id<MTLTexture>)keep:(id<MTLTexture>)t name:(NSString*)n{return [self hold:t name:n];}
-(id<MTLBuffer>)map:(NSString*)path{
 const int f=open(path.fileSystemRepresentation,O_RDONLY);struct stat s;if(f<0||fstat(f,&s)){if(f>=0)close(f);return nil;}const size_t page=size_t(getpagesize()),n=(size_t(s.st_size)+page-1)/page*page;void *p=mmap(nullptr,n,PROT_READ,MAP_PRIVATE,f,0);close(f);if(p==MAP_FAILED)return nil;
 return [self hold:[device newBufferWithBytesNoCopy:p length:n options:MTLResourceStorageModeShared deallocator:^(void *q,NSUInteger m){munmap(q,m);}] name:path.lastPathComponent];}
-(void)drop:(id<MTLResource>)r{@synchronized(self){if(r)[kept removeObject:r];}}
-(void)clear{                                                // 离场：全放掉。过一秒，当帧的都回收了再核对，还被谁拿着就按名字报
 @synchronized(self){[kept removeAllObjects];}NSMapTable *left=held;held=[NSMapTable weakToStrongObjectsMapTable];
 dispatch_after(dispatch_time(DISPATCH_TIME_NOW,NSEC_PER_SEC),dispatch_get_main_queue(),^{@autoreleasepool{for(id r in left.keyEnumerator)NSLog(@"离场以后还有人拿着：%@",[left objectForKey:r]);}});}
@end
// 白刃战演完把结果交回来，谁开的场谁接着
static void (^meleeDone)(const MeleeLeave*);
void melee_over(const MeleeLeave *q){if(auto done=meleeDone){meleeDone=nil;done(q);}}
