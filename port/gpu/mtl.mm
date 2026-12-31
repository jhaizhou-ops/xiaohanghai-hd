// 苹果 Metal 的写法，底下是 Vulkan 1.3。见 inc/mtl.h。着色器由 air.py 转好，放在 <库名>.vk/ 里（xx.metallib → xx.vk）。
// 几条规矩：缓冲交真地址（和 Metal 的指针一样能算）；贴图、采样器全在一张大表里，每次画只交一份 Args（air.py 的 HEAD）；图一律待在“通用”状态，不来回换；
// Metal 会自己看谁先写谁后读，这里照做：一道工序一道坎，工序里头按着色器登记的读写来，没冲突的不设坎。
#include "mtl.h"
#include "ui.h"
#include <vulkan/vulkan.h>
#include <dirent.h>
#ifdef _WIN32
#include "mtl_win.inc"
#else
#include "../android/mtl_and.inc"
#endif
#if !SYS_PHONE
#include "astcenc.h"
#endif
#include "stage.h"
#ifdef PORT_GAME
#include "kit_mtl.h"
extern "C"{int display_here(void);int display_fine(void);void display_fine_set(int);}      // main/app/display.h
#endif
#undef CreateSemaphore
#include <algorithm>
#include <array>
#include <atomic>
#include <deque>
#include <functional>
#include <list>
#include <future>
#include <map>
#include <set>
#include <mutex>
#include <shared_mutex>
#include <condition_variable>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
using std::vector;using std::string;typedef std::lock_guard<std::mutex> Hold;
#define FNS(X) X(EnumeratePhysicalDevices)X(GetPhysicalDeviceProperties2)X(GetPhysicalDeviceMemoryProperties)X(GetPhysicalDeviceQueueFamilyProperties)X(GetPhysicalDeviceFormatProperties2)X(CreateDevice)X(GetDeviceQueue)X(AllocateMemory)X(FreeMemory)X(MapMemory)X(CreateBuffer)X(DestroyBuffer)X(GetBufferMemoryRequirements)X(BindBufferMemory)X(GetBufferDeviceAddress)X(CreateImage)X(DestroyImage)X(GetImageMemoryRequirements)X(BindImageMemory)X(CreateImageView)X(DestroyImageView)X(CreateSampler)X(CreateDescriptorSetLayout)X(CreateDescriptorPool)X(AllocateDescriptorSets)X(UpdateDescriptorSets)X(CreatePipelineLayout)X(CreateShaderModule)X(DestroyShaderModule)X(CreateGraphicsPipelines)X(CreateComputePipelines)X(CreatePipelineCache)X(DestroyPipelineCache)X(MergePipelineCaches)X(GetPipelineCacheData)X(DestroyPipeline)X(CreateCommandPool)X(ResetCommandPool)X(AllocateCommandBuffers)X(BeginCommandBuffer)X(EndCommandBuffer)X(QueueSubmit2)X(DeviceWaitIdle)X(CreateSemaphore)X(GetSemaphoreCounterValue)X(WaitSemaphores)X(CreateQueryPool)X(ResetQueryPool)X(GetQueryPoolResults)X(CmdWriteTimestamp2)X(CmdPipelineBarrier2)X(CmdBeginRendering)X(CmdEndRendering)X(CmdBindPipeline)X(CmdBindDescriptorSets)X(CmdSetViewport)X(CmdSetScissor)X(CmdSetCullMode)X(CmdSetFrontFace)X(CmdSetPrimitiveTopology)X(CmdSetDepthTestEnable)X(CmdSetDepthWriteEnable)X(CmdSetDepthCompareOp)X(CmdSetDepthBiasEnable)X(CmdSetDepthBias)X(CmdDraw)X(CmdDrawIndirect)X(CmdDrawIndexedIndirect)X(CmdDrawIndexed)X(CmdBindIndexBuffer)X(CmdDispatch)X(CmdCopyBuffer)X(CmdCopyBufferToImage)X(CmdCopyImageToBuffer)X(CmdCopyImage)X(CmdBlitImage)X(CmdFillBuffer)X(CmdClearColorImage)X(CmdClearDepthStencilImage)X(CreateInstance)
#define D(n) static PFN_vk##n n##_;
FNS(D)
#undef D
static PFN_vkGetInstanceProcAddr proc;
static void crumbs();static void faults();
static void trail(){void *t[24]={};const size_t at=(size_t)sys_base();const int n=sys_stack(t,24);fprintf(stderr,"[崩]");for(int i=0;i<n;i++)if((size_t)t[i]-at<0x10000000)fprintf(stderr," %zx",(size_t)t[i]-at);fputc('\n',stderr);fflush(stderr);}      // 自己喊停时也说清是谁叫来的
static string missing;static bool booted,ancient;                                        // 显卡这一层起来了没有。没起来就停下，多半是显卡或驱动不够格，要跟玩家说一声
#if defined(__ANDROID__)
#define SORRY() do{if(!booted)sys_sorry(ancient);}while(0)      // ancient：显卡真的太老，改我们的画法也救不了；别的起不来都请玩家发日志
#elif defined(_WIN32)
#define SORRY() do{if(!booted)sys_sorry();}while(0)
#else
#define SORRY() do{}while(0)
#endif
static bool perish(const char *why);static bool ownFell();static std::atomic<bool> gone{false};      // 手机上显卡掉了线（-4）：不当场停机。之后一样不再交，等存完档、跟玩家说一声再重开
#define OK(x) do{const VkResult r_=(x);if(r_<0&&!(r_==-4&&perish(#x))){if(r_==-4)ownFell(),faults(),crumbs();fprintf(stderr,"[显卡] 出错 %d：%s:%d %s\n",r_,__FILE__,__LINE__,#x);trail();SORRY();abort();}}while(0)
[[noreturn]] static void no(const char *f,...){va_list a;va_start(a,f);fprintf(stderr,"[显卡] ");vfprintf(stderr,f,a);fputc('\n',stderr);trail();SORRY();abort();}
// 有的驱动编不动某一个着色器。不为这一个停机：记一笔，有替身的换替身，没有的，用到它的那几下跳过。没内存、掉线（-1、-2、-4）照旧停
static bool broken(VkResult r){return r<0&&r!=-1&&r!=-2&&r!=-4;}static bool dud(VkResult r,const char *n){if(!broken(r))return false;fprintf(stderr,"[显卡] 没编成 %s（%d）\n",n,r);return true;}
static const std::map<string,string> understudy={{"canvasF34","canvasWholeF"},{"praca","pracaSafe"},{"pracaSafe","pracaPlain"}};      // 破了洞的帆 → 完整的帆。安卓模拟器底下的苹果编译器编不动前一个。海水、天空、船另有垫底的简单版，名字后头加 Plain，只有安卓带着（port/android/shade.py 的 plain）：骁龙 8 Gen 3 的一版驱动编不动海水，8 至尊版的一版编不动船（2026-12-26）
// 走查：NO_PIPE=名字,… 装作编不动这几个（按着色器自己的名字）
static string meek;      // 掉过线的手机，这几样直接用简单版（见 perish）
static bool flat_no(){static const bool y=getenv("NO_ROUGH");return y;}      // NO_ROUGH：走查时 NO_PIPE 点名的，关掉优化再编那次也算编不成
// 停在岸边那一大道（主画面里有陆地）的手机，单记一笔 gpu-shore，比第 2 档再往下退：1 是树和岸上不用 Flat 那份（见 cookRender），2 是房子、树、岸边小船都不画，只留地形、码头和船。见 shoreNote
static int shoreRung=0;static std::atomic<bool> flatOn{false};
static bool townSlow=false;      // 在城里停过的手机：广场和街上不“算”，改成“画”（gpu/lite.py），见 townNote、townDraw
static string dodge;      // 这款显卡一跑就掉线的几样，不管编不编得成都直接用替身，见 boot
static bool refused(const string &n){if(dodge.size()&&dodge.find(","+n+",")!=dodge.npos)return true;if(meek.size()&&meek.find(","+n+",")!=meek.npos)return true;static const string s=getenv("NO_PIPE")?","+string(getenv("NO_PIPE"))+",":"";return s.size()&&s.find(","+n+",")!=s.npos;}
enum{TEXES=8192,IMGS=4096,SMPS=256,CHUNK=SYS_PHONE?1<<20:4<<20,BAYS=SYS_PHONE?2:8,BAY=SYS_PHONE?2<<20:8<<20};      // CHUNK：每份活的零碎数据一开多大；BAYS：搬贴图的中转站闲着留几块。手机上内存要紧，都往小里开
struct Args{uint64_t ro,b[31];uint32_t t[64],s[16],own[16],grid[4],n[32];uint64_t none,log;};static_assert(sizeof(Args)==800);
static std::shared_mutex cacheGate;static bool apart,lone;      // apart：独立显卡。lone：核显，可“在显卡上”和“处理器读得快”没有一类内存两样都占（AMD 都这样）
static VkPhysicalDevice phys;static VkDevice dev;static VkQueue queue;static uint32_t family;static VkPhysicalDeviceMemoryProperties mem;static VkPhysicalDeviceProperties2 props;static VkPipelineCache cache;static string cacheAt;
static VkDescriptorSetLayout big,argl;static VkDescriptorPool pool;static VkDescriptorSet bigset;static VkPipelineLayout layout;static VkSemaphore line;static std::mutex gate,slotGate,submitGate,poolGate;static std::atomic<size_t> held;static std::atomic<bool> profile{false};static bool fine,probing;
static uint32_t nextTex=1,nextImg=1,nextSmp;static vector<uint32_t> freeTex,freeImg;static std::unordered_map<uint64_t,uint32_t> smps;
static int memType(uint32_t bits,VkMemoryPropertyFlags want,VkMemoryPropertyFlags nice,VkMemoryPropertyFlags avoid=0){int best=-1,score=-99;for(uint32_t i=0;i<mem.memoryTypeCount;i++){const auto f=mem.memoryTypes[i].propertyFlags;if(!(bits>>i&1)||(f&want)!=want)continue;const int s=2*__builtin_popcount(f&nice)-3*__builtin_popcount(f&avoid);if(s>score)score=s,best=(int)i;}return best;}
struct Slab;struct Mem{VkDeviceMemory m=0;size_t n=0;void *p=0;size_t at=0;Slab *of=0;uint32_t type=0;};
// SLOW=1：替身里慢的几样各花了处理器多少时间，退出时报
struct Slow{const char *n;std::atomic<uint64_t> ns{0},k{0};};static Slow slow[]={{"要显存"},{"译管线"},{"0 号参数再抄一份"},{"交活"},{"填参数"},{"解贴图"},{"放显存"},{"建贴图"}};
struct Tick{Slow &s;std::chrono::steady_clock::time_point t=std::chrono::steady_clock::now();Tick(int i):s(slow[i]){}~Tick(){const auto n=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-t).count();s.ns+=n;s.k++;static const bool say=getenv("SLOW")!=nullptr;if(say&&n>25000000)fprintf(stderr,"[卡] %s 一下 %.0f 毫秒，线程 %lu\n",s.n,n*1e-6,sys_thread());}};
// 显存一次要 4 MB 一整块，自己在里头分：一场海战有上千样东西，最小的才 128 字节，样样单要，手机有块数上限（模拟器更少，直接崩），小的还各占一整页。大过 1 MB 的单要。块开大了还不掉：原来 32 MB 一块，海拆了以后块块都剩一点在用，空占 167 MB
struct Slab{VkDeviceMemory m;void *p;size_t n;uint32_t type;int live=0;std::map<size_t,size_t> gaps;};      // gaps：空着的 起点 → 长度
static std::mutex slabGate;static std::map<uint32_t,vector<Slab*>> *slabs;
// 要不到显存不停机，一样一样退（2026-12-27 内测，RTX 3060 Ti 8 GB 出航就停）。主板没开 Resizable BAR 时，“在显卡上、处理器又写得到”的那一堆只有 256 兆，每帧的小块全往那儿要，几十块就满了，另外 8 GB 还空着
// 走查：SMALL_BAR=兆数，装作那一堆只有这么大；SMALL_VRAM=兆数，装作显卡一共只有这么多
static std::atomic<size_t> usedBy[32];static bool budgeted;static VkInstance inst;extern "C" void kit_strained(void);
static size_t fakeRoom(const char *n){const char *e=getenv(n);return e?size_t(atoll(e))<<20:0;}
static bool shelfOf(uint32_t type){const auto f=mem.memoryTypes[type].propertyFlags;return apart&&f&VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT&&f&VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;}
static size_t shelfRoom(uint32_t type){static const size_t fake=fakeRoom("SMALL_BAR");const size_t n=mem.memoryHeaps[mem.memoryTypes[type].heapIndex].size;return fake?std::min(fake,n):n;}
static bool narrow(uint32_t type){return shelfOf(type)&&shelfRoom(type)<size_t(1)<<30;}
static VkResult whole(size_t n,uint32_t type,bool addr,bool map,const void *next,void **p,VkDeviceMemory *m){
 static const size_t bar=fakeRoom("SMALL_BAR"),vram=fakeRoom("SMALL_VRAM");if(bar&&shelfOf(type)&&usedBy[type]+n>bar)return VK_ERROR_OUT_OF_DEVICE_MEMORY;
 if(vram&&mem.memoryTypes[type].propertyFlags&VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT){size_t k=n;for(uint32_t i=0;i<mem.memoryTypeCount;i++)if(mem.memoryTypes[i].propertyFlags&VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)k+=usedBy[i];if(k>vram)return VK_ERROR_OUT_OF_DEVICE_MEMORY;}
 VkMemoryAllocateFlagsInfo f{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO,next,VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT};VkMemoryAllocateInfo a{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,addr?(const void*)&f:next,n,type};VkResult r=AllocateMemory_(dev,&a,0,m);if(r<0)return r;
 if(map&&(r=MapMemory_(dev,*m,0,VK_WHOLE_SIZE,0,p))<0){FreeMemory_(dev,*m,0);*m=0;return r;}usedBy[type]+=n;return VK_SUCCESS;}
static void unwhole(VkDeviceMemory m,uint32_t type,size_t n){FreeMemory_(dev,m,0);usedBy[type]-=n;}
// 每一堆多大、这会儿还能给多少，开机和要不到的时候写进日志
static void heaps(const char *when){VkPhysicalDeviceMemoryBudgetPropertiesEXT b{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT};VkPhysicalDeviceMemoryProperties2 q{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2,budgeted?&b:nullptr};auto f=(PFN_vkGetPhysicalDeviceMemoryProperties2)proc(inst,"vkGetPhysicalDeviceMemoryProperties2");if(!f)return;f(phys,&q);string o;
 for(uint32_t i=0;i<mem.memoryHeapCount;i++){size_t ours=0;bool hv=false;for(uint32_t k=0;k<mem.memoryTypeCount;k++)if(mem.memoryTypes[k].heapIndex==i)ours+=usedBy[k],hv|=mem.memoryTypes[k].propertyFlags&VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;char t[200];snprintf(t,sizeof t,"%s第 %u 堆%s%s %zu 兆，我们用了 %zu",i?"；":"",i,mem.memoryHeaps[i].flags&VK_MEMORY_HEAP_DEVICE_LOCAL_BIT?"（显卡上":"（内存里",hv?"，处理器写得到）":"）",size_t(mem.memoryHeaps[i].size>>20),ours>>20);o+=t;if(budgeted){snprintf(t,sizeof t,"，系统说最多给 %zu、已占 %zu",size_t(b.heapBudget[i]>>20),size_t(b.heapUsage[i]>>20));o+=t;}}
 fprintf(stderr,"[显存] %s：%s\n",when,o.c_str());o.clear();
#if !SYS_PHONE
 fprintf(stderr,"[显存] 　%s\n",sys_promised().c_str());
#endif
 for(uint32_t k=0;k<mem.memoryTypeCount;k++){const auto p=mem.memoryTypes[k].propertyFlags;char t[120];snprintf(t,sizeof t,"%s%u 类在 %u 堆 %x 用了 %zu",k?"；":"",k,mem.memoryTypes[k].heapIndex,p,usedBy[k]>>20);o+=t;}if(SYS_PHONE)fprintf(stderr,"[显存] 　%s\n",o.c_str());}      // 手机：哪一类放了多少。华为 Maleoon 连平铺一张图都慢十倍（2026-12-27），查是不是图放错了地方
// 骁龙 8 系（Adreno 8xx）：不落地的图也给真内存。三回掉线都死在帆影那一道（某位玩家），它和别的道不一样的就是这张只在片内存里待着的深度图；
// 猜是道小、驱动改成直接往内存里画，那儿却没有内存。多占四五十兆，画面不变。GROUND=1 别的显卡也这样，走查用
static bool grounded=false;
// 按下标读缓冲时，下标夹不夹在缓冲里：Mali 会提前去做 if 里没走到的读，见 air.py 的 CAGE。CAGE=1 别的显卡也夹，CAGE=0 不夹，走查用。2 是夹的同时记账，只有试用包的着色器认
// 联发科的手机，这版驱动停过、退过档的（gpu-way）。造设备的时候 ways 还没读，先看一眼
static bool fellBefore(){if(!SYS_PHONE)return false;if(getenv("CAGE"))return true;if(props.properties.vendorID!=0x13b5)return false;const char *h=getenv("GAME_HOME");unsigned d=0;int k=0;if(FILE *f=h?fopen((string(h)+"/gpu-way").c_str(),"r"):nullptr){if(fscanf(f,"%x %d",&d,&k)!=2)k=0;fclose(f);}return k>0&&d==props.properties.driverVersion;}
static uint32_t caged=0;static bool canCount=false;
static size_t hoard=0;      // 还掉的显存攒到多少才真还，0 是有空就还
static int trying=0;      // 停到底以后换的第几种画法，见 rounds
static void purge();
// 往一种显存里放：小的从大块里切，大的单要。要不到回错误，不停机
static VkResult put(size_t size,size_t align,uint32_t type,bool addr,bool map,const void *next,Mem &o){const bool lazy=mem.memoryTypes[type].propertyFlags&VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT;o={};o.type=type;
 if(lazy||size>1<<20){o.n=size;return whole(size,type,addr,map,next,&o.p,&o.m);}
 const size_t al=std::max<size_t>(align,256),n=(size+al-1)/al*al;o.n=n;Hold l(slabGate);if(!slabs)slabs=new std::map<uint32_t,vector<Slab*>>;auto &all=(*slabs)[type<<2|addr<<1|map];      // 缓冲和图分开放：有的显卡不许它们挨着
 auto cut=[&](Slab *s){for(auto g=s->gaps.begin();g!=s->gaps.end();++g){const size_t a=(g->first+al-1)/al*al,end=g->first+g->second;if(a+n>end)continue;const size_t from=g->first;s->gaps.erase(g);if(a>from)s->gaps[from]=a-from;if(end>a+n)s->gaps[a+n]=end-a-n;s->live++;o.m=s->m;o.at=a;o.of=s;if(map)o.p=(char*)s->p+a;return true;}return false;};
 for(Slab *s:all)if(cut(s))return VK_SUCCESS;
 auto s=new Slab;s->n=4<<20;s->p=nullptr;s->type=type;if(const VkResult r=whole(s->n,type,addr,map,0,&s->p,&s->m);r<0){delete s;return r;}s->gaps[0]=s->n;all.push_back(s);if(!cut(s))no("4 MB 里放不下 %zu",n);return VK_SUCCESS;}
static double ticking(){static const auto from=std::chrono::steady_clock::now();return std::chrono::duration<double>(std::chrono::steady_clock::now()-from).count();}      // 头一回要显存到现在几秒
static Mem take(VkMemoryRequirements r,VkMemoryPropertyFlags want,VkMemoryPropertyFlags nice,VkMemoryPropertyFlags avoid,bool addr,const void *next=0){Tick tk(0);
 const bool map=want&VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;uint32_t bits=r.memoryTypeBits;bool swept=false;int tries=0;const VkMemoryPropertyFlags first=want;VkResult last=VK_SUCCESS;Mem o;static const int pinch=getenv("PINCH")?atoi(getenv("PINCH")):0;static std::atomic<int> pinched;      // PINCH=n：装作中转内存有 n 回哪一种都要不到，走查用
 for(;;){const int type=memType(bits,want,nice,avoid);
  if(type<0){if(want&VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT){want&=~VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;continue;}      // 显卡上一点没有了：放内存里，慢些，画得出来
   if(!last)no("没有合用的显存种类 %x",want);
   // 哪一种都没有了：还掉备用的、降一档画质，等别人松手，三秒里反复再要。中转内存从前不走这一步，一回要不到就停机（2026-12-28 内测 某位玩家，4 GB 显存，差 12 兆）
   if(tries++<30&&booted){kit_strained();if(tries==1||tries%8==0)purge();std::this_thread::sleep_for(std::chrono::milliseconds(100));bits=r.memoryTypeBits;want=first;continue;}
   heaps("都要不到了");
#if !SYS_PHONE
  VkDeviceSize card=0;for(uint32_t i=0;i<mem.memoryHeapCount;i++)if(mem.memoryHeaps[i].flags&VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)card=std::max(card,mem.memoryHeaps[i].size);
  if(last==-1||!apart||held<card/2){extern size_t w_lack;extern unsigned long long w_lackAt;w_lack=r.size,w_lackAt=GetTickCount64();}      // 核显用的就是内存；独显的显存还空着大半却要不到，是系统的内存给光了。弹框要说内存不够（room_win.inc）
#endif
  no("要不到 %zu 兆（%d）",size_t(r.size>>20),last);}
  if(narrow(type)&&(!map||usedBy[type]+std::max<size_t>(r.size,4<<20)>shelfRoom(type)/2)){bits&=~(1u<<type);if(!last)last=VK_ERROR_OUT_OF_DEVICE_MEMORY;continue;}      // 那一小堆只放处理器每帧要写的，而且只占一半，剩下的驱动自己要用
  const VkResult k=map&&booted&&pinch&&r.size>=(8u<<20)&&ticking()>40&&pinched<pinch?(pinched++,VK_ERROR_OUT_OF_DEVICE_MEMORY):put(r.size,r.alignment,type,addr,map,next,o);if(k>=0){if(tries)fprintf(stderr,"[显存] 等了 %d 回，要到了\n",tries);break;}if(k!=VK_ERROR_OUT_OF_DEVICE_MEMORY&&k!=VK_ERROR_OUT_OF_HOST_MEMORY&&k!=VK_ERROR_MEMORY_MAP_FAILED)OK(k);while(gone)std::this_thread::sleep_for(std::chrono::seconds(1));/* 掉了线，真要不到：停在这儿等重开 */last=k;
  static std::atomic<int> told;if(const int n=++told;!(n&(n-1))){char t[120];snprintf(t,sizeof t,"第 %d 回要不到，这回要 %zu KB、第 %d 种（%d）",n,size_t(r.size>>10),type,k);heaps(t);}
  if(!map){kit_strained();if(!swept){swept=true;purge();continue;}}      // 图和显卡私有的：先把收着没用的真还掉，原样再要一回
  bits&=~(1u<<type);}
 held+=o.n;return o;}
static void give(Mem &o){Slab *s=o.of;if(!s){unwhole(o.m,o.type,o.n);o={};return;}
 Hold l(slabGate);auto b=s->gaps.emplace(o.at,o.n).first;if(auto a=std::next(b);a!=s->gaps.end()&&b->first+b->second==a->first)b->second+=a->second,s->gaps.erase(a);if(b!=s->gaps.begin())if(auto a=std::prev(b);a->first+a->second==b->first)a->second+=b->second,s->gaps.erase(b);o={};
 if(--s->live)return;for(auto &e:*slabs){auto &v=e.second;auto k=std::find(v.begin(),v.end(),s);if(k==v.end())continue;for(Slab *x:v)if(x!=s&&!x->live){v.erase(k);unwhole(s->m,s->type,s->n);delete s;return;}return;}}      // 空的留一块，免得来回要
// MEMLIST=文件：显存每一笔是谁要的（大小、是什么、一路叫过来的地址）。每创新高写一份“文件.最高”，叫 mtl_memlist("") 时写一份眼下的。量占用用，平时不记
struct Owed{size_t n;string what;void *pc[12];int k;};static std::mutex owedGate;static std::map<std::pair<VkDeviceMemory,size_t>,Owed> owed;static bool owing(){static const bool on=getenv("MEMLIST")!=nullptr;return on;}
extern "C" void mtl_memlist(const char *tail);static void owe(const Mem &m,const string &what){if(!owing())return;Owed o{m.n,what};o.k=sys_stack(o.pc,12);{Hold l(owedGate);owed[{m.m,m.at}]=o;}static std::atomic<size_t> top;if(held>top+(8<<20)){top=held.load();mtl_memlist(".最高");}}static void paid(const Mem &m){if(!owing())return;Hold l(owedGate);owed.erase({m.m,m.at});}
extern "C" void mtl_memlist(const char *tail){if(!owing())return;FILE *f=fopen((string(getenv("MEMLIST"))+tail).c_str(),"w");if(!f)return;Hold l(owedGate);for(auto &e:owed){fprintf(f,"%zu\t%s\t",e.second.n,e.second.what.c_str());for(int i=0;i<e.second.k;i++)fprintf(f,"%lx ",(unsigned long)((char*)e.second.pc[i]-(char*)sys_base()));fputc('\n',f);}size_t gap=0;{Hold s(slabGate);if(slabs)for(auto &v:*slabs)for(Slab *x:v.second)for(auto &g:x->gaps)gap+=g.second;}fprintf(f,"%zu\t大块里空着的\t\n%zu\t记着没还的\t\n",gap,held.load());fclose(f);}
struct RawBuf{VkBuffer b=0;Mem m;uint64_t at=0;};
// 显卡停了，驱动说得出错在哪个地址的（VK_EXT_device_fault，骁龙 8 系都有）：记着每块缓冲占哪一段、谁开的，还掉的也留最近五百块，好对回去
struct Span{size_t n;double born,gone;void *pc[5];int k;};static PFN_vkGetDeviceFaultInfoEXT faultInfo;static bool byWhom=false;/* 连谁开的也记：只给骁龙 8 系，见 boot */static std::mutex spanGate;static std::map<uint64_t,Span> spans;static std::deque<std::pair<uint64_t,Span>> past;
static void spanOn(const RawBuf &b,size_t n){if(!(faultInfo||trying)||!b.at)return;Span s{n,CACurrentMediaTime(),0};if(byWhom)s.k=sys_stack(s.pc,5);Hold l(spanGate);spans[b.at]=s;}
static void spanOff(uint64_t at){if(!(faultInfo||trying)||!at)return;Hold l(spanGate);auto i=spans.find(at);if(i==spans.end())return;i->second.gone=CACurrentMediaTime();past.push_back(*i);spans.erase(i);if(past.size()>512)past.pop_front();}
static void whose(uint64_t at){const double now=CACurrentMediaTime();auto tell=[&](const char *how,uint64_t b,const Span &s){fprintf(stderr,"[掉线]     %s %llx 起 %zu 字节，差 %lld，开了 %.1f 秒",how,(unsigned long long)b,s.n,(long long)(at-b),now-s.born);if(s.gone)fprintf(stderr,"，还了 %.2f 秒",now-s.gone);for(int i=0;i<s.k;i++)fprintf(stderr," %lx",(unsigned long)((char*)s.pc[i]-(char*)sys_base()));fputc('\n',stderr);};
 Hold l(spanGate);auto i=spans.upper_bound(at);if(i!=spans.end())tell("后头最近的",i->first,i->second);if(i!=spans.begin()){--i;tell(at<i->first+i->second.n?"正在":"前头最近的",i->first,i->second);}for(auto &e:past)if(at>=e.first&&at<e.first+e.second.n)tell("已经还掉的",e.first,e.second);}
static void lies(uint64_t at);
static void faults(){if(!faultInfo){uint64_t top=0;{Hold l(spanGate);if(spans.size())top=std::prev(spans.end())->first;}lies(top);return;}VkDeviceFaultCountsEXT n{VK_STRUCTURE_TYPE_DEVICE_FAULT_COUNTS_EXT};VkResult r=faultInfo(dev,&n,nullptr);if(r<0){fprintf(stderr,"[掉线] 问不到出错的地址（%d）\n",r);return;}
 vector<VkDeviceFaultAddressInfoEXT> a(n.addressInfoCount);vector<VkDeviceFaultVendorInfoEXT> v(n.vendorInfoCount);n.vendorBinarySize=0;VkDeviceFaultInfoEXT i{VK_STRUCTURE_TYPE_DEVICE_FAULT_INFO_EXT};i.pAddressInfos=a.data();i.pVendorInfos=v.data();r=faultInfo(dev,&n,&i);
 fprintf(stderr,"[掉线] 驱动说：%s（%d），地址 %u 处，别的 %u 条\n",r<0?"":i.description,r,n.addressInfoCount,n.vendorInfoCount);if(r<0)return;static const char *const K[]={"没说","读了不该读的","写了不该写的","执行了不该执行的","停在指令（不知道哪种）","停在指令（读写错了）","停在指令（出错）"};
 for(uint32_t k=0;k<n.addressInfoCount&&k<16;k++){const uint64_t at=a[k].reportedAddress;fprintf(stderr,"[掉线]   %s %llx，准到 %llx\n",K[MIN(6u,uint32_t(a[k].addressType))],(unsigned long long)at,(unsigned long long)a[k].addressPrecision);whose(at);lies(at);}
 for(uint32_t k=0;k<n.vendorInfoCount&&k<16;k++)fprintf(stderr,"[掉线]   厂商：%s %llx %llx\n",v[k].description,(unsigned long long)v[k].vendorFaultCode,(unsigned long long)v[k].vendorFaultData);}
static RawBuf rawBuf(size_t n,VkMemoryPropertyFlags want,VkMemoryPropertyFlags nice,VkMemoryPropertyFlags avoid=0){VkBufferCreateInfo c{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};c.size=(n+15)&~size_t(15);c.usage=VK_BUFFER_USAGE_TRANSFER_SRC_BIT|VK_BUFFER_USAGE_TRANSFER_DST_BIT|VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT|VK_BUFFER_USAGE_STORAGE_BUFFER_BIT|VK_BUFFER_USAGE_INDEX_BUFFER_BIT|VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT|VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;RawBuf o;OK(CreateBuffer_(dev,&c,0,&o.b));VkMemoryRequirements r;GetBufferMemoryRequirements_(dev,o.b,&r);o.m=take(r,want,nice,avoid,true);owe(o.m,want&VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT?"缓冲":"缓冲（显卡私有）");OK(BindBufferMemory_(dev,o.b,o.m.m,o.m.at));VkBufferDeviceAddressInfo i{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,0,o.b};o.at=GetBufferDeviceAddress_(dev,&i);spanOn(o,c.size);return o;}
// 显存攒着还：核显手上有活时把别的图的内存还给系统，它正在算的那一道会缺页掉线（群战连打几场必现；一张不还就永远不死）。先记在这儿，等显卡手上没活的空当一起真还，见 sweep
#ifndef SPARE_MOST                                        // 两个数各平台自己给（mtl_win.inc、mtl_and.inc），没给就按手机的来
#define SPARE_MOST 0      // 拆下来的画布最多收着多少重用。手机上内存要紧，又没见过那个毛病：不收，照常还
#endif
#ifndef DEAD_MOST
#define DEAD_MOST (64u<<20)      // 等着还的攒到多少，就不等空当、停一下显卡强还
#endif
struct Dead{VkImage im;VkBuffer b;Mem m;};static std::mutex deadGate;static vector<Dead> dead;static std::atomic<size_t> deadBytes;
static void bury(VkImage im,VkBuffer b,const Mem &m){if(!im&&!b)return;paid(m);held-=m.n;deadBytes+=m.n;Hold l(deadGate);dead.push_back({im,b,m});}
static void drop(RawBuf &b){Tick tk(6);if(!b.b)return;spanOff(b.at);bury(0,b.b,b.m);b={};}
enum{HV=VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,DL=VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,HC=VK_MEMORY_PROPERTY_HOST_CACHED_BIT};
// ---------- 格式 ----------
struct Fmt{VkFormat f;int bytes,block;};
static bool astcs,bcs,ordered,aniso,clampBias;      // 这块显卡认不认手机贴图、电脑贴图；同一点能不能按次序读回再写
static Fmt fmt(MTLPixelFormat f){switch(f){
 case MTLPixelFormatR8Unorm:return {VK_FORMAT_R8_UNORM,1,1};case MTLPixelFormatR16Unorm:return {VK_FORMAT_R16_UNORM,2,1};case MTLPixelFormatR16Float:return {VK_FORMAT_R16_SFLOAT,2,1};case MTLPixelFormatRG8Unorm:return {VK_FORMAT_R8G8_UNORM,2,1};case MTLPixelFormatR32Uint:return {VK_FORMAT_R32_UINT,4,1};case MTLPixelFormatR32Float:return {VK_FORMAT_R32_SFLOAT,4,1};
 case MTLPixelFormatRG16Unorm:return {VK_FORMAT_R16G16_UNORM,4,1};case MTLPixelFormatRG16Float:return {VK_FORMAT_R16G16_SFLOAT,4,1};case MTLPixelFormatRGBA8Unorm:return {VK_FORMAT_R8G8B8A8_UNORM,4,1};case MTLPixelFormatRGBA8Unorm_sRGB:return {VK_FORMAT_R8G8B8A8_SRGB,4,1};case MTLPixelFormatBGRA8Unorm:return {VK_FORMAT_B8G8R8A8_UNORM,4,1};case MTLPixelFormatBGRA8Unorm_sRGB:return {VK_FORMAT_B8G8R8A8_SRGB,4,1};
 case MTLPixelFormatA8Unorm:return {VK_FORMAT_R8_UNORM,1,1};case MTLPixelFormatR8Uint:return {VK_FORMAT_R8_UINT,1,1};case MTLPixelFormatR16Uint:return {VK_FORMAT_R16_UINT,2,1};case MTLPixelFormatRG16Uint:return {VK_FORMAT_R16G16_UINT,4,1};case MTLPixelFormatRGBA8Uint:return {VK_FORMAT_R8G8B8A8_UINT,4,1};case MTLPixelFormatRGB10A2Unorm:return {VK_FORMAT_A2B10G10R10_UNORM_PACK32,4,1};case MTLPixelFormatRG11B10Float:return {VK_FORMAT_B10G11R11_UFLOAT_PACK32,4,1};case MTLPixelFormatRG32Float:return {VK_FORMAT_R32G32_SFLOAT,8,1};case MTLPixelFormatRGBA16Unorm:return {VK_FORMAT_R16G16B16A16_UNORM,8,1};case MTLPixelFormatRGBA16Float:return {VK_FORMAT_R16G16B16A16_SFLOAT,8,1};case MTLPixelFormatRGBA32Float:return {VK_FORMAT_R32G32B32A32_SFLOAT,16,1};
 case MTLPixelFormatBC1_RGBA:return {VK_FORMAT_BC1_RGBA_UNORM_BLOCK,8,4};case MTLPixelFormatBC3_RGBA:return {VK_FORMAT_BC3_UNORM_BLOCK,16,4};case MTLPixelFormatBC4_RUnorm:return {VK_FORMAT_BC4_UNORM_BLOCK,8,4};case MTLPixelFormatBC5_RGUnorm:return {VK_FORMAT_BC5_UNORM_BLOCK,16,4};case MTLPixelFormatBC7_RGBAUnorm:return {VK_FORMAT_BC7_UNORM_BLOCK,16,4};
 
#define ASTC(b) case MTLPixelFormatASTC_##b##x##b##_LDR:return astcs?Fmt{VK_FORMAT_ASTC_##b##x##b##_UNORM_BLOCK,16,b}:Fmt{VK_FORMAT_R8G8B8A8_UNORM,4,1};
 ASTC(4)ASTC(5)ASTC(6)ASTC(8)
#undef ASTC

 case MTLPixelFormatDepth16Unorm:return {VK_FORMAT_D16_UNORM,2,1};case MTLPixelFormatDepth32Float:return {VK_FORMAT_D32_SFLOAT,4,1};case MTLPixelFormatInvalid:return {VK_FORMAT_UNDEFINED,0,1};default:no("没登记的贴图格式 %llu",(unsigned long long)f);}}
static int astc(MTLPixelFormat f){return astcs?0:f==MTLPixelFormatASTC_4x4_LDR?4:f==MTLPixelFormatASTC_5x5_LDR?5:f==MTLPixelFormatASTC_6x6_LDR?6:f==MTLPixelFormatASTC_8x8_LDR?8:0;}      // 手机用的压缩格式，电脑显卡不认：载入时解成 RGBA8（ARM 自家的解码器，和苹果显卡解出来的一样）。发布时该离线转成 BC7，省四分之三显存
#if SYS_PHONE
static void unpack(int,const uint8_t*,size_t,size_t,size_t,uint8_t*){no("这块显卡不认手机贴图，手机包里又没带解码器");}
#else
static void unpack(int b,const uint8_t *p,size_t row,size_t w,size_t h,uint8_t *to){
 Tick tk(5); const size_t across=(w+b-1)/b,down=(h+b-1)/b;vector<uint8_t> t;if(row!=across*16){t.resize(across*16*down);for(size_t y=0;y<down;y++)memcpy(&t[y*across*16],p+y*row,across*16);p=t.data();}
 // 解码器用完放回池子接着用（开一个就要算几毫秒的表，占 14.8 兆，不能一条线程留一个：线程没了它还在）；大图按块行切条，几条线程一起解。以前单线程现开现解，进广场要卡近一秒
 auto part=[=](size_t from,size_t rows){static std::mutex pg;static vector<astcenc_context*> kept[9];astcenc_context *x=nullptr;{Hold l(pg);if(!kept[b].empty())x=kept[b].back(),kept[b].pop_back();}
  // 解码器只在浮点“就近取整”时肯开工，也只有这样解得对。别家钻进来的程序会改线程的取整方式，这里拨成平常的，解完还回去。要不到内存（一个 14.8 兆）就等别的线程用完接着用。
  // 十秒还不成，这一块先画成灰的，不停机，往后只试一下、不再等，成了一回就照常（2026-12-27 内测 某位玩家：一开就停在这儿，那时没写错误号，不知是哪一样）
  const struct Round{unsigned was=_mm_getcsr();Round(){_mm_setcsr(0x1f80);}~Round(){_mm_setcsr(was);}}round;if((round.was^0x1f80)&0xe040){static std::atomic<bool> told;if(!told.exchange(true))fprintf(stderr,"[显卡] 有别的程序把浮点取整改了（%x），解贴图时先拨回来\n",round.was);}
  static std::atomic<bool> dry;for(int tries=0;!x;tries++){_mm_setcsr(0x1f80);astcenc_config c;const char *at="配置";astcenc_error e=astcenc_config_init(ASTCENC_PRF_LDR,b,b,1,ASTCENC_PRE_FAST,ASTCENC_FLG_DECOMPRESS_ONLY,&c);if(!e)at="开工",e=getenv("ASTC_POOR")&&tries<atoi(getenv("ASTC_POOR"))?ASTCENC_ERR_OUT_OF_MEM:astcenc_context_alloc(&c,1,&x);if(!e){dry=false;break;}      // ASTC_POOR=次数：走查，装作头几回要不到
   x=nullptr;static std::atomic<int> said;if(const int n=++said;!(n&(n-1)))fprintf(stderr,"[显卡] 第 %d 回贴图解码器起不来：%s那一步，%s，取整 %x，%d 见方，内存还能要 %zu 兆\n",n,at,astcenc_get_error_string(e),round.was,b,sys_free()>>20);
   if(tries>=(dry?0:200)){if(!dry.exchange(true))fprintf(stderr,"[显卡] 贴图解码器一直起不来，解不出的先画成灰的\n");for(size_t k=from*b*w,n=MIN(h,(from+rows)*b)*w;k<n;k++)((uint32_t*)to)[k]=0x00808080;return;}
   std::this_thread::sleep_for(std::chrono::milliseconds(50));Hold l(pg);if(!kept[b].empty())x=kept[b].back(),kept[b].pop_back();}
  void *sl=to+from*b*w*4;astcenc_image im{(unsigned)w,(unsigned)MIN(h-from*b,rows*b),1,ASTCENC_TYPE_U8,&sl};const astcenc_swizzle sw{ASTCENC_SWZ_R,ASTCENC_SWZ_G,ASTCENC_SWZ_B,ASTCENC_SWZ_A};if(astcenc_decompress_image(x,p+from*across*16,across*16*rows,&im,&sw,0))no("贴图解不开");astcenc_decompress_reset(x);{Hold l(pg);if(kept[b].size()<4){kept[b].push_back(x);x=nullptr;}}if(x)astcenc_context_free(x);};
 const size_t step=MAX(size_t(1),size_t(65536/(across*b*b))),n=(down+step-1)/step;if(n<2){part(0,down);return;}dispatch_apply(n,dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^(size_t i){part(i*step,MIN(step,down-i*step));});
}
#endif
static bool deep(MTLPixelFormat f){return f==MTLPixelFormatDepth16Unorm||f==MTLPixelFormatDepth32Float;}static VkImageAspectFlags side(MTLPixelFormat f){return deep(f)?VK_IMAGE_ASPECT_DEPTH_BIT:VK_IMAGE_ASPECT_COLOR_BIT;}
// ---------- 采样器：照苹果编码的那串数字造 ----------
static float half(unsigned h){const int e=h>>10&31;const float m=(h&1023)/1024.f;return e==31?1000.f:e?ldexpf(1+m,e-15):ldexpf(m,-14);}
static uint32_t sampler(uint64_t k){
 Hold l(slotGate);auto i=smps.find(k);if(i!=smps.end())return i->second;auto way=[](unsigned v){return v==1?VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE:v==2?VK_SAMPLER_ADDRESS_MODE_REPEAT:v==3?VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT:VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;};
 VkSamplerCreateInfo c{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};c.addressModeU=way(k&7);c.addressModeV=way(k>>3&7);c.addressModeW=way(k>>6&7);c.magFilter=(VkFilter)(k>>9&3);c.minFilter=(VkFilter)(k>>11&3);const unsigned mip=k>>13&3;c.mipmapMode=mip==2?VK_SAMPLER_MIPMAP_MODE_LINEAR:VK_SAMPLER_MIPMAP_MODE_NEAREST;c.minLod=half(k>>24&0xffff);c.maxLod=mip?half(k>>40&0xffff):.25f;
 const unsigned an=(k>>20&15)+1;c.anisotropyEnable=an>1&&aniso;c.maxAnisotropy=aniso?an:1;const unsigned cmp=k>>16&15;static const VkCompareOp op[9]={VK_COMPARE_OP_NEVER,VK_COMPARE_OP_LESS,VK_COMPARE_OP_LESS_OR_EQUAL,VK_COMPARE_OP_GREATER,VK_COMPARE_OP_GREATER_OR_EQUAL,VK_COMPARE_OP_EQUAL,VK_COMPARE_OP_NOT_EQUAL,VK_COMPARE_OP_ALWAYS,VK_COMPARE_OP_NEVER};c.compareEnable=cmp<8;c.compareOp=op[cmp>8?8:cmp];const unsigned bc=k>>56&3;c.borderColor=bc==2?VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE:bc==1?VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK:VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
 VkSampler s;OK(CreateSampler_(dev,&c,0,&s));const uint32_t n=nextSmp++;if(n>=SMPS)no("采样器太多");VkDescriptorImageInfo d{s};VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,0,bigset,2,n,1,VK_DESCRIPTOR_TYPE_SAMPLER,&d};UpdateDescriptorSets_(dev,1,&w,0,0);smps[k]=n;return n;
}
static uint32_t slot(VkImageView v,bool write){Hold l(slotGate);auto &f=write?freeImg:freeTex;uint32_t n;if(!f.empty())n=f.back(),f.pop_back();else n=write?nextImg++:nextTex++;if(n>=(write?IMGS:TEXES))no("贴图表满了");VkDescriptorImageInfo d{0,v,VK_IMAGE_LAYOUT_GENERAL};VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,0,bigset,write?1u:0u,n,1,write?VK_DESCRIPTOR_TYPE_STORAGE_IMAGE:VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,&d};UpdateDescriptorSets_(dev,1,&w,0,0);return n;}
// ---------- 对象 ----------
static bool glassy,waits;extern "C" void stage_glass(void){glassy=true;}      // 要上屏：设备得带着交换链造；waits：驱动能说哪张几时上的屏
#include "mtl_old.inc"
@class VDevice,VTexture;static VDevice *theDev;static vector<id> *born;static void remember(id x){if(probing){Hold l(gate);born->push_back(x);}}
@interface VRes:NSObject{@public std::atomic<bool> late;std::atomic<uint8_t> by;/* 显卡上哪一类活写过：1 画，2 算，4 搬 */MTLStorageMode mode;uint64_t seen,hot,zeroed;const char *who;/* 算的活写过它、给它清过零，那份活的号，见 drains */}@property(copy) NSString *label;@end
@implementation VRes @synthesize label;-(id<MTLDevice>)device{return (id<MTLDevice>)theDev;}-(MTLStorageMode)storageMode{return mode;}-(id<MTLHeap>)heap{return nil;}-(void)makeAliasable{}-(MTLPurgeableState)setPurgeableState:(MTLPurgeableState)s{return MTLPurgeableStateNonVolatile;}@end
size_t readable(const void*,size_t);
@interface VBuffer:VRes<MTLBuffer>{@public char *own;      // 独立显卡：r 在显存里，own 是内存里给处理器读写的那份，写过的页交活前搬过去
 RawBuf r;size_t n;void *mine;void(^bye)(void*,NSUInteger);std::once_flag once;}-(void)here;@end      // late：借来的还没抄
@implementation VBuffer -(void)here{if(!late)return;std::call_once(once,^{memcpy(own?own:(char*)r.m.p,mine,readable(mine,n));if(own)[self didModifyRange:NSMakeRange(0,n)];if(bye)bye(mine,n);bye=nil;mine=nil;late=false;});}-(NSUInteger)length{return n;}-(void*)contents{[self here];return own?own:(char*)r.m.p;}-(NSUInteger)allocatedSize{return r.m.n;}-(void)didModifyRange:(NSRange)q{}-(id<MTLTexture>)newTextureWithDescriptor:(MTLTextureDescriptor*)d offset:(NSUInteger)o bytesPerRow:(NSUInteger)k{id<MTLTexture> t=[(id<MTLDevice>)(id)theDev newTextureWithDescriptor:d];const bool lent=late&&readable((const char*)mine+o,k*d.height)>=k*d.height;[t replaceRegion:MTLRegionMake2D(0,0,d.width,d.height) mipmapLevel:0 withBytes:(lent?(const char*)mine:(const char*)self.contents)+o bytesPerRow:k];return t;}-(void)dealloc{drop(r);if(own)sys_unwatch(own);if(bye)bye(mine,n);}@end
struct Bay{RawBuf b;size_t n=0,at=0;int busy=0;};static vector<Bay*> bays,idle;      // 往显存搬贴图用的中转：一块八兆（手机两兆），一张张切着用。busy 是正在往里写、还没登记的
struct Later{Bay *from;VkImage to;VkBufferImageCopy c;id keep;bool packed;};static vector<VkImageMemoryBarrier2> fresh;static vector<Later> uploads;static vector<std::pair<VkImage,VkImageAspectFlags>> blankI;static vector<id> newborn;      // 新图留到清完零那批活做完：游戏会刚开一张就换大的，不留住，显卡正清着图就没了（读坏地址，显卡重置）
static vector<std::pair<VkBuffer,id>> blankB;
static Bay *berth(size_t n,size_t *at){n=(n+255)&~size_t(255);auto fits=[&]{return !bays.empty()&&bays.back()->at+n<=bays.back()->n;};Bay *made=nullptr;for(;;){{Hold l(gate);
  if(!fits()){Bay *b=made;made=nullptr;if(!b&&n<=BAY&&!idle.empty())b=idle.back(),idle.pop_back();if(b)b->at=0,bays.push_back(b);}
  if(fits()){if(made)made->at=0,idle.push_back(made);Bay *b=bays.back();*at=b->at;b->at+=n;b->busy++;return b;}}
 made=new Bay;made->n=MAX(n,size_t(BAY));made->b=rawBuf(made->n,HV,0,DL);}}      // 新的在锁外头要：要不到时得等显卡做完、还备用的，交活的那头也要这把锁
// 新图、从内存搬进来的内容：下回交活之前先办
@interface VTexture:VRes<MTLTexture>{@public VkImage im;Mem m;MTLPixelFormat pf;MTLTextureType ty;MTLTextureUsage us;uint32_t w,h,d,layers,mips,samples,baseLevel,baseLayer;VTexture *parent;MTLTextureSwizzleChannels sw;bool swung;uint32_t st,si;std::map<uint32_t,VkImageView> rt;VkImageView vt,vi;std::shared_ptr<vector<uint8_t>> strip;}@end
static VkComponentMapping turned(VTexture *t);
// 画布不还给系统，连同它的视图、大表里的号原样收着，下回要一样的直接拿：核显上画布的内存一还、地址让新图领走，新图头几十帧里就会缺页掉线（VULKANCOMPUTE_PAGEFAULT）；
// 群战收场重搭海时一次换几百张，连打几场必现，跟还的时候显卡忙不忙无关，跟大表换不换号也无关，只要不还就永远不死。海重搭要的正好是同一套，造图也省了。只收 768 兆，再多才真还最早的
typedef std::array<uint32_t,10> Shape;struct Spare{Shape k;VkImage im;Mem m;uint32_t st,si;std::map<uint32_t,VkImageView> rt;VkImageView vt,vi;};static std::list<Spare> spares;static size_t spareBytes;      // slotGate 管着
static Shape shapeOf(VTexture *t){return {uint32_t(t->pf),uint32_t(t->ty),uint32_t(t->us),uint32_t(t->mode),t->w,t->h,t->d,t->layers,t->mips,t->samples};}
// 独立显卡一共多少显存（兆往上取的字节数），核显回 0。SMALL_VRAM=兆 装作只有这么多
static size_t roomy(){if(props.properties.deviceType!=VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)return 0;size_t n=0;for(uint32_t i=0;i<mem.memoryHeapCount;i++)if(mem.memoryHeaps[i].flags&VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)n=MAX(n,size_t(mem.memoryHeaps[i].size));if(const char *s=getenv("SMALL_VRAM"))n=MIN(n,size_t(atof(s)*1048576));return n;}
extern "C" int gpu_tight(void){return roomy()&&roomy()<(5ull<<30);}      // 四个 G 的独立显卡：头一回打开默认用性能模式（display.inc）
static size_t spareMost(){static const size_t n=roomy()&&roomy()<(5ull<<30)?MIN(size_t(SPARE_MOST),size_t(160u<<20)):SPARE_MOST;return n;}      // 四五个 G 以下的独立显卡只收 160 兆：收着的也占显存
static void scrap(Spare &x){if(x.st)freeTex.push_back(x.st),DestroyImageView_(dev,x.vt,0);if(x.si)freeImg.push_back(x.si),DestroyImageView_(dev,x.vi,0);for(auto &e:x.rt){if(dated)unframe(e.second);DestroyImageView_(dev,e.second,0);}bury(x.im,0,x.m);}
static VkImageView view(VTexture *t,VkImageViewType k,uint32_t level,uint32_t levels,uint32_t layer,uint32_t n,VkImageUsageFlags us){VkImageViewUsageCreateInfo u{VK_STRUCTURE_TYPE_IMAGE_VIEW_USAGE_CREATE_INFO,0,us};VkImageViewCreateInfo c{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,&u,0,t->im,k,fmt(t->pf).f,us==VK_IMAGE_USAGE_SAMPLED_BIT?turned(t):VkComponentMapping{},{side(t->pf),level,levels,layer,n}};VkImageView v;OK(CreateImageView_(dev,&c,0,&v));return v;}
static VkImageViewType kindOf(VTexture *t){return t->ty==MTLTextureType3D?VK_IMAGE_VIEW_TYPE_3D:t->ty==MTLTextureType2DArray?VK_IMAGE_VIEW_TYPE_2D_ARRAY:t->ty==MTLTextureTypeCube?VK_IMAGE_VIEW_TYPE_CUBE:VK_IMAGE_VIEW_TYPE_2D;}
static uint32_t sampled(VTexture *t){if(!t->st){if(t->samples>1)no("采样多重采样的图");t->vt=view(t,kindOf(t),t->baseLevel,t->mips,t->baseLayer,t->layers,VK_IMAGE_USAGE_SAMPLED_BIT);t->st=slot(t->vt,false);}return t->st;}
static bool old8=false,elite=false;static bool open_(VTexture *t){return t->us&MTLTextureUsageShaderWrite||((!SYS_PHONE||old8)&&t->us&MTLTextureUsageRenderTarget&&(t->pf==MTLPixelFormatRGBA16Float||t->pf==MTLPixelFormatR16Float));}      // 造的时候带没带“可写”：说了要写的都带；电脑上 16 位小数的画布不说也带
// NO_STORE=80 装作这种格式的图写不了：写了等于没写，也不报错（华为 Maleoon 上 BGRA 就这样；模拟器和高通明说写不了、硬写却写得进去，照不出来）
static bool barred(MTLPixelFormat f){static const int no=getenv("NO_STORE")?atoi(getenv("NO_STORE")):0;return no&&int(f)==no;}static VTexture *sink(void);
static uint32_t stored(VTexture *t){if(barred(t->pf)&&t!=sink())return stored(sink());if(!t->si){if(!open_(t))fprintf(stderr,"[RED] %ux%u 格式 %d 的图造时没说要写，写不进去\n",t->w,t->h,int(t->pf));t->vi=view(t,kindOf(t),t->baseLevel,1,t->baseLayer,t->layers,VK_IMAGE_USAGE_STORAGE_BIT);t->si=slot(t->vi,true);}return t->si;}
static VkImageView target(VTexture *t,uint32_t level,uint32_t layer){const uint32_t k=level<<16|layer;auto i=t->rt.find(k);if(i!=t->rt.end())return i->second;return t->rt[k]=view(t,VK_IMAGE_VIEW_TYPE_2D,t->baseLevel+level,1,t->baseLayer+layer,1,deep(t->pf)?VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT:VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);}
static VkImage root(VTexture *t){return t->im;}static std::mutex stripGate;      // 管 VTexture 的 strip
static void wait(uint64_t v);static std::atomic<uint64_t> sent;
static VkComponentMapping turned(VTexture *t){if(t->swung){auto c=[](MTLTextureSwizzle s){return s==MTLTextureSwizzleZero?VK_COMPONENT_SWIZZLE_ZERO:s==MTLTextureSwizzleOne?VK_COMPONENT_SWIZZLE_ONE:VkComponentSwizzle(VK_COMPONENT_SWIZZLE_R+(s-MTLTextureSwizzleRed));};return {c(t->sw.red),c(t->sw.green),c(t->sw.blue),c(t->sw.alpha)};}if(t->pf==MTLPixelFormatA8Unorm)return {VK_COMPONENT_SWIZZLE_ZERO,VK_COMPONENT_SWIZZLE_ZERO,VK_COMPONENT_SWIZZLE_ZERO,VK_COMPONENT_SWIZZLE_R};return {};}
@implementation VTexture
-(id<MTLBuffer>)buffer{return nil;}-(id<MTLTexture>)parentTexture{return parent;}-(id<MTLTexture>)newTextureViewWithPixelFormat:(MTLPixelFormat)f textureType:(MTLTextureType)t levels:(NSRange)l slices:(NSRange)s swizzle:(MTLTextureSwizzleChannels)c{VTexture *v=(VTexture*)[self newTextureViewWithPixelFormat:f textureType:t levels:l slices:s];v->sw=c;v->swung=true;return v;}
#define G(n,v) -(NSUInteger)n{return v;}
G(width,w)G(height,h)G(depth,d)G(arrayLength,layers)G(mipmapLevelCount,mips)G(sampleCount,samples)-(MTLPixelFormat)pixelFormat{return pf;}-(MTLTextureType)textureType{return ty;}-(MTLTextureUsage)usage{return us;}-(NSUInteger)allocatedSize{return m.n;}
-(void)dealloc{Hold l(slotGate);if(!parent&&!im)return;Spare x{parent?Shape{}:shapeOf(self),im,m,st,si,std::move(rt),vt,vi};if(parent){x.im=0;x.m={};scrap(x);return;}
 if(!(us&(MTLTextureUsageShaderWrite|MTLTextureUsageRenderTarget))){scrap(x);return;}held-=m.n;spareBytes+=m.n;spares.push_back(std::move(x));while(spareBytes>spareMost()){auto &o=spares.front();spareBytes-=o.m.n;held+=o.m.n;scrap(o);spares.pop_front();}}
-(void)replaceRegion:(MTLRegion)r mipmapLevel:(NSUInteger)l slice:(NSUInteger)s withBytes:(const void*)p bytesPerRow:(NSUInteger)b bytesPerImage:(NSUInteger)i{
 const Fmt f=fmt(pf);const size_t rows=(r.size.height+f.block-1)/f.block,tight=(r.size.width+f.block-1)/f.block*f.bytes;if(!i)i=b*rows;Later u;size_t off;u.from=berth(tight*rows*r.size.depth,&off);char *room=(char*)u.from->b.m.p+off;if(const int k=astc(pf))unpack(k,(const uint8_t*)p,b,r.size.width,r.size.height,(uint8_t*)room);else for(size_t z=0;z<r.size.depth;z++)for(size_t y=0;y<rows;y++)memcpy(room+(z*rows+y)*tight,(const char*)p+z*i+y*b,tight);
 u.to=im;u.c={off,0,0,{side(pf),uint32_t(baseLevel+l),uint32_t(baseLayer+s),1},{int(r.origin.x),int(r.origin.y),int(r.origin.z)},{uint32_t(r.size.width),uint32_t(r.size.height),uint32_t(r.size.depth)}};u.keep=self;u.packed=f.block>1;if(f.block>1||astc(pf)){std::lock_guard<std::mutex> q(stripGate);strip.reset();}Hold g(gate);u.from->busy--;uploads.push_back(u);}
-(void)replaceRegion:(MTLRegion)r mipmapLevel:(NSUInteger)l withBytes:(const void*)p bytesPerRow:(NSUInteger)b{[self replaceRegion:r mipmapLevel:l slice:0 withBytes:p bytesPerRow:b bytesPerImage:0];}
// 素材箱左边一条是参数表（pack.h 的 pack_cell），街上广场上每帧都要看几格。真去问显卡要排队等它回话，上屏那条线就停在那儿：头一回把整条抄下来留着，往后只看抄件
static constexpr size_t STRIP=72;      // 72：4、6、8 的倍数，5 的往上凑
-(void)getBytes:(void*)p bytesPerRow:(NSUInteger)b fromRegion:(MTLRegion)r mipmapLevel:(NSUInteger)l{
 const size_t k=astc(pf)?astc(pf):fmt(pf).block,wide=k>1&&(astc(pf)||fmt(pf).bytes==16)?std::min<size_t>((STRIP+k-1)/k*k,w):0;
 if(k<2||l||r.origin.x+r.size.width>wide||r.size.width>k*2||(us&(MTLTextureUsageShaderWrite|MTLTextureUsageRenderTarget))){[self cells:p bytesPerRow:b fromRegion:r mipmapLevel:l];return;}
 const size_t row=(wide+k-1)/k*16,down=(h+k-1)/k;std::shared_ptr<vector<uint8_t>> s;{std::lock_guard<std::mutex> g(stripGate);s=strip;}
 if(!s){s=std::make_shared<vector<uint8_t>>(row*down);[self cells:s->data() bytesPerRow:row fromRegion:MTLRegionMake2D(0,0,wide,h) mipmapLevel:0];std::lock_guard<std::mutex> g(stripGate);strip=s;}
 for(size_t y=0;y<(r.size.height+k-1)/k;y++)memcpy((uint8_t*)p+y*b,s->data()+(r.origin.y/k+y)*row+r.origin.x/k*16,(r.size.width+k-1)/k*16);}
-(void)cells:(void*)p bytesPerRow:(NSUInteger)b fromRegion:(MTLRegion)r mipmapLevel:(NSUInteger)l{
 // 手机压缩格式载进来就解成了像素，有人要读原来的一块（pack.h 的参数表，整块同色）：照同色块的写法还原
 if(const int k=astc(pf)){const size_t w=r.size.width,h=r.size.height;vector<uint8_t> v(w*h*4);[self px:v.data() bytesPerRow:w*4 fromRegion:r mipmapLevel:l];for(size_t y=0;y<h;y+=k)for(size_t x=0;x<w;x+=k){uint8_t *z=(uint8_t*)p+y/k*b+x/k*16;static const uint8_t same[8]={0xfc,0xfd,255,255,255,255,255,255};memcpy(z,same,8);for(int c=0;c<4;c++)z[8+2*c]=z[9+2*c]=v[(y*w+x)*4+c];}return;}
 [self px:p bytesPerRow:b fromRegion:r mipmapLevel:l];}
// 恒不空：app/shelf.h 见了就不拿它去寄存。贴图在显存里，读回来抄进文件再抄回去只有白干，电脑也不缺这点地方
-(struct __IOSurface*)iosurface{return (struct __IOSurface*)1;}
-(void)px:(void*)p bytesPerRow:(NSUInteger)b fromRegion:(MTLRegion)r mipmapLevel:(NSUInteger)l{const NSUInteger k=fmt(pf).block;[self getBytes:p bytesPerRow:b bytesPerImage:b*((r.size.height+k-1)/k) fromRegion:r mipmapLevel:l slice:0];/* 压缩格式一行是一行块：照像素行算会多写三倍，把调用那头的栈踩了 */}
-(void)getBytes:(void*)p bytesPerRow:(NSUInteger)b bytesPerImage:(NSUInteger)m fromRegion:(MTLRegion)r mipmapLevel:(NSUInteger)l slice:(NSUInteger)sl{id<MTLCommandQueue> q=[(id<MTLDevice>)theDev newCommandQueue];const size_t n=m*r.size.depth;id<MTLBuffer> o=[(id<MTLDevice>)theDev newBufferWithLength:n options:MTLResourceStorageModeShared];id<MTLCommandBuffer> c=[q commandBuffer];id<MTLBlitCommandEncoder> e=[c blitCommandEncoder];[e copyFromTexture:self sourceSlice:sl sourceLevel:l sourceOrigin:r.origin sourceSize:r.size toBuffer:o destinationOffset:0 destinationBytesPerRow:b destinationBytesPerImage:m];[e endEncoding];[c commit];[c waitUntilCompleted];memcpy(p,o.contents,n);}
-(id<MTLTexture>)newTextureViewWithPixelFormat:(MTLPixelFormat)f textureType:(MTLTextureType)t levels:(NSRange)l slices:(NSRange)s{VTexture *v=[VTexture new];v->im=im;v->mode=mode;v->pf=f;v->ty=t;v->us=us;v->w=MAX(1u,w>>l.location);v->h=MAX(1u,h>>l.location);v->d=ty==MTLTextureType3D?MAX(1u,d>>l.location):1;v->layers=s.length;v->mips=l.length;v->samples=samples;v->baseLevel=baseLevel+l.location;v->baseLayer=baseLayer+s.location;v->parent=self;if(fmt(f).f!=fmt(pf).f&&!(us&MTLTextureUsagePixelFormatView))no("换格式看同一张图，造的时候没说");return v;}
-(id<MTLTexture>)newTextureViewWithPixelFormat:(MTLPixelFormat)f{return [self newTextureViewWithPixelFormat:f textureType:ty levels:NSMakeRange(0,mips) slices:NSMakeRange(0,layers)];}
@end
static VTexture *blank[6];                                 // 没绑贴图的格子：读到的是零，和 Metal 一样
static VTexture *sink(void){return blank[3];}
// ---------- 描述 ----------
#define SYN(...) @synthesize __VA_ARGS__;
@implementation MTLTextureDescriptor SYN(pixelFormat,textureType,width,height,depth,arrayLength,mipmapLevelCount,sampleCount,storageMode,usage)-(instancetype)init{textureType=MTLTextureType2D;pixelFormat=MTLPixelFormatRGBA8Unorm;width=height=depth=arrayLength=mipmapLevelCount=sampleCount=1;usage=MTLTextureUsageShaderRead;return self;}
+(instancetype)texture2DDescriptorWithPixelFormat:(MTLPixelFormat)f width:(NSUInteger)w height:(NSUInteger)h mipmapped:(BOOL)m{MTLTextureDescriptor *d=[self new];d.pixelFormat=f;d.width=w;d.height=h;if(m){NSUInteger n=1,k=MAX(w,h);while(k>>=1)n++;d.mipmapLevelCount=n;}return d;}@end
@implementation MTLHeapDescriptor SYN(size,storageMode,hazardTrackingMode)@end
@implementation MTLFunctionConstantValues{@public std::map<uint32_t,uint32_t> v;bool real;}-(void)setConstantValue:(const void*)p type:(MTLDataType)t atIndex:(NSUInteger)i{real|=t==MTLDataTypeFloat;v[i]=t==MTLDataTypeBool?*(const uint8_t*)p:*(const uint32_t*)p;}@end
@implementation MTLBinaryArchiveDescriptor SYN(url)@end
@implementation MTLRenderPipelineColorAttachmentDescriptor SYN(pixelFormat,blendingEnabled,sourceRGBBlendFactor,destinationRGBBlendFactor,sourceAlphaBlendFactor,destinationAlphaBlendFactor,rgbBlendOperation,alphaBlendOperation,writeMask)-(instancetype)init{sourceRGBBlendFactor=sourceAlphaBlendFactor=MTLBlendFactorOne;writeMask=MTLColorWriteMaskAll;return self;}@end
@implementation MTLColorArr1{MTLRenderPipelineColorAttachmentDescriptor *a[8];}-(MTLRenderPipelineColorAttachmentDescriptor*)objectAtIndexedSubscript:(NSUInteger)i{if(!a[i])a[i]=[MTLRenderPipelineColorAttachmentDescriptor new];return a[i];}@end
@implementation MTLRenderPipelineDescriptor SYN(vertexFunction,fragmentFunction,colorAttachments,depthAttachmentPixelFormat,rasterSampleCount,binaryArchives,label,inputPrimitiveTopology,stencilAttachmentPixelFormat,alphaToCoverageEnabled,alphaToOneEnabled,rasterizationEnabled)-(NSUInteger)sampleCount{return rasterSampleCount;}-(void)setSampleCount:(NSUInteger)n{rasterSampleCount=n;}-(instancetype)init{rasterizationEnabled=YES;colorAttachments=[MTLColorArr1 new];rasterSampleCount=1;return self;}@end
@implementation MTLComputePipelineDescriptor SYN(computeFunction,binaryArchives,label)@end
@implementation MTLDepthStencilDescriptor SYN(depthCompareFunction,depthWriteEnabled)-(instancetype)init{depthCompareFunction=MTLCompareFunctionAlways;return self;}@end
@implementation MTLRenderPassAttachmentDescriptor SYN(texture,resolveTexture,level,slice,loadAction,storeAction,clearColor,clearDepth)-(instancetype)init{clearColor=MTLClearColorMake(0,0,0,1);clearDepth=1;return self;}@end
@implementation MTLColorArr2{MTLRenderPassAttachmentDescriptor *a[8];}-(MTLRenderPassAttachmentDescriptor*)objectAtIndexedSubscript:(NSUInteger)i{if(!a[i])a[i]=[MTLRenderPassAttachmentDescriptor new];return a[i];}@end
@implementation MTLRenderPassDescriptor SYN(colorAttachments,depthAttachment,renderTargetWidth,renderTargetHeight,renderTargetArrayLength)-(instancetype)init{colorAttachments=[MTLColorArr2 new];depthAttachment=[MTLRenderPassAttachmentDescriptor new];return self;}+(instancetype)renderPassDescriptor{return [self new];}@end
@implementation MTLSamplerDescriptor SYN(minFilter,magFilter,mipFilter,sAddressMode,tAddressMode,rAddressMode,maxAnisotropy,lodMinClamp,lodMaxClamp,normalizedCoordinates,compareFunction,label)-(instancetype)init{lodMaxClamp=1000;maxAnisotropy=1;normalizedCoordinates=YES;return self;}@end
@interface VTap:NSObject<MTLSamplerState>{@public uint32_t n;}@end @implementation VTap @end
@interface VBeat:NSObject<MTLSharedEvent>{@public std::mutex g;std::condition_variable c;uint64_t sent,done;}@property(copy) NSString *label;@end @implementation VBeat @synthesize label;-(uint64_t)signaledValue{return done;}-(void)setSignaledValue:(uint64_t)v{{Hold l(g);done=v;sent=MAX(sent,v);}c.notify_all();}@end
@implementation MTLArchitecture{@public NSString *n;}-(NSString*)name{return n;}@end
// ---------- 着色器库 ----------
struct Info{string stage;struct T{int kind;bool w,both=false;};      /* both：又读又写，读的那半用只读表的号 */std::map<int,T> tex;std::map<int,bool> buf;vector<uint32_t> own;vector<string> in,out;vector<int> color,fc;std::map<int,int> tg;bool fetch=false,barrier=false,kills=false;int p0=0;};
@interface VLibrary:NSObject<MTLLibrary>{@public bool own;/* 画捏的船的那两份 */string dir;RawBuf ro;size_t roN;std::map<string,Info> all;std::set<string> loose;/* 显卡不会“同一点按次序读回再写”时换用的那几个，在 free/ 底下 */bool sets;std::atomic<bool> *lacking;/* 缺过专用版没有：同一个库文件开几回都共用这一格 */std::set<string> spared;/* 备了专用版的那几个小程序：只有它们的通用版不编 */}@property(copy) NSString *label;@end @implementation VLibrary @synthesize label;
-(id<MTLFunction>)newFunctionWithName:(NSString*)n{return [self newFunctionWithName:n constantValues:nil error:nil];}@end
struct Words{NSData *d;const uint32_t *data()const{return (const uint32_t*)d.bytes;}size_t size()const{return d.length/4;}operator vector<uint32_t>()const{return {data(),data()+size()};}};      // 着色器原文：映射着文件，不抄。抄的话一条管线留一份，一场单挑攒 84 MB
@interface VFunction:NSObject<MTLFunction>{@public VLibrary *lib;string n;const Info *i;Words code;std::map<uint32_t,uint32_t> fc;}@end @implementation VFunction -(NSString*)name{return [NSString stringWithUTF8String:n.c_str()];}-(MTLFunctionType)functionType{return i->stage=="vertex"?MTLFunctionTypeVertex:i->stage=="fragment"?MTLFunctionTypeFragment:MTLFunctionTypeKernel;}-(NSDictionary*)functionConstantsDictionary{NSMutableDictionary *d=[NSMutableDictionary dictionary];for(int k:i->fc)d[@(k)]=@(k);return d;}@end
static thread_local void *lastOwn;static thread_local string ownDir;
static std::mutex ownGate;static VLibrary *openLib(string p);static void seatWarm(VLibrary *l);      // 算船的位置那道开机就编，见 seat.inc
@implementation VLibrary(Make)-(NSArray*)functionNames{NSMutableArray *a=[NSMutableArray array];for(auto &e:all)[a addObject:@(e.first.c_str())];return a;}-(void)newFunctionWithName:(NSString*)n constantValues:(MTLFunctionConstantValues*)c completionHandler:(void(^)(id<MTLFunction>,NSError*))b{NSError *e=nil;id<MTLFunction> f=[self newFunctionWithName:n constantValues:c error:&e];b(f,e);}-(id<MTLFunction>)newFunctionWithName:(NSString*)n constantValues:(MTLFunctionConstantValues*)c error:(NSError**)e{
 if(c&&c->real&&!c->v.empty()){string at,say;for(auto &x:c->v){float f;memcpy(&f,&x.second,4);char b[32];snprintf(b,32,"%g",f);at+=(at.empty()?"":"_")+string(b);say+=" "+string(b);}static std::map<string,VLibrary*> *own=new std::map<string,VLibrary*>;const string d=dir+"/own/"+at;Hold l(ownGate);auto i=own->find(d);if(i==own->end())i=own->emplace(d,openLib(d)).first;if(i->second)return [i->second newFunctionWithName:n];static std::map<string,int> *told=new std::map<string,int>;if(!(*told)[d]++)fprintf(stderr,"[着色器] 没备专用的 %s%s\n",dir.substr(dir.rfind('/')+1).c_str(),say.c_str());*lacking=true;ownDir.clear();if(e)*e=[NSError say:@"没备这一份"];return nil;}      // 按场面写死常量的（一律浮点）：own.py 提前备好的整份
 auto k=all.find(n.UTF8String);if(k==all.end()){if(e)*e=[NSError say:[NSString stringWithFormat:@"没转过的着色器 %@",n]];return nil;}VFunction *f=[VFunction new];f->lib=self;f->n=k->first;f->i=&k->second;if(c)f->fc=c->v;NSData *d=[NSData dataWithContentsOfFile:[NSString stringWithFormat:@"%s/%s%@.spv",dir.c_str(),loose.count(n.UTF8String)?"free/":"",n] options:NSDataReadingMappedIfSafe error:nil];if(!d)no("缺 %s/%s.spv",dir.c_str(),n.UTF8String);f->code={d};return f;}@end
// 着色器用 GUARD=1 转的才往里记：前 64 KB 是账（每个程序 16 字节：几次、哪号缓冲、偏到哪、多长），后面是越界时改去的安全内存
static RawBuf guardLog;static std::map<uint32_t,string> guardNames;static std::mutex guardGate;      // 开机时几十条线程一起开库，都往这张名册里写

static void guards(){if(!guardLog.m.p)return;auto w=(const uint32_t*)guardLog.m.p;for(int i=0;i<4096;i++)if(w[4*i])fprintf(stderr,caged>1?"[夹到] %s 第 %u 号缓冲，偏到 %d，长 %u，共 %u 次\n":"[越界] %s 第 %u 号缓冲，偏到 %d，长 %u，共 %u 次\n",guardNames[i].c_str(),w[4*i+1],int(w[4*i+2]),w[4*i+3],w[4*i]);}
static VLibrary *openLib(string p){
 const auto dot=p.rfind(".metallib");if(dot!=p.npos)p=p.substr(0,dot)+".vk";NSData *j=[NSData dataWithContentsOfFile:[NSString stringWithFormat:@"%s/shaders.json",p.c_str()]];if(!j)return nil;NSDictionary *d=[NSJSONSerialization JSONObjectWithData:j options:0 error:nil];VLibrary *l=[VLibrary new];l->dir=p;l->own=p.ends_with("_own.vk");{static std::mutex g;static std::map<string,std::atomic<bool>*> *all=new std::map<string,std::atomic<bool>*>;Hold h(g);auto &x=(*all)[p];if(!x)x=new std::atomic<bool>(false);l->lacking=x;}l->sets=sys_there((p+"/own").c_str());if(l->sets)if(DIR *h=opendir((p+"/own").c_str())){while(dirent *e=readdir(h))if(e->d_name[0]!='.')if(DIR *q=opendir((p+"/own/"+e->d_name).c_str())){while(dirent *x=readdir(q)){const string f=x->d_name;if(f.ends_with(".spv"))l->spared.insert(f.substr(0,f.size()-4));}closedir(q);break;}closedir(h);}NSData *ro=[NSData dataWithContentsOfFile:[NSString stringWithFormat:@"%s/ro.bin",p.c_str()]];l->ro=rawBuf(MAX(ro.length,16),HV,DL);if(ro.length)memcpy(l->ro.m.p,ro.bytes,ro.length);l->roN=ro.length;if(getenv("GUARD")){Hold g(guardGate);for(NSString *n in d){uint32_t h=~0u;for(const char *q=n.UTF8String;*q;q++){h^=(uint8_t)*q;for(int i=0;i<8;i++)h=h>>1^(h&1?0xedb88320u:0);}guardNames[~h%4096]=n.UTF8String;}}
 if(!ordered)if(NSData *f=[NSData dataWithContentsOfFile:[NSString stringWithFormat:@"%s/free/shaders.json",p.c_str()]]){NSDictionary *w=[NSJSONSerialization JSONObjectWithData:f options:0 error:nil];NSMutableDictionary *k=[d mutableCopy];for(NSString *n in w)k[n]=w[n],l->loose.insert(n.UTF8String);d=k;}
 for(NSString *n in d){NSDictionary *s=d[n];Info i;i.stage=[s[@"stage"] UTF8String];for(NSString *k in s[@"tex"]){NSDictionary *t=s[@"tex"][k];const string y=[t[@"type"] UTF8String];i.tex[k.intValue]={y.find("texture3d")!=y.npos?2:y.find("_array")!=y.npos?1:0,(bool)[t[@"w"] boolValue],y.find("read_write")!=y.npos};}for(NSString *k in s[@"buf"])i.buf[k.intValue]=[s[@"buf"][k][@"w"] boolValue];for(NSNumber *x in s[@"own"])i.own.push_back(sampler(x.unsignedLongLongValue));for(NSString *x in s[@"in"])i.in.push_back(x.UTF8String);for(NSString *x in s[@"out"])i.out.push_back(x.UTF8String);for(NSNumber *x in s[@"color"])i.color.push_back(x.intValue);for(NSNumber *x in s[@"fc"])i.fc.push_back(x.intValue);for(NSString *k in s[@"tg"])i.tg[k.intValue]=[s[@"tg"][k] intValue];i.fetch=[s[@"fetch"] boolValue];i.p0=[s[@"p0"] intValue];i.kills=[s[@"kills"] boolValue];i.barrier=[s[@"barrier"] boolValue];l->all[n.UTF8String]=i;}
 return l;
}
struct Spec{vector<VkSpecializationMapEntry> e;vector<uint32_t> v;VkSpecializationInfo i;void put(uint32_t id,uint32_t x){e.push_back({id,uint32_t(v.size()*4),4});v.push_back(x);}const VkSpecializationInfo *get(){i={(uint32_t)e.size(),e.data(),v.size()*4,v.data()};return &i;}};
static std::set<uint32_t> lacks;                           // 这台没有的着色器本事（SPIR-V 的编号），开机时记下，见 need()
static thread_local VkResult modBad;                        // 驱动不收哪一个着色器：不为一个停机，记下来交给 dud
static VkShaderModule module_(const vector<uint32_t> &c,const string &n){for(size_t k=5;k<c.size()&&(c[k]&0xffff)==17&&c[k]>>16;k+=c[k]>>16)if(lacks.count(c[k+1])){modBad=VK_ERROR_FEATURE_NOT_PRESENT;return 0;}static const char *fake=getenv("BAD_SHADE");if(fake&&(string(",")+fake+",").find(","+n+",")!=string::npos){modBad=(VkResult)-3;return 0;}      /* BAD_SHADE=名字,名字：装作驱动不收，走查用 */ static const int cold=getenv("COLD")?atoi(getenv("COLD")):0;vector<uint32_t> other;const auto *src=&c;if(cold){other=c;other[2]^=cold<<16;src=&other;}if(dated){if(!cold)other=c;lower(other);src=&other;}      /* COLD=随便一个数：改掉“谁生成的”那个字，驱动自己存的译文就认不出，量头一次打开要多久 */ VkShaderModuleCreateInfo m{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,0,0,src->size()*4,src->data()};VkShaderModule o=0;const VkResult r=CreateShaderModule_(dev,&m,0,&o);if(r<0&&r!=-4){modBad=r;return 0;}OK(r);return o;}
static std::map<string,std::vector<vector<uint32_t>>> *shapes;static bool shapesNew;      // 哪个小程序按什么尺寸派过
std::atomic<int> kit_jobs_done{0},kit_jobs_all{0};      // 按大小算，不按条数：大的一条顶几十条小的
// 正在编的也折算一点进度：大的先上，一条要几十秒，光数编完的，准备页会在 0% 停很久。每条越编越接近它那一份，编完才给满
static std::mutex handGate;static std::map<const void*,std::pair<int,double>> hands;double kit_jobs_part(){Hold l(handGate);double s=0;for(auto &h:hands)s+=h.second.first*.9*(1-exp((h.second.second-CACurrentMediaTime())/12));return s;}
// 起一条栈够大的线程。电脑版的线程栈在链接时就给了 64 兆；安卓的 std::thread 只有 1 兆，高通的编译器用穿了就闪退，头一次准备画面必崩（2026-12-27，8 Gen 2、SM8850 都是）。只占地址，用到才占内存
static void stout(std::function<void()> f){
#if SYS_PHONE
 pthread_attr_t a;pthread_attr_init(&a);pthread_attr_setstacksize(&a,64u<<20);pthread_attr_setdetachstate(&a,PTHREAD_CREATE_DETACHED);auto *go=new std::function<void()>(std::move(f));pthread_t t;const int e=pthread_create(&t,&a,[](void *p)->void*{auto *g=(std::function<void()>*)p;(*g)();delete g;return nullptr;},go);pthread_attr_destroy(&a);if(!e)return;f=std::move(*go);delete go;fprintf(stderr,"[显卡] 开不出 64 兆栈的线程 %d，用平常的\n",e);
#endif
 std::thread(std::move(f)).detach();}
struct Crew{std::mutex g;std::condition_variable c,idle;int busy=0;bool low;static inline thread_local bool mine=false;std::multimap<size_t,std::packaged_task<void()>,std::greater<size_t>> q;      // 按大小排，大的先上：最长的一条四十多秒，放到最后就干等它
 Crew(int n,bool l=false):low(l){for(int i=0;i<n;i++)hire();}bool dry(){Hold l(g);return q.empty();}
 void hire(){stout([this]{mine=true;if(low)sys_low();for(;;){int kg=0;std::packaged_task<void()> t;{std::unique_lock<std::mutex> l(g);c.wait(l,[&]{return !q.empty();});t=std::move(q.begin()->second);kg=int((q.begin()->first&((size_t(1)<<40)-1))/16)+60;q.erase(q.begin());busy++;}{Hold l(handGate);hands[&t]={kg,CACurrentMediaTime()};}@autoreleasepool{t();}{Hold l(handGate);hands.erase(&t);kit_jobs_done+=kg;}{Hold l(g);if(!--busy&&q.empty())idle.notify_all();}}});}
 std::shared_future<void> give(std::function<void()> f,size_t size=0){std::packaged_task<void()> t(std::move(f));auto r=t.get_future().share();{Hold l(g);q.emplace(size,std::move(t));}kit_jobs_all+=int((size&((size_t(1)<<40)-1))/16)+60;c.notify_one();return r;}};static Crew &crew(){static Crew *c=new Crew(MAX(1,int(std::thread::hardware_concurrency())-2),true);return *c;}
// 存盘的管线，末尾带长度和校验。写坏的（磁盘满、断电、边译边存只取到半截）驱动会拒收，从前一拒收就停机，坏文件又一直留着，
// 玩家就是“玩了一次，之后就打不开”（2026-12-26 内测）。现在写不全不换名；读的时候对不上就丢掉，从空的重备
struct Tail{char m[8];uint64_t n,h;};static const char TAIL[9]="UW4PIPE1";
static uint64_t sumPipes(const char *p,size_t n){uint64_t h=0xcbf29ce484222325ull^n,x;for(;n>=8;p+=8,n-=8){memcpy(&x,p,8);h=(h^x)*0x100000001b3ull;h^=h>>29;}x=0;memcpy(&x,p,n);return (h^x)*0x100000001b3ull;}
static void keepPipes(){size_t n=0;if(GetPipelineCacheData_(dev,cache,&n,0)!=VK_SUCCESS||!n)return;vector<char> v(n);if(GetPipelineCacheData_(dev,cache,&n,v.data())!=VK_SUCCESS)return;      // VK_INCOMPLETE：两次之间又长了，这回不存
 Tail t{{},n,sumPipes(v.data(),n)};memcpy(t.m,TAIL,8);const string to=cacheAt+".new";FILE *f=fopen(to.c_str(),"wb");if(!f)return;bool ok=fwrite(v.data(),1,n,f)==n&&fwrite(&t,sizeof t,1,f)==1&&!fflush(f);
#ifdef _WIN32
 ok&=!_commit(_fileno(f));
#else
 ok&=!fsync(fileno(f));
#endif
 ok&=!fclose(f);if(ok){sys_swap(to.c_str(),cacheAt.c_str());fprintf(stderr,"[管线] 存盘 %.1f MB\n",n/1e6);}else{fprintf(stderr,"[管线] 没存全，不要了\n");remove(to.c_str());}}
static void loadPipes(){NSData *old=[NSData dataWithContentsOfFile:@(cacheAt.c_str())];size_t n=0;if(old.length){Tail t{};if(old.length>sizeof t)memcpy(&t,(const char*)old.bytes+old.length-sizeof t,sizeof t);
  if(!memcmp(t.m,TAIL,8)&&t.n==old.length-sizeof t&&t.h==sumPipes((const char*)old.bytes,t.n))n=t.n;else{fprintf(stderr,"[管线] 存的那份坏了，或者是旧写法，丢掉重备\n");remove(cacheAt.c_str());}}
 VkPipelineCacheCreateInfo c{VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO,0,0,n,n?old.bytes:0};VkResult r=CreatePipelineCache_(dev,&c,0,&cache);if(r<0&&n){fprintf(stderr,"[管线] 驱动不收存的那份（%d），丢掉重备\n",r);remove(cacheAt.c_str());c.initialDataSize=0;c.pInitialData=0;r=CreatePipelineCache_(dev,&c,0,&cache);}OK(r);}      // 驱动译好的管线留在盘上，下回秒开
// 先译（app/warm.inc）一档一档等：这边造管线是交了就回，等的时候要连这些线程手上的一起等完，“这一档译好了”才是真的。译完顺手存盘，半路停机也不白译
bool kit_prep;bool kit_idle(){auto &c=crew();Hold l(c.g);return !c.busy&&c.q.empty();}bool kit_spare(){static const int half=MAX(1,int(std::thread::hardware_concurrency())/2-1);auto &c=crew();Hold l(c.g);return c.q.empty()&&c.busy<half;}      // spare：队里没人等，工人也还闲着一半，后台先译才往里放。准备页上各档不用一档等一档，一起上，全完了才进
static std::atomic<bool> lostOne;      // 有一条编的时候驱动崩了，锁可能还在它手里
static std::atomic<double> verdict;   // 认准了还没回话的就是崩了的那几条，是几时认准的。0 是没有这回事
// 等一条编好。编它的时候驱动崩了，就永远等不到：认准以后放手，当没编成，画到它的那几下跳过
static bool awaited(const std::shared_future<void> &j){if(!j.valid())return true;for(const double t=CACurrentMediaTime();;){if(j.wait_for(std::chrono::milliseconds(200))==std::future_status::ready)return true;const double v=verdict,n=CACurrentMediaTime();if(v>0&&(t<v?n>v+.5:n-t>10))return false;}}
static std::mutex keepGate;static size_t keptN;void kit_keep(){Hold l(keepGate);std::unique_lock<std::shared_mutex> q(cacheGate,std::defer_lock);if(!lostOne)q.lock();else if(!q.try_lock())return;size_t n=0;GetPipelineCacheData_(dev,cache,&n,0);if(n!=keptN){keptN=n;keepPipes();}}
void kit_drain(){if(kit_prep||verdict>0)return;auto &c=crew();{std::unique_lock<std::mutex> l(c.g);c.idle.wait(l,[&]{return (!c.busy&&c.q.empty())||verdict>0;});}kit_keep();}
static Crew &rush(){static Crew *c=new Crew(3);return *c;}      // 等着用的。编管线一律在这些线程上：它们的栈有 64 兆。原程序自己开的线程栈小，英特尔的编译器用穿了不报错，交回一条空管线，之后造图也跟着出错
static thread_local double queued;      // 这条线程一共在口子外头等过多久（baked），不算进编的时间
static std::atomic<double> slowest{0};      // 这台机器编得最久的一条几秒
// 哪条管线驱动编得久。编完才记不够：驱动编不回来的，日志里一个字没有，只看得见画面死在“画头一张”（2026-12-30 内测 某位玩家，AMD 8060S）。所以另有一条线一秒看一眼，过了五秒、三十秒还没回来的，当场写出名字
struct Longs{std::mutex g;std::list<std::pair<string,double>> on;static Longs &one(){static Longs *const l=[]{auto l=new Longs;std::thread([l]{for(;;){std::this_thread::sleep_for(std::chrono::seconds(1));const double now=CACurrentMediaTime();std::lock_guard<std::mutex> h(l->g);for(auto &e:l->on)for(double a:{5.,30.})if(now-e.second>=a&&now-e.second<a+1)fprintf(stderr,"[慢编] %.0f 秒了还没编完：%s\n",now-e.second,e.first.c_str());}}).detach();return l;}();return *l;}};
struct Long{const string &n;const double t0=CACurrentMediaTime(),q0=queued;std::list<std::pair<string,double>>::iterator at;Long(const string &s):n(s){auto &l=Longs::one();std::lock_guard<std::mutex> h(l.g);at=l.on.insert(l.on.end(),{s,t0});}~Long(){{auto &l=Longs::one();std::lock_guard<std::mutex> h(l.g);l.on.erase(at);}const double t=CACurrentMediaTime()-t0-(queued-q0);for(double was=slowest;t>was&&!slowest.compare_exchange_weak(was,t););if(t>2)fprintf(stderr,"[慢编] %.1f 秒 %s\n",t,n.c_str());}};
static std::atomic<int> pipesR,pipesC;
// 每建一条，驱动说是照存着的认出来的，还是真译的。准备页过了还有真译的，逐条记：那就是玩家会撞上的一顿
static std::atomic<int> kept,cooked,owed_;static std::atomic<bool> live;static std::mutex toldGate;static string toldNames;
static thread_local bool newly;struct Told{const string &n;const double t0=CACurrentMediaTime();Told(const string &s):n(s){newly=false;}      // newly 由 cook_ 填：驱动答“得译”的才算。它另有一个“从缓存来的”标志，英特尔从来不打，不能信
 ~Told(){if(!newly){kept++;return;}if(++cooked<=8){Hold l(toldGate);toldNames+=" "+n;}static const bool all=getenv("PIPELOG");if(live||all)fprintf(stderr,"[现译] %.0f 毫秒 %s\n",(CACurrentMediaTime()-t0)*1e3,n.c_str());}};
void kit_told(int *a,int *b,string *few){*a=kept;*b=cooked;Hold l(toldGate);*few=toldNames;live=true;}int kit_owed(){return owed_;}      // 眼下知道有几条得真译
// 先问驱动这条存着没有，没有的记一笔再真译：一条都不用译，准备页就不出来。新译的先进自己的小缓存，译完再并进大的：别人正译着就去取大缓存，英特尔的驱动会崩
static bool asks;                                             // 显卡许不许这么问，不是家家都有。不许的照译，超过五毫秒的算真译
static const bool cold=getenv("CARD_AGAIN")&&atoi(getenv("CARD_AGAIN"))>=3;      // 重开过三回还不行：存着的照用，没存着的一条都不再交给驱动，先进游戏再说
static std::atomic<bool> fell;                                // 驱动编着色器时崩过
template<class C,class F>static VkResult cook_(C &c,F make){
 if(asks){std::shared_lock<std::shared_mutex> l(cacheGate);c.flags|=VK_PIPELINE_CREATE_FAIL_ON_PIPELINE_COMPILE_REQUIRED_BIT;const VkResult r=make(cache,&c);c.flags&=~VK_PIPELINE_CREATE_FAIL_ON_PIPELINE_COMPILE_REQUIRED_BIT;if(r!=VK_PIPELINE_COMPILE_REQUIRED&&!broken(r))return r;}      // 存着的那份里可能就记着上回编坏的：不认它的“不行”，从空的再真编一回
 if(!asks){std::shared_lock<std::shared_mutex> l(cacheGate);const double t=CACurrentMediaTime();const VkResult r=make(cache,&c);if(CACurrentMediaTime()-t>.005)owed_++,newly=true;return r;}
 if(cold)return VK_ERROR_UNKNOWN;owed_++;newly=true;VkPipelineCacheCreateInfo n{VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};VkPipelineCache own;if(const VkResult e=CreatePipelineCache_(dev,&n,0,&own);e<0)return e;const VkResult r=make(own,&c);if(broken(r))return r;/* 编坏的没东西可并；驱动刚崩过，也别再碰它那一份 */{std::unique_lock<std::shared_mutex> l(cacheGate);if(fell&&getenv("PIPE_STUCK_MERGE"))for(;;)std::this_thread::sleep_for(std::chrono::hours(1));/* 走查：驱动崩过以后，并缓存这一步不回来 */MergePipelineCaches_(dev,cache,1,&own);}DestroyPipelineCache_(dev,own,0);return r;}
// 编的时候要不到内存（-1、-2）不停机（2026-12-26 内测，GTX 1660 Ti、内存 15 GB：十四条一起编，头一次打开就退了）。编之前先过这道口子：同时编几条看还空着多少内存，一条算 1 GB；
// 要不到一回，口子减半，等别人都编完、单独再编这一条。三回还不行回错误，叫的人先跳过，画到它时再编。PIPE_SHORT=次数：装作头几回要不到，走查用
static struct{std::mutex g;std::condition_variable c;int in=0,lone=0,most=64,fine=0;bool solo=false,single=false;/* 一条一条编 */}oven;
static bool scant(VkResult r){return r==VK_ERROR_OUT_OF_HOST_MEMORY||r==VK_ERROR_OUT_OF_DEVICE_MEMORY;}
static VkResult baked(bool must,const std::function<VkResult()> &go){static std::atomic<int> fake{getenv("PIPE_SHORT")?atoi(getenv("PIPE_SHORT")):0};
 for(int k=0;;k++){const bool alone=k>0;{const double t=CACurrentMediaTime();std::unique_lock<std::mutex> l(oven.g);if(alone)oven.lone++;
   auto ready=[&]{if(oven.solo)return false;if(alone)return !oven.in;if(oven.lone)return false;if(!oven.in)return true;if(oven.single)return false;const size_t room=sys_free();return oven.in<oven.most&&(!room||oven.in<int(room>>30));};while(!ready())oven.c.wait_for(l,std::chrono::milliseconds(200));if(alone)oven.lone--,oven.solo=true;oven.in++;queued+=CACurrentMediaTime()-t;}
  if(k>1)std::this_thread::sleep_for(std::chrono::milliseconds(250*k));const VkResult r=fake>0&&fake-->0?VK_ERROR_OUT_OF_DEVICE_MEMORY:go();
  int at;{Hold l(oven.g);at=oven.in--;if(alone)oven.solo=false;if(scant(r))oven.most=std::max(1,std::min(oven.most,at)/2),oven.fine=0;else if(oven.most<64&&++oven.fine%8==0)oven.most++;}      // 顺顺当当编成八条，再多放一条进来
  oven.c.notify_all();if(!scant(r))return r;
  static std::atomic<int> told;if(const int n=++told;!(n&(n-1))){char t[160];snprintf(t,sizeof t,"编画法第 %d 回要不到（%d），当时一起编 %d 条，内存还空 %zu 兆",n,r,at,sys_free()>>20);heaps(t);}
  if(!must||k==3)return r;}}
static int cardsN;                                            // 这台有几块能用的显卡
// 驱动崩过一回，它自己的锁可能就没人放了，别的线程编到一半再也不回来，准备页永远等不完（2026-12-27 内测 某位玩家，RTX 5060 驱动 591.74，停在 88%）。
// 所以正在编的都登记着：崩过以后九十秒一条都没编完，外壳重开一回（start.mm）。崩的那条已经记下，下回绕开；没回来的多半是被连累的，不记，只有连关了优化也没回来的才记。没崩过的不管：老核显一条真要编几十秒
static std::atomic<double> bakedAt{0};static std::atomic<int> townLost{0};static std::mutex tryGate;static std::map<const void*,std::pair<string,string>> tries;
struct Trying{Trying(const string &line){const size_t q=line.rfind(' ');Hold l(tryGate);tries[this]={line.substr(0,q),line.substr(q+1)};}~Trying(){bakedAt=CACurrentMediaTime();Hold l(tryGate);tries.erase(this);}};
// 有的驱动编某一条时自己崩（2026-12-27 内测，英特尔 UHD 的 igc64.dll）：兜住，当作编不动，别带着整个游戏走。PIPE_CRASH=名字,… 装作编它时驱动崩，名字后头带 ! 是关了优化也崩，走查用
// 一族：同一份算法按城、按景展开的几十份（own/ 底下）。一份把驱动编崩了，别的也一样崩，而且每崩一回，别的线程就可能卡死一批：一族里先拿一份探路，它崩了整族都不再交给驱动，记在盘上（2026-12-28 内测 某位玩家，RTX 5070 Ti 驱动 591.86）
static string tail(const string &k){const size_t a=k.find(".vk/");if(a==k.npos)return k;const size_t s=k.rfind('/',a);return s==k.npos?k:k.substr(s+1);}      // 只认着色器库名往后那段：同一条，准备页上照相对路径找，进场面照绝对路径找，按全名记就认不出来，又撞一回
static string kinOf(const string &k0){const string k=tail(k0);const size_t a=k.find("/own/"),b=k.find(':');return a==k.npos||b==k.npos||b<a?string():k.substr(0,a+5)+"*"+k.substr(b,k.find('/',b)-b);}
static void give_up(const string &k,const string &h,bool keep=true);static bool kinLost(const string &kin);static void kinGone(const string &kin);enum{KIN_NEW,KIN_TRYING,KIN_FINE};static std::mutex kinGate;static std::condition_variable kinBell;static std::map<string,int> kins;
struct Scout{const string kin;bool me=false;Scout(const string &k):kin(k){if(kin.empty())return;std::unique_lock<std::mutex> l(kinGate);kinBell.wait(l,[&]{return kins[kin]!=KIN_TRYING||kinLost(kin);});if(!kinLost(kin)&&kins[kin]==KIN_NEW)me=true,kins[kin]=KIN_TRYING;}~Scout(){if(!me)return;{Hold l(kinGate);kins[kin]=KIN_FINE;}kinBell.notify_all();}};
static bool doomed(const string &line);static VkResult safely(const string &n,const string &line,VkPipelineCreateFlags flags,const std::function<VkResult()> &f){
 static const string s=getenv("PIPE_CRASH")?","+string(getenv("PIPE_CRASH"))+",":"";bool bad=false;if(s.size())for(size_t a=0;(a=s.find(',',a))!=s.npos&&a+1<s.size();a++){string w=s.substr(a+1,s.find(',',a+1)-a-1);const bool hard=w.size()&&w.back()=='!';if(hard)w.pop_back();bad|=w.size()&&n.find(w)!=n.npos&&!isalnum((unsigned char)n.c_str()[n.find(w)+w.size()])&&(hard||!(flags&VK_PIPELINE_CREATE_DISABLE_OPTIMIZATION_BIT));}
 static const char *hang=getenv("PIPE_STUCK"),*only=getenv("PIPE_CARD");const bool here=!only||strstr(props.properties.deviceName,only);bad&=here&&!(flags&VK_PIPELINE_CREATE_FAIL_ON_PIPELINE_COMPILE_REQUIRED_BIT);/* 只问存没存着的那一下不编，不会崩 */if(lostOne&&doomed(line))return VK_ERROR_UNKNOWN;/* 排队等着编的工夫，同名的那份把驱动编崩了 */const string kin=flags&VK_PIPELINE_CREATE_FAIL_ON_PIPELINE_COMPILE_REQUIRED_BIT?string():kinOf(n);Scout scout(kin);if(kin.size()&&kinLost(kin))return VK_ERROR_UNKNOWN;Trying go(line);/* 排队等内存的不算，真交给驱动了才登记 */if(here&&hang&&fell&&n.find(hang)!=n.npos)for(;;)std::this_thread::sleep_for(std::chrono::hours(1));      // 走查：PIPE_STUCK=名字，驱动崩过以后，编这几条就不回来了（2026-12-27 内测 某位玩家）。PIPE_CARD=名字：只坏这块显卡
 VkResult r=VK_ERROR_UNKNOWN;Trial on(line);const unsigned long code=sys_guard([&]{if(bad)sys_fault();r=f();});if(!code)return r;fell=true;bakedAt=CACurrentMediaTime();fprintf(stderr,"[显卡] 驱动编 %s 时自己崩了（%lx），当作编不动\n",n.c_str(),code);/* 当场就记：崩过以后这条线自己也常常卡死，走不到后头那句，下回又撞同一条（0.1.4307 重开四回就是这样） */{static std::atomic<int> falls{0};const size_t q=line.rfind(' ');give_up(line.substr(0,q),line.substr(q+1),!falls++);}if(kin.size())kinGone(kin);return VK_ERROR_UNKNOWN;}
static VkResult cookC(VkComputePipelineCreateInfo &c,VkPipeline *p,const string &n,const string &line){return baked(true,[&]{return cook_(c,[&](VkPipelineCache k,auto *c){return safely(n,line,c->flags,[&]{return CreateComputePipelines_(dev,k,1,c,0,p);});});});}static VkResult cookG(VkGraphicsPipelineCreateInfo &c,VkPipeline *p,const string &n,const string &line,bool must=true){return baked(must,[&]{return cook_(c,[&](VkPipelineCache k,auto *c){return safely(n,line,c->flags,[&]{return CreateGraphicsPipelines_(dev,k,1,c,0,p);});});});}
static VFunction *also(VFunction *f,const string &n){return f&&f->lib->all.count(n)?(VFunction*)[f->lib newFunctionWithName:@(n.c_str())]:nil;}
static VFunction *stand(VFunction *f){if(!f)return nil;auto u=understudy.find(f->n);VFunction *o=u==understudy.end()?also(f,f->n+"Plain"):nil;for(;!o&&u!=understudy.end();u=understudy.find(u->second))o=also(f,u->second);return o?o:also(f,f->n+"Safe");}      // 编不动时顶上的那个，没有是空。没带着的就再往下找：安卓不带 pracaSafe
// 编不动的记在盘上，下回开机直接用替身：骁龙上一条要试七八秒才肯说不行，十几条就是半分钟，回回如此。换了驱动、换了着色器就重新试
static std::map<string,string> beaten;static std::mutex beatenGate;static string beatenAt;
static void mend(const string &no,bool anew);static void recall(const string &at,uint32_t driver){beatenAt=at;const string head=std::to_string(driver);char l[300];bool mine=false;if(FILE *f=fopen(at.c_str(),"r")){while(fgets(l,sizeof l,f)){l[strcspn(l,"\n")]=0;if(!mine){if(l!=head)break;mine=true;}else if(char *q=strrchr(l,' '))*q=0,beaten[tail(l)]=q+1;}fclose(f);}{size_t many=0;for(auto &e:beaten)many+=e.first.find('*')==string::npos;if(mine&&many>12){fprintf(stderr,"[显卡] 上回记了 %zu 条编不动，多半是一起误记的，作废重认\n",many);beaten.clear();mine=false;}}/* 老版本驱动崩一回就记一串，见 give_up */if(!mine)if(FILE *f=fopen(at.c_str(),"w")){fprintf(f,"%s\n",head.c_str());fclose(f);}mend(at,!mine);/* 英伟达 591 这批（玩家的 591.74、591.86）编不动广场原来的写法：一上来就用改过的那份，别先崩一回。NV_591=1 装作是它，走查用 */if(at.find("pipes-nv")!=string::npos&&(driver>>22==591||getenv("NV_591"))&&beaten.emplace("plaza.vk/own/*:praca","591").second)fprintf(stderr,"[显卡] 英伟达 591 驱动，广场直接用改过的写法\n");{std::map<string,int> n;for(auto &e:beaten)if(const string k=kinOf(e.first);k.size())n[k]++;for(auto &e:n)if(e.second>1&&!kinLost(e.first))kinGone(e.first);}/* 从前一份一份记的（0.1.4307 以前） */if(beaten.size())fprintf(stderr,"[显卡] 上回有 %zu 条编不动，这回直接用替身\n",beaten.size());}
// 名字后头跟着这两个着色器的指纹：以后哪一版改好了、名字没变，也会重新试（文件名里的 PIPE_TAG 只有安卓有）
static string printOf(const VFunction *a,const VFunction *b){uint64_t h=14695981039346656037ull;for(auto f:{a,b})if(f){const vector<uint32_t> w=f->code;for(uint32_t x:w)h=(h^x)*1099511628211ull;}char t[20];snprintf(t,20,"%016llx",(unsigned long long)h);return t;}
static string lineOf(const string &k,const VFunction *a,const VFunction *b=nil){return k+" "+printOf(a,b);}      // 盘上记的那一行
static bool doomed(const string &line){const size_t q=line.rfind(' ');Hold l(beatenGate);const auto i=beaten.find(tail(line.substr(0,q)));return i!=beaten.end()&&i->second==line.substr(q+1);}
static bool hopeless(const string &k0,const VFunction *a,const VFunction *b=nil){const string k=tail(k0);{Hold l(beatenGate);if(!beaten.count(k))return false;}const string h=printOf(a,b);Hold l(beatenGate);return beaten[k]==h;}
// keep：记到盘上。这一回里驱动已经崩过一次的，后头再崩的只记这一回：头一下把它自己弄坏了，跟着崩的多半是陪绑的（2026-12-30 内测 某位玩家，UHD：备战时一口气记了二十一道，连“噪声”都在里头，往后每回海战都用没优化的）。真编不动的，下回开机轮到它头一个，照样记得下
static void give_up(const string &k0,const string &h,bool keep){if(cold)return;const string k=tail(k0);Hold l(beatenGate);if(beaten.count(k)&&beaten[k]==h)return;beaten[k]=h;if(!keep)return;if(FILE *f=fopen(beatenAt.c_str(),"a")){fprintf(f,"%s %s\n",k.c_str(),h.c_str());fclose(f);}}static void give_up(const string &k,const VFunction *a,const VFunction *b=nil){give_up(k,printOf(a,b));}
static bool kinLost(const string &kin){Hold l(beatenGate);return beaten.count(kin);}
static void kinGone(const string &kin){fprintf(stderr,"[显卡] 驱动编不了 %s，整族都不再试，用简单的那份顶上\n",kin.c_str());give_up(kin,"1");if(kin=="plaza.vk/own/*:pracaSafe"||kin.find("north.vk/own/")!=string::npos)townLost++;/* 原来的写法编不了还有等价的一份可试，两份都不行才算这块显卡画不了城 */kinBell.notify_all();}      // "1"：哪天把这一族改好了，换个数就会重新试
bool kit_stuck(){if(!fell||CACurrentMediaTime()-bakedAt<std::clamp(3*slowest.load(),20.,90.))return false;vector<std::pair<string,string>> v;{Hold l(tryGate);for(auto &e:tries)v.push_back(e.second);}for(auto &e:v){const bool sure=e.first.ends_with("/粗");fprintf(stderr,"[显卡] 驱动崩过以后，编 %s 一直没回来%s\n",e.first.c_str(),sure?"，记成编不动":"");if(sure)give_up(e.first,e.second);}return !kit_idle();}      // 看还有没有活没做完，不看登记的空不空：也可能卡在并缓存那一步，别的都堵在它的锁外头
// 城里有几条怎么都编不出来。有的话这块显卡画不了城，换一块。记在盘上，驱动和游戏版本都没变就一直不用它
int kit_town_lost(){return townLost;}static std::atomic<bool> ownLost;/* 画玩家捏的船要用的那两份着色器，有一样连替身也编不成：往后都画底下那条船（main/forge/own.cpp 的 forge_lost） */
// 编得动、画着画着显卡停了的：停的时候几秒内还画着捏的船，就在盘上的 gpu-own 记一笔，下回起动海上、海战照底船画，图纸照存，捏船台照样能进；停在捏船台上的，连台子也不出。玩家在台子上点“再试一回”，kit_own_again 擦掉。
// 根子 2026-12-29 找到并治了（内测 某位玩家：竹帆的底船，查表读到显存外，见 port/gpu/结论.md），这条退路留着防别的。
// Windows 上还记“正在试”：每换一套画法（开海、造海战、换海）头一回画之前先记，画稳了十秒再改“没事”；下回起动见到“正在试”就当停过，卡死、死机、强关都逃不掉。手机上不记，切走就被系统收掉是常事。
// 盘上的 gpu-own：驱动版本、第几档、第几代。换了驱动不作数；根治了一样，把 OWN_CURE 加一，旧账作废。档：1 停在捏船台上（6 是说过了）；2 停过，照底船画（5 是说过了）；3 没事；4 正在试
#ifdef _WIN32
enum{OWN_TRY=1};
#else
enum{OWN_TRY=0};
#endif
int (*own_table)(void);enum{OWN_CURE=2};static std::atomic<int> ownWay{0},ownDisk{0},ownWhere{0};static std::atomic<bool> ownNews{false},ownFresh{false},crumbing{false},crumbKeep{false};static std::atomic<double> ownSeen{0},ownNew{0};static string ownAt;static std::mutex ownBook;      // ownSeen：几时绑过那两份里的画法，ownWhere 当时在哪儿：1 捏船台 2 别处；ownNew：几时头一回用上一条新的
static std::atomic<bool> ownOver{false};static void ownWrite(int k){Hold l(ownBook);if(ownDisk==k||(ownOver&&k>2))return;/* 停了以后别的线程还在绑，别把“停过”又写回“正在试” */ownDisk=k;if(ownAt.empty())return;if(FILE *f=fopen(ownAt.c_str(),"w")){fprintf(f,"%x %d %d\n",props.properties.driverVersion,k,int(OWN_CURE));fflush(f);
#ifdef _WIN32
  _commit(_fileno(f));                                      // 死机也得留得住
#else
  fsync(fileno(f));
#endif
  fclose(f);}}
static void ownBound(std::atomic<bool> &met,const string &n){      // 正往命令里绑那两份里的一条。met：这一条从前绑过没有。每换一片海、每造一场仗，画法都是新建的
 const int at=own_table&&own_table()?1:2;ownWhere=at;ownSeen=CACurrentMediaTime();ownFresh=true;if(met.exchange(true))return;static const bool tell=getenv("OWN_LOG");if(tell)fprintf(stderr,"[捏船] 绑了 %s，在%s\n",n.c_str(),at==1?"台子上":"海上");
 if(OWN_TRY&&at==2){ownNew=CACurrentMediaTime();if(ownDisk!=4){crumbing=true;/* 试的时候记着每一步：真停了，日志说得出停在哪一道 */ownWrite(4);fprintf(stderr,"[捏船] 头一回这么画，先记着正在试\n");}}}
static void ownDone(){if(ownDisk==4&&CACurrentMediaTime()-ownNew>10){ownWrite(3);crumbing=crumbKeep.load();fprintf(stderr,"[捏船] 画稳了十秒，没事\n");}}      // 画着捏的船的一份活真做完了
// 换掉捏的船以后（换船、进城、回标题），再没有画着它的活做完，上面那句永远等不到，记号一直是“正在试”，往后不相干的停机下回开机都赖在捏船头上（内测 某位玩家，2026-12-30）。十秒没画过它、画过的都做完了，也算没事
static bool ownLive();static void ownLeft(){if(ownDisk!=4||CACurrentMediaTime()-ownSeen<10||ownLive())return;ownWrite(3);crumbing=crumbKeep.load();fprintf(stderr,"[捏船] 不画它有十秒了，画过的都做完了，没事\n");}
extern "C" int kit_own_lost(void){static const char *const off=getenv("OWN_OFF");if(off&&ownNew&&CACurrentMediaTime()-ownNew>atof(off))return 2;/* 走查 OWN_OFF=秒：画了这么久就换掉捏的船 */return ownLost?1:ownWay.load();}
// 联发科的手机（Mali）停过、退到第 1、2 档的：捏船先整个关着，台子不出，都照底船画，图纸照留。某位玩家（天玑 8200）换 0.1.5184 停两回，两回那一趟里都有捏的船，根子没找到（2026-12-30）。不写进 gpu-own：哪天治好了，把这儿撤掉就全回来
static bool ownShut=false;extern "C" int kit_own_shut(void){return ownShut;}
extern "C" int kit_own_tell(void){if(!ownNews.exchange(false))return 0;if(OWN_TRY)ownWrite(ownWay==1?6:5);return 1;}      // 只说一回
extern "C" void kit_own_again(void){if(ownWay!=2)return;ownWay=0;ownSeen=0;ownNews=false;if(!OWN_TRY)crumbing=true;ownWrite(3);fprintf(stderr,"[捏船] 玩家要再试一回：海上又画捏的船\n");}
static void ownRead(const string &home){ownAt=home+"/gpu-own";unsigned d=0;int k=0,cure=0;if(FILE *f=fopen(ownAt.c_str(),"r")){if(fscanf(f,"%x %d %d",&d,&k,&cure)!=3||d!=props.properties.driverVersion||cure!=OWN_CURE||k<1||k>6)k=0;fclose(f);}ownDisk=k;
 ownWay=k==1||k==6?1:k==3?0:k?2:0;ownNews=k==1||k==2||k==4;static const char *const S[]={"照画","停在捏船台上过，都照底船画，台子也不出","画着的时候停过，海上照底船画","画过，没事，照画","上回试着画，没画稳就没了，当停过，海上照底船画","海上照底船画","停在捏船台上过，都照底船画，台子也不出"};if(k)fprintf(stderr,"[捏船] %s\n",S[k]);if(k==4)ownWrite(2);}
static bool ownTrip(){static const char *const s=getenv("OWN_STOP");return s&&ownFresh.exchange(false)&&(*s=='b')==(ownWhere==1);}      // 走查：OWN_STOP=1 一画捏的船就装作掉线，OWN_STOP=bench 只在捏船台上
// 停在哪一道，手机上多半知道（halted）：那一道里没有捏的船，就不怪它，照旧往下降档；说不清的，先只撤捏的船。已经降到底还停，不管停在哪，也撤
static std::atomic<int> ownThere{-1};static bool lastRung();      // 停的那道有没有捏的船：1 有，0 没有，-1 不知道
static bool ownFell(){static std::atomic<bool> once;const double at=ownSeen,ago=CACurrentMediaTime()-at;if(!at||!(ago<8||ownDisk==4||ownLive()))return false;if(!ownThere&&!lastRung()){fprintf(stderr,"[捏船] 停的那一道里没有捏的船，不怪它\n");return false;}if(once.exchange(true))return false;fprintf(stderr,"[捏船] 停的时候正画着捏的船（%.1f 秒前绑的），记下了，下回照底船画\n",ago);{const int k=ownWhere==1?1:2;ownOver=true;ownWrite(k);}return true;}
static void ownRest(){if(ownDisk!=4)return;for(int i=0;i<75&&ownLive();i++)std::this_thread::sleep_for(std::chrono::milliseconds(20));if(!ownLive())ownWrite(3);}      // 照常退出：没画满十秒，可路上的都做完了，算没事。最后那几张等它一秒半，等不来就是真卡着
bool kit_other_card(){return cardsN>1&&!(getenv("GPU")&&*getenv("GPU"));}
static string offAt(){const char *h=getenv("GAME_HOME");return (h?string(h)+"/":string())+"gpu-off.txt";}static string offMark(const VkPhysicalDeviceProperties &p){const char *v=getenv("APP_VERSION");return string(p.deviceName)+"｜"+std::to_string(p.driverVersion)+"｜"+(v?v:"0");}
void kit_card_off(){if(FILE *f=fopen(offAt().c_str(),"w")){fprintf(f,"%s\n",offMark(props.properties).c_str());fclose(f);}}static bool offCard(const VkPhysicalDeviceProperties &p){static const string was=[]{char l[400]="";if(FILE *f=fopen(offAt().c_str(),"r")){if(!fgets(l,sizeof l,f))*l=0;fclose(f);}l[strcspn(l,"\n")]=0;return string(l);}();return was.size()&&was==offMark(p);}
// 驱动在“开始画一趟”（vkCmdBeginRendering）里头崩：英特尔 UHD 630 的 31.0.101.1994，海战把烟盖回大画那一趟，打着打着崩（2026-12-28 内测 某位玩家，两回同一处）。这是 1.3 才有的函数，那一版驱动刚加上。
// 接住它，把这一趟画的是什么写进日志，记下这块显卡这版驱动以后走老式画布通道（mtl_old.inc，不叫这个函数），自己重开。换了驱动，记号对不上，就又走新的。走查：PASS_CRASH=n 第 n 趟假装崩；OLD_PASS=1 直接走老的
#if !SYS_PHONE
void (*stage_again)(const char*);static string passAt(){string s=offAt();return s.substr(0,s.find_last_of("/\\")+1)+"old-pass.txt";}
static string passMark(const VkPhysicalDeviceProperties &p){return string(p.deviceName)+"｜"+std::to_string(p.driverVersion);}      // 不带游戏版本：每更新一版都再崩一回就白记了
static bool oldPass(const VkPhysicalDeviceProperties &p){if(getenv("OLD_PASS"))return true;char l[400]="";if(FILE *f=fopen(passAt().c_str(),"r")){if(!fgets(l,sizeof l,f))*l=0;fclose(f);}l[strcspn(l,"\n")]=0;return *l&&passMark(p)==l;}
static void begin_(VkCommandBuffer c,const VkRenderingInfo &r,const char *who){
 static const char *const fake=getenv("PASS_CRASH");static std::atomic<int> k{0};if(!fake&&props.properties.vendorID!=0x8086){CmdBeginRendering_(c,&r);return;}
 const unsigned long bad=sys_guard([&]{if(fake&&++k==atoi(fake))sys_fault();CmdBeginRendering_(c,&r);});if(!bad)return;
 fprintf(stderr,"[显卡] 驱动在开画的时候崩了（%08lx），第一笔 %s，开到 %ux%u，颜色 %u 张",bad,who,r.renderArea.extent.width,r.renderArea.extent.height,r.colorAttachmentCount);
 for(uint32_t i=0;i<r.colorAttachmentCount;i++){auto &a=r.pColorAttachments[i];fprintf(stderr,"，%s 载 %d 存 %d 合 %d",a.imageView?"有":"空",a.loadOp,a.storeOp,a.resolveMode);}if(auto a=r.pDepthAttachment)fprintf(stderr,"，深度 载 %d 存 %d 合 %d",a->loadOp,a->storeOp,a->resolveMode);fputc('\n',stderr);
 if(FILE *f=fopen(passAt().c_str(),"w")){fprintf(f,"%s\n",passMark(props.properties).c_str());fclose(f);}if(!stage_again)no("没人管重开");stage_again("开画的时候驱动崩了，以后走老式通道");}
#endif
// 走查：BIG_PIPE=条数 装作一条画法（顶点加像素）的指令过了这么多就编不动，8 至尊版那台大约是 43000
static bool stout(const VFunction *a,const VFunction *b){static const size_t most=getenv("BIG_PIPE")?atol(getenv("BIG_PIPE")):0;if(!most)return false;size_t n=0;for(auto f:{a,b})if(f){const vector<uint32_t> w=f->code;for(size_t i=5;i<w.size();i+=w[i]>>16)n++;}return n>most;}
// 没有替身的，关掉驱动的优化再编一回：慢一点，总比空着强
static void rough(const string &n,bool tried){fprintf(stderr,tried?"[显卡] %s 没有替身，试过关了优化也编不动，跳过\n":"[显卡] %s 没有替身，关掉驱动的优化再编\n",n.c_str());}      // tried：记着连这样也编不动
@interface VCompute:NSObject<MTLComputePipelineState>{@public VFunction *f;string key;std::map<vector<uint32_t>,VkPipeline> made;std::map<vector<uint32_t>,double> later;/* 要不到内存没编成的，几时再试 */std::mutex g;std::shared_future<void> job;std::atomic<bool> dead,met;std::atomic<uint64_t> seen;}@end
// 场面头一回画时，专用那份刚要来、源码手里还是空的，先拿通用的画。通用的我们不编，就用同一条线刚要的那份专用的顶上：数正是这一景的，画出来一样，不闪黑
static VCompute *instead(VCompute *p){if(!p->f->lib->spared.count(p->f->n)||!p->f->fc.empty()||!lastOwn||ownDir.empty()||ownDir.compare(0,p->f->lib->dir.size(),p->f->lib->dir))return nil;VCompute *o=(__bridge VCompute*)lastOwn;return o->f->n==p->f->n?o:nil;}      // 只顶同名的：广场库里 wallBack 没有专用版，以前也被顶成画广场的那个，里斯本一比剑左上角就黑一块
static void peekAt(const char *n,NSArray *T,vector<uint8_t> z0){static std::atomic<int> k;if(k++%20)return;string o="[看] "+string(n)+" 参数";for(size_t i=0;i+3<z0.size()&&i<32;i+=4){char b[32];snprintf(b,32," %.3g",*(const float*)&z0[i]);o+=b;}
 for(VTexture *t in T){const Fmt f=fmt(t->pf);char b[200];if(f.block>1||deep(t->pf)||t->samples>1){snprintf(b,200,"｜%u×%u 格式 %d 不读",t->w,t->h,int(t->pf));o+=b;continue;}vector<uint8_t> v(size_t(t->w)*t->h*f.bytes);[t px:v.data() bytesPerRow:t->w*f.bytes fromRegion:MTLRegionMake2D(0,0,t->w,t->h) mipmapLevel:0];double s=0;int bad=0;if(f.bytes==8){auto h=(const uint16_t*)v.data();for(size_t i=0;i<v.size()/2;i++){const float x=half(h[i]);if(x!=x||(h[i]>>10&31)==31)bad++;else s+=x;}s/=v.size()/2;}else{for(auto c:v)s+=c;s/=v.size();}snprintf(b,200,"｜%u×%u 格式 %d 平均 %.3f 坏点 %d",t->w,t->h,int(t->pf),s,bad);o+=b;}fprintf(stderr,"%s\n",o.c_str());}
@implementation VCompute -(instancetype)init{pipesC++;return [super init];}-(void)dealloc{pipesC--;for(auto &e:made)if(e.second)DestroyPipeline_(dev,e.second,0);}G(threadExecutionWidth,32)G(maxTotalThreadsPerThreadgroup,1024)
-(VkPipeline)for:(MTLSize)t mem:(const uint32_t*)tg{vector<uint32_t> k{uint32_t(t.width),uint32_t(t.height),uint32_t(t.depth)};for(auto &e:f->i->tg)k.push_back(tg[e.first]);if(dead)return 0;
 // 城街、广场的通用那份又大又慢（英特尔要编十来秒），专用的都备齐了就根本不编：头一帧没专用的可用，跳过这一下，下一帧就有了。真缺哪份才在后台编通用的，编好之前也跳过
 if(f->lib->spared.count(f->n)&&f->fc.empty()){Hold l(g);auto i=made.find(k);if(i!=made.end())return i->second;if(!*f->lib->lacking)return 0;if(!job.valid())job=rush().give([self,k]{bool poor=false;const VkPipeline p=[self build:k poor:&poor];Hold l(self->g);if(poor)self->job={};else self->made[k]=p;});return 0;}
 if(!awaited(job)){dead=true;return 0;}Hold l(g);auto i=made.find(k);if(i!=made.end())return i->second;{Hold q(gate);(*shapes)[key].push_back(k);shapesNew=true;}if(Crew::mine)return [self cook:k];auto p=std::make_shared<VkPipeline>(VkPipeline(0));if(!awaited(rush().give([self,k,p]{*p=[self cook:k];}))){dead=true;return 0;}return *p;}
-(VkPipeline)cook:(const vector<uint32_t>&)k{if(auto i=later.find(k);i!=later.end()&&CACurrentMediaTime()<i->second)return 0;bool poor=false;const VkPipeline p=[self build:k poor:&poor];if(poor){later[k]=CACurrentMediaTime()+5;return 0;}return made[k]=p;}
-(VkPipeline)build:(const vector<uint32_t>&)k poor:(bool*)poor{
 Tick tk(1); Spec s;size_t at=0;for(int j=0;j<3;j++)s.put(j,k[j]);s.put(7,caged);for(auto &e:f->i->tg)s.put(8+e.first,MAX(1u,k.at(3+at)/e.second)),at++;for(int q:f->i->fc)s.put(16+q,f->fc.count(q)?f->fc[q]:0);VkShaderModule m=0;VkComputePipelineCreateInfo c{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,0,0,{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,0,0,VK_SHADER_STAGE_COMPUTE_BIT,0,"main",s.get()},layout};VkPipeline p=0;VkResult how;
 for(VFunction *g=f;;){m=c.stage.module=module_(g->code,g->n);{Long t(key);Told w(key);const bool fake=(!c.flags||flat_no())&&refused(g->n),kin=kinLost(kinOf(key+":"+g->n)),known=kin||hopeless(key+":"+g->n+(c.flags?"/粗":""),g);how=fake||known?VK_ERROR_UNKNOWN:m?cookC(c,&p,key+":"+g->n,lineOf(key+":"+g->n+(c.flags?"/粗":""),g)):modBad;if(broken(how)&&!fake&&!kin&&m&&!kinLost(kinOf(key+":"+g->n)))give_up(key+":"+g->n+(c.flags?"/粗":""),g);if(broken(how)&&!known&&!c.flags)dud(how,key.c_str());}if(!broken(how)||c.flags)break;if(m)DestroyShaderModule_(dev,m,0);p=0;VFunction *o=stand(g);if(o){if(!kinLost(kinOf(key+":"+g->n)))fprintf(stderr,"[显卡] %s 用 %s 顶上\n",key.c_str(),o->n.c_str());g=f=o;}else{rough(key,hopeless(key+":"+g->n+"/粗",g));c.flags=VK_PIPELINE_CREATE_DISABLE_OPTIMIZATION_BIT;}}      // 替身要的图、数和正身一样，出门时查过（port/android/shade.py）；自带的取样器不一样，所以 f 也换掉
 if(scant(how)){*poor=true;p=0;fprintf(stderr,"[显卡] 内存不够，%s 先跳过，用到时再编\n",key.c_str());}else if(dud(how,key.c_str()))p=0;else OK(how);if(!p&&!*poor&&key.find("plaza.vk/own/")!=string::npos)townLost++;if(!p&&!*poor&&f->lib->dir.ends_with("_own.vk")&&!ownLost.exchange(true))fprintf(stderr,"[显卡] 捏的船画不了，都照底下那条船画\n");if(!p&&!*poor)fprintf(stderr,"[显卡] 驱动编 %s 说成了却没给管线，用到它的那几下跳过\n",key.c_str());      /* 英特尔编不动城街那份通用的；专用的都备了 */DestroyShaderModule_(dev,m,0);return p;}@end
// 测不测远近、记不记、怎么比，都是画的时候才说（动态）。照规矩管线里写死的那份驱动不该看，天玑 8200 偏看：从前一律填零，等于说“不记”，它就把丢掉的点的远近提前记了，树边一块块黑（内测 某位玩家，照实填就好了）。
// 所以造的时候就照真用的填。苹果那边造管线不说这个，照着色器库分：量过每条画的时候真用的，一条一种用法。填错了画的时候 told_ 会在日志里点名
struct Said{bool t,w;VkCompareOp op;std::atomic<bool> told,met;};
@interface VRender:NSObject<MTLRenderPipelineState>{@public MTLRenderPipelineDescriptor *again;double when;/* 要不到内存没编成的：照这份描述再编，几时再试 */VFunction *vs,*fs;VkPipeline p,first;VRender *twin;/* 船：只读存下位置的那条，见 seat.inc */std::atomic<bool> seated;bool plainInk;/* 印颜色的那份没编成 */bool fetch,plain,veil/* 半透明，叠上去的 */,holey/* 会丢点，又不是叠上去的 */;Said said;string name;std::shared_future<void> job;std::atomic<bool> met,dead;/* 等不到了 */std::atomic<uint64_t> seen;}@end @implementation VRender -(instancetype)init{pipesR++;return [super init];}-(void)dealloc{pipesR--;      /* 活儿自己攥着这条管线，放得掉就说明活儿做完了：不许等，最后一只手常常就是做活的那条线，会自己等自己 */ DestroyPipeline_(dev,p,0);if(first)DestroyPipeline_(dev,first,0);}@end
@interface VDepth:NSObject<MTLDepthStencilState>{@public VkCompareOp op;bool w;}@end @implementation VDepth @end
static VkCompareOp cmpOp(MTLCompareFunction f){static const VkCompareOp o[]={VK_COMPARE_OP_NEVER,VK_COMPARE_OP_LESS,VK_COMPARE_OP_EQUAL,VK_COMPARE_OP_LESS_OR_EQUAL,VK_COMPARE_OP_GREATER,VK_COMPARE_OP_NOT_EQUAL,VK_COMPARE_OP_GREATER_OR_EQUAL,VK_COMPARE_OP_ALWAYS};return o[f];}
// 译管线的工人：几个核就几个，留两个给别的
static void cookRender(VRender *r,MTLRenderPipelineDescriptor *d);
static void hang_on(VRender *r){if(!r->dead&&!awaited(r->job))r->dead=true;}
static std::mutex againGate;static void retry(VRender *r){MTLRenderPipelineDescriptor *d;{Hold l(againGate);if(!r->again||CACurrentMediaTime()<r->when)return;d=r->again;r->again=nil;}crew().give([r,d]{cookRender(r,d);},r->vs->code.size());}
static VRender *makeRender(MTLRenderPipelineDescriptor *d){
 // 着色器和状态都一样的共用一条。游戏给船身按船型各建一份（108 号常数），转过来的着色器不认这个数，三份一模一样，各译各的白费一倍多工夫
 // 108 号（按批拆小）：上色的那头大的，一条要编十几二十秒，只留省得多的两种——不动的船身、远海；人和近岸用全的那份，画出来一样
 {VFunction *v=(VFunction*)d.vertexFunction,*f=(VFunction*)d.fragmentFunction;if(old8){for(VFunction *q:{v,f})if(q&&q->fc.count(108))q->fc[108]=0;}else if(f&&f->code.size()>20000){auto kin=[&](VFunction *q){auto i=q->fc.find(108);return i==q->fc.end()?0u:i->second;};const uint32_t k=MAX(kin(v),kin(f));const bool sail=f->n.starts_with("canvas")||f->n.starts_with("farSail");if(k==2||k==4||k==5||(k==1&&sail))v->fc[108]=f->fc[108]=0;}}
 string id;{auto part=[&](VFunction *f){if(!f){id+="-;";return;}id+=std::to_string((uintptr_t)(__bridge void*)f->lib)+"/"+f->n;for(int q:f->i->fc)id+=","+std::to_string(q)+"="+std::to_string(f->fc.count(q)?f->fc[q]:0);id+=";";};part((VFunction*)d.vertexFunction);part((VFunction*)d.fragmentFunction);
  char b[160];snprintf(b,160,"%d %d ",int(d.depthAttachmentPixelFormat),int(d.rasterSampleCount));id+=b;for(int i=0;i<8;i++){auto a=d.colorAttachments[i];if(a.pixelFormat==MTLPixelFormatInvalid)continue;snprintf(b,160,"|%d %d %d %d %d %d %d %d %d %d",i,int(a.pixelFormat),int(a.blendingEnabled),int(a.sourceRGBBlendFactor),int(a.destinationRGBBlendFactor),int(a.sourceAlphaBlendFactor),int(a.destinationAlphaBlendFactor),int(a.rgbBlendOperation),int(a.alphaBlendOperation),int(a.writeMask));id+=b;}}
 static auto *twins=new std::map<string,__weak VRender*>;static std::mutex twinGate;Hold same(twinGate);if(VRender *o=(*twins)[id])return o;
 VRender *r=[VRender new];(*twins)[id]=r;r->vs=(VFunction*)d.vertexFunction;r->fs=(VFunction*)d.fragmentFunction;r->fetch=r->fs&&r->fs->i->fetch;r->name=r->vs->n+"/"+(r->fs?r->fs->n:"-");
 MTLRenderPipelineDescriptor *k=[MTLRenderPipelineDescriptor new];k.vertexFunction=d.vertexFunction;k.fragmentFunction=d.fragmentFunction;k.depthAttachmentPixelFormat=d.depthAttachmentPixelFormat;k.rasterSampleCount=d.rasterSampleCount;for(int i=0;i<8;i++){auto a=d.colorAttachments[i],b=k.colorAttachments[i];b.pixelFormat=a.pixelFormat;b.blendingEnabled=a.blendingEnabled;b.sourceRGBBlendFactor=a.sourceRGBBlendFactor;b.destinationRGBBlendFactor=a.destinationRGBBlendFactor;b.sourceAlphaBlendFactor=a.sourceAlphaBlendFactor;b.destinationAlphaBlendFactor=a.destinationAlphaBlendFactor;b.rgbBlendOperation=a.rgbBlendOperation;b.alphaBlendOperation=a.alphaBlendOperation;b.writeMask=a.writeMask;}      // 叫的人可能接着改那份描述，抄一份
 const bool page=r->vs->lib->dir.ends_with("kit.vk");r->job=(page?rush():crew()).give([r,k]{cookRender(r,k);},r->vs->code.size()+(r->fs?r->fs->code.size():0));return r;}
static void swapped(VRender *r,MTLRenderPipelineDescriptor *d,VkShaderModule *m){      // 这条管线编不成：换替身再来，没有替身就空着
 r->p=0;for(int i=0;i<2;i++)if(m[i])DestroyShaderModule_(dev,m[i],0);if(r->vs->n.ends_with("Seat")){fprintf(stderr,"[先算位置] %s 没编成，照旧画法\n",r->name.c_str());return;}if(r->fs&&r->fs->n.ends_with("Ink")){r->plainInk=true;r->fs=also(r->fs,r->fs->n.substr(0,r->fs->n.size()-3));fprintf(stderr,"[显卡] %s 印颜色的那份没编成，先不印\n",r->name.c_str());cookRender(r,d);return;}VFunction *f=stand(r->fs),*v=f&&!f->n.ends_with("Plain")?nil:stand(r->vs);      // 顶点和像素合起来太大也编不动，两头一起换小
 if(f||v){fprintf(stderr,"[显卡] %s 用 %s/%s 顶上\n",r->name.c_str(),(v?v:r->vs)->n.c_str(),f?f->n.c_str():r->fs?r->fs->n.c_str():"-");if(f)r->fs=f;if(v)r->vs=v;if(elite&&!r->plainInk&&r->fs)if(VFunction *q=also(r->fs,r->fs->n+"Ink"))r->fs=q;cookRender(r,d);}else{fprintf(stderr,"[显卡] %s 没编成，用到它的那几下跳过\n",r->name.c_str());if(r->vs->lib->dir.ends_with("_own.vk")&&!ownLost.exchange(true))fprintf(stderr,"[显卡] 捏的船画不了，都照底下那条船画\n");}}
// 临时换画什么只许在同一类里换（三角形、三角带算一类，点是另一类），造画法时就要说对。顶点里真往“点大小”写的才是画点的：光声明不算，两百多份顶点个个都声明着
static bool dotted(const vector<uint32_t> &c){std::map<uint32_t,uint32_t> size,whole,to,of;      // 结构→第几项是点大小；常数；指针类型→指着谁；变量→装的是谁
 for(size_t i=5;i<c.size()&&c[i]>>16;i+=c[i]>>16){const uint32_t o=c[i]&0xffff,n=c[i]>>16;if(o==71&&c[i+2]==11&&n>3&&c[i+3]==1)return true;if(o==72&&n>4&&c[i+3]==11&&c[i+4]==1)size[c[i+1]]=c[i+2];else if(o==32)to[c[i+1]]=c[i+3];else if(o==43&&n==4)whole[c[i+2]]=c[i+3];else if(o==59)of[c[i+2]]=to[c[i+1]];
  else if((o==65||o==66)&&n>4&&of.count(c[i+3])){auto m=size.find(of[c[i+3]]);auto k=whole.find(c[i+4]);if(m!=size.end()&&k!=whole.end()&&m->second==k->second)return true;}}return false;}
// Mali（天玑 8200，驱动 r38p1）不抗锯齿时，丢掉的点颜色没了、远近却留下：先画树后画地和天，树片透明的地方就露出清屏的黑（内测 某位玩家）。
// 根子是管线里写死的远近开关从前没照实填，现在哪家显卡都照实填（saidOf），真机上黑块没了、远山的树也密。会丢点的挪到地和天后头画（late）是当时一起加的保险，下回试用包撤掉看看。
// 不写遮罩的那份只在 Mali 不抗锯齿时用，FLAT=1 装作它；LEFT=1 装作远近真留下了，看图用
// 骁龙 8 至尊、8s 四代的船（见 seat.inc、main/plainship.inc）：位置先算好存下，几道都只读它；帆的颜色、花纹、纹章从像素段认，顶点和 0.1.4914 一字节不差
static std::atomic<bool> seatBad{false};extern "C" int kit_dye(void){return elite;}      // 位置对不上，退回顶点现算了；船模里帆的号码藏进颜色
static bool leaky(){static const bool y=[]{const bool y=props.properties.vendorID==0x13b5||getenv("FLAT");if(y)fprintf(stderr,"[显卡] 不抗锯齿时，会丢点的不写遮罩，挪到地和天后头画\n");return y;}();return y;}
static bool left(){static const bool y=getenv("LEFT");return y;}
static void saidOf(VRender *r,bool deep){auto &o=r->said;const string n=r->name.substr(0,r->name.rfind("/存")),&at=r->vs->lib->dir;      // 读存下位置的那条（seat.inc）和本尊一个写法，名字去掉后缀再认
 auto lib=[&](const char *k){return at.ends_with(string(k)+".vk");};auto is=[&](auto... k){return ((n==k)||...);};
 o.t=o.w=false;o.op=VK_COMPARE_OP_ALWAYS;if(!deep)return;auto set=[&](bool w,VkCompareOp op){o.t=true;o.w=w;o.op=op;};
 if(lib("casino")){if(is("cardV/cardF","dieV/dieF","bodyV/inkF","bodyV/cupF","bodyV/coinF"))set(true,VK_COMPARE_OP_LESS_OR_EQUAL);return;}      // 桌面、纸、影子不比远近
 if(lib("games")){if(is("coinV/coinF"))set(true,VK_COMPARE_OP_LESS);return;}
 if(lib("breeze"))return set(true,VK_COMPARE_OP_GREATER);                      // 城里的旗：远近是倒着记的
 if(is("layerV/layerF","forgeLayerV/layerF","forgeYardV/forgeYardF","forgeDabV/forgeDabF","ritePaneV/riteBackF","ritePaneV/gainBackF","proofPaneV/proofBackF"))return;      // 帆影头一趟，帆布层层都要；捏船台的地面、把手盖在最上头；三幕仪式的背景板头一个画
 set(!r->veil&&!is("skyV/skyF","slipFloorV/slipFloorF"),lib("rite")||lib("proof")?VK_COMPARE_OP_LESS:VK_COMPARE_OP_LESS_OR_EQUAL);}
static void cookRender(VRender *r,MTLRenderPipelineDescriptor *d){
 if(lacks.count(32))if(VFunction *v=also(r->vs,r->vs->n+"Cut"),*f=also(r->fs,r->fs?r->fs->n+"Cut":"");v&&f)r->vs=v,r->fs=f;      // 没有裁剪距离：换成像素自己丢的那一对
 static const bool safe=[]{const bool y=props.properties.vendorID==0x19e5||getenv("SAFE");if(y)fprintf(stderr,"[显卡] 陆地、岸边、近处的船用拆开读的那份顶点\n");return y;}();const bool lame=!lacks.empty()&&[&]{const vector<uint32_t> c=r->vs->code;for(size_t k=5;k<c.size()&&(c[k]&0xffff)==17&&c[k]>>16;k+=c[k]>>16)if(lacks.count(c[k+1]))return true;return false;}();      /* 这份顶点要的本事这台没有（顶点里写层号，好几家手机都不认），本来就编不成：有不要它的那份就换上，不然港里小船没有影子 */ if(safe||lame)if(VFunction *v=also(r->vs,r->vs->n+"Safe"))r->vs=v;      // 华为 Maleoon：顶点一次读两个 16 位小数，驱动的编译器就崩（air.py 的 safes）
 // Mali 不抗锯齿时，写了采样点遮罩的该丢不丢，树边一块块黑：换成不写遮罩的那份（air.py 的 flats）
 if(leaky()&&!shoreRung&&r->fs&&d.rasterSampleCount<2)if(VFunction *f=also(r->fs,r->fs->n+"Flat"))r->fs=f,flatOn=true;
 Tick tk(1); modBad=VK_SUCCESS;VkPipelineShaderStageCreateInfo st[2];Spec sp[2];VkShaderModule m[2]={};int n=0;
 auto add=[&](VFunction *f,VkShaderStageFlagBits b){sp[n].put(15,d.rasterSampleCount);sp[n].put(7,caged);for(int q:f->i->fc)sp[n].put(16+q,f->fc.count(q)?f->fc[q]:0);vector<uint32_t> code=f->code;
  if(b==VK_SHADER_STAGE_FRAGMENT_BIT){                       // 像素要的每一样，去顶点那头按名字找位子，改到同一个号上
   std::map<uint32_t,bool> input;for(size_t i=5;i<code.size();i+=code[i]>>16)if((code[i]&0xffff)==59&&code[i+3]==1)input[code[i+2]]=true;
   for(size_t i=5;i<code.size();i+=code[i]>>16)if((code[i]&0xffff)==71&&code[i+2]==30&&input.count(code[i+1])){const auto &want=f->i->in[code[i+3]];const auto &have=r->vs->i->out;size_t k=0;while(k<have.size()&&have[k]!=want)k++;if(k==have.size())no("%s 要的 %s，%s 没给",f->n.c_str(),want.c_str(),r->vs->n.c_str());code[i+3]=k;}}
  m[n]=module_(code,f->n);if(!m[n])fprintf(stderr,"[显卡] 驱动不收着色器 %s/%s（%d）\n",f->lib->dir.substr(f->lib->dir.rfind('/')+1).c_str(),f->n.c_str(),modBad);st[n]={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,0,0,b,m[n],"main",sp[n].get()};n++;};
 add(r->vs,VK_SHADER_STAGE_VERTEX_BIT);if(r->fs)add(r->fs,VK_SHADER_STAGE_FRAGMENT_BIT);
 VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,0,0,dotted(r->vs->code)?VK_PRIMITIVE_TOPOLOGY_POINT_LIST:VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,0,0,1,0,1};VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};rs.lineWidth=1;VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};ms.rasterizationSamples=(VkSampleCountFlagBits)d.rasterSampleCount;VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
 VkPipelineColorBlendAttachmentState at[8]={};VkFormat cf[8]={};int nc=0;static const VkBlendFactor bf[]={VK_BLEND_FACTOR_ZERO,VK_BLEND_FACTOR_ONE,VK_BLEND_FACTOR_SRC_COLOR,VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR,VK_BLEND_FACTOR_SRC_ALPHA,VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,VK_BLEND_FACTOR_DST_COLOR,VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR,VK_BLEND_FACTOR_DST_ALPHA,VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA};
 if(!r->fetch)for(int i=0;i<8;i++){auto a=d.colorAttachments[i];if(a.pixelFormat==MTLPixelFormatInvalid)continue;for(;nc<=i;nc++)cf[nc]=VK_FORMAT_UNDEFINED;cf[i]=fmt(a.pixelFormat).f;auto w=a.writeMask;at[i]={VkBool32(a.blendingEnabled?1:0),bf[a.sourceRGBBlendFactor],bf[a.destinationRGBBlendFactor],(VkBlendOp)a.rgbBlendOperation,bf[a.sourceAlphaBlendFactor],bf[a.destinationAlphaBlendFactor],(VkBlendOp)a.alphaBlendOperation,VkColorComponentFlags((w>>3&1)|(w>>1&2)|(w<<1&4)|(w<<3&8))};if(r->fs){bool has=false;for(int c:r->fs->i->color)has|=c==i;if(!has)at[i].colorWriteMask=0;}else at[i].colorWriteMask=0;}
 for(int i=0;i<nc;i++)r->veil|=at[i].blendEnable;r->holey=r->fs&&!r->fetch&&r->fs->i->kills&&!r->veil&&nc&&d.depthAttachmentPixelFormat!=MTLPixelFormatInvalid;saidOf(r,d.depthAttachmentPixelFormat!=MTLPixelFormatInvalid&&!r->fetch);ds.depthTestEnable=r->said.t;ds.depthWriteEnable=r->said.w;ds.depthCompareOp=r->said.op;rs.frontFace=r->vs->lib->dir.ends_with("casino.vk")?VK_FRONT_FACE_COUNTER_CLOCKWISE:VK_FRONT_FACE_CLOCKWISE;rs.depthBiasEnable=r->vs->n.starts_with("craftShadeV");
 VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,0,0,0,VK_LOGIC_OP_COPY,(uint32_t)nc,at};VkDynamicState dy[]={VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR,VK_DYNAMIC_STATE_CULL_MODE,VK_DYNAMIC_STATE_FRONT_FACE,VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY,VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE,VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE,VK_DYNAMIC_STATE_DEPTH_COMPARE_OP,VK_DYNAMIC_STATE_DEPTH_BIAS_ENABLE,VK_DYNAMIC_STATE_DEPTH_BIAS};VkPipelineDynamicStateCreateInfo dc{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,0,0,10,dy};if(dated)rs.depthBiasEnable=1,dy[8]=dy[9],dc.dynamicStateCount=9;      // 老驱动不能临时开关深度偏移：一直开着，不要的时候偏零
 VkPipelineRenderingCreateInfo rc{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,0,0,(uint32_t)nc,cf,fmt(d.depthAttachmentPixelFormat).f};VkGraphicsPipelineCreateInfo c{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,&rc,0,(uint32_t)n,st,&vi,&ia,0,&vp,&rs,&ms,&ds,&cb,&dc,layout};if(dated){Lane l;l.n=nc;for(int i=0;i<nc;i++)l.c[i].f=cf[i],l.c[i].n=ms.rasterizationSamples;if(!r->fetch)l.z.f=rc.depthAttachmentFormat,l.z.n=ms.rasterizationSamples;c.pNext=0;c.renderPass=lane(l);}{Long t(r->name);Told w(r->name);const string k=r->vs->lib->dir+"/"+r->vs->n+"/"+(r->fs?r->fs->n:"-");const bool fake=refused(r->vs->n)||(r->fs&&refused(r->fs->n))||stout(r->vs,r->fs),spare=stand(r->fs)||stand(r->vs),known=hopeless(k,r->vs,r->fs);VkResult e=modBad<0?modBad:fake||known?VK_ERROR_UNKNOWN:cookG(c,&r->p,r->name,lineOf(k,r->vs,r->fs));if(broken(e)&&modBad>=0&&!fake)give_up(k,r->vs,r->fs);if(broken(e)&&modBad>=0&&!spare){if(!known)dud(e,r->name.c_str());const bool tried=hopeless(k+"/粗",r->vs,r->fs);rough(r->name,tried);c.flags|=VK_PIPELINE_CREATE_DISABLE_OPTIMIZATION_BIT;e=tried||(fake&&flat_no())?VK_ERROR_UNKNOWN:cookG(c,&r->p,r->name,lineOf(k+"/粗",r->vs,r->fs));if(broken(e))give_up(k+"/粗",r->vs,r->fs);}if(broken(e)&&known&&spare){swapped(r,d,m);return;}if(scant(e)){r->p=0;for(auto x:m)if(x)DestroyShaderModule_(dev,x,0);fprintf(stderr,"[显卡] 内存不够，%s 先跳过，画到它时再编\n",r->name.c_str());Hold l(againGate);r->when=CACurrentMediaTime()+3;r->again=d;return;}if(dud(e,r->name.c_str())){swapped(r,d,m);return;}OK(e);}
 bool plain=r->fs&&!r->fetch&&!r->fs->i->kills&&d.depthAttachmentPixelFormat!=MTLPixelFormatInvalid&&nc;for(int i=0;i<nc;i++)plain&=!at[i].blendEnable;if((plain&&r->fs->code.size()>20000)||(left()&&r->holey)){c.stageCount=1;for(int i=0;i<nc;i++)at[i].colorWriteMask=0;Told w(r->name);const string k=r->vs->lib->dir+"/"+r->vs->n+"/"+r->fs->n+"/深";const VkResult e=hopeless(k,r->vs,r->fs)?VK_ERROR_UNKNOWN:cookG(c,&r->first,r->name,lineOf(k,r->vs,r->fs),false);if(scant(e)||dud(e,(r->name+" 只铺深度那条").c_str()))r->first=0;else OK(e);}      // 上色贵、又不挖洞不透明的（船身），多备一条只铺深度的：电脑显卡不会像苹果那样自己剔掉被挡住的面
 for(auto x:m)if(x)DestroyShaderModule_(dev,x,0);
 if(elite&&r->p&&!r->vs->n.ends_with("Seat"))if(VFunction *v=also(r->vs,r->vs->n+"Seat")){VRender *a=[VRender new];a->vs=v;a->fs=r->fs;a->name=r->name+"/存";cookRender(a,d);if(a->p){r->twin=a;r->seated=true;}}
}
// ---------- 命令 ----------
struct Chunk{RawBuf b;VkDescriptorSet s;size_t at,n;};struct Tape{VkCommandPool p;VkCommandBuffer c,pre;VkQueryPool q;};static vector<Chunk*> chunks;static vector<Tape*> tapes;
static Chunk *chunk(size_t need){{Hold l(poolGate);for(size_t i=chunks.size();i--;)if(chunks[i]->n>=need){auto c=chunks[i];chunks.erase(chunks.begin()+i);c->at=0;return c;}}auto c=new Chunk;c->n=MAX(size_t(CHUNK),need);{static std::atomic<int> made;const int k=++made;extern size_t flying_();if(k>=32&&!(k&(k-1)))fprintf(stderr,"[显卡] 小块数据开到第 %d 块，在路上的命令 %zu 份\n",k,flying_());}c->b=rawBuf(c->n,HV,DL);c->at=0;VkDescriptorSetAllocateInfo a{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,0,pool,1,&argl};{Hold l(slotGate);OK(AllocateDescriptorSets_(dev,&a,&c->s));}VkDescriptorBufferInfo d[2]={{c->b.b,0,sizeof(Args)},{c->b.b,0,4096}};VkWriteDescriptorSet w[4];for(int i=0;i<4;i++)w[i]={VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,0,c->s,(uint32_t)i,0,1,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,0,&d[i>>1]};UpdateDescriptorSets_(dev,4,w,0,0);return c;}
static std::atomic<bool> clocked{true};enum{QN=512};static uint32_t ticksN(){static const uint32_t n=profile||SYS_PHONE||getenv("GAUGE")?QN:2;return n;}      // 平时每批活只记头尾两个时刻，量耗时才开足。手机随时可能量一段（gauge），一直开足
static Tape *tape(){{Hold l(poolGate);if(!tapes.empty()){auto t=tapes.back();tapes.pop_back();OK(ResetCommandPool_(dev,t->p,0));return t;}}auto t=new Tape;VkCommandPoolCreateInfo c{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,0,VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,family};OK(CreateCommandPool_(dev,&c,0,&t->p));VkCommandBufferAllocateInfo a{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,0,t->p,VK_COMMAND_BUFFER_LEVEL_PRIMARY,1};OK(AllocateCommandBuffers_(dev,&a,&t->c));OK(AllocateCommandBuffers_(dev,&a,&t->pre));VkQueryPoolCreateInfo q{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,0,0,VK_QUERY_TYPE_TIMESTAMP,ticksN()};if(!clocked||CreateQueryPool_(dev,&q,0,&t->q)<0){t->q=0;if(clocked.exchange(false))fprintf(stderr,"[显卡] 没有计时器可用，每批活的耗时按交出去、做完两个时刻算\n");}return t;}
static std::atomic<uint64_t> wallsN{0};static void wall(VkCommandBuffer c){wallsN++;VkMemoryBarrier2 m{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,0,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,VK_ACCESS_2_MEMORY_WRITE_BIT,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,VK_ACCESS_2_MEMORY_READ_BIT|VK_ACCESS_2_MEMORY_WRITE_BIT};VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO,0,0,1,&m};CmdPipelineBarrier2_(c,&d);}
// 收紧的栅栏：手机显卡先把一趟的顶点全算完、再分块画像素，两头能错开并着干。“所有等所有”逼着下一趟的顶点等上一趟像素画完，白等；华为的说明里点名不推荐。
// 每份命令记着各类活（顶点、像素、算、搬）前头还有哪几类没等过。像素、算、搬照等；顶点只在真读了显卡写过的东西时才等，也只等写它的那一类
enum{BY_DRAW=1,BY_CALC=2,BY_COPY=4,TO_VERTEX=0,TO_PIXEL,TO_CALC,TO_COPY};static std::atomic<bool> tightWalls{false};      // 只有华为默认开，见 boot；走查时 WALLS=tight、WALLS=full 硬定
static void gate_(VkCommandBuffer c,uint8_t &left,int to,uint8_t from){const uint8_t m=left&from;if(!m)return;left&=~m;wallsN++;
 const VkPipelineStageFlags2 out[]={VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT|VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT|VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT,VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT|VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT|VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT,VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT};
 const VkPipelineStageFlags2 in=(m&BY_DRAW?VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT:0)|(m&BY_CALC?VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT:0)|(m&BY_COPY?VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT:0);
 VkMemoryBarrier2 b{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,0,in,VK_ACCESS_2_MEMORY_WRITE_BIT,out[to],VK_ACCESS_2_MEMORY_READ_BIT|VK_ACCESS_2_MEMORY_WRITE_BIT};VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO,0,0,1,&b};CmdPipelineBarrier2_(c,&d);}
// CRUMB=1：每派一个活之前把它的号写进内存，显卡掉线时报出死在哪一个手里
static std::atomic<int> shownN{0};static RawBuf crumbBuf;static vector<string> crumbNames;static uint32_t crumbsN;static string lostAt;      // 只留最近四千样。lostAt：停过一回就放个记号，下回开机自己打开，玩家的日志里就有死在哪一步
static void crumb(VkCommandBuffer c,const string &n){if(!crumbing)return;uint32_t k;{Hold l(gate);if(!crumbBuf.b)crumbBuf=rawBuf(256,HV,HC,DL),crumbNames.resize(4096);k=++crumbsN;crumbNames[k&4095]=n;}wall(c);CmdFillBuffer_(c,crumbBuf.b,0,4,k);wall(c);}
static void guards();
// 掉过线的手机，下回开机换一种画法；别的机器一样不动。换了驱动从头来。记在盘上的 gpu-way：驱动、第几档、关了哪几样，后头是从前每回的经过，日志开头照抄一遍。
// 第 0 档照常；第 1 档只把上回停的那一趟换成最老实的画法；第 2 档是最后一档，下面五样全用上，宁可难看也要进得去。只由掉线往下走，点一下重开一回，从不自己反复重开。
// 停在哪一趟，是问驱动的：活被杀掉以后，里头每一道写下的计时还在，最后写成的那一道后头就是它（halted）。不加栅栏，也不往内存里另写记号
// 骁龙 8 系（old8）第 0 档就退回 0.1.3968 的画法：同一台 iQOO 13，3968 好好的、4306 一打开就停（2026-12-27 内测 某位玩家）。从那以后只对它、或者连它一起改了的有四样：每道前后写记号、不落地的图给真内存、
// 16 位小数的画布不再带“可写”、船和海面用按批拆小的着色器。是哪一样没查出来，四样都不要。
// Adreno 830（elite）再加一条：船、影子、倒影一上来就用简单版的着色器。3968 上那台手机本来就是这么画的——正经的编不过，一条条试三十多秒才换；驱动新一点的编得过，照样停
enum{LESS_SHADE=1,LESS_MIRROR=2,LESS_SHIP=4,LESS_SEA=8,LESS_AIR=16,LESS_ALL=31,LESS_TOWN=32/* 不算在档里：停在城里只换城里，海上照旧 */};static int way=0;static unsigned less=0;static bool tracing=false;static string wayAt,wayWas;static double wayFrom;static std::atomic<unsigned> stopsAt[6];static string stopName;static std::mutex stopGate;
extern "C" int gpu_rung(void){return less&LESS_SHADE;}      // 帆影那道画不画（sea.h 的 layerPass）
extern "C" int gpu_shore_bare(void){return less&&shoreRung>1;}      // 岸上的房子、树都不画：海上说一句（hud.inc）
extern "C" int gpu_last(void){return way>1?trying?2:1:0;}                // 最后一档也停了：外壳不再请玩家重开，请 TA 发日志
static string lessSaid(unsigned b){static const char *const N[]={"影子不画","倒影不画","船用最简单的模型和着色器、不抗锯齿","海面和云用简单的、画幅最小","浪沫、光点、雨不画"};string o;for(int i=0;i<5;i++)if(b>>i&1)o+=(o.empty()?"":"，")+string(N[i]);return o.empty()?"照常":o;}
static unsigned kindOf(const string &n){      // 这一道归哪一样。主画面里样样都有，算船的
 auto has=[&](const char *w){return n.find(w)!=n.npos;};if(has("castV")||has("CastV")||has("layerV")||has("LayerV")||has("ShadowV")||has("ShadeV")||has("portSunV")||has("sunMapV"))return LESS_SHADE;if(has("irrorV")||has("ReflectionV"))return LESS_MIRROR;if(has("shipV")||has("forgeV"))return LESS_SHIP;
 if(n.starts_with("praca")||n.starts_with("north")||has("townLiteV"))return LESS_TOWN;if(has("washV")||has("seatF")||has("waterMesh")||has("atmosphere")||has("paste")||has("fourier")||has("froth")||has("wave"))return LESS_SEA;if(has("spray")||has("bead")||has("launch"))return LESS_AIR;return 0;}
static bool shoreIs(const string &n){return n.find("worldV/")!=n.npos;}
static bool bare(const string &n){for(const char *w:{"homeV/","farmV/","woodsV/","timberV/","portV/tree","skylineV/","nearCraftV/","coasterV/","rockPuffV/"})if(n.starts_with(w))return true;return false;}
static bool bareTitle(const string &n);static std::atomic<bool> titleOn;static int titleRung;
static bool dropped(const string &n){if(bareTitle(n))return true;if(!less)return false;if(shoreRung>1&&bare(n))return true;const unsigned k=kindOf(n);if(k==LESS_SHADE||k==LESS_MIRROR)return less&k;return less&LESS_AIR&&(n.starts_with("sprayV")||n.starts_with("beadV")||n.starts_with("fleckV")||n.starts_with("rainV"));}
// 830、825 停的根治好以后（“先算后画”，见 drains），从前掉线记下的档位就不作数了：第 2 档画幅小、不抗锯齿，细绳金线一动就碎闪（iQOO 13，0.1.4394）。治法换一代，CURED 加一，旧账作废、从第 0 档重来；从前撑了多久的话留着
enum{CURED=1};
// 停在城里：另记一笔（gpu-town，一行驱动版本），下回广场和街上用简单画法。换了驱动就不作数，正经画法再试一回
static string townAt;static std::atomic<bool> townStop{false};
static void townNote(){if(townStop.exchange(true)||townAt.empty())return;if(FILE *f=fopen(townAt.c_str(),"w")){fprintf(f,"%x\n",props.properties.driverVersion);fclose(f);}fprintf(stderr,"[让步] 停在城里：下回广场和街上用简单画法%s\n",townSlow?"（这回用的已经是）":"");}
// 停在岸边：换了 Flat 的先换回原来那份；没换、或者换回去还停，已经在最后一档，就不画房子和树。换了驱动不作数
// 账上末一个数是治法第几代：治法换一代，SHORE_CURED 加一，旧账作废，岸上从头画；同一代的，换游戏版本不清。1：停在岸边的都是连船一起画的那一大道，船那头的查表已经夹住（canvas.inc 的 keyOf；内测 某位玩家，天玑 8200 岸上没有房子）
enum{SHORE_CURED=1};
static string shoreAt;static std::atomic<bool> shoreStop{false};
static void shoreNote(){if(shoreAt.empty()||shoreStop.exchange(true))return;const int to=flatOn&&!shoreRung?1:way>1?2:shoreRung;if(to>shoreRung)if(FILE *f=fopen(shoreAt.c_str(),"w")){fprintf(f,"%x %d %d\n",props.properties.driverVersion,to,int(SHORE_CURED));fclose(f);}
 fprintf(stderr,"[让步] 停在岸边：岸上这回是第 %d 步，下回第 %d 步（1 树和岸上换回原来的写法，2 房子、树、小船都不画）\n",shoreRung,to);}
// 联发科这类手机（Mali）退到第 2 档还停的，换着来：五种都是第 2 档、下标夹住，各多一样；停一回，下次开机换下一种，撑过十分钟才停的不换。跟试用包 0.1.5188、0.1.5191 用同一本账，接着数。TRY_AS=1 走查：不是 Mali 也走；TRY_AT=第几种
static string tryAt,tryWas;enum{TRIED=5};static const char *const TRIES[]={"","照第 2 档","算完真做完了再画","不落地的画布给真内存","还掉的显存先攒着不还","不记每一步"};
static void rounds(const string &home){
 if(way<2||(props.properties.vendorID!=0x13b5&&!getenv("TRY_AS")))return;tryAt=home+"/gpu-try3";int k=1;char l[400];if(FILE *f=fopen(tryAt.c_str(),"r")){if(fgets(l,sizeof l,f))k=atoi(l);while(fgets(l,sizeof l,f))tryWas+=l;fclose(f);}
 if(const char *v=getenv("TRY_AT"))k=atoi(v);trying=(MAX(1,k)-1)%TRIED+1;if(trying==1&&caged&&canCount)caged=2;if(trying==2)setenv("DRAIN","79",1);if(trying==3)grounded=true;if(trying==4)hoard=384u<<20;if(trying==5)crumbing=false;
 fprintf(stderr,"[试法] 这回用第 %d 种：%s\n%s",trying,TRIES[trying],tryWas.size()?("[试法] 从前：\n"+tryWas).c_str():"");}
static void tried(const string &at){const double lasted=CACurrentMediaTime()-wayFrom;const int next=lasted>600?trying:trying%TRIED+1;char b[700];snprintf(b,sizeof b,"  第 %d 种（第 %d 档）撑了 %.0f 秒、%d 张，停在 %s\n",trying,way,lasted,shownN.load(),at.empty()?"没看出来":at.c_str());fprintf(stderr,"[试法]%s[试法] 下回用第 %d 种：%s\n",b,next,TRIES[next]);
 string w=tryWas+b;for(size_t n=std::count(w.begin(),w.end(),'\n');n>16;n--)w.erase(0,w.find('\n')+1);if(FILE *f=fopen(tryAt.c_str(),"w")){fprintf(f,"%d\n%s",next,w.c_str());fclose(f);}}
// 标题页停过：下回标题页一条船都不画，只留海和天。菜单、换存档、导出都不靠那条船（内测 某位玩家，天玑 8350：回回停在标题页画旗舰那一道，到不了主菜单）。不试着换一条船：停的网号 30 就是没存档的新玩家看到的那条，没有哪一型证得了不停。换了驱动或者换了版本从头来。TITLE_RUNG=1 走查
static string titleAt;
// 标题页停过的账 gpu-title：驱动、哪一版记的、几（1 停过，2 停过也说过了，0 抹掉了）、治法第几代、抹过几回。换游戏版本不清，换了显卡驱动才清（内测 某位玩家：每给一版就先白停一回）。
// 哪一版真治好了，TITLE_CURED 加一，旧账作废
enum{TITLE_CURED=0};
static bool titleTold=false,titlePast=false;static int titleWiped=0;static std::atomic<bool> shipSeen{false};
extern "C" void gpu_title(bool on){if(!on&&titleOn)titlePast=true;titleOn=on;}
static void titleWrite(int k){if(titleAt.empty())return;if(FILE *f=fopen(titleAt.c_str(),"w")){fprintf(f,"%x %s %d %d %d\n",props.properties.driverVersion,getenv("APP_VERSION")?:"-",k,int(TITLE_CURED),titleWiped);fclose(f);}}
static void titleRead(const string &home){titleAt=home+"/gpu-title";unsigned d=0;char v[80]="";int k=0,cured=0;if(FILE *f=fopen(titleAt.c_str(),"r")){if(fscanf(f,"%x %79s %d %d %d",&d,v,&k,&cured,&titleWiped)<3||d!=props.properties.driverVersion||cured<TITLE_CURED)k=0,titleWiped=0;fclose(f);}if(const char *q=getenv("TITLE_RUNG"))k=atoi(q);titleRung=k>0;titleTold=k>1;if(titleRung)fprintf(stderr,"[标题] 在标题页停过（%s 记的），这回不画船，只留海和天\n",v);}
static void titleStop(){if(!titleOn||titleAt.empty())return;titleWrite(titleRung?2:1);fprintf(stderr,"[标题] 停在标题页，下回不画船\n");}
// 标题页稳稳过了，又在外头画着船跑满十分钟没停：这笔账抹掉，下回标题页照常画。只抹一回：抹了又停的，说明外头不停、偏偏标题页停，再抹就是停一回、好一回来回转
static void titleWell(double dt){if(!titleRung||!titlePast||titleWiped||titleOn)return;static const double need=getenv("TITLE_WELL")?atof(getenv("TITLE_WELL")):600;static double ran=0;if(!shipSeen.exchange(false)||ran<0)return;ran+=MIN(dt,.25);if(ran<need)return;ran=-1;titleWiped=1;titleWrite(0);titleRung=0;fprintf(stderr,"[标题] 画着船跑满 %.0f 秒没停，下回标题页照常画船\n",need);}
// 菜单上那行小字，只说一回：头一次不画船的那回开机
extern "C" const char *gpu_title_say(void){static const bool now=titleRung&&!titleTold;if(!now)return nullptr;static const bool noted=(titleWrite(2),true);(void)noted;return "这台手机画船会停住，船先不画，存档都在。";}
static bool bareTitle(const string &n){if(!titleRung||!titleOn)return false;const unsigned k=kindOf(n);return k==LESS_SHADE||k==LESS_MIRROR||k==LESS_SHIP||n.starts_with("timberV")||n.starts_with("benchV");}
static void ways(const string &home){
 if(getenv("BIG"))tracing=true;
 remove((home+"/gpu-rung").c_str());wayAt=home+"/gpu-way";wayFrom=CACurrentMediaTime();unsigned long d=0;int cured=0;char l[600];bool mine=false;if(FILE *f=fopen(wayAt.c_str(),"r")){if(fgets(l,sizeof l,f)&&sscanf(l,"%lx %d %x %d",&d,&way,&less,&cured)>=3&&d==props.properties.driverVersion){mine=!elite||cured>=CURED;if(!mine)fprintf(stderr,"[让步] 从前记的第 %d 档作废：停的根治过了，从头来\n",way);while(fgets(l,sizeof l,f))wayWas+=l;}fclose(f);}
 townAt=home+"/gpu-town";unsigned long td=0;if(FILE *f=fopen(townAt.c_str(),"r")){if(fscanf(f,"%lx",&td)!=1)td=0;fclose(f);}townSlow=getenv("TOWN_SLOW")||(td&&td==props.properties.driverVersion)||(mine&&(wayWas.find("停在 praca")!=string::npos||wayWas.find("停在 north")!=string::npos));if(townSlow)fprintf(stderr,"[让步] 这台在城里停过，广场和街上用简单画法\n");
 shoreAt=home+"/gpu-shore";if(FILE *f=fopen(shoreAt.c_str(),"r")){unsigned long v=0;int k=0,cured=0;if(fscanf(f,"%lx %d %d",&v,&k,&cured)>=2&&v==props.properties.driverVersion){if(cured>=SHORE_CURED)shoreRung=MAX(0,MIN(k,2));else fprintf(stderr,"[让步] 从前记的岸边第 %d 步作废：治法换过了，岸上从头画\n",k);}fclose(f);}if(const char *v=getenv("SHORE"))shoreRung=atoi(v);if(shoreRung)fprintf(stderr,"[让步] 这台在岸边停过：%s\n",shoreRung>1?"房子、树、小船都不画，只留地形、码头和船":"树和岸上换回原来的写法");
 if(!mine)way=0,less=0;if(const char *v=getenv("WAY"))way=atoi(v),less=getenv("LESS")?strtoul(getenv("LESS"),0,0):LESS_SHADE|LESS_SHIP;way=MAX(0,MIN(way,2));if(way>1)less=LESS_ALL;{const char *v=getenv("CAGE");caged=v?atoi(v):way>0&&props.properties.vendorID==0x13b5;}/* 只给停过的开：慢多少还没有真机的数，没停过的不动 */if(!way)less=0;titleRead(home);rounds(home);if(elite)tracing=true;if(elite&&wayWas.find("停在 hullSeat")!=string::npos){seatBad=true;fprintf(stderr,"[先算位置] 从前停在这一道，不用它\n");}if(wayWas.size())fprintf(stderr,"[让步] 从前：\n%s",wayWas.c_str());if(old8)fprintf(stderr,"[让步] 骁龙 8 系：照 3968 的画法起步%s\n",elite?"，船、影子、倒影直接用简单版的着色器；算完真做完了再画":"");if(elite||less&LESS_SHIP)meek=",shipV,castV,castV51,layerV,mirrorV,submergedV83,touchV88,forgeV,forgeCastV,forgeCastV51,forgeLayerV,forgeMirrorV,forgeSubmergedV,forgeTouchV,";if(!way)return;
 if(meek.empty())meek=",";if(less&LESS_SHIP){setenv("THRIFT","1",1);setenv("NO_MSAA","1",1);}if(less&LESS_SEA){meek+="waterF,squallF,daylightF,atmosphere,";setenv("STEP","3",1);}tracing=true;fprintf(stderr,"[让步] 这台掉过线，这回用第 %d 档：%s\n",way,lessSaid(less).c_str());}
static bool lastRung(){return way>=2;}
static void stepDown(){      // 掉线了：记下停在哪一样、撑了多久，定下回怎么画
 unsigned most=0,k=0;for(int i=0;i<5;i++)if(stopsAt[i]>most)most=stopsAt[i],k=1u<<i;string at;{Hold l(stopGate);at=stopName;stopName.clear();}titleStop();if(trying)tried(at);const bool town=townStop&&!townSlow&&!most;/* 头一回停在城里：海上那几样不动，只换城里 */const int next=town?way:MIN(way+1,2);const unsigned then=town?less:next>1?LESS_ALL:k?k:LESS_SHADE|LESS_SHIP;char b[500];
 snprintf(b,sizeof b,"  第 %d 档（%s）撑了 %.0f 秒、%d 张，停在 %s\n",way,lessSaid(less).c_str(),CACurrentMediaTime()-wayFrom,shownN.load(),at.empty()?"没看出来":at.c_str());fprintf(stderr,"[让步]%s[让步] 下回第 %d 档：%s\n",b,next,lessSaid(then).c_str());
 string was=wayWas+b;for(size_t n=std::count(was.begin(),was.end(),'\n');n>12;n--)was.erase(0,was.find('\n')+1);if(wayAt.size())if(FILE *f=fopen(wayAt.c_str(),"w")){fprintf(f,"%x %d %x %d\n%s",props.properties.driverVersion,next,then,int(CURED),was.c_str());fclose(f);}}
extern "C" void shell_gone(void);extern "C" void shell_reopen(void);extern "C" bool stage_away(void);
// 驱动编着色器时崩了一条（mtl_and.inc 的 downed 认下、记好了）：补上工人，让其余的编完，再重开一回，用替身。准备页上自己重开；玩着的时候，画面还走就不打扰，停了才存档、弹一句
static void mend(const string &no,bool anew){
#if SYS_PHONE
 const string sus=no.substr(0,no.size()-3)+".sus";if(anew)remove(sus.c_str());if((oven.single=sys_trials(no,sus)))fprintf(stderr,"[显卡] 驱动编着色器时崩过，这回一条一条编\n");
 // 走查：PIPE_LATE=秒数，进了游戏过这么久崩一条，后台编的；负数是主线程正等着的那条
 if(const char *v=getenv("PIPE_LATE")){const int s=atoi(v);std::thread([s]{while(kit_prep)std::this_thread::sleep_for(std::chrono::seconds(1));std::this_thread::sleep_for(std::chrono::seconds(abs(s)));auto f=[]{safely("走查","走查 0",0,[]{sys_fault();return VK_SUCCESS;});};if(s<0)dispatch_async(dispatch_get_main_queue(),^{if(getenv("PIPE_DEAF"))f();else fprintf(stderr,"[走查] 主线程等着，%s\n",awaited(rush().give(f))?"等到了":"放手了");});else crew().give(f);}).detach();}
 std::thread([]{int told=0;for(;;){while(sem_wait(&bell_));lostOne=true;verdict=0;int was=through_;double moved=CACurrentMediaTime();bool kept=true;
  for(;;std::this_thread::sleep_for(std::chrono::milliseconds(200))){const int n=MIN(fell_.load(),32);for(;told<n;told++){const Fall f=falls_[told];Dl_info d{};dladdr((void*)f.pc,&d);kept&=f.kept;
     fprintf(stderr,"[显卡] 驱动编着色器时自己崩了：信号 %d，%s+0x%lx，当时在编 %d 条%s\n",f.sig,d.dli_fname?strrchr(d.dli_fname,'/')?strrchr(d.dli_fname,'/')+1:d.dli_fname:"?",(long)(f.pc-(uintptr_t)d.dli_fbase),f.with,f.kept?"":"，没记下来");for(int i=0;i<32;i++)if(const int t=slots_[i].tid;i==f.slot||(f.slot<0&&t>0))fprintf(stderr,"[显卡]   %s：%.*s\n",f.slot<0?"可能是":"就是",slots_[i].n-1,slots_[i].line);
     if(f.slot>=0){const string w(slots_[f.slot].line,slots_[f.slot].n-1);const size_t q=w.rfind(' ');Hold l(beatenGate);beaten[tail(w.substr(0,q))]=w.substr(q+1);}      // 盘上已经记了；同名的还有几份（常数不同），这回就用替身，别再崩一遍
     {Hold l(oven.g);oven.in--;oven.solo=false;}oven.c.notify_all();crew().hire();rush().hire();moved=CACurrentMediaTime();}
   if(const int t=through_;t!=was)was=t,moved=CACurrentMediaTime();int live=0,vague=0;for(auto &s:slots_)live+=s.tid>0;for(int i=0;i<told;i++)vague+=falls_[i].slot<0;const double quiet=CACurrentMediaTime()-moved;
   if((live<=vague&&crew().dry()&&rush().dry()&&quiet>(kit_prep?2:.5))||quiet>(kit_prep?60:10))break;}
  kit_keep();fprintf(stderr,"[显卡] 别的编完了，%s\n",kit_prep?"重开一回":"这一样先不画，下回用替身");fflush(stderr);if(kit_prep&&kept){shell_reopen();return;}
  {Hold l(crew().g);verdict=CACurrentMediaTime();}crew().idle.notify_all();
  static std::atomic<int> beat{0};static int asked=0;int mute=0;const double t0=CACurrentMediaTime();      // 等的都放手了，看十五秒缓没缓过来。画面和主线程各看各的：主线程卡着，画面照走，可菜单点不动，一样是卡住
  for(int at=shownN,still=0;CACurrentMediaTime()<t0+15;std::this_thread::sleep_for(std::chrono::milliseconds(200))){if(beat==asked){asked++;mute=0;dispatch_async(dispatch_get_main_queue(),^{beat++;});}else mute++;const int n=shownN;if(n!=at)at=n,still=0;else still++;if(stage_away())still=mute=0;if(still>=25||mute>=25){shell_gone();return;}}}}).detach();
#endif
}
static bool perish(const char *why){
#if SYS_PHONE
 if(gone.exchange(true))return true;fprintf(stderr,"[显卡] 掉线了：%s\n",why);trail();if(strcmp(why,"十秒没动静"))faults();crumbs();if(!ownFell())stepDown();/* 画着捏的船停的，先只撤捏的船，别的画法不动 */fflush(stderr);if(!booted)return false;shell_gone();return true;
#else
 return false;
#endif
}
static void crumbs(){if(lostAt.size())if(FILE *f=fopen(lostAt.c_str(),"w"))fclose(f);guards();static std::atomic<bool> said{false};if(!crumbBuf.m.p)return;if(said.exchange(true)){std::this_thread::sleep_for(std::chrono::milliseconds(5000));return;}std::this_thread::sleep_for(std::chrono::milliseconds(200));const uint32_t k=*(volatile uint32_t*)crumbBuf.m.p;if(kindOf(crumbNames[k&4095])==LESS_TOWN)townNote();if(shoreIs(crumbNames[k&4095]))shoreNote();fprintf(stderr,"[掉线] 正在做第 %u 个：",k);for(uint32_t i=k>4?k-4:1;i<k+3&&i<=crumbsN;i++)fprintf(stderr,"%s%s",i==k?" ▶":" ",crumbNames[i&4095].c_str());fputc('\n',stderr);}
static std::atomic<uint64_t> epoch{1};static bool tally;      // TALLY=1：每次提交里各小程序派了几回、0 号参数的指纹
@interface VDrawable:NSObject<CAMetalDrawable>{@public VTexture *t;uint32_t i;int k;}@end
@implementation VDrawable -(id<MTLTexture>)texture{return t;}-(CALayer*)layer{return nil;}-(void)present{}-(double)presentedTime{return 0;}-(NSUInteger)drawableID{return i;}-(void)addPresentedHandler:(void(^)(id<MTLDrawable>))b{}@end
struct SeatBook;
@interface VCmd:NSObject<MTLCommandBuffer>{@public std::shared_ptr<SeatBook> seats;bool ownNow;/* 上一道记完以后又绑过捏船的画法 */vector<char> own;/* 和 steps 一一对应：这一道里有没有捏的船 */VDrawable *show;id face;vector<std::pair<VBeat*,uint64_t>> rings,waitsFor;Tape *t;VkCommandBuffer c;vector<Chunk*> ch;vector<id> keep;vector<MTLCommandBufferHandler> done;vector<RawBuf> trash;vector<Bay*> used;uint64_t id_,value;int nq,cut,sums;/* 这一份里把水推了几步，见 LONG */size_t cargo[4];/* 搭车的：传图几笔、几点，清零几张图、几块缓冲 */vector<string> marks,steps;std::map<string,std::pair<int,uint32_t>> log;double t0,t1;MTLCommandBufferStatus state;bool over,tight,wears;/* 这一份里画着玩家捏的船 */uint8_t left[4];uint64_t seg;double spent;std::mutex g;std::condition_variable bell;id enc;}-(instancetype)bare;-(void)fresh_;-(void)split;@property(copy) NSString *label;@end
// Adreno 830、825 的驱动有个毛病：计算着色器按地址写进缓冲的数，紧跟着给顶点读，会读到没写完的，三角形缺一截、拉出去一大片。
// 加栅栏、分两次交、用时间线都拦不住，只有等显卡把算的那份真做完了，再交画的那份才对。别人在 830 原厂驱动（0x80320040）上量出来的：github.com/x86sim/metal2vulkan 的 bf4cc4f14。
// 我们内测的日志对得上：iQOO 13 上认得出位置的 15 回停，全在刚算完骨架、帆布、树以后头几趟读它们的（帆影、分层影、港口日影）；花屏那张是船的顶点飞出去盖住了海和城（2026-12-28）。
// 所以这几款：一趟画的顶点、索引、画几个，要读刚算出来的缓冲，就把前半份先交掉、等它做完，后半份另开一份。NO_DRAIN=1 走查：不等；DRAIN=1 别的显卡也等
// 清零也一样：emptyBeach 把“树有几棵”清成零，findGrove 接着往上数；清零没落实，数就一张张攒上去，拿几百万棵去写、去画。小米 25053RT47C（Adreno 825）三回都停在 findGrove
static bool zeroes(const string &n){return n.starts_with("empty")||n=="resetArgs";}
static std::atomic<uint64_t> segN{0};static std::mutex segGate;static std::map<uint64_t,uint64_t> segAt;static std::atomic<int> splitN{0},soakN{0};static std::atomic<double> soakT{0};
// 哪几种读法要等，按位：1 顶点读的缓冲、画几个（清零的也算），2 像素读的缓冲，4 顶点读的贴图，8 像素读的贴图，16 算接着算的缓冲，32 算接着算的贴图，64 搬
static unsigned drains(){static const unsigned on=getenv("NO_DRAIN")?0:getenv("DRAIN")?atoi(getenv("DRAIN")):elite?15:0;return on;}
// WHOSE=1 走查：刚算出来还没等它做完就读的，谁写、谁读、怎么读，各报一回
static void whose(uint64_t now,VRes *r,const string &by,const char *how);static bool surveys(){static const bool on=getenv("WHOSE");return on;}static void soak(VCmd *c,const std::set<uint64_t> &hots);
static void full(VCmd *c){wall(c->c);memset(c->left,0,4);}static void await(VCmd *c,int to,uint8_t from=7){if(c->tight)gate_(c->c,c->left[to],to,from);}static void did(VCmd *c,uint8_t k){for(auto &x:c->left)x|=k;}
static VRes *base(VTexture *t){while(t->parent)t=t->parent;return t;}static void wrote_(VRes *r,uint8_t k){if(r&&!(r->by&k))r->by|=k;}
static void hold(VCmd *c,VRes *r){if(r&&r->late)[(VBuffer*)r here];if(r&&r->seen!=c->id_){r->seen=c->id_;c->keep.push_back(r);}}
// 画法也要攥到这条命令做完：海重搭时旧海连同它的画法一起放掉，显卡还没画完就拆了程序，核显当场卡死掉线（群战连打几场必现）
template<class T> static void grip(VCmd *c,T *p){if(p&&p->seen.exchange(c->id_)!=c->id_)c->keep.push_back(p);}
static void *room(VCmd *c,size_t n,Chunk **in,size_t *at){n=(n+255)&~size_t(255);if(c->ch.empty()||c->ch.back()->at+n>c->ch.back()->n)c->ch.push_back(chunk(n));auto k=c->ch.back();*in=k;*at=k->at;k->at+=n;return (char*)k->b.m.p+*at;}
static bool listing(){static const int at=getenv("PASSES")?atoi(getenv("PASSES")):0;return at&&(shownN==at||shownN==at+1);}      // 连列两张：有的活隔一张才做
static const char *hangs(){static const char *const s=getenv("HANG_AT");static const bool late=getenv("HANG_OWN");return !s||(late&&!ownSeen)?nullptr:s;}      /* HANG_OWN=1：等捏的船画过了再装作停 */      // HANG_AT=ship,shade,sea：走查，装作一画到这一样就停；换成最老实的画法就不停。shore 是一画到岸就停，不画房子和树才好，shore1 是换回原来的写法就好；any 是换了一样还停、到最后一档才好，always 是怎么都停，few6 是六十张以后连停六回就好了
static void mark(VCmd *c,string s){if(hangs()&&c->cut<0&&strstr(hangs(),"shore")&&shoreIs(s)&&shoreRung<(strstr(hangs(),"shore1")?1:2))c->cut=int(c->steps.size());static const char *const fw=hangs()?strstr(hangs(),"few"):nullptr;static const int few=fw?atoi(fw+3):0;if(few&&c->cut<0&&shownN>60&&kindOf(s)==LESS_SHIP){static int k=0;if(k++<few)c->cut=int(c->steps.size());}if(hangs()&&c->cut<0&&kindOf(s)==LESS_SHIP&&(strstr(hangs(),"always")||(strstr(hangs(),"any")&&way<2)))c->cut=int(c->steps.size());if(hangs()&&c->cut<0)for(auto &e:{std::pair<const char*,unsigned>{"ship",LESS_SHIP},{"shade",LESS_SHADE},{"sea",LESS_SEA},{"town",LESS_TOWN}})if(strstr(hangs(),e.first)&&kindOf(s)==e.second&&!(e.second==LESS_TOWN?townSlow:less&e.second))c->cut=int(c->steps.size());
 if(tracing||hangs())c->steps.push_back(s),c->own.push_back(c->ownNow);c->ownNow=false;if((!profile&&!tracing)||!c->t->q||c->nq>=QN-2)return;CmdWriteTimestamp2_(c->c,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,c->t->q,c->nq++);if(profile)c->marks.push_back(std::move(s));}
// 这份活半路被杀了：看它写成了几个计时，下一道就是停的那一道。头一回没开计时，看不出来，从这会儿起开（停一回到真丢，中间总有好几份）
static void halted(VCmd *c){if(!SYS_PHONE)return;tracing=true;const int n=int(c->steps.size());if(!n)return;int at=c->cut;if(at<0){if(!c->t->q)return;vector<std::array<uint64_t,2>> a(c->nq);if(GetQueryPoolResults_(dev,c->t->q,0,c->nq,a.size()*16,a.data(),16,VK_QUERY_RESULT_64_BIT|VK_QUERY_RESULT_WITH_AVAILABILITY_BIT)<0)return;at=0;for(int i=2;i<c->nq;i++)if(a[i][1])at=i-1;}
 if(at>=n)return;const string &w=c->steps[at];if(size_t(at)<c->own.size())ownThere=c->own[at];const unsigned k=kindOf(w);if(k==LESS_TOWN)townNote();if(shoreIs(w))shoreNote();for(int i=0;i<5;i++)if(k==1u<<i)stopsAt[i]++;if(!k)stopsAt[5]++;{Hold l(stopGate);static double when=0;const double t=CACurrentMediaTime();if(stopName.empty()||t-when>4)stopName=w;when=t;}/* 停一回，后头两三批也跟着报停（多半是贴界面的 quadV）：账上记头一个，那才是停的地方（内测 某位玩家，停在 floatHarbour 却记成 quadV） */static std::atomic<int> said;if(said++<60)fprintf(stderr,"[让步] 停在第 %d 道（共 %d）：%s，前一道 %s\n",at+1,n,w.c_str(),at?c->steps[at-1].c_str():"没有");}
// 贵的先只铺一遍深度：电脑显卡不会自己剔掉被挡住的，铺一遍省像素。手机不铺：分块的显卡排块时自己就先排出了谁挡谁，再铺等于船的顶点（四万条指令）白算一遍
static std::atomic<bool> laying{getenv("FIRST")||(!SYS_PHONE&&!getenv("NO_FIRST"))};static std::atomic<const char*> again_{nullptr};static std::atomic<int> extraWalls{0};      // 后两个是 gauge 量价钱用的
// 一头（顶点、像素、计算）眼下绑着什么
struct Side{uint32_t bn[31]={};const void *p0=0;uint32_t n0=0,at0=0;Chunk *in0=0;uint64_t b[31]={};VTexture *__strong t[64]={};uint32_t sm[16]={};VBuffer *__strong bo[31]={};uint32_t tg[31]={};bool dirty=true;uint32_t at=0;Chunk *in=0;};
static void lack(VFunction *f,const char *what,int k){static bool on=getenv("LACK")!=0;if(!on)return;static std::map<string,int> *seen=new std::map<string,int>;Hold l(gate);if(!(*seen)[f->n+what+std::to_string(k)]++)fprintf(stderr,"[没绑] %s 要 %d 号%s\n",f->n.c_str(),k,what);}      // LACK=1：着色器登记了要用、那头却没给的
static std::mutex heldGate;static std::map<string,vector<std::array<uint64_t,31>>> heldBy;
static void lies(uint64_t at){if(!trying)return;{Hold l(spanGate);int n=0;string o;for(auto &e:spans)if(at-e.first<(5ull<<30)||e.first-at<(1ull<<30)){char b[60];snprintf(b,60," %llx+%zx",(unsigned long long)e.first,e.second.n);o+=b;if(++n%12==0)fprintf(stderr,"[占地]%s\n",o.c_str()),o.clear();if(n>=900)break;}fprintf(stderr,"[占地]%s\n[占地] 共 %d 块\n",o.c_str(),n);}
 Hold l(heldGate);for(auto &e:heldBy)for(auto &q:e.second){string o;for(int i=0;i<31;i++)if(q[i]){char b[40];snprintf(b,40," %d:%llx",i,(unsigned long long)q[i]);o+=b;}fprintf(stderr,"[地址] %s%s\n",e.first.c_str(),o.c_str());}}
static void keepAddress(const string &n,const uint64_t *b,uint64_t ro){Hold l(heldGate);auto &v=heldBy[n];std::array<uint64_t,31> q;for(int i=0;i<31;i++)q[i]=i?b[i]:ro;/* 0 号记常量表 */for(auto &x:v)if(x==q)return;if(v.size()<4)v.push_back(q);else v[3]=q;}
static bool fill(VCmd *c,Side &s,VFunction *f,const uint32_t *grid,VTexture *__strong *screen=nullptr){
 Tick tk(4); size_t at;Args *a=(Args*)room(c,sizeof(Args),&s.in,&at);s.at=at; a->ro=f->lib->ro.at;
 if(f->i->p0){                                              // 常数通道：0 号缓冲的内容要和 Args 在同一块里，不在就再抄一份。留够 4096，着色器按这么大声明的
  if(!s.p0)no("%s 的 0 号参数没给",f->n.c_str());if(s.in0!=s.in){Chunk *k;size_t q;char *to=(char*)room(c,4096,&k,&q);if(k!=s.in){s.in0=nullptr;s.dirty=true;return false;}{Tick tk(2);memcpy(to,s.p0,MIN(s.n0,4096u));}s.in0=k;s.at0=q;}
 }memcpy(a->b,s.b,sizeof a->b);memcpy(a->n,s.bn,sizeof s.bn);if(static const bool shy=getenv("GUARD_TEST");shy)for(auto &x:a->n)x/=2;a->n[31]=f->lib->roN;if(trying)keepAddress(f->n,s.b,a->ro);a->none=guardLog.at+65536;a->log=guardLog.at;const Info &i=*f->i;
 for(auto &e:i.buf){if(s.bo[e.first])hold(c,s.bo[e.first]);if(!s.b[e.first]||(SYS_PHONE&&(!s.bn[e.first]||s.bn[e.first]>>31))){/* 没绑的；长度是 0、起点过了尾的也算没绑 */lack(f,"缓冲",e.first);static const RawBuf *none=new RawBuf(rawBuf(1<<20,HV,0));static const bool z=(memset(none->m.p,0,1<<20),true);(void)z;a->b[e.first]=none->at;a->n[e.first]=1<<20;}}
 for(auto &e:i.tex){VTexture *t=s.t[e.first];if(!t){lack(f,"贴图",e.first);a->t[e.first]=e.second.w?stored(blank[3+e.second.kind]):sampled(blank[e.second.kind]);if(e.second.both)a->t[e.first+32]=sampled(blank[e.second.kind]);continue;}hold(c,t);a->t[e.first]=e.second.w?stored(t):sampled(t);if(e.second.both)a->t[e.first+32]=sampled(t);}
 for(size_t k=0;k<i.own.size();k++)a->own[k]=i.own[k];if(grid)memcpy(a->grid,grid,12);if(screen)for(int k=0;k<8;k++)if(screen[k])a->t[56+k]=stored(screen[k]);if(screen&&screen[0]&&!screen[7]&&!ordered&&!SYS_PHONE)a->t[63]=sampled(screen[0]);      /* 电脑上的替代版从普通贴图表里读这一点，见 game.py 的 free() */memcpy(a->s,s.sm,sizeof s.sm);s.dirty=false;return true;
}
static uint64_t small(VCmd *c,const void *p,size_t n,Side *z=nullptr){Chunk *k;size_t at;void *to=room(c,z?MAX(n,size_t(4096)):n,&k,&at);memcpy(to,p,n);if(z)z->p0=to,z->n0=n,z->in0=k,z->at0=at;return k->b.at+at;}
static void zero(Side &s,VBuffer *b,size_t o){char *q=(char*)b.contents;s.p0=q?q+o:nullptr;s.n0=b?b->n-o:0;s.in0=nullptr;}
@interface VEnc:NSObject{@public VCmd *cb;}@property(copy) NSString *label;@end @implementation VEnc @synthesize label;@end
#include "seat.inc"
static void seatWarm(VLibrary *l){if(l&&(l->all.count("hullSeat")||l->all.count("forgeSeat"))){VFunction *f=nil;seatPipe(l,&f);}}
// ---------- 计算 ----------
@interface VComp:VEnc<MTLComputeCommandEncoder>{@public Side s;VCompute *p;VkPipeline on;bool together,live;vector<const void*> wrote,read;string names;bool met;}@end
static bool townDraw(VCmd *c,VFunction *f,Side &s);
@implementation VComp
-(void)setComputePipelineState:(id<MTLComputePipelineState>)x{p=(VCompute*)x;grip(cb,p);s.dirty=true;}-(void)setBuffer:(id<MTLBuffer>)b offset:(NSUInteger)o atIndex:(NSUInteger)i{VBuffer *v=(VBuffer*)b;s.b[i]=v?v->r.at+o:0;s.bn[i]=v?v->n-o:0;s.bo[i]=v;s.dirty=true;if(!i)zero(s,v,o);}-(void)setBufferOffset:(NSUInteger)o atIndex:(NSUInteger)i{s.b[i]=s.bo[i]->r.at+o;s.bn[i]=s.bo[i]->n-o;s.dirty=true;if(!i)zero(s,s.bo[0],o);}-(void)setBytes:(const void*)q length:(NSUInteger)n atIndex:(NSUInteger)i{s.b[i]=small(cb,q,n,i?nullptr:&s);s.bn[i]=n;s.bo[i]=nil;s.dirty=true;}-(void)setTexture:(id<MTLTexture>)t atIndex:(NSUInteger)i{s.t[i]=(VTexture*)t;s.dirty=true;}-(void)setThreadgroupMemoryLength:(NSUInteger)n atIndex:(NSUInteger)i{s.tg[i]=n;}-(void)setSamplerState:(id<MTLSamplerState>)x atIndex:(NSUInteger)i{s.sm[i]=x?((VTap*)x)->n:0;s.dirty=true;}
-(void)go:(MTLSize)g by:(MTLSize)t threads:(MTLSize)n{
 if(!g.width||!g.height||!g.depth)return;if(VCompute *o=instead(p))p=o;VFunction *f=p->f;
 if(townSlow&&(f->n=="praca"||f->n=="north")&&townDraw(cb,f,s)){on=0;met=false;s.dirty=true;wrote.clear();read.clear();return;}
 // 手机：一份活里把水往前推得太多步，就先交掉、等做完再接着推。安卓上一份活占显卡太久会被系统掐掉，整个掉线：别家船的尾流底图要推三百步，一千六百多道塞在一份里，Mali-G78 上做到七百道就死，回回进不了海（2026-12-29 内测 某位玩家）。
 // 只数推了几步，不数一共几道：海战一格本来就过一百二十道，照道数拆会天天拆。平常一格最多推八步，到不了；那台死在一百四十步上下，十六步留八倍多的余地。LONG=几步 走查，0 不拆
 static const int most=getenv("LONG")?atoi(getenv("LONG")):SYS_PHONE?16:0;if(most&&f->n=="waveRow86"&&++cb->sums>most){static std::atomic<int> k;if(const int i=++k;!(i&(i-1)))fprintf(stderr,"[显卡] 一份活里把水推了 %d 步，先交这些再接着推，第 %d 回\n",most,i);[cb split];cb->sums=1;on=0;met=false;s.dirty=true;wrote.clear();read.clear();}
 if(drains()&&!zeroes(f->n)){bool wait=false;for(auto &e:f->i->buf)if(VBuffer *b=s.bo[e.first];b&&b->zeroed==cb->seg)wait=true;if(wait){[cb split];on=0;met=false;s.dirty=true;wrote.clear();read.clear();}}
 if(drains()&48||surveys()){std::set<uint64_t> hots;for(auto &e:f->i->buf)if(VBuffer *b=s.bo[e.first];b&&b->hot){if(surveys())whose(cb->seg,b,f->n,"算读缓冲");if(drains()&16)hots.insert(b->hot);}for(auto &e:f->i->tex)if(VTexture *t=s.t[e.first];t&&(!e.second.w||e.second.both)&&base(t)->hot){if(surveys())whose(cb->seg,base(t),f->n,"算读贴图");if(drains()&32)hots.insert(base(t)->hot);}
  if(hots.size()){const uint64_t was=cb->seg;soak(cb,hots);if(cb->seg!=was)on=0,met=false,s.dirty=true,wrote.clear(),read.clear();}}
 if(elite)seatNote(cb,f,s);if(!met)met=true,await(cb,TO_CALC);for(auto &e:f->i->buf)if(e.second){wrote_(s.bo[e.first],BY_CALC);if(s.bo[e.first]){s.bo[e.first]->hot=cb->seg;s.bo[e.first]->who=f->n.c_str();if(zeroes(f->n))s.bo[e.first]->zeroed=cb->seg;}}for(auto &e:f->i->tex)if(e.second.w&&s.t[e.first]){VTexture *t=(VTexture*)base(s.t[e.first]);wrote_(t,BY_CALC);t->hot=cb->seg;t->who=f->n.c_str();}
 if(!together){bool clash=false;auto in=[](const vector<const void*> &v,const void *x){for(auto y:v)if(x==y)return true;return false;};auto each=[&](auto go){for(auto &e:f->i->buf)if(s.bo[e.first])go((const void*)s.bo[e.first]->r.b,e.second);for(auto &e:f->i->tex)if(s.t[e.first])go((const void*)root(s.t[e.first]),e.second.w);};each([&](const void *x,bool w){clash|=in(wrote,x)||(w&&in(read,x));});static const char *peek=getenv("PEEK");if(peek&&f->n==peek){NSMutableArray *T=[NSMutableArray new];for(auto &e:f->i->tex)if(s.t[e.first])[T addObject:s.t[e.first]];const string n=f->n;vector<uint8_t> z0(s.n0);if(s.p0)memcpy(z0.data(),s.p0,s.n0);cb->done.push_back([^(id<MTLCommandBuffer>){dispatch_async(dispatch_get_global_queue(0,0),^{peekAt(n.c_str(),T,z0);});} copy]);}      // PEEK=计算程序名：每派一次，把它绑的贴图各读一格平均色出来
  static const bool slow=getenv("WALLS")&&!strcmp(getenv("WALLS"),"1");if(clash||slow){[self settle];wrote.clear();read.clear();}each([&](const void *x,bool w){(w?wrote:read).push_back(x);});}
 if(f->i->barrier&&(n.width%t.width||n.height%t.height||n.depth%t.depth))no("%s 有组内等待，却没派满整组",f->n.c_str());
 VkPipeline q=[p for:t mem:s.tg];if(!q)return;if(q!=on){CmdBindPipeline_(cb->c,VK_PIPELINE_BIND_POINT_COMPUTE,q);on=q;if(p->f->lib->own)cb->ownNow=cb->wears=true,ownBound(p->met,p->f->n);}const uint32_t grid[3]={uint32_t(n.width),uint32_t(n.height),uint32_t(n.depth)};if(p->f!=f)f=p->f,s.dirty=true;while(!fill(cb,s,f,grid));if(listing())fprintf(stderr,"[道] 算 %s %ux%ux%u 点\n",f->n.c_str(),grid[0],grid[1],grid[2]);if(tally){auto &y=cb->log[f->n];y.first++;auto q=(const unsigned char*)s.p0;if(q)for(uint32_t i=0;i<MIN(s.n0,4096u);i++)y.second=(y.second^q[i])*16777619u;}const VkDescriptorSet ds[2]={bigset,s.in->s};const uint32_t z=f->i->p0?s.at0:0,off[4]={s.at,s.at,z,z};CmdBindDescriptorSets_(cb->c,VK_PIPELINE_BIND_POINT_COMPUTE,layout,0,2,ds,4,off);if(crumbing){char b[90];snprintf(b,90," %dx%dx%d 组 %dx%dx%d",int(g.width),int(g.height),int(g.depth),int(t.width),int(t.height),int(t.depth));string z=f->n+b;if(f->n=="seen86"){char q[400];auto cpu=[&](int i)->const float*{if(s.bo[i])return (const float*)((char*)((VBuffer*)s.bo[i]).contents+(s.b[i]-((VBuffer*)s.bo[i])->r.at));for(auto k:cb->ch)if(s.b[i]>=k->b.at&&s.b[i]<k->b.at+CHUNK)return (const float*)((char*)k->b.m.p+(s.b[i]-k->b.at));return nullptr;};
  auto F=cpu(8),T=cpu(2),K=cpu(5),G=cpu(0),P=cpu(1);z+="{";for(int i:{0,1,2,5,8}){snprintf(q,400," b%d=%llx+%u%s",i,(unsigned long long)s.b[i],s.bn[i],s.bo[i]?"缓":"");z+=q;}if(F){snprintf(q,400," 沉%g 命%g,%g,%g 角%g,%g,%g",F[11],F[124],F[125],F[126],F[116],F[117],F[118]);z+=q;}if(T){snprintf(q,400," 航迹%g,%g",T[0],T[1]);z+=q;}if(K)for(int j=0;j<4;j++){snprintf(q,400," 船%d:%g 框%g,%g,%g,%g",j,K[j*52+6],K[j*52],K[j*52+1],K[j*52+2],K[j*52+3]);z+=q;}if(G){snprintf(q,400," g%g,%g,%g,%g",G[0],G[1],G[2],G[3]);z+=q;}if(P){snprintf(q,400," link%g,%g,%g",P[192],P[193],P[194]);z+=q;}
  for(auto &e:f->i->tex){VTexture *t=s.t[e.first];if(t){snprintf(q,400," t%d:%s%dx%dx%d层%d级%d+%d格%d图%llx%s",e.first,e.second.w?"写":"",t->w,t->h,t->d,t->layers,t->mips,t->baseLevel,int(t->pf),(unsigned long long)t->im,t->parent?"子":"");z+=q;}}z+="}";}crumb(cb->c,z);}CmdDispatch_(cb->c,g.width,g.height,g.depth);did(cb,BY_CALC);if(fine){full(cb);char q[80];snprintf(q,sizeof q," %dx%dx%d 组 %dx%dx%d",int(g.width),int(g.height),int(g.depth),int(t.width),int(t.height),int(t.depth));mark(cb,f->n+q);}else if(profile||tracing||hangs())mark(cb,f->n);
}
-(void)dispatchThreads:(MTLSize)n threadsPerThreadgroup:(MTLSize)t{[self go:MTLSizeMake((n.width+t.width-1)/t.width,(n.height+t.height-1)/t.height,(n.depth+t.depth-1)/t.depth) by:t threads:n];}-(void)dispatchThreadgroups:(MTLSize)g threadsPerThreadgroup:(MTLSize)t{[self go:g by:t threads:MTLSizeMake(g.width*t.width,g.height*t.height,g.depth*t.depth)];}
-(void)settle{if(cb->tight)await(cb,TO_CALC);else full(cb);}-(void)memoryBarrierWithScope:(MTLBarrierScope)x{[self settle];wrote.clear();read.clear();}-(void)endEncoding{cb->enc=nil;}
@end
// ---------- 画 ----------
struct Stroke{VRender *p;VkPrimitiveTopology t;VkViewport vp;VkRect2D sc;VkCullModeFlags cull;VkFrontFace face;float bias[3];bool dt,dw;VkCompareOp op;VkDescriptorSet s;uint32_t off[4];int kind;VkBuffer ib;size_t io;VkIndexType it;uint32_t a[5];VkBuffer ab;size_t ao;};
static void told_(VRender *r,const Stroke &q){if(r->fetch)return;auto &o=r->said;const bool ok=o.t==q.dt&&(!q.dt||(o.w==q.dw&&o.op==q.op));static const bool all=getenv("SAID");      // SAID=1：对上的也报一声，走查数有几条
 if(ok?!all||o.met.exchange(true):o.told.exchange(true))return;fprintf(stderr,"[显卡] 写死的和真用的%s：%s（%s），写死 测%d 记%d 比%d，真用 测%d 记%d 比%d\n",ok?"对上":"对不上",r->name.c_str(),r->vs->lib->dir.substr(r->vs->lib->dir.rfind('/')+1).c_str(),o.t,o.w,o.op,q.dt,q.dw,q.op);}
static void leave_(VkCommandBuffer c){if(dated)CmdEndRenderPass_(c);else CmdEndRendering_(c);}
static void wait(uint64_t v);
static void whose(uint64_t now,VRes *r,const string &by,const char *how){if(!r||!r->hot)return;const bool here=r->hot==now;if(!here){uint64_t v=0,done=0;{Hold l(segGate);if(auto i=segAt.find(r->hot);i!=segAt.end())v=i->second;}GetSemaphoreCounterValue_(dev,line,&done);if(done>=v)return;}
 static std::set<string> *said=new std::set<string>;static std::mutex g;Hold l(g);const string w=string(how)+(here?" 同份 ":" 前份 ")+(r->who?r->who:"?")+" → "+by;if(said->insert(w).second)fprintf(stderr,"[谁读] %s\n",w.c_str());}
static void soak(VCmd *c,const std::set<uint64_t> &hots){const double t0=CACurrentMediaTime();bool here=false;uint64_t v=0,done=0;{Hold l(segGate);for(uint64_t h:hots)if(h==c->seg)here=true;else if(auto i=segAt.find(h);i!=segAt.end())v=MAX(v,i->second);}
 if(here)[c split];else{if(!v)return;GetSemaphoreCounterValue_(dev,line,&done);if(done>=v)return;wait(v);}
 soakN++;soakT=soakT+(CACurrentMediaTime()-t0);static int told=0;if(const int f=shownN;f>=told+(told<900?300:3000)){static double t=0;static int n=0,k=0;fprintf(stderr,"[先算后画] 近 %d 张，每张等 %.1f 回（拆开 %.1f 回）、%.1f 毫秒\n",f-told,double(soakN-n)/(f-told),double(splitN-k)/(f-told),(soakT-t)*1e3/(f-told));t=soakT;n=soakN;k=splitN;told=f;}}
@interface VDraw:VEnc<MTLRenderCommandEncoder>{@public VRender *use;bool deepOn,mixed;      // 两种画法来回切时，深度图头一次接上才清，中间要留着
  MTLRenderPassDescriptor *d;Side s[2];VRender *p;VDepth *z;uint32_t W,H;VkViewport vp;VkRect2D sc;VkCullModeFlags cull;VkFrontFace face;float bias[3];VTexture *__strong screen[8];vector<Stroke> all;string names;uint8_t need;/* 顶点读的东西，是哪几类活写的 */bool early;/* 顶点自己也写 */std::set<uint64_t> hots;/* 顶点读的缓冲是哪几份算的活写的 */}@end
// 着色器要自己读写这张画布，造的时候却没说：换一张带用途的，画面抄过去，旧的等显卡用完再收。一张画布只换一回；这一趟还没写进命令，抄在它前头
static void writable(VCmd *c,VTexture *t){
 if(open_(t))return;if(t->parent)no("画布的分身要读写");MTLTextureDescriptor *d=[MTLTextureDescriptor new];d.pixelFormat=t->pf;d.textureType=t->ty;d.width=t->w;d.height=t->h;d.depth=t->d;d.arrayLength=t->layers;d.mipmapLevelCount=t->mips;d.storageMode=t->mode;d.usage=t->us|MTLTextureUsageShaderWrite;
 VTexture *n=(VTexture*)[(id<MTLDevice>)theDev newTextureWithDescriptor:d];full(c);for(uint32_t l=0;l<t->mips;l++){VkImageCopy z{{side(t->pf),l,0,t->layers},{},{side(t->pf),l,0,t->layers},{},{MAX(1u,t->w>>l),MAX(1u,t->h>>l),t->d}};CmdCopyImage_(c->c,t->im,VK_IMAGE_LAYOUT_GENERAL,n->im,VK_IMAGE_LAYOUT_GENERAL,1,&z);}full(c);
 std::swap(t->im,n->im);std::swap(t->m,n->m);std::swap(t->us,n->us);std::swap(t->st,n->st);std::swap(t->si,n->si);std::swap(t->rt,n->rt);std::swap(t->vt,n->vt);std::swap(t->vi,n->vi);c->keep.push_back(n);fprintf(stderr,"[画布] %ux%u 格式 %d 要自己读写，换成可写的\n",t->w,t->h,int(t->pf));}
@implementation VDraw
-(void)open:(int)m again:(bool)again{                       // m 1 平常，2 着色器自己读写画布
 VkCommandBuffer c=cb->c;VkRenderingAttachmentInfo at[8]={},dz={VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};int n=0;static const VkAttachmentLoadOp lo[]={VK_ATTACHMENT_LOAD_OP_DONT_CARE,VK_ATTACHMENT_LOAD_OP_LOAD,VK_ATTACHMENT_LOAD_OP_CLEAR};
 for(int i=0;i<8;i++){auto a=d.colorAttachments[i];VTexture *t=(VTexture*)a.texture;if(!t)continue;for(;n<=i;n++)at[n]={VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};hold(cb,t);const auto q=a.clearColor;VkClearValue cv;cv.color={{float(q.red),float(q.green),float(q.blue),float(q.alpha)}};
  if(m==2){if(!again&&a.loadAction==MTLLoadActionClear){VkImageSubresourceRange r{side(t->pf),t->baseLevel,1,t->baseLayer,1};CmdClearColorImage_(c,t->im,VK_IMAGE_LAYOUT_GENERAL,&cv.color,1,&r);}continue;}
  at[i].imageView=target(t,a.level,a.slice);at[i].imageLayout=VK_IMAGE_LAYOUT_GENERAL;at[i].loadOp=again?VK_ATTACHMENT_LOAD_OP_LOAD:lo[a.loadAction];const bool keepit=a.storeAction==MTLStoreActionStore||a.storeAction==MTLStoreActionStoreAndMultisampleResolve;at[i].storeOp=keepit?VK_ATTACHMENT_STORE_OP_STORE:VK_ATTACHMENT_STORE_OP_DONT_CARE;at[i].clearValue=cv;if(VTexture *r=(VTexture*)a.resolveTexture;r&&a.storeAction>=MTLStoreActionMultisampleResolve){hold(cb,r);at[i].resolveMode=VK_RESOLVE_MODE_AVERAGE_BIT;at[i].resolveImageView=target(r,0,0);at[i].resolveImageLayout=VK_IMAGE_LAYOUT_GENERAL;}}
 VTexture *t=(VTexture*)d.depthAttachment.texture;if(t&&m==1){hold(cb,t);dz.imageView=target(t,d.depthAttachment.level,d.depthAttachment.slice);dz.imageLayout=VK_IMAGE_LAYOUT_GENERAL;dz.loadOp=deepOn?VK_ATTACHMENT_LOAD_OP_LOAD:lo[d.depthAttachment.loadAction];deepOn=true;const auto da=d.depthAttachment.storeAction;dz.storeOp=mixed||da==MTLStoreActionStore||da==MTLStoreActionStoreAndMultisampleResolve?VK_ATTACHMENT_STORE_OP_STORE:VK_ATTACHMENT_STORE_OP_DONT_CARE;dz.clearValue.depthStencil={float(d.depthAttachment.clearDepth),0};
  if(VTexture *r=(VTexture*)d.depthAttachment.resolveTexture;r&&da>=MTLStoreActionMultisampleResolve){hold(cb,r);dz.resolveMode=VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;dz.resolveImageView=target(r,0,0);dz.resolveImageLayout=VK_IMAGE_LAYOUT_GENERAL;}}      // 深度也要合成一张：海战的火、烟、水花按它判断被谁挡住
 if(m==2)wall(c);VkRenderingInfo r{VK_STRUCTURE_TYPE_RENDERING_INFO,0,0,{{0,0},{W,H}},1,0,m==2?0u:(uint32_t)n,at,t&&m==1?&dz:nullptr};if(dated){VkFormat cf[8]={};uint32_t cn[8]={};for(int i=0;i<n;i++)if(VTexture *x=(VTexture*)d.colorAttachments[i].texture)cf[i]=fmt(x->pf).f,cn[i]=x->samples;enter(c,r,cf,cn,t?fmt(t->pf).f:VK_FORMAT_UNDEFINED,t?t->samples:1);return;}
#if SYS_PHONE
 CmdBeginRendering_(c,&r);
#else
 begin_(c,r,all.empty()?"(只清)":all.front().p->name.c_str());
#endif

}
-(void)setRenderPipelineState:(id<MTLRenderPipelineState>)x{p=(VRender*)x;grip(cb,p);s[0].dirty=s[1].dirty=true;}-(void)setDepthStencilState:(id<MTLDepthStencilState>)x{z=(VDepth*)x;}-(void)setCullMode:(MTLCullMode)x{cull=(VkCullModeFlags)x;}-(void)setFrontFacingWinding:(MTLWinding)w{face=w==MTLWindingClockwise?VK_FRONT_FACE_CLOCKWISE:VK_FRONT_FACE_COUNTER_CLOCKWISE;}
-(void)setViewport:(MTLViewport)v{vp={float(v.originX),float(v.originY+v.height),float(v.width),-float(v.height),float(v.znear),float(v.zfar)};}-(void)setScissorRect:(MTLScissorRect)r{sc={{int(r.x),int(r.y)},{uint32_t(r.width),uint32_t(r.height)}};}-(void)setDepthBias:(float)b slopeScale:(float)k clamp:(float)c{bias[0]=b;bias[1]=c;bias[2]=k;}
#define BIND(N,k) -(void)set##N##Buffer:(id<MTLBuffer>)b offset:(NSUInteger)o atIndex:(NSUInteger)i{VBuffer *v=(VBuffer*)b;s[k].b[i]=v?v->r.at+o:0;s[k].bn[i]=v?v->n-o:0;s[k].bo[i]=v;s[k].dirty=true;if(!i)zero(s[k],v,o);}-(void)set##N##Bytes:(const void*)q length:(NSUInteger)n atIndex:(NSUInteger)i{s[k].b[i]=small(cb,q,n,i?nullptr:&s[k]);s[k].bn[i]=n;s[k].bo[i]=nil;s[k].dirty=true;}-(void)set##N##Texture:(id<MTLTexture>)t atIndex:(NSUInteger)i{s[k].t[i]=(VTexture*)t;s[k].dirty=true;}
BIND(Vertex,0)BIND(Fragment,1)
-(void)setFragmentTextures:(const id<MTLTexture> __unsafe_unretained*)t withRange:(NSRange)r{for(NSUInteger i=0;i<r.length;i++)[self setFragmentTexture:t[i] atIndex:r.location+i];}-(void)setFragmentSamplerState:(id<MTLSamplerState>)x atIndex:(NSUInteger)i{s[1].sm[i]=x?((VTap*)x)->n:0;s[1].dirty=true;}-(void)setVertexSamplerState:(id<MTLSamplerState>)x atIndex:(NSUInteger)i{s[0].sm[i]=x?((VTap*)x)->n:0;s[0].dirty=true;}-(void)pushDebugGroup:(NSString*)x{}-(void)popDebugGroup{}
#define SHIFT(N,k) -(void)set##N##BufferOffset:(NSUInteger)o atIndex:(NSUInteger)i{[self set##N##Buffer:s[k].bo[i] offset:o atIndex:i];}
SHIFT(Vertex,0)SHIFT(Fragment,1)
-(Stroke&)ready:(MTLPrimitiveType)t{
 if(!p->seated)return [self lay:t];VRender *const mine=p;if(s[0].dirty||s[1].dirty){use=mine;if(const uint64_t at=seatFor(cb,s[0],mine,hots))s[0].b[13]=at,s[0].bn[13]=s[0].bn[1]/2,s[0].bo[13]=nil,use=mine->twin;}p=use;Stroke &q=[self lay:t];p=mine;return q;}
-(Stroke&)lay:(MTLPrimitiveType)t{
 static const VkPrimitiveTopology tp[]={VK_PRIMITIVE_TOPOLOGY_POINT_LIST,VK_PRIMITIVE_TOPOLOGY_LINE_LIST,VK_PRIMITIVE_TOPOLOGY_LINE_STRIP,VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP};if(p->fetch)for(int i=0;i<8;i++)if((screen[i]=(VTexture*)d.colorAttachments[i].texture))writable(cb,screen[i]);
 VFunction *f=p->fs?p->fs:p->vs;if(s[0].dirty||s[1].dirty)for(int k=0;k<(p->fs?2:1);k++){const Info &i=*(k?p->fs:p->vs)->i;for(auto &e:i.buf)if(VBuffer *b=s[k].bo[e.first]){if(surveys())whose(cb->seg,b,p->name,k?"像素读缓冲":"顶点读缓冲");if(!k)need|=b->by;if(b->hot&&drains()&(k?2:1))hots.insert(b->hot);if(e.second)wrote_(b,BY_DRAW),early|=!k;}
   for(auto &e:i.tex)if(VTexture *x=s[k].t[e.first]){if(VTexture *t=(VTexture*)base(x);t->hot){if(surveys())whose(cb->seg,t,p->name,k?"像素读贴图":"顶点读贴图");if(drains()&(k?8:4))hots.insert(t->hot);}if(!k)need|=base(x)->by|(x->us&MTLTextureUsageShaderWrite?BY_CALC:0)|(x->us&MTLTextureUsageRenderTarget?BY_DRAW:0);if(e.second.w)wrote_(base(x),BY_DRAW),early|=!k;}}
 if(s[0].dirty||s[1].dirty)do{while(!fill(cb,s[0],p->vs,nullptr));while(!fill(cb,s[1],f,nullptr,p->fetch?screen:nullptr));}while(s[0].in!=s[1].in);if(all.empty()||all.back().p!=p)cb->keep.push_back(p);
 const bool dt=z&&d.depthAttachment.texture&&(z->w||z->op!=VK_COMPARE_OP_ALWAYS);all.push_back({p,tp[t],vp,sc,cull,face,{bias[0],bias[1],bias[2]},dt,dt&&z->w,z?z->op:VK_COMPARE_OP_ALWAYS,s[0].in->s,{s[0].at,s[1].at,p->vs->i->p0?s[0].at0:0,f->i->p0?s[1].at0:0}});if(((profile&&!fine)||tracing||hangs())&&!dropped(p->name)&&names.find(p->name)==names.npos)names+=(names.empty()?"":"+")+p->name;return all.back();
}
-(void)drawPrimitives:(MTLPrimitiveType)t vertexStart:(NSUInteger)a vertexCount:(NSUInteger)n instanceCount:(NSUInteger)k{if(!n||!k)return;Stroke &q=[self ready:t];q.kind=0;q.a[0]=n;q.a[1]=k;q.a[2]=a;q.a[3]=0;}-(void)drawPrimitives:(MTLPrimitiveType)t vertexStart:(NSUInteger)a vertexCount:(NSUInteger)n{[self drawPrimitives:t vertexStart:a vertexCount:n instanceCount:1];}
-(void)drawPrimitives:(MTLPrimitiveType)t vertexStart:(NSUInteger)a vertexCount:(NSUInteger)n instanceCount:(NSUInteger)k baseInstance:(NSUInteger)f{if(!n||!k)return;Stroke &q=[self ready:t];q.kind=0;q.a[0]=n;q.a[1]=k;q.a[2]=a;q.a[3]=f;}
-(void)drawIndexedPrimitives:(MTLPrimitiveType)t indexCount:(NSUInteger)n indexType:(MTLIndexType)k indexBuffer:(id<MTLBuffer>)b indexBufferOffset:(NSUInteger)o instanceCount:(NSUInteger)m{[self drawIndexedPrimitives:t indexCount:n indexType:k indexBuffer:b indexBufferOffset:o instanceCount:m baseVertex:0 baseInstance:0];}
-(void)drawIndexedPrimitives:(MTLPrimitiveType)t indexType:(MTLIndexType)k indexBuffer:(id<MTLBuffer>)b indexBufferOffset:(NSUInteger)o indirectBuffer:(id<MTLBuffer>)a indirectBufferOffset:(NSUInteger)w{Stroke &q=[self ready:t];hold(cb,(VBuffer*)b);hold(cb,(VBuffer*)a);need|=((VBuffer*)a)->by|((VBuffer*)b)->by|BY_CALC;for(VBuffer *x:{(VBuffer*)a,(VBuffer*)b})if(x->hot)hots.insert(x->hot);q.kind=3;q.ib=((VBuffer*)b)->r.b;q.io=o;q.it=k==MTLIndexTypeUInt16?VK_INDEX_TYPE_UINT16:VK_INDEX_TYPE_UINT32;q.ab=((VBuffer*)a)->r.b;q.ao=w;}
-(void)drawPrimitives:(MTLPrimitiveType)t indirectBuffer:(id<MTLBuffer>)b indirectBufferOffset:(NSUInteger)o{Stroke &q=[self ready:t];hold(cb,(VBuffer*)b);need|=((VBuffer*)b)->by|BY_CALC;if(((VBuffer*)b)->hot)hots.insert(((VBuffer*)b)->hot);q.kind=1;q.ib=((VBuffer*)b)->r.b;q.io=o;}
-(void)drawIndexedPrimitives:(MTLPrimitiveType)t indexCount:(NSUInteger)n indexType:(MTLIndexType)k indexBuffer:(id<MTLBuffer>)b indexBufferOffset:(NSUInteger)o instanceCount:(NSUInteger)m baseVertex:(NSInteger)v baseInstance:(NSUInteger)f{if(!n||!m)return;Stroke &q=[self ready:t];hold(cb,(VBuffer*)b);need|=((VBuffer*)b)->by;if(((VBuffer*)b)->hot)hots.insert(((VBuffer*)b)->hot);q.kind=2;q.ib=((VBuffer*)b)->r.b;q.io=o;q.it=k==MTLIndexTypeUInt16?VK_INDEX_TYPE_UINT16:VK_INDEX_TYPE_UINT32;q.a[0]=n;q.a[1]=m;q.a[2]=0;q.a[3]=(uint32_t)v;q.a[4]=f;}
-(void)drawIndexedPrimitives:(MTLPrimitiveType)t indexCount:(NSUInteger)n indexType:(MTLIndexType)k indexBuffer:(id<MTLBuffer>)b indexBufferOffset:(NSUInteger)o{[self drawIndexedPrimitives:t indexCount:n indexType:k indexBuffer:b indexBufferOffset:o instanceCount:1 baseVertex:0 baseInstance:0];}
-(void)list:(bool)deep{                                      // 走查：这一道多大、读写整屏几回、每条画法画了几回几个顶点
 std::map<string,std::array<uint64_t,3>> m;for(auto &q:all){string own;for(VFunction *f:{q.p->vs,q.p->fs})if(f&&own.empty())for(int k:f->i->fc)if(f->fc.count(k)&&f->fc[k])own+="·"+std::to_string(k)+"="+std::to_string(f->fc[k]);auto &e=m[q.p->name+own+(deep&&q.p->first&&q.dw?"（铺深度多一遍）":"")];e[0]++;e[1]+=q.kind==1||q.kind==3?0:uint64_t(q.a[0])*q.a[1];e[2]+=q.kind==1||q.kind==3;}
 string o;char b[200];for(int i=0;i<8;i++)if(auto a=d.colorAttachments[i];a.texture){VTexture *x=(VTexture*)a.texture;snprintf(b,200," 色%dx%dx%d格式%d%s%s%s%s",x->w,x->h,x->samples,int(x->pf),x->us&MTLTextureUsageShaderWrite?"·可写":"",a.loadAction==MTLLoadActionLoad?"·读回":a.loadAction==MTLLoadActionClear?"·清":"",a.storeAction==MTLStoreActionStore||a.storeAction==MTLStoreActionStoreAndMultisampleResolve?"·存":"",a.resolveTexture?"·合":"");o+=b;}
 if(auto a=d.depthAttachment;a.texture){VTexture *x=(VTexture*)a.texture;snprintf(b,200," 深%dx%dx%d%s%s%s",x->w,x->h,x->samples,a.loadAction==MTLLoadActionLoad?"·读回":a.loadAction==MTLLoadActionClear?"·清":"",a.storeAction==MTLStoreActionStore||a.storeAction==MTLStoreActionStoreAndMultisampleResolve?"·存":"",a.resolveTexture?"·合":"");o+=b;}
 for(auto &e:m){snprintf(b,200,"\n[道]    %s 画 %llu 回，顶点 %llu%s",e.first.c_str(),(unsigned long long)e.second[0],(unsigned long long)e.second[1],e.second[2]?"，另有几回数由显卡定":"");o+=b;}fprintf(stderr,"[道] 画%s\n",o.c_str());}
// 只剩“清一遍”的一道：用搬的命令清，不开画布。骁龙 8 系有两回就停在一笔都没画、只清两张画布的那一道
-(bool)wipe{if(!less||all.size())return false;bool any=false;auto can=[&](id<MTLTexture> x,MTLLoadAction l){VTexture *t=(VTexture*)x;if(!t)return true;any=true;return l==MTLLoadActionClear&&t->samples==1&&t->mode!=MTLStorageModeMemoryless;};
 for(int i=0;i<8;i++){auto a=d.colorAttachments[i];if(a.resolveTexture||!can(a.texture,a.loadAction))return false;}auto z=d.depthAttachment;if(z.resolveTexture)return false;if(z.texture&&((VTexture*)z.texture)->mode!=MTLStorageModeMemoryless&&!can(z.texture,z.loadAction))return false;if(!any)return false;full(cb);
 for(int i=0;i<8;i++)if(auto a=d.colorAttachments[i];a.texture){VTexture *t=(VTexture*)a.texture;hold(cb,t);const auto q=a.clearColor;const VkClearColorValue v={{float(q.red),float(q.green),float(q.blue),float(q.alpha)}};const VkImageSubresourceRange r{side(t->pf),t->baseLevel+uint32_t(a.level),1,t->baseLayer+uint32_t(a.slice),1};CmdClearColorImage_(cb->c,t->im,VK_IMAGE_LAYOUT_GENERAL,&v,1,&r);}
 if(VTexture *t=(VTexture*)z.texture;t&&t->mode!=MTLStorageModeMemoryless){hold(cb,t);const VkClearDepthStencilValue v={float(z.clearDepth),0};const VkImageSubresourceRange r{side(t->pf),t->baseLevel+uint32_t(z.level),1,t->baseLayer+uint32_t(z.slice),1};CmdClearDepthStencilImage_(cb->c,t->im,VK_IMAGE_LAYOUT_GENERAL,&v,1,&r);}
 full(cb);mark(cb,"(只清，没开画布)");cb->enc=nil;return true;}
// 会丢点、又记远近的，挪到最后一笔不透明的后头；树又在它们里头垫底（丢点的地面、房子先画）。叠上去的水雾、灯照旧在它们后头
-(void)late{VTexture *t=(VTexture*)d.depthAttachment.texture;if(!leaky()||!t||t->samples>1)return;for(auto &q:all)hang_on(q.p);/* 编完才知道哪条会丢点 */auto hole=[](const Stroke &q){return q.p->holey&&q.dt&&q.dw;};size_t n=0;bool any=false;for(size_t i=0;i<all.size();i++)if(!all[i].p->veil&&!hole(all[i]))n=i+1;for(size_t i=0;i<n;i++)any|=hole(all[i]);if(!any)return;
 vector<Stroke> a,g,w;for(size_t i=0;i<n;i++){const Stroke &q=all[i];(!hole(q)?a:q.p->name.starts_with("woodsV/")||q.p->name.starts_with("portV/tree")?w:g).push_back(q);}a.insert(a.end(),g.begin(),g.end());a.insert(a.end(),w.begin(),w.end());std::copy(a.begin(),a.end(),all.begin());}
-(void)endEncoding{
 if(titleRung&&!titleOn&&!shipSeen)for(auto &q:all)if(kindOf(q.p->name)==LESS_SHIP){shipSeen=true;break;}
 if(less||(titleRung&&titleOn)){all.erase(std::remove_if(all.begin(),all.end(),[](auto &q){return dropped(q.p->name);}),all.end());if([self wipe])return;}
 [self late];
 if(drains()&&all.size()&&hots.size()){if(elite)seatEarly(cb,hots);soak(cb,hots);}
 bool plain=false,fetch=false;for(auto &q:all){if(!q.p->p&&q.p->again)retry(q.p);hang_on(q.p);(q.p->fetch?fetch:plain)=true;}mixed=plain&&fetch;VkCommandBuffer c=cb->c;if(cb->tight){if(fetch||early)full(cb);else await(cb,TO_VERTEX,need),await(cb,TO_PIXEL);}for(int i=0;i<8;i++){auto a=d.colorAttachments[i];for(id<MTLTexture> x:{a.texture,a.resolveTexture})if(x)wrote_(base((VTexture*)x),BY_DRAW);}for(id<MTLTexture> x:{d.depthAttachment.texture,d.depthAttachment.resolveTexture})if(x)wrote_(base((VTexture*)x),BY_DRAW);if(crumbing){string b="画";for(auto &q:all)if(b.find(q.p->name)==b.npos)b+=" "+q.p->name;crumb(c,b);}bool deepfirst=false;if(laying)for(auto &q:all)deepfirst|=q.p->first&&q.dw&&(q.op==VK_COMPARE_OP_LESS_OR_EQUAL);int mode=0;string was;
 for(int pass=deepfirst?0:1;pass<2;pass++){                  // 0：贵的先只铺深度；1：正画
  const char *const twin=pass?again_.load():nullptr;VkPipeline on=0;VkDescriptorSet set=0;const Stroke *last=nullptr;uint32_t off[4]={~0u,~0u,~0u,~0u};
  bool again=false;for(size_t k=0;k<all.size();k++){auto &q=all[k];const bool part=q.p->first&&q.dw&&q.op==VK_COMPARE_OP_LESS_OR_EQUAL;if(!pass&&!part)continue;const int want=q.p->fetch?2:1;if(mode!=want){if(mode){leave_(c);wall(c);}[self open:want again:mode!=0];mode=want;last=nullptr;on=0;}
   if(fine){const string nm=(pass?"画 ":"铺深度 ")+q.p->name;if(!was.empty()&&was!=nm)mark(cb,was);was=nm;}
   if(pass&&left()&&!again&&q.p->holey&&q.dw&&q.p->first){again=true;k--;}else again=false;
   const VkPipeline pl=pass&&!again?q.p->p:q.p->first;if(!pl)continue;if(pl!=on){CmdBindPipeline_(c,VK_PIPELINE_BIND_POINT_GRAPHICS,on=pl);if(q.p->vs->lib->own)cb->ownNow=cb->wears=true,ownBound(q.p->met,q.p->name);}
   if(!last||last->p!=q.p||last->dt!=q.dt||last->dw!=q.dw||last->op!=q.op)told_(q.p,q);
   if(!last||memcmp(&q.t,&last->t,offsetof(Stroke,s)-offsetof(Stroke,t))){CmdSetPrimitiveTopology_(c,q.t);CmdSetViewport_(c,0,1,&q.vp);CmdSetScissor_(c,0,1,&q.sc);CmdSetCullMode_(c,q.cull);CmdSetFrontFace_(c,q.face);CmdSetDepthTestEnable_(c,q.dt);CmdSetDepthWriteEnable_(c,q.dw);CmdSetDepthCompareOp_(c,q.op);if(!dated)CmdSetDepthBiasEnable_(c,q.bias[0]||q.bias[2]);CmdSetDepthBias_(c,q.bias[0],clampBias?q.bias[1]:0,q.bias[2]);}
   if(set!=q.s||memcmp(off,q.off,16)){const VkDescriptorSet ds[2]={bigset,q.s};CmdBindDescriptorSets_(c,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,0,2,ds,4,q.off);set=q.s;memcpy(off,q.off,16);}
   const bool more=twin&&q.dw&&W>=640&&q.p->name.starts_with(twin);if(q.kind==0)CmdDraw_(c,q.a[0],q.a[1],q.a[2],q.a[3]);else if(q.kind==1)CmdDrawIndirect_(c,q.ib,q.io,1,16);else{if(!last||last->kind<2||last->ib!=q.ib||last->io!=q.io||last->it!=q.it)CmdBindIndexBuffer_(c,q.ib,q.io,q.it);if(q.kind==3)CmdDrawIndexedIndirect_(c,q.ab,q.ao,1,20);else CmdDrawIndexed_(c,q.a[0],q.a[1],q.a[2],(int32_t)q.a[3],q.a[4]);if(more){if(q.kind==3)CmdDrawIndexedIndirect_(c,q.ab,q.ao,1,20);else CmdDrawIndexed_(c,q.a[0],q.a[1],q.a[2],(int32_t)q.a[3],q.a[4]);}}last=&q;}
 }
 if(listing())[self list:deepfirst];if(!mode)[self open:1 again:false];leave_(c);did(cb,BY_DRAW);if(fine)full(cb);mark(cb,fine?(was.empty()?"(只清)":was):(names.empty()?"(只清)":names));cb->enc=nil;}
@end
// ---------- 搬 ----------
@interface VBlit:VEnc<MTLBlitCommandEncoder>@end
// 借来的内存（newBufferWithBytesNoCopy，没给还法的）：显卡往里写了，做完抄回原处。海面寄存（Sea::park）就靠它：写进映射着的临时文件，过后换一个对象再读
static void homeward(VCmd *c,VBuffer *b,size_t at,size_t n){if(!b->mine||b->bye)return;n=MIN(n,b->n>at?b->n-at:0);c->done.push_back([^(id<MTLCommandBuffer>){memcpy((char*)b->mine+at,(char*)b.contents+at,n);} copy]);}
// 搬的是刚算出来的：先等它做完；搬到的那份也算刚写的
static void ferry(VCmd *c,VRes *a,VRes *b){if(surveys()&&a)whose(c->seg,a,"搬","搬");if(!(drains()&64))return;if(a&&a->hot)soak(c,{a->hot});b->hot=c->seg;b->who="搬";}
@implementation VBlit
-(void)moved{if(cb->tight)did(cb,BY_COPY);else full(cb);}      // 收紧时：搬完只记一笔，下一样要用的时候才等
static VkBufferImageCopy zone(VTexture *t,size_t o,size_t row,size_t img,size_t slice,size_t level,MTLOrigin g,MTLSize z){const Fmt f=fmt(t->pf);return {o,uint32_t(row/f.bytes*f.block),uint32_t(row?(img?img/row:z.height)*f.block:0),{side(t->pf),uint32_t(t->baseLevel+level),uint32_t(t->baseLayer+slice),1},{int(g.x),int(g.y),int(g.z)},{uint32_t(z.width),uint32_t(z.height),uint32_t(z.depth)}};}
-(void)copyFromBuffer:(id<MTLBuffer>)a sourceOffset:(NSUInteger)o toBuffer:(id<MTLBuffer>)b destinationOffset:(NSUInteger)q size:(NSUInteger)n{if(!a||!b){static std::atomic<int> k;if(k++<8)fprintf(stderr,"[空拷] %s 是空的，偏 %zu 长 %zu，跳过\n",a?"去处":"来源",size_t(a?q:o),size_t(n));return;}hold(cb,(VBuffer*)a);hold(cb,(VBuffer*)b);if(!n)return;ferry(cb,(VBuffer*)a,(VBuffer*)b);VkBufferCopy r{o,q,n};await(cb,TO_COPY);wrote_((VBuffer*)b,BY_COPY);CmdCopyBuffer_(cb->c,((VBuffer*)a)->r.b,((VBuffer*)b)->r.b,1,&r);[self moved];homeward(cb,(VBuffer*)b,q,n);}
-(void)copyFromBuffer:(id<MTLBuffer>)a sourceOffset:(NSUInteger)o sourceBytesPerRow:(NSUInteger)r sourceBytesPerImage:(NSUInteger)i sourceSize:(MTLSize)z toTexture:(id<MTLTexture>)t destinationSlice:(NSUInteger)s destinationLevel:(NSUInteger)l destinationOrigin:(MTLOrigin)g{VTexture *x=(VTexture*)t;hold(cb,(VBuffer*)a);hold(cb,x);ferry(cb,(VBuffer*)a,base(x));auto c=zone(x,o,r,i,s,l,g,z);await(cb,TO_COPY);wrote_(base(x),BY_COPY);CmdCopyBufferToImage_(cb->c,((VBuffer*)a)->r.b,x->im,VK_IMAGE_LAYOUT_GENERAL,1,&c);[self moved];}
-(void)copyFromTexture:(id<MTLTexture>)t sourceSlice:(NSUInteger)s sourceLevel:(NSUInteger)l sourceOrigin:(MTLOrigin)g sourceSize:(MTLSize)z toBuffer:(id<MTLBuffer>)b destinationOffset:(NSUInteger)o destinationBytesPerRow:(NSUInteger)r destinationBytesPerImage:(NSUInteger)i{VTexture *x=(VTexture*)t;hold(cb,(VBuffer*)b);hold(cb,x);ferry(cb,base(x),(VBuffer*)b);auto c=zone(x,o,r,i,s,l,g,z);await(cb,TO_COPY);wrote_((VBuffer*)b,BY_COPY);CmdCopyImageToBuffer_(cb->c,x->im,VK_IMAGE_LAYOUT_GENERAL,((VBuffer*)b)->r.b,1,&c);[self moved];homeward(cb,(VBuffer*)b,o,(i?i:r*z.height)*z.depth);}
-(void)copyFromTexture:(id<MTLTexture>)t sourceSlice:(NSUInteger)s sourceLevel:(NSUInteger)l sourceOrigin:(MTLOrigin)g sourceSize:(MTLSize)z toTexture:(id<MTLTexture>)u destinationSlice:(NSUInteger)ds destinationLevel:(NSUInteger)dl destinationOrigin:(MTLOrigin)dg{VTexture *a=(VTexture*)t,*b=(VTexture*)u;hold(cb,a);hold(cb,b);ferry(cb,base(a),base(b));VkImageCopy c{{side(a->pf),uint32_t(a->baseLevel+l),uint32_t(a->baseLayer+s),1},{int(g.x),int(g.y),int(g.z)},{side(b->pf),uint32_t(b->baseLevel+dl),uint32_t(b->baseLayer+ds),1},{int(dg.x),int(dg.y),int(dg.z)},{uint32_t(z.width),uint32_t(z.height),uint32_t(z.depth)}};await(cb,TO_COPY);wrote_(base(b),BY_COPY);CmdCopyImage_(cb->c,a->im,VK_IMAGE_LAYOUT_GENERAL,b->im,VK_IMAGE_LAYOUT_GENERAL,1,&c);[self moved];}
-(void)copyFromTexture:(id<MTLTexture>)t sourceSlice:(NSUInteger)s sourceLevel:(NSUInteger)l toTexture:(id<MTLTexture>)u destinationSlice:(NSUInteger)ds destinationLevel:(NSUInteger)dl sliceCount:(NSUInteger)n levelCount:(NSUInteger)m{for(NSUInteger i=0;i<n;i++)for(NSUInteger k=0;k<m;k++)[self copyFromTexture:t sourceSlice:s+i sourceLevel:l+k sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(MAX(1u,((VTexture*)t)->w>>(l+k)),MAX(1u,((VTexture*)t)->h>>(l+k)),1) toTexture:u destinationSlice:ds+i destinationLevel:dl+k destinationOrigin:MTLOriginMake(0,0,0)];}
-(void)generateMipmapsForTexture:(id<MTLTexture>)t{VTexture *x=(VTexture*)t;hold(cb,x);ferry(cb,base(x),base(x));int w=x->w,h=x->h,d=x->d;for(uint32_t l=1;l<x->mips;l++){const int W=MAX(1,w>>1),H=MAX(1,h>>1),E=MAX(1,d>>1);VkImageBlit b{{side(x->pf),x->baseLevel+l-1,x->baseLayer,x->layers},{{0,0,0},{w,h,d}},{side(x->pf),x->baseLevel+l,x->baseLayer,x->layers},{{0,0,0},{W,H,E}}};await(cb,TO_COPY);wrote_(base(x),BY_COPY);CmdBlitImage_(cb->c,x->im,VK_IMAGE_LAYOUT_GENERAL,x->im,VK_IMAGE_LAYOUT_GENERAL,1,&b,VK_FILTER_LINEAR);[self moved];w=W;h=H;d=E;}}
-(void)copyFromTexture:(id<MTLTexture>)a toTexture:(id<MTLTexture>)b{[self copyFromTexture:a sourceSlice:0 sourceLevel:0 toTexture:b destinationSlice:0 destinationLevel:0 sliceCount:MIN(a.arrayLength,b.arrayLength) levelCount:MIN(a.mipmapLevelCount,b.mipmapLevelCount)];}
-(void)fillBuffer:(id<MTLBuffer>)b range:(NSRange)r value:(uint8_t)v{hold(cb,(VBuffer*)b);if(r.location&3||r.length&3)no("填缓冲没按四字节对齐");await(cb,TO_COPY);wrote_((VBuffer*)b,BY_COPY);CmdFillBuffer_(cb->c,((VBuffer*)b)->r.b,r.location,r.length,v*0x01010101u);[self moved];}
-(void)endEncoding{mark(cb,"(搬)");cb->enc=nil;}
@end
// ---------- 命令缓冲、队列、完工 ----------
static std::deque<VCmd*> flying;static std::mutex flyGate;static std::condition_variable flyBell,overBell;static std::map<string,std::pair<double,int>> costs;static int frames;extern "C" void probe_from(int n){wait(sent);std::this_thread::sleep_for(std::chrono::milliseconds(30));Hold l(gate);costs.clear();frames=n;}      // 从这里起才算账，往后有 n 帧
static bool ownLive(){std::unique_lock<std::mutex> l(flyGate,std::try_to_lock);if(!l)return ownDisk==4;for(auto c:flying)if(c->wears)return true;return false;}      // 路上还有画着捏的船的活
size_t flying_(){std::lock_guard<std::mutex> l(flyGate);return flying.size();}
static void wait(uint64_t v){VkSemaphoreWaitInfo w{VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,0,0,1,&line,&v};VkResult r=VK_TIMEOUT;while(r==VK_TIMEOUT&&!gone)r=WaitSemaphores_(dev,&w,1000000000ull);if(!gone)OK(r);}
// 真还：交活的门关着、交出去的都做完了才动手。平时显卡两格之间总有空当；攒过 DEAD_MOST 还没等到，就关上门等它一回
static double stage_clock(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
static void sweep(bool all=false){if(!deadBytes||(!all&&deadBytes<hoard))return;const bool must=all||deadBytes>DEAD_MOST+hoard;Hold s(submitGate);uint64_t at=0;GetSemaphoreCounterValue_(dev,line,&at);if(at<sent){if(!must)return;wait(sent);}
 const double t=stage_clock();for(;;){Dead x;{Hold l(deadGate);if(dead.empty())return;x=dead.back();dead.pop_back();}deadBytes-=x.m.n;if(x.im)DestroyImage_(dev,x.im,0);if(x.b)DestroyBuffer_(dev,x.b,0);give(x.m);if(!must&&stage_clock()-t>.001)return;}}      // 一回最多一毫秒，别把下一格挡在门外
static void purge(){if(!booted)return;wait(sent);{Hold l(slotGate);for(auto &x:spares){held+=x.m.n;scrap(x);}spares.clear();spareBytes=0;}sweep(true);}
// 显存紧：画质降一档接着玩，设置里照样改得回来。降完给它几秒，旧的那套还掉了再看
extern "C" void kit_strained(void){
#if defined(PORT_GAME)&&!SYS_PHONE
 static std::atomic<double> last{-1e9};const double t=stage_clock();if(!booted||t-last<10)return;last=t;dispatch_async(dispatch_get_main_queue(),^{const int k=display_here()?display_fine():0;const bool more=k==1||k==2;/* 老电脑是 3，已经最省 */if(more)display_fine_set(k-1);fprintf(stderr,more?"[显存] 不够用，画质降一档\n":"[显存] 不够用，画质已经是最低一档\n");});
#endif
}
std::atomic<double> gpu_busy{0};
// 手机跑不满 60 帧时自己量，写进日志：玩家发来的日志就看得出钱花在哪。先记九十张，每道、每个计算程序各多少；
// 再一样一样各比六十张：贵的先铺一遍深度、多插四十道栅栏、栅栏换成另一种（平常收紧的换回全等，平常全等的收紧）、主画面里某一类东西多画一遍（都是写深度的实心东西，再画一遍画面不变），多出来的就是它的价钱。
// 比这一段约十来秒，画面会更慢，所以一个版本只在看得见岸的海上做一回（gauge-…）；光记不比的，一回开机最多四段，隔着一分钟。GAUGE=毫秒 在电脑上也量，过了这么多才量
static void gauge(){
 static const double least=getenv("GAUGE")?atof(getenv("GAUGE")):15;static const bool on=(SYS_PHONE||getenv("GAUGE"))&&!getenv("GPU_COST");if(!on||(!clocked&&!getenv("GAUGE")))return;static std::mutex g;std::unique_lock<std::mutex> l(g,std::try_to_lock);if(!l)return;
 static const string done=cacheAt.substr(0,cacheAt.rfind("pipes-"))+"gauge-"+(getenv("APP_VERSION")?getenv("APP_VERSION"):"0");static bool full=access(done.c_str(),F_OK)!=0;
 static const char *const K[]={"","铺深度","栅栏","换一种栅栏","shipV/","worldV/","homeV/","nearCraftV/","coasterV/","waterV/","woodsV/","shingleV/"};enum{KN=sizeof K/sizeof *K};      // 头一个是平常，做底
 static int step=0,n=0,round=0,k=0;static double busy=0,rest=-1e9,base=0;static string said;n++;const double now=stage_clock();
 auto turn=[&](int s){step=s;n=0;busy=gpu_busy;};auto per=[&](int c){return (gpu_busy-busy)*1e3/c;};auto pick=[&](int c){k=c;laying=c==1;extraWalls=c==2?40:0;static const bool usual=tightWalls;tightWalls=c==3&&!old8?!usual:usual;again_=c>3?K[c]:nullptr;};
 if(step==0){if(n<60)return;const double ms=per(60);if(ms<least||now-rest<60||round>=4){turn(0);return;}{Hold q(gate);costs.clear();}profile=true;turn(1);}
 else if(step==1){if(n==90)profile=false;if(n<100)return;bool ashore=getenv("GAUGE")!=0,wet=ashore;static int dry=0;{Hold q(gate);vector<std::pair<double,string>> o;double all=0;for(auto &e:costs)all+=e.second.first,ashore|=e.first.find("worldV")!=e.first.npos,wet|=e.first.find("waterF")!=e.first.npos,o.push_back({e.second.first/90,e.first});std::sort(o.rbegin(),o.rend());fprintf(stderr,"[耗时] 第 %d 段，每格 %.1f 毫秒，分在 %zu 样，栅栏 %d 道\n",round+1,all/90,o.size(),int(wallsN.exchange(0)/90));
  for(size_t i=0;i<o.size()&&i<24&&o[i].first>.1;i++)fprintf(stderr,"[耗时] %6.2f %.90s\n",o[i].first,o[i].second.c_str());costs.clear();}heaps("量完");if(full&&ashore){said="[比]";pick(0);turn(2);}else if(!wet&&dry<3){dry++;rest=now-50;turn(0);}      // 还没见着海（准备页、标题在载入）：不占一段，十秒后再量
  else{round++;rest=now;turn(0);}}
 else{if(n==8)busy=gpu_busy;if(n<58)return;const double ms=per(50);if(k&&ms<base*.5){fprintf(stderr,"%s｜海停了（翻开了页面？），这回不算，过阵子再量\n",said.c_str());pick(0);round++;rest=now;turn(0);return;}char b[80];if(!k)base=ms,snprintf(b,80," 平常 %.1f",ms);else snprintf(b,80,"｜%s %+.1f",K[k],ms-base);said+=b;if(k+1<KN){pick(k+1);turn(2);return;}
  pick(0);fprintf(stderr,"%s（毫秒）\n",said.c_str());full=false;if(FILE *f=fopen(done.c_str(),"w"))fclose(f);round++;rest=now;turn(0);}
}
// 高通的驱动里有条规矩（kgsl 的 adreno_hwsched.c，context_is_throttled）：显卡停一回就拉起来接着干，可从头一回算起两秒里停满四回，就把这个程序的显卡作废，再也交不了活。
// 内测收来的日志个个对得上：判丢的都是两秒内连停四回；同一台 iQOO 13，3968 上停了 15 回、两秒内最多三回，没事。停的根子没找到，先不让它凑满：停过的加上还在路上的，两秒里最多三份，多的等这两秒过去再交。
// 画面最多定住两秒，换一条命。别家显卡的规矩不知道，停了也一样隔开；没停过的，除了 Adreno 830，一步都不等。收来的日志里别家 52 份没有一份误报过停。NO_GAP=1 走查：不拉开，GAP_LOG=1 报没停时等了多久
static double faultAt=-9;static int faultN=0,faultAll=0,leaving=0;static std::deque<double> faultLog;static thread_local bool collector=false;static const double GAP=2.1;
static bool spaced(){static const bool on=SYS_PHONE&&!getenv("NO_GAP");return on;}
static void space(){if(!spaced()||collector||gone)return;const double t0=CACurrentMediaTime();std::unique_lock<std::mutex> l(flyGate);
 while(!gone){const double left=faultAt+GAP-CACurrentMediaTime();const int n=left>0?faultN:0,out=int(flying.size())+leaving;if(n+out<3||(!n&&!elite)||CACurrentMediaTime()-t0>3)break;overBell.wait_for(l,std::chrono::duration<double>(n>=3?left:.05));}
 if(static const bool tell=getenv("GAP_LOG")!=0;tell&&!faultAll){static double all=0;static int n=0,held=0;const double t=CACurrentMediaTime()-t0;all+=t;held+=t>.0005;if(++n%500==0)fprintf(stderr,"[隔开] 没停过，交了 %d 份，等过 %d 份，一共 %.0f 毫秒\n",n,held,all*1e3);}
 leaving++;l.unlock();if(const double t=CACurrentMediaTime()-t0;t>.3){static std::atomic<int> k;if(k++<12)fprintf(stderr,"[让步] 刚停过，隔了 %.1f 秒再交\n",t);}}
static void stalled(){if(!SYS_PHONE||gone)return;/* 掉了线、框已经弹出来：后头空转的不再一份一份记（小米 25053RT47C 一趟记了三千多行） */const double t=CACurrentMediaTime();bool endless=false;{Hold l(flyGate);if(t-faultAt>GAP)faultAt=t,faultN=1;else faultN++;faultAll++;faultLog.push_back(t);while(faultLog.size()&&t-faultLog.front()>20)faultLog.pop_front();endless=faultLog.size()>=12;}
 fprintf(stderr,"[让步] 停了，一共 %d 回，这两秒里第 %d 回\n",faultAll,faultN);if(endless)perish("二十秒里停了十二回");}
// 等一份活做完。显卡有时卡着不动、也不说丢了（骁龙 8 至尊版，某位玩家）：三秒没动静就把死在哪一步写进日志、留个记号，接着等，不替玩家关游戏。HANG=第几份 走查：装作它做不完
static void overdue(uint64_t v){static const uint64_t fake=getenv("HANG")?strtoull(getenv("HANG"),0,10):0;VkSemaphoreWaitInfo w{VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,0,0,1,&line,&v};for(int s=1;;s++){if(gone)return;VkResult r=WaitSemaphores_(dev,&w,1000000000ull);if(gone)return;if(fake&&v==fake&&s<6)std::this_thread::sleep_for(std::chrono::seconds(1)),r=VK_TIMEOUT;if(r!=VK_TIMEOUT){OK(r);if(s>3)fprintf(stderr,"[显卡] 卡了 %d 秒，又动了\n",s-1);return;}
  if(s==3){fprintf(stderr,"[显卡] 三秒没做完一份活，在路上 %zu 份\n",flying_());crumbs();}
#if SYS_PHONE
  if(s==10&&!stage_away())perish("十秒没动静");
#endif
 }}      // 退到后台时系统会把显卡停下，不算
static void watchman(){collector=true;for(;;){@autoreleasepool{VCmd *c;{std::unique_lock<std::mutex> l(flyGate);flyBell.wait(l,[]{return !flying.empty();});c=flying.front();}overdue(c->value);
 if(c->cut>=0){static double from=-9;static int k=0;std::this_thread::sleep_for(std::chrono::milliseconds(270));const double t=CACurrentMediaTime();if(t-from>2)from=t,k=1;else k++;halted(c);stalled();if(k>3)perish("装作停了：两秒里第四回");}      // 照驱动那条规矩装
 static double last=0;if(!c->t->q){c->t1=CACurrentMediaTime();c->t0=MAX(c->t0,last);last=c->t1;}else{uint64_t q[QN]={};const int n=c->nq;const VkResult got=GetQueryPoolResults_(dev,c->t->q,0,n,n*8,q,8,VK_QUERY_RESULT_64_BIT);if(got<0)OK(got);const double ns=props.properties.limits.timestampPeriod;if(got==VK_NOT_READY){if(c->wears&&!SYS_PHONE)ownFell(),c->wears=false;/* 手机上等 halted 认出停在哪一道，掉线那会儿再记 */static std::atomic<int> k;if(const int i=++k;!(i&(i-1)))fprintf(stderr,"[显卡] 第 %d 批活做完了却没有计时，显卡多半半路停过一下\n",i);halted(c);stalled();c->t1=CACurrentMediaTime();c->t0=MAX(last,c->t1-.02);last=c->t1;}else{c->t0=q[0]*ns*1e-9;c->t1=q[1]*ns*1e-9;}      /* 不许等：活半路被显卡丢掉，这两个数永远不会写出来，收尾的线程就死在这儿，后头全堆着，堆到一千多批停机（2026-12-26 内测 某位玩家） */if(n>2&&int(c->marks.size())==n-2&&got>=0&&got!=VK_NOT_READY){Hold l(gate);double was=q[0]*ns;for(int i=2;i<n;i++){const double now=q[i]*ns;static const double peak=getenv("GPU_PEAK")?atof(getenv("GPU_PEAK")):0;if(peak>0&&(now-was)*1e-6>peak)fprintf(stderr,"[重] 第 %d 张，%.1f 毫秒 %s\n",frames,(now-was)*1e-6,c->marks[i-2].c_str());/* GPU_COST=2 GPU_PEAK=几毫秒：哪一道单独超过这么久，当场报。平均数看不出只做一回的活 */auto &e=costs[c->marks[i-2]];e.first+=(now-was)*1e-6;e.second++;was=now;}}}
 {static double end=0;if(c->t1+1<end)end=0;const double a=MAX(c->t0,end);if(c->t1>a){gpu_busy=gpu_busy+(c->t1-a);end=c->t1;}}      // 显卡一共忙了几秒，叠着的只算一遍：遥控 stat 拿它除以张数
 // 哪份活占显卡太久，写明是什么：手机上过一秒就记，前二十回。BIG=毫秒 走查，连步骤一起记
 if(static const double big=getenv("BIG")?atof(getenv("BIG"))/1e3:SYS_PHONE?1:1e9;c->t1-c->t0>big){static std::atomic<int> k;if(k++<(getenv("BIG")?4000:20)){string o;int same=1;for(size_t i=0;i<c->steps.size()&&o.size()<(getenv("BIG")?20000:600);i++){if(i+1<c->steps.size()&&c->steps[i+1]==c->steps[i]){same++;continue;}o+=" "+c->steps[i]+(same>1?"x"+std::to_string(same):"");same=1;}fprintf(stderr,"[大活] %.3f 第 %llu 份做了 %.0f 毫秒，%zu 道，传图 %zu 笔 %zu 万点，清 %zu 张图 %zu 块缓冲｜%s\n",CACurrentMediaTime(),(unsigned long long)c->value,(c->t1-c->t0)*1e3,c->steps.size(),c->cargo[0],c->cargo[1]/10000,c->cargo[2],c->cargo[3],o.c_str());}}
 if(!gone){if(c->wears)ownDone();else ownLeft();}c->t0-=c->spent;{Hold l(c->g);c->state=MTLCommandBufferStatusCompleted;}for(auto &h:c->done)h(c);{Hold l(poolGate);for(auto k:c->ch)chunks.push_back(k);tapes.push_back(c->t);}c->ch.clear();c->keep.clear();c->done.clear();for(auto &b:c->trash)drop(b);c->trash.clear();if(!c->used.empty()){Hold l(gate);for(auto b:c->used)if(b->n==BAY&&idle.size()<BAYS)idle.push_back(b);else drop(b->b),delete b;c->used.clear();}{Hold l(flyGate);flying.pop_front();}overBell.notify_all();{Hold l(c->g);c->over=true;}c->bell.notify_all();}sweep();}}
// ---------- 上屏 ----------
// SURF_BAD=次数[,显卡名][,真窗]：装作问屏幕能力时出错 -13，走查用。写了显卡名就只那一块出错；写了“真窗”，开机拿小窗口试的那几回不出错
static VkResult surfCaps(VkPhysicalDevice g,VkSurfaceKHR s,VkSurfaceCapabilitiesKHR *k,bool trial){static std::atomic<int> left{getenv("SURF_BAD")?atoi(getenv("SURF_BAD")):0};
 if(left>0){const string e=getenv("SURF_BAD");string who;for(size_t a=e.find(',');a!=e.npos;){const size_t b=e.find(',',a+1);const string w=e.substr(a+1,b==e.npos?b:b-a-1);if(w=="真窗"){if(trial)goto real;}else who=w;a=b;}VkPhysicalDeviceProperties2 p{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};GetPhysicalDeviceProperties2_(g,&p);if(who.empty()||strstr(p.properties.deviceName,who.c_str())){left--;return VK_ERROR_UNKNOWN;}}
 real:static auto f=(PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR)proc(inst,"vkGetPhysicalDeviceSurfaceCapabilitiesKHR");return f?f(g,s,k):VK_ERROR_EXTENSION_NOT_PRESENT;}
void (*stage_lost)(const char *card,bool other);             // 画面怎么也送不到窗口上：外壳换一块显卡重开，或者跟玩家说一声。只在一张都没画出来过的时候叫
// 交换链的图就当一张普通贴图给游戏画；画它的那批活开头从“不管原来有什么”换成通用，末尾换成可上屏。一律等垂直同步
#define SFN(X) X(GetPhysicalDeviceSurfaceSupportKHR)X(CreateSwapchainKHR)X(DestroySwapchainKHR)X(GetSwapchainImagesKHR)X(AcquireNextImageKHR)X(QueuePresentKHR)X(DestroySemaphore)X(QueueWaitIdle)X(CreateFence)X(DestroyFence)X(ResetFences)X(WaitForFences)
#define D(n) static PFN_vk##n n##_;
SFN(D)
#undef D
static PFN_vkWaitForPresentKHR WaitForPresentKHR_;
double stage_hold=0,stage_ready=0;
static struct{VkSurfaceKHR s;VkSwapchainKHR c;uint32_t w,h;bool stale=true;int shown=0;std::atomic<bool> seen{false};vector<VTexture*> im;vector<VkSemaphore> done,got;vector<VkFence> back;int starved=0;vector<uint64_t> gotAt;unsigned turn;uint64_t id;void *win;bool lost=true;int bad=0;double next=0;}*glass;static bool everShown;      // got 拿图、done 画完；gotAt：哪批活用过这盏灯，等它做完才能再用；back：画布真让出来了没有，见 given
static VkImageMemoryBarrier2 turn(VkImage im,VkImageLayout a,VkImageLayout b){return {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,0,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,VK_ACCESS_2_MEMORY_WRITE_BIT,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,VK_ACCESS_2_MEMORY_READ_BIT|VK_ACCESS_2_MEMORY_WRITE_BIT,a,b,VK_QUEUE_FAMILY_IGNORED,VK_QUEUE_FAMILY_IGNORED,im,{VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};}
// 录：上屏的那张缩到 720 高，抄进内存，做完了写盘。四份轮着用，盘跟不上就丢一张
static struct{FILE *f;int every,n,w,lost,kept;struct Slot{VTexture *t;RawBuf b;std::atomic<bool> busy{false};}s[4];}reel;
extern "C" void stage_reel(const char *path,int every){reel.f=fopen(path,"wb");reel.every=every;}
static void film(VCmd *x){if(!reel.f||reel.n++%reel.every)return;VTexture *a=x->show->t;if(!reel.w){reel.w=(int(a->w*720./a->h)+1)&~1;fprintf(stderr,"[录] %dx720，每 %d 张存一张\n",reel.w,reel.every);
  for(auto &s:reel.s){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:reel.w height:720 mipmapped:NO];s.t=(VTexture*)[(id<MTLDevice>)theDev newTextureWithDescriptor:d];s.b=rawBuf(size_t(reel.w)*720*4,HV|HC,0);}reel.n=0;return;}
 for(auto &s:reel.s)if(!s.busy.exchange(true)){VkImageBlit b{{VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},{{0,0,0},{int(a->w),int(a->h),1}},{VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},{{0,0,0},{reel.w,720,1}}};CmdBlitImage_(x->c,a->im,VK_IMAGE_LAYOUT_GENERAL,s.t->im,VK_IMAGE_LAYOUT_GENERAL,1,&b,VK_FILTER_LINEAR);wall(x->c);
   VkBufferImageCopy z{0,0,0,{VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},{0,0,0},{uint32_t(reel.w),720,1}};CmdCopyImageToBuffer_(x->c,s.t->im,VK_IMAGE_LAYOUT_GENERAL,s.b.b,1,&z);wall(x->c);auto *q=&s;static dispatch_queue_t desk=dispatch_queue_create("reel",0);x->done.push_back([^(id<MTLCommandBuffer> c){dispatch_async(desk,^{      // 转成 NV12（BT.709、窄范围）再写，小一多半
    const int w=reel.w,h=720;static vector<uint8_t> o;o.resize(size_t(w)*h*3/2);auto s=(const uint8_t*)q->b.m.p;for(int y=0;y<h;y++)for(int i=0;i<w;i++){auto c=s+(size_t(y)*w+i)*4;o[size_t(y)*w+i]=uint8_t((47*c[2]+157*c[1]+16*c[0]+4224)>>8);if(!(y&1)&&!(i&1)){auto e=c+4,f=c+w*4,g=f+4;const int r=(c[2]+e[2]+f[2]+g[2])>>2,v=(c[1]+e[1]+f[1]+g[1])>>2,b=(c[0]+e[0]+f[0]+g[0])>>2;auto z=&o[size_t(w)*h+size_t(y/2)*w+i];z[0]=uint8_t((-26*r-87*v+112*b+32896)>>8);z[1]=uint8_t((112*r-102*v-10*b+32896)>>8);}}
    fwrite(o.data(),1,o.size(),reel.f);reel.kept++;q->busy=false;});} copy]);return;}
 reel.lost++;fprintf(stderr,"[录] 丢了一张，共 %d\n",reel.lost);
}
// ---------- 自己看一眼 ----------
// 有声音、窗口也在、里头一直黑（2026-12-27 内测 某位玩家，Iris Xe）。日志分不清是没画、画出来就是黑的，还是画好了屏上没显示。头九十秒每秒量一回：画出来的有多亮，屏上实际有多亮
// 画的亮、屏上黑，连着四秒：stage_dark(false)；画出来的就是黑的，连着二十五秒（开场从暗处亮起来要十来秒）：stage_dark(true)
void (*stage_dark)(bool drawn,bool other);std::atomic<int> stage_count;
static bool soft;                                             // 不经显卡上屏，自己贴
#if !SYS_PHONE
static struct{VTexture *t;RawBuf b;std::atomic<bool> busy{false};double from=0,next=0;int n=0,blind=0,black=0;string last;bool told=false;}eye;
static void judged(int a,int top,int n,double at){
 int s=-1,stop=0;static const bool fake=getenv("SCREEN_BLACK")!=0;const char *why=sys_seen(glass->win,&s,&stop);if(fake&&!soft)why=nullptr,s=stop=0;      // SCREEN_BLACK=1：装作屏上是黑的；FRAME_BLACK=1：装作画出来的是黑的。走查用
 const bool lit=a>=20||top>=70,night=a<=3&&top<=12,dark=!why&&s<=3&&stop<=12;eye.blind=lit&&dark?eye.blind+1:why?eye.blind:0;eye.black=night?eye.black+1:0;
 const string is=night?"画出来就是黑的":why?why:lit&&dark?"画的亮，屏上是黑的":"看得见";if(static const bool all=getenv("GLANCE_ALL")!=0;all||is!=eye.last||n==1||n==3||n==10||n==30||n==60)fprintf(stderr,"[自看] 第 %.0f 秒，交了 %d 张：画的亮度 %d（最亮 %d），屏上 %d（最亮 %d），%s%s\n",at,stage_count.load(),a,top,s,stop,is.c_str(),soft?"，自己贴的":"");eye.last=is;
 if(eye.told||!stage_dark)return;if(eye.blind>=4&&!soft){eye.told=true;stage_dark(false,cardsN>1);}else if(eye.black>=25){eye.told=true;stage_dark(true,cardsN>1);}}
static void glance(VCmd *x){
 static const bool off=getenv("NO_GLANCE")!=0;const double now=stage_clock();if(off)return;if(!eye.from)eye.from=now;if(now-eye.from>90||now<eye.next||eye.busy.exchange(true))return;eye.next=now+1;
 if(!eye.t){eye.t=(VTexture*)[(id<MTLDevice>)theDev newTextureWithDescriptor:[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:32 height:18 mipmapped:NO]];eye.b=rawBuf(32*18*4,HV|HC,0);}
 VTexture *a=x->show->t;VkImageBlit z{{VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},{{0,0,0},{int(a->w),int(a->h),1}},{VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},{{0,0,0},{32,18,1}}};CmdBlitImage_(x->c,a->im,VK_IMAGE_LAYOUT_GENERAL,eye.t->im,VK_IMAGE_LAYOUT_GENERAL,1,&z,VK_FILTER_LINEAR);wall(x->c);VkBufferImageCopy c{0,0,0,{VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},{0,0,0},{32,18,1}};CmdCopyImageToBuffer_(x->c,eye.t->im,VK_IMAGE_LAYOUT_GENERAL,eye.b.b,1,&c);wall(x->c);
 const int n=++eye.n;const double at=now-eye.from;x->done.push_back([^(id<MTLCommandBuffer>){auto p=(const uint8_t*)eye.b.m.p;int sum=0,top=0;for(int i=0;i<32*18;i++,p+=4){const int l=(p[0]*29+p[1]*150+p[2]*77)>>8;sum+=l;top=MAX(top,l);}int a=sum/(32*18);static const bool fake=getenv("FRAME_BLACK")!=0;if(fake)a=top=0;
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW,200*NSEC_PER_MSEC),dispatch_get_global_queue(0,0),^{judged(a,top,n,at);eye.busy=false;});} copy]);}      // 交上去还要排两三张才露面，晚一点再看屏
static void burden(VCmd *x,int n){VTexture *a=x->show->t;static VTexture *q;if(!q||q->w!=a->w||q->h!=a->h)q=(VTexture*)[(id<MTLDevice>)theDev newTextureWithDescriptor:[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm width:a->w height:a->h mipmapped:NO]];
 for(int i=0;i<n;i++){VkImageBlit z{{VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},{{0,0,0},{int(a->w),int(a->h),1}},{VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},{{0,0,0},{int(a->w),int(a->h),1}}};CmdBlitImage_(x->c,a->im,VK_IMAGE_LAYOUT_GENERAL,q->im,VK_IMAGE_LAYOUT_GENERAL,1,&z,VK_FILTER_LINEAR);wall(x->c);}}
// 每交一张叫一次，半秒算一回账：显卡一张要忙十毫秒以上、又误拍，连着一秒，就记一行它这会儿跑在哪一档（省电档里显存只有满速的几十分之一，画什么都慢）。最多记六行
static void pulse(){static double told=0;if(const double t=stage_clock();!told)told=t-270;else if(t-told>300){told=t;fprintf(stderr,"[占用] 显存在用 %zu 兆，收着备用 %zu；%s\n",held.load()>>20,spareBytes>>20,sys_promised().c_str());}      // 五分钟一行：越玩越涨看得出来
 static double from=0,busy=0;static int n=0,slow=0,said=0;const double now=stage_clock();if(!from){from=now;busy=gpu_busy;}n++;if(now-from<.5)return;const double ms=(gpu_busy-busy)*1e3/n,fps=n/(now-from);from=now;busy=gpu_busy;n=0;slow=ms>10&&fps<54?slow+1:0;
 if(slow==2&&said<6){said++;fprintf(stderr,"[显卡] 慢：一张忙 %.1f 毫秒，每秒 %.0f 张。%s\n",ms,fps,sys_gears().c_str());}}
// 自己贴：三张图轮着画，每张配一块内存；画完抄过去，另一条线等它做完，贴到窗口上
static struct{RawBuf b[3];std::atomic<bool> held[3];std::mutex g;std::condition_variable c;std::deque<std::pair<int,uint64_t>> q;}paste;
static void paster(){for(;;){std::pair<int,uint64_t> j;{std::unique_lock<std::mutex> l(paste.g);paste.c.wait(l,[]{return !paste.q.empty();});j=paste.q.front();paste.q.pop_front();}wait(j.second);if(gone)return;sys_paste(glass->win,glass->w,glass->h,paste.b[j.first].m.p);paste.held[j.first]=false;}}
static VDrawable *softly(int w,int h){auto &g=*glass;if(int(g.w)!=w||int(g.h)!=h||g.im.empty()){for(auto &x:paste.held)while(x&&!gone)std::this_thread::sleep_for(std::chrono::milliseconds(1));wait(sent);g.im.clear();for(int i=0;i<3;i++){MTLTextureDescriptor *d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:SYS_GLASS width:w height:h mipmapped:NO];d.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;d.storageMode=MTLStorageModePrivate;g.im.push_back((VTexture*)[(id<MTLDevice>)theDev newTextureWithDescriptor:d]);drop(paste.b[i]);paste.b[i]=rawBuf(size_t(w)*h*4,HV|HC,0);}
  g.gotAt.assign(3,0);g.w=w;g.h=h;g.stale=false;g.shown=0;static bool once;if(!once){once=true;waits=false;std::thread(paster).detach();}fprintf(stderr,"[上屏] 不经显卡上屏，自己贴 %dx%d\n",w,h);}
 const int k=g.turn++%3;for(const double t=stage_clock();paste.held[k];){if(gone||stage_clock()-t>1)return nil;std::this_thread::sleep_for(std::chrono::microseconds(300));}wait(g.gotAt[k]);VDrawable *d=[VDrawable new];d->k=d->i=k;d->t=g.im[k];return d;}
#endif
static void leave(VCmd *x){film(x);
#if !SYS_PHONE
 if(static const int heavy=getenv("HEAVY")?atoi(getenv("HEAVY")):0;heavy)burden(x,heavy);glance(x);if(soft){VkBufferImageCopy z{0,0,0,{VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},{0,0,0},{glass->w,glass->h,1}};CmdCopyImageToBuffer_(x->c,x->show->t->im,VK_IMAGE_LAYOUT_GENERAL,paste.b[x->show->k].b,1,&z);wall(x->c);return;}
#endif
 auto b=turn(x->show->t->im,VK_IMAGE_LAYOUT_GENERAL,VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO,0,0,0,0,0,0,1,&b};CmdPipelineBarrier2_(x->c,&d);}
static void hang(VDrawable *d,VkSubmitInfo2 &q,VkSemaphoreSubmitInfo &in,VkSemaphoreSubmitInfo *out){if(soft)return;in={VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,0,glass->got[d->k],0,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT};out[1]={VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,0,glass->done[d->i],0,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT};q.waitSemaphoreInfoCount=1;q.pWaitSemaphoreInfos=&in;q.signalSemaphoreInfoCount=2;q.pSignalSemaphoreInfos=out;}
// 上屏的哪一步出错都先不停机（2026-12-27 内测：RX 9070 加自带核显，问屏幕能力就回 -13，几秒退掉）：隔八分之一秒再试，八回不成重建一次窗口表面。
// 一张都没画出来过、三秒多还不成，才去换显卡或跟玩家说；玩到一半出的错（显示器拔了、远程桌面、驱动重装）只一直重试，绝不重开丢了进度
static id<CAMetalDrawable> stumble(const char *what,VkResult r){auto &g=*glass;if(r==VK_ERROR_DEVICE_LOST)OK(r);const int n=++g.bad;if(!(n&(n-1)))fprintf(stderr,"[上屏] %s出错 %d，第 %d 回\n",what,r,n);g.stale=true;if(r==VK_ERROR_SURFACE_LOST_KHR||n%8==0)g.lost=true;g.next=stage_clock()+(n<32?.12:.5);
 if(n==28&&!everShown&&!SYS_PHONE){if(!stage_lost)no("画面送不到窗口上（%s %d）",what,r);g.next=1e18;stage_lost(props.properties.deviceName,cardsN>1);}return nil;}
// 停过的手机，每交一张叫一次。下面那个 pulse 手机上不走，别往那里头加
static void after_fall(){{static double was=stage_clock();const double t=stage_clock();titleWell(t-was);was=t;}
 if(SYS_PHONE&&way>0){static const double each=getenv("FALL_EACH")?atof(getenv("FALL_EACH")):60;static double at=stage_clock(),was=gpu_busy;static int k=0;k++;if(const double t=stage_clock();t-at>each){fprintf(stderr,"[停过] 第 %d 档，下标夹着%s，近 %.0f 秒 %d 张，显卡一张忙 %.1f 毫秒\n",way,caged?"":"没开",t-at,k,(gpu_busy-was)*1e3/k);at=t;was=gpu_busy;k=0;}}      // 停过的手机才记：夹住要多花多少，靠这一行知道
}
static void hoist(VDrawable *d,uint64_t value){if(gone)return;auto &g=*glass;g.gotAt[d->k]=value;stage_count++;after_fall();
#if !SYS_PHONE
 pulse();
#endif
 
#if !SYS_PHONE
 if(soft){paste.held[d->k]=true;{Hold l(paste.g);paste.q.push_back({int(d->k),value});}paste.c.notify_one();g.shown++;everShown=true;return;}
#endif
 const uint64_t id=++g.id;VkPresentIdKHR p{VK_STRUCTURE_TYPE_PRESENT_ID_KHR,0,1,&id};VkPresentInfoKHR i{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,waits?&p:nullptr,1,&g.done[d->i],1,&g.c,&d->i};const VkResult r=QueuePresentKHR_(queue,&i);if(r==VK_ERROR_OUT_OF_DATE_KHR||(r==VK_SUBOPTIMAL_KHR&&!SYS_PHONE))g.stale=true;else if(r==VK_ERROR_SURFACE_LOST_KHR||r==VK_ERROR_UNKNOWN){stumble("递上去",r);g.lost=g.stale=true;}else{OK(r);g.shown++;everShown=true;}      /* 手机上没自己转画面，每一张都会回“不是最省”：不许当成要重建，不然一张重建一回。窗口真变了大小另有人报 */}
static bool pane(){                                 // 按窗口现在的大小重开一条交换链
 // 手机的屏天生是竖的，横着玩时系统说“转了 90 度”。那是让你自己先把画面转好；我们没转，就照实说没转，由系统去转。照抄它的话，画面就躺倒压扁（2026-12-26 真机反馈；模拟器的屏当时配成横的，没露）
 auto &g=*glass;VkSurfaceCapabilitiesKHR k;if(const VkResult r=surfCaps(phys,g.s,&k,false);r<0){stumble("问屏幕能力",r);return false;}if(!k.currentExtent.width||!k.currentExtent.height)return false;wait(sent);{Hold s(submitGate);OK(QueueWaitIdle_(queue));}
 uint32_t n=MAX(k.minImageCount,3u);if(k.maxImageCount)n=MIN(n,k.maxImageCount);VkSwapchainCreateInfoKHR c{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,0,0,g.s,n,fmt(SYS_GLASS).f,VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,k.currentExtent,1,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT,VK_SHARING_MODE_EXCLUSIVE,0,0,k.supportedTransforms&VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR?VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR:k.currentTransform,k.supportedCompositeAlpha&VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR?VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR:VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,VK_PRESENT_MODE_FIFO_KHR,VK_TRUE,g.c};
 VkSwapchainKHR old=g.c;g.im.clear();g.c=0;const VkResult made=CreateSwapchainKHR_(dev,&c,0,&g.c);if(old)DestroySwapchainKHR_(dev,old,0);if(made<0){g.c=0;stumble("开交换链",made);return false;}for(auto x:g.done)DestroySemaphore_(dev,x,0);for(auto x:g.got)DestroySemaphore_(dev,x,0);for(auto x:g.back)DestroyFence_(dev,x,0);n=0;OK(GetSwapchainImagesKHR_(dev,g.c,&n,0));vector<VkImage> im(n);OK(GetSwapchainImagesKHR_(dev,g.c,&n,im.data()));g.done.assign(n,0);g.got.assign(n+1,0);g.back.assign(n+1,0);g.gotAt.assign(n+1,0);g.id=0;
 VkSemaphoreCreateInfo sc{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};for(auto *v:{&g.done,&g.got})for(auto &x:*v)OK(CreateSemaphore_(dev,&sc,0,&x));
 if(!SYS_PHONE){VkFenceCreateInfo fc{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};for(auto &x:g.back)OK(CreateFence_(dev,&fc,0,&x));}
 g.w=k.currentExtent.width;g.h=k.currentExtent.height;for(auto x:im){VTexture *t=[VTexture new];t->im=x;t->pf=SYS_GLASS;t->ty=MTLTextureType2D;t->us=MTLTextureUsageRenderTarget;t->mode=MTLStorageModePrivate;t->w=g.w;t->h=g.h;t->d=t->layers=t->mips=t->samples=1;t->parent=blank[0];g.im.push_back(t);}      // 有 parent 的不会去拆图：图是交换链的
 if(g.bad)fprintf(stderr,"[上屏] 第 %d 回以后好了\n",g.bad);g.bad=0;g.next=0;g.stale=false;g.shown=0;g.seen=false;fprintf(stderr,"[上屏] 屏幕转向 %x，叠放 %x\n",k.currentTransform,k.supportedCompositeAlpha);fprintf(stderr,"[上屏] %ux%u，%u 张轮着用，%s\n",g.w,g.h,n,waits?"知道几时上屏":"不知道几时上屏");return true;
}
MTLPixelFormat stage_format(void){return SYS_GLASS;}
// 窗口要没了（手机切到后台）：交换链和表面都还回去，回来再开
extern "C" void stage_unglass(void){if(!glass)return;auto &g=*glass;wait(sent);{Hold s(submitGate);OK(QueueWaitIdle_(queue));}g.im.clear();for(auto x:g.done)DestroySemaphore_(dev,x,0);for(auto x:g.got)DestroySemaphore_(dev,x,0);for(auto x:g.back)DestroyFence_(dev,x,0);if(g.c)DestroySwapchainKHR_(dev,g.c,0);((PFN_vkDestroySurfaceKHR)proc(inst,"vkDestroySurfaceKHR"))(inst,g.s,0);delete glass;glass=nullptr;}
// 窗口表面：头一回造，丢了、一直出错的拆了重造
static VkResult reface(void){auto &g=*glass;static auto gone=(PFN_vkDestroySurfaceKHR)proc(inst,"vkDestroySurfaceKHR");if(g.s){wait(sent);{Hold s(submitGate);OK(QueueWaitIdle_(queue));}g.im.clear();for(auto x:g.done)DestroySemaphore_(dev,x,0);for(auto x:g.got)DestroySemaphore_(dev,x,0);for(auto x:g.back)DestroyFence_(dev,x,0);g.done.clear();g.got.clear();g.back.clear();g.gotAt.clear();if(g.c)DestroySwapchainKHR_(dev,g.c,0);g.c=0;gone(inst,g.s,0);g.s=0;}
 g.stale=true;VkResult r=sys_surface(inst,g.win,&g.s);if(r<0){g.s=0;return r;}VkBool32 yes=0;r=GetPhysicalDeviceSurfaceSupportKHR_(phys,family,g.s,&yes);if(r>=0&&!yes)r=VK_ERROR_NATIVE_WINDOW_IN_USE_KHR;if(r>=0)g.lost=false;return r;}
#if !SYS_PHONE
// 系统说“下一张给你第几张”，可那张画布真让出来没有，是另一个信号。原来交给显卡去等：系统一直不让，后头的活全堵着，窗口就一直黑，也没有退路
// （2026-12-30 疑心核显上开机停住就是这个，没坐实：真的 0.1.5184、0.1.5407 照样摆，各四十二回没停过。留着当一道保险）。现在自己先等，一秒不来就把窗口那一串重建
// 没等来的那两样信号系统还攥着，不能销毁，丢着不要。GLASS_STUCK=第几张[,连着几回] 走查：装作等不来
static bool given(int k){auto &g=*glass;static std::atomic<int> n{0};static int at=0,times=1,all=0;static const bool once=[]{if(const char *e=getenv("GLASS_STUCK")){at=atoi(e);if(const char *c=strchr(e,','))times=atoi(c+1);}return true;}();(void)once;
 const int i=++n;VkResult r=WaitForFences_(dev,1,&g.back[k],1,at&&i>=at&&i<at+times?0:1000000000ull);if(at&&i>=at&&i<at+times){std::this_thread::sleep_for(std::chrono::seconds(1));r=VK_TIMEOUT;}if(r!=VK_TIMEOUT){OK(r);g.starved=0;return true;}
 g.got[k]=0;g.back[k]=0;g.starved++;if(all++<20)fprintf(stderr,"[上屏] 第 %d 张等了一秒，系统没把画布让出来，%s重建，第 %d 回\n",i,g.starved>1?"连窗口表面一起":"交换链",all);g.stale=true;if(g.starved>1)g.lost=true;
 if(g.starved==10&&!everShown){if(!stage_lost)no("系统一直不让出窗口的画布");g.next=1e18;stage_lost(props.properties.deviceName,cardsN>1);}return false;}      // 一张都没画出来过、十秒还不让：和 stumble 一样，换显卡或者跟玩家说；玩到一半的只一直重建，不丢进度
#endif
id<CAMetalDrawable> stage_drawable(void *win,int w,int h){
 if(!glass){glass=new std::remove_pointer_t<decltype(glass)>();glass->win=win;
#define L(n) n##_=(PFN_vk##n)proc(inst,"vk" #n);if(!n##_)no("驱动没有 vk" #n);
  SFN(L)
#undef L
  WaitForPresentKHR_=(PFN_vkWaitForPresentKHR)proc(inst,"vkWaitForPresentKHR");waits&=WaitForPresentKHR_!=0;}
 auto &g=*glass;
#if !SYS_PHONE
 static const bool ours=soft=getenv("SOFT_SCREEN")&&*getenv("SOFT_SCREEN")!='0';if(ours)return gone?nil:softly(w,h);
#endif
 if(gone||stage_clock()<g.next)return nil;if(g.lost)if(const VkResult r=reface();r<0)return stumble("造窗口表面",r);
 for(int go=0;go<3;go++){if((g.stale||int(g.w)!=w||int(g.h)!=h)&&!pane())return nil;const int k=g.turn++%g.got.size();wait(g.gotAt[k]);VDrawable *d=[VDrawable new];d->k=k;if(!SYS_PHONE)OK(ResetFences_(dev,1,&g.back[k]));const VkResult r=AcquireNextImageKHR_(dev,g.c,1000000000ull,g.got[k],SYS_PHONE?VK_NULL_HANDLE:g.back[k],&d->i);if(r==VK_ERROR_OUT_OF_DATE_KHR){g.stale=true;continue;}if(r==VK_TIMEOUT||r==VK_NOT_READY)return nil;if(r<0)return stumble("拿下一张",r);if(r==VK_SUBOPTIMAL_KHR&&!SYS_PHONE)g.stale=true;
#if !SYS_PHONE
  if(!given(k))return nil;
#endif
  d->t=g.im[d->i];return d;}
 return nil;
}
bool stage_fits(int w,int h){return glass&&!glass->stale&&int(glass->w)==w&&int(glass->h)==h&&(waits?glass->seen.load():glass->shown>5);}      // 这么大的画面真显示出来没有（交上去还要排两三张）：切全屏时盖着的那张几时能撤
// 等第几张上了屏。有的驱动说支持、回音却不来（Windows 上有位玩家每帧白等满 200 毫秒，一秒 5 帧）：连着三回没等到，就不信它，按“不知道几时上屏”走
// DEAF=1 装作回音都不来；GAUGE=1 另起一条线，照驱动的回音量真上屏的间隔，五秒报一回（两样能一起用）
// SCAN=60 把这块快屏当成 60 赫兹的：画好的那张要等到下一道六十分之一秒的线才算上屏，一道线只上一张（测试机的屏 300 赫兹，慢屏上一掉半的毛病照不出来）
static std::mutex scanG;static std::condition_variable scanC;static std::map<uint64_t,double> scanAt;static double scanHz(){static const double h=getenv("SCAN")?atof(getenv("SCAN")):0;return h;}
static void metronome(){uint64_t k=0;VkSwapchainKHR of=0;double last=0,from=stage_now();int n=0,late=0,big=0;for(;;){if(gone)return;auto *g=glass;if(!g||g->stale||!g->c||!waits||g->id<2){std::this_thread::sleep_for(std::chrono::milliseconds(20));last=0;continue;}if(of!=g->c||g->id>k+6)of=g->c,k=g->id-1,last=0;const VkResult r=WaitForPresentKHR_(dev,of,k+1,100000000ull);
  if(r==VK_SUCCESS){k++;double t=stage_now();if(const double h=scanHz()){t=ceil(t*h)/h;if(last&&t<last+.5/h)t=last+1/h;{std::lock_guard<std::mutex> l(scanG);scanAt[k]=t;while(scanAt.size()>32)scanAt.erase(scanAt.begin());}scanC.notify_all();}if(last){n++;late+=t-last>1.5/60;big+=t-last>3.5/60;}last=t;}else if(r!=VK_TIMEOUT)last=0;
  const double t=stage_now();if(t-from>=5){fprintf(stderr,"[量拍] 每秒 %.1f 张，%d 张里晚 %d、停三拍以上 %d\n",n/(t-from),n,late,big);from=t;n=late=big=0;}}}
double stage_wait(int back){static const bool mute=getenv("DEAF"),told=getenv("GAUGE")||scanHz();static bool once;if(told&&!once&&glass){once=true;std::thread(metronome).detach();}
 if(scanHz()&&!mute&&glass&&glass->id>5){const uint64_t want=glass->id-back+1;double t=0;{std::unique_lock<std::mutex> l(scanG);scanC.wait_for(l,std::chrono::milliseconds(50),[&]{return scanAt.count(want)>0;});if(scanAt.count(want))t=scanAt[want];}if(t)stage_until(t);return t;}
 if(mute)return 0;if(!glass||!waits||glass->stale||glass->id<uint64_t(back))return 0;static int deaf;const VkResult r=WaitForPresentKHR_(dev,glass->c,glass->id-back+1,50000000ull);if(r!=VK_SUCCESS&&r!=VK_SUBOPTIMAL_KHR){if(r==VK_TIMEOUT&&++deaf==3){waits=false;glass->seen=false;fprintf(stderr,"[上屏] 驱动说能告诉几时上屏，连着三回没回音，不等它了\n");}return 0;}deaf=0;glass->seen=true;return stage_now();}
@implementation VCmd @synthesize label;
-(instancetype)bare{id_=epoch++;cut=-1;state=MTLCommandBufferStatusNotEnqueued;return self;}
-(instancetype)init{id_=epoch++;cut=-1;state=MTLCommandBufferStatusNotEnqueued;[self fresh_];return self;}
-(void)fresh_{sums=0;t=tape();c=t->c;nq=2;seg=++segN;VkCommandBufferBeginInfo b{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,0,VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};OK(BeginCommandBuffer_(c,&b));if(t->q)ResetQueryPool_(dev,t->q,0,ticksN()),CmdWriteTimestamp2_(c,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,t->q,0);tight=tightWalls;if(tight)memset(left,7,4);else full(self);}
// 前半份交掉、等它做完，后半份接着往新的一份里写。攥着的东西、参数块都留在自己手上，它比前半份晚完
-(void)split{VCmd *h=[[VCmd alloc] bare];std::swap(h->t,t);std::swap(h->c,c);h->nq=nq;h->tight=tight;memcpy(h->left,left,4);h->seg=seg;std::swap(h->steps,steps);std::swap(h->own,own);std::swap(h->marks,marks);std::swap(h->waitsFor,waitsFor);h->cut=cut;cut=-1;[h commit];[h waitUntilCompleted];spent+=h->t1-h->t0;splitN++;[self fresh_];}
-(void)dealloc{if(state<MTLCommandBufferStatusCommitted){EndCommandBuffer_(c);{Hold l(poolGate);for(auto k:ch)chunks.push_back(k);if(t)tapes.push_back(t);}for(auto &b:trash)drop(b);Hold l(gate);for(auto b:used)drop(b->b),delete b;}}      // 开了头没交的：本钱还回去
-(void)start:(VEnc*)e{if(!tight)full(self);e->cb=self;enc=e;}
-(id<MTLComputeCommandEncoder>)computeCommandEncoder{VComp *e=[VComp new];[self start:e];return e;}-(id<MTLComputeCommandEncoder>)computeCommandEncoderWithDispatchType:(MTLDispatchType)k{VComp *e=[VComp new];e->together=k==MTLDispatchTypeConcurrent;[self start:e];return e;}-(id<MTLBlitCommandEncoder>)blitCommandEncoder{VBlit *e=[VBlit new];[self start:e];return e;}
-(id<MTLRenderCommandEncoder>)renderCommandEncoderWithDescriptor:(MTLRenderPassDescriptor*)d{VDraw *e=[VDraw new];e->d=d;VTexture *t=(VTexture*)d.depthAttachment.texture;uint32_t lv=d.depthAttachment.level;for(int i=0;i<8&&!t;i++)if(auto a=d.colorAttachments[i];a.texture)t=(VTexture*)a.texture,lv=a.level;e->W=d.renderTargetWidth?d.renderTargetWidth:MAX(1u,t->w>>lv);e->H=d.renderTargetHeight?d.renderTargetHeight:MAX(1u,t->h>>lv);e->face=VK_FRONT_FACE_CLOCKWISE;[e setViewport:(MTLViewport){0,0,double(e->W),double(e->H),0,1}];e->sc={{0,0},{e->W,e->H}};[self start:e];return e;}
-(void)addCompletedHandler:(MTLCommandBufferHandler)b{done.push_back([b copy]);}-(void)addScheduledHandler:(MTLCommandBufferHandler)b{b(self);}-(void)presentDrawable:(id<MTLDrawable>)d{
#ifdef PORT_GAME
 if([d isKindOfClass:KitDrawable.class]){face=(KitDrawable*)d;keep.push_back(d);return;}
#endif
 show=(VDrawable*)d;hold(self,show->t);}-(void)enqueue{}-(void)waitUntilScheduled{}
-(void)encodeSignalEvent:(id<MTLEvent>)e value:(uint64_t)v{rings.push_back({(VBeat*)e,v});}
// 都在一条队上、先交先做：等的那个号只要已经交出去就行，还没交就在这儿等它交
-(void)encodeWaitForEvent:(id<MTLEvent>)e value:(uint64_t)v{waitsFor.push_back({(VBeat*)e,v});}
-(void)commit{
 if(elite)seatKeep(self);
 if(show){if(listing())fprintf(stderr,"[道] ---- 上屏 ----\n");shownN++;for(int i=extraWalls;i-->0;)wall(c);gauge();if(static const bool guarded=getenv("GUARD")!=0;(guarded&&shownN%300==0)||(caged>1&&shownN%3600==0))guards();stage_ready=stage_now();if(stage_hold)stage_until(stage_hold);}
 for(auto &e:waitsFor){std::unique_lock<std::mutex> l(e.first->g);if(!e.first->c.wait_for(l,std::chrono::seconds(4),[&]{return e.first->sent>=e.second;}))fprintf(stderr,"[显卡] 等不到第 %llu 号\n",(unsigned long long)e.second);}space();
 for(auto &e:rings){VBeat *b=e.first;const uint64_t v=e.second;done.push_back([^(id<MTLCommandBuffer> c){{Hold l(b->g);b->done=MAX(b->done,v);}b->c.notify_all();} copy]);}
 Tick tk(3); if(tally&&!log.empty()){fprintf(stderr,"[交] %d 块",int(ch.size()));for(auto &e:log)fprintf(stderr," %s*%d:%08x",e.first.c_str(),e.second.first,e.second.second);fputc('\n',stderr);}
 if(!tight||show)wall(c);if(show)leave(self);if(!t->q)t0=CACurrentMediaTime();else CmdWriteTimestamp2_(c,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,t->q,1);OK(EndCommandBuffer_(c));vector<VkImageMemoryBarrier2> f;vector<Later> u;vector<std::pair<VkImage,VkImageAspectFlags>> zi;vector<std::pair<VkBuffer,id>> zb;Hold s(submitGate);{Hold l(gate);f.swap(fresh);u.swap(uploads);zi.swap(blankI);keep.insert(keep.end(),newborn.begin(),newborn.end());newborn.clear();zb.swap(blankB);if(show)f.push_back(turn(show->t->im,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_GENERAL));for(size_t i=0;i<bays.size();)if(bays[i]->busy)i++;else used.push_back(bays[i]),bays.erase(bays.begin()+i);}
 struct Patch{VkBuffer from,to;VkBufferCopy c;};vector<Patch> patches;
 if(apart||lone)for(id x:keep)if([x isKindOfClass:VBuffer.class]&&((VBuffer*)x)->own){VBuffer *b=x;static vector<void*> pages(1<<16);size_t k;      // 上回交活以后处理器写过哪几页
  do{k=pages.size();if(!sys_dirty(b->own,b->n,pages.data(),&k))no("问不到哪几页改过");for(size_t i=0;i<k;){size_t a=(char*)pages[i]-b->own,e=a+4096;while(++i<k&&(char*)pages[i]-b->own==(ptrdiff_t)e&&e-a<1<<20)e+=4096;e=MIN(e,b->n);Chunk *q;size_t at;memcpy(room(self,e-a,&q,&at),b->own+a,e-a);patches.push_back({q->b.b,b->r.b,{at,a,(e-a+3)&~size_t(3)}});}}while(k==pages.size());}
 VkCommandBufferSubmitInfo ci[2];int n=0;if(!f.empty()||!u.empty()||!zb.empty()||!patches.empty()){VkCommandBufferBeginInfo b{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,0,VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};OK(BeginCommandBuffer_(t->pre,&b));if(!f.empty()){VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO,0,0,0,0,0,0,(uint32_t)f.size(),f.data()};CmdPipelineBarrier2_(t->pre,&d);}wall(t->pre);const VkClearColorValue zc={};const VkClearDepthStencilValue zd={};for(auto &x:zi){VkImageSubresourceRange r{x.second,0,VK_REMAINING_MIP_LEVELS,0,VK_REMAINING_ARRAY_LAYERS};if(x.second==VK_IMAGE_ASPECT_DEPTH_BIT)CmdClearDepthStencilImage_(t->pre,x.first,VK_IMAGE_LAYOUT_GENERAL,&zd,1,&r);else CmdClearColorImage_(t->pre,x.first,VK_IMAGE_LAYOUT_GENERAL,&zc,1,&r);}for(auto &x:zb){CmdFillBuffer_(t->pre,x.first,0,VK_WHOLE_SIZE,0);keep.push_back(x.second);}wall(t->pre);      // 苹果新开的里头是零，游戏靠着这一点；Vulkan 不管，得自己清
 // 压缩贴图照规矩换成可写再换回来：安卓模拟器自己在替显卡解这种格式，见到换状态才动手，一直用通用状态它就永远不解，采出来全是零
 vector<VkImageMemoryBarrier2> tight;std::map<VkImage,std::set<uint32_t>> met;for(auto &x:u)if(const auto &s=x.c.imageSubresource;x.packed&&met[x.to].insert(s.mipLevel<<16|s.baseArrayLayer).second){tight.push_back({VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,0,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,VK_ACCESS_2_MEMORY_WRITE_BIT,VK_PIPELINE_STAGE_2_TRANSFER_BIT,VK_ACCESS_2_TRANSFER_WRITE_BIT,VK_IMAGE_LAYOUT_GENERAL,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_QUEUE_FAMILY_IGNORED,VK_QUEUE_FAMILY_IGNORED,x.to,{s.aspectMask,s.mipLevel,1,s.baseArrayLayer,s.layerCount}});}
 auto swap=[&]{if(tight.empty())return;VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO,0,0,0,0,0,0,(uint32_t)tight.size(),tight.data()};CmdPipelineBarrier2_(t->pre,&d);};swap();
 // 同一块地方在一批里搬了两回：不拦，显卡可以先做后一回，留下的就是旧的
 std::map<std::pair<VkImage,uint64_t>,vector<VkBufferImageCopy>> laid;auto apart_=[](int a,uint32_t n,int b,uint32_t m){return a+int(n)<=b||b+int(m)<=a;};
 for(auto &x:u){auto &q=laid[{x.to,uint64_t(x.c.imageSubresource.mipLevel)<<32|x.c.imageSubresource.baseArrayLayer}];for(auto &o:q){const auto &a=o.imageOffset,&b=x.c.imageOffset;const auto &n=o.imageExtent,&m=x.c.imageExtent;if(apart_(a.x,n.width,b.x,m.width)||apart_(a.y,n.height,b.y,m.height)||apart_(a.z,n.depth,b.z,m.depth))continue;wall(t->pre);for(auto &e:laid)e.second.clear();break;}q.push_back(x.c);CmdCopyBufferToImage_(t->pre,x.from->b.b,x.to,x.packed?VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:VK_IMAGE_LAYOUT_GENERAL,1,&x.c);keep.push_back(x.keep);}
 for(auto &b:tight){std::swap(b.srcStageMask,b.dstStageMask);b.srcAccessMask=VK_ACCESS_2_TRANSFER_WRITE_BIT;b.dstStageMask=VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;b.dstAccessMask=VK_ACCESS_2_MEMORY_READ_BIT|VK_ACCESS_2_SHADER_READ_BIT;std::swap(b.oldLayout,b.newLayout);}swap();for(auto &x:patches)CmdCopyBuffer_(t->pre,x.from,x.to,1,&x.c);wall(t->pre);OK(EndCommandBuffer_(t->pre));ci[n++]={VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,0,t->pre};}
 {size_t dots=0;for(auto &x:u)dots+=size_t(x.c.imageExtent.width)*x.c.imageExtent.height*x.c.imageExtent.depth;cargo[0]=u.size();cargo[1]=dots;cargo[2]=zi.size();cargo[3]=zb.size();}
 ci[n++]={VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,0,c};value=++sent;{Hold l(segGate);segAt[seg]=value;while(segAt.size()>512)segAt.erase(segAt.begin());}VkSemaphoreSubmitInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,0,line,value,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT};VkSubmitInfo2 q{VK_STRUCTURE_TYPE_SUBMIT_INFO_2,0,0,0,0,(uint32_t)n,ci,1,&si};VkSemaphoreSubmitInfo in,out[2]={si};if(show)hang(show,q,in,out);state=MTLCommandBufferStatusCommitted;{static const uint64_t fall=getenv("LOSE")?strtoull(getenv("LOSE"),0,10):0;/* LOSE=第几份：装作从这份起掉了线，走查用 */if(!gone)OK((fall&&value>=fall)||ownTrip()?VK_ERROR_DEVICE_LOST:QueueSubmit2_(queue,1,&q,0));}if(show)hoist(show,value);show=nil;for(auto &e:rings){{Hold l(e.first->g);e.first->sent=MAX(e.first->sent,e.second);}e.first->c.notify_all();}
#ifdef PORT_GAME
 if(face){kit_hang((KitDrawable*)face);face=nil;}
#endif
 {Hold l(flyGate);flying.push_back(self);if(leaving)leaving--;}flyBell.notify_one();
}
-(void)waitUntilCompleted{std::unique_lock<std::mutex> l(g);bell.wait(l,[&]{return over;});}-(MTLCommandBufferStatus)status{return state;}-(NSError*)error{return nil;}-(double)GPUStartTime{return t0;}-(double)GPUEndTime{return t1;}
@end
@interface VQueue:NSObject<MTLCommandQueue>@property(copy) NSString *label;@end @implementation VQueue @synthesize label;-(id<MTLCommandBuffer>)commandBuffer{return [VCmd new];}-(id<MTLDevice>)device{return (id<MTLDevice>)theDev;}@end
@interface VHeap:NSObject<MTLHeap>@property(copy) NSString *label;@end @implementation VHeap @synthesize label;-(id<MTLTexture>)newTextureWithDescriptor:(MTLTextureDescriptor*)d{return [(id<MTLDevice>)theDev newTextureWithDescriptor:d];}G(size,0)G(currentAllocatedSize,0)@end
// ---------- 显卡 ----------
@interface VDevice:NSObject<MTLDevice>{@public MTLArchitecture *arch;NSString *nm;}@end
// 城里那两道整屏的活，在城里停过的手机上不派“算”，画一个铺满整屏的三角：图和参数照原来绑的拿，出到原来要写的那张（广场两张）。成不了就回假，照旧派
static bool townDraw(VCmd *c,VFunction *f,Side &s){const bool plaza=f->n=="praca";static id<MTLRenderPipelineState> pipe[2];static VFunction *ink[2];static bool tried[2];
 if(!tried[plaza]){tried[plaza]=true;string d=f->lib->dir;if(const auto k=d.find("/own/");k!=d.npos)d=d.substr(0,k);VLibrary *l=openLib(d);const char *n=plaza?"pracaLiteF":"northLiteF";
  if(l&&l->all.count(n)&&l->all.count("townLiteV")){MTLRenderPipelineDescriptor *q=[MTLRenderPipelineDescriptor new];q.vertexFunction=[l newFunctionWithName:@"townLiteV"];q.fragmentFunction=[l newFunctionWithName:@(n)];ink[plaza]=(VFunction*)q.fragmentFunction;for(int i=0;i<(plaza?2:1);i++)q.colorAttachments[i].pixelFormat=MTLPixelFormatRGBA8Unorm;NSError *e=nil;pipe[plaza]=[(id<MTLDevice>)theDev newRenderPipelineStateWithDescriptor:q error:&e];}
  fprintf(stderr,"[让步] %s%s\n",plaza?"广场":"街上",pipe[plaza]?"改成画，不再整屏算":"没有另一种画法，照旧算");}
 if(!pipe[plaza]||!s.p0||!s.t[1]||(plaza&&!s.t[5]))return false;MTLRenderPassDescriptor *d=[MTLRenderPassDescriptor renderPassDescriptor];for(int i=0;i<(plaza?2:1);i++){auto a=d.colorAttachments[i];a.texture=(id<MTLTexture>)s.t[i?5:1];a.loadAction=MTLLoadActionDontCare;a.storeAction=MTLStoreActionStore;}
 id<MTLRenderCommandEncoder> r=[c renderCommandEncoderWithDescriptor:d];[r setRenderPipelineState:pipe[plaza]];for(auto &e:ink[plaza]->i->tex)[r setFragmentTexture:(id<MTLTexture>)s.t[e.first] atIndex:e.first];[r setFragmentBytes:s.p0 length:s.n0 atIndex:0];[r drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];[r endEncoding];return true;}
// 映射进来的文件，苹果把长度凑满 16K 也读得到（补零），Windows 只到文件末尾那 4K 为止：能读多少拷多少。拷完就还，main/ 里交进来的都是只读的
size_t readable(const void *p,size_t n){return sys_readable(p,n);}
id<MTLTexture> av_plane(id<MTLDevice>,struct __IOSurface*,int,MTLTextureUsage) __attribute__((weak));      // av_vid.mm
@implementation VDevice -(NSString*)name{return nm;}-(BOOL)isLowPower{return !apart;}-(MTLArchitecture*)architecture{return arch;}-(NSUInteger)currentAllocatedSize{return held;}-(BOOL)supportsTextureSampleCount:(NSUInteger)n{return (props.properties.limits.framebufferColorSampleCounts&props.properties.limits.framebufferDepthSampleCounts&n)!=0;}-(id<MTLCommandQueue>)newCommandQueue{return [VQueue new];}-(id<MTLCommandQueue>)newCommandQueueWithMaxCommandBufferCount:(NSUInteger)n{return [VQueue new];}
// 苹果只有一份内存，“两边都看得见”不分远近。独立显卡分：带着内容造的（船模、索引，装好就不改）放显卡那头，处理器隔着总线写一次；空着造、每帧要读写的放主内存
-(VBuffer*)buf:(size_t)n opt:(MTLResourceOptions)o near:(bool)nr{VBuffer *b=[VBuffer new];b->n=n;b->mode=(o>>4&15)==2?MTLStorageModePrivate:MTLStorageModeShared;
 const bool two=nr&&(apart||lone)&&n>=16384;      // 小的放内存里让显卡隔着总线读，省得搬
 b->r=b->mode==MTLStorageModePrivate||two?rawBuf(n,DL,0,HV):nr&&!apart&&!lone?rawBuf(n,HV,getenv("WC")?DL:DL|HC):rawBuf(n,HV,HC,DL);if(two){b->own=(char*)sys_watch(n);if(!b->own)no("要不到内存 %zu",n);}
 if(b->r.m.p&&!nr)memset(b->r.m.p,0,n);if(b->mode==MTLStorageModePrivate){Hold l(gate);blankB.push_back({b->r.b,b});}remember(b);return b;}
-(id<MTLTexture>)newTextureWithDescriptor:(MTLTextureDescriptor*)d iosurface:(struct __IOSurface*)s plane:(NSUInteger)p{return av_plane?av_plane((id<MTLDevice>)self,s,int(p),d.usage):nil;}-(id<MTLBuffer>)newBufferWithLength:(NSUInteger)n options:(MTLResourceOptions)o{return [self buf:n opt:o near:false];}-(id<MTLBuffer>)newBufferWithBytes:(const void*)p length:(NSUInteger)n options:(MTLResourceOptions)o{VBuffer *b=[self buf:n opt:MTLResourceStorageModeShared near:true];memcpy(b.contents,p,n);return b;}-(id<MTLBuffer>)newBufferWithBytesNoCopy:(void*)p length:(NSUInteger)n options:(MTLResourceOptions)o deallocator:(void(^)(void*,NSUInteger))d{VBuffer *b=[self buf:n opt:MTLResourceStorageModeShared near:true];if(d){b->mine=p;b->bye=[d copy];b->late=true;return b;}memcpy(b.contents,p,readable(p,n));b->mine=p;return b;}
-(id<MTLTexture>)newTextureWithDescriptor:(MTLTextureDescriptor*)d{
 Tick tk(7);VTexture *t=[VTexture new];t->mode=d.storageMode;t->pf=d.pixelFormat;t->ty=d.textureType;t->us=d.usage;t->w=d.width;t->h=d.height;t->d=d.depth;t->layers=d.arrayLength;t->mips=d.mipmapLevelCount;t->samples=d.textureType==MTLTextureType2DMultisample?MAX(1,d.sampleCount):1;const Fmt f=fmt(t->pf);
 VkFormatProperties3 p3{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3};VkFormatProperties2 p2{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2,&p3};GetPhysicalDeviceFormatProperties2_(phys,f.f,&p2);const auto ft=dated?VkFormatFeatureFlags2(p2.formatProperties.optimalTilingFeatures):p3.optimalTilingFeatures;if(!(ft&VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT))no("这块显卡不认贴图格式 %llu",(unsigned long long)t->pf);
 VkImageCreateInfo c{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};c.imageType=t->ty==MTLTextureType3D?VK_IMAGE_TYPE_3D:VK_IMAGE_TYPE_2D;c.format=f.f;if(t->us&MTLTextureUsagePixelFormatView)c.flags|=VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT;c.extent={t->w,t->h,t->d};c.mipLevels=t->mips;c.arrayLayers=t->layers;c.samples=(VkSampleCountFlagBits)t->samples;c.usage=VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT;
 if(t->us&MTLTextureUsageShaderWrite&&!(t->us&MTLTextureUsageRenderTarget)&&!deep(t->pf)&&ft&VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT)c.usage|=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;      // 有几张只说了要写、却拿来当画布，苹果不拦
 if(t->us&MTLTextureUsageRenderTarget)c.usage|=deep(t->pf)?VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT:VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;if(t->samples==1&&!deep(t->pf)&&ft&VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT&&open_(t))c.usage|=VK_IMAGE_USAGE_STORAGE_BIT;      // 手机上不白带：带了“可写”，华为、Mali 就不给这张画布压缩，读写全走原样大小。着色器真要自己读写画布的（群战 sceneF、hushF），见 VDraw 的 ready
 if(barred(t->pf))c.usage&=~VK_IMAGE_USAGE_STORAGE_BIT;if(t->us&MTLTextureUsageShaderWrite&&!(c.usage&VK_IMAGE_USAGE_STORAGE_BIT)){static std::set<int> told;Hold l(gate);if(told.insert(int(t->pf)).second)fprintf(stderr,"[显卡] 格式 %d 的图要写，这台写不了\n",int(t->pf));}
 const bool solid=t->mode==MTLStorageModeMemoryless&&grounded;if(t->mode==MTLStorageModeMemoryless&&!solid)c.usage=(c.usage&~(VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT|VK_IMAGE_USAGE_STORAGE_BIT))|VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;
 {Hold l(slotGate);if(!spares.empty()){const Shape k=shapeOf(t);for(auto i=spares.end();i!=spares.begin();)if((--i)->k==k){t->im=i->im;t->m=i->m;t->st=i->st;t->si=i->si;t->rt=std::move(i->rt);t->vt=i->vt;t->vi=i->vi;spareBytes-=i->m.n;held+=i->m.n;spares.erase(i);break;}}}
 if(!t->im){{const VkResult r=CreateImage_(dev,&c,0,&t->im);if(r<0){fprintf(stderr,"[显卡] 造不出图 %ux%ux%u 层 %u 级 %u 格式 %d 用途 %x 采样 %u 标志 %x\n",t->w,t->h,t->d,t->layers,t->mips,c.format,c.usage,t->samples,c.flags);OK(r);}}VkMemoryRequirements r;GetImageMemoryRequirements_(dev,t->im,&r);if(solid)for(uint32_t k=0;k<mem.memoryTypeCount;k++)if(mem.memoryTypes[k].propertyFlags&VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT)r.memoryTypeBits&=~(1u<<k);VkMemoryDedicatedAllocateInfo da{VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO,0,t->im};const bool thick=t->layers>1||t->d>1;if(thick)r.size+=32<<10;t->m=take(r,DL,0,HV,false,thick?nullptr:&da);if(owing()){char s[96];snprintf(s,sizeof s,"图 %s %ux%ux%u 层%u 级%u%s%s",t->us&MTLTextureUsageRenderTarget?"画布":t->us&MTLTextureUsageShaderWrite?"可写":"贴图",t->w,t->h,t->d,t->layers,t->mips,t->mode==MTLStorageModeMemoryless?" 不落地":"",f.block>1?" 压缩":"");owe(t->m,string(s)+" 格式"+std::to_string(t->pf));}      /* 安卓模拟器底下的 Mac 驱动把叠层的、立体的图报小了：实际多写 8 到 12 KB，踩坏后一块（浪图变洋红，渗进浪沫就再也出不去；火成了实心块） */OK(BindImageMemory_(dev,t->im,t->m.m,t->m.at));}
 VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,0,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,0,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,VK_ACCESS_2_MEMORY_READ_BIT|VK_ACCESS_2_MEMORY_WRITE_BIT,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_GENERAL,VK_QUEUE_FAMILY_IGNORED,VK_QUEUE_FAMILY_IGNORED,t->im,{side(t->pf),0,VK_REMAINING_MIP_LEVELS,0,VK_REMAINING_ARRAY_LAYERS}};{Hold l(gate);fresh.push_back(b);newborn.push_back(t);if(c.usage&VK_IMAGE_USAGE_TRANSFER_DST_BIT&&f.block==1)blankI.push_back({t->im,side(t->pf)});}remember(t);return t;}
-(id<MTLSamplerState>)newSamplerStateWithDescriptor:(MTLSamplerDescriptor*)d{auto w=[](MTLSamplerAddressMode m){return uint64_t(m==MTLSamplerAddressModeRepeat?2:m==MTLSamplerAddressModeMirrorRepeat?3:m==MTLSamplerAddressModeClampToZero?0:1);};const uint64_t mip=d.mipFilter;VTap *t=[VTap new];t->n=sampler(w(d.sAddressMode)|w(d.tAddressMode)<<3|w(d.rAddressMode)<<6|uint64_t(d.magFilter)<<9|uint64_t(d.minFilter)<<11|mip<<13|8ull<<16|uint64_t(MAX(NSUInteger(1),d.maxAnisotropy)-1)<<20|0x7bffull<<40);return t;}
-(id<MTLSharedEvent>)newSharedEvent{return [VBeat new];}-(id<MTLEvent>)newEvent{return [VBeat new];}-(BOOL)supportsFamily:(MTLGPUFamily)f{return f==SYS_FAMILY;}-(BOOL)supportsBCTextureCompression{return bcs;}-(BOOL)hasUnifiedMemory{return !apart;}-(unsigned long long)recommendedMaxWorkingSetSize{unsigned long long n=0;for(uint32_t i=0;i<mem.memoryHeapCount;i++)if(mem.memoryHeaps[i].flags&VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)n=MAX(n,(unsigned long long)mem.memoryHeaps[i].size);return n;}-(NSUInteger)minimumLinearTextureAlignmentForPixelFormat:(MTLPixelFormat)f{return 16;}
-(void)newRenderPipelineStateWithDescriptor:(MTLRenderPipelineDescriptor*)d completionHandler:(void(^)(id<MTLRenderPipelineState>,NSError*))b{b(makeRender(d),nil);}-(id<MTLRenderPipelineState>)newRenderPipelineStateWithDescriptor:(MTLRenderPipelineDescriptor*)d options:(MTLPipelineOption)o reflection:(void*)r error:(NSError**)e{return makeRender(d);}
-(id<MTLComputePipelineState>)newComputePipelineStateWithFunction:(id<MTLFunction>)f error:(NSError**)e{MTLComputePipelineDescriptor *d=[MTLComputePipelineDescriptor new];d.computeFunction=f;return [self newComputePipelineStateWithDescriptor:d options:0 reflection:nil error:e];}-(void)newComputePipelineStateWithFunction:(id<MTLFunction>)f completionHandler:(void(^)(id<MTLComputePipelineState>,NSError*))b{NSError *e=nil;id<MTLComputePipelineState> p=[self newComputePipelineStateWithFunction:f error:&e];b(p,e);}
-(id<MTLHeap>)newHeapWithDescriptor:(MTLHeapDescriptor*)d{return [VHeap new];}-(id<MTLLibrary>)newLibraryWithURL:(NSURL*)u error:(NSError**)e{VLibrary *l=openLib(u.path.UTF8String);if(!l&&e)*e=[NSError say:[NSString stringWithFormat:@"没有转好的着色器 %@",u.path]];if(elite)seatWarm(l);return l;}
-(id<MTLRenderPipelineState>)newRenderPipelineStateWithDescriptor:(MTLRenderPipelineDescriptor*)d error:(NSError**)e{return makeRender(d);}-(id<MTLComputePipelineState>)newComputePipelineStateWithDescriptor:(MTLComputePipelineDescriptor*)d options:(MTLPipelineOption)o reflection:(void*)r error:(NSError**)e{VCompute *c=[VCompute new];c->f=(VFunction*)d.computeFunction;if(c->f->lib->dir.find("/own/")!=string::npos)lastOwn=(__bridge_retained void*)c,ownDir=c->f->lib->dir;c->key=c->f->lib->dir+"/"+c->f->n;for(auto &e:c->f->fc)c->key+="."+std::to_string(e.first)+"="+std::to_string(e.second);vector<vector<uint32_t>> k;{Hold l(gate);auto i=shapes->find(c->key);if(i!=shapes->end())k=i->second;}if(!k.empty())c->job=crew().give([c,k]{for(auto &x:k)if(x.size()==3+c->f->i->tg.size()){Hold l(c->g);if(!c->made.count(x))[c cook:x];}},c->f->code.size());return c;}-(id<MTLDepthStencilState>)newDepthStencilStateWithDescriptor:(MTLDepthStencilDescriptor*)d{VDepth *z=[VDepth new];z->op=cmpOp(d.depthCompareFunction);z->w=d.depthWriteEnabled;return z;}-(id<MTLBinaryArchive>)newBinaryArchiveWithDescriptor:(MTLBinaryArchiveDescriptor*)d error:(NSError**)e{return nil;}
@end
// 建设备要的功能，缺一项驱动就不给建。先问它有什么：可以没有的那几样，没有就不要，用到它们的着色器跳过；少不得的缺了，说清是哪一样再停。
// 2026-12-26 第一条真机反馈就栽在这儿：骁龙 8 Gen 2 缺三样，联发科全系缺两样，模拟器和电脑都有，所以从没露过。各家缺什么见 交接/交付/安卓.md
static void need(VkPhysicalDeviceFeatures2 &f0,VkPhysicalDeviceVulkan11Features &f1,VkPhysicalDeviceVulkan12Features &f2,VkPhysicalDeviceVulkan13Features &f3){
 VkPhysicalDeviceVulkan13Features h3{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};VkPhysicalDeviceVulkan12Features h2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,&h3};VkPhysicalDeviceVulkan11Features h1{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,&h2};VkPhysicalDeviceFeatures2 h0{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,&h1};
 if(dated)featuresOf(phys,h0,h1,h2,h3);else ((PFN_vkGetPhysicalDeviceFeatures2)proc(inst,"vkGetPhysicalDeviceFeatures2"))(phys,&h0);const char *mask=getenv("NO_FEAT");string must,can;      // NO_FEAT=名字,名字：装作没有，走查用
 #define ASK(x,y,n,cap,ok) if(x.n){if(!y.n||(mask&&strstr(mask,#n))){x.n=0;for(uint32_t c:std::initializer_list<uint32_t>cap)lacks.insert(c);(ok?can:must)+=string(" ")+#n;}}
 #define F0(n,cap,ok) ASK(f0.features,h0.features,n,cap,ok)
 #define F1(n,cap,ok) ASK(f1,h1,n,cap,ok)
 #define F2(n,cap,ok) ASK(f2,h2,n,cap,ok)
 #define F3(n,cap,ok) ASK(f3,h3,n,cap,ok)
 F0(shaderInt64,{11},1)F0(shaderClipDistance,{32},1)F2(shaderOutputLayer,({69,5254}),1)F0(depthBiasClamp,{},1)F0(vertexPipelineStoresAndAtomics,{},1)F0(samplerAnisotropy,{},1)F2(shaderSubgroupExtendedTypes,{},1)F0(shaderInt16,{22},1)F2(shaderInt8,{39},1)F2(storageBuffer8BitAccess,{4448},1)F1(storageBuffer16BitAccess,{4433},1)F0(shaderStorageImageReadWithoutFormat,{55},1)F2(vulkanMemoryModel,{5345},1)F2(vulkanMemoryModelDeviceScope,{5346},1)F2(descriptorIndexing,{},1)F0(drawIndirectFirstInstance,{},1)F2(shaderSampledImageArrayNonUniformIndexing,{5307},1)
 F0(shaderStorageImageWriteWithoutFormat,{},0)F0(fragmentStoresAndAtomics,{},0)F0(independentBlend,{},0)F0(shaderSampledImageArrayDynamicIndexing,{},0)F0(shaderStorageImageArrayDynamicIndexing,{},0)F2(bufferDeviceAddress,{},0)F2(scalarBlockLayout,{},0)F2(uniformBufferStandardLayout,{},0)F2(shaderFloat16,{},0)F2(runtimeDescriptorArray,{},0)F2(descriptorBindingPartiallyBound,{},0)F2(descriptorBindingSampledImageUpdateAfterBind,{},0)F2(descriptorBindingStorageImageUpdateAfterBind,{},0)F2(descriptorBindingUpdateUnusedWhilePending,{},0)F2(timelineSemaphore,{},0)F2(hostQueryReset,{},0)F3(dynamicRendering,{},0)F3(synchronization2,{},0)F3(shaderDemoteToHelperInvocation,{},0)F3(maintenance4,{},0)
 const auto &p=props.properties;fprintf(stderr,"[显卡] %s，Vulkan %u.%u.%u，驱动 %x，缺可有可无的：%s\n",p.deviceName,VK_API_VERSION_MAJOR(p.apiVersion),VK_API_VERSION_MINOR(p.apiVersion),VK_API_VERSION_PATCH(p.apiVersion),p.driverVersion,can.empty()?"没有缺":can.c_str());if(!must.empty()){missing=must;no("缺少不得的：%s",must.c_str());}
}
#if !SYS_PHONE
// 数显卡的账。碰哪一块之前先记在盘上，碰完抹掉。下回开机见到没抹的，就是上回碰它时整个程序没了（兜不住的那种，或者卡死了被强关），这回不碰它。
// 换了驱动、换了显卡，账作废，再试一回；换游戏版本不作废，不然每更新一版都要先白停一回。哪天治法换了，FEEL_CURE 加一，旧账作废。全跳过了也作废，不让 TA 永远打不开
enum{FEEL_CURE=1};struct Feel{string at,book,sig;uint32_t n;std::set<string> bad;
 explicit Feel(uint32_t k):n(k){const char *h=getenv("GAME_HOME"),*v=getenv("CARD_CURE");const string d=h?string(h)+"/":string();at=d+"gpu-feel.txt";book=d+"gpu-skip.txt";sig=sys_adapters()+"｜"+(v?v:std::to_string(int(FEEL_CURE)))+"｜"+std::to_string(k);/* CARD_CURE 走查：装作换了一代 */char l[2000];
  if(FILE *f=fopen(book.c_str(),"r")){if(fgets(l,sizeof l,f)&&(l[strcspn(l,"\n")]=0,sig==l))while(fgets(l,sizeof l,f))l[strcspn(l,"\n")]=0,bad.insert(l);fclose(f);}
  if(FILE *f=fopen(at.c_str(),"r")){if(fgets(l,sizeof l,f)){l[strcspn(l,"\n")]=0;bad.insert(l);fprintf(stderr,"[显卡] 上回问到第 %s 块就没了，这回不碰它\n",l);save();}fclose(f);remove(at.c_str());}}
 void save(){if(FILE *f=fopen(book.c_str(),"w")){fprintf(f,"%s\n",sig.c_str());for(auto &b:bad)fprintf(f,"%s\n",b.c_str());fclose(f);}}
 bool skip(uint32_t i){const string k=std::to_string(i+1);if(bad.count(k)){fprintf(stderr,"[显卡] 第 %s 块上回问不得，跳过\n",k.c_str());return true;}if(FILE *f=fopen(at.c_str(),"w"))fputs(k.c_str(),f),fclose(f);return false;}
 void keep(uint32_t i){bad.insert(std::to_string(i+1));save();}
 void done(){remove(at.c_str());if(bad.size()>=n)remove(book.c_str());}
};
#endif
static void boot(){
 profile=getenv("GPU_COST")!=0;fine=profile&&atoi(getenv("GPU_COST"))>1;probing=getenv("PROBE")!=0;tally=getenv("TALLY")!=0;crumbing=getenv("CRUMB")!=0;born=new vector<id>;proc=(PFN_vkGetInstanceProcAddr)sys_vulkan();if(!proc)ancient=true,no("这台机器没有 Vulkan");if(getenv("VK11"))realProc=proc,proc=oldProc;CreateInstance_=(PFN_vkCreateInstance)proc(0,"vkCreateInstance");
 VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO,0,"sea",1,"port",1,VK_API_VERSION_1_3};const char *lay[]={"VK_LAYER_KHRONOS_validation"};VkInstanceCreateInfo ic{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,0,0,&ai,getenv("VKCHECK")?1u:0u,lay};static const char *const ie[]={"VK_KHR_surface",SYS_SURFACE};if(glassy)ic.enabledExtensionCount=2,ic.ppEnabledExtensionNames=ie;const VkValidationFeatureEnableEXT ga[]={getenv("VKCHECK")&&atoi(getenv("VKCHECK"))==4?VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT:VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT};VkValidationFeaturesEXT vf{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT,0,1,ga};if(getenv("VKCHECK")&&atoi(getenv("VKCHECK"))>=3)ic.pNext=&vf;      // VKCHECK=3：让显卡自己查越界；4：查两道活之间漏没漏等
 OK(CreateInstance_(&ic,0,&inst));
#define L(n) n##_=(PFN_vk##n)proc(inst,"vk" #n);if(!n##_)no("驱动没有 vk" #n);
#define L2(n) if(strcmp(#n,"CreateInstance")){L(n)}
 FNS(L2)
 uint32_t n=8;VkPhysicalDevice all[8];OK(EnumeratePhysicalDevices_(inst,&n,all));const char *want=getenv("GPU"),*skip=getenv("GPU_SKIP");int best=-1000;      // GPU_SKIP=名字：上一回它送不出画面，这一回先不用它
 void *trial=glassy?sys_trial():nullptr;auto feat=(PFN_vkGetPhysicalDeviceFeatures2)proc(inst,"vkGetPhysicalDeviceFeatures2");
 // 电脑上不止一块显卡时，有的那一块往窗口上送不出画面。拿个藏着的小窗口逐块试，试不过的排后头
 auto shows=[&](VkPhysicalDevice g){if(!trial)return true;VkSurfaceKHR s=0;if(sys_surface(inst,trial,&s)<0)return true;VkQueueFamilyProperties q[16];uint32_t k=16;GetPhysicalDeviceQueueFamilyProperties_(g,&k,q);uint32_t at=0;while(at+1<k&&!(q[at].queueFlags&VK_QUEUE_GRAPHICS_BIT))at++;VkBool32 yes=0;auto can=(PFN_vkGetPhysicalDeviceSurfaceSupportKHR)proc(inst,"vkGetPhysicalDeviceSurfaceSupportKHR");auto drop=(PFN_vkDestroySurfaceKHR)proc(inst,"vkDestroySurfaceKHR");if(!can){if(drop)drop(inst,s,0);return false;}
  VkResult r=can(g,at,s,&yes);for(int i=0;r>=0&&yes&&i<3;i++){VkSurfaceCapabilitiesKHR c;r=surfCaps(g,s,&c,true);if(r>=0)break;if(i<2)r=VK_SUCCESS,std::this_thread::sleep_for(std::chrono::milliseconds(60));}if(drop)drop(inst,s,0);return r>=0&&yes;};
#if !SYS_PHONE
 if(const char *d=getenv("CARD_TWIN");d&&n&&n<8){for(uint32_t k=n++;k;k--)all[k]=all[k-1];}      // 走查：头一块装作登记了两遍
 Feel feel(n);
#endif
 uint32_t pick=0;vector<VkPhysicalDeviceProperties> seen;
 // 问一块显卡行不行。有的机器登记着一块问不得的（驱动没卸干净、虚拟屏），一问就崩在驱动里：各块分开兜着，崩了就当没有这块（内测 某位玩家，HD 630 加 1050 Ti，2026-12-31）
 const auto look=[&](uint32_t i){VkPhysicalDeviceProperties2 p{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};GetPhysicalDeviceProperties2_(all[i],&p);
#if !SYS_PHONE
  if(const char *b=getenv("CARD_BOOM");b&&(*b=='*'||atoi(b)==int(i+1))){fprintf(stderr,"[走查] 第 %u 块装作问不得\n",i+1);if(strchr(b,'!'))TerminateProcess(GetCurrentProcess(),9);static void(*volatile none)()=nullptr;none();}      // 带叹号：兜不住的那种，整个程序没了
  if(std::any_of(seen.begin(),seen.end(),[&](auto &a){return a.vendorID==p.properties.vendorID&&a.deviceID==p.properties.deviceID&&a.driverVersion==p.properties.driverVersion&&!strcmp(a.deviceName,p.properties.deviceName);})){fprintf(stderr,"[显卡] 第 %u 块 %s，和前头那块一样，跳过\n",i+1,p.properties.deviceName);return;}
  seen.push_back(p.properties);if(glassy)fprintf(stderr,"[显卡] 问第 %u 块 %s，驱动 %x\n",i+1,p.properties.deviceName,p.properties.driverVersion);
#endif
  VkPhysicalDeviceVulkan12Features h{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};VkPhysicalDeviceFeatures2 q{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,&h};static const bool act=getenv("VK11")!=0;bool low=act||(SYS_PHONE&&p.properties.apiVersion<VK_API_VERSION_1_3);
#if !SYS_PHONE
  low|=oldPass(p.properties)&&p.properties.apiVersion>=VK_API_VERSION_1_3&&lacking(all[i],p.properties.apiVersion).empty();
#endif
  if(low){const string s=lacking(all[i],p.properties.apiVersion);if(p.properties.apiVersion>=VK_API_VERSION_1_1&&s.empty()){VkPhysicalDeviceVulkan11Features h1{};VkPhysicalDeviceVulkan13Features h3{};featuresOf(all[i],q,h1,h,h3);}}else if(feat&&p.properties.apiVersion>=VK_API_VERSION_1_3)feat(all[i],&q);const char *old=getenv("NO_HALF");      /* 着色器一半用半精度，GTX 10 系列以前没有。独显太老、核显能用的笔记本，就用核显。NO_HALF=名字：假装它没有，走查用 */
  if(!h.shaderFloat16||(old&&strstr(p.properties.deviceName,old))){const bool asked=p.properties.apiVersion>=VK_API_VERSION_1_3;fprintf(stderr,"[显卡] %s 用不了：Vulkan %u.%u，驱动 %x，半精度 %s\n",p.properties.deviceName,VK_API_VERSION_MAJOR(p.properties.apiVersion),VK_API_VERSION_MINOR(p.properties.apiVersion),p.properties.driverVersion,asked?"没有":"没问，版本不到 1.3");
   ancient=true;      // 走到这儿的都直说跑不了：不够 1.3、老式通道要的扩展又不齐（骁龙 888、778G 这几代，作者 2026-12-27 定不另做），或者没有半精度。请人发日志的只剩 need() 那一种：版本够、却缺一样少不得的
   if(!asked){string lack;uint32_t m=0;auto list=(PFN_vkEnumerateDeviceExtensionProperties)proc(inst,"vkEnumerateDeviceExtensionProperties");list(all[i],0,&m,0);vector<VkExtensionProperties> x(m);list(all[i],0,&m,x.data());      // 驱动老，缺的能不能拿扩展补上。看日志好估另写一条画法值不值
    for(const char *e:{"VK_KHR_dynamic_rendering","VK_KHR_synchronization2","VK_KHR_timeline_semaphore","VK_KHR_buffer_device_address","VK_KHR_shader_float16_int8","VK_EXT_descriptor_indexing","VK_KHR_maintenance4","VK_EXT_scalar_block_layout","VK_EXT_shader_demote_to_helper_invocation","VK_KHR_8bit_storage","VK_KHR_vulkan_memory_model","VK_KHR_uniform_buffer_standard_layout","VK_EXT_host_query_reset","VK_KHR_copy_commands2","VK_KHR_spirv_1_4","VK_EXT_extended_dynamic_state","VK_EXT_extended_dynamic_state2","VK_KHR_create_renderpass2","VK_KHR_depth_stencil_resolve"})if(std::none_of(x.begin(),x.end(),[&](auto &y){return !strcmp(y.extensionName,e);}))lack+=string(" ")+(e+3);
    fprintf(stderr,"[显卡] 扩展 %u 样，要补的里头缺：%s\n",m,lack.empty()?" 不缺":lack.c_str());}
   return;}
#if !SYS_PHONE
  if(!sys_short(all[i],feat,p.properties.deviceName).empty()){ancient=true;return;}      // 驱动太旧：有另一块够用的就用那一块，都不行才弹框
#endif
  cardsN++;const auto kind=p.properties.deviceType;const bool ok=shows(all[i]),passed=(skip&&*skip&&strstr(p.properties.deviceName,skip))||offCard(p.properties);
  const int s=(want&&*want?strstr(p.properties.deviceName,want)?90:-1:kind==VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU?30:kind==VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU?20:10);if(s<0)return;const int t=s-(ok?0:20)-(passed?25:0);      // 都不行也照挑一块，真窗口上再试。不压到 0：压平了会又挑回上一回没成的那块
  if(glassy&&!SYS_PHONE)fprintf(stderr,"[显卡] 第 %u 块 %s，%s，往小窗口上送画面 %s%s\n",i+1,p.properties.deviceName,kind==VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU?"独显":kind==VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU?"核显":"别的",ok?"行":"不行",passed?"，上一回没成，先不用":"");
  if(t>best)best=t,phys=all[i],props=p,dated=low,pick=i+1;};
 for(uint32_t i=0;i<n;i++){
#if SYS_PHONE
  look(i);
#else
  if(feel.skip(i))continue;if(const unsigned long bad=sys_guard([&]{look(i);}))fprintf(stderr,"[显卡] 第 %u 块一问就崩在驱动里（%lx），当没有这块\n",i+1,bad),feel.keep(i);
#endif
 }
 if(trial)sys_untrial(trial);
#if !SYS_PHONE
 feel.done();if(glassy)fprintf(stderr,"[显卡] 共 %u 块，%s\n",n,pick?("用第 "+std::to_string(pick)+" 块 "+props.properties.deviceName).c_str():"没有能用的");
#endif
 if(best==-1000)no("没有合用的显卡");if(glassy)sys_screens();GetPhysicalDeviceMemoryProperties_(phys,&mem);apart=!SYS_PHONE&&props.properties.deviceType==VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
 // AMD 的核显：处理器写得到的显存不带缓存，读一遍慢几十倍。船模原来就放在那儿，换船、备战都要读回来重算，一处等几秒到一分钟（2026-12-30 内测 某位玩家，8060S；拿英特尔核显装成那样，备战换船模 158 → 5591 毫秒）
 // 照独立显卡那样，处理器自己留一份，显卡上另放一份。AMD_MEM=1 走查：把英特尔的内存装成 AMD 那样；LONE=0 照旧法，出对照
 if(getenv("AMD_MEM"))for(uint32_t i=0;i<mem.memoryTypeCount;i++){auto &f=mem.memoryTypes[i].propertyFlags;const auto all=VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT|VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_CACHED_BIT;if((f&all)==all)f&=~VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;}
 {bool both=false,some=false;for(uint32_t i=0;i<mem.memoryTypeCount;i++){const auto f=mem.memoryTypes[i].propertyFlags;const bool here=f&VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT&&f&VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;some|=here;both|=here&&f&VK_MEMORY_PROPERTY_HOST_CACHED_BIT;}lone=!SYS_PHONE&&!apart&&some&&!both&&!(getenv("LONE")&&*getenv("LONE")=='0');string o;for(uint32_t i=0;i<mem.memoryTypeCount;i++){char b[24];snprintf(b,sizeof b," %x",mem.memoryTypes[i].propertyFlags);o+=b;}if(!SYS_PHONE)fprintf(stderr,"[显存] 内存种类%s%s\n",o.c_str(),lone?"，船模处理器自己留一份":"");}
 VkQueueFamilyProperties fp[16];n=16;GetPhysicalDeviceQueueFamilyProperties_(phys,&n,fp);for(family=0;!(fp[family].queueFlags&VK_QUEUE_GRAPHICS_BIT);)family++;clocked=fp[family].timestampValidBits>0;
 VkPhysicalDeviceFragmentShaderInterlockFeaturesEXT il{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADER_INTERLOCK_FEATURES_EXT};il.fragmentShaderPixelInterlock=1;
 const auto exts=extrasOf(phys);auto has=[&](const char *n){for(auto &x:exts)if(!strcmp(x.extensionName,n))return true;return false;};budgeted=has("VK_EXT_memory_budget");ordered=has("VK_EXT_fragment_shader_interlock")&&!getenv("NO_ORDER");      // NO_ORDER=1：假装没有，走查用
 {VkPhysicalDeviceDriverProperties v{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES};VkPhysicalDeviceProperties2 p{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,&v};GetPhysicalDeviceProperties2_(phys,&p);fprintf(stderr,"[显卡] %s，驱动 %s %s，Vulkan %u.%u.%u，按次序读写 %s\n",p.properties.deviceName,v.driverName,v.driverInfo,VK_API_VERSION_MAJOR(p.properties.apiVersion),VK_API_VERSION_MINOR(p.properties.apiVersion),VK_API_VERSION_PATCH(p.properties.apiVersion),ordered?"有":"没有，用替代版");}
 VkPhysicalDeviceVulkan13Features has13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};VkPhysicalDeviceFeatures2 can{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,&has13};if(dated){VkPhysicalDeviceVulkan11Features h1{};VkPhysicalDeviceVulkan12Features h2{};featuresOf(phys,can,h1,h2,has13);}else ((PFN_vkGetPhysicalDeviceFeatures2)proc(inst,"vkGetPhysicalDeviceFeatures2"))(phys,&can);astcs=can.features.textureCompressionASTC_LDR&&!getenv("NO_ASTC");bcs=can.features.textureCompressionBC&&!SYS_PHONE;
 if(ordered&&(!can.features.shaderStorageImageReadWithoutFormat||(getenv("NO_FEAT")&&strstr(getenv("NO_FEAT"),"shaderStorageImageReadWithoutFormat"))))ordered=false,fprintf(stderr,"[显卡] 读不了没写明格式的图，按次序读写的那几个也用替代版\n");      // 英特尔六到十代酷睿的核显都这样，那几个着色器正好要它（2026-12-27 内测 某位玩家）
 VkPhysicalDeviceVulkan13Features f3{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,ordered?(void*)&il:nullptr};asks=f3.pipelineCreationCacheControl=has13.pipelineCreationCacheControl;f3.dynamicRendering=f3.synchronization2=f3.shaderDemoteToHelperInvocation=f3.maintenance4=1;
 VkPhysicalDeviceVulkan12Features f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,&f3};f2.bufferDeviceAddress=f2.scalarBlockLayout=f2.uniformBufferStandardLayout=f2.shaderFloat16=f2.shaderInt8=f2.storageBuffer8BitAccess=f2.descriptorIndexing=f2.runtimeDescriptorArray=f2.descriptorBindingPartiallyBound=f2.descriptorBindingSampledImageUpdateAfterBind=f2.descriptorBindingStorageImageUpdateAfterBind=f2.descriptorBindingUpdateUnusedWhilePending=f2.shaderSampledImageArrayNonUniformIndexing=f2.shaderOutputLayer=f2.timelineSemaphore=f2.hostQueryReset=f2.vulkanMemoryModel=f2.vulkanMemoryModelDeviceScope=f2.shaderSubgroupExtendedTypes=1;
 VkPhysicalDeviceVulkan11Features f1{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,&f2};f1.storageBuffer16BitAccess=1;VkPhysicalDeviceFeatures2 f0{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,&f1};auto &f=f0.features;f.shaderInt64=f.shaderInt16=f.samplerAnisotropy=f.shaderStorageImageReadWithoutFormat=f.shaderStorageImageWriteWithoutFormat=f.fragmentStoresAndAtomics=f.independentBlend=f.drawIndirectFirstInstance=f.shaderSampledImageArrayDynamicIndexing=f.shaderStorageImageArrayDynamicIndexing=f.depthBiasClamp=f.shaderClipDistance=1;f.textureCompressionBC=bcs;f.textureCompressionASTC_LDR=astcs;
 if(fellBefore())f.robustBufferAccess=1;      // Arm 写的绕法就是开它。它管的是描述表里的缓冲（Args、0 号参数、索引），管不到只传地址的，那些靠 air.py 的 cage 夹
 if(getenv("GUARD")||can.features.vertexPipelineStoresAndAtomics&&fellBefore())f.vertexPipelineStoresAndAtomics=canCount=1;      // 哨兵在顶点里也要记账
 if(dated)f3.dynamicRendering=f3.maintenance4=0,f2.shaderOutputLayer=0,lacks.insert({69,5254});
 need(f0,f1,f2,f3);aniso=f.samplerAnisotropy;clampBias=f.depthBiasClamp;if(!ordered)lacks.insert({5363,5372,5378});      // 没开按次序读写，要它的着色器就不许交给驱动：该用替代版的漏了，走查当场看见
 const float pr=1;VkDeviceQueueCreateInfo qc{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,0,0,family,1,&pr};vector<const char*> ex;if(ordered)ex.push_back("VK_EXT_fragment_shader_interlock");VkPhysicalDevicePresentIdFeaturesKHR pi{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR};VkPhysicalDevicePresentWaitFeaturesKHR pw{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_FEATURES_KHR,&pi};
 if(glassy){ex.push_back("VK_KHR_swapchain");waits=has("VK_KHR_present_id")&&has("VK_KHR_present_wait");if(waits){ex.push_back("VK_KHR_present_id");ex.push_back("VK_KHR_present_wait");pi.presentId=pw.presentWait=1;pi.pNext=f3.pNext;f3.pNext=&pw;}}
 VkPhysicalDeviceFaultFeaturesEXT ff{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_EXT};bool faulty=false;
 if(!dated&&has("VK_EXT_device_fault")){VkPhysicalDeviceFeatures2 q{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,&ff};((PFN_vkGetPhysicalDeviceFeatures2)proc(inst,"vkGetPhysicalDeviceFeatures2"))(phys,&q);if(ff.deviceFault){faulty=true;ff.deviceFaultVendorBinary=0;ff.pNext=f3.pNext;f3.pNext=&ff;ex.push_back("VK_EXT_device_fault");}}
 Asked own;if(dated){      // 1.1 的驱动不认那三张总表：一样一样要，扩展也得点名
  for(auto &e:EXTRAS)if(has(e.n))ex.push_back(e.n);for(auto e:SPARES)if(has(e))ex.push_back(e);own.chain(has(SPARES[0]),has(SPARES[1]));own.in(f1,f2,f3);own.a.pNext=f3.pNext;f0.pNext=own.top;
  fprintf(stderr,"[显卡] 走老式画布通道：Vulkan %u.%u%s，缺 dynamic_rendering、maintenance4；扩展 %zu 样，点名要了 %zu 样\n",VK_API_VERSION_MAJOR(props.properties.apiVersion),VK_API_VERSION_MINOR(props.properties.apiVersion),getenv("VK11")?"（走查，装作 1.1）":"",exts.size(),ex.size());}
 VkDeviceCreateInfo dc{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,&f0,0,1,&qc,0,0,uint32_t(ex.size()),ex.data()};OK(CreateDevice_(phys,&dc,0,&dev));
 if(faulty)faultInfo=(PFN_vkGetDeviceFaultInfoEXT)((PFN_vkGetDeviceProcAddr)proc(inst,"vkGetDeviceProcAddr"))(dev,"vkGetDeviceFaultInfoEXT");
 // 按设备再问一遍：少一层转手；安卓有的驱动按实例问来的新函数是空壳，一叫就崩
 auto dp=(PFN_vkGetDeviceProcAddr)proc(inst,"vkGetDeviceProcAddr");
#define L3(n) if(auto f=dp(dev,"vk" #n))n##_=(PFN_vk##n)f;else if(auto f=dp(dev,"vk" #n "KHR"))n##_=(PFN_vk##n)f;
 FNS(L3)
#undef L3
 // 1.2、1.3 的，按显卡真有的版本再取一遍（见 mtl_old.inc 的 LATE）：老式通道带尾巴的在前，版本够不着的不认不带尾巴的。老式通道本来就不叫那三个，别的缺一个就停，写明是谁，弹框请玩家发日志
 {const uint32_t api=getenv("VK11")?1:VK_API_VERSION_MAJOR(props.properties.apiVersion)>1?99:VK_API_VERSION_MINOR(props.properties.apiVersion);const char *lost=getenv("NO_FN");string gone_;int got=0;      // NO_FN=名字：装作驱动没给这一个，走查用
  auto pick=[&](uint32_t v,const char *n)->PFN_vkVoidFunction{if(lost&&!strcmp(lost,n))return 0;const string k=string("vk")+n;PFN_vkVoidFunction f=0;if(!dated&&api>=v)f=dp(dev,k.c_str());if(!f)f=dp(dev,(k+"KHR").c_str());if(!f)f=dp(dev,(k+"EXT").c_str());if(!f&&api>=v)f=dp(dev,k.c_str());return f;};
#define L4(v,n) n##_=(PFN_vk##n)pick(v,#n);if(n##_)got++;else if(!dated||!strstr("CmdBeginRendering CmdEndRendering CmdSetDepthBiasEnable",#n))gone_+=" vk" #n;
  LATE(L4)
#undef L4
  if(gone_.size())no("驱动没有这几个函数：%s",gone_.c_str());if(dated){fprintf(stderr,"[显卡] 新函数取到 %d 个，另外 %d 个老式通道不用\n",got,16-got);oldFns(dp);}}
 GetDeviceQueue_(dev,family,0,&queue);heaps("开机");
 VkDescriptorSetLayoutBinding b[3]={{0,VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,TEXES,VK_SHADER_STAGE_ALL},{1,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,IMGS,VK_SHADER_STAGE_ALL},{2,VK_DESCRIPTOR_TYPE_SAMPLER,SMPS,VK_SHADER_STAGE_ALL}};const VkDescriptorBindingFlags u=VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT|VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT|VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT;const VkDescriptorBindingFlags bfl[3]={u,u,u};VkDescriptorSetLayoutBindingFlagsCreateInfo bf{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,0,3,bfl};VkDescriptorSetLayoutCreateInfo lc{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,&bf,VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT,3,b};OK(CreateDescriptorSetLayout_(dev,&lc,0,&big));
 VkDescriptorSetLayoutBinding a[4];for(uint32_t i=0;i<4;i++)a[i]={i,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,1,VK_SHADER_STAGE_ALL};VkDescriptorSetLayoutCreateInfo l2{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,0,0,4,a};OK(CreateDescriptorSetLayout_(dev,&l2,0,&argl));
 VkDescriptorPoolSize ps[4]={{VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,TEXES},{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,IMGS},{VK_DESCRIPTOR_TYPE_SAMPLER,SMPS},{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,4096}};VkDescriptorPoolCreateInfo pc{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,0,VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT,1025,4,ps};OK(CreateDescriptorPool_(dev,&pc,0,&pool));VkDescriptorSetAllocateInfo da{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,0,pool,1,&big};OK(AllocateDescriptorSets_(dev,&da,&bigset));
 if(const char *v=getenv("VKCHECK");v&&*v=='2'){VkBufferCreateInfo c{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};VkBuffer x;CreateBuffer_(dev,&c,0,&x);}      // 验尺子：故意造一块零字节的，查错层该叫
 const VkDescriptorSetLayout ls[2]={big,argl};VkPipelineLayoutCreateInfo pl{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,0,0,2,ls};OK(CreatePipelineLayout_(dev,&pl,0,&layout));VkSemaphoreTypeCreateInfo st{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO,0,VK_SEMAPHORE_TYPE_TIMELINE,0};VkSemaphoreCreateInfo sc{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,&st};OK(CreateSemaphore_(dev,&sc,0,&line));
 {const char *w=getenv("WALLS");tightWalls=w?!strcmp(w,"tight"):SYS_PHONE&&props.properties.vendorID==0x19e5;if(tightWalls)fprintf(stderr,"[显卡] 栅栏收紧：只等该等的\n");}
 const char *home=getenv("GAME_HOME");cacheAt=(home?string(home)+"/":string())+"pipes-"+(props.properties.vendorID==0x10de?"nv":props.properties.vendorID==0x8086?"intel":"x")+(getenv("PIPE_TAG")?string("-")+getenv("PIPE_TAG"):string())+".bin";loadPipes();recall(cacheAt.substr(0,cacheAt.size()-4)+".no",props.properties.driverVersion);if(home)ownRead(home);if(!SYS_PHONE&&home){/* 电脑上也一样：停过一回，下回起动记着每一步（2026-12-30 内测 某位玩家，日志说不出停在哪一道） */lostAt=string(home)+"/gpu-lost";if(!remove(lostAt.c_str())){crumbKeep=true;crumbing=true;fprintf(stderr,"[显卡] 上回半路停了，这回记着每一步\n");}}if(SYS_PHONE&&home){const string at=string(home)+"/gpu-lost";if(!remove(at.c_str())){crumbing=true;fprintf(stderr,"[显卡] 上回半路停了，这回记着每一步\n");}lostAt=at;elite=strstr(props.properties.deviceName,"Adreno (TM) 83")||strstr(props.properties.deviceName,"Adreno (TM) 82")||getenv("OLD8");old8=elite||strstr(props.properties.deviceName,"Adreno (TM) 8");if(elite||getenv("NO_COVE")){dodge=",floatHarbour,tenderWashV,harbourLapV,waterMesh,launch,";fprintf(stderr,"[显卡] 骁龙 8 至尊、8s 四代：港里小船那几道、海面网格、白浪不读海深图，用替身\n");}if(old8)crumbing=false,byWhom=true;if(getenv("GROUND"))grounded=true;if(getenv("CRUMB"))crumbing=true;ways(home);if(caged)fprintf(stderr,"[显卡] 按下标读缓冲，一律夹在缓冲里头%s\n",caged>1?"，夹到了就记一笔":"");if(way>0&&(props.properties.vendorID==0x13b5||getenv("FLAT"))){ownShut=true;ownWay=1;fprintf(stderr,"[捏船] 这台停过，先关着捏船：台子不出，捏过的照底船画，图纸都在\n");}}
 shapes=new std::map<string,std::vector<vector<uint32_t>>>;for(const string at:{string("bin/shapes.txt"),(home?string(home)+"/":string())+"shapes.txt"})if(FILE *f=fopen(at.c_str(),"r")){char b[600];while(fgets(b,sizeof b,f)){char *p=strtok(b," \n");if(!p)continue;auto &v=(*shapes)[p];vector<uint32_t> k;while(char *q=strtok(0," \n"))k.push_back(atoi(q));if(std::find(v.begin(),v.end(),k)==v.end())v.push_back(k);}fclose(f);}
 for(const char *w:{"ocean","duel"}){const string p=string("bin/")+w+".vk/";std::map<string,std::vector<vector<uint32_t>>> own;for(auto &e:*shapes)if(e.first.rfind(p,0)==0)own[string("bin/")+w+"_own.vk/"+e.first.substr(p.size())]=e.second;for(auto &e:own)for(auto &k:e.second){auto &v=(*shapes)[e.first];if(std::find(v.begin(),v.end(),k)==v.end())v.push_back(k);}}      // 捏船那份里同名的，派法和原来的一样：照抄，准备页里就编得掉（2026-12-30：漏了十六条，进了海才编，合计五秒多）
 fprintf(stderr,"[先译] 计算程序的尺寸账 %zu 样\n",shapes->size());
 std::thread(watchman).detach();theDev=[VDevice new];theDev->nm=[NSString stringWithUTF8String:props.properties.deviceName];theDev->arch=[MTLArchitecture new];theDev->arch->n=@"vulkan";const bool was=probing;probing=false;
 for(int i=0;i<3;i++){MTLTextureDescriptor *d=[MTLTextureDescriptor new];d.usage=MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite;d.pixelFormat=MTLPixelFormatRGBA8Unorm;d.textureType=i==2?MTLTextureType3D:i==1?MTLTextureType2DArray:MTLTextureType2D;blank[i]=(VTexture*)[theDev newTextureWithDescriptor:d];const uint32_t zero=0;[blank[i] replaceRegion:MTLRegionMake3D(0,0,0,1,1,1) mipmapLevel:0 withBytes:&zero bytesPerRow:4];if(sampled(blank[i])!=uint32_t(i+1))no("空贴图要占头三个格子");blank[3+i]=(VTexture*)[theDev newTextureWithDescriptor:d];stored(blank[3+i]);}probing=was;booted=true;
 guardLog=rawBuf(65536+4096,HV,HC,DL);memset(guardLog.m.p,0,65536+4096);
 atexit([]{ownRest();guards();if(getenv("SLOW"))for(auto &e:slow)fprintf(stderr,"[慢] %8.1f 毫秒 %6llu 回 %s\n",e.ns*1e-6,(unsigned long long)e.k,e.n);Hold l(gate);if(shapesNew)if(FILE *f=fopen((cacheAt.substr(0,cacheAt.rfind("pipes-"))+"shapes.txt").c_str(),"w")){for(auto &e:*shapes)for(auto &k:e.second){fprintf(f,"%s",e.first.c_str());for(auto x:k)fprintf(f," %u",x);fputc('\n',f);}fclose(f);}if(std::unique_lock<std::shared_mutex> q(cacheGate,std::try_to_lock);q)keepPipes();if(profile){vector<std::pair<double,string>> o;const double n=MAX(1,frames);double all=0;for(auto &e:costs)all+=e.second.first,o.push_back({e.second.first/n,std::to_string(e.second.second/n).substr(0,4)+" 回 "+e.first});o.push_back({all/n,"合计（每帧）"});std::sort(o.begin(),o.end());for(size_t i=o.size();i--;)fprintf(stderr,"[耗时] %8.3f 毫秒 %s\n",o[i].first,o[i].second.c_str());}});
}
// 替身自己的账：遥控 stat 时一起报，查漏用。收着的画布、等着还的不算在 currentAllocatedSize 里，要在这儿看
void mtl_tally(){size_t n=0,all=0,live=0,ch;{Hold l(slabGate);if(slabs)for(auto &e:*slabs)for(auto x:e.second){n++;all+=x->n;live+=x->live;}}size_t sp;{Hold l(slotGate);sp=spares.size();}{Hold l(poolGate);ch=chunks.size();}size_t id_;{Hold l(gate);id_=idle.size();}
 fprintf(stderr,"[账] 显存在用 %zu 兆，大块 %zu 个 %zu 兆装着 %zu 样，收着的画布 %zu 张 %zu 兆，等着还 %zu 兆，小块闲着 %zu、搬运闲着 %zu，大表用到 %u/%u，管线 %d 画 %d 算\n",held.load()>>20,n,all>>20,live,sp,spareBytes>>20,deadBytes.load()>>20,ch,id_,nextTex,nextImg,pipesR.load(),pipesC.load());}
extern "C" int gpu_unordered(void){return !ordered;}
id<MTLDevice> MTLCreateSystemDefaultDevice(void){static dispatch_once_t o;dispatch_once(&o,^{boot();});return theDev;}
extern "C" void probe_dump(const char *dir){                // 和 probe.mm 一样的次序、一样的文件名
 [NSFileManager.defaultManager createDirectoryAtPath:@(dir) withIntermediateDirectories:YES attributes:nil error:nil];probing=false;VQueue *q=[VQueue new];int i=-1;for(id r:*born){i++;@autoreleasepool{char p[600];
  if([r isKindOfClass:[VTexture class]]){VTexture *t=r;const Fmt f=fmt(t->pf);if(f.block>1||t->mode==MTLStorageModeMemoryless||t->samples>1)continue;const size_t row=t->w*f.bytes,img=row*t->h;id<MTLBuffer> o=[theDev newBufferWithLength:img*t->d*t->layers options:MTLResourceStorageModeShared];id<MTLCommandBuffer> c=[q commandBuffer];id<MTLBlitCommandEncoder> e=[c blitCommandEncoder];for(uint32_t k=0;k<t->layers;k++)[e copyFromTexture:t sourceSlice:k sourceLevel:0 sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(t->w,t->h,t->d) toBuffer:o destinationOffset:k*img*t->d destinationBytesPerRow:row destinationBytesPerImage:img];[e endEncoding];[c commit];[c waitUntilCompleted];snprintf(p,sizeof p,"%s/%04d-t%d-%dx%dx%dx%d.bin",dir,i,int(t->pf),t->w,t->h,t->d,t->layers);[[NSData dataWithBytes:o.contents length:o.length] writeToFile:@(p) atomically:NO];}
  else{VBuffer *b=r;id<MTLBuffer> o=[theDev newBufferWithLength:b->n options:MTLResourceStorageModeShared];id<MTLCommandBuffer> c=[q commandBuffer];id<MTLBlitCommandEncoder> e=[c blitCommandEncoder];[e copyFromBuffer:b sourceOffset:0 toBuffer:o destinationOffset:0 size:b->n&~size_t(3)];[e endEncoding];[c commit];[c waitUntilCompleted];snprintf(p,sizeof p,"%s/%04d-b-%d.bin",dir,i,int(b->n));[[NSData dataWithBytes:o.contents length:o.length] writeToFile:@(p) atomically:NO];}}}
}

#ifdef PORT_GAME
void kit_await(id<MTLRenderPipelineState> p){hang_on((VRender*)p);}      // 等这条画法编好
bool kit_done(uint64_t batch){uint64_t v=0;GetSemaphoreCounterValue_(dev,line,&v);return v>=batch;}
uint64_t kit_batch(id<MTLCommandBuffer> c){return ((VCmd*)c)->value;}
#endif
// ---------- 系统的高斯模糊 ----------
#include "inc/MetalPerformanceShaders/MetalPerformanceShaders.h"
@implementation MPSImageGaussianBlur{float g;id<MTLTexture> mid;id<MTLBuffer> kern;int r;} @synthesize edgeMode;
-(instancetype)initWithDevice:(id<MTLDevice>)d sigma:(float)s{g=s;r=MAX(1,MIN(127,int(ceilf(s*3.3f))));vector<float> k(r+1);float all=0;for(int i=0;i<=r;i++)all+=(i?2:1)*(k[i]=expf(-.5f*i*i/(s*s)));for(float &x:k)x/=all;kern=[d newBufferWithBytes:k.data() length:k.size()*4 options:MTLResourceStorageModeShared];return self;}-(float)sigma{return g;}
-(void)encodeToCommandBuffer:(id<MTLCommandBuffer>)c sourceTexture:(id<MTLTexture>)a destinationTexture:(id<MTLTexture>)b{
 static id<MTLRenderPipelineState> no_;(void)no_;static std::map<std::pair<int,int>,id<MTLRenderPipelineState>> *ps=new std::map<std::pair<int,int>,id<MTLRenderPipelineState>>;static id<MTLLibrary> lib;static std::mutex gate_;id<MTLDevice> d=(id<MTLDevice>)theDev;
 id<MTLRenderPipelineState> p;{Hold l(gate_);if(!lib)lib=[d newLibraryWithURL:[NSURL fileURLWithPath:@(getenv("KIT_LIB")?:"bin/kit.metallib")] error:nil];auto &e=(*ps)[{int(b.pixelFormat),0}];if(!e){MTLRenderPipelineDescriptor *q=[MTLRenderPipelineDescriptor new];q.vertexFunction=[lib newFunctionWithName:@"wideV"];q.fragmentFunction=[lib newFunctionWithName:@"blurF"];q.colorAttachments[0].pixelFormat=b.pixelFormat;e=[d newRenderPipelineStateWithDescriptor:q error:nil];}p=e;}
 if(!mid||mid.width!=a.width||mid.height!=a.height||mid.pixelFormat!=b.pixelFormat){MTLTextureDescriptor *t=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:b.pixelFormat width:a.width height:a.height mipmapped:NO];t.usage=MTLTextureUsageShaderRead|MTLTextureUsageRenderTarget;t.storageMode=MTLStorageModePrivate;mid=[d newTextureWithDescriptor:t];}
 for(int i=0;i<2;i++){MTLRenderPassDescriptor *q=[MTLRenderPassDescriptor renderPassDescriptor];q.colorAttachments[0].texture=i?b:mid;q.colorAttachments[0].loadAction=MTLLoadActionDontCare;q.colorAttachments[0].storeAction=MTLStoreActionStore;id<MTLRenderCommandEncoder> e=[c renderCommandEncoderWithDescriptor:q];[e setRenderPipelineState:p];const int w[4]={i?0:1,i?1:0,r,int(edgeMode)};[e setFragmentBytes:w length:16 atIndex:0];[e setFragmentBuffer:kern offset:0 atIndex:1];[e setFragmentTexture:i?mid:a atIndex:0];[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];[e endEncoding];}
}
@end

bool pipe_try(id p,int n){const uint32_t tg[31]={};return [(VCompute*)p for:MTLSizeMake(n,n,1) mem:tg]!=0;}

// 城街、广场一处景一份的那些，趁头一次打开也都编好、存进缓存。编完就扔，用到时照缓存几毫秒就有
void kit_own_all(){for(NSString *t in @[@"north",@"plaza"]){const string d=string("../../towns/assets/shaders/")+t.UTF8String+".vk/own";DIR *h=opendir(d.c_str());if(!h)continue;while(struct dirent *w=readdir(h)){if(w->d_name[0]=='.')continue;const string at=d+"/"+w->d_name;NSString *n=[t isEqualToString:@"plaza"]?@"praca":t;crew().give([at,n]{VLibrary *l=openLib(at);if(!l)return;id<MTLFunction> f=[l newFunctionWithName:n];VCompute *c=[VCompute new];c->f=(VFunction*)f;c->key=at;vector<uint32_t> k{16,16,1};bool poor=false;if(VkPipeline p=[c build:k poor:&poor])DestroyPipeline_(dev,p,0);},30000);}closedir(h);}}
void pipe_wait(id p){VRender *r=(VRender*)p;hang_on(r);}
