// 片尾名单：字底下垫一层化开的暗影，浅画上也看得清。由 town.m 包含一次
// 名单写在一张整屏的画布上（48440），换一页重写，淡入淡出也在这张上变，所以露面时每帧都垫一遍；写的时候先画到紧挨着它新开的那张草稿上。换页以后头一张来的就是草稿，前一号就是名单；中途换过底画的，草稿会另开一张、名单还是上一页那张，所以两张里先来的算
// 要淡出时原程序把画布抄一份，再拿那份一点点变淡；抄到的是垫过暗影的。所以这页最浓的时候留一张干净的字，字和影都从它来，画布只用来看淡到几成。刚换页那一格画布上还是上一页的残字，等它清空了再露面；头一页是先写满、再从头淡入，写满的那两格也不露
extern _Atomic int lbRoll;
static id<MTLTexture> rolled(id<MTLTexture> t,uint64_t serial){
    static uint64_t text,next;static int told,left,found,hop;static id<MTLTexture> pure,soft,out[2];static int at;static id<MTLBuffer> far;static id<MTLComputePipelineState> step[4];
    const int roll=atomic_load(&lbRoll);if(!roll){if(far){shed(&pure,1);shed(&soft,1);shed(out,2);far=nil;}return nil;}      // 名单放完了，三张整屏的当场还
    if(t.width!=1920||t.height!=1080||t.pixelFormat!=MTLPixelFormatRGBA8Unorm)return nil;
    if(roll!=told){told=roll;next=serial-1;found=hop=0;left=-1;}if(!found&&(serial==text||serial==next)){found=1;text=serial;}if(!found||serial!=text)return nil;
    static NSString *const N[4]={@"rollFar",@"rollKeep",@"rollSoft",@"rollDusk"};
    if(!step[3]){NSError *e=nil;id<MTLLibrary> l=town_lib("glass",&e);for(int i=0;i<4;i++)if(!(step[i]=town_pipe(l,N[i],&e))){MLOG("[片尾] 暗影 %s",e.description.UTF8String);return nil;}}
    if(!far){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm width:480 height:270 mipmapped:NO];d.usage=MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite;d.storageMode=MTLStorageModePrivate;soft=[g_dev newTextureWithDescriptor:d];d.pixelFormat=MTLPixelFormatRGBA8Unorm;d.width=1920;d.height=1080;pure=[g_dev newTextureWithDescriptor:d];for(int i=0;i<2;i++){out[i]=[g_dev newTextureWithDescriptor:d];res_add(out[i]);}
        far=[g_dev newBufferWithLength:16 options:MTLResourceStorageModeShared];}
    uint32_t *f=far.contents;f[0]=0;f[2]=left!=0;f[3]=hop<4?64:255;if(left<0)f[1]=0;at^=1;id<MTLCommandBuffer> cb=[g_queue commandBuffer];id<MTLComputeCommandEncoder> c=[cb computeCommandEncoder];id<MTLTexture> use[4][3]={{t},{t,pure},{pure,soft},{pure,soft,out[at]}};      // f：眼下最浓多少；干净的那张是多浓的时候留的；还是不是上一页的残字；一格最多浓起来多少，再多就是还没开始淡入
    [c setBuffer:far offset:0 atIndex:0];for(int i=0;i<4;i++){[c setComputePipelineState:step[i]];for(int k=0;k<3&&use[i][k];k++)[c setTexture:use[i][k] atIndex:k];[c dispatchThreads:i&1?MTLSizeMake(1920,1080,1):MTLSizeMake(480,270,1) threadsPerThreadgroup:MTLSizeMake(8,8,1)];}
    [c endEncoding];[cb commit];[cb waitUntilCompleted];if(left<0)left=f[0]<32?f[0]:0;else if(left&&f[0]!=left)left=0;else if(!left){if(f[0]>f[1]+f[3])hop++;else f[1]=MAX(f[0],f[1]);}return out[at];
}
