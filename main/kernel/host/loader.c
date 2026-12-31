// 装载：把改写好的十个模块（main、sdk 和八份地区字表）摆进内存、对上名字、叫起来。文件格式见 ELF 和 AArch64 的手册，改写器加的几样见 *.fixups.tsv、*.gates.tsv
#include "dm.h"
#include "hle.h"
#include <CommonCrypto/CommonDigest.h>
#include <libkern/OSCacheControl.h>
#include <mach/mach.h>
#include <sys/mman.h>
#include <sys/stat.h>
#ifdef __x86_64__
int port_load(const char *name,uint8_t *base,const char *file);uint64_t port_tsd(void);
#endif
module_t *g_mod;int g_nmod;pthread_key_t g_key18,g_keytls,g_keytlr,g_keygate;
enum{MODS=10,LINE=512};
static module_t mods[MODS],*live[MODS];static int lives;     // live：参加查名字的，按装上的先后；头两个是 main、sdk，后面是装上的小模块
static pthread_rwlock_t names=PTHREAD_RWLOCK_INITIALIZER;    // 查名字和装、撤小模块会同时来
static uint64_t whole(uint64_t n){const uint64_t p=getpagesize();return (n+p-1)/p*p;}

// ---------- 读表 ----------
static FILE *open_table(const char *dir,const char *name,const char *tail){char p[1200];snprintf(p,sizeof p,"%s/%s%s",dir,name,tail);FILE *f=fopen(p,"r");if(!f)die("打不开 %s：%s",p,strerror(errno));return f;}
typedef struct{uint32_t at,was,now;}cut;static cut cuts[16];static int nCut;      // 为手机地址空间小改过的指令，只有 sdk 有
static void read_fixups(module_t *m,const char *dir){
    static const struct{const char *key;size_t at;}F[]={{"PATCH_OFF",offsetof(module_t,patch_off)},{"KEY_PAGE_OFF",offsetof(module_t,key_page_off)},{"KEY_PAGE_SIZE",offsetof(module_t,key_page_size)},{"TEXT_END",offsetof(module_t,text_end)},{"RO_OFF",offsetof(module_t,ro_off)},
        {"DATA_OFF",offsetof(module_t,data_off)},{"KEY_K18_IDX",offsetof(module_t,key_idx[0])},{"KEY_KTLS_IDX",offsetof(module_t,key_idx[1])},{"KEY_KTLR_IDX",offsetof(module_t,key_idx[2])},{"KEY_KGATE_IDX",offsetof(module_t,key_idx[3])}};
    FILE *f=open_table(dir,m->name,".fixups.tsv");char line[LINE];unsigned seen=0;
    while(fgets(line,sizeof line,f)){
        char key[32],val[64];cut c;unsigned k=0;if(sscanf(line,"# %31s %63s",key,val)!=2)die("%s 的表里有一行看不懂：%s",m->name,line);
        for(;k<sizeof F/sizeof *F;k++)if(!strcmp(key,F[k].key)){*(uint64_t *)((uint8_t *)m+F[k].at)=strtoull(val,NULL,16);seen|=1u<<k;break;}
        if(k<sizeof F/sizeof *F)continue;
        if(!strcmp(key,"BUILD_ID"))strlcpy(m->build_id,val,sizeof m->build_id);
        else if(!strcmp(key,"ALIAS_CUT")&&nCut<16&&sscanf(line,"# %*s %x %x %x",&c.at,&c.was,&c.now)==3){c.was=__builtin_bswap32(c.was);c.now=__builtin_bswap32(c.now);cuts[nCut++]=c;}      // 表里是按字节写的，换成一条指令的样子
        else die("%s 的表里有不认识的头 %s",m->name,key);
    }
    fclose(f);if(seen!=(1u<<sizeof F/sizeof *F)-1)die("%s 的表缺头",m->name);
}
static void read_gates(const module_t *m,const char *dir){
    FILE *f=open_table(dir,m->name,".gates.tsv");char line[LINE],kind[16];unsigned ret,arg,from;const uint64_t base=(uint64_t)m->base;
    while(fgets(line,sizeof line,f)){if(sscanf(line,"%x %15s %u %x",&ret,kind,&arg,&from)!=4)die("%s 的关口表里有一行看不懂：%s",m->name,line);gate_add(base+ret,base,kind,arg,from);}
    fclose(f);
}

// ---------- 摆进内存 ----------
#if TARGET_OS_IPHONE
// 手机不许把读进来的文件变成能跑的内存。映像事先嵌在程序里（app/ios/kernel.py 的 embed），这里照原来的相对位置搬到一块连续地址上：代码和补丁区共用程序自己那几页，可读写那段写的时候才复制
typedef struct{const uint8_t *p;uint64_t n;}piece;
static piece section(const char *seg,const char *sect){unsigned long n=0;const uint8_t *p=getsectiondata(DM_HOST_IMAGE,seg,sect,&n);if(!p)die("程序里没有嵌 %s,%s",seg,sect);return (piece){p,n};}
static void move_in(uint8_t *to,piece from,int code){
    vm_address_t at=(vm_address_t)to;vm_prot_t now=0,most=0;const vm_prot_t want=code?VM_PROT_READ|VM_PROT_EXECUTE:VM_PROT_READ|VM_PROT_WRITE;if(!from.n)return;
    const kern_return_t r=vm_remap(mach_task_self(),&at,from.n,0,VM_FLAGS_FIXED|VM_FLAGS_OVERWRITE,mach_task_self(),(vm_address_t)from.p,!code,&now,&most,VM_INHERIT_COPY);
    if(r||(now&want)!=want)die("嵌着的映像搬不过去：%d，权限 %d，要 %d",r,now,want);
}
static void map_image(module_t *m,const char *dir){
    piece x[3];(void)dir;                                    // 代码、可读写、补丁区
    if(strncmp(m->name,"nro",3)){
        char seg[32],sect[32];
        for(int i=0;i<3;i+=2){snprintf(sect,sizeof sect,"__dm%sx%d",m->name,i/2);x[i]=section("__TEXT",sect);}
        snprintf(seg,sizeof seg,"__DM%sW",m->name);x[1]=section(seg,"__img");
    }else{
        const piece tab=section("__DATA","__dm_nro_tab"),all[3]={section("__TEXT","__dm_nro_x0"),section("__DM_NRO_W","__img"),section("__TEXT","__dm_nro_x1")};
        const struct{char name[32];uint64_t at[3][2];}*t=(const void *)tab.p,*end=(const void *)(tab.p+tab.n);
        while(t<end&&strcmp(t->name,m->name))t++;
        if(t==end)die("程序里没有嵌 %s",m->name);
        for(int i=0;i<3;i++)x[i]=(piece){all[i].p+t->at[i][0],t->at[i][1]};
    }
    m->size=m->patch_off+x[2].n;m->base=mmap(NULL,m->size,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);if(m->base==MAP_FAILED)die("%s 要 %zu 字节，占不下",m->name,m->size);
    move_in(m->base,x[0],1);move_in(m->base+x[0].n,x[1],0);move_in(m->base+m->patch_off,x[2],1);      // 可读写那段只嵌到最后有内容的页，再往后到补丁区就是新开的零页
}
#else
static void map_image(module_t *m,const char *dir){
    char path[1200];snprintf(path,sizeof path,"%s/%s.patched.bin",dir,m->name);
    const int fd=open(path,O_RDONLY);struct stat st;const uint8_t *file=MAP_FAILED;if(fd>=0&&!fstat(fd,&st))file=mmap(NULL,st.st_size,PROT_READ,MAP_PRIVATE,fd,0);if(file==MAP_FAILED)die("读不了 %s：%s",path,strerror(errno));
    const uint64_t n=st.st_size,code=whole(m->text_end);
    m->size=whole(n);m->base=mmap(NULL,m->size,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);if(m->base==MAP_FAILED)die("%s 要 %zu 字节，占不下",m->name,m->size);
    static const uint8_t blank[4096];                        // 整页空白的不抄：清零段有几十 MB，抄一遍就全占上了
    for(uint64_t at=0;at<n;at+=sizeof blank){const size_t k=n-at<sizeof blank?n-at:sizeof blank;if(memcmp(file+at,blank,k))memcpy(m->base+at,file+at,k);}
    munmap((void *)file,n);close(fd);
    for(;nCut;nCut--){                                       // 电脑上别名区和主机一样大，那几条指令换回原样
        const cut c=cuts[nCut-1];uint32_t *at=(uint32_t *)(m->base+c.at);if(*at!=c.now)die("%s+%#x 现在是 %#x，表里说是 %#x",m->name,c.at,*at,c.now);
        *at=c.was;
    }
#ifdef __x86_64__
    if(port_load(m->name,m->base,path))die("%s 没有译文，或者转接码放不下",m->name);
#endif
    uint8_t *patch=m->base+m->patch_off;const size_t rest=m->size-m->patch_off;sys_icache_invalidate(m->base,code);sys_icache_invalidate(patch,rest);
    if(mprotect(m->base,code,PROT_READ|PROT_EXEC)||(rest&&mprotect(patch,rest,PROT_READ|PROT_EXEC)))die("%s 的代码段改不成能跑的：%s",m->name,strerror(errno));
}
#endif
// 线程槽：改写过的代码拿钥匙页里的数当偏移，直接在线程私有区里取，所以得知道系统把键放在哪
static uint64_t key_place(pthread_key_t k){return (uint64_t)k*8;}
static void key_check(uint64_t at){
    uint64_t area;static int mark;
#ifdef __x86_64__
    area=port_tsd();
#else
    __asm__("mrs %0, tpidrro_el0":"=r"(area));
#endif
    pthread_setspecific(g_key18,&mark);if(*(void **)((area&~7ull)+at)!=&mark)die("线程键 %lu 不在偏移 %#llx",(unsigned long)g_key18,(unsigned long long)at);
    pthread_setspecific(g_key18,NULL);
}
static void key_page(module_t *m){
    pthread_key_t *const keys[]={&g_key18,&g_keytls,&g_keytlr,&g_keygate};uint64_t *page=(uint64_t *)(m->base+m->key_page_off);
    if(m==mods)for(int i=0;i<4;i++)if(pthread_key_create(keys[i],NULL)||!*keys[i])die("线程键开不出来");
    for(int i=0;i<4;i++)page[m->key_idx[i]]=key_place(*keys[i]);
    if(mprotect(page,m->key_page_size,PROT_READ))die("%s 的钥匙页改不成只读",m->name);
    if(m==mods)key_check(page[m->key_idx[0]]);
}

// ---------- 名字 ----------
struct elf_sym{uint32_t name;uint8_t info,other;uint16_t sect;uint64_t at,size;};      // info 高四位：0 局部、2 弱；other 低两位：0 对外可见；sect 0：没定义
struct elf_rela{uint64_t at;uint32_t type,sym;int64_t add;};
enum{RELATIVE=1027,GLOB_DAT=1025,JUMP_SLOT=1026,ABS64=257};
static void read_elf(module_t *m){
    const uint8_t *mod0=m->base+*(uint32_t *)(m->base+4);if(memcmp(mod0,"MOD0",4))die("%s 里没有 MOD0",m->name);
    const struct{int64_t tag;uint64_t val;}*d=(const void *)(mod0+((const int32_t *)mod0)[1]);
    for(;d->tag;d++){
        void *p=m->base+d->val;
        switch(d->tag){case 5:m->str=p;break;case 6:m->sym=p;break;case 0x6ffffef5:m->gnu=p;break;case 12:m->init=d->val;break;case 13:m->fini=d->val;break;
            case 7:m->rel[0]=p;break;case 8:m->nrel[0]=(unsigned)(d->val/sizeof(struct elf_rela));break;case 23:m->rel[1]=p;break;case 2:m->nrel[1]=(unsigned)(d->val/sizeof(struct elf_rela));break;
            case 35:case 36:die("%s 用了 RELR，这里没写",m->name);}
    }
    if(!m->str||!m->sym||!m->gnu||!m->init||!m->fini)die("%s 的动态段不全",m->name);
}
static void *find(const module_t *m,const char *name,uint32_t h){      // 模块自带的 GNU 散列表：四个数，筛子，桶，链。对外有定义的都在里头
    const uint32_t *t=m->gnu,buckets=t[0],from=t[1],words=t[2];const uint64_t *sieve=(const uint64_t *)(t+4);const uint32_t *bucket=(const uint32_t *)(sieve+words),*chain=bucket+buckets;
    const uint64_t w=sieve[h/64%words];if(!(w>>h%64&w>>(h>>t[3])%64&1))return NULL;
    uint32_t i=bucket[h%buckets];if(!i)return NULL;
    for(;;i++){const uint32_t c=chain[i-from];if((c|1)==(h|1)&&!strcmp(m->str+m->sym[i].name,name))return m->base+m->sym[i].at;if(c&1)return NULL;}      // 链尾那格末位是 1
}
// 一个引用归谁。*open：以后装上、撤下小模块时可能要改
static uint64_t whose(const module_t *m,uint32_t k,int *open){
    const struct elf_sym *s=m->sym+k;const char *name=m->str+s->name;const uint32_t h=hle_hash(name);void *p=hle_find(name,h,1);
    *open=0;if(p)return (uint64_t)p;
    if(s->sect&&(!(s->info>>4)||s->other&3))return (uint64_t)m->base+s->at;
    for(int i=0;i<lives;i++)if((p=find(live[i],name,h))){*open=i>1;return (uint64_t)p;}
    *open=1;if((p=hle_find(name,h,0)))return (uint64_t)p;
    return s->info>>4==2?0:(uint64_t)hle_stub(name);
}
static uint64_t value(const module_t *m,const struct elf_rela *r,int *open){return whose(m,r->sym,open)+(r->type==JUMP_SLOT?0:r->add);}
static void link_up(module_t *m){
    unsigned cap=0;
    for(int t=0;t<2;t++)for(const struct elf_rela *r=m->rel[t],*end=r+m->nrel[t];r<end;r++){
        uint64_t *at=(uint64_t *)(m->base+r->at);int open=0;
        switch(r->type){case RELATIVE:*at=(uint64_t)m->base+r->add;break;case GLOB_DAT:case ABS64:case JUMP_SLOT:*at=value(m,r,&open);break;default:die("%s 里有不认识的重定位 %u",m->name,r->type);}
        if(!open)continue;
        if(m->nloose==cap&&!(m->loose=realloc(m->loose,(cap=cap?cap*2:32)*sizeof *m->loose)))die("记引用的表开不出来");
        m->loose[m->nloose++]=r;
    }
}
static void relink(const module_t *except){                  // 小模块装上或撤下以后，别的模块里没绑死的重找一遍。别的线程正在跑，一格一次写完
    for(int i=0;i<lives;i++)for(unsigned k=0;live[i]!=except&&k<live[i]->nloose;k++){
        const struct elf_rela *r=live[i]->loose[k];uint64_t *at=(uint64_t *)(live[i]->base+r->at);int open;const uint64_t v=value(live[i],r,&open);
        if(*at!=v)__atomic_store_n(at,v,__ATOMIC_RELEASE);
    }
}
void *guest_sym(const char *name){
    const uint32_t h=hle_hash(name);void *p=NULL;pthread_rwlock_rdlock(&names);for(int i=0;i<lives&&!p;i++)p=find(live[i],name,h);pthread_rwlock_unlock(&names);return p;
}
void *module_sym(module_t *m,const char *name){return find(m,name,hle_hash(name));}
module_t *module_of(const void *p){for(int i=0;i<g_nmod;i++)if((uint64_t)p-(uint64_t)g_mod[i].base<g_mod[i].size)return g_mod+i;return NULL;}      // 缺页、崩溃的处理里也叫，不加锁

// ---------- 开机 ----------
static void take(const char *name,const char *dir){
    if(g_nmod==MODS)die("模块多过 %d 个",MODS);
    module_t *m=g_mod+g_nmod;strlcpy(m->name,name,sizeof m->name);
    read_fixups(m,dir);map_image(m,dir);key_page(m);read_elf(m);read_gates(m,dir);g_nmod++;
    LOG("%s 装在 %p，%#zx 字节",name,(void *)m->base,m->size);
}
void load_modules(const char *dir,const char **want,int n){
    dm_as_reserve();g_mod=mods;for(int i=0;i<n;i++){take(want[i],dir);live[lives++]=g_mod+i;}
    FILE *f=open_table(dir,"nro",".tsv");char line[LINE],name[16],sha[65];
    while(fgets(line,sizeof line,f)){
        if(*line=='#')continue;if(sscanf(line,"%15s %64[0-9a-f]",name,sha)!=2||strlen(sha)!=64)die("nro.tsv 里有一行看不懂：%s",line);
        take(name,dir);for(int i=0;i<32;i++){unsigned b;sscanf(sha+2*i,"%2x",&b);g_mod[g_nmod-1].sha[i]=b;}
    }
    fclose(f);gate_seal();
    for(int i=0;i<n;i++)link_up(g_mod+i);                    // 两个互相要对方的，所以都装好了再一起对
    static void *none;void **ask=guest_sym("_ZN2nn2ro6detail36g_pLookupGlobalManualFunctionPointerE");if(!ask)die("sdk 里没有 nn::ro 的查名字指针");
    *ask=&none;                                              // 主机上由系统的装载器填；不填，sdk 会从空指针里读
}
static void call(const module_t *m,uint64_t at){((void (*)(void))(m->base+at))();}
void run_module_inits(void){call(g_mod+1,g_mod[1].init);call(g_mod,g_mod[0].init);}

// ---------- 小模块：nn::ro ----------
enum{RO_FAIL=22|1<<9,RO_NOT_NRO=22|4<<9};
typedef struct{module_t *m;uint32_t state;const uint8_t *image;void *bss;}ro_module;      // 游戏给的结构，sdk 里也这么排
static uint32_t word(const uint8_t *image,int at){return *(const uint32_t *)(image+at);}
static int is_nro(const uint8_t *image){return !memcmp(image+16,"NRO0",4);}
HLE_FORCE("_ZN2nn2ro10InitializeEv","装载归宿主管，不连系统的装载服务",void,h_ro_start,void){}
HLE_FORCE("_ZN2nn2ro8FinalizeEv","同上",void,h_ro_end,void){}
HLE_FORCE("_ZN2nn2ro18RegisterModuleInfoEPNS0_16RegistrationInfoEPKv","名单不用交给系统核，认得出是名单就行",Result,h_ro_list,void *info,const void *list){(void)info;return memcmp(list,"NRR0",4)?RO_FAIL:RES_OK;}
HLE_FORCE("_ZN2nn2ro20UnregisterModuleInfoEPNS0_16RegistrationInfoE","同上",Result,h_ro_unlist,void *info){(void)info;return RES_OK;}
HLE_FORCE("_ZN2nn2ro13GetBufferSizeEPmPKv","清零段多大写在头里",Result,h_ro_room,uint64_t *out,const uint8_t *image){if(!is_nro(image))return RO_NOT_NRO;*out=word(image,0x38);return RES_OK;}
static int loaded(const module_t *m){for(int i=0;i<lives;i++)if(live[i]==m)return 1;return 0;}
static module_t *attach(const uint8_t *image){               // 认出是哪个，数据段恢复成最初的样子，对名字
    uint8_t sha[32];CC_SHA256(image,word(image,0x18),sha);
    module_t *m=g_mod+2;while(m<g_mod+g_nmod&&memcmp(m->sha,sha,32))m++;
    if(m==g_mod+g_nmod||loaded(m)){LOG("[RED] 小模块装不上：%s",m==g_mod+g_nmod?"名单里没有":"已经装着");return NULL;}
    const size_t n=word(m->base,0x34);uint8_t *data=m->base+m->data_off;if(word(m->base,0x30)!=m->data_off)die("%s 的数据段对不上",m->name);
    if(!m->first){if(!(m->first=malloc(n)))die("%s 的备份开不出来",m->name);memcpy(m->first,data,n);}
    else{memcpy(data,m->first,n);memset(data+n,0,m->key_page_off-m->data_off-n);}
    live[lives++]=m;link_up(m);relink(m);return m;
}
HLE_FORCE_DIRECT("_ZN2nn2ro10LoadModuleEPNS0_6ModuleEPKvPvmi","小模块事先改写好、开机就摆好了，按内容认；开头那段代码在这里叫",Result,h_ro_load,ro_module *out,const uint8_t *image,void *bss,uint64_t size,int flags){
    (void)size;(void)flags;if(!is_nro(image))return RO_NOT_NRO;
    pthread_rwlock_wrlock(&names);module_t *m=attach(image);pthread_rwlock_unlock(&names);if(!m)return RO_FAIL;
    *out=(ro_module){m,1,image,bss};LOG("小模块 %s 装上了",m->name);call(m,m->init);return RES_OK;
}
HLE_FORCE_DIRECT("_ZN2nn2ro12UnloadModuleEPNS0_6ModuleE","收尾那段代码在这里叫",void,h_ro_unload,ro_module *out){
    module_t *m=out->m;if(!out->state||!loaded(m))die("撤一个没装着的小模块");
    call(m,m->fini);pthread_rwlock_wrlock(&names);
    int k=0;while(live[k]!=m)k++;for(lives--;k<lives;k++)live[k]=live[k+1];
    free(m->loose);m->loose=NULL;m->nloose=0;relink(NULL);pthread_rwlock_unlock(&names);out->state=0;LOG("小模块 %s 撤下了",m->name);
}
HLE_FORCE("_ZN2nn2ro18LookupModuleSymbolEPmPKNS0_6ModuleEPKc","只在那一个小模块里找",Result,h_ro_find,uint64_t *out,const ro_module *from,const char *name){
    pthread_rwlock_rdlock(&names);void *p=from->state?module_sym(from->m,name):NULL;pthread_rwlock_unlock(&names);
    if(!p)return RO_FAIL;*out=(uint64_t)p;return RES_OK;
}
