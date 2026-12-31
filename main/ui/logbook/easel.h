// 船厂场地上的画架：绷的是玩家此刻的纹章，没画过是一块空帆布。点它去画，画完回来架上和船上一起换新。图是 界面/船图/画架.py 出的
#import <Metal/Metal.h>
#include "../../play/crest/crest.h"
// 纹章抄成一张能贴在纸上的图：贴图里是线性预乘，这里换成平常的预乘
static CGImageRef crestImage(const CrestLook *c){
    static id m;static unsigned was;if(!c->seq)return NULL;if(m&&was==c->seq)return (__bridge CGImageRef)m;id<MTLDevice> dev=MTLCreateSystemDefaultDevice();id<MTLTexture> t=crest_texture(dev);if(!t)return NULL;
    const NSUInteger at=t.mipmapLevelCount>1,n=t.width>>at;id<MTLBuffer> b=[dev newBufferWithLength:n*n*4 options:MTLResourceStorageModeShared];id<MTLCommandBuffer> k=[[dev newCommandQueue] commandBuffer];id<MTLBlitCommandEncoder> e=[k blitCommandEncoder];
    [e copyFromTexture:t sourceSlice:0 sourceLevel:at sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(n,n,1) toBuffer:b destinationOffset:0 destinationBytesPerRow:n*4 destinationBytesPerImage:n*n*4];[e endEncoding];[k commit];[k waitUntilCompleted];
    float line[256];for(int i=0;i<256;i++){const float v=i/255.f;line[i]=v<=.04045f?v/12.92f:powf((v+.055f)/1.055f,2.4f);}
    uint8_t *p=b.contents;for(NSUInteger i=0;i<n*n;i++,p+=4){const float a=p[3]/255.f;if(!p[3])continue;const float t=MAX(0,MIN(1,(a-.179f)/.3f)),u=MIN(1,a/.1f),k=.95f*t*t*(3-2*t)*u*u*(3-2*u);p[3]=(uint8_t)lroundf(k*255);      // 盖得多实，和船上同一个算法
        for(int j=0;j<3;j++){const float v=MIN(1,line[p[j]]/a);p[j]=(uint8_t)lroundf(k*255*(v<=.0031308f?v*12.92f:1.055f*powf(v,1/2.4f)-.055f));}}
    CGColorSpaceRef s=CGColorSpaceCreateDeviceRGB();CGDataProviderRef d=CGDataProviderCreateWithCFData((__bridge CFDataRef)[NSData dataWithBytes:b.contents length:n*n*4]);m=CFBridgingRelease(CGImageCreate(n,n,8,32,n*4,s,(CGBitmapInfo)kCGImageAlphaPremultipliedLast,d,NULL,true,kCGRenderingIntentDefault));CGDataProviderRelease(d);CGColorSpaceRelease(s);was=c->seq;return (__bridge CGImageRef)m;
}
// 立在船尾和右边那张纸之间。地方窄就缩小、往前挪，不挡船；live：点得动
// 捏船的台子：半边木头半边泥的一条船模，和画架并排。点它就给台上正看着的这条船捏个样子。图是 界面/船图/模型台.py 出的
static void bench_(CGFloat x,CGFloat y,CGFloat w,int mine,int live){
    CGImageRef m=art(@"scene/modelbench.webp");if(!m)return;const CGFloat h=w*CGImageGetHeight(m)/CGImageGetWidth(m);const CGRect r=CGRectMake(x-w/2,y-h,w,h);for(int i=0;i<2;i++)pool(x+(i?.38:-.38)*w,y-1,w*.13,w*.028,HEX(0x4a3420,.40));pool(x,y+3,w*.50,w*.03,HEX(0x4a3420,.20));image(m,r);
    NSString *s=mine?@"改样子":@"捏船";const CGFloat v=widthOf(s,BRUSH,30)+44;const CGRect t=CGRectMake(x-v/2,y+12,v,52);slip(t,0);text(s,t.origin.x+22,y+48,BRUSH,30,INK,L_);if(live)spot(CGRectUnion(CGRectInset(r,-4,-4),CGRectInset(t,-10,-10)),HIT_KEY,PINCH_);
}
static void easel_(CGFloat left,CGFloat ground,int live){
    enum{TALL=388};const CGFloat W=TALL*.7117,room=stageR-16-left,k=MAX(.6,MIN(1,room/(W+26))),w=W*k,h=TALL*k,x=stageR-16-w/2-MAX(0,room-w)*.45,y=ground+30+(1-k)*92;CrestLook c;crest_look(&c);
    CGImageRef m=art(@"scene/easel.webp");if(!m)return;const CGRect r=CGRectMake(x-w/2,y-h,w,h),cloth=CGRectMake(r.origin.x+.128*w,r.origin.y+.113*h,.746*w,.549*h);
    for(int i=0;i<2;i++)pool(x+(i?.41:-.41)*w+16*k,y-1,34*k,7*k,HEX(0x4a3420,.42));pool(x+20*k,y+3,w*.52,8*k,HEX(0x4a3420,.20));image(m,r);
    if(c.seq){                                              // 布染成帆的颜色，边条照样，都用正片叠底，布纹、针脚透得出来；纹章照实盖上去，和船上一样，叠底的话深布上镶的浅边就没了
        const CGRect in=CGRectInset(cloth,11*k,12*k);CGContextSaveGState(cx);CGContextSetBlendMode(cx,kCGBlendModeMultiply);
        fill((Ink){MIN(1,c.sail[0]/.941f),MIN(1,c.sail[1]/.910f),MIN(1,c.sail[2]/.827f),1});CGContextFillRect(cx,cloth);
        for(int i=0;i<MIN(2,c.hem);i++){ink((Ink){c.edge[0],c.edge[1],c.edge[2],.92},(i?2.4:7)*k);CGContextStrokeRect(cx,CGRectInset(in,(i?14:6)*k,(i?14:6)*k));}
        CGContextSetBlendMode(cx,kCGBlendModeNormal);CGImageRef q=crestImage(&c);const CGFloat z=(c.lay?.30:.94)*MIN(in.size.width,in.size.height)*(c.hem?.86:.96)/MAX(1,c.reach);
        if(q&&!c.lay)image(q,CGRectMake(CGRectGetMidX(in)-z/2,CGRectGetMidY(in)-z/2,z,z));
        if(q&&c.lay)for(int j=0;j<3;j++)for(int i=0;i<3-(j&1);i++)image(q,CGRectMake(CGRectGetMidX(in)+(i-(j&1?.5:1))*in.size.width*.29-z/2,CGRectGetMidY(in)+(j-1)*in.size.height*.28-z/2,z,z));
        CGContextRestoreGState(cx);
    }
    NSString *s=c.seq?@"改纹章":@"画纹章";const CGFloat g=lead(38),v=widthOf(s,BRUSH,30)+g+44;const CGRect t=CGRectMake(x-v/2,y+12,v,52);slip(t,0);if(g)knob(@"＋",t.origin.x+34,CGRectGetMidY(t));text(s,t.origin.x+22+g,y+48,BRUSH,30,INK,L_);
    if(live)spot(CGRectUnion(CGRectInset(r,-6,-6),CGRectInset(t,-14,-10)),HIT_KEY,PLUS);
}
