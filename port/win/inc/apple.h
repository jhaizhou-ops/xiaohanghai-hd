// 宿主层用到的苹果接口在 Windows 上的替身。实现在 port/win/apple.c。只收这款游戏无画面时走得到的；诊断用的回“没有”
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <time.h>
#include <pthread.h>
#ifdef __cplusplus
extern "C" {
#endif
#ifndef FALSE
#define FALSE 0
#define TRUE 1
#endif
// ---------- mach：时间、内存、线程 ----------
typedef int kern_return_t;typedef unsigned mach_port_t,thread_act_t,task_t,vm_prot_t,mach_msg_type_number_t,natural_t,vm_inherit_t,boolean_t;typedef int integer_t,thread_state_flavor_t;
typedef uint64_t vm_address_t,vm_size_t,mach_vm_address_t,mach_vm_size_t,vm_offset_t,memory_object_offset_t;typedef natural_t *thread_state_t,*thread_info_t,*task_info_t,*thread_policy_t,*vm_region_info_t;typedef thread_act_t *thread_act_array_t;
enum{KERN_SUCCESS=0,KERN_FAILURE=5,KERN_INVALID_ADDRESS=1,MACH_PORT_NULL=0,VM_PROT_NONE=0,VM_PROT_READ=1,VM_PROT_WRITE=2,VM_PROT_EXECUTE=4,VM_PROT_COPY=16,VM_FLAGS_ANYWHERE=1,VM_FLAGS_FIXED=0,VM_FLAGS_OVERWRITE=0x4000,VM_INHERIT_SHARE=0,VM_INHERIT_NONE=2,VM_INHERIT_COPY=1,VM_PROT_DEFAULT=3,VM_PROT_ALL=7};
typedef struct{uint32_t numer,denom;}mach_timebase_info_data_t,*mach_timebase_info_t;
kern_return_t mach_timebase_info(mach_timebase_info_t);uint64_t mach_absolute_time(void);uint64_t mach_continuous_time(void);kern_return_t mach_wait_until(uint64_t);
mach_port_t mach_task_self(void),mach_thread_self(void);mach_port_t pthread_mach_thread_np(pthread_t);kern_return_t mach_port_deallocate(mach_port_t,mach_port_t);
kern_return_t vm_read_overwrite(mach_port_t,vm_address_t,vm_size_t,vm_address_t,vm_size_t*);kern_return_t vm_write(mach_port_t,vm_address_t,vm_offset_t,mach_msg_type_number_t);
kern_return_t vm_allocate(mach_port_t,vm_address_t*,vm_size_t,int);kern_return_t vm_deallocate(mach_port_t,vm_address_t,vm_size_t);kern_return_t vm_protect(mach_port_t,vm_address_t,vm_size_t,boolean_t,vm_prot_t);
kern_return_t vm_remap(mach_port_t,vm_address_t*,vm_size_t,vm_address_t,int,mach_port_t,vm_address_t,boolean_t,vm_prot_t*,vm_prot_t*,vm_inherit_t);
#define mach_vm_remap vm_remap
#define mach_vm_protect vm_protect
#define mach_vm_deallocate vm_deallocate
#define mach_vm_read_overwrite vm_read_overwrite
kern_return_t thread_suspend(mach_port_t),thread_resume(mach_port_t);kern_return_t thread_get_state(mach_port_t,int,thread_state_t,mach_msg_type_number_t*);kern_return_t task_threads(mach_port_t,thread_act_array_t*,mach_msg_type_number_t*);
typedef mach_port_t thread_t;kern_return_t thread_info(mach_port_t,int,thread_info_t,mach_msg_type_number_t*);kern_return_t task_info(mach_port_t,int,task_info_t,mach_msg_type_number_t*);kern_return_t thread_policy_set(mach_port_t,int,thread_policy_t,mach_msg_type_number_t);kern_return_t thread_policy_get(mach_port_t,int,thread_policy_t,mach_msg_type_number_t*,boolean_t*);
typedef struct{int seconds,microseconds;}time_value_t;typedef struct{time_value_t user_time,system_time;int cpu_usage,policy,run_state,flags,suspend_count,sleep_time;}thread_basic_info_data_t,thread_basic_info;typedef struct{uint64_t pth_user_time,pth_system_time;int pth_cpu_usage,pth_policy,pth_run_state,pth_flags,pth_sleep_time,pth_curpri,pth_priority,pth_maxpriority;char pth_name[64];}thread_extended_info_data_t;
typedef struct{uint64_t thread_id,thread_handle,dispatch_qaddr;}thread_identifier_info_data_t;
typedef struct{uint32_t period,computation,constraint;boolean_t preemptible;}thread_time_constraint_policy_data_t;typedef struct{boolean_t timeshare;}thread_extended_policy_data_t;typedef struct{int no_data;}thread_standard_policy_data_t;typedef struct{int importance;}thread_precedence_policy_data_t;typedef struct{int affinity_tag;}thread_affinity_policy_data_t;typedef struct{int thread_latency_qos_tier;}thread_latency_qos_policy_data_t;typedef struct{int thread_throughput_qos_tier;}thread_throughput_qos_policy_data_t;
typedef struct{uint64_t virtual_size,resident_size,phys_footprint,compressed,internal,external,reusable,limit_bytes_remaining;int region_count,page_size;}task_vm_info_data_t;typedef struct{uint64_t virtual_size,resident_size,resident_size_max;}mach_task_basic_info_data_t;typedef struct{struct{uint64_t total_user,total_system,task_interrupt_wakeups,task_platform_idle_wakeups;}cpu_energy;struct{uint64_t task_gpu_utilisation;}gpu_energy;uint64_t task_energy,task_ptime,task_pset_switches;}task_power_info_v2_data_t;
#define TASK_POWER_INFO_V2 26
#define TASK_POWER_INFO_V2_COUNT ((mach_msg_type_number_t)(sizeof(task_power_info_v2_data_t)/4))
#define MACH_VM_MAX_ADDRESS 0x7ffffe000000ull
#define VM_MAX_ADDRESS MACH_VM_MAX_ADDRESS
typedef uint8_t UInt8;
#define THREAD_BASIC_INFO_COUNT ((mach_msg_type_number_t)(sizeof(thread_basic_info_data_t)/4))
#define THREAD_EXTENDED_INFO_COUNT ((mach_msg_type_number_t)(sizeof(thread_extended_info_data_t)/4))
#define THREAD_IDENTIFIER_INFO_COUNT ((mach_msg_type_number_t)(sizeof(thread_identifier_info_data_t)/4))
#define TASK_VM_INFO_COUNT ((mach_msg_type_number_t)(sizeof(task_vm_info_data_t)/4))
#define MACH_TASK_BASIC_INFO_COUNT ((mach_msg_type_number_t)(sizeof(mach_task_basic_info_data_t)/4))
#define THREAD_TIME_CONSTRAINT_POLICY_COUNT 4
#define THREAD_EXTENDED_POLICY_COUNT 1
#define THREAD_PRECEDENCE_POLICY_COUNT 1
enum{THREAD_BASIC_INFO=3,THREAD_IDENTIFIER_INFO=4,THREAD_EXTENDED_INFO=5,TASK_VM_INFO=22,MACH_TASK_BASIC_INFO=20,THREAD_TIME_CONSTRAINT_POLICY=2,THREAD_EXTENDED_POLICY=1,THREAD_PRECEDENCE_POLICY=3,THREAD_STANDARD_POLICY=1,THREAD_STANDARD_POLICY_COUNT=0,TH_STATE_RUNNING=1,TH_STATE_STOPPED,TH_STATE_WAITING,TH_STATE_UNINTERRUPTIBLE,TH_STATE_HALTED,POLICY_TIMESHARE=1,x86_THREAD_STATE64=4,MAXTHREADNAMESIZE=64};
#ifndef __ANDROID__      // 安卓的信号现场见 port/android/inc/apple.h
struct __darwin_x86_thread_state64{uint64_t __rax,__rbx,__rcx,__rdx,__rdi,__rsi,__rbp,__rsp,__r8,__r9,__r10,__r11,__r12,__r13,__r14,__r15,__rip,__rflags,__cs,__fs,__gs;};typedef struct __darwin_x86_thread_state64 x86_thread_state64_t;
#define x86_THREAD_STATE64_COUNT ((mach_msg_type_number_t)(sizeof(x86_thread_state64_t)/4))
typedef struct{struct{struct{int __err;}__es;struct __darwin_x86_thread_state64 __ss;}*uc_mcontext;}ucontext_t;
#endif
struct vm_region_submap_info_64{int protection,max_protection,user_tag,share_mode,is_submap;unsigned pages_resident,pages_dirtied,pages_swapped_out;};typedef struct vm_region_submap_info_64 vm_region_submap_info_data_64_t,vm_region_submap_short_info_data_64_t;typedef struct{int protection,max_protection,inheritance,shared,reserved;uint64_t offset;int behavior,user_wired_count;}vm_region_basic_info_data_64_t;
#define VM_REGION_BASIC_INFO_COUNT_64 9
enum{VM_REGION_BASIC_INFO_64=9};kern_return_t vm_region_64(mach_port_t,vm_address_t*,vm_size_t*,int,vm_region_info_t,mach_msg_type_number_t*,mach_port_t*);
void sys_icache_invalidate(void*,size_t);
#ifndef vm_page_size
#define vm_page_size 4096ull
#endif
#define mach_error_string(k) "mach"
uint64_t clock_gettime_nsec_np(int);
#ifndef CLOCK_UPTIME_RAW
#define CLOCK_UPTIME_RAW 8
#define CLOCK_MONOTONIC_RAW 4
#endif
// ---------- pthread 里苹果多出来的 ----------
typedef unsigned qos_class_t;enum{QOS_CLASS_USER_INTERACTIVE=0x21,QOS_CLASS_USER_INITIATED=0x19,QOS_CLASS_DEFAULT=0x15,QOS_CLASS_UTILITY=0x11,QOS_CLASS_BACKGROUND=9,QOS_CLASS_UNSPECIFIED=0};typedef void *pthread_override_t;
int pthread_setname_1(const char*);
#define pthread_setname_np(n) pthread_setname_1(n)
int pthread_threadid_1(uint64_t,uint64_t*);
#define pthread_threadid_np(t,o) pthread_threadid_1((uint64_t)(t),o)
int pthread_set_qos_class_self_np(qos_class_t,int);int pthread_get_qos_class_np(pthread_t,qos_class_t*,int*);int pthread_attr_set_qos_class_np(pthread_attr_t*,qos_class_t,int);pthread_override_t pthread_override_qos_class_start_np(pthread_t,qos_class_t,int);int pthread_override_qos_class_end_np(pthread_override_t);qos_class_t qos_class_self(void);
void *pthread_get_stackaddr_np(pthread_t);size_t pthread_get_stacksize_np(pthread_t);void pthread_jit_write_protect_np(int);int pthread_main_np(void);
typedef struct{volatile long v;}os_unfair_lock,*os_unfair_lock_t;
#define OS_UNFAIR_LOCK_INIT ((os_unfair_lock){0})
void os_unfair_lock_lock(os_unfair_lock_t);void os_unfair_lock_unlock(os_unfair_lock_t);bool os_unfair_lock_trylock(os_unfair_lock_t);size_t os_proc_available_memory(void);
// ---------- 派发队列：全局的开线程池，串行的一条一条来 ----------
typedef struct Dq *dispatch_queue_t,*dispatch_object_t;typedef struct Dg *dispatch_group_t;typedef struct Ds *dispatch_semaphore_t;typedef struct Dt *dispatch_source_t;typedef void *dispatch_queue_attr_t;typedef uint64_t dispatch_time_t;typedef void(*dispatch_function_t)(void*);typedef long dispatch_once_t;typedef const void *dispatch_source_type_t;typedef intptr_t dispatch_qos_t;
#define DISPATCH_TIME_NOW 0ull
#define DISPATCH_TIME_FOREVER (~0ull)
#define DISPATCH_QUEUE_SERIAL NULL
#define DISPATCH_QUEUE_CONCURRENT ((dispatch_queue_attr_t)1)
#define DISPATCH_SOURCE_TYPE_TIMER ((dispatch_source_type_t)1)
#define DISPATCH_SOURCE_TYPE_MEMORYPRESSURE ((dispatch_source_type_t)2)
#define DISPATCH_SOURCE_TYPE_SIGNAL ((dispatch_source_type_t)3)
#define DISPATCH_TIMER_STRICT 1
#define DISPATCH_MEMORYPRESSURE_NORMAL 1
#define DISPATCH_MEMORYPRESSURE_WARN 2
#define DISPATCH_MEMORYPRESSURE_CRITICAL 4
#define NSEC_PER_SEC 1000000000ull
#define NSEC_PER_MSEC 1000000ull
#define NSEC_PER_USEC 1000ull
#define USEC_PER_SEC 1000000ull
dispatch_queue_t dispatch_get_global_queue(intptr_t,uintptr_t),dispatch_get_main_queue(void),dispatch_queue_create(const char*,dispatch_queue_attr_t);dispatch_queue_attr_t dispatch_queue_attr_make_with_qos_class(dispatch_queue_attr_t,int,int);
void dispatch_async_f(dispatch_queue_t,void*,dispatch_function_t);void dispatch_sync_f(dispatch_queue_t,void*,dispatch_function_t);void dispatch_after_f(dispatch_time_t,dispatch_queue_t,void*,dispatch_function_t);void dispatch_once_f(dispatch_once_t*,void*,dispatch_function_t);dispatch_time_t dispatch_time(dispatch_time_t,int64_t);
dispatch_semaphore_t dispatch_semaphore_create(intptr_t);intptr_t dispatch_semaphore_signal(dispatch_semaphore_t),dispatch_semaphore_wait(dispatch_semaphore_t,dispatch_time_t);
dispatch_source_t dispatch_source_create(dispatch_source_type_t,uintptr_t,uintptr_t,dispatch_queue_t);void dispatch_source_set_timer(dispatch_source_t,dispatch_time_t,uint64_t,uint64_t);void dispatch_source_set_event_handler_f(dispatch_source_t,dispatch_function_t);uintptr_t dispatch_source_get_data(dispatch_source_t);void dispatch_source_cancel(dispatch_source_t);void dispatch_set_context(void*,void*);void dispatch_resume(void*);void dispatch_release(void*);void dispatch_retain(void*);
#if __BLOCKS__
typedef void(^dispatch_block_t)(void);
#define dispatch_barrier_sync dispatch_sync      /* 只用在一条一条办的队上，和普通的一样 */
#define dispatch_barrier_async dispatch_async
#define dispatch_queue_create_with_target(n,a,t) (t)      /* 都是一条条办的队，借同一条线，直接用那条 */
void qsort_b(void *p,size_t n,size_t z,int(^f)(const void*,const void*));
enum{DISPATCH_BLOCK_ENFORCE_QOS_CLASS=32};
#define dispatch_block_create_with_qos_class(flags,qos,rel,...) (__VA_ARGS__)      /* 这边的队列不分先后，块原样用 */
dispatch_group_t dispatch_group_create(void);void dispatch_group_enter(dispatch_group_t),dispatch_group_leave(dispatch_group_t),dispatch_group_async(dispatch_group_t,dispatch_queue_t,dispatch_block_t);intptr_t dispatch_group_wait(dispatch_group_t,dispatch_time_t);void dispatch_async(dispatch_queue_t,dispatch_block_t),dispatch_sync(dispatch_queue_t,dispatch_block_t),dispatch_after(dispatch_time_t,dispatch_queue_t,dispatch_block_t),dispatch_once(dispatch_once_t*,dispatch_block_t),dispatch_source_set_event_handler(dispatch_source_t,dispatch_block_t);void dispatch_apply(size_t,dispatch_queue_t,void(^)(size_t));
#define DISPATCH_APPLY_AUTO ((dispatch_queue_t)0)
#endif
// ---------- 登记表的段 ----------
struct mach_header_64{int x;};uint8_t *getsectiondata(const struct mach_header_64*,const char*,const char*,unsigned long long*);
// ---------- 装载、符号：诊断用 ----------
#ifndef __ANDROID__      // 安卓系统自带
typedef struct{const char *dli_fname;void *dli_fbase;const char *dli_sname;void *dli_saddr;}Dl_info;int dladdr(const void*,Dl_info*);void *dlsym(void*,const char*);void *dlopen(const char*,int);int dlclose(void*);char *dlerror(void);
#define RTLD_DEFAULT ((void*)0)
#define RTLD_LAZY 1
#define RTLD_NOW 2
#endif
// ---------- 系统信息、散列、CoreFoundation 的一点 ----------
int _NSGetExecutablePath(char*,uint32_t*);typedef void *rusage_info_t;struct rusage_info_v4{uint64_t ri_phys_footprint,ri_resident_size,ri_wired_size,ri_lifetime_max_phys_footprint,ri_diskio_bytesread,ri_diskio_byteswritten,ri_pageins,ri_user_time,ri_system_time,ri_logical_writes;};
#define RUSAGE_INFO_V4 4
int proc_pid_rusage(int,int,rusage_info_t*);
enum{CTL_KERN=1,KERN_PROC=14,KERN_PROC_PID=1,P_TRACED=0x800,CTL_HW=6,HW_MEMSIZE=24,HW_PAGESIZE=7};struct kinfo_proc{struct{int p_flag;struct{long long tv_sec;int tv_usec;}p_starttime;}kp_proc;};
int sysctlbyname(const char*,void*,size_t*,void*,size_t);int sysctl(int*,unsigned,void*,size_t*,void*,size_t);
typedef struct{void *h;}CC_SHA256_CTX;typedef uint32_t CC_LONG;enum{CC_SHA256_DIGEST_LENGTH=32};int CC_SHA256_Init(CC_SHA256_CTX*);int CC_SHA256_Update(CC_SHA256_CTX*,const void*,CC_LONG);int CC_SHA256_Final(unsigned char*,CC_SHA256_CTX*);unsigned char *CC_SHA256(const void*,CC_LONG,unsigned char*);
#ifdef __cplusplus
}
#endif
