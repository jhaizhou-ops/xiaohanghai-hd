// mtl.mm 里只属于 Windows 的那一份。手机的在 port/android/mtl_and.inc，两边同名
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <vulkan/vulkan_win32.h>
#include <algorithm>
#define SYS_SURFACE "VK_KHR_win32_surface"
#define SYS_FAMILY MTLGPUFamilyMac2
#define SPARE_MOST (768u<<20)      // 拆下来的画布收多少重用，见 mtl.mm
#define DEAD_MOST (1u<<30)
#define SYS_PHONE 0
#define SYS_GLASS MTLPixelFormatBGRA8Unorm
static void sys_sorry();static std::string sys_short(VkPhysicalDevice g,PFN_vkGetPhysicalDeviceFeatures2 feat,const char *name);      // 在末尾
static void *sys_base(){return GetModuleHandleW(0);}static int sys_stack(void **t,int n){return RtlCaptureStackBackTrace(2,n,t,0);}
static void sys_low(){SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);}static void sys_swap(const char *a,const char *b){MoveFileExA(a,b,MOVEFILE_REPLACE_EXISTING);}
// 独立显卡用：要一块系统帮着记“哪几页写过”的内存
// 系统一共还能许诺多少内存、我们要了多少：显卡和内存两头同时要不到，多半是这个满了
static std::string sys_promised(){MEMORYSTATUSEX m{};m.dwLength=sizeof m;GlobalMemoryStatusEx(&m);PROCESS_MEMORY_COUNTERS_EX p{};p.cb=sizeof p;K32GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&p,sizeof p);char t[200];snprintf(t,sizeof t,"内存 %zu 兆，空着 %zu；系统最多许诺 %zu，还剩 %zu；我们要了 %zu，真占 %zu",size_t(m.ullTotalPhys>>20),size_t(m.ullAvailPhys>>20),size_t(m.ullTotalPageFile>>20),size_t(m.ullAvailPageFile>>20),size_t(p.PrivateUsage>>20),size_t(p.WorkingSetSize>>20));return t;}
static void *sys_watch(size_t n){return VirtualAlloc(0,(n+4095)&~size_t(4095),MEM_RESERVE|MEM_COMMIT|MEM_WRITE_WATCH,PAGE_READWRITE);}static void sys_unwatch(void *p){VirtualFree(p,0,MEM_RELEASE);}
static bool sys_dirty(void *p,size_t n,void **pages,size_t *k){ULONG g;ULONG_PTR m=*k;const bool ok=!GetWriteWatch(WRITE_WATCH_FLAG_RESET,p,(n+4095)&~size_t(4095),pages,&m,&g);*k=m;return ok;}
static size_t sys_readable(const void *p,size_t n){size_t k=0;while(k<n){MEMORY_BASIC_INFORMATION m;if(!VirtualQuery((const char*)p+k,&m,sizeof m)||m.State!=MEM_COMMIT||m.Protect&(PAGE_NOACCESS|PAGE_GUARD))break;k=(const char*)m.BaseAddress+m.RegionSize-(const char*)p;}return std::min(k,n);}
// 查错时用：加载器见是管理员会话就不看 VK_LAYER_PATH。只在本进程里，把它问权限的那个调用换成“问不到”
static BOOL WINAPI dunno(HANDLE,int,void*,DWORD,DWORD*){return FALSE;}
static void deaf(HMODULE h){auto b=(char*)h;auto nt=(IMAGE_NT_HEADERS64*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew);auto d=(IMAGE_IMPORT_DESCRIPTOR*)(b+nt->OptionalHeader.DataDirectory[1].VirtualAddress);
 for(;d->Name;d++){auto n=(IMAGE_THUNK_DATA64*)(b+d->OriginalFirstThunk);for(auto t=(IMAGE_THUNK_DATA64*)(b+d->FirstThunk);t->u1.Function;t++,n++)if(!(n->u1.Ordinal>>63)&&!strcmp(((IMAGE_IMPORT_BY_NAME*)(b+n->u1.AddressOfData))->Name,"GetTokenInformation")){DWORD o;VirtualProtect(t,8,PAGE_READWRITE,&o);t->u1.Function=(ULONGLONG)dunno;VirtualProtect(t,8,o,&o);}}}
static PFN_vkGetInstanceProcAddr sys_vulkan(){if(getenv("NO_VULKAN"))return 0;HMODULE h=LoadLibraryA("vulkan-1.dll");if(!h)return 0;if(getenv("VKCHECK")||getenv("VK_ICD_FILENAMES"))deaf(h);return (PFN_vkGetInstanceProcAddr)GetProcAddress(h,"vkGetInstanceProcAddr");}
// 英伟达的显卡这会儿跑在哪一档：nvml.dll 是驱动自带的，只读，不用管理员。读不到就是空
static std::string sys_gears(void){
 struct Use{unsigned gpu,mem;};static HMODULE m=LoadLibraryExW(L"nvml.dll",0,LOAD_LIBRARY_SEARCH_SYSTEM32);static void *h=0;static int(*clock)(void*,int,unsigned*),(*state)(void*,int*),(*use)(void*,Use*),(*watt)(void*,unsigned*);static bool once;
 if(!once){once=true;auto f=[](const char *n){return m?GetProcAddress(m,n):nullptr;};auto init=(int(*)())f("nvmlInit_v2");auto at=(int(*)(unsigned,void**))f("nvmlDeviceGetHandleByIndex_v2");(FARPROC&)clock=f("nvmlDeviceGetClockInfo");(FARPROC&)state=f("nvmlDeviceGetPerformanceState");(FARPROC&)use=f("nvmlDeviceGetUtilizationRates");(FARPROC&)watt=f("nvmlDeviceGetPowerUsage");if(!init||!at||!clock||!state||!use||!watt||init()||at(0,&h))h=0;}
 if(!h)return "";unsigned c=0,g=0,w=0;int p=-1;Use u{};clock(h,1,&c);clock(h,2,&g);state(h,&p);use(h,&u);watt(h,&w);char b[160];snprintf(b,160,"P%d，核 %u 兆赫，显存 %u 兆赫，忙 %u%%，%.0f 瓦",p,c,g,u.gpu,w/1000.);return b;}
// 屏上这会儿实际是什么：把自己窗口那一块照下来缩成 32×18，回平均和最亮（0–255）。只算两个数，图不留。窗口不在最前、被挡着、缩起来了，就说看不了
static const char *sys_seen(void *win,int *mean,int *top){
 HWND h=(HWND)win,root=GetAncestor(h,GA_ROOT);RECT r;if(!IsWindowVisible(root)||IsIconic(root)||!GetClientRect(h,&r)||r.right<64||r.bottom<36)return "窗口没露出来";POINT o{0,0};ClientToScreen(h,&o);static const bool any=getenv("GLANCE_ANY")!=0;if(!any&&GetForegroundWindow()!=root)return "窗口不在最前头";
 if(!any)for(int i=0;i<5;i++){const POINT p{o.x+r.right*(i==4?50:i&1?85:15)/100,o.y+r.bottom*(i==4?50:i&2?85:15)/100};if(GetAncestor(WindowFromPoint(p),GA_ROOT)!=root)return "窗口被挡着";}
 HDC d=GetDC(0),m=CreateCompatibleDC(d);BITMAPINFO b{};b.bmiHeader={sizeof b.bmiHeader,32,-18,1,32,BI_RGB};void *px=0;HBITMAP q=CreateDIBSection(d,&b,DIB_RGB_COLORS,&px,0,0);const char *why=0;if(!d||!m||!q)why="照不下来";else{SelectObject(m,q);SetStretchBltMode(m,HALFTONE);SetBrushOrgEx(m,0,0,0);if(!StretchBlt(m,0,0,32,18,d,o.x,o.y,r.right,r.bottom,SRCCOPY))why="照不下来";GdiFlush();if(!why){auto p=(const uint8_t*)px;int sum=0;*top=0;for(int i=0;i<32*18;i++,p+=4){const int l=(p[0]*29+p[1]*150+p[2]*77)>>8;sum+=l;*top=std::max(*top,l);}*mean=sum/(32*18);}}
 DeleteDC(m);if(q)DeleteObject(q);if(d)ReleaseDC(0,d);return why;}
// 不经显卡上屏：画好的一张已经在内存里，照老办法贴到窗口上，跟着桌面的节拍
static void sys_paste(void *win,int w,int h,const void *px){HWND q=(HWND)win;if(HDC d=GetDC(q)){BITMAPINFO b{};b.bmiHeader={sizeof b.bmiHeader,w,-h,1,32,BI_RGB};SetDIBitsToDevice(d,0,0,w,h,0,0,0,h,px,&b,DIB_RGB_COLORS);GdiFlush();ReleaseDC(q,d);}static auto beat=(HRESULT(WINAPI*)())GetProcAddress(LoadLibraryW(L"dwmapi.dll"),"DwmFlush");if(!beat||beat()<0)Sleep(15);}
static VkResult sys_surface(VkInstance i,void *win,VkSurfaceKHR *s){VkWin32SurfaceCreateInfoKHR c{VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR,0,0,GetModuleHandleW(0),(HWND)win};auto f=(PFN_vkCreateWin32SurfaceKHR)sys_vulkan()(i,"vkCreateWin32SurfaceKHR");return f?f(i,&c,0,s):VK_ERROR_EXTENSION_NOT_PRESENT;}
// 开机挑显卡时用的小窗口，不露面；屏幕各接在哪块显卡上
static void *sys_trial(){return CreateWindowExW(0,L"STATIC",L"",WS_POPUP,0,0,64,64,0,0,GetModuleHandleW(0),0);}static void sys_untrial(void *w){DestroyWindow((HWND)w);}
// 装着哪几块显卡、各是哪版驱动：从系统登记里抄，不碰驱动本身
static std::string sys_adapters(){std::string s;for(int i=0;i<24;i++){wchar_t k[140],v[2][200]={};swprintf(k,140,L"SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\%04d",i);const wchar_t *n[2]={L"DriverDesc",L"DriverVersion"};for(int j=0;j<2;j++){DWORD z=sizeof v[j]-2;RegGetValueW(HKEY_LOCAL_MACHINE,k,n[j],RRF_RT_REG_SZ,0,v[j],&z);char b[400]="";WideCharToMultiByte(CP_UTF8,0,v[j],-1,b,400,0,0);if(*b)s+=std::string(b)+" ";}}return s;}
static void sys_screens(){DISPLAY_DEVICEW d{sizeof d};for(DWORD i=0;EnumDisplayDevicesW(0,i,&d,0);i++)if(d.StateFlags&DISPLAY_DEVICE_ATTACHED_TO_DESKTOP){char n[300]="";WideCharToMultiByte(CP_UTF8,0,d.DeviceString,-1,n,300,0,0);fprintf(stderr,"[显卡] 屏幕 %lu%s 接在 %s\n",i+1,d.StateFlags&DISPLAY_DEVICE_PRIMARY_DEVICE?"（主屏）":"",n);}}
static size_t sys_free(){MEMORYSTATUSEX m{sizeof m};return GlobalMemoryStatusEx(&m)?std::min(m.ullAvailPhys,m.ullAvailPageFile):0;}      // 还能要多少内存
static bool sys_there(const char *p){wchar_t w[2048];return MultiByteToWideChar(CP_UTF8,0,p,-1,w,2048)&&GetFileAttributesW(w)!=INVALID_FILE_ATTRIBUTES;}static unsigned long sys_thread(){return GetCurrentThreadId();}
struct Trial{Trial(const std::string&){}};      // 手机上记着正在编哪一条（mtl_and.inc），电脑上就地兜得住，用不着
// 驱动里崩了接得住（port/win/apple.c 的 w_guarded），回出事的编号，没事是 0。sys_fault：走查，在系统的库里真崩一下
extern "C" unsigned long w_guarded(void(*f)(void*),void *x);template<class F>static unsigned long sys_guard(F f){return w_guarded([](void *x){(*(F*)x)();},&f);}static void sys_fault(){static size_t(*volatile len)(const char*)=(size_t(*)(const char*))GetProcAddress(GetModuleHandleA("ntdll.dll"),"strlen");len((const char*)0x10);}
// ---------- 开机没起来，跟玩家说哪一句 ----------
// 只有更新驱动真管用的时候才叫人去更新（作者 2026-12-27，内测 某位玩家）。凭显卡自己报的定：游戏少不得半精度，那是硬件带的，驱动给不了。
//   版本够、没有半精度，或者驱动旧、明说没有 → 显卡太老，更新也没用。驱动旧、说有半精度 → 更新管用。
//   驱动旧得连有没有都说不出，或者一块都没报（没装驱动、装的是残缺的） → 看不出，把条件说给玩家自己对。显卡够格还是没起来 → 不赖驱动，请 TA 发日志。
// FAKE_CARD=版本.次,半精度（1 有、0 没有、? 没说）：自检时把每块显卡当成这样，走查用；NO_VULKAN=1：装作没有 Vulkan。停在这一步，走查配 NO_HALF=R 或 NO_FEAT=dynamicRendering
void (*sys_say)(const wchar_t*,bool,const wchar_t*);                         // 弹框，start.mm 给。第二个：带“把日志发给我们”；第三个：点“是”去哪一页，没有就空着
enum{SORRY_OLD,SORRY_DRIVER,SORRY_UNSURE,SORRY_OURS,SORRY_OTHER};
// 画法离不开的能力：1313 条着色器每一条都用 64 位整数，三百多条用 8 位整数，字、小人、群战要 8 位、16 位的存取。缺一样就有东西画不出来，2023 年以前的英特尔驱动缺第一样，整屏是黑的、只有声音（2026-12-28 内测 某位玩家）。
// 这几样显卡都有，是驱动没报，更新就好。没写在这儿的都有替代或者没有着色器用（mtl.mm 的 need）。OLD_DRIVER=名字：装作这块卡缺第一样，走查用
static std::string sys_short(VkPhysicalDevice g,PFN_vkGetPhysicalDeviceFeatures2 feat,const char *name){
 VkPhysicalDeviceVulkan12Features b{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};VkPhysicalDeviceVulkan11Features a{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,&b};VkPhysicalDeviceFeatures2 f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,&a};feat(g,&f);
 if(const char *o=getenv("OLD_DRIVER");o&&strstr(name,o))f.features.shaderInt64=0;std::string s;auto need=[&](VkBool32 has,const char *n){if(!has)s+=(s.empty()?"":" ")+std::string(n);};
 need(f.features.shaderInt64,"shaderInt64");need(f.features.shaderInt16,"shaderInt16");need(b.shaderInt8,"shaderInt8");need(a.storageBuffer16BitAccess,"storageBuffer16BitAccess");need(b.storageBuffer8BitAccess,"storageBuffer8BitAccess");need(f.features.shaderClipDistance,"shaderClipDistance");need(b.bufferDeviceAddress,"bufferDeviceAddress");need(b.runtimeDescriptorArray,"runtimeDescriptorArray");need(f.features.shaderStorageImageWriteWithoutFormat,"shaderStorageImageWriteWithoutFormat");
 if(!s.empty())fprintf(stderr,"[显卡] %s 的驱动缺画法离不开的：%s\n",name,s.c_str());return s;}
static int sorry_why(std::string &cards,std::string &pick,uint32_t &maker,bool &others){                     // cards：显卡叫什么，几块就几行
 int why=SORRY_UNSURE;bool any=false;auto rank=[](int w){return w==SORRY_OURS?3:w==SORRY_DRIVER?2:w==SORRY_UNSURE||w==SORRY_OTHER?1:0;};
 auto gi=sys_vulkan();auto make=gi?(PFN_vkCreateInstance)gi(0,"vkCreateInstance"):nullptr;VkInstance in=0;VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO,0,"sea",1,"port",1,VK_API_VERSION_1_3};VkInstanceCreateInfo ic{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,0,0,&ai};
 if(make&&make(&ic,0,&in)>=0){auto list=(PFN_vkEnumeratePhysicalDevices)gi(in,"vkEnumeratePhysicalDevices");auto prop=(PFN_vkGetPhysicalDeviceProperties)gi(in,"vkGetPhysicalDeviceProperties");auto exts=(PFN_vkEnumerateDeviceExtensionProperties)gi(in,"vkEnumerateDeviceExtensionProperties");auto feat=(PFN_vkGetPhysicalDeviceFeatures2)gi(in,"vkGetPhysicalDeviceFeatures2");
  uint32_t n=8;VkPhysicalDevice all[8];if(!list||!prop||!exts||list(in,&n,all)<0)n=0;
  for(uint32_t i=0;i<n;i++){VkPhysicalDeviceProperties p;prop(all[i],&p);if(p.deviceType==VK_PHYSICAL_DEVICE_TYPE_CPU||strstr(p.deviceName,"Microsoft Direct3D12"))continue;      // 拿处理器装的、微软拿别的接口转的，都不是真显卡
   uint32_t v=p.apiVersion;uint32_t m=0;exts(all[i],0,&m,0);std::vector<VkExtensionProperties> x(m);exts(all[i],0,&m,x.data());int half=-1;      // -1：没说
   if(feat&&v>=VK_API_VERSION_1_1&&(v>=VK_API_VERSION_1_2||std::any_of(x.begin(),x.end(),[](auto &e){return !strcmp(e.extensionName,"VK_KHR_shader_float16_int8");}))){VkPhysicalDeviceShaderFloat16Int8Features h{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES};VkPhysicalDeviceFeatures2 q{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,&h};feat(all[i],&q);half=h.shaderFloat16;}
   if(const char *o=getenv("NO_HALF");o&&!getenv("FAKE_CARD")&&strstr(p.deviceName,o))half=0;      // 走查：只让一块太老
   bool known=p.vendorID==0x10de||p.vendorID==0x1002||p.vendorID==0x1022||p.vendorID==0x8086;if(const char *f=getenv("FAKE_CARD")){int a=1,b=3;char c='1',k='1';sscanf(f,"%d.%d,%c,%c",&a,&b,&c,&k);known&=k!='0';v=VK_MAKE_API_VERSION(0,a,b,0);half=c=='?'?-1:c-'0';}
   /* 别家的显卡（国产的几种）：三家的“更新驱动就行”“太老了”都套不上，照驱动自己报的版本说 */const int w=!known&&v<VK_API_VERSION_1_3?SORRY_OTHER:half==0?SORRY_OLD:half<0?SORRY_UNSURE:v>=VK_API_VERSION_1_3&&(!feat||sys_short(all[i],feat,p.deviceName).empty())?SORRY_OURS:SORRY_DRIVER;fprintf(stderr,"[显卡] 自检：%s，Vulkan %u.%u，半精度 %s\n",p.deviceName,VK_API_VERSION_MAJOR(v),VK_API_VERSION_MINOR(v),half<0?"没说":half?"有":"没有");
   cards+=(cards.empty()?"":"、")+std::string(p.deviceName);if(!any||rank(w)>rank(why))why=w,pick=p.deviceName,maker=p.vendorID;others|=w==SORRY_OLD;any=true;}}
 if(!any){DISPLAY_DEVICEW d{sizeof d};for(DWORD i=0;EnumDisplayDevicesW(0,i,&d,0);i++){char s[400]="";WideCharToMultiByte(CP_UTF8,0,d.DeviceString,-1,s,400,0,0);if(*s&&!wcsncmp(d.DeviceID,L"PCI",3)&&cards.find(s)==cards.npos)cards+=(cards.empty()?"":"、")+std::string(s);}fprintf(stderr,"[显卡] 自检：一块能用 Vulkan 的都没有，系统里装着 %s\n",cards.c_str());}
 return why;}
static void sys_sorry(){
 static std::atomic<bool> once;if(once.exchange(true))return;std::string cards,pick;uint32_t maker=0;bool others=false;int why=SORRY_UNSURE;if(sys_guard([&]{why=sorry_why(cards,pick,maker,others);}))why=SORRY_OURS,fprintf(stderr,"[显卡] 自检的时候驱动崩了\n");
 wchar_t w[1600]=L"";MultiByteToWideChar(CP_UTF8,0,cards.empty()?"没认出来":cards.c_str(),-1,w,1600);const std::wstring own=L"\n\n电脑上的显卡："+std::wstring(w)+L"\n",want=L"英伟达 GTX 16 系列以后的，AMD Vega、RX 5000 以后的，英特尔 6 代酷睿以后的核显";
 const wchar_t *firm=maker==0x10de?L"英伟达":maker==0x8086?L"英特尔":L" AMD ",*page=why!=SORRY_DRIVER?nullptr:maker==0x10de?L"https://www.nvidia.cn/drivers/":maker==0x8086?L"https://www.intel.cn/content/www/cn/zh/download-center/home.html":maker==0x1002||maker==0x1022?L"https://www.amd.com/zh-cn/support/download/drivers.html":nullptr;
 wchar_t q[400]=L"";MultiByteToWideChar(CP_UTF8,0,pick.c_str(),-1,q,400);const std::wstring wide=q;      // 几块显卡时说清是哪一块：框按最够格的那块说话，不写名字，玩家会去更新另一块（2026-12-28 内测 某位玩家，MX350 多半带着英特尔核显）
 const std::wstring say=why==SORRY_OTHER?L"这块显卡的驱动没有游戏要用的 Vulkan 1.3，眼下跑不了。"+own+L"\n厂家要是出了带 Vulkan 1.3 的新驱动，装上再试。":why==SORRY_OLD?L"这台电脑的显卡太老，跑不了这个游戏，更新驱动也没有用。"+own+L"游戏要的显卡："+want+L"。":
  why==SORRY_DRIVER?L"显卡驱动太旧，画不出来：请更新显卡驱动再开。"+own+(others?L"能跑游戏的是 "+wide+L"，要更新的是它的驱动。太老的那块，更新了也用不上。":L"显卡是够用的，要更新的是 "+wide+L" 的驱动。")+(page?std::wstring(L"\n\n点“是”，打开")+firm+L"的驱动下载页；点“否”，退出。":L"请到显卡或电脑厂家的官网下载最新的驱动。"):
  why==SORRY_UNSURE?L"显卡驱动太旧，或者没有装全，游戏打不开。"+own+L"\n如果显卡是"+want+L"，请到显卡或电脑厂家的官网，下载最新的显卡驱动装上，再打开游戏。\n比这些更老的显卡，更新驱动也跑不了。":
  L"游戏没能用上这台电脑的显卡，这回打不开。"+own+L"显卡是够用的，毛病出在哪还不知道。\n\n请重启电脑，再打开一次。还是不行，就点“确定”，把日志发给我们，我们来查。";
 if(sys_say)sys_say(say.c_str(),why==SORRY_OURS,page);else if(!getenv("REMOTE"))MessageBoxW(0,say.c_str(),L"小航海时代",MB_ICONERROR);}
