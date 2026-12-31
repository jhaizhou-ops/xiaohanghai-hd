// 系统调用里管内存和问情况的那些（线程、锁、事件在 hle_thread.c）。号码、参数、错误值照 switchbrew 的 SVC 页
#include "hle.h"
#include <stdatomic.h>
#include <sys/mman.h>
#ifdef __APPLE__
#include <TargetConditionals.h>
#include <mach/mach.h>
#if TARGET_OS_IPHONE
kern_return_t mach_vm_region(vm_map_read_t,mach_vm_address_t *,mach_vm_size_t *,vm_region_flavor_t,vm_region_info_t,mach_msg_type_number_t *,mach_port_t *);      // 手机的开发包里没有这个头文件
#else
#include <mach/mach_vm.h>
#endif
#endif
#ifdef __x86_64__
#include "run.h"
#endif
enum{BAD_SIZE=0xCA01,BAD_ADDRESS=0xCC01,NO_MEMORY=0xD001,BAD_STATE=0xD401,BAD_PERM=0xD801,BAD_REGION=0xDC01,BAD_HANDLE=0xE401,BAD_KIND=0xF001,NO_HANDLES=0xD201,OVER_POOL=0x10801};
enum{PAGE=0x1000};static const uint64_t MB=1<<20,GB=1<<30,TOP_ADDRESS=1ull<<48;      // 原程序的一页是 4 KB，苹果的是 16 KB，下面处处要分清
typedef struct{uint64_t at,n;}span;                          // 一段地址
static int has(span big,span s){return s.at>=big.at&&s.n<=big.n&&s.at-big.at<=big.n-s.n;}
static int touch(span a,span b){return a.at<b.at+b.n&&b.at<a.at+a.n;}

// ---------- 地址块 ----------
// 从低到高：2 MB 空档｜堆｜栈｜别名。开机整块占下、不许碰，用到哪儿开到哪儿
uint64_t dm_guest_as[2];static span heap,stack,alias_;static uint64_t hostPage;
static uint64_t heapNow,aliasPages,*aliasMap;                // 堆现在多大；别名区映射了几页、哪几页（一页一位）
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;       // 护着下面几张表
static uint64_t down(uint64_t a){return a&~(hostPage-1);}static uint64_t up(uint64_t a){return down(a+hostPage-1);}
static uint8_t *claim(uint64_t n){void *p=mmap(NULL,n,PROT_NONE,MAP_PRIVATE|MAP_ANON|MAP_NORESERVE,-1,0);return p==MAP_FAILED?NULL:p;}
void dm_as_reserve(void){
    const uint64_t gap=2*MB,align=2*MB;uint64_t spare=0,room=0;uint8_t *p=NULL;hostPage=getpagesize();
    heap.n=DM_GAME_MEM_HEAP;stack.n=2*GB;alias_.n=64*GB;
#if TARGET_OS_IPHONE
    alias_.n=DM_GAME_MEM_ALIAS;spare=16*GB;                  // 手机给的地址空间有大有小：多占 16 GB 也占得下，才放 2 GB 的栈区
#endif
    for(;;){
        room=gap+heap.n+stack.n+alias_.n;if((p=claim(room+align+spare)))break;
        if(!spare)die("占不下 %llu MB 地址",(unsigned long long)(room>>20));
        spare=0;stack.n=DM_GAME_MEM_STACK;
    }
    uint8_t *base=(uint8_t *)(((uint64_t)p+align-1)&~(align-1));      // 起点对齐到 2 MB，堆里各东西的相对位置每回一样
    if(base>p)munmap(p,base-p);
    munmap(base+room,p+align+spare-base);
    heap.at=(uint64_t)base+gap;stack.at=heap.at+heap.n;alias_.at=stack.at+stack.n;
    if(!(aliasMap=calloc(alias_.n/PAGE/64,8)))die("别名区的页表开不出来");
    dm_guest_as[0]=(uint64_t)base;dm_guest_as[1]=room;
    LOG("地址块 %p：堆 %#llx＋%llu MB，栈 %#llx＋%llu MB，别名 %#llx＋%llu MB",(void *)base,(unsigned long long)heap.at,(unsigned long long)(heap.n>>20),(unsigned long long)stack.at,(unsigned long long)(stack.n>>20),(unsigned long long)alias_.at,(unsigned long long)(alias_.n>>20));
}
int dm_guest_as_contains(uintptr_t a){return a-dm_guest_as[0]<dm_guest_as[1];}
// 每分钟记一行：占了多少内存，地址还空着多少、最大一块多大。iPhone 上内存够、地址也会先用完，要不到就闪退（2026-12-28 某位玩家）。在后台线程上叫，要几毫秒
void dm_room_tell(void){
#ifdef __APPLE__
    task_vm_info_data_t i={0};mach_msg_type_number_t c=TASK_VM_INFO_COUNT;if(task_info(mach_task_self(),TASK_VM_INFO,(task_info_t)&i,&c))return;
    uint64_t last=i.min_address,all=0,big=0;const uint64_t top=i.max_address;int n=0;
    for(mach_vm_address_t a=last;;a=last){
        mach_vm_size_t z=0;vm_region_basic_info_data_64_t b;mach_msg_type_number_t m=VM_REGION_BASIC_INFO_COUNT_64;mach_port_t o;
        const int end=mach_vm_region(mach_task_self(),&a,&z,VM_REGION_BASIC_INFO_64,(vm_region_info_t)&b,&m,&o)||a>=top;const uint64_t to=end?top:a;
        if(to>last){all+=to-last;if(to-last>big)big=to-last;}
        if(end)break;last=a+z;n++;
    }
    LOG("[mem] 占用 %llu MB，地址空着 %llu MB，最大一块 %llu MB，顶 %#llx，%d 段",(unsigned long long)(i.phys_footprint>>20),(unsigned long long)(all>>20),(unsigned long long)(big>>20),(unsigned long long)top,n);
#endif
}
static void open_pages(uint64_t lo,uint64_t hi){if(lo<hi&&mprotect((void *)lo,hi-lo,PROT_READ|PROT_WRITE))die("开不出 %#llx 起 %llu KB：%s",(unsigned long long)lo,(unsigned long long)((hi-lo)>>10),strerror(errno));}
static void give_back(uint64_t lo,uint64_t hi){if(lo<hi&&mmap((void *)lo,hi-lo,PROT_NONE,MAP_PRIVATE|MAP_ANON|MAP_NORESERVE|MAP_FIXED,-1,0)==MAP_FAILED)die("退不掉 %#llx 起 %llu KB：%s",(unsigned long long)lo,(unsigned long long)((hi-lo)>>10),strerror(errno));}      // 换成一段没碰过的：内存还给系统，再开出来是零

// ---------- 谁借着、谁占着 ----------
typedef struct{span to;uint64_t from;}loan;static loan loans[256];static int nLoans;      // MapMemory：堆里一段搬到栈区当线程栈，原处在还之前谁也不许动
static struct pool{span s;int times;}*pools;static int nPools,roomPools;      // 装着显卡内存池的
static int lent(span s){for(int i=0;i<nLoans;i++)if(touch(s,(span){loans[i].from,loans[i].to.n}))return 1;return 0;}
static int pooled(span s){for(int i=0;i<nPools;i++)if(touch(s,pools[i].s))return 1;return 0;}
static int stacked(span s){for(int i=0;i<nLoans;i++)if(touch(s,loans[i].to))return 1;return 0;}
void dm_device_share(const void *p,uint64_t size,int share){
    pthread_mutex_lock(&lock);int i=0;while(i<nPools&&(pools[i].s.at!=(uint64_t)p||pools[i].s.n!=size))i++;
    if(i<nPools){if(!(pools[i].times+=share?1:-1))pools[i]=pools[--nPools];}
    else if(!share)die("注销一段没登记过的显卡内存 %p",p);
    else{
        if(nPools==roomPools&&!(pools=realloc(pools,(roomPools=roomPools?roomPools*2:64)*sizeof *pools)))die("显卡内存登记表开不出来");
        pools[nPools++]=(struct pool){{(uint64_t)p,size},1};
    }
    pthread_mutex_unlock(&lock);
}

// ---------- 别名区的页表 ----------
static int mapped(uint64_t p){return aliasMap[p/64]>>p%64&1;}
static uint64_t next(uint64_t p,int want){                   // 从第 p 页往上，头一页“映没映射”是 want 的；没有就到顶。整格一样的一步跨过去
    const uint64_t end=alias_.n/PAGE,same=want?0:~0ull;while(p<end&&mapped(p)!=want)p+=!(p%64)&&aliasMap[p/64]==same?64:1;return p<end?p:end;
}
static uint64_t back(uint64_t p,int want){                   // 往下同理，返回那一页的上沿；没有就是 0
    const uint64_t same=want?0:~0ull;while(p&&mapped(p-1)!=want)p-=!(p%64)&&aliasMap[p/64-1]==same?64:1;return p;
}
static uint64_t used(void){return heapNow+DM_GAME_MEM_USED+aliasPages*PAGE;}
static int vacant(uint64_t h,uint64_t big){for(uint64_t p=h;p<h+big;p++)if(mapped(p))return 0;return 1;}      // 这一个大页里一个小页都没有
static uint32_t alias_check(span s){return s.at%PAGE?BAD_ADDRESS:!s.n||s.n%PAGE?BAD_SIZE:has(alias_,s)?0:BAD_REGION;}
static uint32_t alias_map(span s){
    const uint32_t bad=alias_check(s);if(bad)return bad;
    const uint64_t a=(s.at-alias_.at)/PAGE,b=a+s.n/PAGE,big=hostPage/PAGE;uint64_t fresh=0;for(uint64_t p=a;p<b;p++)fresh+=!mapped(p);
    if(used()+fresh*PAGE>DM_GAME_APP_POOL)return OVER_POOL;
    for(uint64_t h=a/big*big;h<b;h+=big)if(vacant(h,big))open_pages(alias_.at+h*PAGE,alias_.at+(h+big)*PAGE);      // 一个大页里头一回有小页；已经开着的不碰，画图那边可能锁着它
    for(uint64_t p=a;p<b;p++)aliasMap[p/64]|=1ull<<p%64;
    aliasPages+=fresh;return 0;
}
static uint32_t alias_unmap(span s){
    const uint32_t bad=alias_check(s);if(bad)return bad;if(lent(s)||pooled(s))return BAD_STATE;
    const uint64_t a=(s.at-alias_.at)/PAGE,b=a+s.n/PAGE,big=hostPage/PAGE;
    for(uint64_t h=a/big*big;h<b;h+=big){
        const uint64_t lo=h>a?h:a,hi=h+big<b?h+big:b;uint64_t gone=0;for(uint64_t p=lo;p<hi;p++)if(mapped(p))gone|=1ull<<(p-h),aliasMap[p/64]&=~(1ull<<p%64),aliasPages--;
        if(!gone)continue;
        uint8_t *at=(uint8_t *)(alias_.at+h*PAGE);
        if(vacant(h,big))give_back((uint64_t)at,(uint64_t)at+hostPage);
        else for(uint64_t k=0;k<big;k++)if(gone>>k&1)memset(at+k*PAGE,0,PAGE);      // 同一个大页里还有别人，退不了，先擦干净：下回映射要是零
    }
    return 0;
}

// ---------- 堆 ----------
static uint32_t heap_size(uint64_t n){
    if(n%(2*MB))return BAD_SIZE;if(n>heap.n)return NO_MEMORY;if(n>heapNow&&used()+n-heapNow>DM_GAME_APP_POOL)return OVER_POOL;
    if(n<heapNow){
        const span cut={heap.at+n,heapNow-n};if(lent(cut)||pooled(cut))return BAD_STATE;
        give_back(cut.at,cut.at+cut.n);
    }else open_pages(heap.at+heapNow,heap.at+n);
    heapNow=n;LOG("[mem] 堆 %.2f GB（最多 %.2f GB）",n/(double)GB,heap.n/(double)GB);return 0;
}
static int real(span s){                                     // 整段都是真有的、能写的内存
    if(has((span){heap.at,heapNow},s))return 1;
    if(has(alias_,s))return next((s.at-alias_.at)/PAGE,0)*PAGE>=s.at-alias_.at+s.n;
    const module_t *m=module_of((void *)s.at);return m&&has((span){(uint64_t)m->base+m->data_off,m->key_page_off-m->data_off},s);
}

// ---------- 线程栈 ----------
// sdk 开线程（和纤程）时先在栈区挑个地方，再用 MapMemory 把堆里那段搬过去。它原来是随机试，手机上栈区小，会碰巧试不着；这里从低往高挑头一处放得下的。
// 从挑好到搬过去隔着一会儿，别的线程不能挑中同一处：先替它占着，等它真搬了、或又来要新的才放
typedef struct{span s;pthread_t who;}hold;static hold holds[128];static int nHolds;
static void let_go(void){for(int i=0;i<nHolds;i++)if(pthread_equal(holds[i].who,pthread_self()))holds[i--]=holds[--nHolds];}
static uint64_t clash(span s){                               // 挡着的那一段到哪儿为止，没人挡是 0
    for(int i=0;i<nLoans;i++)if(touch(s,loans[i].to))return loans[i].to.at+loans[i].to.n;
    for(int i=0;i<nHolds;i++)if(touch(s,holds[i].s))return holds[i].s.at+holds[i].s.n;
    return 0;
}
static uint64_t pick(uint64_t n,uint64_t align,uint64_t guard){
    n=(n+PAGE-1)&~(uint64_t)(PAGE-1);if(align<PAGE)align=PAGE;if(!n||n>stack.n||align&(align-1))return 0;
    let_go();
    for(uint64_t a=stack.at,end;;a=end){
        a=(a+guard+align-1)&~(align-1);const span s={a-guard,n+2*guard};if(!has(stack,s))return 0;
        if((end=clash(s)))continue;
        if(nHolds==sizeof holds/sizeof *holds)die("挑了栈没用的线程太多");
        holds[nHolds++]=(hold){{a,n},pthread_self()};return a;
    }
}
static void *stackBook;static uint64_t stackGuard;           // sdk 管栈区的那个对象，和它要的前后间隔
#define SPACE "_ZN2nn2os6detail21AddressSpaceAllocator"
HLE_FORCE(SPACE "C1Emmm","认出管栈区的是哪个对象，别的照旧",void,h_space_new,void *self,uint64_t from,uint64_t to,uint64_t guard){
    static void (*own)(void *,uint64_t,uint64_t,uint64_t);if(!own)own=guest_sym(SPACE "C1Emmm");
    own(self,from,to,guard);if(from==stack.at&&to==stack.at+stack.n)stackBook=self,stackGuard=guard;
}
HLE_FORCE(SPACE "13AllocateSpaceEmm","栈区里由我们挑，别的照旧",uint64_t,h_space_find,void *self,uint64_t n,uint64_t align){
    static uint64_t (*own)(void *,uint64_t,uint64_t);if(self!=stackBook){if(!own)own=guest_sym(SPACE "13AllocateSpaceEmm");return own(self,n,align);}
    pthread_mutex_lock(&lock);const uint64_t a=pick(n,align,stackGuard);pthread_mutex_unlock(&lock);return a;
}
static uint32_t stack_check(span to,uint64_t from){return (to.at|from)%PAGE?BAD_ADDRESS:!to.n||to.n%PAGE?BAD_SIZE:has(stack,to)?0:BAD_REGION;}
static int empty(const uint8_t *p){for(const uint64_t *q=(const uint64_t *)p,*end=q+PAGE/8;q<end;q++)if(*q)return 0;return 1;}
static uint32_t stack_map(span to,uint64_t from){
    const uint32_t bad=stack_check(to,from);if(bad)return bad;const span src={from,to.n};if(stacked(to)||lent(src)||!real(src))return BAD_STATE;
    if(nLoans==sizeof loans/sizeof *loans)die("线程栈多过 %d 条",nLoans);
    open_pages(down(to.at),up(to.at+to.n));                  // 栈区里没人用的地方总是零（见 stack_unmap），空白页不用抄，抄了就真占上内存
    for(uint64_t k=0;k<to.n;k+=PAGE)if(!empty((uint8_t *)from+k))memcpy((uint8_t *)to.at+k,(uint8_t *)from+k,PAGE);
    let_go();loans[nLoans++]=(loan){to,from};return 0;
}
static uint32_t stack_unmap(span to,uint64_t from){
    const uint32_t bad=stack_check(to,from);if(bad)return bad;
    int i=0;while(i<nLoans&&(loans[i].to.at!=to.at||loans[i].to.n!=to.n||loans[i].from!=from))i++;
    if(i==nLoans)return BAD_STATE;
    memcpy((void *)from,(void *)to.at,to.n);loans[i]=loans[--nLoans];
    uint64_t lo=down(to.at),hi=up(to.at+to.n);if(stacked((span){lo,hostPage}))lo+=hostPage;if(hi>lo&&stacked((span){hi-hostPage,hostPage}))hi-=hostPage;      // 头尾两个大页里可能还有隔壁的
    if(lo>to.at)memset((void *)to.at,0,(lo<to.at+to.n?lo:to.at+to.n)-to.at);
    if(hi>=lo&&hi<to.at+to.n)memset((void *)hi,0,to.at+to.n-hi);
    give_back(lo,hi);return 0;
}

// ---------- 问地址 ----------
typedef struct{uint64_t at,n;uint32_t state,attr,perm,ipc,device,pad;}block;_Static_assert(sizeof(block)==40,"svc::MemoryInfo");
enum{FREE=0,CODE=3,DATA=4,NORMAL=5,STACK=11,BEYOND=16};
// b 起先是“这一片都空着”，拿每一段去比：a 在里头就是它，返回 1；不在就把 b 的边收到它跟前
static int narrow(block *b,uint64_t a,span s,uint32_t state,uint32_t perm){
    if(!s.n)return 0;if(a-s.at<s.n){*b=(block){.at=s.at,.n=s.n,.state=state,.perm=perm};return 1;}
    const uint64_t end=b->at+b->n;if(s.at>a){if(s.at<end)b->n=s.at-b->at;}else if(s.at+s.n>b->at)b->at=s.at+s.n,b->n=end-b->at;
    return 0;
}
static int in_module(block *b,uint64_t a,const module_t *m){      // 代码、只读、数据、钥匙页、（数据的尾巴）、补丁区
    const uint64_t at=(uint64_t)m->base,cut[]={0,m->ro_off,m->data_off,m->key_page_off,m->key_page_off+m->key_page_size,m->patch_off,m->size};static const uint8_t state[]={CODE,CODE,DATA,CODE,DATA,CODE},perm[]={5,1,3,1,3,5};
    for(int i=0;i<6;i++)if(narrow(b,a,(span){at+cut[i],cut[i+1]-cut[i]},state[i],perm[i]))return 1;
    return 0;
}
static int in_space(block *b,uint64_t a){
    if(narrow(b,a,(span){heap.at,heapNow},NORMAL,3))return 1;
    for(int i=0;i<nLoans;i++)if(narrow(b,a,loans[i].to,STACK,3))return 1;
    if(!aliasPages)return 0;
    const uint64_t end=alias_.n/PAGE,p=a<alias_.at?0:(a-alias_.at)/PAGE;
    if(a>=alias_.at&&mapped(p)){const uint64_t lo=back(p,0);return narrow(b,a,(span){alias_.at+lo*PAGE,(next(p,0)-lo)*PAGE},NORMAL,3);}
    const uint64_t above=next(p,1),below=a<alias_.at?0:back(p,1);      // 空页：上下各停在最近的一片映射上
    if(above<end)narrow(b,a,(span){alias_.at+above*PAGE,PAGE},NORMAL,3);
    if(below)narrow(b,a,(span){alias_.at+(below-1)*PAGE,PAGE},NORMAL,3);
    return 0;
}
static span own_stack(void){
#ifdef __x86_64__
    const C *c=port_self();const uint64_t wall=16384;return (span){(uint64_t)c->stack+wall,c->stackSize-wall};      // 底下那 16 KB 不许碰（port/rt/port.c）
#else
    const uint64_t n=pthread_get_stacksize_np(pthread_self());return (span){(uint64_t)pthread_get_stackaddr_np(pthread_self())-n,n};
#endif
}
static block ask(uint64_t a){
    block b={0,TOP_ADDRESS};if(a>=TOP_ADDRESS)return (block){.at=TOP_ADDRESS,.n=-TOP_ADDRESS,.state=BEYOND};
    const span all={dm_guest_as[0],dm_guest_as[1]};
    if(a-all.at<all.n){b=(block){all.at,all.n};in_space(&b,a);}
    else if(!narrow(&b,a,own_stack(),STACK,3)){
        narrow(&b,a,all,FREE,0);for(int i=0;i<g_nmod;i++)if(in_module(&b,a,g_mod+i))break;
    }
    if(b.state!=FREE&&b.state!=STACK)for(int i=0;i<nLoans;i++){      // 借走的那一段单独报
        const uint32_t was=b.state;const span s={loans[i].from,loans[i].to.n};if(!has((span){b.at,b.n},s))continue;
        if(narrow(&b,a,s,was,0)){b.attr=1;break;}
    }
    return b;
}

// ---------- 分派 ----------
int thr_limit_used(void);uint64_t dm_entropy64(void);
static uint32_t info(unsigned kind,uint64_t *out){
    static _Alignas(PAGE) uint8_t scratch[PAGE];
    switch(kind){
    case 0:*out=7;return 0;                                  // 能用的核
    case 1:case 8:case 16:case 17:case 19:*out=0;return 0;   // 优先级、调试器、系统资源：都没有
    case 2:*out=alias_.at;return 0;case 3:*out=alias_.n;return 0;
    case 4:*out=heap.at;return 0;case 5:*out=heap.n;return 0;
    case 6:case 21:*out=DM_GAME_APP_POOL;return 0;case 7:case 22:*out=used();return 0;
    case 11:*out=dm_entropy64();return 0;
    case 12:*out=dm_guest_as[0];return 0;case 13:*out=dm_guest_as[1];return 0;
    case 14:*out=stack.at;return 0;case 15:*out=stack.n;return 0;
    case 18:*out=DM_GAME_PROGRAM_ID;return 0;case 20:*out=(uint64_t)scratch;return 0;case 23:*out=1;return 0;
    case 24:*out=96-thr_limit_used();return 0;case 33:*out=PAGE;return 0;
    }
    LOG("GetInfo 不认识的种类 %u",kind);return BAD_KIND;
}
static uint32_t lend_out(uint64_t *r){                       // CreateTransferMemory
    const span s={r[1],r[2]};const uint32_t perm=(uint32_t)r[3];if(s.at%PAGE)return BAD_ADDRESS;if(!s.n||s.n%PAGE)return BAD_SIZE;if(perm>1&&perm!=3)return BAD_PERM;if(!real(s)||lent(s))return BAD_STATE;
    return (r[1]=hle_new_transfer_memory((hle_transfer_memory){s.at,s.n,perm}))?0:NO_HANDLES;
}
static uint32_t memory(int num,uint64_t *r){                 // 碰那几张表的，拿着锁
    switch(num){
    case 0x01:{const uint32_t bad=heap_size(r[1]);if(!bad)r[1]=heap.at;return bad;}
    case 0x02:case 0x03:return lent((span){r[0],r[1]})?BAD_STATE:0;      // 改权限、改属性：不真改
    case 0x04:return stack_map((span){r[0],r[2]},r[1]);
    case 0x05:return stack_unmap((span){r[0],r[2]},r[1]);
    case 0x06:*(block *)r[0]=ask(r[2]);r[1]=0;return 0;
    case 0x15:return lend_out(r);
    case 0x2C:return alias_map((span){r[0],r[1]});
    default:return alias_unmap((span){r[0],r[1]});
    }
}
static void broke(const uint64_t *r,uint64_t at){            // Break：原程序自己要停。原因的最高位是 1 只是打个招呼
    const module_t *m=module_of((void *)at);LOG("%s 原因 %#x，附带 %#llx 长 %#llx，在 %s+%#llx",r[0]>>31&1?"Break（通知）":"[RED] Break",(uint32_t)r[0],(unsigned long long)r[1],(unsigned long long)r[2],m?m->name:"?",(unsigned long long)(m?at-(uint64_t)m->base:at));
    dm_backtrace(r[29]);if(!(r[0]>>31&1))_exit(42);
}
uint64_t svc_dispatch(int num,uint64_t *regs,uint64_t at){
    static _Atomic uint8_t told[256];if(svc_thread(num,regs))return regs[0];
    switch(num){
    case 0x01:case 0x02:case 0x03:case 0x04:case 0x05:case 0x06:case 0x15:case 0x2C:case 0x2D:
        pthread_mutex_lock(&lock);regs[0]=memory(num,regs);pthread_mutex_unlock(&lock);
        if(g_flag.svc&&regs[0])LOG("系统调用 %#x 回 %#llx",num,(unsigned long long)regs[0]);
        return regs[0];
    case 0x07:dm_host_shutdown("svcExitProcess");for(;;)pause();
    case 0x13:case 0x14:return regs[0]=BAD_HANDLE;      // 共享内存：没有谁发过这种句柄
    case 0x29:return regs[0]=info((uint32_t)regs[1],&regs[1]);
    case 0x1E:guest_clock_read_wait();return regs[0]=guest_ticks();
    case 0x26:broke(regs,at);break;
    case 0x27:if(g_flag.dbg)LOG("[game] %.*s",(int)regs[1],(const char *)regs[0]);break;
    default:if(!atomic_exchange(&told[num&255],1))LOG("系统调用 %#x 没写，一律回成功",num);
    }
    return regs[0]=0;
}
