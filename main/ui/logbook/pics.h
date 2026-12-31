// 原程序的图包：用到哪一张才装哪一张，走过三秒的帧没人用就放掉。
// 原来的做法（c850）：第一次用到包里任何一张，就把整包每一张都建成贴图，按包名记着，到退出都不放。九个剧情插图包大多 50～65 MB 一个，走过的剧情越多占得越多。
// 图装进来只是为了往画布上贴一次，贴完就没用了；再要时重读一张不到 1 MB，一两毫秒。
// 由 bridge.c 包含一次，挂钩在 hooks.h：KEEP(0xc850,packPic,oldPack)
typedef struct{void *vt;int refs;void *blob;int count;void *pic[];}Pack;            // 原程序的包：+8 引用数，+0x18 张数，+0x20 起每张一个指针
typedef struct{char name[40];int at;Pack *real,*face;uint64_t used;}OnePic;   // used：最近一次有人要是第几帧
static OnePic picHeld[256];static int picHeldN;
static Pack *(*oldPack)(void*,const char*,int,int);
// 三秒没人用就放。原程序这一帧排好单子、下一帧才照着去画，所以按它走过的帧数算：它在海上睡下时常常正好停在两帧中间，醒来钟上已过了几分钟，单子还没画
#define PIC_IDLE 180
extern _Atomic uint64_t *const gate_frame;                                          // towns/host/easel.m：原程序走到第几帧
// 内存里的文件，照原程序文件流的样子：第 3 格跳过、第 4 格读，返回走了多少字节。装图时只用这两格
typedef struct{void **vt;const uint8_t *at,*end;}MemFile;
static size_t memSkip(MemFile *f,size_t n){size_t k=MIN(n,(size_t)(f->end-f->at));f->at+=k;return k;}
static size_t memRead(MemFile *f,void *to,size_t pos,size_t n){(void)pos;size_t k=MIN(n,(size_t)(f->end-f->at));memcpy(to,f->at,k);f->at+=k;return k;}
static void memNever(void){LOG("[图包] 装图用到了没有实现的文件操作");abort();}
// 从包里取出第 i 张，拼成只有一张图的包。头 28 字节：标志、版本、总长、偏移表位置、张数、平台、附加数据长；接着每张 4 字节用途；再是偏移表
static uint8_t *onePack(const char *name,int i,size_t *len,int *count){
    struct{void *vt,*file;}s;uint8_t *out=NULL;uint32_t h[7];
    CALL(void,0x185830,void*)(&s);
    if(CALL(int,0x1858c0,void*,const char*,int,int,void*)(&s,CALL(const char*,0x9760,const char*)(name),0,2,NULL)&1){
        #define TAKE(p,n) (VT(size_t,&s,4,void*,void*,size_t,size_t)(&s,p,0,n)==(size_t)(n))
        #define SKIP(n) (VT(size_t,&s,3,void*,size_t)(&s,n),1)
        if(TAKE(h,28)&&(int)h[4]>i&&!h[6]&&h[3]>=28+4*h[4]){                          // 带附加数据的包没见过，交回原来的办法
            uint32_t n=h[4],kind,*to=malloc(4*n);
            SKIP(4*i);TAKE(&kind,4);SKIP(h[3]-28-4*i-4);
            if(TAKE(to,4*n)){
                uint32_t a=to[i],b=i+1<(int)n?to[i+1]:h[2]-h[3],size=b-a;             // 偏移从表头算起
                out=malloc(36+size);h[2]=36+size;h[3]=32;h[4]=1;memcpy(out,h,28);memcpy(out+28,&kind,4);uint32_t first=4;memcpy(out+32,&first,4);
                SKIP(a-4*n);if(!TAKE(out+36,size)){free(out);out=NULL;}
                *len=36+size;*count=(int)n;
            }
            free(to);
        }
        CALL(void,0x185950,void*)(&s);
    }
    CALL(void,0x185860,void*)(&s);return out;
}
static void picFree(OnePic *o){Pack *p=o->real;if(!--p->refs)VT(void,p,4,void*)(p);free(o->face);*o=picHeld[--picHeldN];}
// 字库（界面/字库.py）只存一路透明度：建视图时告诉显卡，颜色一律当 1，透明度取这一路
static void (*viewAs)(void*,int,int,int,int);
static void fontView(void *v,int r,int g,int b,int a){(void)r,(void)g,(void)b,(void)a;viewAs(v,1,1,1,2);}
static Pack *fontPack(void *dev,const char *name,int i,int keep){
    void (**slot)(void*,int,int,int,int)=*AT(void**,0x54b5b0);viewAs=*slot;*slot=fontView;Pack *p=oldPack(dev,name,i,keep);*slot=viewAs;return p;
}
static Pack *packPic(void *dev,const char *name,int i,int keep){
    if(!name||!keep||i<0||strlen(name)>=sizeof picHeld->name)return name&&!strcmp(name,"SC/font.g1t")?fontPack(dev,name,i,keep):oldPack(dev,name,i,keep);   // 字库整包常用，不拆
    const uint64_t now=atomic_load(gate_frame);OnePic *hit=NULL;
    for(int k=picHeldN-1;k>=0;k--)if(now-picHeld[k].used>PIC_IDLE&&(picHeld[k].at!=i||strcmp(picHeld[k].name,name)))picFree(picHeld+k);
    for(int k=0;k<picHeldN&&!hit;k++)if(picHeld[k].at==i&&!strcmp(picHeld[k].name,name))hit=picHeld+k;
    if(!hit){
        size_t len;int n;uint8_t *b=picHeldN<(int)(sizeof picHeld/sizeof*picHeld)?onePack(name,i,&len,&n):NULL;if(!b)return oldPack(dev,name,i,keep);
        static void *vt[16];if(!vt[0]){for(int k=0;k<16;k++)vt[k]=memNever;vt[3]=memSkip;vt[4]=memRead;}
        MemFile f={vt,b,b+len};Pack *p=CALL(Pack*,0x18c040,void*,void*)(dev,&f);free(b);if(!p)return NULL;
        hit=picHeld+picHeldN++;strcpy(hit->name,name);hit->at=i;hit->real=p;
        // 原程序按图号去包里取，还总要碰一下第 0 张：给它一个张数照旧、每一格都指向这一张的壳
        Pack *q=hit->face=calloc(1,sizeof(Pack)+n*sizeof(void*));*q=*p;q->refs=1<<20;q->count=n;for(int k=0;k<n;k++)q->pic[k]=p->pic[0];
    }
    hit->used=now;return hit->face;
}
