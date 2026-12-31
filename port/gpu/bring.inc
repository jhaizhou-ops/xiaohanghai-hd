// 头一次打开，手上没有这版要的资源包：自己找，程序旁边、上一层、下载、桌面，找到内容对的，不问，直接导。翻各盘前三层慢，只在玩家点了“帮我找”时翻。
// 页上只有这几样（作者 2026-12-26 嫌选项多，太复杂）：没找到，一句话，一颗“选资源包”；找到或拿来的不对，一句话说差在哪，一颗“换一个”；没选就退回来的，才多一颗“帮我找”；“发日志”小小的放在角上。
// 找和认是 app/carry.h（五个平台同一份），读和核是 port/win/pack.cpp。包不解开、不抄第二份：和游戏在同一个盘上的，核好搬到游戏旁边，玩家清“下载”也碰不着它；不在一个盘上的，就用那儿的那一份。
#include "app/carry.h"
#include "../win/pack.h"
#include <shobjidl.h>
#include "app/carry_do.h"
static fs::path bringOwn,bringHere;static Prep *bringPage;static void(^bringThen)(void);static std::atomic<float> bringDone;static std::atomic<bool> bringBusy;static double bringSince;
static std::string u8(const fs::path &p){const auto s=p.generic_u8string();return {(const char*)s.data(),s.size()};}static fs::path wd(const std::string &s){return fs::path((const char8_t*)s.c_str());}
static Carry::Need bringNeed(){return {pack_need.version,pack_need.sum};}
// BRING_ROOT：走查用，下载、桌面、文档、各盘都换成它底下的夹子，不碰这台电脑主人的东西
static fs::path bringKnown(REFKNOWNFOLDERID id){if(const char *t=getenv("BRING_ROOT"))return wd(t)/(id==FOLDERID_Downloads?L"Downloads":id==FOLDERID_Desktop?L"Desktop":L"Documents");PWSTR p=0;fs::path r;if(!SHGetKnownFolderPath(id,0,0,&p))r=p;CoTaskMemFree(p);return r;}
// 核过一遍的记下来：哪个文件、多大、几时改的、哪一版。没变过就不再核，下回打开直接用
static std::string bringNote(const std::string &at){struct _stat64 s;const std::string f=Carry::isdir(at)?at+"/res.tsv":at;if(w_stat(f.c_str(),&s))return "";return at+"\n"+std::to_string((long long)s.st_size)+" "+std::to_string((long long)s.st_mtime)+"\n"+pack_need.sum+"\n";}
static bool bringUp;static bool bringReady(){if(pack_need.version<0||bringUp)return true;std::string t;if(!Carry::slurp(u8(bringOwn/L"资源包.txt"),t))return false;const std::string at=t.substr(0,t.find('\n'));return !at.empty()&&t==bringNote(at)&&(bringUp=pack_mount(at));}
static bool bringKeep(const std::string &at,PackSaid *s=nullptr){if(!(bringUp=pack_mount(at,s)))return false;Carry::spill(u8(bringOwn/L"资源包.txt"),bringNote(at));return true;}
static Carry::Look bringLook(std::vector<fs::path> roots,int depth,double secs){Carry::Hunt h;for(auto &r:roots)if(!r.empty())h.roots.push_back(u8(r));h.depth=depth;h.seconds=secs;const auto L=Carry::hunt(h,bringNeed());return L.empty()?Carry::Look{}:L[0];}
static Carry::Look bringBeside(){return bringLook({bringHere,bringHere.parent_path()},1,4);}
static bool bringUsable(const Carry::Look &l){return l.kind==Carry::GOOD||l.kind==Carry::OPENED;}
enum{BRING_FIRST,BRING_OTHER,BRING_LOST};                    // 按钮：选资源包；换一个；选资源包、帮我找
static void cwTell(NSString *say);
static void bringMain(void(^b)(void)){dispatch_async(dispatch_get_main_queue(),b);}
static void bringAsk(std::string no,int how=BRING_OTHER);static void bringTake(std::string at);
@implementation Prep(Hand) -(void)mouseDown:(NSEvent*)e{[self tapped:[self convertPoint:e.locationInWindow fromView:nil]];} -(BOOL)acceptsFirstResponder{return YES;} -(void)keyDown:(NSEvent*)e{} @end
static void bringWork(NSString *what){bringDone=0;bringPage.what=what;[bringPage ask:nil picks:nil then:nil];}
static bool bringSame(const std::string &at){wchar_t a[MAX_PATH],b[MAX_PATH];return GetVolumePathNameW(wd(at).c_str(),a,MAX_PATH)&&GetVolumePathNameW(bringHere.c_str(),b,MAX_PATH)&&!_wcsicmp(a,b);}
static void bringFind(bool disks){                                     // 往深里找。找的时候进度照用掉的时间走

 if(bringBusy.exchange(true))return;bringWork(@"正在找资源包");bringSince=CACurrentMediaTime();dispatch_async(dispatch_get_global_queue(0,0),^{
  const double most=disks?16:8;std::vector<std::string> far;WCHAR d[256]={0};if(!disks);else if(const char *t=getenv("BRING_ROOT"))wcscpy(d,(wd(t)/L"disk").c_str());else GetLogicalDriveStringsW(255,d);for(const WCHAR *p=d;*p;p+=wcslen(p)+1)if(const UINT t=GetDriveTypeW(p);t==DRIVE_FIXED||t==DRIVE_REMOVABLE||getenv("BRING_ROOT")){std::error_code e;for(auto it=fs::directory_iterator(p,fs::directory_options::skip_permission_denied,e);!e&&it!=fs::directory_iterator();it.increment(e)){const DWORD a=GetFileAttributesW(it->path().c_str());const auto n=it->path().filename().wstring();
    if(a!=INVALID_FILE_ATTRIBUTES&&a&FILE_ATTRIBUTE_DIRECTORY&&!(a&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_SYSTEM))&&_wcsicmp(n.c_str(),L"Windows")&&_wcsicmp(n.c_str(),L"ProgramData"))far.push_back(u8(it->path()));}far.push_back(u8(fs::path(p)));}
  Carry::Hunt h;h.going=[&](const std::string&){bringDone=std::min(.98f,float((CACurrentMediaTime()-bringSince)/most));return true;};h.roots={u8(bringHere),u8(bringHere.parent_path())};h.depth=1;h.seconds=4;auto L=Carry::hunt(h,bringNeed());
  if(L.empty()||!bringUsable(L[0])){Carry::Hunt n=h;n.roots.clear();for(auto &p:{bringKnown(FOLDERID_Downloads),bringKnown(FOLDERID_Desktop)})if(!p.empty())n.roots.push_back(u8(p));n.depth=32;n.seconds=6;auto M=Carry::hunt(n,bringNeed());L.insert(L.end(),M.begin(),M.end());}
  if(disks&&(L.empty()||!bringUsable(L.back()))){Carry::Hunt n=h;n.roots=far;n.depth=2;n.seconds=6;auto M=Carry::hunt(n,bringNeed());L.insert(L.end(),M.begin(),M.end());}
  std::stable_sort(L.begin(),L.end(),[](auto &a,auto &b){return a.kind<b.kind;});const Carry::Look l=L.empty()?Carry::Look{}:L[0];fprintf(stderr,"[资源包] 找了 %.1f 秒：%s\n",CACurrentMediaTime()-bringSince,L.empty()?"没有":(std::to_string(l.kind)+" "+l.path).c_str());
  bringMain(^{bringBusy=false;if(bringUsable(l))bringTake(l.path);else if(L.empty())bringAsk("",BRING_FIRST);else bringAsk(Carry::say(l,bringNeed()));});});}
// 选文件的框里多一颗“就选这个文件夹”：说不清是哪个文件的，打开它在的夹子一按就行，不用两种选法
struct Whole:IFileDialogEvents,IFileDialogControlEvents{
 long n=1;std::string *to;Whole(std::string *t):to(t){}
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID i,void **o)override{if(IsEqualIID(i,IID_IUnknown)||IsEqualIID(i,IID_IFileDialogEvents))*o=(IFileDialogEvents*)this;else if(IsEqualIID(i,IID_IFileDialogControlEvents))*o=(IFileDialogControlEvents*)this;else{*o=0;return E_NOINTERFACE;}AddRef();return S_OK;}
 ULONG STDMETHODCALLTYPE AddRef()override{return ++n;}ULONG STDMETHODCALLTYPE Release()override{return --n;}      // 住在栈上，不归它删
 HRESULT STDMETHODCALLTYPE OnFileOk(IFileDialog*)override{return S_OK;}HRESULT STDMETHODCALLTYPE OnFolderChanging(IFileDialog*,IShellItem*)override{return S_OK;}HRESULT STDMETHODCALLTYPE OnFolderChange(IFileDialog*)override{return S_OK;}HRESULT STDMETHODCALLTYPE OnSelectionChange(IFileDialog*)override{return S_OK;}HRESULT STDMETHODCALLTYPE OnShareViolation(IFileDialog*,IShellItem*,FDE_SHAREVIOLATION_RESPONSE*)override{return S_OK;}HRESULT STDMETHODCALLTYPE OnTypeChange(IFileDialog*)override{return S_OK;}HRESULT STDMETHODCALLTYPE OnOverwrite(IFileDialog*,IShellItem*,FDE_OVERWRITE_RESPONSE*)override{return S_OK;}
 HRESULT STDMETHODCALLTYPE OnItemSelected(IFileDialogCustomize*,DWORD,DWORD)override{return S_OK;}HRESULT STDMETHODCALLTYPE OnCheckButtonToggled(IFileDialogCustomize*,DWORD,WINBOOL)override{return S_OK;}HRESULT STDMETHODCALLTYPE OnControlActivating(IFileDialogCustomize*,DWORD)override{return S_OK;}
 HRESULT STDMETHODCALLTYPE OnButtonClicked(IFileDialogCustomize *c,DWORD)override{IFileDialog *d=0;if(FAILED(c->QueryInterface(IID_IFileDialog,(void**)&d)))return S_OK;IShellItem *i=0;PWSTR p=0;if(SUCCEEDED(d->GetFolder(&i))){if(SUCCEEDED(i->GetDisplayName(SIGDN_FILESYSPATH,&p))){*to=u8(fs::path(p));CoTaskMemFree(p);}i->Release();}if(!to->empty())d->Close(S_OK);d->Release();return S_OK;}
};
static std::string bringChoose(const fs::path &start=bringKnown(FOLDERID_Downloads),const wchar_t *title=L"选资源包",bool whole=true,const wchar_t *kind=L"存档备份",const wchar_t *mask=L"*.hlsave;*.zip"){      // whole：选资源包，解压开的夹子也能选；不然是选 kind、mask 说的那种文件
 if(const char *t=getenv("BRING_PICK"))return *t==' '?"":t;std::string r,dir;IFileOpenDialog *d=0;CoInitializeEx(0,COINIT_APARTMENTTHREADED);if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,0,CLSCTX_INPROC_SERVER,IID_IFileOpenDialog,(void**)&d)))return r;      // BRING_PICK：走查用，当成选了它；空着是没选
 DWORD o=0,mark=0;d->GetOptions(&o);d->SetOptions(o|FOS_FORCEFILESYSTEM);d->SetTitle(title);Whole w(&dir);if(!whole){const COMDLG_FILTERSPEC k[]={{kind,mask},{L"所有文件",L"*.*"}};d->SetFileTypes(2,k);}if(whole){IFileDialogCustomize *c=0;if(SUCCEEDED(d->QueryInterface(IID_IFileDialogCustomize,(void**)&c))){c->AddPushButton(1,L"就选这个文件夹");c->Release();}d->Advise(&w,&mark);}
 IShellItem *at=0;if(SUCCEEDED(SHCreateItemFromParsingName(fs::path(start).make_preferred().c_str(),0,IID_IShellItem,(void**)&at))){d->SetDefaultFolder(at);at->Release();}
 if(SUCCEEDED(d->Show(GetActiveWindow()))&&dir.empty()){IShellItem *i=0;PWSTR p=0;if(SUCCEEDED(d->GetResult(&i))){if(SUCCEEDED(i->GetDisplayName(SIGDN_FILESYSPATH,&p))){r=u8(fs::path(p));CoTaskMemFree(p);}i->Release();}}if(mark)d->Unadvise(mark);d->Release();return dir.empty()?r:dir;}
static void bringPicked(std::string at){
 if(at.empty()){bringAsk("",BRING_LOST);return;}Carry::Files F;const auto l=Carry::look(at,bringNeed());if(bringUsable(l)){bringTake(l.path);return;}
 if(!Carry::isdir(at)||l.kind!=Carry::ALIEN){bringAsk(l.kind==Carry::ALIEN&&Carry::peek(at,F).no.empty()?"这是存档备份。先把资源包导入好，进了游戏再恢复它。":Carry::say(l,bringNeed()));return;}
 bringWork(@"正在找资源包");dispatch_async(dispatch_get_global_queue(0,0),^{const Carry::Look l=bringLook({wd(at)},32,30);bringMain(^{if(bringUsable(l))bringTake(l.path);else bringAsk(l.ours?Carry::say(l,bringNeed()):Carry::nothing(bringNeed()));});});}
static void bringAsk(std::string no,int how){
 NSString *say=!no.empty()?@(no.c_str()):how==BRING_LOST?@"还没有选资源包。\n忘了放在哪儿，就点“帮我找”。":[NSString stringWithFormat:@"还要导入资源包才能开始玩。\n要用第 %d 版，约 2.9 GB，下载好以后在这里选它。",pack_need.version];NSArray *b=how==BRING_LOST?@[@"选资源包",@"帮我找"]:how==BRING_OTHER?@[@"换一个"]:@[@"选资源包"];
 fprintf(stderr,"[资源包] 说：%s［%s］\n",[say stringByReplacingOccurrencesOfString:@"\n" withString:@" "].UTF8String,[b componentsJoinedByString:@"｜"].UTF8String);[bringPage ask:say picks:b then:^(int k){if(k)bringFind(true);else bringMain(^{bringPicked(bringChoose());});}];}
// 核不过是为什么，说给玩家；日志里写全
static std::string bringWhy(const PackSaid &s){
 static const char *const N[]={"好的","别的程序占着","打不开","读到一半读不出来","没下完","解开的夹子少东西","坏了","映射不上"};static const Carry::Kind K[]={Carry::GOOD,Carry::BUSY,Carry::SHUT,Carry::DISK,Carry::HALF,Carry::TORN,Carry::BROKEN,Carry::SHUT};
 fprintf(stderr,"[资源包] %s：%s%s%s\n",N[s.why],s.file.c_str(),s.file.empty()?"":"，",s.note.c_str());Carry::Look l;l.kind=K[s.why];l.file=s.file;return Carry::say(l,bringNeed());}
// 放它的那块盘不让映射：抄一份到本机存档那边去用。回空是抄不成
static std::string bringCopy(const std::string &at){
 const fs::path to=bringOwn/wd("小航海时代-资源包-"+std::to_string(pack_need.version)+".hailu");if(Carry::isdir(at))return "";WIN32_FILE_ATTRIBUTE_DATA d{};ULARGE_INTEGER left{};GetFileAttributesExW(wd(at).c_str(),GetFileExInfoStandard,&d);GetDiskFreeSpaceExW(bringOwn.c_str(),&left,0,0);const uint64_t n=uint64_t(d.nFileSizeHigh)<<32|d.nFileSizeLow;
 if(left.QuadPart<n+(256u<<20)){fprintf(stderr,"[资源包] 想抄一份到本机，地方不够：要 %llu，剩 %llu\n",(unsigned long long)n,(unsigned long long)left.QuadPart);return "";}
 bringDone=0;if(!CopyFileExW(wd(at).c_str(),to.c_str(),[](LARGE_INTEGER all,LARGE_INTEGER k,LARGE_INTEGER,LARGE_INTEGER,DWORD,DWORD,HANDLE,HANDLE,LPVOID)->DWORD{bringDone=float(double(k.QuadPart)/all.QuadPart);return PROGRESS_CONTINUE;},0,0,0)){fprintf(stderr,"[资源包] 没抄成（%lu）\n",GetLastError());return "";}fprintf(stderr,"[资源包] 抄了一份到本机\n");return u8(to);}
static void bringTake(std::string from){
 if(bringBusy.exchange(true))return;bringWork(@"正在导入资源包");dispatch_async(dispatch_get_global_queue(0,0),^{std::string at=from,no;const double t=CACurrentMediaTime();const PackSaid bad=pack_check(at,&bringDone);
  if(bad.why)no=bringWhy(bad);
  else if(bad.piecemeal){at=bringCopy(at);if(at.empty()||!bringKeep(at))no="资源包放在网络盘或者虚拟盘上，不能直接用。把它拷到这台电脑的硬盘上，再选一次。";}
  else{const fs::path to=bringHere/wd("小航海时代-资源包-"+std::to_string(pack_need.version)+".hailu");std::error_code e;const fs::path up=wd(at).parent_path();
   if(!Carry::isdir(at)&&!fs::equivalent(up,bringHere,e)&&!fs::equivalent(up,bringHere.parent_path(),e)&&bringSame(at)&&at.find("OneDrive")==at.npos&&!fs::exists(to,e)){if(MoveFileExW(wd(at).c_str(),to.c_str(),MOVEFILE_WRITE_THROUGH))at=u8(to);else fprintf(stderr,"[资源包] 没搬成（%lu），就用那儿的\n",GetLastError());}      // 搬不动（夹子不许写）也不碍事
   PackSaid s;if(!bringKeep(at,&s))no=s.why?bringWhy(s):"资源包没能用上，请再试一次。";}
  fprintf(stderr,"[资源包] 核对 %.1f 秒：%s\n",CACurrentMediaTime()-t,no.empty()?"好了":no.c_str());bringMain(^{bringBusy=false;if(no.empty()){void(^go)(void)=bringThen;bringThen=nil;go();}else bringAsk(no);});});}
// 走查和测试目录：不出页面。旁边有就核、就用，没有就说一声停下
static bool bringQuiet(){const auto l=bringBeside();if(bringUsable(l)){const PackSaid bad=pack_check(l.path,nullptr);if(!bad.why&&bringKeep(l.path))return true;fprintf(stderr,"[RED] 资源包用不了：%s\n",bad.why?bringWhy(bad).c_str():"接不上");}else fprintf(stderr,"[RED] %s\n",l.ours?Carry::say(l,bringNeed()).c_str():"旁边没有资源包");return false;}
// 双击、拖到程序上的，或者已经开着时第二个程序递过来的。导入页上当成选了它；进了游戏，存档备份就问要不要恢复，资源包已经在用了，不管
static void bringGiven(std::string at){if(bringPage){bringPicked(at);return;}if(Carry::look(at,bringNeed()).kind==Carry::ALIEN)carry_restore(@(at.c_str()),^(NSString *w){if(w)cwTell(w);});}
static void bringHear(){dispatch_after(dispatch_time(DISPATCH_TIME_NOW,500*NSEC_PER_MSEC),dispatch_get_main_queue(),^{const std::string f=u8(bringOwn/L"要导入.txt");std::string t;if(!bringBusy&&Carry::slurp(f,t)){unlink(f.c_str());bringGiven(t);}bringHear();});}
static void bringOpen(NSWindow *win,std::string given,void(^then)(Prep*)){
 bringPage=[[Prep alloc]initWithFrame:win.contentView.bounds];bringPage.meter=&bringDone;[win.contentView addSubview:bringPage];bringThen=^{Prep *p=bringPage;bringPage=nil;then(p);};
 [bringPage corner:@"发日志" then:^{carry_do(CARRY_LOGS,^(NSString *w){if(w)cwTell(w);});}];
 if(!given.empty()){bringPicked(given);return;}
 bringWork(@"正在找资源包");dispatch_async(dispatch_get_global_queue(0,0),^{const Carry::Look l=bringBeside();bringMain(^{if(bringUsable(l))bringTake(l.path);else bringFind(false);});});}
