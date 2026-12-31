// port/win/inc 里那些苹果接口在 Windows 上的实现。只收这款游戏无画面时走得到的；给诊断用的回“没有”，不许装作办成了
#define WIN32_LEAN_AND_MEAN
// 素材可能在资源包里，先问 pack.cpp。别的程序（对拍那几个）不带它
#include "pack.h"
#pragma weak pack_view
#pragma weak pack_ours
#pragma weak pack_stat
#pragma weak pack_list
#pragma weak pack_real
#pragma weak pack_route
#include <windows.h>
#include <psapi.h>
#include <errno.h>
#include <malloc.h>
#include <pthread.h>
#include <stdio.h>
#include <mmsystem.h>
#include "inc/apple.h"
#include "inc/CoreFoundation/CoreFoundation.h"
#include "inc/dirent.h"
#include "inc/sys/file.h"
#include "inc/sys/mman.h"
#include "inc/sys/mount.h"
#define NO(...) do{fprintf(stderr,"[Windows] " __VA_ARGS__);fputc('\n',stderr);}while(0)
// ---------- 时间：一律纳秒 ----------
static uint64_t ticks(void){static LARGE_INTEGER f;if(!f.QuadPart)QueryPerformanceFrequency(&f);LARGE_INTEGER t;QueryPerformanceCounter(&t);return (uint64_t)(t.QuadPart/f.QuadPart)*1000000000ull+(uint64_t)(t.QuadPart%f.QuadPart)*1000000000ull/f.QuadPart;}
// 和苹果芯片一样：一秒 2400 万下，一下 125/3 纳秒。页面里几十处照这个数写死了换算（/24e6），给纳秒的话提示条、淡入、仪式全快四十多倍
uint64_t port_ns(void){return ticks();}uint64_t mach_absolute_time(void){return ticks()/125*3+ticks()%125*3/125;}uint64_t mach_continuous_time(void){return mach_absolute_time();}kern_return_t mach_timebase_info(mach_timebase_info_t t){t->numer=125;t->denom=3;return 0;}
static uint64_t ft(FILETIME a){return ((uint64_t)a.dwHighDateTime<<32|a.dwLowDateTime)*100;}
uint64_t clock_gettime_nsec_np(int id){
    FILETIME a,b,k,u;if(id==CLOCK_REALTIME){GetSystemTimePreciseAsFileTime(&a);return ft(a)-11644473600000000000ull;}
    if(id==CLOCK_PROCESS_CPUTIME_ID||id==CLOCK_THREAD_CPUTIME_ID){if(id==CLOCK_PROCESS_CPUTIME_ID)GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u);else GetThreadTimes(GetCurrentThread(),&a,&b,&k,&u);return ft(k)+ft(u);}
    return ticks();
}
static void nap(uint64_t ns){                              // 系统的 Sleep 只有毫秒级，还常常睡过头；用高精度计时器
    static __thread HANDLE h;if(ns==~0ull){if(h)CloseHandle(h);h=0;return;}if(!h)h=CreateWaitableTimerExW(0,0,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,TIMER_ALL_ACCESS);LARGE_INTEGER d;d.QuadPart=-(LONGLONG)(ns/100);if(!d.QuadPart){SwitchToThread();return;}if(h&&SetWaitableTimer(h,&d,0,0,0,0))WaitForSingleObject(h,INFINITE);else Sleep((DWORD)(ns/1000000)+1);
}
kern_return_t mach_wait_until(uint64_t t){const uint64_t n=mach_absolute_time();if(t>n)nap((t-n)*125/3);return 0;}
int w_usleep(unsigned long long us){nap(us*1000);return 0;}int w_nanosleep(const struct timespec *t,struct timespec *left){nap((uint64_t)t->tv_sec*1000000000ull+(uint64_t)t->tv_nsec);if(left)left->tv_sec=0,left->tv_nsec=0;return 0;}void Sleep_(int ms){Sleep((DWORD)ms);}
// ---------- 线程槽：一条线程一排 ----------
enum{KEYS=512};static void(*gone[KEYS])(void*);static _Atomic int nKey;static __thread void *slot[KEYS];static pthread_key_t bye;static pthread_once_t byeOnce=PTHREAD_ONCE_INIT;static __thread int minded;
static void sweep(void *x){for(int k=0;k<4;k++){int any=0;for(int i=1;i<KEYS;i++)if(slot[i]&&gone[i]){void *p=slot[i];slot[i]=0;gone[i](p);any=1;}if(!any)break;}}
static void byeMake(void){pthread_key_create(&bye,sweep);}
int w_key_create(w_key_t *k,void(*f)(void*)){const int i=++nKey;if(i>=KEYS)return EAGAIN;gone[i]=f;*k=(w_key_t)i;return 0;}int w_key_delete(w_key_t k){gone[k]=0;return 0;}
int w_setspecific(w_key_t k,const void *v){if(!minded){minded=1;pthread_once(&byeOnce,byeMake);pthread_setspecific(bye,(void*)1);}slot[k]=(void*)v;return 0;}void *w_getspecific(w_key_t k){return slot[k];}
void *w_tsd(void){return slot;}
// ---------- mach：线程和内存 ----------
mach_port_t mach_task_self(void){return 1;}mach_port_t mach_thread_self(void){return GetCurrentThreadId();}kern_return_t mach_port_deallocate(mach_port_t t,mach_port_t p){return 0;}
mach_port_t pthread_mach_thread_np(pthread_t t){HANDLE h=pthread_gethandle(t);return h?GetThreadId(h):0;}
static HANDLE th(mach_port_t t){return OpenThread(THREAD_ALL_ACCESS,0,t);}
kern_return_t vm_read_overwrite(mach_port_t t,vm_address_t a,vm_size_t n,vm_address_t to,vm_size_t *got){SIZE_T k=0;const BOOL ok=ReadProcessMemory(GetCurrentProcess(),(void*)a,(void*)to,n,&k);if(got)*got=k;return ok?0:KERN_INVALID_ADDRESS;}
kern_return_t vm_write(mach_port_t t,vm_address_t a,vm_offset_t from,mach_msg_type_number_t n){SIZE_T k;return WriteProcessMemory(GetCurrentProcess(),(void*)a,(void*)from,n,&k)?0:KERN_INVALID_ADDRESS;}
kern_return_t vm_allocate(mach_port_t t,vm_address_t *a,vm_size_t n,int f){void *p=mmap((void*)*a,n,3,MAP_PRIVATE|MAP_ANON|(f&VM_FLAGS_ANYWHERE?0:MAP_FIXED),-1,0);if(p==MAP_FAILED)return KERN_FAILURE;*a=(vm_address_t)p;return 0;}
kern_return_t vm_deallocate(mach_port_t t,vm_address_t a,vm_size_t n){return munmap((void*)a,n)?KERN_FAILURE:0;}kern_return_t vm_protect(mach_port_t t,vm_address_t a,vm_size_t n,boolean_t max,vm_prot_t p){return max?0:mprotect((void*)a,n,p&7)?KERN_FAILURE:0;}
kern_return_t vm_remap(mach_port_t t,vm_address_t *a,vm_size_t n,vm_address_t m,int f,mach_port_t s,vm_address_t from,boolean_t copy,vm_prot_t *c,vm_prot_t *x,vm_inherit_t i){NO("同一块内存映射到两处，还没做（%#llx，%llu 字节）",from,n);return KERN_FAILURE;}
kern_return_t vm_region_64(mach_port_t t,vm_address_t *a,vm_size_t *n,int f,vm_region_info_t i,mach_msg_type_number_t *k,mach_port_t *o){
    MEMORY_BASIC_INFORMATION q;char *p=(char*)*a;do{if(!VirtualQuery(p,&q,sizeof q))return KERN_INVALID_ADDRESS;p=(char*)q.BaseAddress+q.RegionSize;}while(q.State==MEM_FREE);*a=(vm_address_t)q.BaseAddress;*n=q.RegionSize;vm_region_basic_info_data_64_t *b=(void*)i;memset(b,0,sizeof *b);
    const DWORD r=q.State==MEM_COMMIT?q.Protect&255:0;b->protection=r&(PAGE_READWRITE|PAGE_WRITECOPY)?3:r&PAGE_READONLY?1:r&PAGE_EXECUTE_READ?5:r&(PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)?7:0;b->max_protection=7;return 0;}
kern_return_t thread_suspend(mach_port_t t){HANDLE h=th(t);const DWORD r=h?SuspendThread(h):~0u;if(h)CloseHandle(h);return r==~0u?KERN_FAILURE:0;}kern_return_t thread_resume(mach_port_t t){HANDLE h=th(t);const DWORD r=h?ResumeThread(h):~0u;if(h)CloseHandle(h);return r==~0u?KERN_FAILURE:0;}
static void regs(const CONTEXT *c,x86_thread_state64_t *s){memset(s,0,sizeof *s);s->__rax=c->Rax;s->__rbx=c->Rbx;s->__rcx=c->Rcx;s->__rdx=c->Rdx;s->__rdi=c->Rdi;s->__rsi=c->Rsi;s->__rbp=c->Rbp;s->__rsp=c->Rsp;s->__r8=c->R8;s->__r9=c->R9;s->__r10=c->R10;s->__r11=c->R11;s->__r12=c->R12;s->__r13=c->R13;s->__r14=c->R14;s->__r15=c->R15;s->__rip=c->Rip;s->__rflags=c->EFlags;}
kern_return_t thread_get_state(mach_port_t t,int f,thread_state_t s,mach_msg_type_number_t *n){HANDLE h=th(t);CONTEXT c;c.ContextFlags=CONTEXT_CONTROL|CONTEXT_INTEGER;const BOOL ok=h&&GetThreadContext(h,&c);if(h)CloseHandle(h);if(!ok)return KERN_FAILURE;regs(&c,(void*)s);return 0;}
kern_return_t task_threads(mach_port_t t,thread_act_array_t *a,mach_msg_type_number_t *n){*n=0;return KERN_FAILURE;}
kern_return_t thread_info(mach_port_t t,int f,thread_info_t o,mach_msg_type_number_t *n){
    if(f==THREAD_IDENTIFIER_INFO){((thread_identifier_info_data_t*)o)->thread_id=t;return 0;}HANDLE h=th(t);FILETIME a,b,k,u;const BOOL ok=h&&GetThreadTimes(h,&a,&b,&k,&u);if(h)CloseHandle(h);if(!ok)return KERN_FAILURE;const uint64_t K=ft(k)/1000,U=ft(u)/1000;
    if(f==THREAD_BASIC_INFO){thread_basic_info_data_t *i=(void*)o;memset(i,0,sizeof *i);i->user_time=(time_value_t){(int)(U/1000000),(int)(U%1000000)};i->system_time=(time_value_t){(int)(K/1000000),(int)(K%1000000)};i->run_state=TH_STATE_RUNNING;return 0;}
    if(f==THREAD_EXTENDED_INFO){thread_extended_info_data_t *i=(void*)o;memset(i,0,sizeof *i);i->pth_user_time=U*1000;i->pth_system_time=K*1000;i->pth_run_state=TH_STATE_RUNNING;return 0;}return KERN_FAILURE;}
kern_return_t task_info(mach_port_t t,int f,task_info_t o,mach_msg_type_number_t *n){PROCESS_MEMORY_COUNTERS_EX m={sizeof m};if(!K32GetProcessMemoryInfo(GetCurrentProcess(),(void*)&m,sizeof m))return KERN_FAILURE;
    if(f==TASK_VM_INFO){task_vm_info_data_t *i=(void*)o;memset(i,0,sizeof *i);i->resident_size=i->phys_footprint=i->internal=m.WorkingSetSize;i->virtual_size=m.PrivateUsage;return 0;}if(f==MACH_TASK_BASIC_INFO){mach_task_basic_info_data_t *i=(void*)o;i->virtual_size=m.PrivateUsage;i->resident_size=m.WorkingSetSize;i->resident_size_max=m.PeakWorkingSetSize;return 0;}return KERN_FAILURE;}
kern_return_t thread_policy_set(mach_port_t t,int f,thread_policy_t p,mach_msg_type_number_t n){return 0;}kern_return_t thread_policy_get(mach_port_t t,int f,thread_policy_t p,mach_msg_type_number_t *n,boolean_t *d){return KERN_FAILURE;}
void sys_icache_invalidate(void *p,size_t n){FlushInstructionCache(GetCurrentProcess(),p,n);}
int mincore(const void *p,size_t n,char *v){for(size_t i=0;i<(n+4095)/4096;i++){MEMORY_BASIC_INFORMATION q;v[i]=VirtualQuery((char*)p+i*4096,&q,sizeof q)&&q.State==MEM_COMMIT?5:0;}return 0;}
// ---------- pthread 多出来的 ----------
int pthread_setname_1(const char *n){wchar_t w[128];if(MultiByteToWideChar(CP_UTF8,0,n,-1,w,128))SetThreadDescription(GetCurrentThread(),w);return 0;}int pthread_threadid_1(uint64_t t,uint64_t *o){*o=t?pthread_mach_thread_np((pthread_t)t):GetCurrentThreadId();return 0;}
int pthread_set_qos_class_self_np(qos_class_t c,int r){return 0;}int pthread_get_qos_class_np(pthread_t t,qos_class_t *c,int *r){if(c)*c=QOS_CLASS_DEFAULT;if(r)*r=0;return 0;}int pthread_attr_set_qos_class_np(pthread_attr_t *a,qos_class_t c,int r){return 0;}pthread_override_t pthread_override_qos_class_start_np(pthread_t t,qos_class_t c,int r){return (void*)1;}int pthread_override_qos_class_end_np(pthread_override_t o){return 0;}qos_class_t qos_class_self(void){return QOS_CLASS_DEFAULT;}
void *pthread_get_stackaddr_np(pthread_t t){ULONG_PTR lo,hi;GetCurrentThreadStackLimits(&lo,&hi);return (void*)hi;}size_t pthread_get_stacksize_np(pthread_t t){ULONG_PTR lo,hi;GetCurrentThreadStackLimits(&lo,&hi);return hi-lo;}void pthread_jit_write_protect_np(int on){}int pthread_main_np(void){static DWORD first;if(!first)first=GetCurrentThreadId();return first==GetCurrentThreadId();}
void os_unfair_lock_lock(os_unfair_lock_t l){if(!InterlockedCompareExchange(&l->v,1,0))return;while(InterlockedExchange(&l->v,2)){LONG two=2;WaitOnAddress(&l->v,&two,4,INFINITE);}}void os_unfair_lock_unlock(os_unfair_lock_t l){if(InterlockedExchange(&l->v,0)==2)WakeByAddressSingle((void*)&l->v);}bool os_unfair_lock_trylock(os_unfair_lock_t l){return !InterlockedCompareExchange(&l->v,1,0);}
size_t os_proc_available_memory(void){MEMORYSTATUSEX m={sizeof m};GlobalMemoryStatusEx(&m);return m.ullAvailPhys;}
// ---------- 块：编译器只管生成，拷贝和放掉要自己管 ----------
typedef struct{unsigned long res,size;void(*copy)(void*,const void*);void(*drop)(const void*);}Desc;typedef struct{void *isa;int flags,res;void(*invoke)(void*,...);Desc *d;}Block;typedef struct Ref{void *isa;struct Ref *to;int flags,size;void(*keep)(struct Ref*,struct Ref*);void(*drop)(struct Ref*);}Ref;
#ifdef PORT_OBJC                                            // 带 Objective-C 运行库的，用它那一套
void *_Block_copy(const void*);void _Block_release(const void*);
#else
void *_NSConcreteStackBlock[32],*_NSConcreteGlobalBlock[32],*_NSConcreteMallocBlock[32];enum{COUNT=0xfffe,HEAP=1<<24,HELPS=1<<25,GLOBAL=1<<28};
void *_Block_copy(const void *a){Block *b=(void*)a;if(!b||b->flags&GLOBAL)return b;if(b->flags&HEAP){InterlockedExchangeAdd((volatile LONG*)&b->flags,2);return b;}Block *n=malloc(b->d->size);memcpy(n,b,b->d->size);n->flags=(b->flags&~COUNT)|HEAP|2;n->isa=_NSConcreteMallocBlock;if(n->flags&HELPS)n->d->copy(n,b);return n;}
void _Block_release(const void *a){Block *b=(void*)a;if(!b||!(b->flags&HEAP))return;if((InterlockedExchangeAdd((volatile LONG*)&b->flags,-2)&COUNT)==2){if(b->flags&HELPS)b->d->drop(b);free(b);}}
void _Block_object_assign(void *to,const void *from,int how){
    if((how&15)==8){Ref *s=((Ref*)from)->to;if(!(s->flags&HEAP)){Ref *n=malloc(s->size);memcpy(n,s,s->size);n->flags=(s->flags&~COUNT)|HEAP|4;n->to=n;s->to=n;if(n->flags&HELPS)s->keep(n,s);s=n;}else InterlockedExchangeAdd((volatile LONG*)&s->flags,2);*(void**)to=s;}
    else if((how&15)==7)*(void**)to=_Block_copy(from);else *(const void**)to=from;}
void _Block_object_dispose(const void *a,int how){if((how&15)==8){Ref *r=((Ref*)a)->to;if(r->flags&HEAP&&(InterlockedExchangeAdd((volatile LONG*)&r->flags,-2)&COUNT)==2){if(r->flags&HELPS)r->drop(r);free(r);}}else if((how&15)==7)_Block_release(a);}
#endif
// ---------- 派发队列 ----------
typedef struct Job{struct Job *next;void *ctx;dispatch_function_t f;uint64_t at;struct Dt *src;}Job;struct Dq{SRWLOCK l;CONDITION_VARIABLE c;Job *head,**tail;int width,idle,threads,left;};static struct Dq pool={.width=64},mainq={.width=1};
static DWORD WINAPI work(void *p);static void *workP(void *p){work(p);return 0;}
static HANDLE mainBell;      // 有窗口时主队列归主线程办：来活只敲一下
static void post(struct Dq *q,Job *j){j->next=0;if(q==&mainq&&mainBell){AcquireSRWLockExclusive(&q->l);if(!q->tail)q->tail=&q->head;*q->tail=j;q->tail=&j->next;ReleaseSRWLockExclusive(&q->l);SetEvent(mainBell);return;}AcquireSRWLockExclusive(&q->l);if(!q->tail)q->tail=&q->head;*q->tail=j;q->tail=&j->next;q->left++;const int more=q->left>q->idle&&q->threads<q->width;if(more)q->threads++;ReleaseSRWLockExclusive(&q->l);if(more){pthread_t t;pthread_attr_t a;pthread_attr_init(&a);pthread_attr_setstacksize(&a,8<<20);if(!pthread_create(&t,&a,workP,q))pthread_detach(t);else NO("起不了干活的线程");}else WakeConditionVariable(&q->c);}
static __thread struct Dq *mine;
#ifdef PORT_OBJC
void *objc_autoreleasePoolPush(void);void objc_autoreleasePoolPop(void*);      // 每件活自带一个释放池，不然线程常驻，放不掉
#define POOL for(void *p_=objc_autoreleasePoolPush(),*o_=&p_;o_;objc_autoreleasePoolPop(p_),o_=0)
#else
#define POOL
#endif
// 闲五秒就收摊，来活再起。队列没人来放（dispatch_release 是空的），线程常驻的话造一条队列漏一条线程、八兆栈：群战每场造几条，打一刻钟多占三个 G
static DWORD WINAPI work(void *p){struct Dq *q=mine=p;for(;;){AcquireSRWLockExclusive(&q->l);while(!q->head){q->idle++;const BOOL rung=SleepConditionVariableSRW(&q->c,&q->l,5000,0);q->idle--;if(!rung&&!q->head){q->threads--;ReleaseSRWLockExclusive(&q->l);nap(~0ull);return 0;}}Job *j=q->head;q->head=j->next;q->left--;if(!q->head)q->tail=&q->head;ReleaseSRWLockExclusive(&q->l);POOL{j->f(j->ctx);}free(j);}}
void dispatch_main_wake(HANDLE e){mainBell=e;mine=&mainq;}
bool dispatch_main_drain(void){struct Dq *q=&mainq;AcquireSRWLockExclusive(&q->l);Job *j=q->head,*last=0;q->head=0;q->left=0;q->tail=&q->head;ReleaseSRWLockExclusive(&q->l);if(!j)return false;while(j){Job *n=j->next;POOL{j->f(j->ctx);}free(j);j=n;}(void)last;return true;}      // 只办这会儿排着的；办的当中新来的留到下一轮，免得占住不放
static Job *job(void *x,dispatch_function_t f){Job *j=calloc(1,sizeof *j);j->ctx=x;j->f=f;return j;}
dispatch_queue_t dispatch_get_global_queue(intptr_t k,uintptr_t f){return &pool;}dispatch_queue_t dispatch_get_main_queue(void){return &mainq;}dispatch_queue_attr_t dispatch_queue_attr_make_with_qos_class(dispatch_queue_attr_t a,int c,int r){return a;}
dispatch_queue_t dispatch_queue_create(const char *n,dispatch_queue_attr_t a){struct Dq *q=calloc(1,sizeof *q);q->width=a?16:1;return q;}
void dispatch_async_f(dispatch_queue_t q,void *x,dispatch_function_t f){post(q?q:&pool,job(x,f));}
typedef struct{void *x;dispatch_function_t f;HANDLE e;}Sync;static void syncRun(void *p){Sync *s=p;s->f(s->x);SetEvent(s->e);}
void dispatch_sync_f(dispatch_queue_t q,void *x,dispatch_function_t f){if(q==&pool||q==mine||q->width>1){f(x);return;}Sync s={x,f,CreateEventW(0,0,0,0)};dispatch_async_f(q,&s,syncRun);WaitForSingleObject(s.e,INFINITE);CloseHandle(s.e);}
dispatch_time_t dispatch_time(dispatch_time_t t,int64_t d){if(t==DISPATCH_TIME_FOREVER)return t;return (t?t:ticks())+(uint64_t)d;}
struct Dt{uint64_t at,every;dispatch_queue_t q;dispatch_function_t f;void *x;int on,dead,timer;};                  // 定时的都归一条线程管
typedef struct Late{struct Late *next;uint64_t at;dispatch_queue_t q;void *x;dispatch_function_t f;struct Dt *s;}Late;static Late *late;static SRWLOCK lateL;static CONDITION_VARIABLE lateC;
static void fire(void *p){struct Dt *s=p;if(!s->dead&&s->on&&s->f)s->f(s->x);}
static void *clockwork(void *p){timeBeginPeriod(1);AcquireSRWLockExclusive(&lateL);for(;;){
    const uint64_t n=ticks();uint64_t soon=~0ull;for(Late **k=&late;*k;){Late *l=*k;if(l->at<=n){if(!l->s||!l->s->dead)dispatch_async_f(l->q,l->s?(void*)l->s:l->x,l->s?fire:l->f);if(l->s&&l->s->every&&!l->s->dead){l->at+=l->s->every;if(l->at<n)l->at=n+l->s->every;if(l->at<soon)soon=l->at;k=&l->next;}else{*k=l->next;free(l);}}else{if(l->at<soon)soon=l->at;k=&l->next;}}
    SleepConditionVariableSRW(&lateC,&lateL,soon==~0ull?INFINITE:(DWORD)((soon-n)/1000000+1),0);}}
static void later(uint64_t at,dispatch_queue_t q,void *x,dispatch_function_t f,struct Dt *s){static volatile LONG up;if(!InterlockedExchange(&up,1)){pthread_t t;pthread_create(&t,0,clockwork,0);pthread_detach(t);}Late *l=calloc(1,sizeof *l);*l=(Late){0,at,q,x,f,s};AcquireSRWLockExclusive(&lateL);l->next=late;late=l;ReleaseSRWLockExclusive(&lateL);WakeConditionVariable(&lateC);}
void dispatch_after_f(dispatch_time_t t,dispatch_queue_t q,void *x,dispatch_function_t f){later(t?t:ticks(),q,x,f,0);}
void dispatch_once_f(dispatch_once_t *o,void *x,dispatch_function_t f){volatile LONG *v=(void*)o;if(*v==2)return;if(!InterlockedCompareExchange(v,1,0)){f(x);InterlockedExchange(v,2);WakeByAddressAll((void*)v);return;}while(*v!=2){LONG one=1;WaitOnAddress(v,&one,4,INFINITE);}}
struct Ds{SRWLOCK l;CONDITION_VARIABLE c;intptr_t n;int waits;};dispatch_semaphore_t dispatch_semaphore_create(intptr_t n){struct Ds *s=calloc(1,sizeof *s);s->n=n;return s;}      // 没人来放，所以不占系统句柄
intptr_t dispatch_semaphore_signal(dispatch_semaphore_t s){AcquireSRWLockExclusive(&s->l);s->n++;const intptr_t w=s->waits>0;ReleaseSRWLockExclusive(&s->l);if(w)WakeConditionVariable(&s->c);return w;}
intptr_t dispatch_semaphore_wait(dispatch_semaphore_t s,dispatch_time_t t){AcquireSRWLockExclusive(&s->l);s->waits++;while(s->n<=0){DWORD ms=INFINITE;if(t!=DISPATCH_TIME_FOREVER){const uint64_t n=ticks();if(t<=n)break;ms=(DWORD)((t-n+999999)/1000000);}SleepConditionVariableSRW(&s->c,&s->l,ms,0);}s->waits--;const intptr_t ok=s->n>0;if(ok)s->n--;ReleaseSRWLockExclusive(&s->l);return !ok;}
dispatch_source_t dispatch_source_create(dispatch_source_type_t k,uintptr_t h,uintptr_t m,dispatch_queue_t q){struct Dt *s=calloc(1,sizeof *s);s->q=q?q:&pool;s->timer=k==DISPATCH_SOURCE_TYPE_TIMER;return s;}void dispatch_source_set_timer(dispatch_source_t s,dispatch_time_t t,uint64_t every,uint64_t slack){s->at=t?t:ticks();s->every=every==~0ull?0:every;if(s->on&&s->timer)later(s->at,s->q,0,0,s);}
void dispatch_source_set_event_handler_f(dispatch_source_t s,dispatch_function_t f){s->f=f;}uintptr_t dispatch_source_get_data(dispatch_source_t s){return 1;}void dispatch_source_cancel(dispatch_source_t s){s->dead=1;}void dispatch_set_context(void *s,void *x){((struct Dt*)s)->x=x;}void dispatch_resume(void *p){struct Dt *s=p;if(!s->on){s->on=1;if(s->timer&&s->at)later(s->at,s->q,0,0,s);}}void dispatch_release(void *p){}void dispatch_retain(void *p){}      // 只有几个，开着就不收
static void callB(void *b){((Block*)b)->invoke(b);}static void callFree(void *b){((Block*)b)->invoke(b);_Block_release(b);}
#if __BLOCKS__
static __thread int(^sortBy)(const void*,const void*);static int sortGo(const void *a,const void *b){return sortBy(a,b);}void qsort_b(void *p,size_t n,size_t z,int(^f)(const void*,const void*)){int(^was)(const void*,const void*)=sortBy;sortBy=f;qsort(p,n,z,sortGo);sortBy=was;}
struct Dg{volatile LONG n;SRWLOCK l;CONDITION_VARIABLE c;};typedef struct{dispatch_group_t g;void *b;}GJob;
dispatch_group_t dispatch_group_create(void){return calloc(1,sizeof(struct Dg));}void dispatch_group_enter(dispatch_group_t g){AcquireSRWLockExclusive(&g->l);g->n++;ReleaseSRWLockExclusive(&g->l);}void dispatch_group_leave(dispatch_group_t g){AcquireSRWLockExclusive(&g->l);const int last=!--g->n;ReleaseSRWLockExclusive(&g->l);if(last)WakeAllConditionVariable(&g->c);}
static void groupRun(void *p){GJob j=*(GJob*)p;free(p);callFree(j.b);dispatch_group_leave(j.g);}void dispatch_group_async(dispatch_group_t g,dispatch_queue_t q,dispatch_block_t b){dispatch_group_enter(g);GJob *j=malloc(sizeof *j);j->g=g;j->b=_Block_copy((void*)b);dispatch_async_f(q,j,groupRun);}
intptr_t dispatch_group_wait(dispatch_group_t g,dispatch_time_t t){const int ever=t==DISPATCH_TIME_FOREVER;int late=0;AcquireSRWLockExclusive(&g->l);while(g->n&&!late){DWORD ms=INFINITE;if(!ever){const uint64_t n=ticks();if(t<=n){late=1;break;}ms=(DWORD)((t-n+999999)/1000000);}SleepConditionVariableSRW(&g->c,&g->l,ms,0);}const intptr_t r=g->n!=0;ReleaseSRWLockExclusive(&g->l);return r;}
void dispatch_async(dispatch_queue_t q,dispatch_block_t b){dispatch_async_f(q,_Block_copy((void*)b),callFree);}void dispatch_sync(dispatch_queue_t q,dispatch_block_t b){dispatch_sync_f(q,(void*)b,callB);}void dispatch_after(dispatch_time_t t,dispatch_queue_t q,dispatch_block_t b){dispatch_after_f(t,q,_Block_copy((void*)b),callFree);}void dispatch_once(dispatch_once_t *o,dispatch_block_t b){dispatch_once_f(o,(void*)b,callB);}void dispatch_source_set_event_handler(dispatch_source_t s,dispatch_block_t b){s->x=_Block_copy((void*)b);s->f=callB;}
typedef struct{volatile LONG64 next,done,refs;size_t n;void(^b)(size_t);HANDLE e;}Apply;static void applyRun(void *p){Apply *a=p;for(;;){const LONG64 i=InterlockedIncrement64(&a->next)-1;if(i>=(LONG64)a->n)break;a->b((size_t)i);if(InterlockedIncrement64(&a->done)==(LONG64)a->n)SetEvent(a->e);}if(!InterlockedDecrement64(&a->refs)){CloseHandle(a->e);free(a);}}
void dispatch_apply(size_t n,dispatch_queue_t q,void(^b)(size_t)){if(!n)return;if(n==1){b(0);return;}int k=n<8?(int)n:8;Apply *a=calloc(1,sizeof *a);a->n=n;a->b=b;a->refs=k+1;a->e=CreateEventW(0,1,0,0);HANDLE e=a->e;for(int i=1;i<k;i++)dispatch_async_f(&pool,a,applyRun);applyRun(a);WaitForSingleObject(e,INFINITE);if(!InterlockedDecrement64(&a->refs)){CloseHandle(a->e);free(a);}}      // 自己也动手，没轮上的帮手来晚了直接走
#endif
// ---------- 登记表、符号、系统信息 ----------
uint8_t *getsectiondata(const struct mach_header_64 *m,const char *seg,const char *name,unsigned long long *n){
    extern IMAGE_DOS_HEADER __ImageBase;uint8_t *b=(void*)&__ImageBase;const IMAGE_NT_HEADERS64 *h=(void*)(b+__ImageBase.e_lfanew);const IMAGE_SECTION_HEADER *s=IMAGE_FIRST_SECTION(h);if(n)*n=0;
    if(strlen(name)<=8)for(int i=0;i<h->FileHeader.NumberOfSections;i++)if(!strncmp((const char*)s[i].Name,name,8)){if(n)*n=s[i].Misc.VirtualSize;return b+s[i].VirtualAddress;}return 0;}
// 程序里没有符号表，报“哪个文件＋偏移”，再用 port/gpu/sym.sh 换成函数名
int dladdr(const void *p,Dl_info *i){memset(i,0,sizeof *i);static __thread char n[300];HMODULE m=0;if(!GetModuleHandleExA(6,(const char*)p,&m)||!m||!GetModuleFileNameA(m,n,sizeof n))return 0;const char *z=strrchr(n,92);i->dli_fname=z?z+1:n;i->dli_fbase=m;return 1;}void *dlsym(void *h,const char *n){return 0;}void *dlopen(const char *p,int f){return 0;}int dlclose(void *h){return -1;}char *dlerror(void){return "Windows 上没有";}
int sysctlbyname(const char *n,void *o,size_t *z,void *a,size_t b){uint64_t v;SYSTEM_INFO s;GetSystemInfo(&s);MEMORYSTATUSEX m={sizeof m};GlobalMemoryStatusEx(&m);if(!strcmp(n,"hw.memsize"))v=m.ullTotalPhys;else if(!strcmp(n,"hw.ncpu")||!strcmp(n,"hw.logicalcpu")||!strcmp(n,"hw.physicalcpu")||!strcmp(n,"hw.perflevel0.logicalcpu"))v=s.dwNumberOfProcessors;else{errno=ENOENT;return -1;}if(o&&z){if(*z>8)*z=8;memcpy(o,&v,*z);}else if(z)*z=8;return 0;}
int sysctl(int *a,unsigned n,void *o,size_t *z,void *p,size_t q){errno=ENOENT;return -1;}int proc_pid_rusage(int p,int k,rusage_info_t *o){return -1;}int _NSGetExecutablePath(char *b,uint32_t *n){wchar_t w[1024];const wchar_t *g=_wgetenv(L"EXE_AT");if(g)wcsncpy(w,g,1023),w[1023]=0;else GetModuleFileNameW(0,w,1024);      /* EXE_AT：整个游戏的程序放在文件夹最外头，素材在 game/ 里，当自己在素材那边 */
 return WideCharToMultiByte(CP_UTF8,0,w,-1,b,(int)*n,0,0)?0:-1;}char ***w_argv(void){return &__argv;}
long sysconf(int k){SYSTEM_INFO s;GetSystemInfo(&s);return k==30?4096:k==84?(long)s.dwNumberOfProcessors:-1;}int setenv(const char *n,const char *v,int over){if(!over&&getenv(n))return 0;return _putenv_s(n,v);}int unsetenv(const char *n){return _putenv_s(n,"");}
uint32_t arc4random(void){unsigned v;rand_s(&v);return v;}uint32_t arc4random_uniform(uint32_t n){return n?arc4random()%n:0;}void arc4random_buf(void *p,size_t n){for(size_t i=0;i<n;i++)((uint8_t*)p)[i]=(uint8_t)arc4random();}
// ---------- 散列 ----------
typedef struct{uint32_t h[8];uint64_t n;uint8_t b[64];}Sha;static const uint32_t K_[64]={0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
#define R(x,n) ((x)>>(n)|(x)<<(32-(n)))
static void shaB(Sha *s,const uint8_t *p){uint32_t w[64],v[8];for(int i=0;i<16;i++)w[i]=(uint32_t)p[4*i]<<24|p[4*i+1]<<16|p[4*i+2]<<8|p[4*i+3];for(int i=16;i<64;i++)w[i]=w[i-16]+w[i-7]+(R(w[i-15],7)^R(w[i-15],18)^w[i-15]>>3)+(R(w[i-2],17)^R(w[i-2],19)^w[i-2]>>10);memcpy(v,s->h,32);
    for(int i=0;i<64;i++){const uint32_t a=v[7]+(R(v[4],6)^R(v[4],11)^R(v[4],25))+((v[4]&v[5])^(~v[4]&v[6]))+K_[i]+w[i],b=(R(v[0],2)^R(v[0],13)^R(v[0],22))+((v[0]&v[1])^(v[0]&v[2])^(v[1]&v[2]));memmove(v+1,v,28);v[4]+=a;v[0]=a+b;}for(int i=0;i<8;i++)s->h[i]+=v[i];}
int CC_SHA256_Init(CC_SHA256_CTX *c){Sha *s=calloc(1,sizeof *s);static const uint32_t H[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};memcpy(s->h,H,32);c->h=s;return 1;}int CC_SHA256_Update(CC_SHA256_CTX *c,const void *p,CC_LONG n){Sha *s=c->h;const uint8_t *q=p;while(n){const unsigned at=s->n&63,k=64-at<n?64-at:n;memcpy(s->b+at,q,k);s->n+=k;q+=k;n-=k;if(!(s->n&63))shaB(s,s->b);}return 1;}
int CC_SHA256_Final(unsigned char *o,CC_SHA256_CTX *c){Sha *s=c->h;const uint64_t bits=s->n*8;uint8_t one=0x80,z=0;CC_SHA256_Update(c,&one,1);while((s->n&63)!=56)CC_SHA256_Update(c,&z,1);uint8_t t[8];for(int i=0;i<8;i++)t[i]=(uint8_t)(bits>>(56-8*i));CC_SHA256_Update(c,t,8);for(int i=0;i<32;i++)o[i]=(uint8_t)(s->h[i/4]>>(24-8*(i%4)));free(s);c->h=0;return 1;}unsigned char *CC_SHA256(const void *p,CC_LONG n,unsigned char *o){CC_SHA256_CTX c;CC_SHA256_Init(&c);CC_SHA256_Update(&c,p,n);CC_SHA256_Final(o,&c);return o;}
// ---------- 字符串换编码 ----------
#include <uchar.h>
#include "gb.inc"
typedef struct{uint64_t tag;int n;wchar_t w[];}Str;enum{TAG=0x53744331};
CFStringRef CFStringCreateWithCString(CFAllocatorRef a,const char *s,uint32_t e){const int n=s?gb_wide(e,e==54936||e==65001?MB_ERR_INVALID_CHARS:0,s,-1,0,0):0;if(!n)return 0;Str *t=malloc(sizeof *t+2*n);t->tag=TAG;t->n=n;gb_wide(e,0,s,-1,t->w,n);return t;}
Boolean CFStringGetCString(CFStringRef s,char *b,CFIndex n,uint32_t e){const Str *t=s;if(!t||t->tag!=TAG)return 0;const int k=gb_bytes(e,0,t->w,t->n,0,0,0,0);if(!k||k>n)return 0;return gb_bytes(e,0,t->w,t->n,b,(int)n,0,0)>0;}CFTypeID CFGetTypeID(CFTypeRef x){return x&&((const Str*)x)->tag==TAG;}void CFRelease(CFTypeRef x){Str *t=(void*)x;if(t&&t->tag==TAG){t->tag=0;free(t);}}
// ---------- 文件 ----------
static wchar_t *wide(const char *p,wchar_t *w,int n){if(!MultiByteToWideChar(CP_UTF8,0,p,-1,w,n))w[0]=0;return w;}static int fault(void){const DWORD e=GetLastError();errno=e==ERROR_FILE_NOT_FOUND||e==ERROR_PATH_NOT_FOUND?ENOENT:e==ERROR_ALREADY_EXISTS||e==ERROR_FILE_EXISTS?EEXIST:e==ERROR_DIR_NOT_EMPTY?ENOTEMPTY:e==ERROR_DISK_FULL||e==ERROR_HANDLE_DISK_FULL?ENOSPC:EACCES;return -1;}
int w_rename(const char *a,const char *b){wchar_t x[1024],y[1024];wide(a,x,1024);wide(b,y,1024);const DWORD t=GetFileAttributesW(y);if(t!=INVALID_FILE_ATTRIBUTES&&t&FILE_ATTRIBUTE_DIRECTORY&&!RemoveDirectoryW(y))return fault();return MoveFileExW(x,y,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)?0:fault();}
static void wipe(const wchar_t *p){wchar_t q[1100];_snwprintf(q,1100,L"%ls\\*",p);WIN32_FIND_DATAW f;HANDLE h=FindFirstFileW(q,&f);if(h!=INVALID_HANDLE_VALUE){do{if(!wcscmp(f.cFileName,L".")||!wcscmp(f.cFileName,L".."))continue;_snwprintf(q,1100,L"%ls\\%ls",p,f.cFileName);if(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)wipe(q);else DeleteFileW(q);}while(FindNextFileW(h,&f));FindClose(h);}RemoveDirectoryW(p);}
static int there(const char *p){wchar_t w[1024];return GetFileAttributesW(wide(p,w,1024))!=INVALID_FILE_ATTRIBUTES;}
// 杀毒软件、索引常常正巧翻着这个文件夹，改名会被挡一下：等它松手，最多一秒
static int push_(const char *a,const char *b){for(int i=0;;i++){if(!w_rename(a,b))return 0;if(errno!=EACCES||i==50)return -1;Sleep(20);}}
// 目录对调：苹果是一步，这边只能三步，中间那份叫 名字.swap。断在第一步后面，正本就缺着，下回开机 port_heal 认得
int renamex_np(const char *a,const char *b,unsigned f){if(f&2){char t[1100];wchar_t w[1024];snprintf(t,sizeof t,"%s.swap",b);if(there(t)&&there(b))wipe(wide(t,w,1024));if(push_(b,t))return -1;if(push_(a,b)){const int e=errno;push_(t,b);errno=e;return -1;}if(push_(t,a))wipe(wide(t,w,1024));return 0;}wchar_t x[1024],y[1024];return MoveFileExW(wide(a,x,1024),wide(b,y,1024),f&4?0:MOVEFILE_REPLACE_EXISTING)?0:fault();}
int w_stat(const char *p,void *s){char z[2048];if(pack_stat&&pack_stat(p,s))return 0;if(pack_route)p=pack_route(p,z,sizeof z);char t[1100];snprintf(t,sizeof t,"%s",p);size_t n=strlen(t);while(n>1&&(t[n-1]=='/'||t[n-1]=='\\')&&t[n-2]!=':')t[--n]=0;return _stat64(t,s);}
// 开机时扶正：存档对调断在半路的。正本缺了，原来那份搬回来；正本在，剩下的是旧的，删掉。往下看 deep 层
void port_heal(const char *p,int deep){DIR *d=opendir(p);if(!d)return;struct dirent *e;while((e=readdir(d))){if(!strcmp(e->d_name,".")||!strcmp(e->d_name,".."))continue;char f[1100];wchar_t w[1024];snprintf(f,sizeof f,"%s/%s",p,e->d_name);const size_t n=strlen(f);if(n>5&&!strcmp(f+n-5,".swap")){char b[1100];snprintf(b,sizeof b,"%.*s",(int)n-5,f);if(there(b))wipe(wide(f,w,1024));else{fprintf(stderr,"[存档] 上回换到一半断了，原来那份搬回来：%s\n",b);w_rename(f,b);}}else if(deep>0&&GetFileAttributesW(wide(f,w,1024))&FILE_ATTRIBUTE_DIRECTORY)port_heal(f,deep-1);}closedir(d);}
// 落盘。只读打开的，Windows 不给落，照名字另开一个能写的来落；文件夹没有落盘一说，改名自己带着写穿
int w_fsync(int fd){if(fd>=0x40000000)return 0;if(!_commit(fd))return 0;if(errno!=EBADF&&errno!=EACCES)return -1;const HANDLE h=(HANDLE)_get_osfhandle(fd);wchar_t w[1100];if(h==INVALID_HANDLE_VALUE)return -1;if(GetFileType(h)!=FILE_TYPE_DISK)return 0;const DWORD n=GetFinalPathNameByHandleW(h,w,1100,0);if(!n||n>=1100)return fault();HANDLE o=CreateFileW(w,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,0,OPEN_EXISTING,0,0);if(o==INVALID_HANDLE_VALUE)return fault();const int ok=FlushFileBuffers(o);if(!ok)fault();CloseHandle(o);return ok?0:-1;}
struct Dir{HANDLE h;WIN32_FIND_DATAW f;int first,id,more;char path[1024];struct dirent e;};static DIR *open_[256];static SRWLOCK openL;
DIR *opendir(const char *p){char z[2048];if(pack_route)p=pack_route(p,z,sizeof z);DIR *d=calloc(1,sizeof *d);snprintf(d->path,sizeof d->path,"%s",p);char t[1100];snprintf(t,sizeof t,"%s/*",p);wchar_t w[1100];d->h=FindFirstFileW(wide(t,w,1100),&d->f);int k;if(d->h==INVALID_HANDLE_VALUE&&!(pack_list&&pack_list(p,0,&k))){free(d);fault();return 0;}d->first=1;AcquireSRWLockExclusive(&openL);for(d->id=0;d->id<256&&open_[d->id];)d->id++;if(d->id<256)open_[d->id]=d;ReleaseSRWLockExclusive(&openL);return d;}
struct dirent *readdir(DIR *d){if(d->h==INVALID_HANDLE_VALUE||d->more||(!d->first&&!FindNextFileW(d->h,&d->f))){int k;const char *n=pack_list?pack_list(d->path,d->more++,&k):0;if(!n)return 0;d->e.d_namlen=snprintf(d->e.d_name,sizeof d->e.d_name,"%s",n);d->e.d_type=k?DT_DIR:DT_REG;return &d->e;}      // 盘上的列完了，再列资源包里多出来的
    d->first=0;d->e.d_namlen=WideCharToMultiByte(CP_UTF8,0,d->f.cFileName,-1,d->e.d_name,sizeof d->e.d_name,0,0)-1;d->e.d_type=d->f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY?DT_DIR:DT_REG;return &d->e;}
int closedir(DIR *d){AcquireSRWLockExclusive(&openL);if(d->id<256)open_[d->id]=0;ReleaseSRWLockExclusive(&openL);if(d->h!=INVALID_HANDLE_VALUE)FindClose(d->h);free(d);return 0;}void rewinddir(DIR *d){d->more=0;if(d->h==INVALID_HANDLE_VALUE)return;FindClose(d->h);char t[1100];snprintf(t,sizeof t,"%s/*",d->path);wchar_t w[1100];d->h=FindFirstFileW(wide(t,w,1100),&d->f);d->first=1;}
int dirfd(DIR *d){return 0x40000000+d->id;}int fstatat(int f,const char *n,struct stat *s,int flag){DIR *d=f>=0x40000000&&f<0x40000100?open_[f-0x40000000]:0;if(!d){errno=EBADF;return -1;}char t[2200];snprintf(t,sizeof t,"%s/%s",d->path,n);return w_stat(t,(void*)s);}
int clonefile(const char *a,const char *b,int f){
    wchar_t x[1024],y[1024];const DWORD t=GetFileAttributesW(wide(a,x,1024));if(t==INVALID_FILE_ATTRIBUTES)return fault();if(GetFileAttributesW(wide(b,y,1024))!=INVALID_FILE_ATTRIBUTES){errno=EEXIST;return -1;}if(!(t&FILE_ATTRIBUTE_DIRECTORY))return CopyFileW(x,y,1)?0:fault();
    if(!CreateDirectoryW(y,0))return fault();DIR *d=opendir(a);if(!d)return -1;int r=0;for(struct dirent *e;!r&&(e=readdir(d));)if(strcmp(e->d_name,".")&&strcmp(e->d_name,"..")){char p[2200],q[2200];snprintf(p,sizeof p,"%s/%s",a,e->d_name);snprintf(q,sizeof q,"%s/%s",b,e->d_name);r=clonefile(p,q,f);}closedir(d);return r;}
// 文件锁。只锁头一个字节：锁着的字节别的句柄连读都读不了，所以只许拿来锁 save.lock 这种空文件。程序没了系统自己松开
int flock(int f,int h){OVERLAPPED o={0};const HANDLE k=(HANDLE)_get_osfhandle(f);if(h&LOCK_UN?UnlockFileEx(k,0,1,0,&o):LockFileEx(k,(h&LOCK_EX?LOCKFILE_EXCLUSIVE_LOCK:0)|(h&LOCK_NB?LOCKFILE_FAIL_IMMEDIATELY:0),0,1,0,&o))return 0;const DWORD e=GetLastError();if(e!=ERROR_LOCK_VIOLATION&&e!=ERROR_IO_PENDING)return fault();errno=EWOULDBLOCK;return -1;}
int fcntl(int f,int k,...){if(f>=0x40000000){errno=ENOTSUP;return k==50?-1:0;}if(k==50){va_list a;va_start(a,k);char *o=va_arg(a,char*);va_end(a);wchar_t w[1024];if(!GetFinalPathNameByHandleW((HANDLE)_get_osfhandle(f),w,1024,0))return fault();WideCharToMultiByte(CP_UTF8,0,wcsncmp(w,L"\\\\?\\",4)?w:w+4,-1,o,1024,0,0);for(;*o;o++)if(*o=='\\')*o='/';return 0;}if(k==51)return _commit(f);if(k==F_PREALLOCATE||k==F_PUNCHHOLE){errno=ENOTSUP;return -1;}return 0;}
int statfs(const char *p,struct statfs *s){memset(s,0,sizeof *s);ULARGE_INTEGER a,b,c;wchar_t w[1024];if(!GetDiskFreeSpaceExW(wide(p,w,1024),&a,&b,&c))return fault();s->f_bsize=4096;s->f_bavail=a.QuadPart/4096;s->f_blocks=b.QuadPart/4096;s->f_flags=0x1000;strcpy(s->f_fstypename,"ntfs");return 0;}int fstatfs(int f,struct statfs *s){return statfs(".",s);}
int futimens(int f,const struct timespec *t){const uint64_t n=((uint64_t)t[1].tv_sec+11644473600ull)*10000000ull+(uint64_t)t[1].tv_nsec/100;FILETIME w={(DWORD)n,(DWORD)(n>>32)};return SetFileTime((HANDLE)_get_osfhandle(f),0,0,&w)?0:fault();}
size_t confstr(int k,char *b,size_t n){wchar_t w[512];GetTempPathW(512,w);char t[1024];const int z=WideCharToMultiByte(CP_UTF8,0,w,-1,t,1024,0,0);for(char *c=t;*c;c++)if(*c=='\\')*c='/';if(b)snprintf(b,n,"%s",t);return (size_t)z;}
char *realpath(const char *p,char *o){char q[2048];if(pack_real&&pack_real(p,q,sizeof q))return o?strcpy(o,q):strdup(q);if(pack_route)p=pack_route(p,q,sizeof q);wchar_t w[1024],r[1024];if(!GetFullPathNameW(wide(p,w,1024),1024,r,0)||GetFileAttributesW(r)==INVALID_FILE_ATTRIBUTES){fault();return 0;}if(!o)o=malloc(3072);WideCharToMultiByte(CP_UTF8,0,r,-1,o,1024,0,0);for(char *c=o;*c;c++)if(*c=='\\')*c='/';return o;}
// ---------- C 库里缺的 ----------
size_t strlcpy(char *d,const char *s,size_t n){const size_t k=strlen(s);if(n){const size_t c=k<n?k:n-1;memcpy(d,s,c);d[c]=0;}return k;}size_t strlcat(char *d,const char *s,size_t n){const size_t k=strnlen(d,n);return k==n?n+strlen(s):k+strlcpy(d+k,s,n-k);}
void *memmem(const void *h,size_t n,const void *p,size_t k){if(!k)return (void*)h;for(const char *a=h;n>=k;a++,n--)if(*a==*(const char*)p&&!memcmp(a,p,k))return (void*)a;return 0;}
int mergesort(void *b,size_t n,size_t z,int(*f)(const void*,const void*)){char *a=b,*t=malloc(n*z+1);if(!t)return -1;for(size_t w=1;w<n;w*=2){for(size_t i=0;i<n;i+=2*w){size_t l=i,m=i+w<n?i+w:n,r=m,e=i+2*w<n?i+2*w:n,k=i;while(l<m||r<e){const int left=l<m&&(r>=e||f(a+l*z,a+r*z)<=0);memcpy(t+k++*z,a+(left?l++:r++)*z,z);}}memcpy(a,t,n*z);}free(t);return 0;}
long long getline(char **l,size_t *n,FILE *f){size_t k=0;int c;while((c=fgetc(f))!=EOF){if(k+2>*n){*n=*n?*n*2:128;*l=realloc(*l,*n);}(*l)[k++]=(char)c;if(c=='\n')break;}if(!k)return -1;(*l)[k]=0;return (long long)k;}
int64_t port_stamp(const char *p,int64_t *size){WIN32_FILE_ATTRIBUTE_DATA d;wchar_t w[1024];if(!GetFileAttributesExW(wide(p,w,1024),GetFileExInfoStandard,&d)||d.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))return -1;*size=(int64_t)d.nFileSizeHigh<<32|d.nFileSizeLow;return (int64_t)(((uint64_t)d.ftLastWriteTime.dwHighDateTime<<32|d.ftLastWriteTime.dwLowDateTime)-116444736000000000ull);}      // 改动时刻，百纳秒，从 1970 年起；存档提交拿它认哪些没动过
int link(const char *a,const char *b){wchar_t x[1024],y[1024];return CreateHardLinkW(wide(b,y,1024),wide(a,x,1024),0)?0:fault();}
// ---------- 对齐内存和普通 free 混用：对齐要到的记一本账，free 时先查 ----------
enum{BOOK=1<<16};static void *volatile book[BOOK];static volatile LONG64 booked;static unsigned pageOf(const void *p){return (unsigned)(((uintptr_t)p>>4)*0x9e3779b97f4a7c15ull>>48);}
int w_memalign(void **p,size_t a,size_t n){if(a<=16){*p=malloc(n);return *p?0:ENOMEM;}*p=_aligned_malloc(n,a);if(!*p)return ENOMEM;for(unsigned i=pageOf(*p),k=0;k<BOOK;k++,i=(i+1)&(BOOK-1))if(!InterlockedCompareExchangePointer(&book[i],*p,0)||(book[i]==(void*)1&&InterlockedCompareExchangePointer(&book[i],*p,(void*)1)==(void*)1)){InterlockedIncrement64(&booked);return 0;}NO("对齐内存的账本满了");abort();}
static int ours(void *p,int out){if(!booked||(uintptr_t)p&31)return 0;for(unsigned i=pageOf(p),k=0;k<BOOK&&book[i];k++,i=(i+1)&(BOOK-1))if(book[i]==p){if(out){book[i]=(void*)1;InterlockedDecrement64(&booked);}return 1;}return 0;}
void w_free(void *p){if(p&&ours(p,1))_aligned_free(p);else free(p);}void *w_realloc(void *p,size_t n){if(p&&ours(p,0)){void *q=malloc(n);const size_t k=_aligned_msize(p,32,0);if(q){memcpy(q,p,k<n?k:n);w_free(p);}return q;}return realloc(p,n);}size_t w_malloc_size(const void *p){return p?ours((void*)p,0)?_aligned_msize((void*)p,32,0):_msize((void*)p):0;}
// ---------- 卡住时看：每条线程停在自己程序的哪几层（报的是离程序开头多远，port/win/where.py 换成名字） ----------
#include <tlhelp32.h>
static void layers(CONTEXT c,const char *tag,DWORD id){
    extern IMAGE_DOS_HEADER __ImageBase;const uint64_t base=(uint64_t)&__ImageBase,top=base+((IMAGE_NT_HEADERS64*)(base+__ImageBase.e_lfanew))->OptionalHeader.SizeOfImage;uint64_t at[40];int n=0;
    for(int i=0;i<60&&n<40&&c.Rip;i++){if(c.Rip>=base&&c.Rip<top)at[n++]=c.Rip-base;DWORD64 b;PRUNTIME_FUNCTION f=RtlLookupFunctionEntry(c.Rip,&b,0);if(!f){uint64_t r=0;SIZE_T g;if(!ReadProcessMemory(GetCurrentProcess(),(void*)c.Rsp,&r,8,&g)||g!=8)break;c.Rip=r;c.Rsp+=8;}else{void *d;DWORD64 x;RtlVirtualUnwind(0,b,c.Rip,f,&c,&d,&x,0);}}
    fprintf(stderr,"%s %lu",tag,id);for(int i=0;i<n;i++)fprintf(stderr," %llx",at[i]);fputc('\n',stderr);
}
// 采样：secs 秒里每 10 毫秒把所有线程的栈看一遍，写进 out。一行：毫秒 线程 地址…。prof.py 拿它看卡住的那一段谁在干什么
void w_prof(double secs,const char *out){
    extern IMAGE_DOS_HEADER __ImageBase;const uint64_t base=(uint64_t)&__ImageBase,top=base+((IMAGE_NT_HEADERS64*)(base+__ImageBase.e_lfanew))->OptionalHeader.SizeOfImage;const DWORD me=GetCurrentThreadId(),pid=GetCurrentProcessId();const uint64_t t0=ticks(),end=t0+(uint64_t)(secs*1e9);
    size_t cap=64u<<20,n=0;uint32_t *w=malloc(cap*4);HANDLE hs[256];DWORD ids[256];int k=0;HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);THREADENTRY32 e={sizeof e};for(BOOL q=Thread32First(s,&e);q&&k<256;q=Thread32Next(s,&e))if(e.th32OwnerProcessID==pid&&e.th32ThreadID!=me&&(hs[k]=th(e.th32ThreadID)))ids[k++]=e.th32ThreadID;CloseHandle(s);
    for(uint64_t t;(t=ticks())<end&&n+256*40<cap;nap(8000000))for(int i=0;i<k;i++){CONTEXT c;c.ContextFlags=CONTEXT_FULL;if(SuspendThread(hs[i])==~0u)continue;uint32_t *head=w+n;int m=0;if(GetThreadContext(hs[i],&c))for(int d=0;d<60&&m<34&&c.Rip;d++){if(c.Rip>=base&&c.Rip<top)head[3+m++]=(uint32_t)(c.Rip-base);DWORD64 b;PRUNTIME_FUNCTION f=RtlLookupFunctionEntry(c.Rip,&b,0);if(!f){uint64_t r=0;SIZE_T g;if(!ReadProcessMemory(GetCurrentProcess(),(void*)c.Rsp,&r,8,&g)||g!=8)break;c.Rip=r;c.Rsp+=8;}else{void *x;DWORD64 y;RtlVirtualUnwind(0,b,c.Rip,f,&c,&x,&y,0);}}ResumeThread(hs[i]);head[0]=(uint32_t)((t-t0)/1000000);head[1]=ids[i];head[2]=(uint32_t)m;n+=3+m;}
    FILE *f=fopen(out,"w");for(size_t i=0;f&&i<n;){fprintf(f,"%u %u",w[i],w[i+1]);const uint32_t m=w[i+2];for(uint32_t j=0;j<m;j++)fprintf(f," %x",w[i+3+j]);fputc('\n',f);i+=3+m;}if(f)fclose(f);free(w);for(int i=0;i<k;i++)CloseHandle(hs[i]);
}
void w_threads(void){
    HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);THREADENTRY32 e={sizeof e};const DWORD me=GetCurrentThreadId(),pid=GetCurrentProcessId();
    for(BOOL k=Thread32First(s,&e);k;k=Thread32Next(s,&e))if(e.th32OwnerProcessID==pid&&e.th32ThreadID!=me){HANDLE h=th(e.th32ThreadID);if(!h)continue;CONTEXT c;c.ContextFlags=CONTEXT_FULL;SuspendThread(h);const BOOL ok=GetThreadContext(h,&c);ResumeThread(h);CloseHandle(h);if(ok)layers(c,"[线程]",e.th32ThreadID);}      // 放开了再看它的栈：停着的线程可能攥着打印要用的锁
    CloseHandle(s);
}
void (*w_ended)(void);                                     // 正要停的时候叫一声：内存不够要弹框（port/gpu/room_win.inc）
void w_crash(int sig,siginfo_t *i,const void *cx,void(*f)(int,siginfo_t*,void*)){static _Atomic int told;if(told++<3)layers(*(const CONTEXT*)cx,"[崩]",GetCurrentThreadId());if(w_ended)w_ended();__typeof__(*(ucontext_t){0}.uc_mcontext) m={0};ucontext_t u={.uc_mcontext=&m};regs(cx,&m.__ss);f(sig,i,&u);}      // posix.c 叫信号处理函数时用
