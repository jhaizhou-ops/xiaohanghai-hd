// 视频画面（8 位双平面）里取一面当贴图，不拷贝：0 是亮度，1 是色度。画面要攥到显卡用完，一放手就会被拿去写下一格。
// 不走系统的贴图缓存（CVMetalTextureCache）：它把用完的图再留一秒，十个人打架那一秒就是五十兆。
#pragma once
#import <CoreVideo/CoreVideo.h>
#import <Metal/Metal.h>
static inline id<MTLTexture> pack_plane(id<MTLDevice> dev,CVPixelBufferRef im,int plane,MTLTextureUsage use=MTLTextureUsageShaderRead){
    IOSurfaceRef s=CVPixelBufferGetIOSurface(im);if(!s)return nil;
    MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:plane?MTLPixelFormatRG8Unorm:MTLPixelFormatR8Unorm width:CVPixelBufferGetWidthOfPlane(im,plane) height:CVPixelBufferGetHeightOfPlane(im,plane) mipmapped:NO];
    d.usage=use;d.storageMode=MTLStorageModeShared;return [dev newTextureWithDescriptor:d iosurface:s plane:plane];
}
