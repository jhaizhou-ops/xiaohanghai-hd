// 船那边看到的纹章：一张贴图，一份样子。重画放后台，画好了两样一起换。整个程序只留当前这一张。
#import "paint.h"
#import <Metal/Metal.h>
#include <pthread.h>
#include <math.h>
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static CrestLook look={0,{.878f,.812f,.675f},{.604f,.149f,.110f},{.878f,.812f,.675f},1,0,1};static id<MTLTexture> worn;      // 正穿着的
static NSArray<CrestItem*> *next;static void (^sewing)(CGContextRef);static CrestDress dress;static unsigned asked,made;static int working;static id<MTLDevice> device;   // 等着换上的
static dispatch_queue_t back(void){static dispatch_queue_t q;static dispatch_once_t o;dispatch_once(&o,^{q=dispatch_queue_create("crest",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_USER_INITIATED,0));});return q;}
// 画布里是照 sRGB 的数预乘的；船要的是在线性里预乘、再编码。直通的颜色先还原，再换算
static uint8_t (*encoded(void))[256]{                      // [颜色][透明度] → 存进贴图的数
    static uint8_t (*t)[256];static dispatch_once_t o;dispatch_once(&o,^{t=malloc(65536);for(int v=0;v<256;v++){const double c=v/255.,l=c<=.04045?c/12.92:pow((c+.055)/1.055,2.4);for(int a=0;a<256;a++){const double x=l*a/255;t[v][a]=lround(255*(x<=.0031308?x*12.92:1.055*pow(x,1/2.4)-.055));}}});return t;
}
static void toLight(uint8_t *p,int n){uint8_t (*t)[256]=encoded();for(int i=0;i<n*n;i++,p+=4){const int a=p[3];if(a)for(int k=0;k<3;k++)p[k]=t[MIN(255,(p[k]*255+a/2)/a)][a];}}
static float farthest(const uint8_t *p,int n){double m=0;for(int y=0;y<n;y++)for(int x=0;x<n;x++)if(p[(y*n+x)*4+3]>24)m=fmax(m,hypot(x+.5-n/2.,y+.5-n/2.));return m/(n/2.);}
// rough：先凑合一套，小图一律从大图缩，几十毫秒就能挂上；细线在远处会淡一点，精的随后换上
static id<MTLTexture> print(id<MTLDevice> dev,NSArray<CrestItem*> *items,unsigned near_,void (^sew)(CGContextRef),float *reach,int rough){
    MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm_sRGB width:CREST_SIZE height:CREST_SIZE mipmapped:YES];d.usage=MTLTextureUsageShaderRead;id<MTLTexture> t=[dev newTextureWithDescriptor:d];t.label=@"纹章";
    uint8_t last[16*16*4]={0},*rim[2]={0};CrestCloth from={0};NSData *key=crest_key(items);
    for(int k=0,n=CREST_SIZE;n;k++,n/=2){
        if(n>=16){CrestCloth q=crest_cloth(n);if(!crest_made(&q,key)){const BOOL cut=from.c&&crest_halve(&q,&from,rough?nil:items);if(!cut)crest_paint(&q,items,key);if(!rough||!cut)crest_bake(&q,key);}if(from.c)crest_uncloth(&from);from=crest_cloth(n);crest_copy(from.c,q.c);
            for(int g=0;g<2;g++){const unsigned m=near_&(g?CREST_DARK:CREST_PALE);if(!m)continue;if(!k)rim[g]=crest_rim(q.c,m);else if(rim[g])for(int y=0;y<n;y++)for(int x=0;x<n;x++){const uint8_t *s=rim[g]+y*4*n+x*2;rim[g][y*n+x]=(s[0]+s[1]+s[2*n]+s[2*n+1]+2)/4;}}   // 细边只在最大一级上量，往下一级级减半
            uint8_t *p=CGBitmapContextGetData(q.c);if(n==256)*reach=farthest(p,n);for(int g=0;g<2;g++)if(rim[g])crest_under(q.c,rim[g],g);if(sew&&n>=512)sew(q.c);toLight(p,n);[t replaceRegion:MTLRegionMake2D(0,0,n,n) mipmapLevel:k withBytes:p bytesPerRow:n*4];if(n==16)memcpy(last,p,sizeof last);crest_uncloth(&q);}   // 能缩的从大一级缩，有细线的那几级从笔画重画
        else{for(int y=0;y<n;y++)for(int x=0;x<n;x++)for(int c=0;c<4;c++){int s=0;for(int j=0;j<4;j++)s+=last[((y*2+j/2)*n*2+x*2+j%2)*4+c];last[(y*n+x)*4+c]=(s+2)/4;}[t replaceRegion:MTLRegionMake2D(0,0,n,n) mipmapLevel:k withBytes:last bytesPerRow:n*4];}
    }crest_uncloth(&from);free(rim[0]);free(rim[1]);if(!rough)crest_shelve(key);return t;
}
static void colour(float *to,const uint8_t *c){for(int i=0;i<3;i++)to[i]=c[i]/255.f;}
static void work(void){                                    // 锁着进来
    if(working||made==asked||!device)return;working=1;
    dispatch_async(back(),^{@autoreleasepool{for(;;){
        pthread_mutex_lock(&lock);NSArray *items=next;void (^sew)(CGContextRef)=sewing;const CrestDress q=dress;const unsigned n=asked;id<MTLDevice> dev=device;if(made==n){working=0;pthread_mutex_unlock(&lock);return;}pthread_mutex_unlock(&lock);
        CrestLook l={0};l.reach=1;const double began=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)/1e6;colour(l.sail,CREST_BOLT[q.base]);colour(l.flag,CREST_BOLT[q.flag]);colour(l.edge,CREST_DYE[q.edge]);l.hem=q.hem;l.lay=q.lay;const unsigned near_=CREST_NEAR[q.base]|CREST_NEAR[q.flag];
        // 七级没齐的，先挂凑合的一套，再画精的换上：小图照笔画重画，手机上要好几秒（内测 某位玩家），不让玩家干等
        double first=0;for(int fine=!items.count||crest_whole(crest_key(items));fine<2;fine++){
            id<MTLTexture> t=items.count?print(dev,items,near_,sew,&l.reach,!fine):nil;static unsigned issue;const int last=fine||!items.count;
            pthread_mutex_lock(&lock);l.seq=t?++issue:0;look=l;worn=t;if(last)made=n;pthread_mutex_unlock(&lock);const double ms=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)/1e6-began;if(!last)first=ms;
            if(last){if(ms>250||getenv("CREST_FILE"))NSLog(@"[纹章] 印到帆上：%lu 笔，%.0f 毫秒%@",(unsigned long)items.count,ms,first?[NSString stringWithFormat:@"，%.0f 毫秒先挂上",first]:@"");break;}}
    }}});
}
void crest_wear(NSArray<CrestItem*> *items,const CrestDress *q){crest_wear_sewn(items,q,nil);}
void crest_wear_sewn(NSArray<CrestItem*> *items,const CrestDress *q,void (^sew)(CGContextRef)){pthread_mutex_lock(&lock);next=[items copy];sewing=sew;dress=*q;asked++;work();pthread_mutex_unlock(&lock);}
// 样章：红圈里一条蓝鲸。只在 CREST_SAMPLE=1 时穿上，给接船的人看效果，玩家看不到
static void sample(void){
    static int once;if(once++||!getenv("CREST_SAMPLE")||!atoi(getenv("CREST_SAMPLE")))return;
    static const char S[]="{\"v\":1,\"base\":0,\"flag\":0,\"edge\":0,\"hem\":1,\"lay\":0,\"items\":[{\"k\":\"s\",\"b\":1,\"c\":0,\"e\":20261223,\"p\":[";NSMutableString *s=[NSMutableString stringWithUTF8String:S];
    for(int i=0;i<=96;i++){const double a=-1.1+i/96.*M_PI*2.04;[s appendFormat:@"%s[%.1f,%.1f,1]",i?",":"",512+cos(a)*340,512+sin(a)*340];}
    [s appendString:@"]},{\"k\":\"d\",\"n\":\"whale\",\"x\":512,\"y\":500,\"s\":0.62,\"r\":0,\"f\":0,\"c\":4,\"e\":7,\"w\":[]}]}"];
    CrestDress q;NSArray *a=crest_parse([s dataUsingEncoding:NSUTF8StringEncoding],&q);next=a;dress=q;asked++;
}
int crest_settled(void){pthread_mutex_lock(&lock);const int y=made==asked;pthread_mutex_unlock(&lock);return y;}
void crest_look(CrestLook *to){pthread_mutex_lock(&lock);sample();*to=look;pthread_mutex_unlock(&lock);}
id<MTLTexture> crest_texture(id<MTLDevice> dev){pthread_mutex_lock(&lock);sample();if(!device)device=dev;work();id<MTLTexture> t=worn;pthread_mutex_unlock(&lock);return t;}
