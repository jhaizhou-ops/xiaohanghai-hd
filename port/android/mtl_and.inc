// mtl.mm 里只属于安卓的那一份。Windows 的在 port/gpu/mtl_win.inc，两边同名
#include <vulkan/vulkan_android.h>
#include <android/native_window.h>
#include <dlfcn.h>
#include <sys/resource.h>
#include <sys/uio.h>
#include <unistd.h>
#include <unwind.h>
#include <algorithm>
#define SYS_SURFACE "VK_KHR_android_surface"
#define SYS_FAMILY MTLGPUFamilyApple9                        // 画多大按这一代手机给：从四分之三起，慢了再缩两档。真机上量过再细分
#define SYS_PHONE 1
#define SYS_GLASS MTLPixelFormatRGBA8Unorm                      // 安卓的屏幕只保证认这个次序
extern "C" void *a_base(void);extern "C" int a_stack(void**,int);static void *sys_base(){return a_base();}static int sys_stack(void **t,int n){return a_stack(t,n);}
static void sys_low(){setpriority(PRIO_PROCESS,gettid(),5);}static void sys_swap(const char *a,const char *b){rename(a,b);}
// 手机只有一份内存，显卡处理器共用，用不着记哪几页写过
static void *sys_watch(size_t){return nullptr;}static void sys_unwatch(void*){}static bool sys_dirty(void*,size_t,void**,size_t*){return false;}
// 映射的文件只读得到末尾那一页：再往后的页碰了就崩。问内核哪几页读得到，不亲自去碰
static size_t sys_readable(const void *p,size_t n){const size_t pg=getpagesize();char b[64];size_t at=0;while(at<n){iovec r[64],l{b,64};int k=0;for(size_t a=at;k<64&&a<n;k++){r[k]={(char*)p+a,1};a=((uintptr_t)p+a)/pg*pg+pg-(uintptr_t)p;}const ssize_t got=process_vm_readv(getpid(),&l,1,r,k,0);for(int i=0;i<std::max<ssize_t>(got,0);i++)at=((uintptr_t)r[i].iov_base/pg+1)*pg-(uintptr_t)p;if(got<k)break;}return std::min(at,n);}
extern "C" void shell_sorry(int old);static void sys_sorry(bool old){shell_sorry(old);for(;;)pause();}      // 弹一句，等玩家自己关。装得上不等于跑得动：安卓装包时不看显卡
static PFN_vkGetInstanceProcAddr sys_vulkan(){static void *h=dlopen("libvulkan.so",RTLD_NOW);return h?(PFN_vkGetInstanceProcAddr)dlsym(h,"vkGetInstanceProcAddr"):nullptr;}
static VkResult sys_surface(VkInstance i,void *win,VkSurfaceKHR *s){VkAndroidSurfaceCreateInfoKHR c{VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR,0,0,(ANativeWindow*)win};auto f=(PFN_vkCreateAndroidSurfaceKHR)sys_vulkan()(i,"vkCreateAndroidSurfaceKHR");return f?f(i,&c,0,s):VK_ERROR_EXTENSION_NOT_PRESENT;}
static void *sys_trial(){return nullptr;}static void sys_untrial(void*){}static void sys_screens(){}      // 手机只有一块显卡
static size_t sys_free(){return 0;}      // 手机上不按它管同时编几条：最多也就六条，要不到时一样会减半
static bool sys_there(const char *p){return !access(p,F_OK);}static unsigned long sys_thread(){return gettid();}
// ---------- 驱动编着色器时自己崩了（2026-12-27 内测，华为 Maleoon 920 的毕昇编译器） ----------
// 崩在驱动自己开的线程上，栈里没有我们的一层，叫它的那条线程会一直等下去，跳不出来。所以：崩了的线程停在原地，进程不退（plat.c 的 relay）；
// 正在编的都占着一格，崩的那一刻只有一条在编，就是它，当场写进 .no，下回用替身；有好几条在编，分不清，写一份 .sus，下回一条一条编，就分得清了。
// 其余的接着编完，重开一回（mtl.mm 的 mend）。这里头在信号处理里跑的，只许用信号里用得了的几样
#include <fcntl.h>
#include <semaphore.h>
#include <link.h>
struct Slot{std::atomic<int> tid{0};int n;char line[600];};static Slot slots_[32];static std::atomic<int> through_{0},fell_{0};static char noAt_[400],susAt_[400];static sem_t bell_;static uintptr_t ours_[2];
static struct Fall{int sig,with,slot;bool kept;uintptr_t pc;}falls_[32];
struct Trial{Slot *s=nullptr;Trial(const std::string &line){if(!line.size())return;for(auto &x:slots_){int z=0;if(!x.tid.compare_exchange_strong(z,-1))continue;s=&x;x.n=int(std::min(line.size(),sizeof x.line-1));memcpy(x.line,line.data(),x.n);x.line[x.n++]='\n';x.tid=gettid();return;}}~Trial(){if(s)s->tid=0,through_++;}};
static bool jot(const char *at,int flags){const int f=open(at,O_WRONLY|O_CREAT|O_APPEND|flags,0600);if(f<0)return false;bool ok=true;for(auto &x:slots_)if(x.tid>0)ok&=write(f,x.line,x.n)==x.n;close(f);return ok;}
static int downed(int sig,uintptr_t pc,uintptr_t fp){
 int with=0,at=-1;bool mine=false;const int me=gettid();for(int i=0;i<32;i++)if(const int t=slots_[i].tid;t>0)with++,at=i,mine|=t==me;if(!with)return 0;
 if(!mine){auto own=[](uintptr_t p){p&=ours_[1]>>39?(1ull<<47)-1:(1ull<<39)-1;return p>=ours_[0]&&p<ours_[1];};Dl_info d;if(own(pc)||!dladdr((void*)pc,&d))return 0;      // 我们自己的、原程序的，照旧报崩
  for(int i=0;i<64&&fp&&!(fp&7);i++){uintptr_t v[2];iovec to{v,16},from{(void*)fp,16};if(process_vm_readv(getpid(),&to,1,&from,1,0)!=16)break;if(own(v[1]))return 0;if(v[0]<=fp)break;fp=v[0];}}
 const int k=fell_.load();if(k>=32)return 0;const bool kept=with==1?jot(noAt_,0):jot(susAt_,0);const int q=fell_++;if(q<32)falls_[q]={sig,with,with==1?at:-1,kept,pc};if(with==1)slots_[at].tid=-2;sem_post(&bell_);return 1;}
extern "C" int(*a_fell)(int,uintptr_t,uintptr_t);
static bool sys_trials(const std::string &no,const std::string &sus){snprintf(noAt_,400,"%s",no.c_str());snprintf(susAt_,400,"%s",sus.c_str());sem_init(&bell_,0,0);
 dl_iterate_phdr([](dl_phdr_info *i,size_t,void*)->int{uintptr_t lo=~0ull,hi=0;for(int k=0;k<i->dlpi_phnum;k++)if(i->dlpi_phdr[k].p_type==PT_LOAD){const uintptr_t a=i->dlpi_addr+i->dlpi_phdr[k].p_vaddr;lo=std::min(lo,a);hi=std::max(hi,uintptr_t(a+i->dlpi_phdr[k].p_memsz));}const uintptr_t me=(uintptr_t)&downed;if(me<lo||me>=hi)return 0;ours_[0]=lo;ours_[1]=hi;return 1;},nullptr);
 a_fell=downed;return !access(susAt_,F_OK);}
template<class F>static unsigned long sys_guard(F f){f();return 0;}
// 走查（PIPE_CRASH）：真崩一下。平常崩在另开的线程上，栈里没有我们，和华为那台一样；PIPE_OWN=1 崩在叫它的这条线程上
static void sys_fault(){void*(*volatile len)(void*)=(void*(*)(void*))dlsym(RTLD_DEFAULT,"strlen");if(getenv("PIPE_OWN")){len((void*)0x13);return;}pthread_t t;pthread_create(&t,0,len,(void*)0x13);pthread_join(t,0);}
