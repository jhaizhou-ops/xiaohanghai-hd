// port/win/inc/apple.h 里那些苹果接口在安卓上的实现（派发队列、散列在 port/rt/queue.c）。诊断用的回“没有”，不许装作办成了
#include "apple.h"
#include "CoreFoundation/CoreFoundation.h"
#include <dirent.h>
#include <linux/futex.h>
#include <stdatomic.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <sys/system_properties.h>
#include <sys/uio.h>
#undef fcntl
#undef confstr
#undef sigaction
#include "sys/mount.h"
#include <sys/statvfs.h>
uint64_t a_page;__attribute__((constructor(101))) static void up(void){a_page=(uint64_t)getpagesize();}
#define NO(...) do{fprintf(stderr,"[安卓] " __VA_ARGS__);fputc('\n',stderr);}while(0)
// ---------- 线程槽：原程序按“线程寄存器＋偏移”直接取，偏移开机时量 ----------
static uint8_t *tp(void){uint8_t *p;__asm__("mrs %0, tpidr_el0":"=r"(p));return p;}
long a_slot(pthread_key_t k){                              // 写一个记号，在系统存线程键的那块里找它在哪；换个记号再对一遍，免得撞上旧数据
    static const uintptr_t A=0x5a17c0de0badf00dull,B=0x3c96e1f7a5528bd1ull;uint8_t *t=tp();uintptr_t *z=((uintptr_t**)t)[-1];pthread_setspecific(k,(void*)A);long at=0;int n=0;
    for(int i=0;i<2*(PTHREAD_KEYS_MAX+16);i++)if(z[i]==A){pthread_setspecific(k,(void*)B);if(z[i]==B)at=(uint8_t*)(z+i)-t,n++;pthread_setspecific(k,(void*)A);}
    pthread_setspecific(k,0);if(n!=1){NO("线程键 %u 在线程数据里找到 %d 处，要正好一处",k,n);abort();}return at;}
void a_slot_check(pthread_key_t k,long at){if(*(void**)(tp()+at)!=pthread_getspecific(k)){NO("线程键 %u 不在开机时量的那个位置，这条线程跑不了原程序",k);abort();}}
// ---------- 时间 ----------
static uint64_t ns(clockid_t c){struct timespec t;clock_gettime(c,&t);return (uint64_t)t.tv_sec*1000000000ull+(uint64_t)t.tv_nsec;}
// 和苹果芯片一样：一秒 2400 万下，一下 125/3 纳秒。页面里几十处照这个数写死了换算（/24e6），给纳秒的话淡入、提示、仪式全快四十多倍
static uint64_t grid(uint64_t n){return n/125*3+n%125*3/125;}uint64_t port_ns(void){return ns(CLOCK_MONOTONIC);}uint64_t mach_absolute_time(void){return grid(ns(CLOCK_MONOTONIC));}uint64_t mach_continuous_time(void){return grid(ns(CLOCK_BOOTTIME));}kern_return_t mach_timebase_info(mach_timebase_info_t t){t->numer=125;t->denom=3;return 0;}
uint64_t clock_gettime_nsec_np(int c){return ns(c==CLOCK_UPTIME_RAW?CLOCK_MONOTONIC:c);}
kern_return_t mach_wait_until(uint64_t t){t=t/3*125+t%3*125/3;struct timespec s={(time_t)(t/1000000000ull),(long)(t%1000000000ull)};while(clock_nanosleep(CLOCK_MONOTONIC,TIMER_ABSTIME,&s,0)==EINTR);return 0;}
int pthread_cond_timedwait_relative_np(pthread_cond_t *c,pthread_mutex_t *m,const struct timespec *d){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);t.tv_sec+=d->tv_sec;t.tv_nsec+=d->tv_nsec;if(t.tv_nsec>=1000000000)t.tv_nsec-=1000000000,t.tv_sec++;return pthread_cond_clockwait(c,m,CLOCK_MONOTONIC,&t);}
// ---------- mach：线程和内存 ----------
mach_port_t mach_task_self(void){return 1;}mach_port_t mach_thread_self(void){return gettid();}kern_return_t mach_port_deallocate(mach_port_t t,mach_port_t p){return 0;}mach_port_t pthread_mach_thread_np(pthread_t t){return pthread_gettid_np(t);}
kern_return_t vm_read_overwrite(mach_port_t t,vm_address_t a,vm_size_t n,vm_address_t to,vm_size_t *got){struct iovec d={(void*)to,n},s={(void*)a,n};const ssize_t k=process_vm_readv(getpid(),&d,1,&s,1,0);if(got)*got=k<0?0:k;return k==(ssize_t)n?0:KERN_INVALID_ADDRESS;}
kern_return_t vm_write(mach_port_t t,vm_address_t a,vm_offset_t from,mach_msg_type_number_t n){struct iovec s={(void*)from,n},d={(void*)a,n};return process_vm_writev(getpid(),&s,1,&d,1,0)==(ssize_t)n?0:KERN_INVALID_ADDRESS;}
kern_return_t vm_allocate(mach_port_t t,vm_address_t *a,vm_size_t n,int f){void *p=mmap(f&VM_FLAGS_ANYWHERE?0:(void*)*a,n,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|(f&VM_FLAGS_ANYWHERE?0:f&VM_FLAGS_OVERWRITE?MAP_FIXED:MAP_FIXED_NOREPLACE),-1,0);if(p==MAP_FAILED)return KERN_FAILURE;*a=(vm_address_t)p;return 0;}
kern_return_t vm_deallocate(mach_port_t t,vm_address_t a,vm_size_t n){return a&&n&&munmap((void*)a,n)?KERN_FAILURE:0;}
kern_return_t vm_protect(mach_port_t t,vm_address_t a,vm_size_t n,boolean_t m,vm_prot_t p){return mprotect((void*)a,n,(p&VM_PROT_READ?PROT_READ:0)|(p&VM_PROT_WRITE?PROT_WRITE:0)|(p&VM_PROT_EXECUTE?PROT_EXEC:0))?KERN_FAILURE:0;}
kern_return_t vm_remap(mach_port_t t,vm_address_t *a,vm_size_t n,vm_address_t m,int f,mach_port_t t2,vm_address_t from,boolean_t copy,vm_prot_t *c,vm_prot_t *x,vm_inherit_t i){NO("走到了没带进来的 vm_remap（同一块内存映射两处）");return KERN_FAILURE;}
kern_return_t vm_region_64(mach_port_t t,vm_address_t *a,vm_size_t *n,int f,vm_region_info_t o,mach_msg_type_number_t *k,mach_port_t *p){return KERN_FAILURE;}
kern_return_t thread_suspend(mach_port_t t){NO("走到了没带进来的 thread_suspend");return KERN_FAILURE;}kern_return_t thread_resume(mach_port_t t){return KERN_FAILURE;}kern_return_t thread_get_state(mach_port_t t,int f,thread_state_t s,mach_msg_type_number_t *n){return KERN_FAILURE;}
kern_return_t task_threads(mach_port_t t,thread_act_array_t *a,mach_msg_type_number_t *n){*n=0;return KERN_FAILURE;}
static uint64_t cpu(int tid){char p[64];snprintf(p,sizeof p,"/proc/self/task/%d/schedstat",tid);unsigned long long v=0;FILE *f=fopen(p,"re");if(!f)return 0;if(fscanf(f,"%llu",&v)!=1)v=0;fclose(f);return v;}      // 纳秒
kern_return_t thread_info(mach_port_t t,int f,thread_info_t o,mach_msg_type_number_t *n){
    if(f==THREAD_IDENTIFIER_INFO){((thread_identifier_info_data_t*)o)->thread_id=t;return 0;}const uint64_t U=cpu(t)/1000;
    if(f==THREAD_BASIC_INFO){thread_basic_info_data_t *i=(void*)o;memset(i,0,sizeof *i);i->user_time=(time_value_t){(int)(U/1000000),(int)(U%1000000)};i->run_state=TH_STATE_RUNNING;return 0;}
    if(f==THREAD_EXTENDED_INFO){thread_extended_info_data_t *i=(void*)o;memset(i,0,sizeof *i);i->pth_user_time=U*1000;i->pth_run_state=TH_STATE_RUNNING;return 0;}return KERN_FAILURE;}
static uint64_t kb(const char *file,const char *key){FILE *f=fopen(file,"re");char l[200];unsigned long long v=0;const size_t n=strlen(key);while(f&&fgets(l,sizeof l,f))if(!strncmp(l,key,n)){sscanf(l+n,"%llu",&v);break;}if(f)fclose(f);return v*1024;}
kern_return_t task_info(mach_port_t t,int f,task_info_t o,mach_msg_type_number_t *n){const uint64_t r=kb("/proc/self/status","VmRSS:"),s=kb("/proc/self/status","VmSwap:"),h=kb("/proc/self/status","RssAnon:"),v=kb("/proc/self/status","VmSize:"),top=kb("/proc/self/status","VmHWM:");      // phys_footprint 照苹果的意思：自己写脏的加上换出去的，映射的素材不算
    if(f==TASK_VM_INFO){task_vm_info_data_t *i=(void*)o;memset(i,0,sizeof *i);i->resident_size=r;i->phys_footprint=h+s;i->internal=h;i->compressed=s;i->virtual_size=v;return 0;}if(f==MACH_TASK_BASIC_INFO){mach_task_basic_info_data_t *i=(void*)o;i->virtual_size=v;i->resident_size=r;i->resident_size_max=top;return 0;}return KERN_FAILURE;}
kern_return_t thread_policy_set(mach_port_t t,int f,thread_policy_t p,mach_msg_type_number_t n){return 0;}kern_return_t thread_policy_get(mach_port_t t,int f,thread_policy_t p,mach_msg_type_number_t *n,boolean_t *d){return KERN_FAILURE;}
void sys_icache_invalidate(void *p,size_t n){__builtin___clear_cache((char*)p,(char*)p+n);}
size_t os_proc_available_memory(void){return kb("/proc/meminfo","MemAvailable:");}
// ---------- 信号：把 Linux 的现场倒成苹果的样子交给处理函数，回来再倒回去（调试探头会改 pc） ----------
static void(*held[65])(int,siginfo_t*,void*);
int(*a_fell)(int,uintptr_t,uintptr_t);                       // 显卡驱动编着色器时崩的归它管（mtl_and.inc）：认下了，这条线程就停在这儿，游戏接着走
static void relay(int sig,siginfo_t *i,void *x){
    struct ucontext *u=x;struct sigcontext *m=(void*)&u->uc_mcontext;if(a_fell&&a_fell(sig,m->pc,m->regs[29]))for(;;)pause();a_mcontext a={0};a_ucontext b={&a};struct fpsimd_context *q=0;struct esr_context *e=0;
    for(struct _aarch64_ctx *h=(void*)m->__reserved;h->magic&&h->size&&(char*)h<(char*)m->__reserved+sizeof m->__reserved;h=(void*)((char*)h+h->size)){if(h->magic==FPSIMD_MAGIC)q=(void*)h;else if(h->magic==ESR_MAGIC)e=(void*)h;}
    memcpy(a.__ss.__x,m->regs,29*8);a.__ss.__fp=m->regs[29];a.__ss.__lr=m->regs[30];a.__ss.__sp=m->sp;a.__ss.__pc=m->pc;a.__ss.__cpsr=(uint32_t)m->pstate;a.__es.__far=m->fault_address;a.__es.__esr=e?(uint32_t)e->esr:0;if(q){memcpy(a.__ns.__v,q->vregs,sizeof a.__ns.__v);a.__ns.__fpsr=q->fpsr;a.__ns.__fpcr=q->fpcr;}
    held[sig](sig,i,&b);
    memcpy(m->regs,a.__ss.__x,29*8);m->regs[29]=a.__ss.__fp;m->regs[30]=a.__ss.__lr;m->sp=a.__ss.__sp;m->pc=a.__ss.__pc;m->pstate=(m->pstate&~0xf0000000ull)|(a.__ss.__cpsr&0xf0000000u);if(q){memcpy(q->vregs,a.__ns.__v,sizeof a.__ns.__v);q->fpsr=a.__ns.__fpsr;q->fpcr=a.__ns.__fpcr;}
}
int a_sigaction(int s,const struct sigaction *n,struct sigaction *o){if(!n||!(n->sa_flags&SA_SIGINFO)||s<1||s>64)return sigaction(s,n,o);held[s]=n->sa_sigaction;struct sigaction k=*n;k.sa_sigaction=relay;return sigaction(s,&k,o);}
// ---------- pthread 多出来的 ----------
int pthread_setname_1(const char *n){char b[16];size_t k=strlen(n);if(k>15){k=15;while(k&&((unsigned char)n[k]&0xc0)==0x80)k--;}memcpy(b,n,k);b[k]=0;return prctl(PR_SET_NAME,b);}      // 系统只收 15 个字节，别把汉字切一半
int pthread_threadid_1(uint64_t t,uint64_t *o){*o=t?pthread_gettid_np((pthread_t)t):gettid();return 0;}
int pthread_set_qos_class_self_np(qos_class_t c,int r){return 0;}int pthread_get_qos_class_np(pthread_t t,qos_class_t *c,int *r){if(c)*c=QOS_CLASS_DEFAULT;if(r)*r=0;return 0;}int pthread_attr_set_qos_class_np(pthread_attr_t *a,qos_class_t c,int r){return 0;}pthread_override_t pthread_override_qos_class_start_np(pthread_t t,qos_class_t c,int r){return (void*)1;}int pthread_override_qos_class_end_np(pthread_override_t o){return 0;}qos_class_t qos_class_self(void){return QOS_CLASS_DEFAULT;}
static void stack(pthread_t t,char **lo,size_t *n){pthread_attr_t a;if(pthread_getattr_np(t,&a)){NO("问不到线程的栈");abort();}pthread_attr_getstack(&a,(void**)lo,n);pthread_attr_destroy(&a);}
void *pthread_get_stackaddr_np(pthread_t t){char *p;size_t n;stack(t,&p,&n);return p+n;}size_t pthread_get_stacksize_np(pthread_t t){char *p;size_t n;stack(t,&p,&n);return n;}void pthread_jit_write_protect_np(int on){}int pthread_main_np(void){return gettid()==getpid();}
static void nudge(volatile long *a,int op,int v){syscall(SYS_futex,a,op|FUTEX_PRIVATE_FLAG,v,0,0,0);}
void os_unfair_lock_lock(os_unfair_lock_t l){int *v=(int*)&l->v,z=0;if(__atomic_compare_exchange_n(v,&z,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return;while(__atomic_exchange_n(v,2,__ATOMIC_ACQUIRE))nudge(&l->v,FUTEX_WAIT,2);}
void os_unfair_lock_unlock(os_unfair_lock_t l){if(__atomic_exchange_n((int*)&l->v,0,__ATOMIC_RELEASE)==2)nudge(&l->v,FUTEX_WAKE,1);}bool os_unfair_lock_trylock(os_unfair_lock_t l){int z=0;return __atomic_compare_exchange_n((int*)&l->v,&z,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);}
// ---------- 登记表、系统信息 ----------
#define SECT(s) extern const char __start_##s[] __attribute__((weak,visibility("hidden"))),__stop_##s[] __attribute__((weak,visibility("hidden")));
SECT(swhle)SECT(swforce)SECT(swsf)
uint8_t *getsectiondata(const struct mach_header_64 *m,const char *seg,const char *name,unsigned long long *n){
    #define IS(s) if(!strcmp(name,#s)){*n=(uintptr_t)__stop_##s-(uintptr_t)__start_##s;if(!*n){NO("登记段 %s 是空的，链接时被清掉了",name);abort();}return (uint8_t*)__start_##s;}
    IS(swhle)IS(swforce)IS(swsf)*n=0;if(!strncmp(name,"sw",2)){NO("没接的登记段 %s",name);abort();}return 0;}
int sysctlbyname(const char *n,void *o,size_t *z,void *a,size_t b){uint64_t v;if(!strcmp(n,"hw.memsize"))v=(uint64_t)sysconf(_SC_PHYS_PAGES)*a_page;else if(!strcmp(n,"hw.ncpu")||!strcmp(n,"hw.logicalcpu")||!strcmp(n,"hw.physicalcpu"))v=(uint64_t)sysconf(_SC_NPROCESSORS_CONF);
    else if(!strcmp(n,"hw.perflevel0.logicalcpu")){int top=0,k=0;const int c=(int)sysconf(_SC_NPROCESSORS_CONF);for(int go=0;go<2;go++)for(int i=0;i<c;i++){char p[90];int q=0;snprintf(p,sizeof p,"/sys/devices/system/cpu/cpu%d/cpufreq/cpuinfo_max_freq",i);FILE *f=fopen(p,"re");if(f){if(fscanf(f,"%d",&q)!=1)q=0;fclose(f);}if(!go){if(q>top)top=q;}else if(q*10ll>=top*7ll)k++;}v=k;}      // 大核有几个：最高频率到最快那颗七成以上的
    else{errno=ENOENT;return -1;}if(o&&z){if(*z>8)*z=8;memcpy(o,&v,*z);}else if(z)*z=8;return 0;}
int sysctl(int *a,unsigned n,void *o,size_t *z,void *p,size_t q){errno=ENOENT;return -1;}int proc_pid_rusage(int p,int k,rusage_info_t *o){return -1;}
int _NSGetExecutablePath(char *b,uint32_t *n){const char *g=getenv("EXE_AT");if(!g)g="/proc/self/exe";if(strlen(g)>=*n)return -1;strcpy(b,g);return 0;}char ***w_argv(void){static char *v[]={(char*)"voyage",0},**p=v;return &p;}
// ---------- 文件 ----------
static int settle(const char *p){const int d=open(p,O_RDONLY|O_DIRECTORY|O_CLOEXEC);if(d<0)return -1;const int r=fsync(d);close(d);return r;}      // 目录里的名字也要落盘
int renamex_np(const char *a,const char *b,unsigned f){
    const int r=renameat2(AT_FDCWD,a,AT_FDCWD,b,f&RENAME_SWAP?RENAME_EXCHANGE:f&RENAME_EXCL?RENAME_NOREPLACE:0);if(!r){char p[PATH_MAX];strlcpy(p,b,sizeof p);char *s=strrchr(p,'/');if(s&&s>p){*s=0;settle(p);}}return r;}
int clonefile(const char *a,const char *b,int f){           // 安卓的盘不会“写时复制”，老实抄一份，抄完就落盘：存档拿它和旧的对调，不落盘的话断电以后剩一堆 0 字节的（虚拟机上碰到过）。目标已有就不抄，和苹果一样
    struct stat s;if(lstat(a,&s))return -1;if(S_ISDIR(s.st_mode)){if(mkdir(b,s.st_mode&07777))return -1;DIR *d=opendir(a);if(!d)return -1;int r=0;for(struct dirent *e;!r&&(e=readdir(d));)if(strcmp(e->d_name,".")&&strcmp(e->d_name,"..")){char p[PATH_MAX],q[PATH_MAX];snprintf(p,sizeof p,"%s/%s",a,e->d_name);snprintf(q,sizeof q,"%s/%s",b,e->d_name);r=clonefile(p,q,f);}closedir(d);return r?r:settle(b);}
    const int i=open(a,O_RDONLY|O_CLOEXEC);if(i<0)return -1;const int o=open(b,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,s.st_mode&07777);if(o<0){close(i);return -1;}int bad=0;static __thread char w[1<<16];for(ssize_t k;(k=read(i,w,sizeof w))&&!bad;){if(k<0){bad=errno!=EINTR;continue;}for(ssize_t n=0;n<k&&!bad;){const ssize_t q=write(o,w+n,(size_t)(k-n));if(q>0)n+=q;else bad=errno!=EINTR;}}
    if(!bad){struct timespec t[2]={s.st_atim,s.st_mtim};futimens(o,t);if(fsync(o))bad=1;}const int e=errno;close(i);if(close(o))bad=1;if(bad){unlink(b);errno=e;return -1;}return 0;}
int a_fcntl(int f,int k,...){va_list a;va_start(a,k);void *x=va_arg(a,void*);va_end(a);
    if(k==F_GETPATH){char p[64];snprintf(p,sizeof p,"/proc/self/fd/%d",f);const ssize_t n=readlink(p,x,PATH_MAX-1);if(n<0)return -1;((char*)x)[n]=0;return 0;}if(k==F_FULLFSYNC)return fsync(f);if(k==F_NOCACHE||k==F_RDAHEAD)return 0;
    if(k==F_PUNCHHOLE){const fpunchhole_t *h=x;return fallocate(f,FALLOC_FL_PUNCH_HOLE|FALLOC_FL_KEEP_SIZE,h->fp_offset,h->fp_length);}if(k==F_PREALLOCATE){fstore_t *s=x;if(fallocate(f,FALLOC_FL_KEEP_SIZE,0,s->fst_length))return -1;s->fst_bytesalloc=s->fst_length;return 0;}return fcntl(f,k,x);}
static int room(int e,const struct statvfs *v,struct statfs *s){if(e)return -1;memset(s,0,sizeof *s);s->f_bsize=(unsigned)v->f_frsize;s->f_bavail=v->f_bavail;s->f_blocks=v->f_blocks;s->f_flags=MNT_LOCAL;strcpy(s->f_fstypename,"f2fs");return 0;}int statfs(const char *p,struct statfs *s){struct statvfs v;return room(statvfs(p,&v),&v,s);}int fstatfs(int f,struct statfs *s){struct statvfs v;return room(fstatvfs(f,&v),&v,s);}
size_t a_confstr(int k,char *b,size_t n){const char *t=getenv("DM_TEMP");if(!t)t=getenv("TMPDIR");if(!t)return 0;if(b)snprintf(b,n,"%s/",t);return strlen(t)+2;}
// ---------- 字符串换编码：国标 ↔ UTF-8。表由 core.py 照 Python 的 gb18030 生成，系统的 C 库不带国标 ----------
extern const uint16_t a_gb[126*190];static uint16_t *back;      // 双字节区：首字节 81–FE、次字节 40–FE（没有 7F） → 统一码；back 反查
static void backUp(void){uint16_t *b=calloc(65536,2);for(int i=0;i<126*190;i++)if(a_gb[i]&&!b[a_gb[i]])b[a_gb[i]]=(uint16_t)(i+1);back=b;}static pthread_once_t backOnce=PTHREAD_ONCE_INIT;
#ifdef A_GAME                                            // 整个游戏：字符串归 port/gpu/fnd.mm 管，它只要“国标 ↔ UTF-16”这两步，名字和参数照 Windows 的（编码号 54936 国标、65001 UTF-8）
int MultiByteToWideChar(unsigned cp,unsigned long f,const char *s,int n,uint16_t *o,int max){int k=0;const uint8_t *p=(void*)s,*e=p+n;while(p<e){uint16_t u=0xfffd;if(*p<0x80)u=*p++;else if(e-p>1){const int h=p[0]-0x81,l=p[1]-0x40;if(h>=0&&h<126&&l>=0&&l<=0xbe&&l!=0x3f&&a_gb[h*190+(l>0x3f?l-1:l)])u=a_gb[h*190+(l>0x3f?l-1:l)];p+=2;}else p++;if(o){if(k>=max)return 0;o[k]=u;}k++;}return k;}
int WideCharToMultiByte(unsigned cp,unsigned long f,const uint16_t *s,int n,char *o,int max,const char *d,int *used){pthread_once(&backOnce,backUp);int k=0;for(int a=0;a<n;a++){const int i=s[a]<0x80?-1:back[s[a]]-1,w=i<0?1:2;if(o){if(k+w>max)return 0;if(w==1)o[k]=s[a]<0x80?(char)s[a]:'?';else{const int l=i%190;o[k]=(char)(0x81+i/190);o[k+1]=(char)(0x40+l+(l>=0x3f));}}k+=w;}return k;}
#endif
typedef struct{uint64_t tag;char s[];}Str;enum{TAG=0x53744331};
static size_t put8(char *o,uint32_t u){if(u<0x80){o[0]=(char)u;return 1;}if(u<0x800){o[0]=(char)(0xc0|u>>6);o[1]=(char)(0x80|(u&63));return 2;}o[0]=(char)(0xe0|u>>12);o[1]=(char)(0x80|(u>>6&63));o[2]=(char)(0x80|(u&63));return 3;}
CFStringRef CFStringCreateWithCString(CFAllocatorRef a,const char *s,uint32_t e){
    if(!s)return 0;const size_t n=strlen(s);Str *t=malloc(sizeof *t+3*n+1);t->tag=TAG;char *o=t->s;if(e==kCFStringEncodingUTF8){memcpy(o,s,n+1);return t;}
    for(const uint8_t *p=(void*)s;*p;){if(*p<0x80){*o++=(char)*p++;continue;}const int h=p[0]-0x81,l=p[1]-0x40;const uint16_t u=h>=0&&h<126&&l>=0&&l<=0xbe&&l!=0x3f?a_gb[h*190+(l>0x3f?l-1:l)]:0;if(!u){free(t);return 0;}o+=put8(o,u);p+=2;}*o=0;return t;}
Boolean CFStringGetCString(CFStringRef c,char *b,CFIndex n,uint32_t e){const Str *t=c;if(!t||t->tag!=TAG)return 0;if(e==kCFStringEncodingUTF8){if((CFIndex)strlen(t->s)>=n)return 0;strcpy(b,t->s);return 1;}pthread_once(&backOnce,backUp);char *o=b,*z=b+n-1;
    for(const uint8_t *p=(void*)t->s;*p;){if(*p<0x80){if(o>=z)return 0;*o++=(char)*p++;continue;}uint32_t u;if(*p<0xe0){u=(p[0]&31u)<<6|(p[1]&63u);p+=2;}else if(*p<0xf0){u=(p[0]&15u)<<12|(p[1]&63u)<<6|(p[2]&63u);p+=3;}else return 0;const int i=back[u]-1;if(i<0||o+2>z)return 0;*o++=(char)(0x81+i/190);const int l=i%190;*o++=(char)(0x40+l+(l>=0x3f));}*o=0;return 1;}
CFTypeID CFGetTypeID(CFTypeRef x){return x&&((const Str*)x)->tag==TAG;}void CFRelease(CFTypeRef x){Str *t=(void*)x;if(t&&t->tag==TAG){t->tag=0;free(t);}}
// ---------- 上游会写代码页、或只有苹果有的 ----------
int mergesort(void *b,size_t n,size_t z,int(*f)(const void*,const void*)){char *a=b,*t=malloc(n*z+1);if(!t)return -1;for(size_t w=1;w<n;w*=2){for(size_t i=0;i<n;i+=2*w){size_t l=i,m=i+w<n?i+w:n,r=m,e=i+2*w<n?i+2*w:n,k=i;while(l<m||r<e){const int left=l<m&&(r>=e||f(a+l*z,a+r*z)<=0);memcpy(t+k++*z,a+(left?l++:r++)*z,z);}}memcpy(a,t,n*z);}free(t);return 0;}
void w_threads(void){}int getdtablesize(void){return (int)sysconf(_SC_OPEN_MAX);}int open_dprotected_np(const char *p,int f,int c,int d,...){va_list a;va_start(a,d);const int m=f&O_CREAT?va_arg(a,int):0;va_end(a);return open(p,f,m);}
void probe_install(void){}void probe_atrace(uint64_t a,uint64_t n){}      // 调试探头要往代码里写断点，手机上不许
// ---------- 报错时说清在哪 ----------
#include <unwind.h>
struct Walk{void **t;int n,max,skip;};static _Unwind_Reason_Code step(struct _Unwind_Context *c,void *x){struct Walk *w=x;const uintptr_t p=_Unwind_GetIP(c);if(!p)return _URC_END_OF_STACK;if(w->skip>0)w->skip--;else if(w->n<w->max)w->t[w->n++]=(void*)p;else return _URC_END_OF_STACK;return _URC_NO_REASON;}
int a_stack(void **t,int max){struct Walk w={t,0,max,2};_Unwind_Backtrace(step,&w);return w.n;}void *a_base(void){Dl_info i;return dladdr((void*)a_base,&i)?i.dli_fbase:0;}
#ifdef A_GAME
unsigned short RtlCaptureStackBackTrace(unsigned long skip,unsigned long n,void **t,unsigned long *h){return (unsigned short)a_stack(t,(int)n);}void *GetModuleHandleW(const void *n){return a_base();}      // root.cpp 记“谁放掉的”时用
#endif
