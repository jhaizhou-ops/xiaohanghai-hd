// 赌桌的画面。底图 3120×1440，手机长屏正好整张，方屏露正中；他是一块连续片段，头尾都落在同几张姿势图上，换片时叠十分之一秒。
// 桌面坐标：一格约八厘米（哈瓦那那只皮盅的口径）。底图上 (x,y) 那一点离眼睛 z=F*H/(y-Y0)，横着 x=(x-X0)*z/F；每座城的 Y0、H 照画里东西的大小对过。
#include <simd/simd.h>
#include <AVFoundation/AVFoundation.h>
#include <CoreVideo/CVMetalTextureCache.h>
#include "../../pack/pack.h"
#include "../../towns/host/shed.h"
enum{PW=3120,PH=1440};
typedef struct{const char *name;int frames,wide,hide;}Take;    // wide 用大一圈的取景；hide 另有一份遮挡图：手盖在桌上东西前面
typedef struct{const char *dir;float Y0,H,edge,roi[4],wide[4],gem[4],hole[4];int hw,hh;float top,tall,bet[4],alt[4],tell;int cards;float rim;}Scene;   // edge 桌子远边在哪一行；roi、wide、gem（押在桌上的宝物）、hole（遮挡图）都是底图上的 左上右下 / 左上宽高；hw、hh 遮挡图多大；top、tall 底图往上接高了多少行、一共多高（不写就是 1440）；bet 两边押上的钱摆哪（他的 x,y、我的 x,y），不写照 lay()；alt 另一处近景（斗虫的盆）片段盖哪一块；tell 报结果的纸条从哪一列起，不写是 1990；rim 遮挡图里最低才挡到这一行的格子不作数；cards 这家有没有牌（或罐里的虫）那张图
#define SILVER_R .14f                                       // 推的银币半径，和 shove.h 的口径按 london.inc 的 LT_S 对上
static Scene sc;static const float X0=1560,F=1500;
#define Y0 sc.Y0
#define H sc.H
typedef struct{simd_float4 size,cam,roi,wide,mix,hole,gem,near;}Look;
typedef struct{simd_float4 at,q,more;}Body;
static simd_float3 spot(float x,float y){const float z=F*H/(y-Y0);return simd_make_float3((x-X0)*z/F,0,z);}   // 底图上桌面的一点
static id<MTLDevice> dev;static id<MTLCommandQueue> queue;static NSString *home;static MTLPixelFormat PIX=MTLPixelFormatBGRA8Unorm;      // home：本目录在哪；PIX：成品是什么格式，游戏里跟别的层一样是 RGBA
@interface Leaf:NSObject{@public id<MTLTexture> pic;id<MTLBuffer> at;int n,still,who[12];simd_float4 mid[12];}@end      // 写好的字：只留有东西的几块，拼在一小张上；at 每块在屏上哪儿、在小张上哪儿。前 still 块不动，后面的是会弹、会挪的字条，who 是谁的，mid 绕着哪一点放大
@implementation Leaf @end
static Leaf *tLeaf;static simd_float2 (*tagMove)(int who);      // 那张字条眼下放大几倍、往下挪多少（占屏高几成）
static static struct{simd_float4 at;id<MTLTexture> pic;}shelf[12];static int nShelf;      // shelf 最后一桌柜子上的东西：at 底图上左上宽高
static id<MTLRenderPipelineState> pShelf,pLine,pFloor,pShade,pDie,pInk,pCup,pCoin,pCard,pPaper,pFade;static id<MTLTexture> tVeil;static float veil;static id<MTLDepthStencilState> dOn,dOff;
static int altView;                                         // 1 正看着另一处近景：底图换 alt.jpg，桌上的东西都不画
static id<MTLTexture> tAlt,tGem,tNear,tBase,tHide,tCard,tFat,tDeep;static id<MTLBuffer> bCup,bCupI,bCoin,bCoinI,bBead,bBeadI;static int nCup,nCoin,nBead,nCupOut;
static double gpuSpent;static int gpuFrames;                 // 录片时顺手记的显卡耗时
static float gemOn,nearOn,nearZoom=1;                                            // gemOn 宝物摆在桌上几成，nearOn 近看那一屏几成
static float easeS(float t){t=t<0?0:t>1?1:t;return t*t*(3-2*t);}
static simd_quatf spin(float a,float x,float y,float z){return simd_quaternion(a,simd_make_float3(x,y,z));}
// ---------- 他的片段：后台顺着解，手里只留几帧 ----------
@interface Reel:NSObject{@public NSMutableArray *box;AVAssetReader *r;AVAssetReaderTrackOutput *o;const Take *take;int want,got,done;id<MTLTexture> face,tone;CVMetalTextureRef ref,ref2;id pix;double at;float rate;NSCondition *lock;}@end
@implementation Reel -(void)dealloc{[r cancelReading];if(ref)CFRelease(ref);if(ref2)CFRelease(ref2);}@end
static CVMetalTextureCacheRef cache;static Reel *now,*was;static double swapAt;static dispatch_queue_t reelQ;
static Reel *reel(const Take *t,double at,float rate){
    Reel *x=[Reel new];x->take=t;x->at=at;x->rate=rate;x->got=-1;x->box=[NSMutableArray new];x->lock=[NSCondition new];
    __weak Reel *w=x;NSString *mov=[home stringByAppendingFormat:@"/art/%s/%s.mov",sc.dir,t->name];char real[PATH_MAX];NSURL *u=[NSURL fileURLWithPath:realpath(mov.fileSystemRepresentation,real)?@(real):mov];      // iPhone 上放视频的是系统另一个程序，隔着符号链接它读不到，先还原成真路径（同 figure/rite.inc）
    dispatch_async(reelQ,^{@autoreleasepool{Reel *y=w;if(!y)return;AVURLAsset *a=[AVURLAsset URLAssetWithURL:u options:nil];
            #pragma clang diagnostic push
            #pragma clang diagnostic ignored "-Wdeprecated-declarations"
            AVAssetTrack *k=[a tracksWithMediaType:AVMediaTypeVideo].firstObject;
            #pragma clang diagnostic pop
            if(!k){NSLog(@"[RED] 赌场缺素材 %@，这处会空着",u.path);y->done=1;return;}y->r=[AVAssetReader assetReaderWithAsset:a error:nil];
            y->o=[AVAssetReaderTrackOutput assetReaderTrackOutputWithTrack:k outputSettings:@{(id)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange),(id)kCVPixelBufferMetalCompatibilityKey:@YES}];[y->r addOutput:y->o];[y->r startReading];}
        for(;;)@autoreleasepool{Reel *y=w;if(!y||y->done)return;[y->lock lock];const int full=y->box.count>=2;[y->lock unlock];if(full){y=nil;usleep(2000);continue;}
            CMSampleBufferRef s=[y->o copyNextSampleBuffer];if(!s){y->done=1;y->o=nil;y->r=nil;return;}[y->lock lock];[y->box addObject:(__bridge id)CMSampleBufferGetImageBuffer(s)];[y->lock unlock];CFRelease(s);}});
    return x;
}
static void reelTo(Reel *x,double t,int patient){          // 走到这一刻该看的那一格。patient：录片时等解码
    if(!x)return;const int k=(int)fmin(x->take->frames-1,fmax(0,(t-x->at)*24*x->rate));id last=nil;
    for(int guard=0;x->got<k&&guard<4000;guard++){[x->lock lock];id p=x->box.firstObject;if(p)[x->box removeObjectAtIndex:0];[x->lock unlock];if(p){last=p;x->got++;guard=0;}else if(patient&&!x->done)usleep(1000);else break;}
    if(last){CVMetalTextureRef r[2]={0};CVPixelBufferRef p=(__bridge CVPixelBufferRef)last;for(int i=0;i<2;i++)CVMetalTextureCacheCreateTextureFromImage(NULL,cache,p,NULL,i?MTLPixelFormatRG8Unorm:MTLPixelFormatR8Unorm,CVPixelBufferGetWidthOfPlane(p,i),CVPixelBufferGetHeightOfPlane(p,i),i,r+i);      // 明暗一张、颜色半宽半高一张：比四通道省一大半，颜色在着色器里合
        if(r[0]&&r[1]){if(x->ref)CFRelease(x->ref);if(x->ref2)CFRelease(x->ref2);x->ref=r[0];x->ref2=r[1];x->pix=last;CVMetalTextureCacheFlush(cache,0);      // 用过的画面缓存要攥一秒才放，当场清
        x->face=CVMetalTextureGetTexture(r[0]);x->tone=CVMetalTextureGetTexture(r[1]);}}
}
static double beat(double t){return now?now->at+floor((t-now->at)*24*now->rate)/24/now->rate:t;}      // 陪衬的小动作跟着片段的格子走，不另外每帧动
static float reelLong(const Reel *x){return x?x->take->frames/24.f/x->rate:0;}
static void play(const Take *t,double at,float rate){if(now&&now->face)was=now;now=reel(t,at,rate);swapAt=-1;}
// ---------- 桌上的东西 ----------
enum{SEEDS=24,DICE=10,STACKS=20,CARDS=24,SILVER=6,LINES=8};
#define DIE_MINE .115f                                      // 骰子半边长：我的；他的离得远，大一点看得清
#define DIE_HIS .128f
typedef struct{simd_float3 at;simd_quatf q;float show,lit;int his;}Die;
typedef struct{float x,y,tx,ty;double t0;float last;int n;}Stack;      // 一摞金币，坐标用底图上的点；从 x,y 推到 tx,ty
static Die die[DICE];static struct{simd_float3 at;simd_quatf q;float show;}cup;static Stack stack[STACKS];static float stackHop[STACKS];
typedef struct{simd_float3 at;simd_quatf q;float show,lit;int face;float under;}Card;static Card card[CARDS];static struct{simd_float3 at;float yaw,show,lit;int his;}silver[SILVER];static int cardCols=5,chipKind=1;static struct{simd_float3 at;float show,big;int tone;}seed[SEEDS+1];
#define bead seed[SEEDS]                                    // 藏珠用的那一颗
static Body line[LINES];static int nLine;   // face 第几张花样；under 会被对手的手挡住；负的是平铺的牌按真透视画几成；lit 负的不落影子。silver 推的银币；line 桌上刻的线：at 正中，more 半长、半宽、多深
static simd_quatf faceUp(int f,float yaw){                 // 让第 f 面朝上：1 上 6 下 3 右 4 左 2 里 5 外
    static const float r[7][4]={{0},{0,1,0,0},{M_PI/2,-1,0,0},{M_PI/2,0,0,1},{-M_PI/2,0,0,1},{M_PI/2,1,0,0},{M_PI,1,0,0}};return simd_mul(spin(yaw,0,1,0),spin(r[f][0],r[f][1],r[f][2],r[f][3]));
}
static id<MTLRenderPipelineState> pipeOf(id<MTLLibrary> l,NSString *v,NSString *f,int blend){
    MTLRenderPipelineDescriptor *d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[l newFunctionWithName:v];d.fragmentFunction=[l newFunctionWithName:f];d.rasterSampleCount=4;d.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
    MTLRenderPipelineColorAttachmentDescriptor *c=d.colorAttachments[0];c.pixelFormat=PIX;c.blendingEnabled=blend;c.sourceRGBBlendFactor=c.sourceAlphaBlendFactor=MTLBlendFactorOne;c.destinationRGBBlendFactor=c.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
    NSError *e=nil;id<MTLRenderPipelineState> p=[dev newRenderPipelineStateWithDescriptor:d error:&e];if(!p)NSLog(@"[RED] 赌场管线 %@",e);return p;
}
static void lathe(const float (*p)[5],int n,int seg,id<MTLBuffer> __strong *v,id<MTLBuffer> __strong *ix,int *count){   // 半径、高、法线、第几种皮；法线全 0 的那一行断开
    float *a=malloc(28*n*(seg+1));uint16_t *k=malloc(12*n*seg);int m=0;
    for(int i=0;i<n;i++)for(int s=0;s<=seg;s++){const float t=s*2*M_PI/seg-M_PI,c=cosf(t),z=sinf(t),g=hypotf(p[i][2],p[i][3])+1e-6f;memcpy(a+7*(i*(seg+1)+s),(float[7]){p[i][0]*z,p[i][1],p[i][0]*c,p[i][2]/g*z,p[i][3]/g,p[i][2]/g*c,p[i][4]},28);}
    for(int i=0;i+1<n;i++){if((!p[i][2]&&!p[i][3])||(!p[i+1][2]&&!p[i+1][3]))continue;for(int s=0;s<seg;s++){const int q=i*(seg+1)+s,r=q+seg+1;const uint16_t f[6]={q,q+1,r,q+1,r+1,r};memcpy(k+m,f,12);m+=6;}}
    *v=[dev newBufferWithBytes:a length:28*n*(seg+1) options:0];*ix=[dev newBufferWithBytes:k length:2*m options:0];*count=m;free(a);free(k);
}
static id<MTLTexture> target(int w,int h,MTLPixelFormat f,int fat){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:f width:w height:h mipmapped:NO];d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;d.storageMode=fat?MTLStorageModeMemoryless:MTLStorageModeShared;if(fat){d.textureType=MTLTextureType2DMultisample;d.sampleCount=4;d.usage=MTLTextureUsageRenderTarget;}return [dev newTextureWithDescriptor:d];}
static id<MTLTexture> picture(NSString *n){
    CGImageSourceRef s=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:[home stringByAppendingFormat:@"/art/%s/%@",sc.dir,n]],NULL);if(!s){NSLog(@"[RED] 赌场缺素材 %@，这处会空着",n);return nil;}CGImageRef m=CGImageSourceCreateImageAtIndex(s,0,NULL);const size_t w=CGImageGetWidth(m),h=CGImageGetHeight(m);id<MTLTexture> t=target((int)w,(int)h,MTLPixelFormatBGRA8Unorm,0);
    uint8_t *px=calloc(w*h,4);CGColorSpaceRef c=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);CGContextRef x=CGBitmapContextCreate(px,w,h,8,w*4,c,kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);CGContextDrawImage(x,CGRectMake(0,0,w,h),m);
    for(size_t i=0;i<w*h;i++){uint8_t *q=px+4*i;if(q[3]&&q[3]<255)for(int k=0;k<3;k++){const int v=q[k]*255/q[3];q[k]=v>255?255:v;}}[t replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:px bytesPerRow:w*4];CGContextRelease(x);CGColorSpaceRelease(c);CGImageRelease(m);CFRelease(s);free(px);return t;
}
static void tableKit(id<MTLDevice> d_,id<MTLCommandQueue> q_,id<MTLLibrary> l){      // 管线和几件立体的东西，全程只造一次
    dev=d_;queue=q_;reelQ=dispatch_queue_create("casino",DISPATCH_QUEUE_CONCURRENT);
    pFloor=pipeOf(l,@"floorV",@"floorF",0);pShade=pipeOf(l,@"shadeV",@"shadeF",1);pLine=pipeOf(l,@"lineV",@"lineF",1);pDie=pipeOf(l,@"dieV",@"dieF",1);pInk=pipeOf(l,@"bodyV",@"inkF",1);pCup=pipeOf(l,@"bodyV",@"cupF",1);pCoin=pipeOf(l,@"bodyV",@"coinF",1);pCard=pipeOf(l,@"cardV",@"cardF",1);pPaper=pipeOf(l,@"leafV",@"paperF",1);pShelf=pipeOf(l,@"shelfV",@"paperF",1);pFade=pipeOf(l,@"paperV",@"veilF",1);
    MTLDepthStencilDescriptor *d=[MTLDepthStencilDescriptor new];d.depthCompareFunction=MTLCompareFunctionAlways;dOff=[dev newDepthStencilStateWithDescriptor:d];d.depthCompareFunction=MTLCompareFunctionLessEqual;d.depthWriteEnabled=YES;dOn=[dev newDepthStencilStateWithDescriptor:d];
    static const float C[][5]={{.50f,0,.99f,.13f,0},{.375f,.94f,.99f,.13f,0},{0,0,0,0,0},{.375f,.94f,.6f,.8f,0},{.355f,.965f,.2f,1,0},{.004f,.965f,0,1,0},{0,0,0,0,0},{.50f,0,0,-1,0},{.462f,0,0,-1,0},{0,0,0,0,0},{.462f,0,-1,-.13f,1},{.345f,.90f,-1,-.13f,1},{0,0,0,0,0},{.345f,.90f,0,-1,1},{.004f,.90f,0,-1,1}};
    static const float G[][5]={{.01f,.11f,0,1,1},{.95f,.11f,0,1,1},{0,0,0,0,0},{.95f,.11f,.5f,.9f,0},{1,.09f,1,.1f,0},{1,-.09f,1,-.1f,0},{.95f,-.11f,.5f,-.9f,0}};
    lathe(C,sizeof C/sizeof*C,72,&bCup,&bCupI,&nCup);{id<MTLBuffer> x,y;lathe(C,5,72,&x,&y,&nCupOut);}lathe(G,sizeof G/sizeof*G,40,&bCoin,&bCoinI,&nCoin);
    {float B[13][5];for(int i=0;i<13;i++){const float t=M_PI*i/12;B[i][0]=fmaxf(.004f,sinf(t));B[i][1]=cosf(t);B[i][2]=sinf(t);B[i][3]=cosf(t);B[i][4]=0;}lathe(B,13,28,&bBead,&bBeadI,&nBead);}

}
// ---------- 遮挡：手和盅还盖着桌上哪一块（片段里抠出来的，一格一张小图），跟着正在放的那一段走 ----------
static NSMutableDictionary<NSString*,NSData*> *hides;static id<MTLTexture> hideNow(void){
    if(!now||!now->take->hide||now->got<0)return nil;NSString *k=@(now->take->name);NSData *d=hides[k];if(!d){size_t n=0;void *p=pack_bytes([home stringByAppendingFormat:@"/art/%s/%@.hide.pack",sc.dir,k].fileSystemRepresentation,&n);d=p?pack_data(p,n):[NSData dataWithContentsOfFile:[home stringByAppendingFormat:@"/art/%s/%@.hide",sc.dir,k]]?:[NSData new];if(!d.length)NSLog(@"[RED] 赌场缺素材 %@，这处会空着",([NSString stringWithFormat:@"art/%s/%@.hide",sc.dir,k]));if(hides.count>=2)[hides removeAllObjects];
        if(sc.rim>0&&d.length){NSMutableData *c=d.mutableCopy;const int one=sc.hw*sc.hh,rim=ceilf((sc.rim-sc.hole[1])/sc.hole[3]*sc.hh);for(size_t f=0;f+one<=c.length;f+=one){uint8_t *q=(uint8_t*)c.mutableBytes+f;int low=0;for(int i=rim*sc.hw;i<one;i++)low|=q[i]>127;if(!low)memset(q,0,one);}d=c;}      // 桌子后沿那条黑线有时被当成手：手早抬走了，还从那一行往上整列遮着，把后排骰子的顶削掉一块
        hides[k]=d;}
    const int one=sc.hw*sc.hh,n=one?(int)(d.length/one):0;if(!n)return nil;const int i=now->got<n?now->got:n-1;static id last;static int at=-1;if(!tHide||(int)tHide.width!=sc.hw||(int)tHide.height!=sc.hh){tHide=target(sc.hw,sc.hh,MTLPixelFormatR8Unorm,0);last=nil;}
    if(last!=d||at!=i){last=d;at=i;[tHide replaceRegion:MTLRegionMake2D(0,0,sc.hw,sc.hh) mipmapLevel:0 withBytes:(const char*)d.bytes+i*one bytesPerRow:sc.hw];}return tHide;
}
static id<MTLTexture> maybe(NSString *n){NSString *p=[home stringByAppendingFormat:@"/art/%s/%@.pack",sc.dir,n.stringByDeletingPathExtension];if([NSFileManager.defaultManager fileExistsAtPath:p])return pack_texture(dev,p.fileSystemRepresentation);return [NSFileManager.defaultManager fileExistsAtPath:[home stringByAppendingFormat:@"/art/%s/%@",sc.dir,n]]?picture(n):nil;}      // 这座城没有就空着
static id<MTLTexture> must(NSString *n){id<MTLTexture> t=maybe(n);if(!t)NSLog(@"[RED] 赌场缺素材 %@，这处会空着",([NSString stringWithFormat:@"art/%s/%@",sc.dir,n]));return t;}      // 该有的：读不到就报红字，别悄悄空着
static void tableForget(void);static void sceneOpen(Scene s){if(!cache)CVMetalTextureCacheCreate(NULL,NULL,dev,NULL,&cache);tableForget();sc=s;nLine=nShelf=0;cardCols=5;chipKind=1;for(int i=0;i<SILVER;i++)silver[i].show=0;memset(seed,0,sizeof seed);now=was=nil;hides=[NSMutableDictionary new];const int city=!s.tall;tBase=city?must(@"table.jpg"):nil;tGem=city?must(@"gem.png"):nil;tNear=nil;tAlt=s.alt[2]>0?must(@"alt.jpg"):nil;altView=0;tCard=s.cards?must(@"cards.png"):nil;gemOn=nearOn=0;}
// ---------- 一帧 ----------
static float cW,cH,cK,cX,cY;                               // 画布；放大几倍；底图露出来的左上角
static void tableSize(float w,float h){cW=w;cH=h;if(sc.tall){cK=w/PW;cX=0;cY=PH-h/cK;if(cY<0)cY*=sc.top/(sc.tall-PH);return;}cK=fmaxf(h/PH,w/PW);cX=(PW-w/cK)/2;cY=PH-h/cK;if(cY>0)cY*=.5f;}      // 接高的底图：两边全露，屏越方上下露得越多
static void sceneShut(void){id<MTLTexture> t[8]={tBase,tGem,tNear,tAlt,tCard,tHide,tVeil,tLeaf?tLeaf->pic:nil};for(int i=0;i<nShelf;i++)shed(&shelf[i].pic,1);tableForget();now=was=nil;for(int i=0;i<12;i++)shelf[i].pic=nil;nShelf=0;hides=nil;tBase=tGem=tNear=tAlt=tCard=tHide=tVeil=tFat=tDeep=nil;shed(t,8);if(cache){CVMetalTextureCacheFlush(cache,0);CFRelease(cache);cache=NULL;}}      // 散场：贴图、片段全放掉
static void (^tableSpent)(id<MTLCommandBuffer>);            // 量显卡耗时用，平时空着
// 一帧分两步：tableReady 算好要画什么，和屏幕上那张一样就说没变，不用画也不用再送；tableShow 照着画
typedef struct{Look k;simd_float4 tag[12];float veil;int shown[8],hideAt,ns,nk,nd,nc,ng,nl,nb;const void *from[8];Body sh[96],kk[CARDS],dd[DICE],cc[1],gg[STACKS*24+SILVER],ln[LINES],sd[SEEDS+1];}Sight;
static Sight sight[2];static int sightAt;static Reel *seeA,*seeB;static id<MTLTexture> seeFloor,seeHide;
static int close_(const Body *a,const Body *b,int n){const float *p=(const float*)a,*q=(const float*)b;for(int i=0;i<n*12;i++)if(fabsf(p[i]-q[i])>1.2e-4f)return 0;return 1;}      // 差不到二十分之一个像素，算没动
static int same(const Sight *a,const Sight *b){
    #define EQ(x,n) (a->n==b->n&&close_(a->x,b->x,a->n))
    return !memcmp(a,b,offsetof(Sight,sh))&&EQ(sh,ns)&&EQ(kk,nk)&&EQ(dd,nd)&&EQ(cc,nc)&&EQ(gg,ng)&&EQ(ln,nl)&&EQ(sd,nb);
}
static void tableForget(void){memset(sight,0,sizeof sight);seeA=seeB=nil;seeFloor=seeHide=nil;}
static int tableReady(double t,int patient){               // 1 和上一张不一样
    reelTo(now,t,patient);if(now&&now->face&&swapAt<0)swapAt=t;if(!now||!now->face)reelTo(was,t,0);const float m=now&&now->face?easeS((t-swapAt)/.12f):0;if(m>=1&&was&&was!=now)was=now;
    Reel *a=was?was:now,*b=now&&now->face?now:a;const simd_float4 R[3]={{sc.roi[0],sc.roi[1],sc.roi[2],sc.roi[3]},{sc.wide[0],sc.wide[1],sc.wide[2],sc.wide[3]},{sc.alt[0],sc.alt[1],sc.alt[2],sc.alt[3]}};id<MTLTexture> floor_=altView&&tAlt?tAlt:tBase;id<MTLTexture> hide=hideNow();const float have=a&&a->face&&b&&b->face;
    Sight *z=&sight[!sightAt];memset(z,0,offsetof(Sight,sh));Body *sh=z->sh,*kk=z->kk,*dd=z->dd,*cc=z->cc,*gg=z->gg;int ns=0,nk=0,nd=0,nc=0,ng=0,nb=0;
    z->k=(Look){{cW,cH,cX,cY},{X0,Y0,F,H},have?R[a->take->wide]:R[0],have?R[b->take->wide]:R[0],{have?(a==b?1:m):0,have,cK,sc.top},{sc.hole[0],sc.hole[1],sc.hole[2],hide?sc.hole[3]:0},{sc.gem[0],sc.gem[1],sc.gem[2],sc.gem[3]},{tGem&&!altView?gemOn:0,tNear?nearOn:0,nearZoom,cardCols}};
    for(int i=0;i<DICE;i++)if(die[i].show>0){const float y=die[i].at.y;sh[ns++]=(Body){{die[i].at.x+.02f,0,die[i].at.z,0},{0,0,0,1},{.135f+y*.12f,1,.42f*die[i].show/(1+y*3),0}};dd[nd++]=(Body){simd_make_float4(die[i].at+simd_make_float3(0,die[i].his?DIE_HIS:DIE_MINE,0),die[i].his?DIE_HIS:DIE_MINE),die[i].q.vector,{die[i].his,die[i].lit,1,0}};}
    for(int i=0;i<CARDS;i++)if(card[i].show>0){const Card *c=card+i;if(c->lit>=0&&cardCols!=3)sh[ns++]=(Body){{c->at.x+.03f+c->at.y*.15f,0,c->at.z-.02f,0},{0,0,0,1},{.37f+c->at.y*.1f,1,.30f*c->show/(1+c->at.y*2.5f),0}};kk[nk++]=(Body){simd_make_float4(c->at,1),c->q.vector,{c->face,c->lit,c->show,c->under}};}
    if(cup.show>0){const float y=cup.at.y;sh[ns++]=(Body){{cup.at.x+.05f,0,cup.at.z+.03f,0},{0,0,0,1},{.55f+y*.2f,0,.40f/(1+y*2),0}};cc[nc++]=(Body){simd_make_float4(cup.at,1),cup.q.vector,{0,0,1,0}};}
    for(int s=0;s<STACKS&&!altView;s++)if(stack[s].n){Stack *p=stack+s;for(int i=0;i<p->n&&i<20&&ng<STACKS*24;i++){const float late=i*.012f,u=p->last>0?easeS((t-p->t0-late)/p->last):1;const simd_float3 a_=spot(p->x,p->y),b_=spot(p->tx,p->ty),w=a_+(b_-a_)*u;const float r=.165f,j=.012f;
            if(!i)sh[ns++]=(Body){{w.x+.02f,0,w.z+.01f,0},{0,0,0,1},{.17f,0,.45f,0}};gg[ng++]=(Body){{w.x+j*sinf(i*2.3f+s),r*.11f+i*r*.225f+stackHop[s]*(.5f+.5f*i/p->n),w.z+j*cosf(i*1.7f+s*2),r},spin(i*1.3f+s,0,1,0).vector,{chipKind,i*3+s,1,0}};}}
    for(int i=0;i<SILVER;i++)if(silver[i].show>0){const float r=SILVER_R;const simd_float3 a=silver[i].at;sh[ns++]=(Body){{a.x+.012f+a.y*.1f,0,a.z,0},{0,0,0,1},{r*1.02f,0,.42f*silver[i].show/(1+a.y*4),0}};gg[ng++]=(Body){{a.x,a.y+r*.11f,a.z,r},spin(silver[i].yaw,0,1,0).vector,{silver[i].his?3:2,silver[i].lit,silver[i].show,0}};}
    for(int i=0;i<=SEEDS;i++)if(seed[i].show>0){const float r=seed[i].big?seed[i].big:.125f;sh[ns++]=(Body){{seed[i].at.x+.02f+seed[i].at.y*.1f,0,seed[i].at.z,0},{0,0,0,1},{r,0,.5f*seed[i].show/(1+seed[i].at.y*4),0}};z->sd[nb++]=(Body){{seed[i].at.x,seed[i].at.y+r,seed[i].at.z,r},spin(i*1.7f,0,1,0).vector,{5+seed[i].tone,i,seed[i].show,0}};}      // 圆珠子：红珠一颗，或者播棋的二十四颗籽
    memcpy(z->ln,line,sizeof(Body)*nLine);z->nl=nLine;z->ns=ns;z->nk=nk;z->nd=nd;z->nc=nc;z->ng=ng;z->nb=nb;z->veil=tVeil?veil:0;
    const void *from[8]={(__bridge void*)a,(__bridge void*)b,(__bridge void*)floor_,(__bridge void*)hide,(__bridge void*)tLeaf,(__bridge void*)tVeil,(__bridge void*)tCard,(__bridge void*)tNear};memcpy(z->from,from,sizeof from);z->shown[0]=a?a->got:0;z->shown[1]=b?b->got:0;z->hideAt=hide?now->got:0;
    if(tLeaf&&tagMove)for(int i=tLeaf->still;i<tLeaf->n&&i<tLeaf->still+12;i++){const int j=i-tLeaf->still;const simd_float2 m=tagMove(tLeaf->who[j]);z->tag[j]=(simd_float4){tLeaf->mid[j].x,tLeaf->mid[j].y,m.x,m.y};}
    if(same(z,&sight[sightAt]))return 0;sightAt=!sightAt;seeA=a;seeB=b;seeFloor=floor_;seeHide=hide;return 1;
}
static void put(id<MTLRenderCommandEncoder> e,const Body *b,int n){if(n*sizeof(Body)<=4096)[e setVertexBytes:b length:sizeof(Body)*n atIndex:1];else [e setVertexBuffer:[dev newBufferWithBytes:b length:sizeof(Body)*n options:0] offset:0 atIndex:1];}
static void tableShow(id<MTLTexture> out,int patient){
    Sight *z=&sight[sightAt];const Look k=z->k;Reel *a=seeA,*b=seeB;id<MTLTexture> hide=seeHide;const int have=k.mix.y>0;
    if(!tFat||tFat.width!=out.width||tFat.height!=out.height){tFat=target((int)out.width,(int)out.height,PIX,1);tDeep=target((int)out.width,(int)out.height,MTLPixelFormatDepth32Float,1);}
    MTLRenderPassDescriptor *d=[MTLRenderPassDescriptor new];d.colorAttachments[0].texture=tFat;d.colorAttachments[0].resolveTexture=out;d.colorAttachments[0].loadAction=MTLLoadActionDontCare;d.colorAttachments[0].storeAction=MTLStoreActionMultisampleResolve;d.depthAttachment.texture=tDeep;d.depthAttachment.loadAction=MTLLoadActionClear;d.depthAttachment.clearDepth=1;d.depthAttachment.storeAction=MTLStoreActionDontCare;
    id<MTLCommandBuffer> cb=[queue commandBuffer];id<MTLRenderCommandEncoder> e=[cb renderCommandEncoderWithDescriptor:d];[e setVertexBytes:&k length:sizeof k atIndex:0];[e setFragmentBytes:&k length:sizeof k atIndex:0];
    [e setDepthStencilState:dOff];[e setRenderPipelineState:pFloor];[e setFragmentTexture:seeFloor atIndex:0];[e setFragmentTexture:have?a->face:tBase atIndex:1];[e setFragmentTexture:have?b->face:tBase atIndex:2];[e setFragmentTexture:have?a->tone:tBase atIndex:7];[e setFragmentTexture:have?b->tone:tBase atIndex:8];[e setFragmentTexture:hide?hide:tBase atIndex:3];[e setFragmentTexture:tCard?tCard:tBase atIndex:6];[e setFragmentTexture:tGem?tGem:tBase atIndex:4];[e setFragmentTexture:tNear?tNear:tBase atIndex:5];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
    if(nShelf){[e setRenderPipelineState:pShelf];for(int i=0;i<nShelf;i++){[e setVertexBytes:&shelf[i].at length:16 atIndex:1];[e setFragmentTexture:shelf[i].pic atIndex:0];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];}}
    if(z->nl){put(e,z->ln,z->nl);[e setRenderPipelineState:pLine];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:z->nl];}
    if(z->ns){put(e,z->sh,z->ns);[e setRenderPipelineState:pShade];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:z->ns];}
    [e setDepthStencilState:dOn];if(z->nk){put(e,z->kk,z->nk);[e setRenderPipelineState:pCard];[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:36 instanceCount:z->nk];}
    if(z->nd){put(e,z->dd,z->nd);[e setRenderPipelineState:pDie];[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:36 instanceCount:z->nd];}
    [e setFrontFacingWinding:MTLWindingCounterClockwise];
    const struct{Body *q;int n;id<MTLBuffer> v,i;int lines,all;float rim;MTLCullMode cull;id<MTLRenderPipelineState> p;}T[3]={{z->cc,z->nc,bCup,bCupI,nCupOut,nCup,.014f,MTLCullModeBack,pCup},{z->gg,z->ng,bCoin,bCoinI,nCoin,nCoin,.05f,MTLCullModeFront,pCoin},{z->sd,z->nb,bBead,bBeadI,nBead,nBead,.07f,MTLCullModeFront,pCoin}};      // 皮盅、钱币、圆珠子：先描一圈边，再画实的
    for(int g=0;g<3;g++){const int n=T[g].n;Body *q=T[g].q;if(!n)continue;[e setVertexBuffer:T[g].v offset:0 atIndex:2];
        for(int i=0;i<n;i++)q[i].more.w=T[g].rim;put(e,q,n);[e setCullMode:T[g].cull];[e setRenderPipelineState:pInk];[e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:T[g].lines indexType:MTLIndexTypeUInt16 indexBuffer:T[g].i indexBufferOffset:0 instanceCount:n];
        for(int i=0;i<n;i++)q[i].more.w=0;put(e,q,n);[e setCullMode:MTLCullModeNone];[e setRenderPipelineState:T[g].p];[e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:T[g].all indexType:MTLIndexTypeUInt16 indexBuffer:T[g].i indexBufferOffset:0 instanceCount:n];}
    [e setDepthStencilState:dOff];if(tLeaf&&tLeaf->n){[e setRenderPipelineState:pPaper];[e setVertexBuffer:tLeaf->at offset:0 atIndex:1];[e setFragmentTexture:tLeaf->pic atIndex:0];const simd_float4 rest={0,0,1,0};
        if(tLeaf->still){[e setVertexBytes:&rest length:16 atIndex:2];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:tLeaf->still];}for(int i=tLeaf->still;i<tLeaf->n;i++){[e setVertexBytes:&z->tag[i-tLeaf->still] length:16 atIndex:2];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:1 baseInstance:i];}}
    if(tVeil&&z->veil>0){[e setRenderPipelineState:pFade];[e setFragmentTexture:tVeil atIndex:0];[e setFragmentBytes:&z->veil length:4 atIndex:1];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];}      // 进场时上一屏还盖着几成
    [e endEncoding];if(tableSpent)[cb addCompletedHandler:tableSpent];if(have){id f[6]={(__bridge id)a->ref,(__bridge id)a->ref2,(__bridge id)b->ref,(__bridge id)b->ref2,a->pix,b->pix};NSArray *hold=[NSArray arrayWithObjects:f count:6];[cb addCompletedHandler:^(id<MTLCommandBuffer> c){(void)c;(void)hold;}];}      // 画布也得留着：只留贴图，解码器会把那一格收回去改写
    [cb commit];if(patient){[cb waitUntilCompleted];gpuSpent+=cb.GPUEndTime-cb.GPUStartTime;gpuFrames++;}
}
static int drawnFrames,allFrames;                           // 录片时顺手记：几帧真的要重画
static void tableDraw(id<MTLTexture> out,double t,int patient){allFrames++;drawnFrames+=tableReady(t,patient);tableShow(out,patient);}
