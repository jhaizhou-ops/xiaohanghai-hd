// CGImage、ImageIO 的替身：图从哪来、解开、缩放、写回文件。缩放的算法是对着苹果的结果一点点量出来的，和它逐像素最多差舍入
#include "cg_in.h"
#include <list>
#include <immintrin.h>
#include "avif/avif.h"
#pragma clang diagnostic ignored "-Weverything"
static std::atomic<uint64_t> stamps{0};
@implementation CG_Data
-(void)open{if(p||file.empty())return;d=[NSData dataWithContentsOfFile:[NSString stringWithUTF8String:file.c_str()]];p=(const uint8_t*)d.bytes;n=d.length;}
-(void)dealloc{if(drop)drop(info,p,n);}
@end
static CG_Data *wrap(NSData *d){CG_Data *o=[CG_Data new];o->d=d;o->p=(const uint8_t*)d.bytes;o->n=d.length;return o;}
extern "C"{
CGDataProviderRef CGDataProviderCreateWithData(void *info,const void *p,size_t n,CGDataProviderReleaseDataCallback f){CG_Data *o=[CG_Data new];o->p=(const uint8_t*)p;o->n=n;o->info=info;o->drop=f;return GIVE(CGDataProviderRef,o);}
CGDataProviderRef CGDataProviderCreateWithCFData(CFDataRef d){return d?GIVE(CGDataProviderRef,wrap((__bridge NSData*)d)):NULL;}
CGDataProviderRef CGDataProviderCreateWithFilename(const char *f){if(!f||access(f,4))return NULL;CG_Data *o=[CG_Data new];o->file=f;return GIVE(CGDataProviderRef,o);}
CGDataProviderRef CGDataProviderRetain(CGDataProviderRef p){return (CGDataProviderRef)cg_retain(p);}void CGDataProviderRelease(CGDataProviderRef p){cg_release(p);}
CFDataRef CGDataProviderCopyData(CGDataProviderRef p){if(!p)return NULL;CG_Data *o=OBJ(CG_Data,p);[o open];return (CFDataRef)(__bridge_retained void*)(o->d?:[NSData dataWithBytes:o->p length:o->n]);}
}
// ---------- 解图片 ----------
enum{KIND_NONE,KIND_SK,KIND_AVIF,KIND_JPG};
static bool isAvif(NSData *d){const char *b=(const char*)d.bytes;return d.length>12&&!memcmp(b+4,"ftyp",4)&&(!memcmp(b+8,"avif",4)||!memcmp(b+8,"avis",4)||!memcmp(b+8,"mif1",4)||!memcmp(b+8,"miaf",4));}
static sk_codec_t *codec(NSData *d){sk_data_t *k=sk_data_new_with_proc(d.bytes,d.length,NULL,NULL);sk_codec_t *c=sk_codec_new_from_data(k);sk_data_unref(k);return c;}
static bool decodeAvif(NSData *d,Bytes *o,int *w,int *h,bool *alpha,bool premul,bool bgr){avifDecoder *a=avifDecoderCreate();a->maxThreads=4;a->ignoreExif=a->ignoreXMP=AVIF_TRUE;a->strictFlags=AVIF_STRICT_DISABLED;bool ok=avifDecoderSetIOMemory(a,(const uint8_t*)d.bytes,d.length)==AVIF_RESULT_OK&&avifDecoderParse(a)==AVIF_RESULT_OK;
    if(ok){*w=a->image->width;*h=a->image->height;*alpha=a->alphaPresent;if(o&&(ok=avifDecoderNextImage(a)==AVIF_RESULT_OK)){avifRGBImage r;avifRGBImageSetDefaults(&r,a->image);r.depth=8;r.format=bgr?AVIF_RGB_FORMAT_BGRA:AVIF_RGB_FORMAT_RGBA;r.alphaPremultiplied=premul;r.chromaUpsampling=AVIF_CHROMA_UPSAMPLING_BILINEAR;o->resize((size_t)*w**h*4);r.pixels=o->data();r.rowBytes=*w*4;ok=avifImageYUVToRGB(a->image,&r)==AVIF_RESULT_OK;}}
    avifDecoderDestroy(a);return ok;}
static std::shared_ptr<Bytes> decode(CG_Image *m,bool premul,bool bgr){COST(de,"解图片");auto o=std::make_shared<Bytes>();int w=m->w,h=m->h;bool al;
    if(m->kind==KIND_AVIF){if(!decodeAvif(m->zip,o.get(),&w,&h,&al,premul,bgr)||w!=m->w||h!=m->h)o->assign((size_t)m->w*m->h*4,0);return o;}
    o->resize((size_t)w*h*4);sk_codec_t *c=codec(m->zip);if(!c)return o;sk_imageinfo_t i;sk_codec_get_info(c,&i);i.colorspace=NULL;i.colorType=bgr?BGRA_8888_SK_COLORTYPE:RGBA_8888_SK_COLORTYPE;i.alphaType=i.alphaType==OPAQUE_SK_ALPHATYPE?OPAQUE_SK_ALPHATYPE:premul?PREMUL_SK_ALPHATYPE:UNPREMUL_SK_ALPHATYPE;
    const auto r=sk_codec_get_pixels(c,&i,o->data(),(size_t)w*4,NULL);if(r)NSLog(@"[图] 解出来不全 %d",(int)r);sk_codec_destroy(c);return o;}
// ---------- 图 ----------
static CG_Space *spaceOf(bool gray){static CG_Space *rgb=OBJ(CG_Space,CGColorSpaceCreateWithName(kCGColorSpaceSRGB)),*g=OBJ(CG_Space,CGColorSpaceCreateDeviceGray());return gray?g:rgb;}
@implementation CG_Image
-(instancetype)init{stamp=++stamps;return self;}
-(void)dealloc{extern void cg_forget(uint64_t);if(!from)cg_forget(stamp);}
-(CGImageRef)CGImage{return (__bridge CGImageRef)self;}
-(Pix)pix{      // 能直接用的像素：BGRA 或 RGBA 预乘，蒙版是单通道
    if(from){Pix q=[from pix];q.p+=fy*q.row+(size_t)fx*(q.ct==ALPHA_8_SK_COLORTYPE?1:4);q.w=w;q.h=h;return q;}
    std::lock_guard<std::mutex> l(lock);if(zip){if(!own)own=decode(self,true,true);return {own->data(),(size_t)w*4,w,h,BGRA_8888_SK_COLORTYPE};}
    const uint32_t a=info&kCGBitmapAlphaInfoMask,o=info&kCGBitmapByteOrderMask;const bool le=o==kCGBitmapByteOrder32Little;[data open];const uint8_t *p=data->p;if(!p||(!mask&&!bpp)){own=std::make_shared<Bytes>((size_t)w*h*4,0);return {own->data(),(size_t)w*4,w,h};}
    if(mask){if(flip)return {p,row,w,h,ALPHA_8_SK_COLORTYPE};if(!own){own=std::make_shared<Bytes>((size_t)w*h);for(int y=0;y<h;y++)for(int x=0;x<w;x++)(*own)[(size_t)y*w+x]=255-p[y*row+x];}return {own->data(),(size_t)w,w,h,ALPHA_8_SK_COLORTYPE};}
    if(a==kCGImageAlphaPremultipliedFirst&&le)return {p,row,w,h,BGRA_8888_SK_COLORTYPE};if(a==kCGImageAlphaPremultipliedLast&&!le)return {p,row,w,h,RGBA_8888_SK_COLORTYPE};
    if(!own)own=[self bake:p];return {own->data(),(size_t)w*4,w,h,BGRA_8888_SK_COLORTYPE};}
-(std::shared_ptr<Bytes>)bake:(const uint8_t*)p{      // 别的格式转成 BGRA 预乘
    auto o=std::make_shared<Bytes>((size_t)w*h*4);const uint32_t a=info&kCGBitmapAlphaInfoMask;const bool le=(info&kCGBitmapByteOrderMask)==kCGBitmapByteOrder32Little,first=a==kCGImageAlphaPremultipliedFirst||a==kCGImageAlphaFirst||a==kCGImageAlphaNoneSkipFirst,solid=a==kCGImageAlphaNone||a==kCGImageAlphaNoneSkipFirst||a==kCGImageAlphaNoneSkipLast,raw=a==kCGImageAlphaFirst||a==kCGImageAlphaLast;
    // 四个字节里红绿蓝透明各在第几个
    int R=first?1:0,G=R+1,B=R+2,A=first?0:3;if(le)R=3-R,G=3-G,B=3-B,A=3-A;const int step=bpp/8;
    for(int y=0;y<h;y++){const uint8_t *s=p+y*row;uint8_t *d=o->data()+(size_t)y*w*4;for(int x=0;x<w;x++,s+=step,d+=4){if(step==1){const uint8_t v=*s;if(a==kCGImageAlphaOnly)d[0]=d[1]=d[2]=0,d[3]=v;else d[0]=d[1]=d[2]=v,d[3]=255;continue;}
        const int al=solid?255:s[A];int r=s[R],g=s[G],b=s[B];if(raw)r=(r*al+127)/255,g=(g*al+127)/255,b=(b*al+127)/255;d[0]=b;d[1]=g;d[2]=r;d[3]=al;}}
    return o;}
-(CG_Image*)half:(int)k{      // JPEG 按 1/2、1/4、1/8 解：苹果缩得狠时不整张解，照做图才对得上，还快
    std::lock_guard<std::mutex> l(lock);if(half[k])return half[k];sk_codec_t *c=codec(zip);if(!c)return nil;sk_isize_t z={};sk_codec_get_scaled_dimensions(c,1.f/(1<<k),&z);sk_imageinfo_t i;sk_codec_get_info(c,&i);i.colorspace=NULL;i.width=z.w;i.height=z.h;i.colorType=BGRA_8888_SK_COLORTYPE;i.alphaType=OPAQUE_SK_ALPHATYPE;auto o=std::make_shared<Bytes>((size_t)z.w*z.h*4);
    if(z.w!=(w+(1<<k)-1)>>k||sk_codec_get_pixels(c,&i,o->data(),(size_t)z.w*4,NULL)){sk_codec_destroy(c);return nil;}sk_codec_destroy(c);return half[k]=cg_picture(o,z.w,z.h,(size_t)z.w*4,kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little,space,32);}
-(Pix)pix4{      // 一定是 BGRA 预乘
    if(from){Pix q=[from pix4];q.p+=fy*q.row+(size_t)fx*4;q.w=w;q.h=h;return q;}Pix q=[self pix];if(q.ct==BGRA_8888_SK_COLORTYPE)return q;std::lock_guard<std::mutex> l(lock);
    if(!bgra){auto o=std::make_shared<Bytes>((size_t)w*h*4);uint32_t *d=(uint32_t*)o->data();for(int y=0;y<h;y++,d+=w){const uint8_t *s=q.p+y*q.row;if(q.ct==ALPHA_8_SK_COLORTYPE)for(int x=0;x<w;x++)d[x]=s[x]*0x01010101u;else{const uint32_t *v=(const uint32_t*)s;for(int x=0;x<w;x++)d[x]=(v[x]&0xff00ff00)|(v[x]&255)<<16|(v[x]>>16&255);}}bgra=o;}
    return {bgra->data(),(size_t)w*4,w,h,BGRA_8888_SK_COLORTYPE};}
@end
CG_Image *cg_picture(std::shared_ptr<Bytes> b,int w,int h,size_t row,uint32_t info,CG_Space *s,int bpp){CG_Image *m=[CG_Image new];m->w=w;m->h=h;m->row=row;m->info=info;m->space=s;m->bpc=8;m->bpp=bpp;auto *k=new std::shared_ptr<Bytes>(b);CG_Data *d=[CG_Data new];d->p=b->data();d->n=b->size();d->info=k;d->drop=[](void *i,const void*,size_t){delete (std::shared_ptr<Bytes>*)i;};m->data=d;return m;}
static CG_Image *unzip(NSData *d){int w=0,h=0;bool al=false,gray=false;int kind=KIND_NONE;if(isAvif(d)){if(decodeAvif(d,NULL,&w,&h,&al,true,true))kind=KIND_AVIF;}else if(sk_codec_t *c=codec(d)){sk_imageinfo_t i;sk_codec_get_info(c,&i);w=i.width;h=i.height;al=i.alphaType!=OPAQUE_SK_ALPHATYPE;gray=i.colorType==GRAY_8_SK_COLORTYPE;kind=sk_codec_get_encoded_format(c)==JPEG_SK_ENCODED_FORMAT?KIND_JPG:KIND_SK;sk_codec_destroy(c);}
    if(!kind||w<1||h<1)return nil;CG_Image *m=[CG_Image new];m->w=w;m->h=h;m->zip=d;m->kind=kind;m->space=spaceOf(gray);m->bpc=8;m->bpp=gray?8:32;m->row=(size_t)w*(gray?1:4);m->info=gray?kCGImageAlphaNone:al?kCGImageAlphaLast:kCGImageAlphaNoneSkipLast;return m;}
extern "C"{
static CGImageRef make(size_t w,size_t h,size_t bpc,size_t bpp,size_t row,CGColorSpaceRef s,uint32_t info,CGDataProviderRef d,bool mask,const CGFloat *dec){
    if(!w||!h||!d||bpc!=8||(bpp!=8&&bpp!=24&&bpp!=32)||w>1<<20||h>1<<20){NSLog(@"[图] 不认的格式 %zu×%zu %zu 位 %zu",w,h,bpc,bpp);return NULL;}CG_Image *m=[CG_Image new];m->w=(int)w;m->h=(int)h;m->bpc=(int)bpc;m->bpp=(int)bpp;m->row=row?:w*bpp/8;m->space=OBJ(CG_Space,s);m->info=info;m->data=OBJ(CG_Data,d);m->mask=mask;m->flip=mask&&dec&&dec[0]>dec[1];return GIVE(CGImageRef,m);}
CGImageRef CGImageCreate(size_t w,size_t h,size_t bpc,size_t bpp,size_t row,CGColorSpaceRef s,CGBitmapInfo info,CGDataProviderRef d,const CGFloat *dec,bool,CGColorRenderingIntent){return make(w,h,bpc,bpp,row,s,info,d,false,dec);}
CGImageRef CGImageMaskCreate(size_t w,size_t h,size_t bpc,size_t bpp,size_t row,CGDataProviderRef d,const CGFloat *dec,bool){return make(w,h,bpc,bpp,row,NULL,0,d,true,dec);}
CGImageRef CGImageCreateWithImageInRect(CGImageRef m,CGRect r){if(!m)return NULL;CG_Image *s=OBJ(CG_Image,m);r=CGRectIntersection(CGRectIntegral(r),CGRectMake(0,0,s->w,s->h));if(CGRectIsEmpty(r))return NULL;CG_Image *o=[CG_Image new];o->w=(int)r.size.width;o->h=(int)r.size.height;o->from=s->from?:s;o->fx=(int)r.origin.x+s->fx;o->fy=(int)r.origin.y+s->fy;o->bpc=s->bpc;o->bpp=s->bpp;o->row=s->row;o->info=s->info;o->space=s->space;o->mask=s->mask;o->flip=s->flip;return GIVE(CGImageRef,o);}
CGImageRef CGImageCreateCopy(CGImageRef m){return m?CGImageCreateWithImageInRect(m,CGRectMake(0,0,CGImageGetWidth(m),CGImageGetHeight(m))):NULL;}
CGImageRef CGImageCreateCopyWithColorSpace(CGImageRef m,CGColorSpaceRef s){if(!m||!s||OBJ(CG_Image,m)->mask||OBJ(CG_Space,s)->n!=OBJ(CG_Image,m)->space->n)return NULL;CGImageRef o=CGImageCreateCopy(m);OBJ(CG_Image,o)->space=OBJ(CG_Space,s);return o;}      // 通道数不同苹果也回空
CGImageRef CGImageRetain(CGImageRef m){return (CGImageRef)cg_retain(m);}void CGImageRelease(CGImageRef m){cg_release(m);}
#define GET(T,name,e) T name(CGImageRef m){if(!m)return (T)0;CG_Image *o=OBJ(CG_Image,m);return (T)(e);}
GET(size_t,CGImageGetWidth,o->w)GET(size_t,CGImageGetHeight,o->h)GET(size_t,CGImageGetBytesPerRow,o->row)GET(size_t,CGImageGetBitsPerPixel,o->bpp)GET(size_t,CGImageGetBitsPerComponent,o->bpc)GET(CGImageAlphaInfo,CGImageGetAlphaInfo,o->info&kCGBitmapAlphaInfoMask)GET(CGBitmapInfo,CGImageGetBitmapInfo,o->info)GET(bool,CGImageIsMask,o->mask)
CGColorSpaceRef CGImageGetColorSpace(CGImageRef m){return m?(__bridge CGColorSpaceRef)OBJ(CG_Image,m)->space:NULL;}
CGDataProviderRef CGImageGetDataProvider(CGImageRef m){      // 报的格式是什么，字节就得是什么
    if(!m)return NULL;CG_Image *o=OBJ(CG_Image,m);std::lock_guard<std::mutex> l(o->lock);if(o->data)return (__bridge CGDataProviderRef)o->data;CG_Image *s=o->from?:o;
    if(s->zip){auto b=decode(s,false,false);const bool g=s->bpp==8;NSMutableData *d=[NSMutableData dataWithLength:o->row*o->h];uint8_t *q=(uint8_t*)d.mutableBytes;for(int y=0;y<o->h;y++){const uint8_t *p=b->data()+((size_t)(y+o->fy)*s->w+o->fx)*4;if(g)for(int x=0;x<o->w;x++)q[y*o->row+x]=p[x*4];else memcpy(q+y*o->row,p,(size_t)o->w*4);}o->data=wrap(d);}
    else{CG_Data *k=[CG_Data new];k->p=s->data->p+o->fy*s->row+(size_t)o->fx*s->bpp/8;k->n=(size_t)(o->h-1)*s->row+(size_t)o->w*s->bpp/8;k->info=(__bridge_retained void*)s;k->drop=[](void *i,const void*,size_t){cg_release(i);};o->data=k;}
    return (__bridge CGDataProviderRef)o->data;}
const void *cg_image_bgra(CGImageRef m,int *w,int *h,size_t *row){if(!m)return NULL;const Pix q=[OBJ(CG_Image,m) pix4];if(w)*w=q.w;if(h)*h=q.h;if(row)*row=q.row;return q.p;}uint64_t cg_image_stamp(CGImageRef m){return m?OBJ(CG_Image,m)->stamp:0;}
}
// ---------- ImageIO ----------
@interface CG_Source:NSObject{@public NSData *d;}@end @implementation CG_Source @end
@interface CG_Out:NSObject{@public NSString *path,*type;NSMutableData *to;CG_Image *m;double q;}@end @implementation CG_Out @end
extern "C"{
const CFStringRef kCGImageSourceShouldCache=(__bridge CFStringRef)@"kCGImageSourceShouldCache",kCGImageSourceShouldCacheImmediately=(__bridge CFStringRef)@"kCGImageSourceShouldCacheImmediately",kCGImageDestinationLossyCompressionQuality=(__bridge CFStringRef)@"kCGImageDestinationLossyCompressionQuality";
CGImageSourceRef CGImageSourceCreateWithData(CFDataRef d,CFDictionaryRef){if(!d||!((__bridge NSData*)d).length)return NULL;CG_Source *s=[CG_Source new];s->d=(__bridge NSData*)d;return GIVE(CGImageSourceRef,s);}
CGImageSourceRef CGImageSourceCreateWithURL(CFURLRef u,CFDictionaryRef o){NSData *d=u?[NSData dataWithContentsOfFile:((__bridge NSURL*)u).path]:nil;return CGImageSourceCreateWithData((__bridge CFDataRef)d,o);}size_t CGImageSourceGetCount(CGImageSourceRef s){return s!=NULL;}
CGImageRef CGImageSourceCreateImageAtIndex(CGImageSourceRef s,size_t i,CFDictionaryRef o){if(!s||i)return NULL;CG_Image *m=unzip(OBJ(CG_Source,s)->d);if(!m)return NULL;id now=((__bridge NSDictionary*)o)[@"kCGImageSourceShouldCacheImmediately"];if([now boolValue])[m pix];return GIVE(CGImageRef,m);}
CGImageDestinationRef CGImageDestinationCreateWithURL(CFURLRef u,CFStringRef t,size_t,CFDictionaryRef){if(!u)return NULL;CG_Out *o=[CG_Out new];o->path=((__bridge NSURL*)u).path;o->type=(__bridge NSString*)t;o->q=.9;return GIVE(CGImageDestinationRef,o);}
CGImageDestinationRef CGImageDestinationCreateWithData(CFTypeRef d,CFStringRef t,size_t,CFDictionaryRef){CG_Out *o=[CG_Out new];o->to=(__bridge NSMutableData*)d;o->type=(__bridge NSString*)t;o->q=.9;return GIVE(CGImageDestinationRef,o);}
void CGImageDestinationAddImage(CGImageDestinationRef d,CGImageRef m,CFDictionaryRef o){if(!d)return;OBJ(CG_Out,d)->m=OBJ(CG_Image,m);id q=((__bridge NSDictionary*)o)[@"kCGImageDestinationLossyCompressionQuality"];if(q)OBJ(CG_Out,d)->q=[q doubleValue];}
}
static NSMutableData *press(CG_Image *m,bool jpg,double q){const Pix p=[m pix4];const uint32_t a=m->info&kCGBitmapAlphaInfoMask;const bool solid=a==kCGImageAlphaNone||a==kCGImageAlphaNoneSkipFirst||a==kCGImageAlphaNoneSkipLast;
    sk_imageinfo_t i={};i.width=p.w;i.height=p.h;i.colorType=BGRA_8888_SK_COLORTYPE;i.alphaType=solid||jpg?OPAQUE_SK_ALPHATYPE:PREMUL_SK_ALPHATYPE;sk_pixmap_t *x=sk_pixmap_new_with_params(&i,p.p,p.row);auto *w=sk_dynamicmemorywstream_new();bool ok;
    if(jpg){sk_jpegencoder_options_t o={};o.fQuality=(int)lround(q*100);o.fDownsample=q>.9?DOWNSAMPLE_444_SK_JPEGENCODER_DOWNSAMPLE:DOWNSAMPLE_420_SK_JPEGENCODER_DOWNSAMPLE;ok=sk_jpegencoder_encode((sk_wstream_t*)w,x,&o);}else{sk_pngencoder_options_t o={};o.fFilterFlags=ALL_SK_PNGENCODER_FILTER_FLAGS;o.fZLibLevel=6;ok=sk_pngencoder_encode((sk_wstream_t*)w,x,&o);}
    NSMutableData *r=nil;if(ok){const size_t n=sk_wstream_bytes_written((sk_wstream_t*)w);r=[NSMutableData dataWithLength:n];sk_dynamicmemorywstream_copy_to(w,r.mutableBytes);}sk_dynamicmemorywstream_destroy(w);sk_pixmap_destructor(x);return r;}
extern "C" bool CGImageDestinationFinalize(CGImageDestinationRef d){CG_Out *o=d?OBJ(CG_Out,d):nil;if(!o||!o->m)return false;NSMutableData *b=press(o->m,[o->type hasSuffix:@"jpeg"]||[o->type hasSuffix:@"jpg"],o->q);if(!b)return false;if(!o->path){[o->to appendData:b];return true;}return [b writeToFile:o->path atomically:YES];}
@implementation NSBitmapImageRep{CG_Image *m;}
-(instancetype)initWithCGImage:(CGImageRef)i{if(!i)return nil;m=OBJ(CG_Image,i);return self;}-(CGImageRef)CGImage{return (__bridge CGImageRef)m;}-(NSInteger)pixelsWide{return m->w;}-(NSInteger)pixelsHigh{return m->h;}
-(NSData*)representationUsingType:(int)t properties:(NSDictionary*)p{return press(m,t==NSBitmapImageFileTypeJPEG,.9);}
@end
// ---------- 缩放 ----------
// 苹果的“高”：先用 Lanczos2 缩到整数尺寸，两端对齐（不是像素中心对齐），离中心最近的那一格权重直接算一；“中”：按面积平均。先横后竖，中间落一次 8 位。放大一律双线性，分数只分八档
struct Tap{int at,n;const float *w;};
struct Axis{std::vector<float> w;std::vector<Tap> t;
    Axis(int n,int M,bool hi){std::vector<int> num;t.resize(M);for(int d=0;d<M;d++){double v[4096];std::vector<double> big;double *q=v;int lo,up;
        if(hi){const double s=M>1?(double)(n-1)/(M-1):n,c=M>1?d*s:(n-1)/2.;const int a=(int)ceil(c-2*s),b=(int)floor(c+2*s),near=(int)floor(c+.5);lo=std::clamp(a,0,n-1);up=std::clamp(b,0,n-1);if(up-lo>=4096)big.resize(up-lo+1),q=big.data();std::fill(q,q+(up-lo+1),0.);double sum=0;for(int k=a;k<=b;k++){const double x=(k-c)/s,p=M_PI*x,y=k==near||x==0?1:fabs(x)>=2?0:sin(p)/p*sin(p/2)/(p/2);sum+=y;q[std::clamp(k,lo,up)-lo]+=y;}for(int k=0;k<=up-lo;k++)q[k]/=sum;}
        else{const double s=(double)n/M,a=d*s,b=a+s;lo=std::min(n-1,(int)floor(a+1e-9));up=std::max(lo,std::min(n-1,(int)ceil(b-1e-9)-1));if(up-lo>=4096)big.resize(up-lo+1),q=big.data();for(int k=lo;k<=up;k++)q[k-lo]=(std::min<double>(k+1,b)-std::max<double>(k,a))/s;}
        t[d]={lo,up-lo+1,0};for(int k=0;k<=up-lo;k++)w.push_back((float)q[k]);}
        size_t o=0;for(auto &a:t)a.w=w.data()+o,o+=a.n;}};
static void shrink(const Pix &s,uint8_t *o,int M,int H,bool hi){COST(sk,"缩图");      // 整张缩，四通道
    const int n=s.w,h=s.h;std::unique_ptr<Axis> X,Y;if(M!=n)X.reset(new Axis(n,M,hi));if(H!=h)Y.reset(new Axis(h,H,hi));Bytes mid;const uint8_t *q=s.p;size_t qr=s.row;
    if(X){if(Y){mid.resize((size_t)M*4*h);}uint8_t *to=Y?mid.data():o;const __m128 half=_mm_set1_ps(.5f);
        for(int y=0;y<h;y++){const uint8_t *p=s.p+y*s.row;uint32_t *d=(uint32_t*)(to+(size_t)y*M*4);for(int x=0;x<M;x++){const Tap &t=X->t[x];const uint8_t *a=p+(size_t)t.at*4;__m256 v=_mm256_setzero_ps();int k=0;for(;k+1<t.n;k+=2)v=_mm256_fmadd_ps(_mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((const __m128i*)(a+k*4)))),_mm256_set_m128(_mm_set1_ps(t.w[k+1]),_mm_set1_ps(t.w[k])),v);
            __m128 z=_mm_add_ps(_mm256_castps256_ps128(v),_mm256_extractf128_ps(v,1));if(k<t.n){int32_t e;memcpy(&e,a+k*4,4);z=_mm_fmadd_ps(_mm_cvtepi32_ps(_mm_cvtepu8_epi32(_mm_cvtsi32_si128(e))),_mm_set1_ps(t.w[k]),z);}
            const __m128i i=_mm_cvttps_epi32(_mm_max_ps(_mm_add_ps(z,half),_mm_setzero_ps()));d[x]=(uint32_t)_mm_cvtsi128_si32(_mm_packus_epi16(_mm_packus_epi32(i,i),i));}}
        q=to;qr=(size_t)M*4;}
    if(Y){const int c=M*4;std::vector<float> ac(c+8);for(int d=0;d<H;d++){const Tap &t=Y->t[d];std::fill(ac.begin(),ac.end(),.5f);for(int k=0;k<t.n;k++){const uint8_t *r=q+(size_t)(t.at+k)*qr;const __m256 w=_mm256_set1_ps(t.w[k]);int x=0;for(;x+8<=c;x+=8)_mm256_storeu_ps(&ac[x],_mm256_fmadd_ps(_mm256_cvtepi32_ps(_mm256_cvtepu8_epi32(_mm_loadl_epi64((const __m128i*)(r+x)))),w,_mm256_loadu_ps(&ac[x])));for(;x<c;x++)ac[x]+=r[x]*t.w[k];}
        uint8_t *r=o+(size_t)d*c;for(int x=0;x<c;x++)r[x]=(uint8_t)std::clamp(ac[x],0.f,255.f);}}
    for(size_t i=0,e=(size_t)M*H;i<e;i++){uint8_t *p=o+i*4;const uint8_t a=p[3];if(a!=255){p[0]=std::min(p[0],a);p[1]=std::min(p[1],a);p[2]=std::min(p[2],a);}}}
// 缩好的留着：同一张图常常每次重画都缩成同样大小。最多 96 兆，久不用的先走，图没了就一起走
struct Kept{uint64_t id;int x,y,sw,sh,w,h;bool hi;std::shared_ptr<Bytes> b;bool is(const Kept &o)const{return id==o.id&&x==o.x&&y==o.y&&sw==o.sw&&sh==o.sh&&w==o.w&&h==o.h&&hi==o.hi;}};static std::mutex shelfLock;static std::list<Kept> &shelf=*new std::list<Kept>;static size_t shelfSize;
void cg_forget(uint64_t id){std::lock_guard<std::mutex> l(shelfLock);for(auto i=shelf.begin();i!=shelf.end();)if(i->id==id)shelfSize-=i->b->size(),i=shelf.erase(i);else i++;}
static std::shared_ptr<Bytes> shrunk(uint64_t id,int x,int y,const Pix &s,int W,int H,bool hi){Kept k={id,x,y,s.w,s.h,W,H,hi};{std::lock_guard<std::mutex> l(shelfLock);for(auto i=shelf.begin();i!=shelf.end();i++)if(i->is(k)){shelf.splice(shelf.begin(),shelf,i);return i->b;}}
    auto b=std::make_shared<Bytes>((size_t)W*H*4);shrink(s,b->data(),W,H,hi);if(b->size()<24<<20){std::lock_guard<std::mutex> l(shelfLock);k.b=b;shelf.push_front(k);shelfSize+=b->size();while(shelfSize>96u<<20)shelfSize-=shelf.back().b->size(),shelf.pop_back();}return b;}
static const uint8_t STEP[9]={0,1,2,4,8,12,14,15,16};      // 双线性的分数：八档，两头平中间陡
static void place(double u,int n,int &i0,int &i1,int &f){const double k=floor(u);f=STEP[(int)floor((u-k)*8+.5)];i0=std::clamp((int)k,0,n-1);i1=std::clamp((int)k+1,0,n-1);if(i0==i1)f=0;}
bool cg_tile(CG_Image *m,CGAffineTransform t,Box roi,CGInterpolationQuality q,Tile &o){
    const int iw=m->w,ih=m->h;const double dw=hypot(t.a,t.b)*iw,dh=hypot(t.c,t.d)*ih,e=1e-4;if(!(dw>1e-6&&dh>1e-6))return false;if(m->kind==KIND_JPG){const double r=fmin(iw/dw,ih/dh);const int k=r>8?3:r>=4?2:r>2?1:0;CG_Image *z=k?[m half:k]:nil;if(z)return cg_tile(z,CGAffineTransformMake(t.a*iw/z->w,t.b*iw/z->w,t.c*ih/z->h,t.d*ih/z->h,t.tx,t.ty),roi,q,o);}o.hold=m;
    const CGPoint c[4]={{t.tx,t.ty},{t.tx+t.a*iw,t.ty+t.b*iw},{t.tx+t.a*iw+t.c*ih,t.ty+t.b*iw+t.d*ih},{t.tx+t.c*ih,t.ty+t.d*ih}};memcpy(o.quad,c,sizeof c);double x0=c[0].x,x1=x0,y0=c[0].y,y1=y0;for(auto &p:c)x0=fmin(x0,p.x),x1=fmax(x1,p.x),y0=fmin(y0,p.y),y1=fmax(y1,p.y);
    const Box at=Box{toInt(floor(x0+e)),toInt(floor(y0+e)),toInt(ceil(x1-e)),toInt(ceil(y1-e))}&roi;if(at.none())return false;
    o.slant=fabs(t.b)*iw>e||fabs(t.c)*ih>e;const bool whole=!o.slant&&fabs(x0-round(x0))<e&&fabs(y0-round(y0))<e&&fabs(x1-round(x1))<e&&fabs(y1-round(y1))<e,near=q==kCGInterpolationNone,pre=q!=kCGInterpolationNone&&q!=kCGInterpolationLow;o.edge=!whole;
    const int W=pre&&dw<iw-e?std::max(1,(int)ceil(dw-e)):iw,H=pre&&dh<ih-e?std::max(1,(int)ceil(dh-e)):ih;Pix s=[m pix];const bool same=whole&&W==(int)round(dw)&&H==(int)round(dh)&&t.a>0&&t.d>0;
    if(same&&W==iw&&H==ih){o.p=s;const int k=s.ct==ALPHA_8_SK_COLORTYPE?1:4,X=(int)round(x0),Y=(int)round(y0);o.p.p+=(size_t)(at.t-Y)*s.row+(size_t)(at.l-X)*k;o.p.w=at.w();o.p.h=at.h();o.x=at.l;o.y=at.t;return true;}      // 一对一，不用算
    const bool stencil=s.ct==ALPHA_8_SK_COLORTYPE;if(stencil)s=[m pix4];std::shared_ptr<Bytes> b;if(W!=iw||H!=ih){b=shrunk((m->from?:m)->stamp,m->fx,m->fy,s,W,H,q!=kCGInterpolationMedium);s={b->data(),(size_t)W*4,W,H,s.ct};}
    if(same&&!stencil){o.keep=b;o.p=s;const int X=(int)round(x0),Y=(int)round(y0);o.p.p+=(size_t)(at.t-Y)*s.row+(size_t)(at.l-X)*4;o.p.w=at.w();o.p.h=at.h();o.x=at.l;o.y=at.t;return true;}
    COST(sa,"取样");auto out=std::make_shared<Bytes>((size_t)at.w()*at.h()*4);uint32_t *d=(uint32_t*)out->data();const int n=at.w();
    if(!o.slant){std::vector<int> i0(n),i1(n),f(n);const double kx=W/dw*(t.a<0?-1:1),ky=H/dh*(t.d<0?-1:1);bool flat=true;int lo=W,hi=0;
        for(int x=0;x<n;x++){const double u=(at.l+x+.5-t.tx)*kx;if(near)i0[x]=i1[x]=std::clamp((int)floor(u),0,W-1);else place(u-.5,W,i0[x],i1[x],f[x]);flat&=!f[x];lo=std::min({lo,i0[x],i1[x]});hi=std::max({hi,i0[x],i1[x]});}
        std::vector<uint16_t> row((size_t)(hi-lo+1)*4);int was0=-1,was1=-1,wasf=-1;
        for(int y=0;y<at.h();y++,d+=n){int j0,j1,g=0;const double v=(at.t+y+.5-t.ty)*ky;if(near)j0=j1=std::clamp((int)floor(v),0,H-1);else place(v-.5,H,j0,j1,g);if(y&&j0==was0&&j1==was1&&g==wasf){memcpy(d,d-n,(size_t)n*4);continue;}was0=j0;was1=j1;wasf=g;
            const uint32_t *a=(const uint32_t*)(s.p+j0*s.row);if(flat&&!g){for(int x=0;x<n;x++)d[x]=a[i0[x]];continue;}
            const uint8_t *p=s.p+j0*s.row+(size_t)lo*4,*r=s.p+j1*s.row+(size_t)lo*4;const int c4=(hi-lo+1)*4;for(int k=0;k<c4;k++)row[k]=(uint16_t)(p[k]*(16-g)+r[k]*g);
            const __m128i add=_mm_set1_epi32(128);for(int x=0;x<n;x++){const __m128i A=_mm_loadl_epi64((const __m128i*)&row[(size_t)(i0[x]-lo)*4]),B=_mm_loadl_epi64((const __m128i*)&row[(size_t)(i1[x]-lo)*4]);const __m128i z=_mm_srli_epi32(_mm_add_epi32(_mm_madd_epi16(_mm_unpacklo_epi16(A,B),_mm_set1_epi32(f[x]<<16|(16-f[x]))),add),8);d[x]=(uint32_t)_mm_cvtsi128_si32(_mm_packus_epi16(_mm_packs_epi32(z,z),z));}}}
    else{const CGAffineTransform z=CGAffineTransformInvert(t);const double sx=(double)W/iw,sy=(double)H/ih;
        for(int y=0;y<at.h();y++,d+=n)for(int x=0;x<n;x++){const double X=at.l+x+.5,Y=at.t+y+.5,u=(z.a*X+z.c*Y+z.tx)*sx,v=(z.b*X+z.d*Y+z.ty)*sy;if(near){d[x]=((const uint32_t*)(s.p+std::clamp((int)floor(v),0,H-1)*s.row))[std::clamp((int)floor(u),0,W-1)];continue;}if(u<-2||v<-2||u>W+2||v>H+2)continue;
            int i0,i1,j0,j1,f,g;place(u-.5,W,i0,i1,f);place(v-.5,H,j0,j1,g);const uint32_t *a=(const uint32_t*)(s.p+j0*s.row),*b=(const uint32_t*)(s.p+j1*s.row);auto L=[](uint32_t v){return _mm_cvtepu8_epi32(_mm_cvtsi32_si128((int)v));};const __m128i q=_mm_add_epi32(_mm_add_epi32(_mm_mullo_epi32(L(a[i0]),_mm_set1_epi32((16-f)*(16-g))),_mm_mullo_epi32(L(a[i1]),_mm_set1_epi32(f*(16-g)))),_mm_add_epi32(_mm_mullo_epi32(L(b[i0]),_mm_set1_epi32((16-f)*g)),_mm_mullo_epi32(L(b[i1]),_mm_set1_epi32(f*g))));
            const __m128i r=_mm_srli_epi32(_mm_add_epi32(q,_mm_set1_epi32(128)),8);d[x]=(uint32_t)_mm_cvtsi128_si32(_mm_packus_epi16(_mm_packs_epi32(r,r),r));}}
    o.keep=out;o.p={out->data(),(size_t)n*4,n,at.h(),s.ct};o.x=at.l;o.y=at.t;
    if(stencil){auto k=std::make_shared<Bytes>((size_t)n*at.h());for(size_t i=0;i<k->size();i++)(*k)[i]=(*out)[i*4+3];o.keep=k;o.p={k->data(),(size_t)n,n,at.h(),ALPHA_8_SK_COLORTYPE};}
    return true;}
// 影子的虚：高斯，σ 是模糊值的一半，到模糊值为止切断。横竖各一遍，16 位定点
void cg_blur(uint8_t *p,int w,int h,int r,double sigma){if(r<1||w<1||h<1)return;std::vector<uint16_t> k(r+1);double s=0;std::vector<double> d(r+1);for(int i=0;i<=r;i++)s+=(d[i]=exp(-i*i/(2*sigma*sigma)))*(i?2:1);for(int i=0;i<=r;i++)k[i]=(uint16_t)lround(d[i]/s*65535);
    // 中间值放大 128 倍存 16 位：两个相加也不过 65280
    const int W=w+2*r;std::vector<uint16_t> a(W+32),t((size_t)w*h);
    auto mix=[&](uint16_t *o,const uint16_t *x,const uint16_t *y,uint16_t q,int n){const __m256i Q=_mm256_set1_epi16((short)q);int i=0;for(;i+16<=n;i+=16)_mm256_storeu_si256((__m256i*)(o+i),_mm256_add_epi16(_mm256_loadu_si256((const __m256i*)(o+i)),_mm256_mulhi_epu16(_mm256_add_epi16(_mm256_loadu_si256((const __m256i*)(x+i)),_mm256_loadu_si256((const __m256i*)(y+i))),Q)));for(;i<n;i++)o[i]+=(uint16_t)((uint32_t)(uint16_t)(x[i]+y[i])*q>>16);};
    // 大块的里头和外头本来就是平的，不用算：按 32 列一格记“这一格左右 r 以内全是同一个值”，横竖都平的直接填
    const int B=32,nb=(w+B-1)/B;std::vector<int16_t> flat((size_t)nb*h);auto same=[&](const uint8_t *s,int a,int b,uint8_t v){const __m256i V=_mm256_set1_epi8((char)v);for(;a+32<=b;a+=32)if(_mm256_movemask_epi8(_mm256_cmpeq_epi8(_mm256_loadu_si256((const __m256i*)(s+a)),V))!=-1)return false;for(;a<b;a++)if(s[a]!=v)return false;return true;};
    for(int y=0;y<h;y++){const uint8_t *s=p+(size_t)y*w;uint16_t *o=&t[(size_t)y*w];bool ready=false;for(int b=0;b<nb;b++){const int x0=b*B,x1=std::min(w,x0+B);const uint8_t v=s[x0];const bool out=x0<r||x1+r>w;if((!out||v==0)&&same(s,std::max(0,x0-r),std::min(w,x1+r),v)){flat[(size_t)y*nb+b]=v;std::fill(o+x0,o+x1,(uint16_t)(v*128));continue;}
            flat[(size_t)y*nb+b]=-1;if(!ready){for(int x=0;x<w;x++)a[r+x]=(uint16_t)(s[x]*128);ready=true;}for(int x=x0;x<x1;x++)o[x]=(uint16_t)((uint32_t)a[r+x]*k[0]>>16);for(int i=1;i<=r;i++)mix(o+x0,&a[r+x0-i],&a[r+x0+i],k[i],x1-x0);}}
    std::vector<uint16_t> zero(B);uint16_t ac[B];for(int b=0;b<nb;b++){const int x0=b*B,n=std::min(w,x0+B)-x0;auto F=[&](int y){return y<0||y>=h?0:flat[(size_t)y*nb+b];};int run=0,val=-2;for(int y=-r;y<r;y++){const int f=F(y);if(f>=0&&f==val)run++;else run=f>=0,val=f;}
        for(int y=0;y<h;y++){const int f=F(y+r);if(f>=0&&f==val)run++;else run=f>=0,val=f;uint8_t *o=p+(size_t)y*w+x0;if(run>=2*r+1){memset(o,val,n);continue;}const uint16_t *s=&t[(size_t)y*w+x0];for(int x=0;x<n;x++)ac[x]=(uint16_t)((uint32_t)s[x]*k[0]>>16);
            for(int i=1;i<=r;i++){const bool A=y-i>=0&&F(y-i)!=0,C=y+i<h&&F(y+i)!=0;if(A||C)mix(ac,A?&t[(size_t)(y-i)*w+x0]:zero.data(),C?&t[(size_t)(y+i)*w+x0]:zero.data(),k[i],n);}for(int x=0;x<n;x++)o[x]=(uint8_t)std::min(255,(ac[x]+r+64)>>7);}}}
