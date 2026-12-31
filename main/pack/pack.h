// 素材箱（.pack）唯一的读取入口。格式说明在 交接/素材格式.md，写箱子的是同目录的 box.py。
// 贴图：id<MTLTexture> t=pack_texture(设备,"north.pack")，格式就是显卡用的格式，不解成像素。
// 数据：size_t n;void *p=pack_bytes("x.pack",&n)，用完 pack_drop。
#pragma once
#include <TargetConditionals.h>
#include <compression.h>
#include <dispatch/dispatch.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
enum { PACK_BYTES=0, PACK_R8=1, PACK_RGBA8=2, PACK_ASTC4=3, PACK_ASTC5=4, PACK_ASTC6=5, PACK_ASTC8=6 };
typedef struct { char magic[4]; uint32_t version,format,width,height,parts; uint64_t raw; } PackHead;                     // 32 字节
typedef struct { uint64_t off,at; uint32_t len,raw,tag; uint16_t x,y,w,h; uint32_t row; } PackPart;                       // 40 字节。len==raw 表示这段没压；row 见 pack_read
typedef struct { const uint8_t *file; size_t size; const PackHead *head; const PackPart *part; int slim; } Pack;      // slim：只映着目录，见 pack_slim
static inline void pack_close(Pack *k){if(k->slim)close(k->slim-1);if(k->file)munmap((void*)k->file,k->size);memset(k,0,sizeof *k);}
// 读不出来的先歇 0.2 秒再读，一共三回：移动硬盘睡着、被杀毒占住，多半第二回就好（2026-12-30 内测 某位玩家：海上读一份船身遮光没读出来，当场停机）。每回写一行：哪份、第几回、断在哪一步、系统报的错误号
// 走查 READ_FAIL=名字里的几个字,头几回：装作读不出来。READ_FAIL=ao,1 是头一回，ao,99 是回回
static inline void pack_tell(const char *path,int go,const char *step,int err){if(step)fprintf(stderr,"%s[读盘] 第 %d 回没读出来：%s，断在%s，错误 %d\n",go<3?"":"[RED] ",go,path,step,err);else fprintf(stderr,"[读盘] 第 %d 回读出来了：%s\n",go,path);}
static inline int pack_feign(const char *path){static const char *ask;static _Atomic int left=-1;if(left==-1){const char *e=getenv("READ_FAIL"),*c=e?strrchr(e,','):NULL;ask=e;left=c?atoi(c+1):e?1:0;}if(left<=0||!ask)return 0;const char *c=strrchr(ask,',');char w[64]={0};const size_t n=c?(size_t)(c-ask):strlen(ask);if(n>=sizeof w)return 0;memcpy(w,ask,n);if(!strstr(path,w))return 0;return left-->0;}
#ifdef _WIN32
#ifdef __cplusplus
extern "C"
#endif
int pack_ready(const void *p,size_t n);                    // port/win/pack.cpp：映着的这一段真读得出来吗。盘断了，一碰映着的内存就是当场崩，来不及说话。0 是读得出，不然是系统的错误号
#else
static inline int pack_ready(const void *p,size_t n){(void)p;(void)n;return 0;}
#endif
static inline int pack_open1(Pack *k,const char *path,const char **step,int *err){
    memset(k,0,sizeof *k);if(pack_feign(path)){*step="走查装的";*err=EIO;return 0;}*step="打开";errno=0;int fd=open(path,O_RDONLY);struct stat st;if(fd<0){*err=errno;return 0;}
    void *p=fstat(fd,&st)||(size_t)st.st_size<sizeof(PackHead)?MAP_FAILED:mmap(NULL,st.st_size,PROT_READ,MAP_PRIVATE,fd,0);*err=errno;close(fd);
    if(p==MAP_FAILED){*step="映进内存";return 0;}
    k->file=(const uint8_t*)p;k->size=(size_t)st.st_size;k->head=(const PackHead*)p;k->part=(const PackPart*)(k->head+1);
    if((*err=pack_ready(p,sizeof(PackHead)))||(sizeof(PackHead)+(size_t)k->head->parts*sizeof(PackPart)<=k->size&&(*err=pack_ready(k->part,(size_t)k->head->parts*sizeof(PackPart))))){*step="读箱子头";pack_close(k);return 0;}
    *step="认箱子头";*err=0;
    int ok=!memcmp(k->head->magic,"UW4P",4)&&k->head->version==1&&sizeof(PackHead)+k->head->parts*sizeof(PackPart)<=k->size;
    for(uint32_t i=0;ok&&i<k->head->parts;i++){const PackPart *s=k->part+i;ok=s->off<=k->size&&s->len<=k->size-s->off&&s->at+s->raw<=k->head->raw;}
    if(!ok)pack_close(k);
    return ok;
}
static inline int pack_open(Pack *k,const char *path){
    for(int go=1;;go++){const char *step="";int err=0;if(pack_open1(k,path,&step,&err)){if(go>1)pack_tell(path,go,NULL,0);return 1;}
        if(err==ENOENT)return 0;                           // 本来就没有：可有可无的那几样会来问一声，不等。非有不可的，叫的人自己再试
        pack_tell(path,go,step,err);if(go==3)return 0;usleep(200000);}
}
// 一直开着的大箱子只映着目录，内容读到哪段临时映哪段。iPhone 一个程序能用的地址很紧，整份映着的 romfs.pack 一份就占 483 MB，
// 2026-12-28 有玩家因此要不到新的内存闪退。瘦过的箱子只能用 pack_read，不能 pack_peek。瘦不成就照旧整份映着
static inline void pack_slim(Pack *k,const char *path){
#ifdef __APPLE__
    const size_t top=sizeof(PackHead)+k->head->parts*sizeof(PackPart);const int fd=open(path,O_RDONLY);if(fd<0)return;
    void *p=mmap(NULL,top,PROT_READ,MAP_PRIVATE,fd,0);if(p==MAP_FAILED){close(fd);return;}
    munmap((void*)k->file,k->size);k->file=(const uint8_t*)p;k->size=top;k->head=(const PackHead*)p;k->part=(const PackPart*)(k->head+1);k->slim=fd+1;
#endif
}
// 大块临时内存直接向系统借：malloc 的大块放掉以后系统池子一直留着不还，开一回海就白占一百多 MB。前面垫一页记长度
enum{PACK_LEAD=16384};
static inline void *pack_room(size_t n){char *p=(char*)mmap(NULL,n+PACK_LEAD,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);if(p==MAP_FAILED)return NULL;*(size_t*)p=n+PACK_LEAD;return p+PACK_LEAD;}
static inline void pack_drop(void *q){if(q){char *p=(char*)q-PACK_LEAD;munmap(p,*(size_t*)p);}}
enum { PACK_HALF=1u<<31 };                                  // row 带这一位：表里是 2 字节的数
// 把第 i 段解到 to（要有 part[i].raw 字节）。row 不是 0：内容是 4 字节整数排成的表，一行 row 个，存的是和上一行的差、再按字节位分开放（好压），这里还原。
static inline int pack_read(const Pack *k,uint32_t i,void *to){
    const PackPart *s=k->part+i;
    if(k->slim){
        const uint64_t lo=s->off&~(uint64_t)(getpagesize()-1);const size_t n=(size_t)(s->off-lo)+s->len;void *p=mmap(NULL,n,PROT_READ,MAP_PRIVATE,k->slim-1,(off_t)lo);if(p==MAP_FAILED)return 0;
        Pack w=*k;w.slim=0;w.file=(const uint8_t*)p-lo;const int ok=pack_read(&w,i,to);munmap(p,n);return ok;
    }
    if(pack_ready(k->file+s->off,s->len))return 0;          // 只试马上要读的这一段
    if(s->row&PACK_HALF){
        const uint32_t n=s->raw/2,row=s->row&~PACK_HALF,rows=row?n/row:0;uint8_t *z=(uint8_t*)pack_room(s->raw);
        const int ok=z&&row&&n%row==0&&s->raw%2==0&&(s->len==s->raw?(memcpy(z,k->file+s->off,s->raw),1):compression_decode_buffer(z,s->raw,k->file+s->off,s->len,NULL,COMPRESSION_LZFSE)==s->raw);
        if(ok)for(uint32_t c=0;c<row;c++){
            const uint8_t *b=z+(size_t)2*c*rows,*q=b+rows;uint8_t *o=(uint8_t*)to+(size_t)2*c;uint16_t v=0;      // to 不一定对齐到 2 字节
            for(uint32_t r=0;r<rows;r++,o+=(size_t)2*row){v+=(uint16_t)(b[r]|q[r]<<8);memcpy(o,&v,2);}
        }
        pack_drop(z);return ok;
    }
    if(s->row){
        const uint32_t n=s->raw/4,row=s->row,rows=n/row;uint8_t *z=(uint8_t*)pack_room(s->raw);
        const int ok=z&&n%row==0&&s->raw%4==0&&(s->len==s->raw?(memcpy(z,k->file+s->off,s->raw),1):compression_decode_buffer(z,s->raw,k->file+s->off,s->len,NULL,COMPRESSION_LZFSE)==s->raw);
        if(ok)for(uint32_t c=0;c<row;c++){
            const uint8_t *b=z+(size_t)4*c*rows;uint32_t v=0,*o=(uint32_t*)to+c;
            for(uint32_t r=0;r<rows;r++,o+=row)*o=v+=b[r]|(uint32_t)b[rows+r]<<8|(uint32_t)b[2*(size_t)rows+r]<<16|(uint32_t)b[3*(size_t)rows+r]<<24;
        }
        pack_drop(z);return ok;
    }
    if(s->len==s->raw){memcpy(to,k->file+s->off,s->raw);return 1;}
    return compression_decode_buffer((uint8_t*)to,s->raw,k->file+s->off,s->len,NULL,COMPRESSION_LZFSE)==s->raw;
}
// 某样东西原样存着没压（单独一段）：直接指到文件里，不占内存。箱子要一直开着。
static inline const uint8_t *pack_peek(const Pack *k,uint32_t tag){
    if(k->slim)return NULL;
    for(uint32_t i=0;i<k->head->parts;i++)if(k->part[i].tag==tag)return k->part[i].len==k->part[i].raw&&!k->part[i].row?k->file+k->part[i].off:NULL;
    return NULL;
}
// 一个箱子装几样东西时，取标签是 tag 的那一样（同标签的各段连着放）；没有返回 NULL。用完 pack_drop。
static inline void *pack_take(const Pack *k,uint32_t tag,size_t *n){
    uint32_t a=0;while(a<k->head->parts&&k->part[a].tag!=tag)a++;
    uint32_t b=a;size_t all=0;while(b<k->head->parts&&k->part[b].tag==tag)all+=k->part[b++].raw;
    if(a==b)return NULL;
    uint8_t *out=(uint8_t*)pack_room(all);__block _Atomic int bad=!out;const uint64_t from=k->part[a].at;
    if(out)dispatch_apply(b-a,DISPATCH_APPLY_AUTO,^(size_t i){if(!pack_read(k,a+(uint32_t)i,out+(k->part[a+i].at-from)))bad=1;});
    *n=all;
    if(bad){pack_drop(out);return NULL;}
    return out;
}
static inline void *pack_bytes1(const char *path,size_t *n,int *shut){
    Pack k;*shut=1;if(!pack_open(&k,path))return NULL;
    uint8_t *out=(uint8_t*)pack_room(k.head->raw);__block _Atomic int bad=!out;const Pack *q=&k;
    if(out)dispatch_apply(k.head->parts,DISPATCH_APPLY_AUTO,^(size_t i){if(!pack_read(q,(uint32_t)i,out+q->part[i].at))bad=1;});
    *n=k.head->raw;pack_close(&k);
    if(bad){*shut=0;pack_drop(out);return NULL;}
    return out;
}
static inline void *pack_bytes(const char *path,size_t *n){for(int go=1;;go++){int shut=0;void *p=pack_bytes1(path,n,&shut);if(p||shut){if(p&&go>1)pack_tell(path,go,NULL,0);return p;}pack_tell(path,go,"解开内容",errno);if(go==3)return NULL;usleep(200000);}}      // 箱子打不开的，pack_open 里已经试过三回
#ifdef __OBJC__
#import <Metal/Metal.h>
static inline NSData *pack_data(void *p,size_t n){return p?[[NSData alloc] initWithBytesNoCopy:p length:n deallocator:^(void *q,NSUInteger all){(void)all;pack_drop(q);}]:nil;}      // pack_take、pack_bytes 解出来的一块，交给 NSData 管
// 四个工人各拿一块缓冲反复用，解完一段就交给显卡：除了贴图本身，内存里最多多出四段，返回前全部释放。
// 一张图最长多少像素。模拟器只到 8192，超出的裁掉不要（十来套行人缺几个动作，长甲板缺一头），只求能走通；老手机从 A10 起都是 16384
enum{PACK_MOST=TARGET_OS_SIMULATOR?8192:16384};
// 往贴图里搬一块。模拟器不说清一共几个字节，就把压缩贴图按“每行像素一行”去读，读过头就崩；真机和电脑不用说
static inline void pack_put(id<MTLTexture> t,MTLRegion r,const void *p,size_t row,unsigned b){
#if TARGET_OS_SIMULATOR
    if(r.origin.x+r.size.width>t.width||r.origin.y>=t.height)return;if(r.origin.y+r.size.height>t.height)r.size.height=t.height-r.origin.y;      // 见 PACK_MOST
    [t replaceRegion:r mipmapLevel:0 slice:0 withBytes:p bytesPerRow:row bytesPerImage:row*((r.size.height+(b?b:1)-1)/(b?b:1))];
#else
    (void)b;[t replaceRegion:r mipmapLevel:0 withBytes:p bytesPerRow:row];
#endif
}
static inline id<MTLTexture> pack_texture(id<MTLDevice> dev,const char *path){
    Pack k;if(!pack_open(&k,path))return nil;
    const uint32_t f=k.head->format;
    const unsigned b=f==PACK_ASTC4?4:f==PACK_ASTC5?5:f==PACK_ASTC6?6:f==PACK_ASTC8?8:0;                       // 压缩块边长，0 表示没压
    MTLPixelFormat pf=b==4?MTLPixelFormatASTC_4x4_LDR:b==5?MTLPixelFormatASTC_5x5_LDR:b==6?MTLPixelFormatASTC_6x6_LDR:b==8?MTLPixelFormatASTC_8x8_LDR:f==PACK_RGBA8?MTLPixelFormatRGBA8Unorm:f==PACK_R8?MTLPixelFormatR8Unorm:MTLPixelFormatInvalid;
    if(pf==MTLPixelFormatInvalid){pack_close(&k);return nil;}
    MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:pf width:MIN(k.head->width,PACK_MOST) height:MIN(k.head->height,PACK_MOST) mipmapped:NO];
    d.storageMode=MTLStorageModeShared;d.usage=MTLTextureUsageShaderRead;
    id<MTLTexture> t=[dev newTextureWithDescriptor:d];__block _Atomic int bad=!t;__block _Atomic uint32_t next=0;const Pack *q=&k;
    // 箱子只存有东西的那几块，中间的空档没人写。全 0 不是合法的压缩块，显卡会画成洋红，取图取到边上就漏出来：先整张铺成透明
    if(t&&b){
        const uint32_t w=k.head->width,h=k.head->height,across=(w+b-1)/b,down=(h+b-1)/b,some=down<64?down:64;
        static const uint8_t clear[16]={0xfc,0xfd,0xff,0xff,0xff,0xff,0xff,0xff};
        uint8_t *z=(uint8_t*)pack_room((size_t)across*some*16);if(!z)bad=1;
        else{for(size_t i=0;i<(size_t)across*some;i++)memcpy(z+16*i,clear,16);
            for(uint32_t y=0;y<down;y+=some){const uint32_t top=y*b,tall=(y+some)*b<h?some*b:h-top;pack_put(t,MTLRegionMake2D(0,top,w,tall),z,across*16,b);}
            pack_drop(z);}
    }
    size_t most=0;for(uint32_t i=0;i<k.head->parts;i++)if(k.part[i].raw>most)most=k.part[i].raw;
    const size_t room=(most+16383)&~(size_t)16383;
    if(t&&room)dispatch_apply(4,DISPATCH_APPLY_AUTO,^(size_t worker){
        void *p=mmap(NULL,room,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);     // 不用 malloc：它会把大块留着不还
        if(p==MAP_FAILED){bad=1;return;}
        for(uint32_t i;(i=next++)<q->head->parts;){
            const PackPart *s=q->part+i;
            if(pack_read(q,i,p))pack_put(t,MTLRegionMake2D(s->x,s->y,s->w,s->h),p,b?(s->w+b-1)/b*16:s->w*(f==PACK_RGBA8?4:1),b);
            else bad=1;
        }
        munmap(p,room);
    });
    pack_close(&k);
    return bad?nil:t;
}
// 同一张图，旁边要是有补片 <名>.mend.pack，就把里头那几段盖上去：标签、位置、大小都对得上的才盖，对不上是图重出过、补片没跟着重出（rig/paint/mend.py）
static inline id<MTLTexture> pack_mended(id<MTLDevice> dev,const char *path){
    id<MTLTexture> t=pack_texture(dev,path);const size_t n=strlen(path);char fix[1024];Pack k,m;if(!t||n<5||n+6>sizeof fix)return t;
    memcpy(fix,path,n-5);strcpy(fix+n-5,".mend.pack");if(access(fix,R_OK)||!pack_open(&m,fix))return t;
    if(pack_open(&k,path)){
        const uint32_t f=m.head->format,b=f==PACK_ASTC4?4:f==PACK_ASTC5?5:f==PACK_ASTC6?6:f==PACK_ASTC8?8:0;
        for(uint32_t i=0;i<m.head->parts;i++){
            const PackPart *s=m.part+i;uint32_t j=0;while(j<k.head->parts&&!(k.part[j].tag==s->tag&&!memcmp(&k.part[j].x,&s->x,8)))j++;
            if(!b||f!=k.head->format||j==k.head->parts){fprintf(stderr,"[箱子] RED 补片 %s 第 %u 段和原图对不上，没盖\n",fix,s->tag);continue;}
            void *p=pack_room(s->raw);if(p&&pack_read(&m,i,p))pack_put(t,MTLRegionMake2D(s->x,s->y,s->w,s->h),p,(s->w+b-1)/b*16,b);pack_drop(p);
        }
        pack_close(&k);
    }
    fprintf(stderr,"[箱子] 盖上补片 %s\n",fix);pack_close(&m);return t;
}
// 带逐级小图的贴图（一层或一摞），ASTC 4×4 或没压的 RGBA8，显卡直接用。每段是某一级的某一层整张，标签＝级数<<16|第几层；小图是备料时做好的，压缩过的图显卡没法现做
static inline id<MTLTexture> pack_layers(id<MTLDevice> dev,const char *path){
    Pack k;if(!pack_open(&k,path))return nil;
    const int tight=k.head->format==PACK_ASTC4;if((!tight&&k.head->format!=PACK_RGBA8)||!k.head->parts){pack_close(&k);return nil;}
    uint32_t levels=0,layers=0;for(uint32_t i=0;i<k.head->parts;i++){const uint32_t t=k.part[i].tag;if((t>>16)>=levels)levels=(t>>16)+1;if((t&65535)>=layers)layers=(t&65535)+1;}
    if((uint64_t)levels*layers!=k.head->parts){pack_close(&k);return nil;}
    MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:tight?MTLPixelFormatASTC_4x4_LDR:MTLPixelFormatRGBA8Unorm width:k.head->width height:k.head->height mipmapped:NO];
    d.mipmapLevelCount=levels;if(layers>1){d.textureType=MTLTextureType2DArray;d.arrayLength=layers;}d.storageMode=MTLStorageModeShared;d.usage=MTLTextureUsageShaderRead;
    id<MTLTexture> t=[dev newTextureWithDescriptor:d];__block _Atomic int bad=!t;const Pack *q=&k;
    if(t)dispatch_apply(4,DISPATCH_APPLY_AUTO,^(size_t worker){
        const size_t room=((size_t)((q->head->width+3)&~3u)*((q->head->height+3)&~3u)*(tight?1:4)+16383)&~(size_t)16383;
        void *p=mmap(NULL,room,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);if(p==MAP_FAILED){bad=1;return;}
        for(uint32_t i=(uint32_t)worker;i<q->head->parts;i+=4){
            const PackPart *s=q->part+i;const size_t row=tight?(size_t)(s->w+3)/4*16:(size_t)s->w*4,all=row*(tight?(s->h+3)/4:s->h);
            if(s->raw==all&&all<=room&&pack_read(q,i,p))[t replaceRegion:MTLRegionMake2D(0,0,s->w,s->h) mipmapLevel:s->tag>>16 slice:s->tag&65535 withBytes:p bytesPerRow:row bytesPerImage:all];
            else bad=1;
        }
        munmap(p,room);
    });
    pack_close(&k);return bad?nil:t;
}
// 在处理器这边读参数表的一格（素材格式.md：第 i 项在像素 (i*8, 行*8)，整块同色存原值），与压缩档位无关。
static inline void pack_cell(id<MTLTexture> t,unsigned i,unsigned row,uint8_t v[4]){
    const MTLPixelFormat f=t.pixelFormat;const unsigned b=f==MTLPixelFormatASTC_4x4_LDR?4:f==MTLPixelFormatASTC_5x5_LDR?5:f==MTLPixelFormatASTC_6x6_LDR?6:8;
    uint8_t z[16];[t getBytes:z bytesPerRow:16 fromRegion:MTLRegionMake2D(i*8/b*b,row*8/b*b,b,b) mipmapLevel:0];
    for(int k=0;k<4;k++)v[k]=z[8+2*k];
}
#endif
#ifdef PACK_MOVIE
// ———— 人物动作（素材格式.md 第四节）。引用前先 #define PACK_MOVIE，链接加 -framework VideoToolbox CoreMedia CoreVideo。
// 一个人一个箱子；一段动作 12 格一节，每节三路（颜色、轮廓、表面）各一段 HEVC，节和节互不相干，要哪节解哪节。
#import <VideoToolbox/VideoToolbox.h>
#import "plane.h"
typedef struct { char name[16]; uint16_t frames,gop; int16_t x,y; uint16_t w,h; uint32_t part,sets,soles; } PackMove;           // 40 字节。x y w h 是 1 倍取景框；part 第一节是第几段；sets、soles 是目录段里的位置
typedef struct { Pack k; uint8_t *book; const PackMove *move; uint32_t moves; } PackMovie;                                  // 目录段是第 0 段：段数(4 字节)、空(4 字节)、各段动作、解码参数、鞋底
static inline void pack_movie_close(PackMovie *m){free(m->book);pack_close(&m->k);memset(m,0,sizeof *m);}
static inline int pack_movie_open(PackMovie *m,const char *path){
    memset(m,0,sizeof *m);if(!pack_open(&m->k,path))return 0;
    m->book=(uint8_t*)malloc(m->k.part[0].raw);
    if(!m->book||!pack_read(&m->k,0,m->book)){pack_movie_close(m);return 0;}
    m->moves=*(uint32_t*)m->book;m->move=(const PackMove*)(m->book+8);return 1;
}
static inline int pack_movie_find(const PackMovie *m,const char *name){for(uint32_t i=0;i<m->moves;i++)if(!strncmp(m->move[i].name,name,16))return (int)i;return -1;}
// 目录段 soles 处依次是：各格鞋底起止 (frames+1 个 4 字节)、各格原来的格号 (frames 个 2 字节，补齐到 4)、鞋底点。
static inline const uint16_t *pack_movie_numbers(const PackMovie *m,int move){return (const uint16_t*)(m->book+m->move[move].soles+4*(m->move[move].frames+1));}
// 编排里的格号 → 箱子里的第几格（有的动作只备了用得到的格）；没有这一格返回 -1
static inline int pack_movie_frame(const PackMovie *m,int move,int number){
    const uint16_t *t=pack_movie_numbers(m,move);int lo=0,hi=m->move[move].frames-1;
    while(lo<=hi){const int k=(lo+hi)/2;if(t[k]==number)return k;if(t[k]<number)lo=k+1;else hi=k-1;}
    return -1;
}
// 某一格的鞋底：n 组 (列, 行)，影子从那里长出来
static inline const int16_t *pack_movie_soles(const PackMovie *m,int move,int frame,int *n){
    const int k=m->move[move].frames;const uint32_t *t=(const uint32_t*)(m->book+m->move[move].soles);*n=(int)(t[frame+1]-t[frame]);return (const int16_t*)((const uint8_t*)(t+k+1)+(k+1)/2*4)+2*t[frame];
}
// 解码器用完不拆，留着给下一节：同一段动作往下演、几个人演同一个动作，画幅一样就接着用。新开一个要和系统来回好几趟，
// 群战里光开和拆就占打架时处理器的三成。最多闲放 PACK_IDLE 个（12 个只接得上四分之一，24 个八成，40 个九成），久没人用的先拆；退到后台被系统收走的，解不动就换新的
#include <pthread.h>
#ifndef PACK_IDLE
#define PACK_IDLE 24
#endif
static pthread_mutex_t pack_idle_gate=PTHREAD_MUTEX_INITIALIZER;static VTDecompressionSessionRef pack_idle[PACK_IDLE];static int pack_idle_cut[PACK_IDLE],pack_idle_n;      // 后放回来的排在后头
static inline VTDecompressionSessionRef pack_decoder_take(CMVideoFormatDescriptionRef f,int cut){
    VTDecompressionSessionRef z=NULL;pthread_mutex_lock(&pack_idle_gate);
    for(int i=pack_idle_n-1;i>=0&&!z;i--)if(pack_idle_cut[i]==cut&&VTDecompressionSessionCanAcceptFormatDescription(pack_idle[i],f)){z=pack_idle[i];pack_idle_n--;memmove(pack_idle+i,pack_idle+i+1,(size_t)(pack_idle_n-i)*sizeof *pack_idle);memmove(pack_idle_cut+i,pack_idle_cut+i+1,(size_t)(pack_idle_n-i)*sizeof *pack_idle_cut);}
    pthread_mutex_unlock(&pack_idle_gate);return z;
}
static inline void pack_decoder_drop(VTDecompressionSessionRef z){if(z){VTDecompressionSessionInvalidate(z);CFRelease(z);}}
static inline void pack_decoder_give(VTDecompressionSessionRef z,int cut){
    VTDecompressionSessionRef old=NULL;pthread_mutex_lock(&pack_idle_gate);
    if(pack_idle_n==PACK_IDLE){old=pack_idle[0];pack_idle_n--;memmove(pack_idle,pack_idle+1,(size_t)pack_idle_n*sizeof *pack_idle);memmove(pack_idle_cut,pack_idle_cut+1,(size_t)pack_idle_n*sizeof *pack_idle_cut);}
    pack_idle_cut[pack_idle_n]=cut;pack_idle[pack_idle_n++]=z;pthread_mutex_unlock(&pack_idle_gate);pack_decoder_drop(old);
}
// 打完了，闲着的全拆
static inline void pack_decoder_rest(void){for(;;){pthread_mutex_lock(&pack_idle_gate);VTDecompressionSessionRef z=pack_idle_n?pack_idle[--pack_idle_n]:NULL;pthread_mutex_unlock(&pack_idle_gate);if(!z)return;pack_decoder_drop(z);}}
// 一节里的一路（0 颜色 1 轮廓 2 表面），从头往下喂，停在哪一格都行，下回接着喂；要回头就 at 归零。cut 是 2 就让芯片解的时候顺手缩成一半边长
// 箱子里按解码次序放，一节 12 格是 0 4 2 1 3 8 6 5 7 11 10 9：顺着播，手里连眼前这格最多攥 3 格
typedef struct { const PackMovie *m; int first,cut; uint8_t *raw; uint32_t n,at; CMVideoFormatDescriptionRef f; VTDecompressionSessionRef z; } PackStream;      // first 这一节头一格是箱子里第几格；n 几格；at 喂到第几个
static inline void pack_stream_close(PackStream *s){if(s->z)pack_decoder_give(s->z,s->cut);if(s->f)CFRelease(s->f);free(s->raw);memset(s,0,sizeof *s);}
static inline int pack_stream_open(PackStream *s,const PackMovie *m,int move,int gop,int track,int cut){
    memset(s,0,sizeof *s);const PackMove *v=m->move+move;const uint32_t part=v->part+gop*3+track;if(gop*v->gop>=v->frames)return 0;
    const uint8_t *b=m->book+v->sets;for(int i=0;i<track;i++)b+=4+*(const uint32_t*)b;                                // 每路：总长，然后三条参数（长度 2 字节 + 内容）
    b+=4;const uint8_t *set[3];size_t len[3];for(int i=0;i<3;i++){len[i]=b[0]|b[1]<<8;set[i]=b+2;b+=2+len[i];}
    s->m=m;s->first=gop*v->gop;s->cut=cut;s->raw=(uint8_t*)malloc(m->k.part[part].raw);
    if(!s->raw||!pack_read(&m->k,part,s->raw)||CMVideoFormatDescriptionCreateFromHEVCParameterSets(NULL,3,set,len,4,NULL,&s->f)){pack_stream_close(s);return 0;}
    s->n=*(uint32_t*)s->raw;s->z=pack_decoder_take(s->f,cut);return 1;                                                // 格数；每格：显示次序<<24|字节数；然后各格内容
}
// 喂进去的第 i 个是箱子里第几格
static inline int pack_stream_frame(const PackStream *s,uint32_t i){return s->first+(int)(((uint32_t*)(s->raw+4))[i]>>24);}
// 喂到第 until 个为止，新解出的格子交给 got（可能不按顺序，在别的线程上）。返回前全部解完。
// 解出的图是显卡能直接用的双平面图（8 位、全范围、BT.709），用 plane.h 的 pack_plane 取贴图，不用再拷贝。
static inline int pack_stream_feed(PackStream *s,uint32_t until,void(^got)(int frame,CVPixelBufferRef image)){
    if(!s->raw)return 0;const uint32_t from=s->at;__block _Atomic int bad=0;__block _Atomic uint64_t done=0;
    for(int again=s->z?2:1;again;again--){                    // 手里这个可能已经被系统收走：解不动就换一个新的，从这一节的头再走一遍，交过的不重交
        uint32_t i=s->at;
        if(!s->z){const CMVideoDimensions full=CMVideoFormatDescriptionGetDimensions(s->f);i=0;
            NSDictionary *want=@{(id)kCVPixelBufferWidthKey:@(full.width/s->cut),(id)kCVPixelBufferHeightKey:@(full.height/s->cut),(id)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_420YpCbCr8BiPlanarFullRange),(id)kCVPixelBufferMetalCompatibilityKey:@YES,(id)kCVPixelBufferIOSurfacePropertiesKey:@{}};
            if(VTDecompressionSessionCreate(NULL,s->f,NULL,(__bridge CFDictionaryRef)want,NULL,&s->z))return 0;}
        bad=0;const uint32_t *t=(const uint32_t*)(s->raw+4);const uint8_t *p=s->raw+4+4*s->n;for(uint32_t k=0;k<i;k++)p+=t[k]&0xffffff;
        for(;i<until&&!bad;i++){
            const uint32_t at=i;const int frame=pack_stream_frame(s,i);const size_t size=t[i]&0xffffff;
            CMBlockBufferRef b=NULL;CMSampleBufferRef c=NULL;CMSampleTimingInfo when={kCMTimeInvalid,CMTimeMake(frame,24),kCMTimeInvalid};
            if(CMBlockBufferCreateWithMemoryBlock(NULL,(void*)p,size,kCFAllocatorNull,NULL,0,size,0,&b)||CMSampleBufferCreateReady(NULL,b,s->f,1,1,&when,1,&size,&c)
               ||VTDecompressionSessionDecodeFrameWithOutputHandler(s->z,c,kVTDecodeFrame_EnableAsynchronousDecompression,NULL,^(OSStatus e,VTDecodeInfoFlags g,CVImageBufferRef im,CMTime pts,CMTime d){if(e||!im)bad=1;else if(at>=from&&!(__c11_atomic_fetch_or(&done,1ull<<at,__ATOMIC_RELAXED)>>at&1))got(frame,im);}))bad=1;
            if(c)CFRelease(c);if(b)CFRelease(b);p+=size;
        }
        VTDecompressionSessionWaitForAsynchronousFrames(s->z);if(!bad){s->at=until;return 1;}
        pack_decoder_drop(s->z);s->z=NULL;
    }
    return 0;
}
// 一口气解完一节的一路
static inline int pack_movie_read(const PackMovie *m,int move,int gop,int track,void(^got)(int frame,CVPixelBufferRef image)){
    PackStream s;if(!pack_stream_open(&s,m,move,gop,track,1))return 0;const int ok=pack_stream_feed(&s,s.n,got);pack_stream_close(&s);return ok;
}
#endif
