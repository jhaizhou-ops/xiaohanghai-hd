// 换场：两张活动的底图之间一段水彩过渡，用一张小颜料图。界面的淡出淡入在 compose.inc
typedef struct {float t,dir;} PassageParams;
static id<MTLComputePipelineState> passKernel;
enum { PASS_MS = 900 };                                   // 一次转场多长
static BOOL passOpen(Town *town){
    if(town->passage)return town->passage>0;
    town->passage=-1;
    NSError *error=nil;
    if(!passKernel){
        id<MTLLibrary> lib=town_lib("transition",&error);
        passKernel=lib?town_pipe(lib, @"passage", &error):nil;
        extern void passage_audio_open(void);
        passage_audio_open();
    }
    town->passPaint=air_texture(town,1024,1024,MTLPixelFormatRGBA8Unorm,"../../towns/passage/pigment.rgba");
    if(!town->passPaint||!passKernel){MLOG("[passage] init failed %s",error.description.UTF8String);return NO;}
    town->passage=1;
    MLOG("[passage] ready");
    return YES;
}
static id<MTLTexture> passDraw(Town *town,id<MTLTexture> from,id<MTLTexture> to,PassageParams p,unsigned slot){
    if(!from||!to||!passOpen(town))return nil;
    slot%=3;
    if(!town->passOutput[slot])town->passOutput[slot]=air_texture(town,1920,1080,MTLPixelFormatRGBA8Unorm,NULL);
    id<MTLTexture> target=town->passOutput[slot];
    if(!target)return nil;
    id<MTLComputeCommandEncoder> e=[gate_page() computeCommandEncoder];
    [e setComputePipelineState:passKernel];
    [e setTexture:from atIndex:0];[e setTexture:to atIndex:1];[e setTexture:town->passPaint atIndex:2];
    [e setTexture:target atIndex:3];
    [e setBytes:&p length:sizeof p atIndex:0];
    [e dispatchThreads:MTLSizeMake(1920,1080,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
    [e endEncoding];return target;
}
