// 整屏场景在呈现端的一半：收下新的一页时，把底图和几层在显卡上合成这一页（ground.metal.h）。由 present.inc 引入，在 lb_lend 借出的那一刻叫
#include "ground.h"
extern LBGround lbGround;extern id<MTLTexture> lbGroundPic;extern const void *lbGroundPx[2];extern unsigned lbGroundVer[3];   // 都在 lb_lend 的锁里看。px、ver：0 under 1 add；ver[2] 是上头那页字
static id<MTLTexture> groundTex[3];static unsigned groundSeen[3];
static void groundDrop(void){shed(groundTex,3);memset(groundSeen,0,sizeof groundSeen);}
static void groundPut(int i,const void *px,int w,int h){                    // 没换过的不再传
    if(!px||w<1||h<1)return;id<MTLTexture> t=groundTex[i];
    if(t.width!=w||t.height!=h){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];d.usage=MTLTextureUsageShaderRead;d.storageMode=MTLStorageModeShared;groundTex[i]=t=[g_dev newTextureWithDescriptor:d];groundSeen[i]=0;}
    if(groundSeen[i]==lbGroundVer[i])return;groundSeen[i]=lbGroundVer[i];[t replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:px bytesPerRow:(NSUInteger)w*4];
}
static int groundInto(id<MTLTexture> to,const void *px,int w,int h){                         // 合到 to 里。返回 0：合不了
    static id<MTLComputePipelineState> pipe;static int tried;if(!pipe&&!tried){tried=1;NSError *e=nil;id<MTLLibrary> l=town_lib("glass",&e);if(l)pipe=town_pipe(l,@"ground",&e);if(!pipe)LOG("[RED] 登岸合不了 %s",e.localizedDescription.UTF8String);}
    const LBGround f=lbGround;if(!pipe||!lbGroundPic)return 0;
    groundPut(0,lbGroundPx[0],f.under[2],f.under[3]);groundPut(1,lbGroundPx[1],f.add[2],f.add[3]);groundPut(2,px,w,h);
    id<MTLCommandBuffer> cb=[g_queue commandBuffer];id<MTLComputeCommandEncoder> c=[cb computeCommandEncoder];[c setComputePipelineState:pipe];
    id<MTLTexture> some=groundTex[2],t[5]={lbGroundPic,groundTex[0]?:some,groundTex[1]?:some,some,to};for(int i=0;i<5;i++)[c setTexture:t[i] atIndex:i];
    [c setBytes:&f length:sizeof f atIndex:0];[c dispatchThreads:MTLSizeMake(w,h,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[c endEncoding];[cb commit];return 1;
}
