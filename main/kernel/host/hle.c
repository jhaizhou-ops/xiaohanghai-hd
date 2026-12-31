// 原程序进宿主的门：改写过的代码里那一百来条“进内核、读时钟、原地等”，宿主接管的名字，和没人实现的名字
#include "hle.h"
#include <stdatomic.h>

// ---------- 关口 ----------
// 开机登记完再也不改，查的时候不加锁。下标表照现有的地址挑一个乘数，挑到谁和谁都不撞为止，所以查一次就中
uint64_t svc_dispatch(int num,uint64_t *regs,uint64_t at);void dm_spin_wait(uint64_t gate,uint64_t site);
enum{GATES=200,BITS=12};enum{SVC,CLOCK,SPIN,WATCH};
static struct{uint64_t ret,pc;uint32_t from;uint16_t kind,arg;}gate[GATES];static int gates=1;      // 0 号空着，没登记的地址落到它上面
static uint8_t slot[1<<BITS];static uint64_t mul=0x9e3779b97f4a7c15ull;
static inline unsigned place(uint64_t ret){return (unsigned)(ret*mul>>(64-BITS));}
void gate_add(uint64_t ret,uint64_t base,const char *kind,unsigned arg,uint32_t from){
    static const char *const names[]={"svc","cntpct","spin","obs"};int k=0;while(k<4&&strcmp(kind,names[k]))k++;
    if(k==4||gates==GATES)die("关口 %#x：不认识的种类 %s，或者多过 %d 条",from,kind,GATES-1);
    gate[gates].ret=ret;gate[gates].pc=base+from;gate[gates].from=from;gate[gates].kind=k;gate[gates++].arg=arg;
}
void gate_seal(void){
    for(int i=1;i<gates;){
        const unsigned s=place(gate[i].ret);if(!slot[s]){slot[s]=i++;continue;}
        memset(slot,0,sizeof slot);mul+=0x61c8864680b583ecull;i=1;
    }
}
static uint64_t clock_read(uint64_t *regs,unsigned to){
    guest_clock_read_wait();const uint64_t t=guest_ticks();
    if(to==18)pthread_setspecific(g_key18,(void *)t);else regs[to]=t;return t;      // x18 是苹果留给系统的，原程序的那个在线程槽里
}
uint64_t gate_dispatch(uint64_t ret,uint64_t *regs){
    const typeof(*gate) *g=&gate[slot[place(ret)]];uint64_t r=0;
    if(g->ret!=ret)die("没登记过的关口 %#llx",(unsigned long long)ret);
    if(g->kind==CLOCK)return clock_read(regs,g->arg);
    if(g->kind==WATCH)return 0;                              // 给别的游戏看进度用的，这个游戏没人看
    if(g->kind==SVC)r=svc_dispatch(g->arg,regs,g->pc);else dm_spin_wait(ret,g->from);
    return r;
}

// ---------- 宿主接管的名字 ----------
static struct{const hle_ent **at;uint32_t mask;}book[2];static pthread_once_t bookOnce=PTHREAD_ONCE_INIT;      // 0 模块里没有才用的，1 强行接管的
static void open_books(void){
    for(int k=0;k<2;k++){
        unsigned long size=0;const hle_ent *e=(const void *)getsectiondata(DM_HOST_IMAGE,"__DATA",k?"swforce":"swhle",&size);const uint32_t n=(uint32_t)(size/sizeof *e);
        uint32_t cap=64;while(cap<n*2)cap*=2;
        if(!(book[k].at=calloc(cap,sizeof *book[k].at)))die("接管表开不出来");
        book[k].mask=cap-1;
        for(uint32_t i=0;i<n;i++){
            uint32_t s=hle_hash(e[i].name)&book[k].mask;
            for(;book[k].at[s];s=(s+1)&book[k].mask)if(!strcmp(book[k].at[s]->name,e[i].name))die("%s 接管了两次",e[i].name);
            book[k].at[s]=e+i;
        }
    }
}
void *hle_find(const char *name,uint32_t hash,int force){
    pthread_once(&bookOnce,open_books);
    for(uint32_t m=book[force].mask,s=hash&m;book[force].at[s];s=(s+1)&m)if(!strcmp(book[force].at[s]->name,name))return book[force].at[s]->fn;
    return NULL;
}

// ---------- 没人实现的名字 ----------
extern const uint8_t unimpl_stubs[];                         // entry.S：一条 8 字节，只记自己是第几个
enum{STUBS=4096};static const char *lost[STUBS];static _Atomic uint8_t told[STUBS];static int losts;
void *hle_stub(const char *name){                            // 装载时叫，外头拿着写锁
    int k=0;while(k<losts&&strcmp(lost[k],name))k++;
    if(k==STUBS)die("没人实现的名字多过 %d 个",STUBS);
    if(k==losts)lost[losts++]=name;return (void *)(unimpl_stubs+8*k);
}
uint64_t unimpl_c(unsigned k,const uint64_t *regs){
    if(!atomic_exchange(&told[k],1))LOG("UNIMPL %s (x0=%#llx x1=%#llx x2=%#llx)",lost[k],(unsigned long long)regs[0],(unsigned long long)regs[1],(unsigned long long)regs[2]);
    return 0;
}
void stubs_report(void){LOG("没人实现的名字 %d 个，关口 %d 条",losts,gates-1);if(g_flag.imports)for(int k=0;k<losts;k++)LOG("  %s",lost[k]);}
