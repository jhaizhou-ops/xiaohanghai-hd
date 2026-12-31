// 遥控：给走查和录像用。带 REMOTE=文件 打开时，隔一会儿看一眼那个文件，有就照着做完并删掉。鼠标键盘给窗口发真消息，走的和玩家的一样；坐标是窗口里的几分之几，左上角起
// click x y ｜ down/move/up x y ｜ drag x0 y0 x1 y1 秒 ｜ wheel 格 x y ｜ key 键码 [按几秒] ｜ text 字 ｜ wait 秒 ｜ shot 文件 ｜ rec 文件 每几张 ｜ size 宽 高 ｜ stat ｜ quit
#include "kit.h"
extern "C" int display_full(void);
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#endif
#include <fstream>
#include <sstream>
#include <functional>
#include <map>
#include <unordered_map>
#include <algorithm>
#include <objc/runtime.h>
#include <mutex>
#include <vector>
#include <thread>
#include "stage.h"
extern "C" void stage_reel(const char*,int);extern "C" void sony_fake(unsigned,int,const char*);
std::atomic<int> remote_frames{0};static std::mutex gate;static std::string want;
bool remote_asked(){std::lock_guard<std::mutex> l(gate);return !want.empty();}
bool remote_want(std::string &to){std::lock_guard<std::mutex> l(gate);if(want.empty())return false;to=want;want.clear();return true;}      // 合成那边每张问一回
#ifdef _WIN32
extern "C" void w_threads(void);extern "C" void w_prof(double,const char*);      // 各条线程眼下停在哪儿
static HWND win;
static LPARAM at(double x,double y){RECT r;GetClientRect(win,&r);return MAKELPARAM(int(x*r.right),int(y*r.bottom));}
static void say(UINT m,WPARAM a,LPARAM b){PostMessageW(win,m,a,b);}
static bool sys_one(const std::string &k,std::istringstream &s){double a=0,b=0,c=0,d=0,e=0;
 if(k=="click"){s>>a>>b;say(WM_MOUSEMOVE,0,at(a,b));stage_until(stage_now()+.03);say(WM_LBUTTONDOWN,MK_LBUTTON,at(a,b));stage_until(stage_now()+.09);say(WM_LBUTTONUP,0,at(a,b));}
 else if(k=="right"){s>>a>>b;say(WM_RBUTTONDOWN,MK_RBUTTON,at(a,b));stage_until(stage_now()+.09);say(WM_RBUTTONUP,0,at(a,b));}      // 点右键：退一层
 else if(k=="down"){s>>a>>b;say(WM_LBUTTONDOWN,MK_LBUTTON,at(a,b));}else if(k=="up"){s>>a>>b;say(WM_LBUTTONUP,0,at(a,b));}else if(k=="move"){s>>a>>b;say(WM_MOUSEMOVE,0,at(a,b));}
 else if(k=="drag"){s>>a>>b>>c>>d>>e;say(WM_LBUTTONDOWN,MK_LBUTTON,at(a,b));const double t0=stage_now();for(double t;(t=(stage_now()-t0)/std::max(.05,e))<1;stage_until(stage_now()+.012))say(WM_MOUSEMOVE,MK_LBUTTON,at(a+(c-a)*t,b+(d-b)*t));say(WM_MOUSEMOVE,MK_LBUTTON,at(c,d));say(WM_LBUTTONUP,0,at(c,d));}
 else if(k=="turn"){s>>a>>b>>c>>d>>e;say(WM_RBUTTONDOWN,MK_RBUTTON,at(a,b));const double t0=stage_now();for(double t;(t=(stage_now()-t0)/std::max(.05,e))<1;stage_until(stage_now()+.012))say(WM_MOUSEMOVE,MK_RBUTTON,at(a+(c-a)*t,b+(d-b)*t));say(WM_MOUSEMOVE,MK_RBUTTON,at(c,d));say(WM_RBUTTONUP,0,at(c,d));}      // turn 左 上 到左 到上 几秒：按住右键拖
 else if(k=="sony"){unsigned id=0;int wire=1;std::string hex;s>>std::hex>>id>>std::dec>>wire>>hex;sony_fake(id,wire,hex.c_str());}      // sony 产品号(十六进制) 1插线0蓝牙 报告：假的索尼手柄，见 sony_win.inc
 else if(k=="wheel"){s>>a>>b>>c;POINT p{};LPARAM q=at(b,c);p.x=short(LOWORD(q));p.y=short(HIWORD(q));ClientToScreen(win,&p);say(WM_MOUSEWHEEL,MAKEWPARAM(0,short(a*WHEEL_DELTA)),MAKELPARAM(p.x,p.y));}
 else if(k=="key"){s>>a>>b;const UINT v=UINT(a),c=MapVirtualKeyW(v,MAPVK_VK_TO_VSC);const bool ext=v>=VK_PRIOR&&v<=VK_DOWN;const LPARAM q=1|LPARAM(c)<<16|(ext?1<<24:0);say(WM_KEYDOWN,v,q);for(const double z=stage_now()+std::max(.06,b);stage_now()<z;)stage_until(z);/* 一回最多等一秒，要按多久就等几回 */say(WM_KEYUP,v,q|0xC0000000);}
 else if(k=="text"){std::string t;std::getline(s>>std::ws,t);NSString *n=@(t.c_str());for(NSUInteger i=0;i<n.length;i++)say(WM_CHAR,[n characterAtIndex:i],1);}
 else if(k=="size"){s>>a>>b;RECT r{0,0,LONG(a),LONG(b)};AdjustWindowRectEx(&r,GetWindowLongW(win,GWL_STYLE),0,0);SetWindowPos(win,0,0,0,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);}
 else if(k=="win"){RECT r,c;GetWindowRect(win,&r);GetClientRect(win,&c);WINDOWPLACEMENT p{sizeof p};GetWindowPlacement(win,&p);const RECT &n=p.rcNormalPosition;fprintf(stderr,"[窗] 外框 %ld,%ld %ldx%ld 里头 %ldx%ld 记的 %ld,%ld %ldx%ld 样子 %u 全屏 %d 说是全屏 %d 缩放 %.2f 系统缩放 %u\n",r.left,r.top,r.right-r.left,r.bottom-r.top,c.right,c.bottom,n.left,n.top,n.right-n.left,n.bottom-n.top,p.showCmd,!(GetWindowLongW(win,GWL_STYLE)&WS_CAPTION),display_full(),NSScreen.mainScreen.backingScaleFactor,GetDpiForWindow(win));}
 else if(k=="top"){s>>a;SetWindowPos(win,a?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);}      // top 1：量的那几秒浮在最上面
 else if(k=="put"){s>>a>>b>>c>>d;say(WM_ENTERSIZEMOVE,0,0);SetWindowPos(win,0,int(a),int(b),int(c),int(d),SWP_NOZORDER|SWP_NOACTIVATE);say(WM_EXITSIZEMOVE,0,0);}      // put 左 上 宽 高：外框，和人拖了一把一样
 else if(k=="alt"){s>>a;say(WM_SYSKEYDOWN,UINT(a),1|1<<29);stage_until(stage_now()+.06);say(WM_SYSKEYUP,UINT(a),1|1<<29|LPARAM(0xC0000000));}      // alt 13：按 Alt+回车
 else if(k=="crash"){s>>a;if(a>1){static size_t(*volatile len)(const char*)=strlen;static void (*volatile bad)()=[]{len((const char*)0x10);};if(a>2)dispatch_async(dispatch_get_main_queue(),^{bad();});else bad();}else if(a)dispatch_async(dispatch_get_main_queue(),^{*(volatile int*)0x10=1;});else *(volatile int*)0x10=1;}      // crash 2|3：崩在系统的库里（我们递了坏指针），3 在主线程。crash 0|1：故意崩，看记得全不全。1 崩在主线程
 else if(k=="zoom"){s>>a;ShowWindowAsync(win,a?SW_MAXIMIZE:SW_RESTORE);}
 else if(k=="dpi"){s>>a;RECT r;GetWindowRect(win,&r);const char *w=getenv("KIT_DPI");const double q=a/(w?atof(w):double(GetDpiForWindow(win)));static RECT t;t={r.left,r.top,LONG(r.left+(r.right-r.left)*q),LONG(r.top+(r.bottom-r.top)*q)};_putenv_s("KIT_DPI",std::to_string(int(a)).c_str());SendMessageW(win,WM_DPICHANGED,MAKEWPARAM(int(a),int(a)),LPARAM(&t));}      // dpi 144：当成挪到了缩放 150% 的屏上
 else if(k=="blink"){s>>a>>b;const bool desk=b;std::thread([a,desk]{HDC d=GetDC(win);std::vector<int> l;std::vector<double> at;int low=999;std::string grid;const double t0=stage_now();while(stage_now()-t0<a){RECT r;GetWindowRect(win,&r);const int w=r.right-r.left,h=r.bottom-r.top;HDC m=CreateCompatibleDC(d);BITMAPINFO i{{sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB}};uint8_t *px=0;HBITMAP b=CreateDIBSection(d,&i,0,(void**)&px,0,0);HGDIOBJ was=SelectObject(m,b);at.push_back(stage_now()-t0);if(desk){HWND o=WindowFromPoint({(r.left+r.right)/2,(r.top+r.bottom)/2});DWORD id=0;GetWindowThreadProcessId(o,&id);if(id==GetCurrentProcessId()){HDC g=GetDC(0);BitBlt(m,0,0,w,h,g,r.left,r.top,SRCCOPY|CAPTUREBLT);ReleaseDC(0,g);}else at.back()=-1;}else PrintWindow(win,m,2);GdiFlush();
   long v=0,n=0;for(int y=h/8;y<h*7/8;y+=h/40)for(int x=w/8;x<w*7/8;x+=w/60){const uint8_t *q=px+(size_t(y)*w+x)*4;v+=q[0]+q[1]+q[2];n+=3;}l.push_back(int(v/std::max(1l,n)));if(l.back()<low){low=l.back();grid="窗口 "+std::to_string(w)+"x"+std::to_string(h);for(int y=0;y<6;y++){grid+=" /";for(int x=0;x<12;x++){long q=0;for(int k=0;k<16;k++){const uint8_t *z=px+(size_t(h*(y*4+k/4)/24+h/48)*w+w*(x*4+k%4)/48+w/96)*4;q+=z[0]+z[1]+z[2];}grid+=" "+std::to_string(q/48);}}}SelectObject(m,was);DeleteObject(b);DeleteDC(m);}
  std::string z;for(size_t n=0;n<l.size();n++){char c[40];snprintf(c,40," %.2f:%d",at[n],l[n]);z+=c;}fprintf(stderr,"[闪] 看了 %zu 回，几秒:多亮%s\n",l.size(),z.c_str());fprintf(stderr,"[闪] 最暗那回各处：%s\n",grid.c_str());ReleaseDC(win,d);}).detach();}      // blink 秒：连着看游戏自己这扇窗亮不亮，切换时闪没闪黑。blink 秒 1：看屏幕上真显示的，只在最上面是我们自己时才取，别人的窗口盖着就记 -1、不取
 else if(k=="mini"){s>>a;ShowWindowAsync(win,SW_MINIMIZE);stage_until(stage_now()+a);ShowWindowAsync(win,SW_RESTORE);}      // 缩成图标几秒再放回来
 else if(k=="stat"){PROCESS_MEMORY_COUNTERS_EX m{};GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&m,sizeof m);const int f=remote_frames;const double t=stage_now();stage_until(t+.9);FILETIME c,x,y,z,y1,z1;GetProcessTimes(GetCurrentProcess(),&c,&x,&y,&z);extern std::atomic<double> gpu_busy;const int f0=remote_frames;const double g0=gpu_busy,t0=stage_now();stage_until(t0+.95);GetProcessTimes(GetCurrentProcess(),&c,&x,&y1,&z1);auto n=[](FILETIME a){return (double(a.dwHighDateTime)*4294967296.+a.dwLowDateTime)*1e-7;};const double w=stage_now()-t0;fprintf(stderr,"[量] 上屏 %.1f 张/秒，处理器 %.2f 核，要了 %.0f MB 内存、真占 %.0f MB，显存 %.0f MB，显卡整机每张 %.2f 毫秒\n",(remote_frames-f0)/w,(n(y1)-n(y)+n(z1)-n(z))/w,m.PrivateUsage/1e6,m.WorkingSetSize/1e6,MTLCreateSystemDefaultDevice().currentAllocatedSize/1e6,(gpu_busy-g0)*1e3/std::max(1,remote_frames-f0));extern void mtl_tally();mtl_tally();{size_t b[5]={},c[5]={};MEMORY_BASIC_INFORMATION i;for(char *p=0;VirtualQuery(p,&i,sizeof i)==sizeof i;p=(char*)i.BaseAddress+i.RegionSize)if(i.State==MEM_COMMIT&&i.Type==MEM_PRIVATE){const size_t z=i.RegionSize;const int k=z<1<<20?0:z<8<<20?1:z<64<<20?2:z<512u<<20?3:4;b[k]+=z;c[k]++;}DWORD h=0;GetProcessHandleCount(GetCurrentProcess(),&h);
  HANDLE hs[64];const DWORD nh=GetProcessHeaps(64,hs);size_t used=0,room=0;for(DWORD k=0;k<nh&&k<64;k++){HEAP_SUMMARY m{sizeof m};if(HeapSummary(hs[k],0,&m))used+=m.cbAllocated,room+=m.cbCommitted;}
  fprintf(stderr,"[账] 自己要的内存：一兆以下 %zu 块 %zu 兆，到八兆 %zu 块 %zu，到六十四兆 %zu 块 %zu，到半个 G %zu 块 %zu，更大 %zu 块 %zu；堆里在用 %zu 兆、占着 %zu 兆；句柄 %lu\n",c[0],b[0]>>20,c[1],b[1]>>20,c[2],b[2]>>20,c[3],b[3]>>20,c[4],b[4]>>20,used>>20,room>>20,h);}(void)f;}
 else if(k=="heap"){      // 和上一回 heap 比，堆里哪种大小的块变多了：查漏用。走一遍要停一下
  static std::map<size_t,std::pair<size_t,int>> was;std::map<size_t,std::pair<size_t,int>> now;HANDLE hs[64];const DWORD nh=GetProcessHeaps(64,hs);now[0]={};static std::unordered_map<void*,std::pair<long,long>> kinds;if(kinds.empty()){unsigned m=0;auto k=objc_copyClassList(&m);for(unsigned i=0;i<m;i++)kinds[(__bridge void*)k[i]]={0,0};}for(auto &x:kinds)x.second.first=x.second.second,x.second.second=0;
   for(DWORD q=0;q<nh&&q<64;q++){HeapLock(hs[q]);PROCESS_HEAP_ENTRY e{};struct Bin{size_t z,n;};static Bin bin[1<<16];static size_t nb;nb=0;static size_t key[1<<16];memset(key,0,sizeof key);memset(bin,0,sizeof bin);
   while(HeapWalk(hs[q],&e))if(e.wFlags&PROCESS_HEAP_ENTRY_BUSY){for(int o=0;o<=3&&size_t(o*8+8)<=e.cbData;o++){void *k=((void**)e.lpData)[o];auto it=kinds.find(k);if(it!=kinds.end()){it->second.second++;break;}}size_t h=e.cbData*11400714819323198485ull>>48;while(bin[h].n&&bin[h].z!=e.cbData)h=(h+1)&65535;bin[h].z=e.cbData;bin[h].n++;}HeapUnlock(hs[q]);for(auto &b:bin)if(b.n){auto &x=now[b.z];x.first+=b.n;}}
  std::vector<std::pair<long long,size_t>> up;for(auto &e:now){const long long d=(long long)e.second.first-(long long)(was.count(e.first)?was[e.first].first:0);up.push_back({d*(long long)e.first,e.first});}std::sort(up.rbegin(),up.rend());for(size_t i=0;i<up.size()&&i<24;i++)fprintf(stderr,"[堆] %zu 字节的，多了 %lld 块，共 %.1f 兆\n",up[i].second,up[i].first/(long long)std::max<size_t>(1,up[i].second),up[i].first/1048576.);was=std::move(now);
   size_t big=0;for(auto &e:was)if(e.first>1<<20)big+=e.first*e.second.first;fprintf(stderr,"[堆总] 一兆以上的共 %zu 兆；",big>>20);for(auto &x:kinds)if(x.second.second>20)fprintf(stderr,"%s=%ld ",class_getName((__bridge Class)x.first),x.second.second);fputc('\n',stderr);
   std::vector<std::pair<long,std::string>> more;for(auto &x:kinds)if(x.second.second-x.second.first>4)more.push_back({x.second.second-x.second.first,std::string(class_getName((__bridge Class)x.first))+" 共 "+std::to_string(x.second.second)});std::sort(more.rbegin(),more.rend());for(size_t i=0;i<more.size()&&i<24;i++)fprintf(stderr,"[堆] 多了 %ld 个 %s\n",more[i].first,more[i].second.c_str());}
 else if(k=="threads"){w_threads();}
 else if(k=="prof"){std::string f;s>>f>>a;w_prof(a,f.c_str());}      // prof 文件 几秒
 else if(k=="quit")say(WM_CLOSE,0,0);else return false;return true;}
static bool sys_take(const char *a,const char *b){return MoveFileExA(a,b,MOVEFILE_REPLACE_EXISTING);}static void sys_drop(const char *p){DeleteFileA(p);}
static bool sys_window(HWND w){if(win)return false;win=w;return true;}
#else
#include "../android/remote_and.inc"
#endif
bool (*remote_more)(const std::string&,std::istringstream&);      // 外壳自己加的几句（start.mm）
static void one(const std::string &l){std::istringstream s(l);std::string k;s>>k;double a=0,b=0,c=0,d=0,e=0;
 if(0);
 else if(k=="many"){s>>a>>b>>c;for(int i=0;i<int(b);i++){one("key "+std::to_string(int(a)));stage_until(stage_now()+std::max(.05,c));}}      // many 键码 几下 隔几秒
 else if(k=="wait"){s>>a;for(const double t=stage_now()+a;stage_now()<t;)stage_until(std::min(t,stage_now()+.9));}
 else if(k=="shot"){std::string f;s>>f;{std::lock_guard<std::mutex> g(gate);want=f;}for(int i=0;i<300;i++){{std::lock_guard<std::mutex> g(gate);if(want.empty())break;}stage_until(stage_now()+.01);}stage_until(stage_now()+.1);}
 else if(k=="album"){std::string f;s>>f>>a>>b;for(int i=0;i<int(b);i++){one("shot "+f+std::to_string(i));stage_until(stage_now()+.01);one("wait "+std::to_string(a));}}      // album 名字 隔几秒 几张
 else if(k=="rec"){std::string f;s>>f>>a;stage_reel(f.c_str(),std::max(1,int(a)));}
 else if(remote_more&&remote_more(k,s));
 else if(k.size()&&!sys_one(k,s))fprintf(stderr,"[遥控] 不认得 %s\n",l.c_str());
}
void remote_open(HWND w){const char *f=getenv("REMOTE");if(!f||!sys_window(w))return;std::string at=f;std::thread([at]{for(;;){std::string go=at+".go";if(sys_take(at.c_str(),go.c_str())){std::vector<std::string> L;{std::ifstream i(go);for(std::string l;std::getline(i,l);){while(l.size()&&(l.back()=='\r'||l.back()==' '))l.pop_back();L.push_back(l);}}sys_drop(go.c_str());for(auto &l:L)@autoreleasepool{fprintf(stderr,"[遥控] %s\n",l.c_str());one(l);}fprintf(stderr,"[遥控] 做完\n");}stage_until(stage_now()+.1);}}).detach();}
