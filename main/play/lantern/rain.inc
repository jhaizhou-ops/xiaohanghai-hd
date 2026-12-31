// 雨夜那一页合好以后，在成品上再走一遍雨（rain.h）。由 present.inc 引入；lbWet 是页面那边写的（page.h），头两个都是 0 就什么也不做。
extern float lbWet[6];                                      // 远景、近景各几成；纸条占的地方 左 上 右 下，几分之几
static int lbRaining(void){return lbWet[0]+lbWet[1]>0;}
static void lbRain(id<MTLComputeCommandEncoder> c,id<MTLTexture> to,float open){
    if(!lbRaining())return;static id<MTLComputePipelineState> pipe;static int tried;if(!pipe&&!tried){tried=1;NSError *e=nil;id<MTLLibrary> l=town_lib("glass",&e);if(l)pipe=town_pipe(l,@"rain",&e);if(!pipe)LOG("[黑市] 下不了雨 %s",e.localizedDescription.UTF8String);}if(!pipe)return;
    // 灯火：几个不成倍数的快慢叠起来，隔几秒一阵风压一下。时间从头一次下雨算起，数字小，算得准
    static uint64_t from;const uint64_t now=now_ns();if(!from)from=now;const double t=fmod((now-from)/1e9,3600),gust=pow(MAX(0,sin(t*.93)*sin(t*.37+1)),14),wick=-.08+.075*sin(t*7.3)+.05*sin(t*13.1+1)+.03*sin(t*23.7+2)-.36*gust;
    const struct{float slip[4],deck[2],time,wick;}f={{lbWet[2],lbWet[3],lbWet[4],lbWet[5]},{lbWet[0]*open,lbWet[1]*open},(float)t,(float)wick*open*MIN(1,lbWet[0]+lbWet[1])};
    [c setComputePipelineState:pipe];[c setTexture:to atIndex:0];[c setBytes:&f length:sizeof f atIndex:0];[c dispatchThreads:MTLSizeMake(to.width,to.height,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
}
