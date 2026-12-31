// 内存不够。start.mm 引入。从前一声不响就退（内测 某位玩家，8 GB，一开标题就停；某位玩家，16 GB，进城时停）。
// 三层：开机看一眼够不够，不够先提醒，要开也让开；玩着快见底了先存一份；真要不到，弹框说清差多少再退。
// 数的是“系统还肯许诺多少”（内存加虚拟内存），不是空着的内存：Windows 许诺光了就要不到，哪怕还有空的。
// 5600：UHD 630、性能模式打仗时最多要过 5579 兆（2026-12-28 内测 某位玩家）。走查：MEM_LEFT=兆 装作只剩这么多，MEM_LEFT=@文件 从那个文件里现读
#include <new>
#include <psapi.h>
#define ROOM_NEED 5600
extern "C" size_t w_lack;extern "C" unsigned long long w_lackAt;extern "C" void (*w_ended)(void);extern "C" unsigned long long dm_fs_commit_count(void);
static std::atomic<double> roomSaved{-1};static void *roomSpare;
static size_t roomLeft(){if(const char *v=getenv("MEM_LEFT")){if(*v!='@')return atoi(v);std::ifstream f(v+1);size_t n=99999;f>>n;return n;}MEMORYSTATUSEX m{sizeof m};return GlobalMemoryStatusEx(&m)?size_t(m.ullAvailPageFile>>20):~size_t(0);}
static double roomClock(){return GetTickCount64()/1000.;}static size_t roomOurs(){PROCESS_MEMORY_COUNTERS_EX p{};p.cb=sizeof p;K32GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&p,sizeof p);return p.PrivateUsage>>20;}
static int roomTen(size_t mb){return int(mb*10/1024.+.5);}static std::wstring roomSay(int ten){wchar_t s[32];swprintf(s,32,L"%d.%d GB",ten/10,ten%10);return s;}static std::wstring roomGB(size_t mb){return roomSay(roomTen(mb));}static std::wstring roomLess(size_t a,size_t b){return roomSay(std::max(1,roomTen(a)-roomTen(b)));}      // 差多少：先各自取到一位小数再减，玩家自己减得出来
static std::atomic<bool> roomPlay;static bool roomIn(){CoreTitle t;core_title(&t);CoreBooks b{};core_books(&b);return !t.up&&b.life;}      // 进了游戏：读过一份账，又不在标题上。要等锁，只许平时问；崩的时候看 roomPlay
static const wchar_t *const ROOM_HOW=L"先关掉别的程序。还不够，就把虚拟内存交给系统管：在打开的那一页点“高级”，再点虚拟内存的“更改”，勾上“自动管理所有驱动器的分页文件大小”，然后重启电脑。";
// 点“是”打开系统自己的“性能选项”，虚拟内存在它的“高级”那一页。改不改、怎么改都是玩家的事
static bool roomAsk(const std::wstring &say){fprintf(stderr,"[弹框] %s\n",u8(fs::path(say)).c_str());fflush(stderr);if(getenv("REMOTE")&&!getenv("BRING"))return false;
 const bool yes=MessageBoxW(0,say.c_str(),L"小航海时代",MB_YESNO|MB_ICONWARNING|MB_SETFOREGROUND|MB_TOPMOST)==IDYES;if(yes)ShellExecuteW(0,L"open",L"SystemPropertiesPerformance.exe",0,0,SW_SHOWNORMAL);return yes;}
static void roomEnded(){                                   // 正要停：是不是因为内存
 static std::atomic<bool> once;const bool lacks=w_lack&&GetTickCount64()-w_lackAt<10000;const size_t want=lacks?w_lack>>20:0,left=roomLeft();if((!lacks&&left>300)||once.exchange(true))return;      // 只认十秒以内的：早先一次没要到、后来缓过来了，不能赖到别的崩溃头上
if(roomSpare)VirtualFree(roomSpare,0,MEM_RELEASE),roomSpare=0;
 std::wstring s=L"内存不够，游戏只好退出了。\n\n";s+=want>left?L"刚才要 "+roomGB(want)+L"，系统能给的只剩 "+roomGB(left)+L"，还差 "+roomLess(want,left)+L"。":L"系统能给的只剩 "+roomGB(left)+L"。";
 if(roomPlay)s+=roomSaved>=0&&roomClock()-roomSaved<120?L"\n进度刚才已经存好，再开的时候从“载入存档”最上面那份接着玩。":L"\n再开的时候，从“载入存档”最上面那份接着玩。";
 roomAsk(s+L"\n\n"+ROOM_HOW+L"\n\n点“是”，打开设置虚拟内存的那一页；点“否”，退出。");}
static void roomWatch(){                                   // 快见底了：趁还存得动先存一份。缓过来再重新看着
 std::thread([]{for(bool armed=true;;std::this_thread::sleep_for(std::chrono::seconds(1))){roomPlay=roomIn();const size_t left=roomLeft();if(left>2000)armed=true;if(!armed||left>1200||!roomPlay)continue;armed=false;
  dispatch_async(dispatch_get_main_queue(),^{const auto was=dm_fs_commit_count();[NSNotificationCenter.defaultCenter postNotificationName:@"备份前存盘" object:nil];const bool ok=dm_fs_commit_count()>was;if(ok)roomSaved=roomClock();fprintf(stderr,"[内存] 系统还肯给的只剩 %zu 兆，%s\n",left,ok?"先存了一份":"这会儿不存");});}}).detach();}
static void roomStart(){                                   // 画质问过、显卡起来以后，进游戏以前
 w_ended=roomEnded;roomSpare=VirtualAlloc(0,48u<<20,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);std::set_new_handler([]{w_lack=1;w_lackAt=GetTickCount64();std::set_new_handler(nullptr);});roomWatch();
 const size_t left=roomLeft(),have=left+roomOurs();if(left==~size_t(0)||have>=ROOM_NEED)return;
 if(roomAsk(L"内存不够，玩到一半可能会自己退出。\n\n游戏大约要 "+roomGB(ROOM_NEED)+L"，眼下系统能给的只有 "+roomGB(have)+L"，还差 "+roomLess(ROOM_NEED,have)+L"。\n\n"+ROOM_HOW+L"\n\n点“是”，打开设置虚拟内存的那一页，游戏先不开；点“否”，照样开游戏。")){box_state('Q');fflush(stderr);TerminateProcess(GetCurrentProcess(),0);}}
