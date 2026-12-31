// 得到船首像、珍贵物品那一屏，实时画。编进 town.m，排在 rite.inc 后面，管线、绳子、木料、影子都用它的；布在 cloth.h。
#import <ImageIO/ImageIO.h>
#include "gain.h"
#include "cloth.h"
typedef struct { simd_float2 shift; float zoom,wide,glow; } GainBack;
typedef struct { simd_float4 foot,right; simd_float2 glint; float lift; } GainCard;
static struct {
    _Atomic int on,ready,jump;_Atomic uint64_t begun;int kind,steps;simd_float3 perch;Cloth *cloth;__strong id<MTLRenderPipelineState> wood,cast,back,weave,weaveCast,card,cardCast,floor,mote;
    __strong id<MTLBuffer> figV,figI,rows;__strong id<MTLTexture> sky,item,castMap,colour,depth,plain,done[3];__strong AVAudioPlayer *voice;
} gain;
static int gainPipes(void){
    if(gain.floor)return 1;if(!ritePipes())return 0;NSError *e=nil;id<MTLLibrary> l=town_lib("rite",&e);if(!l)return 0;
    id<MTLRenderPipelineState> (^pipe)(NSString*,NSString*,int,int)=^id<MTLRenderPipelineState>(NSString *v,NSString *f,int over,int shadow){
        MTLRenderPipelineDescriptor *d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[l newFunctionWithName:v];if(f)d.fragmentFunction=[l newFunctionWithName:f];d.depthAttachmentPixelFormat=shadow?MTLPixelFormatDepth16Unorm:MTLPixelFormatDepth32Float;
        if(!shadow){d.rasterSampleCount=4;MTLRenderPipelineColorAttachmentDescriptor *c=d.colorAttachments[0];c.pixelFormat=MTLPixelFormatRGBA16Float;if(over){c.blendingEnabled=YES;c.sourceRGBBlendFactor=MTLBlendFactorOne;c.sourceAlphaBlendFactor=MTLBlendFactorOne;c.destinationRGBBlendFactor=over==2?MTLBlendFactorOne:MTLBlendFactorOneMinusSourceAlpha;c.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;}}
        NSError *x=nil;id p=[g_dev newRenderPipelineStateWithDescriptor:d error:&x];if(!p)LOG("[得到] %s",x.localizedDescription.UTF8String);return p;};
    gain.wood=rite.wood;gain.cast=rite.cast;gain.back=pipe(@"ritePaneV",@"gainBackF",0,0);gain.weave=pipe(@"gainClothV",@"gainClothF",0,0);gain.weaveCast=pipe(@"gainClothCastV",nil,0,1);
    gain.card=pipe(@"gainItemV",@"gainItemF",1,0);gain.cardCast=pipe(@"gainItemV",@"gainItemCastF",0,1);gain.mote=pipe(@"ritePuffV",@"ritePuffF",2,0);if(gain.back&&gain.weave&&gain.weaveCast&&gain.card&&gain.cardCast&&gain.mote)gain.floor=pipe(@"gainFloorV",@"gainFloorF",1,0);return gain.floor!=nil;
}
static id<MTLTexture> gainPic(NSURL *at,uint8_t **keep,int *side){      // 一件宝物的图，带缩小档；keep：把像素留下来看轮廓
    CGImageSourceRef s=CGImageSourceCreateWithURL((__bridge CFURLRef)at,NULL);CGImageRef i=s?CGImageSourceCreateImageAtIndex(s,0,NULL):NULL;if(s)CFRelease(s);if(!i)return nil;
    size_t W=CGImageGetWidth(i),H=CGImageGetHeight(i);CGRect at_=CGRectMake(0,0,W,H);if(W!=H){const size_t n=MAX(W,H)*25/24;at_=CGRectMake((n-W)/2.,n*.02,W,H);W=H=n;}      // 旧的物品图裁着边，补成方的：居中，底边留百分之二，和新图一个摆法
    uint8_t *b=calloc(W*H,4);CGColorSpaceRef k=CGColorSpaceCreateDeviceRGB();CGContextRef c=CGBitmapContextCreate(b,W,H,8,W*4,k,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);CGContextDrawImage(c,at_,i);CGContextRelease(c);CGColorSpaceRelease(k);CGImageRelease(i);
    MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:W height:H mipmapped:YES];id<MTLTexture> t=[g_dev newTextureWithDescriptor:d];[t replaceRegion:MTLRegionMake2D(0,0,W,H) mipmapLevel:0 withBytes:b bytesPerRow:W*4];
    id<MTLCommandBuffer> m=[[g_dev newCommandQueue] commandBuffer];id<MTLBlitCommandEncoder> q=[m blitCommandEncoder];[q generateMipmapsForTexture:t];[q endEncoding];[m commit];
    if(keep){*keep=b;*side=(int)W;}else free(b);return t;
}
#define GAIN_HOLD .045f                                             // 上了展架的东西离桌面多高
// 布盖在什么上面：雕像照网格；画照轮廓，中间鼓、边上薄
static const float gainBlock[2][6]={{-.60f,-.34f,-.17f,-.02f,-.17f,.17f},{-.52f,-.17f,-.13f,.02f,0,.13f}};      // 垫雕像的两块方木：小角、大角
static void solidFat(uint8_t *in){                          // 整个胖一圈：角、爪、剑尖比布眼还细，不胖会戳穿
    uint8_t *was=malloc(SOLID*SOLID*SOLID);memcpy(was,in,SOLID*SOLID*SOLID);for(int z=1;z<SOLID-1;z++)for(int y=1;y<SOLID-1;y++)for(int x=1;x<SOLID-1;x++)if(was[solidAt(x,y,z)])for(int d=0;d<27;d++)in[solidAt(x+d%3-1,y+d/3%3-1,z+d/9-1)]=1;free(was);
}
static void gainShape(CarvedWood *w,const uint8_t *px,int side){
    // 自己站不稳的（底下只有一个尖）配一座小展架：木座、铜杆，托在它的重心后面。perch：杆子在图上的横竖位置，z 是要不要
    if(!w){double sx=0,sy=0,n=0;int lo=side,hi=0,a=side,b=0;for(int y=0;y<side;y++)for(int x=0;x<side;x++)if(px[(y*side+x)*4+3]>128){sx+=x;sy+=y;n++;a=MIN(a,x);b=MAX(b,x);if(y>side*.94){lo=MIN(lo,x);hi=MAX(hi,x);}}
        int cx=n?sx/n:side/2,cy=n?sy/n:side/2;for(int d=0;d<side/2;d++){if(px[(cy*side+MIN(side-1,cx+d))*4+3]>128){cx=MIN(side-1,cx+d);break;}if(px[(cy*side+MAX(0,cx-d))*4+3]>128){cx=MAX(0,cx-d);break;}}
        gain.perch=simd_make_float3(cx/(float)side-.5f,.98f-cy/(float)side,hi-lo<(b-a)*.34f);}
    uint8_t *in=calloc(1,SOLID*SOLID*SOLID);
    if(w){for(uint32_t i=0;i+2<w->ni;i+=3){const CarvedSkin *a=w->v+w->i[i],*b=w->v+w->i[i+1],*c=w->v+w->i[i+2];solid_mark(in,simd_make_float3(a->x,a->y,a->z));solid_mark(in,simd_make_float3((a->x+b->x+c->x)/3,(a->y+b->y+c->y)/3,(a->z+b->z+c->z)/3));}
        solidFat(in);
        for(int k=0;k<2;k++){const float *q=gainBlock[k];for(float x=q[0];x<=q[3];x+=.02f)for(float y=q[1];y<=q[4];y+=.02f)for(float z=q[2];z<=q[5];z+=.02f)solid_mark(in,simd_make_float3(x,y,z));}}
    else{enum{N=SOLID/2+2};static float deep[N+2][N+2];memset(deep,0,sizeof deep);                 // 从边往里走了几格，两遍扫出来
        for(int j=1;j<=N;j++)for(int i=1;i<=N;i++){const int x=(i-.5f)/N*side,y=(j-.5f)/N*side;deep[j][i]=px[(y*side+x)*4+3]>90?99:0;}
        for(int j=1;j<=N;j++)for(int i=1;i<=N;i++)deep[j][i]=MIN(deep[j][i],MIN(MIN(deep[j-1][i],deep[j][i-1])+1,MIN(deep[j-1][i-1],deep[j-1][i+1])+1.41f));
        for(int j=N;j;j--)for(int i=N;i;i--)deep[j][i]=MIN(deep[j][i],MIN(MIN(deep[j+1][i],deep[j][i+1])+1,MIN(deep[j+1][i+1],deep[j+1][i-1])+1.41f));
        for(int j=1;j<=N;j++)for(int i=1;i<=N;i++)if(deep[j][i]>0){const float x=.5f-(i-.5f)/N,y=.98f-(j-.5f)/N+(gain.perch.z>0?GAIN_HOLD:0),h=MIN(.20f,.035f+.30f*sqrtf(deep[j][i]/N)*.8f);for(float z=-h;z<=h;z+=.02f)solid_mark(in,simd_make_float3(x,y,z));}for(int k=0;k<3;k++)solidFat(in);}
    solid_done(gain.cloth,in);free(in);
}
static float gainFloor(void){return gain.kind<0?0:-.34f;}
void gain_open(int item,int kind){
    atomic_store(&gain.ready,0);atomic_store(&gain.begun,0);atomic_store(&gain.jump,0);atomic_store(&gain.on,1);
    dispatch_async(riteDesk(),^{@autoreleasepool{
        const char *bad=gainPipes()?NULL:"着色器";uint8_t *px=NULL;int side=0;CarvedWood w={0};gain.steps=0;gain.cloth=calloc(1,sizeof *gain.cloth);int model=kind;if(model>=0&&!bad&&!carved_stand(&w,RITE_MAIN,model,0,(CarvedMount){0,0,0,1}))model=-1;gain.kind=model;      // 还没雕好模型的像，先用它的物品图
        if(!bad&&model>=0){gain.figV=[g_dev newBufferWithBytes:w.v length:w.nv*sizeof *w.v options:MTLResourceStorageModeShared];gain.figI=[g_dev newBufferWithBytes:w.i length:w.ni*4ul options:MTLResourceStorageModeShared];}
        if(!bad&&model<0){char at[1024],real[PATH_MAX];snprintf(at,sizeof at,RITE_MAIN"/ui/logbook/art/real/item/%03d.webp",item);if(!realpath(at,real)||!(gain.item=gainPic([NSURL fileURLWithPath:@(real)],&px,&side)))bad="物品图";}
        if(!bad&&!(gain.sky=riteSky(model<0?"cabin.pack":"shed.pack")))bad="背景";
        if(!bad){gainShape(model<0?NULL:&w,px,side);cloth_hang(gain.cloth,simd_make_float3(model<0?0:.02f,model<0?1.24f:1.10f,0));for(int i=0;i<330;i++)cloth_step(gain.cloth,1/110.f,8,simd_make_float3(0,0,0),gainFloor());cloth_faces(gain.cloth);
            if(!gain.rows){uint32_t *t=malloc((CLOTH-1)*(CLOTH-1)*24ul),n=0;for(int j=0;j<CLOTH-1;j++)for(int i=0;i<CLOTH-1;i++){const uint32_t a=j*CLOTH+i,q[6]={a,a+1,a+CLOTH,a+1,a+CLOTH+1,a+CLOTH};memcpy(t+n,q,24);n+=6;}gain.rows=[g_dev newBufferWithBytes:t length:n*4ul options:MTLResourceStorageModeShared];free(t);}
            gain.voice=[[AVAudioPlayer alloc] initWithContentsOfURL:riteArt("gain.m4a") error:nil];[gain.voice prepareToPlay];}
        carved_free(&w);free(px);if(bad)LOG("[得到] 物品 %d：%s读不出来，这一幕不演",item,bad);atomic_store(&gain.ready,bad?-1:1);
    }});
}
double gain_clock(void){const int r=atomic_load(&gain.ready);const uint64_t b=atomic_load(&gain.begun);return r<0?-2:!r||!b?-1:(now_ns()-b)/1e9;}
void gain_skip(void){const uint64_t want=now_ns()-(uint64_t)((GAIN_NAME+1.1)*1e9);if(atomic_load(&gain.begun)>want){atomic_store(&gain.jump,1);atomic_store(&gain.begun,want);}}
void gain_close(void){
    atomic_store(&gain.on,0);atomic_store(&gain.ready,0);
    dispatch_async(riteDesk(),^{if(atomic_load(&gain.on))return;dispatch_semaphore_wait(riteGate(),DISPATCH_TIME_FOREVER);[gain.voice setVolume:0 fadeDuration:.25];gain.voice=nil;free(gain.cloth);gain.cloth=NULL;gain.figV=gain.figI=nil;gain.sky=gain.item=gain.castMap=gain.colour=gain.depth=gain.plain=nil;gain.done[0]=gain.done[1]=gain.done[2]=nil;dispatch_semaphore_signal(riteGate());});
}
static id<MTLTexture> gainUnder(id<MTLTexture> src,uint64_t ev,uint64_t ticket){
    if(!atomic_load(&gain.on)||atomic_load(&gain.ready)!=1)return src;dispatch_semaphore_wait(riteGate(),DISPATCH_TIME_FOREVER);if(!gain.cloth){dispatch_semaphore_signal(riteGate());return src;}
    static id<MTLCommandQueue> queue;if(!queue)queue=[g_dev newCommandQueue];const int W=(int)src.width,H=(int)src.height,card=gain.kind<0;
    if(!atomic_load(&gain.begun)){atomic_store(&gain.begun,now_ns());dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{riteSound(gain.voice);});}
    if(!gain.castMap)gain.castMap=riteTex(2048,2048,MTLPixelFormatDepth16Unorm,1,0,MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead);
    if(gain.plain.width!=W||gain.plain.height!=H){gain.plain=riteTex(W,H,MTLPixelFormatRGBA16Float,1,1,MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead);gain.colour=riteTex(W,H,MTLPixelFormatRGBA16Float,4,0,MTLTextureUsageRenderTarget);gain.depth=riteTex(W,H,MTLPixelFormatDepth32Float,4,0,MTLTextureUsageRenderTarget);for(int i=0;i<3;i++)gain.done[i]=riteTex(W,H,MTLPixelFormatRGBA8Unorm,1,0,MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite);}
    const float t=(now_ns()-atomic_load(&gain.begun))/1e9;if(atomic_exchange(&gain.jump,0)){[gain.voice setCurrentTime:t];gain.steps=1000000;}
    // 布：按真实时间一步步走，扯开一秒半以后就出画了
    const float gone=GAIN_PULL+1.5f;const int veiled=t<gone&&gain.steps<1000000;id<MTLBuffer> cp=nil,cn=nil;
    if(veiled){const int want=MAX(0,(int)((t-GAIN_PULL)*120));int n=MIN(6,want-gain.steps);for(;n>0;n--){const float s=gain.steps++/120.f,v=5.6f*MIN(1,s/.55f)*MIN(1,s/.55f)+.25f*MIN(1,s*6);cloth_step(gain.cloth,1/120.f,6,simd_normalize(simd_make_float3(-1,.46f-.42f*s,card?-.55f:-.12f))*v/120,gainFloor());}cloth_faces(gain.cloth);
        cp=[g_dev newBufferWithBytes:gain.cloth->p length:sizeof gain.cloth->p options:MTLResourceStorageModeShared];cn=[g_dev newBufferWithBytes:gain.cloth->n length:sizeof gain.cloth->n options:MTLResourceStorageModeShared];}
    const float day=ramp3(t,.35,1.5)*.42f+ramp3(t,GAIN_PULL+.2,GAIN_OPEN)*.58f,burst=t<GAIN_OPEN?ramp3(t,GAIN_PULL+.25,GAIN_OPEN):expf(-(t-GAIN_OPEN)*1.5f),wide=(float)W/H,have=(float)gain.sky.width/gain.sky.height;
    RiteStage s={0};
    // 镜头：正对着，慢慢推近；雕像那边再绕着它转一点
    const float turn=card?0:(27+5*sinf((t-GAIN_OPEN)*.22f))*.0174533f,el=(card?-5.f:-3.f)*.0174533f,tall=(card?1.60f:1.84f)-.10f*ramp3(t,0,3.2)-.05f*ramp3(t,3,14),spot=card?.80f:.875f,tilt=tanf(10*.0174533f),D=tall*.5f/tilt;
    const simd_float3 right=simd_make_float3(-cosf(turn),0,-sinf(turn)),mid=simd_make_float3(card?0:.02f,gainFloor()+(spot-.5f)*tall,0),aim=mid-right*(.158f*wide*tall),eye=aim-D*(simd_make_float3(-sinf(turn)*cosf(el),sinf(el),cosf(turn)*cosf(el)));
    const simd_float3 f=simd_normalize(aim-eye),r=simd_normalize(simd_cross(f,simd_make_float3(0,1,0))),u=simd_cross(r,f);const float fy=1/tilt,fx=fy*H/W,n=D*.12f,z=D*4;
    s.view=riteRows(simd_make_float4(r*fx,-simd_dot(r,eye)*fx),simd_make_float4(u*fy,-simd_dot(u,eye)*fy),simd_make_float4(f*z/(z-n),-(simd_dot(f,eye)+n)*z/(z-n)),simd_make_float4(f,-simd_dot(f,eye)));
    const simd_float3 L=simd_normalize(right*.62f+simd_make_float3(0,.80f,0)-f*.52f),lr=simd_normalize(simd_cross(-L,simd_make_float3(0,1,0))),lu=simd_cross(lr,-L);const float span=1.9f,far=6;
    s.sun=riteRows(simd_make_float4(lr/span,-simd_dot(lr,mid)/span),simd_make_float4(lu/span,-simd_dot(lu,mid)/span),simd_make_float4(-L/(2*far),simd_dot(L,mid)/(2*far)+.5f),simd_make_float4(0,0,0,1));
    s.move=matrix_identity_float4x4;s.eye=simd_make_float4(eye,1);s.light=simd_make_float4(L,0);s.box=simd_make_float4(0,fy,1,2.6f);s.size=simd_make_float2(W,H);s.time=t;s.glint=1.5f-3.0f*ramp3(t<GAIN_OPEN+3?t:fmodf(t-GAIN_OPEN-3,7)+GAIN_OPEN-.6f,GAIN_OPEN-.1,GAIN_OPEN+1.5);      // 揭开时扫一遍，之后每七秒再扫一遍
    s.warm=simd_make_float4(simd_make_float3(2.35f,1.62f,.86f)*(.16f+.94f*day+.35f*burst),0);s.cool=simd_make_float4(simd_make_float3(.40f,.33f,.25f)*(.42f+.58f*day),0);s.low=simd_make_float4(simd_make_float3(.42f,.27f,.14f)*(.35f+.65f*day),0);
    // 垫木、盘在地上的吊索（到船厂吊它上船用的就是这一副）；宝物的小展架
    id<MTLBuffer> kb=[g_dev newBufferWithLength:RITE_KIT*sizeof(CarvedSkin) options:MTLResourceStorageModeShared];RiteKit k={kb.contents,0};const float hold=card&&gain.perch.z>0?GAIN_HOLD:0;
    if(hold>0){const simd_float3 at=right*gain.perch.x-f*-.075f;const uint32_t walnut=0x0d3a2416,brass=0x09a87a3c;const float top=gain.perch.y+hold;
        kitTurn(&k,at,1,(const float[][2]){{0,.150f},{.016f,.156f},{.024f,.140f},{.040f,.132f},{.047f,.120f},{.050f,.0f}},6,.62f,walnut);kitTurn(&k,at,1,(const float[][2]){{.048f,.030f},{.058f,.030f},{.070f,.013f},{.12f,.0085f},{.13f,.014f},{.14f,.0085f}},6,1,brass);kitRope(&k,at+simd_make_float3(0,.13f,0),at+simd_make_float3(0,top,0),.0085f,0,brass);kitRope(&k,at+simd_make_float3(0,top,0),at+simd_make_float3(0,top,0)-f*.075f,.0085f,0,brass);}
    if(!card){const uint32_t oak=0x00725338,old=0x005c4129,hemp=0x03937548;
        for(int i=0;i<2;i++){const float *q=gainBlock[i];kitBox(&k,simd_make_float3((q[0]+q[3])/2,(q[1]+q[4])/2,0),simd_make_float3((q[3]-q[0])/2,(q[4]-q[1])/2-(i?0:.004f),q[5]),i?old:oak);}
        simd_float3 last=simd_make_float3(0,0,0);for(int j=0;j<=96;j++){const float a=j*6.2831853f/17+.4f,q=.165f-.0011f*j+.012f*sinf(j*.9f);const simd_float3 c=simd_make_float3(.40f+q*cosf(a),gainFloor()+.010f+.0006f*j+.006f*sinf(j*.37f),-.34f+q*sinf(a));if(j)kitRope(&k,last,c,.0085f,0,hemp);last=c;}      // 盘在地上的吊索
    }
    // 光里的浮尘；扯布那一下抖起来的灰
    RitePuff puff[120];int np=0;for(int i=0;i<70;i++){const float a=riteRnd(i,1),b=riteRnd(i,2),q=t*(.02f+.03f*riteRnd(i,3))+riteRnd(i,4),y=1.35f-1.7f*(q-floorf(q)),x=(a-.5f)*1.5f+.45f*(y-.3f);const float glow=day*(.35f+.65f*fabsf(sinf(t*.9f+i)))*sinf((q-floorf(q))*3.14159f);
        puff[np++]=(RitePuff){simd_make_float4(right*x+simd_make_float3(0,y,0)-f*((b-.5f)*1.2f),.0035f+.004f*b),simd_make_float4(.95f,.70f,.38f,.55f*glow)};}
    const float a=t-GAIN_PULL-.25f;if(a>0&&a<2.2f&&gain.steps<1000000)for(int i=0;i<50;i++){const float e=6.2831853f*riteRnd(i,11),v=.2f+.8f*riteRnd(i,12);const simd_float3 at=simd_make_float3((riteRnd(i,13)-.5f)*.8f,.15f+.9f*riteRnd(i,14),0)+(right*(cosf(e)*v+.6f)+simd_make_float3(0,.35f*sinf(e)*v+.15f,0))*.32f*(1-expf(-a*2.6f))-f*.25f;
        puff[np++]=(RitePuff){simd_make_float4(at,.03f+.10f*a*(.5f+riteRnd(i,15))),simd_make_float4(.80f,.58f,.32f,.085f*powf(1-a/2.2f,1.4f))};}
    const simd_float4 floor_=simd_make_float4(0,gainFloor()+.001f,0,1.5f),foot=card?simd_make_float4(0,0,.42f,.13f):simd_make_float4(-.31f,0,.34f,.24f);
    const GainBack back={simd_make_float2(0,(spot-.5f)*(wide>have?1-have/wide:0)),1+.012f*t/(1+.05f*t),wide,.30f+.68f*day+.05f*burst};const GainCard pic={simd_make_float4(0,hold,0,.98f),simd_make_float4(right,1),simd_make_float2(-.75f+1.75f*ramp3(t,GAIN_OPEN+.1,GAIN_OPEN+1.5),.9f),MIN(1,.10f+.90f*day+.22f*burst)};
    id<MTLCommandBuffer> cb=[queue commandBuffer];if(ev&&g_ext_ev)[cb encodeWaitForEvent:g_ext_ev value:ev];const int zero=0,side=CLOTH;
    for(int pass=0;pass<2;pass++){
        MTLRenderPassDescriptor *p=[MTLRenderPassDescriptor new];p.depthAttachment.loadAction=MTLLoadActionClear;p.depthAttachment.clearDepth=1;p.depthAttachment.texture=pass?gain.depth:gain.castMap;p.depthAttachment.storeAction=pass?MTLStoreActionDontCare:MTLStoreActionStore;
        if(pass){MTLRenderPassColorAttachmentDescriptor *c=p.colorAttachments[0];c.texture=gain.colour;c.resolveTexture=gain.plain;c.loadAction=MTLLoadActionDontCare;c.storeAction=MTLStoreActionMultisampleResolve;}
        id<MTLRenderCommandEncoder> e=[cb renderCommandEncoderWithDescriptor:p];[e setVertexBytes:&s length:sizeof s atIndex:1];
        if(pass){[e setRenderPipelineState:gain.back];[e setFragmentBytes:&back length:sizeof back atIndex:0];[e setFragmentTexture:gain.sky atIndex:0];[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            [e setFragmentBytes:&s length:sizeof s atIndex:1];[e setFragmentTexture:gain.castMap atIndex:0];[e setDepthStencilState:rite.test];[e setRenderPipelineState:gain.floor];[e setVertexBytes:&floor_ length:16 atIndex:2];[e setFragmentBytes:&floor_ length:16 atIndex:2];[e setFragmentBytes:&foot length:16 atIndex:3];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];}
        [e setDepthStencilState:rite.write];
        [e setRenderPipelineState:pass?gain.wood:gain.cast];[e setVertexBytes:&zero length:4 atIndex:2];[e setVertexBuffer:kb offset:0 atIndex:0];if(k.n)[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:k.n];
        if(!card){[e setVertexBuffer:gain.figV offset:0 atIndex:0];[e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:gain.figI.length/4 indexType:MTLIndexTypeUInt32 indexBuffer:gain.figI indexBufferOffset:0];}
        if(veiled){[e setRenderPipelineState:pass?gain.weave:gain.weaveCast];[e setVertexBuffer:cp offset:0 atIndex:0];[e setVertexBuffer:cn offset:0 atIndex:2];[e setVertexBytes:&side length:4 atIndex:3];[e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:gain.rows.length/4 indexType:MTLIndexTypeUInt32 indexBuffer:gain.rows indexBufferOffset:0];}
        if(card){const int shadow=!pass;if(pass)[e setDepthStencilState:rite.test];[e setRenderPipelineState:pass?gain.card:gain.cardCast];[e setVertexBytes:&pic length:sizeof pic atIndex:2];[e setVertexBytes:&shadow length:4 atIndex:3];[e setFragmentBytes:&pic length:sizeof pic atIndex:2];[e setFragmentTexture:gain.item atIndex:0];if(pass)[e setFragmentTexture:gain.castMap atIndex:1];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];}
        if(pass){[e setDepthStencilState:rite.test];[e setRenderPipelineState:gain.mote];[e setVertexBytes:puff length:np*sizeof *puff atIndex:2];[e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:np];}
        [e endEncoding];
    }
    id<MTLBlitCommandEncoder> m=[cb blitCommandEncoder];[m generateMipmapsForTexture:gain.plain];[m endEncoding];
    id<MTLTexture> o=gain.done[ticket%3];const float last[4]={ramp3(t,0,.6),.55f+.45f*ramp3(t,GAIN_OPEN,GAIN_NAME),0,0};id<MTLComputeCommandEncoder> c=[cb computeCommandEncoder];[c setComputePipelineState:rite.out];[c setTexture:gain.plain atIndex:0];[c setTexture:o atIndex:1];[c setBytes:last length:16 atIndex:0];[c dispatchThreads:MTLSizeMake(W,H,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];[c endEncoding];
    [cb commit];dispatch_semaphore_signal(riteGate());[cb waitUntilCompleted];if(cb.status!=MTLCommandBufferStatusCompleted){LOG("[得到] %s",cb.error.localizedDescription.UTF8String);return src;}
    return o;
}
