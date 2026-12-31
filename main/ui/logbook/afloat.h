// 日记、码头、海湾里停着的自己的船。没画过纹章用现成的 art/float；画过的照船台那一路现画一张带纹章的，存在系统的缓存目录，改了纹章再画
#include "../../play/shells/keel.h"
static NSCache *floatHave;static unsigned floatSeq;static uint64_t floatMark;                 // 画好的；是哪一枚的；那一枚图样和配色的指纹：序号每份存档从头数，不能拿来认
static NSString *floatFile(int type){return [NSSearchPathForDirectoriesInDomains(NSCachesDirectory,NSUserDomainMask,YES).firstObject stringByAppendingPathComponent:F(@"uw4-crest/%016llx-%02d.png",floatMark,type)];}
static int floatReady(void){                                // 有纹章、画得出来
    CrestLook c;crest_look(&c);if(!c.seq||!slipYard.paint)return 0;if(c.seq==floatSeq)return 1;CGImageRef m=crestImage(&c);if(!m)return 0;floatSeq=c.seq;if(!floatHave)floatHave=larder();[floatHave removeAllObjects];floatWant=0;
    uint64_t h=1469598103934665603ull;const uint8_t *const from[3]={(const uint8_t*)&c.sail,NULL,(const uint8_t*)__DATE__ __TIME__};NSData *d=CFBridgingRelease(CGDataProviderCopyData(CGImageGetDataProvider(m)));const size_t n[3]={sizeof c-offsetof(CrestLook,sail),d.length,sizeof __DATE__ __TIME__};
    for(int k=0;k<3;k++){const uint8_t *p=k==1?d.bytes:from[k];for(size_t i=0;i<n[k];i++)h=(h^p[i])*1099511628211ull;}floatMark=h;return 1;
}
static int floatBit(int type){return type>100&&type<100+KEEL_ALL?type-66:type;}      // floatWant 里的第几位：旧船 0–33，船厂卖的新船跟在后面
static CGImageRef floatArt(int type){
    NSString *plain=type>100&&type<100+KEEL_ALL?F(@"legend/%s_float.webp",SHELL[type-100].mesh):F(@"float/%02d.webp",type);if(strangers||type<0||floatBit(type)>63||!floatReady())return art(plain);id m=[floatHave objectForKey:@(type)];if(m)return lent(m);
    CGImageSourceRef s=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:floatFile(type)],NULL);if(s){m=CFBridgingRelease(CGImageSourceCreateImageAtIndex(s,0,NULL));CFRelease(s);}if(m){[floatHave setObject:m forKey:@(type)];return lent(m);}
    floatWant|=1ull<<floatBit(type);return art(plain);
}
static NSString *floatTag(int type){floatArt(type);return !strangers&&[floatHave objectForKey:@(type)]?F(@"c%u",floatSeq):@"";}
static void floatWork(void){                                // 走帧时停稳了来补一型，画好重画这一页
    const int bit=__builtin_ctzll(floatWant),shell=bit>33?bit-34:0,type=shell?100+shell:bit;floatWant&=~(1ull<<bit);if(!floatReady())return;dispatch_sync(easel(),^{@autoreleasepool{
        const int W=canvas.w,H=canvas.h;const float k=MIN(W/1200.f,H/1230.f);SlipAsk q={.type=type,.gun=1,.banks=8,.figure=13,.mast={-1},.afloat=1,.crest=floatSeq,.turn=SLIP_FRONT,.unit=k,.x=W/2.f,.y=H*.92f};if(shell){const Keel *n=&KEEL[shell];q.type=SHELL[shell].type;q.gun=n->gun;q.flags=n->flags|shellBits(shell);for(int i=0;i<3;i++)q.mast[i]=n->mast[i];}
        const uint8_t *p=slipYard.paint(&q,W,H);slipSeen.m=NULL;int l=W,t=H,r=0,b=0;if(p)for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(p[((size_t)y*W+x)*4+3]>8){l=MIN(l,x);r=MAX(r,x+1);t=MIN(t,y);b=MAX(b,y+1);}
        if(r>l){const int w=r-l,h=b-t;NSMutableData *d=[NSMutableData dataWithLength:(size_t)w*h*4];for(int y=0;y<h;y++)memcpy((uint8_t*)d.mutableBytes+(size_t)y*w*4,p+((size_t)(y+t)*W+l)*4,w*4);
            CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGDataProviderRef v=CGDataProviderCreateWithCFData((__bridge CFDataRef)d);CGImageRef m=CGImageCreate(w,h,8,32,w*4,s,(CGBitmapInfo)kCGImageAlphaPremultipliedLast,v,NULL,true,kCGRenderingIntentDefault);CGDataProviderRelease(v);CGColorSpaceRelease(s);
            if(m){[floatHave setObject:(__bridge id)m forKey:@(type)];NSString *f=floatFile(type);dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{[NSFileManager.defaultManager createDirectoryAtPath:f.stringByDeletingLastPathComponent withIntermediateDirectories:YES attributes:nil error:nil];CGImageDestinationRef o=CGImageDestinationCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:f],CFSTR("public.png"),1,NULL);if(o){CGImageDestinationAddImage(o,m,NULL);CGImageDestinationFinalize(o);CFRelease(o);}CGImageRelease(m);});}
        }
        if(!floatWant&&!slipOpen&&slipYard.clear)slipYard.clear();
    }});dirty=1;
}
