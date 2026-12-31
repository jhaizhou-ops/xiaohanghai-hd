// Mac 这头的探头：按出生先后记住每张贴图、每块缓冲，最后全倒出来。Windows 替身那头按同样次序倒（mtl.mm），两边第几号对第几号，画面不对时一件件往前找
#import <Metal/Metal.h>
#import <objc/runtime.h>
#include <vector>
#include <mutex>
static std::vector<id<MTLResource>> all;static std::mutex gate;static id<MTLDevice> dev;
static bool shut;static id keep(id x){if(x&&!shut){std::lock_guard<std::mutex> l(gate);all.push_back(x);CFRetain((__bridge CFTypeRef)x);}return x;}      // 叫的人以为拿到的是自己那一份，多记一次
static void hook(Class c,SEL s,id(^make)(IMP)){Method m=class_getInstanceMethod(c,s);if(!m)return;method_setImplementation(m,imp_implementationWithBlock(make(method_getImplementation(m))));}
__attribute__((constructor)) static void up(void){
 if(!getenv("PROBE"))return;dev=MTLCreateSystemDefaultDevice();Class c=object_getClass(dev);
 hook(c,@selector(newTextureWithDescriptor:),^(IMP o){SEL s=@selector(newTextureWithDescriptor:);return ^id(id me,id d){return keep(((id(*)(id,SEL,id))o)(me,s,d));};});
 hook(c,@selector(newBufferWithLength:options:),^(IMP o){SEL s=@selector(newBufferWithLength:options:);return ^id(id me,NSUInteger n,NSUInteger k){return keep(((id(*)(id,SEL,NSUInteger,NSUInteger))o)(me,s,n,k));};});
 hook(c,@selector(newBufferWithBytes:length:options:),^(IMP o){SEL s=@selector(newBufferWithBytes:length:options:);return ^id(id me,const void *p,NSUInteger n,NSUInteger k){return keep(((id(*)(id,SEL,const void*,NSUInteger,NSUInteger))o)(me,s,p,n,k));};});
}
extern "C" void probe_from(int){}
extern "C" void probe_dump(const char *dir){shut=true;
 [NSFileManager.defaultManager createDirectoryAtPath:@(dir) withIntermediateDirectories:YES attributes:nil error:nil];id<MTLCommandQueue> q=[dev newCommandQueue];int i=-1;
 for(id r:all){i++;@autoreleasepool{
  if([r conformsToProtocol:@protocol(MTLTexture)]){id<MTLTexture> t=r;const auto f=t.pixelFormat;
   const int b=f==MTLPixelFormatR8Unorm?1:f==MTLPixelFormatR16Float||f==MTLPixelFormatRG8Unorm||f==MTLPixelFormatDepth16Unorm||f==MTLPixelFormatR16Unorm?2:f==MTLPixelFormatRGBA8Unorm||f==MTLPixelFormatBGRA8Unorm||f==MTLPixelFormatR32Float||f==MTLPixelFormatRG16Float||f==MTLPixelFormatDepth32Float||f==MTLPixelFormatR32Uint||f==MTLPixelFormatRGB10A2Unorm||f==MTLPixelFormatRG11B10Float?4:f==MTLPixelFormatRGBA16Float||f==MTLPixelFormatRG32Float?8:f==MTLPixelFormatRGBA32Float?16:0;
   const int n=t.arrayLength;if(!b||t.storageMode==MTLStorageModeMemoryless||t.sampleCount>1){printf("%04d 贴图 %s 格式 %d %dx%dx%d 层 %d 级 %d 跳过\n",i,t.label.UTF8String?:"",int(f),int(t.width),int(t.height),int(t.depth),n,int(t.mipmapLevelCount));continue;}
   size_t row=t.width*b,img=row*t.height;id<MTLBuffer> o=[q.device newBufferWithLength:img*t.depth*n options:MTLResourceStorageModeShared];id<MTLCommandBuffer> c=[q commandBuffer];id<MTLBlitCommandEncoder> e=[c blitCommandEncoder];
   for(int k=0;k<n;k++)[e copyFromTexture:t sourceSlice:k sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(t.width,t.height,t.depth) toBuffer:o destinationOffset:k*img*t.depth destinationBytesPerRow:row destinationBytesPerImage:img];
   [e endEncoding];[c commit];[c waitUntilCompleted];NSString *p=[NSString stringWithFormat:@"%@/%04d-t%d-%dx%dx%dx%d.bin",@(dir),i,int(f),int(t.width),int(t.height),int(t.depth),n];[[NSData dataWithBytesNoCopy:o.contents length:o.length freeWhenDone:NO] writeToFile:p atomically:NO];
  }else{id<MTLBuffer> t=r;id<MTLBuffer> o=[q.device newBufferWithLength:t.length options:MTLResourceStorageModeShared];id<MTLCommandBuffer> c=[q commandBuffer];id<MTLBlitCommandEncoder> e=[c blitCommandEncoder];const size_t n=t.length&~3ul;if(n)[e copyFromBuffer:t sourceOffset:0 toBuffer:o destinationOffset:0 size:n];[e endEncoding];[c commit];[c waitUntilCompleted];
   NSString *p=[NSString stringWithFormat:@"%@/%04d-b-%d.bin",@(dir),i,int(t.length)];[[NSData dataWithBytesNoCopy:o.contents length:o.length freeWhenDone:NO] writeToFile:p atomically:NO];}
 }}
}
