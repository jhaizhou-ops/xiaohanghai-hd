// Windows 上整个游戏的入口：定好素材、存档、日志在哪，给的环境和 启航.command 一样，然后交给 main/ 里的 seaLive()，标题、航行、城镇、海战都在它里面
#include "kit.h"
#include "app/display.h"
#include "app/options.h"
#include "app/pipes.h"      // 要在 windows.h 前头：它把 interface 定成了宏
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#undef interface
#undef near
#undef far
#include <filesystem>
#include <map>
int seaLive();int battleLive();
namespace fs=std::filesystem;
extern std::atomic<int> kit_jobs_done,kit_jobs_all;void kit_own_all();double prepDone(){return double(kit_jobs_done)/MAX(1350000,kit_jobs_all.load());}
#include "app/prep.inc"
MTKView *seaView(CGRect at);void warmPipes();
@interface NSObject(Voyage) -(void)prepareVoyage;-(void)beginClock; @end
// 开窗口。和 main/ 的 seaLive 一样，多一步：显卡程序没备好就先放准备页，备好再造海、进标题；不然头一次打开窗口要僵住几十秒
static double born;extern bool kit_prep;bool kit_idle();void kit_drain();void kit_told(int*,int*,std::string*);int kit_owed();void kit_keep();bool kit_stuck();int kit_town_lost();bool kit_other_card();void kit_card_off();static void cardAgain(const char *why,bool off);static void lookout();
static void openGame(MTKView *sea,NSWindow *win,Prep *page,int n){
 if(kit_prep&&n%20==19&&kit_stuck()){cardAgain("驱动编着编着不回来了",kit_town_lost()&&kit_other_card()&&!getenv("CARD_MOVED"));return;}
 if(pipesWarm<99||(kit_prep&&!kit_idle())){if(n%200==199)dispatch_async(dispatch_get_global_queue(0,0),^{kit_keep();});      // 十秒存一回：备到一半关掉，备好的不白译
  if(!page&&n>=12&&kit_owed()>0){page=[[Prep alloc]initWithFrame:win.contentView.bounds];[win.contentView addSubview:page];}if(page&&(page.frame.size.width!=win.contentView.bounds.size.width||page.frame.size.height!=win.contentView.bounds.size.height)){Prep *was=page;page=[[Prep alloc]initWithFrame:win.contentView.bounds];[page start:was.reached];[win.contentView addSubview:page];[was away];}      // 拉大窗口、按全屏：照新大小重摆一张
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW,50*NSEC_PER_MSEC),dispatch_get_main_queue(),^{openGame(sea,win,page,n+1);});return;}
 if(kit_prep&&kit_town_lost()&&kit_other_card()&&!getenv("CARD_MOVED")){cardAgain("城里的画面在这块显卡上编不出来",true);return;}
 if(kit_prep){kit_prep=false;int a,b;std::string few;kit_told(&a,&b,&few);fprintf(stderr,"[准备] 认出来 %d 条，真译 %d 条，窗口开了 %.2f 秒，%s准备页%s\n",a,b,CACurrentMediaTime()-born,page?"出了":"没出",few.c_str());dispatch_async(dispatch_get_global_queue(0,0),^{kit_drain();});}
 void(^go)(void)=^{win.contentView=sea;[(id)sea prepareVoyage];[win makeFirstResponder:sea];dispatch_async(dispatch_get_main_queue(),^{[win displayIfNeeded];[CATransaction flush];[(id)sea beginClock];});};if(page)[page finish:go];else go();
}
#define BOX_HERE
#include "app/box.h"
#include "app/link.h"
#include "bring.inc"
#include "carry_win.inc"
#include <sstream>
extern bool (*remote_more)(const std::string&,std::istringstream&);
// 走查时按“存档和日志”那几样：carry 几（carry_do.h 的号） ｜ bags ｜ restore 路径
static bool more(const std::string &k,std::istringstream &s){
 auto say=^(NSString *w){fprintf(stderr,"[搬] 说：%s\n",w?w.UTF8String:"（没话）");};
 if(k=="carry"){int n=0;s>>n;dispatch_async(dispatch_get_main_queue(),^{carry_do(n,say);});return true;}if(k=="bags"){dispatch_async(dispatch_get_main_queue(),^{carry_bags(^(NSArray<NSDictionary*> *a){for(NSDictionary *b in a)fprintf(stderr,"[搬] 有一份：%s，%s，%s，第 %d 日，%d 格%s\n",[b[@"path"] lastPathComponent].UTF8String,[b[@"from"] UTF8String],[b[@"hero"] UTF8String],[b[@"day"] intValue],[b[@"slots"] intValue],[b[@"before"] boolValue]?"，恢复前留的":"");fprintf(stderr,"[搬] 共 %d 份\n",int(a.count));});});return true;}
 if(k=="restore"){std::string p;std::getline(s>>std::ws,p);dispatch_async(dispatch_get_main_queue(),^{carry_restore(@(p.c_str()),say);});return true;}return false;}
// 游戏打不开时弹的框。log：带“发日志”——这时进不了游戏，游戏里那颗钮玩家够不着。就地装好、在文件夹里选中，不经主线程，它可能正堵着
extern void (*sys_say)(const wchar_t*,bool,const wchar_t*);
static void sorry(const wchar_t *say,bool log,const wchar_t *page=nullptr){fprintf(stderr,"[弹框] %s\n",u8(fs::path(say)).c_str());if(getenv("REMOTE")&&!getenv("BRING"))return;
 if(page){if(MessageBoxW(0,say,L"小航海时代",MB_YESNO|MB_ICONWARNING|MB_SETFOREGROUND|MB_TOPMOST)==IDYES)ShellExecuteW(0,L"open",page,0,0,SW_SHOWNORMAL);return;}
 if(MessageBoxW(0,say,L"小航海时代",(log?MB_OKCANCEL:MB_OK)|MB_ICONERROR|MB_SETFOREGROUND|MB_TOPMOST)!=IDOK||!log)return;box::crashed();Carry::Files P;for(auto &p:box::pages())P.push_back({p.name,p.text});const auto b=Carry::logs(P,u8(cwDocs));fprintf(stderr,"[搬] 日志：%s\n",b.no.empty()?b.path.c_str():b.no.c_str());
 if(b.no.empty())cwShow(b.path);const std::wstring w=b.no.empty()?L"日志装好了，已经在文件夹里替你选中，把它发给我们就行。":wd(b.no).wstring();if(!cwQuiet())MessageBoxW(0,w.c_str(),L"小航海时代",MB_OK|MB_SETFOREGROUND|MB_TOPMOST);}
extern void (*stage_lost)(const char*,bool);extern void (*stage_dark)(bool,bool);extern std::atomic<int> stage_count;extern "C" void w_threads(void);
// 不经显卡上屏（mtl.mm 的 softly）：记在盘上，这一版以后每回都这样开；换了新版再照平常的试一回
static fs::path softAt(){const char *h=getenv("GAME_HOME");return wd(std::string(h?h:".")+"/soft-screen.txt");}static std::string ver(){const char *v=getenv("APP_VERSION");return v?v:"0";}
static void softNext(){SetEnvironmentVariableA("SOFT_SCREEN","1");std::ofstream(softAt())<<ver()<<"\n";}static void softThen(){std::ifstream f(softAt());std::string s;if(f&&std::getline(f,s)&&s==ver()&&!getenv("SOFT_SCREEN"))_putenv_s("SOFT_SCREEN","1"),fprintf(stderr,"[上屏] 上回屏上一直是黑的，这回自己贴\n");}
// 画面怎么也送不到窗口上，这时还没进游戏。有另一块显卡就换它重开一回；没有，或者换过了，跟玩家说清楚
static void noScreen(const char *card,bool other){const std::string bad=card;const bool again=other&&!getenv("GPU_SKIP")&&!(getenv("GPU")&&*getenv("GPU"));const bool own=!again&&!getenv("SOFT_SCREEN");fprintf(stderr,"[上屏] %s 送不出画面，%s\n",bad.c_str(),again?"换另一块显卡重开":own?"改成自己贴，重开":"没有别的办法了");
 dispatch_async(dispatch_get_main_queue(),^{if(again){SetEnvironmentVariableA("GPU_SKIP",bad.c_str());cwAgain();return;}if(own){softNext();cwAgain();return;}
  sorry(L"游戏的画面送不到屏幕上。\n\n请照这个次序试：\n1. 关掉录屏、加速、显示帧数这类软件，再打开游戏。\n2. 电脑有独立显卡的，显示器的线要插在独立显卡上，不要插在主板上。\n\n还是不行，就点“确定”，把日志发给我们，我们来查。",true);[NSApp terminate:nil];});}
static void cardAgain(const char *why,bool off);
// 有声音、窗口在、里头一直黑（mtl.mm 的 judged 认出来的）。只在标题上动手：这时没有要存的；选单收起来过，就是进了游戏，只记日志
static std::atomic<bool> played;
#include "room_win.inc"
static void darkScreen(bool drawn,bool other){dispatch_async(dispatch_get_main_queue(),^{const bool move=drawn&&other&&!getenv("CARD_MOVED")&&!(getenv("GPU")&&*getenv("GPU"));fprintf(stderr,"[自看] %s，%s\n",drawn?"画出来的一直是黑的":"画好了，屏上一直不显示",played?"已经进了游戏，不动":drawn?move?"换另一块显卡重开":"没有别的显卡可换":"改成自己贴，重开");if(played)return;
 if(!drawn){softNext();cwSpawn();box_state('Q');fflush(stderr);TerminateProcess(GetCurrentProcess(),0);}if(move)cardAgain("画出来的一直是黑的",true);});}
// 窗口一开就盯，备着色器的时候也算（某位玩家 是一打开就黑）：选单收没收起来过；十五秒一张都没交上去，就把各条线停在哪记下来
static void lookout(){std::thread([]{bool up=false;for(int s=1;s<600&&!played;s++){std::this_thread::sleep_for(std::chrono::seconds(1));CoreTitle t;core_title(&t);if(up&&!t.up)played=true;up|=t.up;if(s==15&&!stage_count){fprintf(stderr,"[自看] 十五秒了，一张都没交上去，各条线停在：\n");w_threads();}}}).detach();}
// 驱动出了事，重开一回。off：这块显卡先不用，换另一块（kit_card_off 记着）。不走平常的退出：崩过的驱动，存盘、收摊都可能再也不回来。这时还没进标题，没有存档要存
static void cardAgain(const char *why,bool off){static bool once;if(once)return;once=true;const int k=getenv("CARD_AGAIN")?atoi(getenv("CARD_AGAIN")):0;fprintf(stderr,"[显卡] %s，%s\n",why,k>=4?"重开过几回了，不再试":off?"换另一块重开":"绕开它重开");if(k>=4)sorry(L"显卡驱动准备画面的时候一再出错，游戏换着办法试了几回，都没有成。\n\n请点“确定”，把日志发给我们，我们来查。",true);
 if(k<4){SetEnvironmentVariableA("CARD_AGAIN",std::to_string(k+1).c_str());if(off)SetEnvironmentVariableA("CARD_MOVED","1"),kit_card_off();cwSpawn();}box_state('Q');fflush(stderr);TerminateProcess(GetCurrentProcess(),0);}
void (*kit_left)();                                           // 存好盘、真要退了（kit_win.inc）
static void sail(NSWindow *win,Prep *page){                   // 素材齐了：造海、备显卡程序、进标题。导入那一页接着当准备页用
 MTKView *sea=seaView(win.contentView.bounds);sea.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;win.delegate=(id)sea;if(page){page.meter=nullptr;page.what=@"头一次开船，正在备船";[page start:0];}
 lookout();kit_prep=true;born=CACurrentMediaTime();warmPipes();if(pipesWarm<99)kit_own_all();openGame(sea,win,page,0);}
static std::string given;                                     // 双击资源包打开的、拖到程序上的，是哪个
// 同一个存档夹只开一个。窗口上贴着是哪个存档夹的，第二个凭它认人；同时开着别的一份（另一个存档夹）不算
static size_t homeMark;static HWND homeWin;
static HWND homeFind(bool mine){homeWin=0;EnumWindows([](HWND h,LPARAM m)->int{wchar_t c[16];if(!GetClassNameW(h,c,16)||wcscmp(c,L"uw4kit"))return TRUE;DWORD who=0;GetWindowThreadProcessId(h,&who);if(m?who!=GetCurrentProcessId():(size_t)GetPropW(h,L"uw4home")!=homeMark)return TRUE;homeWin=h;return FALSE;},mine);return homeWin;}
static int play(){
 [NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];[NSApp finishLaunching];const NSRect screen=NSScreen.mainScreen.visibleFrame;const double w=floor(MIN(1440.,MIN(.9*screen.size.width,screen.size.height*1.51))/16)*16;const NSRect r=NSMakeRect(0,0,w,w*9/16);
 NSWindow *win=[[NSWindow alloc]initWithContentRect:r styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];win.title=@"小航海时代 2+4=6　　F11 全屏";win.releasedWhenClosed=NO;win.contentMinSize=NSMakeSize(960,540);[win center];
 if(!getenv("REMOTE")||getenv("KEEP_WIN"))[win setFrameAutosaveName:@"windowFrame"];if(option_get(OPTION_FULL)&&!getenv("STAGE_SIZE"))[win toggleFullScreen:nil];display_window((__bridge void*)win);      // 上回是全屏就直接全屏亮出来，不先闪一下窗口
 [win makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];if(HWND h=homeFind(true))SetPropW(h,L"uw4home",(HANDLE)homeMark);unlink(u8(bringOwn/L"要导入.txt").c_str());bringHear();if(bringReady()){if(!given.empty())dispatch_after(dispatch_time(DISPATCH_TIME_NOW,2*NSEC_PER_SEC),dispatch_get_main_queue(),^{bringGiven(given);});sail(win,nil);}else bringOpen(win,given,^(Prep *page){sail(win,page);});[NSApp run];return 0;
}
extern "C" void port_heal(const char*,int);
extern "C" void hailu_note(const wchar_t*);extern "C" void hailu_in(void);      // gate.c：起动.txt，日志建好以前走到哪都记在那儿
static void die(const wchar_t *s){hailu_note((std::wstring(L"弹框：")+s).c_str());if(_wgetenv(L"GATE_QUIET"))ExitProcess(1);MessageBoxW(0,s,L"小航海时代",MB_ICONERROR);ExitProcess(1);}
// 旁边的东西齐不齐。Skia、FFmpeg 是用到才加载的（game.py 的 --delayload），所以光拿出一个 exe 也走得到这里，说得出话。
// 在压缩软件里直接双击：有的只解出 exe，有的全解到临时目录、关了就删，两样都请玩家先解压
static std::wstring whole_(const wchar_t *p){wchar_t w[32768];const DWORD n=GetLongPathNameW(p,w,32768);std::wstring s(n&&n<32768?w:p);for(wchar_t &c:s)c=towlower(c);return s;}
static void whole(const fs::path &here){
 if(_wgetenv(L"GAME_AT"))return;wchar_t t[MAX_PATH+2];GetTempPathW(MAX_PATH+2,t);if(whole_(here.c_str()).rfind(whole_(t),0)==0)die(L"请先解压，再打开。\n\n现在是在压缩包里直接点开的，这样玩不了。\n右键点压缩包，选“全部解压缩”，再到解出来的“小航海时代”夹子里，双击“小航海时代”。");
 for(const wchar_t *n:{L"libSkiaSharp.dll",L"avcodec-62.dll",L"avformat-62.dll",L"avutil-60.dll",L"game"})if(GetFileAttributesW((here/n).c_str())==INVALID_FILE_ATTRIBUTES)die(L"游戏的文件不齐。\n\n“小航海时代”夹子里的东西要放在一起，不要只拿走程序。\n想从桌面打开，就右键点程序，发送一个快捷方式到桌面。\n如果没有动过，请把压缩包重新全部解压一次。");}
// 以前打不开的那几回，日志没建成，只在 起动.txt 里有：这回开起来了，抄进日志，玩家发日志时一起带来（gate.c）
static void earlier(const fs::path &own){
 std::string all;Carry::slurp(u8(own/L"起动.txt"),all);std::istringstream in(all);std::map<std::string,std::vector<std::string>> by;std::vector<std::string> order;std::string l;const std::string me="〔"+std::to_string(GetCurrentProcessId())+"〕";
 while(std::getline(in,l)){if(l.size()&&l.back()=='\r')l.pop_back();const size_t a=l.find("〔"),b=l.find("〕");if(a==l.npos||b==l.npos)continue;std::string k=l.substr(a,b+3-a);if(l.find("进门")!=l.npos||!by.count(k)){k+=by.count(k)?"'":"";order.push_back(k);}by[k].push_back(l);}
 int n=0;for(auto i=order.rbegin();i!=order.rend()&&n<6;++i){auto &v=by[*i];if(i->rfind(me,0)==0)continue;bool ok=false;for(auto &x:v)ok|=x.find("日志建好")!=x.npos;if(ok)break;for(auto &x:v)fprintf(stderr,"[起动] 早先没打开：%s\n",x.c_str());n++;}
}
extern void kit_last();int main(int argc,char **argv){@autoreleasepool{
 kit_last();if(const char *c=getenv("GATE_CRASH");c&&*c=='2')*(volatile int*)0=1;      // 走查，见 gate.c
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);wchar_t b[32768];GetModuleFileNameW(0,b,32768);const fs::path here=fs::path(b).parent_path();
 whole(here);
 fs::path own;PWSTR lad=0;SHGetKnownFolderPath(FOLDERID_LocalAppData,0,0,&lad);const fs::path usual=fs::path(lad)/L"小航海时代";CoTaskMemFree(lad);const wchar_t *g_=_wgetenv(L"GAME_HOME");own=g_?fs::path(g_):usual;const bool his=own==usual;      // 存档夹不在老地方的是我们在走查：不往玩家的“文档”里放备份，不改“双击资源包用谁打开”。不能只看有没有 GAME_HOME，恢复完自己重开的也带着它
 std::error_code e;fs::create_directories(own/L"voyage",e);SetEnvironmentVariableW(L"GAME_HOME",own.c_str());_wputenv_s(L"GAME_HOME",own.c_str());
 {int n=0;wchar_t **a=CommandLineToArgvW(GetCommandLineW(),&n);if(n>2&&!wcscmp(a[1],L"--after")){if(HANDLE p=OpenProcess(SYNCHRONIZE,FALSE,_wtoi(a[2]))){WaitForSingleObject(p,20000);CloseHandle(p);}}else if(n>1&&wcslen(a[1])>3)given=u8(fs::absolute(a[1],e));}      // 恢复完存档自己重开的；双击资源包打开的
 // 图标双击了两回：已经开着一个，就把它叫到前面，自己不开。要赶在动日志以前。走查时不管，存档另有一把锁
 if(!getenv("REMOTE")||getenv("ONE_ONLY")){homeMark=std::hash<std::wstring>()(fs::weakly_canonical(own,e).wstring())|1;std::wstring id=L"Local\\uw4-"+std::to_wstring(homeMark);HANDLE one=CreateMutexW(0,FALSE,id.c_str());      // 不还：进程没了系统会收
  if(GetLastError()==ERROR_ALREADY_EXISTS){if(!given.empty())Carry::spill(u8(own/L"要导入.txt"),given);
   // 头一个好好开着：叫到前面就行。它正在退：等它退干净，自己接着开，不然玩家关了马上再点，看到的就是没反应。一直退不掉：说清楚怎么办
   for(const ULONGLONG since=GetTickCount64();;){HWND w=homeFind(false);DWORD_PTR said;if(w&&SendMessageTimeoutW(w,WM_NULL,0,0,SMTO_ABORTIFHUNG,1500,&said)){DWORD who=0;GetWindowThreadProcessId(w,&who);AllowSetForegroundWindow(who);if(IsIconic(w))ShowWindowAsync(w,SW_RESTORE);SetForegroundWindow(w);Sleep(900);if(IsWindow(w)||(!given.empty()&&!fs::exists(own/L"要导入.txt",e)))return 0;}      // 递过去的已经收下了：它恢复完会自己重开，这边别跟着接手
    CloseHandle(one);one=CreateMutexW(0,FALSE,id.c_str());if(GetLastError()!=ERROR_ALREADY_EXISTS)break;if(GetTickCount64()-since>15000)die(L"上一回打开的游戏还没有退干净，所以这回打不开。\n\n请重启电脑，再打开游戏。\n也可以按 Ctrl＋Shift＋Esc 打开任务管理器，找到“小航海时代”，点“结束任务”，再打开。");Sleep(200);}}}
 const std::string den=(const char*)own.u8string().c_str();
 setvbuf(stderr,0,_IONBF,0);
 const wchar_t *g=_wgetenv(L"GAME_AT");const fs::path sail=(g?fs::path(g):here/L"game")/L"main/coasts/sailing";if(!SetCurrentDirectoryW(sail.c_str()))die(L"游戏的素材不在程序旁边。请把整个文件夹一起搬，不要只拿走程序。");
 bringOwn=own;bringHere=here;{std::string cwd=u8(sail);pack_app(cwd.substr(0,cwd.rfind("/main/coasts/sailing")),cwd);}
 std::string app_;{std::string &app=app_;Carry::slurp("../../../stamp.txt",app);cwWho="Windows "+app.substr(0,app.find("（"));cwVoyage=getenv("SEA_VOYAGE")?getenv("SEA_VOYAGE"):den+"/voyage";cwDocs=cwQuiet()||!his?own/wd("文档"):bringKnown(FOLDERID_Documents)/wd("小航海时代");cwPics=cwQuiet()||!his?own/wd("图片"):bringKnown(FOLDERID_Pictures)/wd("小航海时代");
  // 双击打开时没有黑窗口，说的话写进日志文件（app/box.h）；接着别的地方的是我们自己在查东西，不动它。BOX=1 照样写文件
  sys_say=sorry;const HANDLE h=GetStdHandle(STD_ERROR_HANDLE);/* 下面问画质就要把显卡叫起来，起不来当场要弹 */if((!h||h==INVALID_HANDLE_VALUE||GetFileType(h)==FILE_TYPE_UNKNOWN||getenv("BOX"))&&box::open(own/"logs",cwFacts(app)))core_catch(box_state);earlier(own);hailu_in();if(display_here()){char s[64];display_fine_say(s,sizeof s);fprintf(stderr,"[启航] 画质 %s\n",s);}roomStart();}
 extern void (*goods_say)();goods_say=[]{sorry(L"读不到素材，请看看装着资源包的那块盘是不是断开了。\n\n盘好好的，就点“确定”，把日志发给我们。",true);[NSApp terminate:nil];};
 extern void (*stage_again)(const char*);stage_again=[](const char *why){cardAgain(why,false);};stage_lost=noScreen;stage_dark=darkScreen;softThen();remote_more=more;port_heal(den.c_str(),3);if(Carry::settle(cwVoyage))fprintf(stderr,"[搬] 恢复的存档换上了\n");std::thread([]{cwAuto(true);}).detach();kit_left=[]{box_state('Q');kit_keep();cwAuto(true);};
 [NSNotificationCenter.defaultCenter addObserverForName:NSWindowDidChangeOcclusionStateNotification object:nil queue:nil usingBlock:^(NSNotification*){dispatch_async(dispatch_get_global_queue(0,0),^{cwAuto(false);});}];      // 窗口收起来的时候也看一眼
 cwDoor(app_);dispatch_after(dispatch_time(DISPATCH_TIME_NOW,5*NSEC_PER_SEC),dispatch_get_main_queue(),^{cwCrash();});if((!cwQuiet()&&his)||getenv("LINK_AT"))cwLink(b);
 if((getenv("REMOTE")||getenv("SEA_DUEL")||getenv("TOWN_TEST")||getenv("WORLD_TEST")||getenv("TRYSPV"))&&!getenv("BRING")&&!bringReady()&&!bringQuiet())return 1;      // 走查：不出页面。BRING=1 就是要看那一页
{std::wstring at=(sail/L"voyage.exe").generic_wstring();_wputenv_s(L"EXE_AT",at.c_str());}
 NSString *mine=[NSString stringWithFormat:@"%s/voyage",(const char*)own.u8string().c_str()];
 for(auto &k:std::initializer_list<std::pair<const char*,const char*>>{{"SEA_VOYAGE",mine.UTF8String},{"SHIP_CODE","15"},{"PORT_SCENE","1"},{"OCEAN_CAPE","1"},{"INSIGNIA","1"},{"HOUR","14.5"},{"DAY_CYCLE","240"},{"SHOT","3"},{"SEA","1"},{"ORIGIN","18"},{"RATE","1"},{"AT_ANCHOR","1"}})setenv(k.first,k.second,0);
 if(!getenv("TOWN_TEST")&&!getenv("WORLD_TEST"))setenv("TITLE_FIRST","1",0);
 fprintf(stderr,"[启航] 素材 %ls\n[启航] 存档 %ls\n",sail.c_str(),own.c_str());
 if(const char *t=getenv("TRYSPV")){id<MTLDevice> d=MTLCreateSystemDefaultDevice();for(NSString *s in [@(t) componentsSeparatedByString:@" "]){const double t0=CACurrentMediaTime();id<MTLLibrary> l=[d newLibraryWithURL:[NSURL fileURLWithPath:s.stringByDeletingLastPathComponent] error:nil];NSArray *vf=[s.lastPathComponent componentsSeparatedByString:@"+"];if(vf.count==2){MTLRenderPipelineDescriptor *q=[MTLRenderPipelineDescriptor new];q.vertexFunction=[l newFunctionWithName:vf[0]];q.fragmentFunction=[l newFunctionWithName:vf[1]];q.colorAttachments[0].pixelFormat=MTLPixelFormatRGBA16Float;q.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;q.rasterSampleCount=4;extern void pipe_wait(id);id<MTLRenderPipelineState> r=[d newRenderPipelineStateWithDescriptor:q error:nil];pipe_wait(r);fprintf(stderr,"[试编] %s %.1f 秒\n",s.UTF8String,CACurrentMediaTime()-t0);continue;}
  id<MTLComputePipelineState> p=[d newComputePipelineStateWithFunction:[l newFunctionWithName:s.lastPathComponent] error:nil];extern bool pipe_try(id,int);const bool ok=pipe_try(p,8);fprintf(stderr,"[试编] %s %s %.0f 毫秒\n",s.UTF8String,ok?"有":"空",(CACurrentMediaTime()-t0)*1e3);}return 0;}
 return getenv("SEA_DUEL")?battleLive():getenv("TOWN_TEST")||getenv("WORLD_TEST")?seaLive():play();      // SEA_DUEL：只开一场海战，走查用，和 main/ocean.mm 一样
}}
