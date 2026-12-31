// “存档和日志”在 Windows 上（app/carry_do.h）：备份和日志放“文档 › 小航海时代”，做好了在资源管理器里替玩家选中，拖走就能发。自动备份：开机、退出、把窗口收起来时各看一眼，有变化才出。
#include "app/carry_do.h"
#include "fresh_win.inc"
static std::string cwWho="Windows",cwVoyage;static fs::path cwDocs,cwPics;      // cwDocs：文档 › 小航海时代，cwPics：图片 › 小航海时代；走查时都在测试目录里头
static std::string cwBags(){return u8(cwDocs/wd("存档备份"));}
static bool cwQuiet(){return getenv("REMOTE")!=0;}            // 走查：不弹框，不开资源管理器
static int cwAsk(NSString *say,UINT kind){if(cwQuiet()){fprintf(stderr,"[搬] 问：%s\n",say.UTF8String);return kind==MB_YESNOCANCEL?IDNO:IDOK;}const std::wstring w=wd(say.UTF8String).wstring();return MessageBoxW(GetActiveWindow(),w.c_str(),L"小航海时代",kind);}
static void cwTell(NSString *say){cwAsk(say,MB_OK);}
static void cwShow(const std::string &at){if(cwQuiet()){fprintf(stderr,"[搬] 选中：%s\n",at.c_str());return;}std::wstring w=wd(at).wstring();for(wchar_t &c:w)if(c==L'/')c=L'\\';CoInitializeEx(0,COINIT_APARTMENTTHREADED);if(PIDLIST_ABSOLUTE p=ILCreateFromPathW(w.c_str())){SHOpenFolderAndSelectItems(p,0,0,0);ILFree(p);}}
static std::mutex cwGate;static double cwLast=-1e9;
static void cwAuto(bool now){                                 // 自动的一份：和上一份一样就不出，五分钟里只看一回
 std::lock_guard<std::mutex> l(cwGate);if(!now&&CACurrentMediaTime()-cwLast<300)return;cwLast=CACurrentMediaTime();const auto b=Carry::pack(cwVoyage,cwBags(),cwWho,false);if(!b.same&&!b.none)fprintf(stderr,"[搬] 自动备份：%s\n",b.no.empty()?b.path.c_str():b.no.c_str());}
static void cwDone(void(^then)(NSString*),const std::string &say){NSString *w=say.empty()?nil:@(say.c_str());dispatch_async(dispatch_get_main_queue(),^{then(w);});}
static void cwSpawn(){                                        // 重开自己：新的那个等旧的走干净再动存档
 wchar_t b[32768];GetModuleFileNameW(0,b,32768);std::wstring c=L"\""+std::wstring(b)+L"\" --after "+std::to_wstring(GetCurrentProcessId());STARTUPINFOW s{sizeof s};PROCESS_INFORMATION p;if(CreateProcessW(b,c.data(),0,0,FALSE,0,0,0,&s,&p)){CloseHandle(p.hThread);CloseHandle(p.hProcess);}}static void cwAgain(){cwSpawn();[NSApp terminate:nil];}
// 这份备份是谁的：“拉斐尔·卡斯特罗”“李华梅”。carry.h 拼好的，存档里是国标码
extern "C" int gb_wide(unsigned,unsigned long,const char*,int,wchar_t*,int);
static std::string cwHero(const Carry::Bag &b){wchar_t w[128]=L"";if(!b.hero.empty())gb_wide(54936,0,b.hero.c_str(),-1,w,128);return u8(fs::path(w));}
extern "C"{
bool carry_can(int what){return what>=CARRY_BACKUP&&what<=CARRY_FOLDER;}
void carry_restore(NSString *path,void(^then)(NSString*)){
 const std::string from=path.UTF8String;dispatch_async(dispatch_get_global_queue(0,0),^{Carry::Files F;const auto b=Carry::peek(from,F);if(!b.no.empty()){cwDone(then,b.no);return;}
  char day[64];struct tm t;const time_t w=b.when;localtime_s(&t,&w);snprintf(day,sizeof day,"%d 月 %d 日 %02d:%02d",t.tm_mon+1,t.tm_mday,t.tm_hour,t.tm_min);const std::string who=b.from.substr(0,b.from.find(' ')),hero=cwHero(b);NSString *say=[NSString stringWithFormat:@"恢复这份存档吗？\n%s，第 %d 日，共 %d 格存档。\n%s 在 %s 上备份的。\n现在的存档会全部换掉，换之前会先替你备份一份。",hero.c_str(),b.day,b.slots,day,who.c_str()];
  dispatch_async(dispatch_get_main_queue(),^{if(cwAsk(say,MB_OKCANCEL)!=IDOK){then(nil);return;}
   dispatch_async(dispatch_get_global_queue(0,0),^{std::string no;{std::lock_guard<std::mutex> l(cwGate);no=Carry::restore(from,cwVoyage,cwBags(),cwWho).no;}fprintf(stderr,"[搬] 恢复：%s\n",no.empty()?"装好了，重开就换上":no.c_str());if(!no.empty()){cwDone(then,no);return;}dispatch_async(dispatch_get_main_queue(),^{then(nil);cwTell(@"存档装好了。\n要重新打开游戏才会换上。进来以后从“载入存档”接着玩。");cwAgain();});});});});}
void carry_bags(void(^then)(NSArray<NSDictionary*>*)){dispatch_async(dispatch_get_global_queue(0,0),^{NSMutableArray *a=[NSMutableArray new];for(auto &b:Carry::bags(cwBags()))[a addObject:@{@"path":@(b.path.c_str()),@"when":[NSDate dateWithTimeIntervalSince1970:b.when],@"from":@(b.from.substr(0,b.from.find(' ')).c_str()),@"slots":@(b.slots),@"hero":@(cwHero(b).c_str()),@"day":@(b.day),@"before":@(b.path.find(Carry::BEFORE)!=std::string::npos)}];dispatch_async(dispatch_get_main_queue(),^{then(a);});});}
void carry_do(int what,void(^then)(NSString*)){
 if(what==CARRY_FOLDER){Carry::make(cwBags());if(cwQuiet())cwShow(cwBags());else [NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:@(cwBags().c_str())]];then(nil);return;}
 if(what==CARRY_RESTORE){Carry::make(cwBags());const std::string at=bringChoose(wd(cwBags()),L"选存档备份",false);if(at.empty())then(nil);else carry_restore(@(at.c_str()),then);return;}
 if(what==CARRY_LOGS){box::crashed();      // 已经在发了，“上回没正常退出”那一问就不用再问
  dispatch_async(dispatch_get_global_queue(0,0),^{Carry::Files P;for(auto &p:box::pages())P.push_back({p.name,p.text});const auto b=Carry::logs(P,u8(cwDocs));fprintf(stderr,"[搬] 日志：%s\n",b.no.empty()?b.path.c_str():b.no.c_str());if(b.no.empty())dispatch_async(dispatch_get_main_queue(),^{cwShow(b.path);});cwDone(then,b.no.empty()?"日志装好了，已经在文件夹里替你选中，把它发给我们就行。":b.no);});return;}
 [NSNotificationCenter.defaultCenter postNotificationName:@"备份前存盘" object:nil];dispatch_async(dispatch_get_global_queue(0,0),^{Carry::Bag b;{std::lock_guard<std::mutex> l(cwGate);b=Carry::pack(cwVoyage,cwBags(),cwWho,true);}fprintf(stderr,"[搬] 备份：%s\n",b.no.empty()?b.path.c_str():b.no.c_str());if(b.no.empty())dispatch_async(dispatch_get_main_queue(),^{cwShow(b.path);});cwDone(then,b.no.empty()?"存档备份好了，在“文档 › 小航海时代 › 存档备份”里。":b.no);});}
}
// 捏船的“收图纸”“晒船图”（core_photos，说明在 main/app/link.h）。收：挑一张图，抄成临时文件再交进去，那边认完会删，不能把玩家的原图给它。晒：存进“图片”，同名的往后排号，在资源管理器里替玩家选中
static void cwPick(void(^then)(NSString*)){
 std::error_code e;const std::string at=bringChoose(fs::exists(cwPics,e)?cwPics:cwPics.parent_path(),L"选一张图",false,L"图片",L"*.jpg;*.jpeg;*.png;*.webp;*.bmp");if(at.empty()){then(nil);return;}
 dispatch_async(dispatch_get_global_queue(0,0),^{std::error_code e;const fs::path to=fs::temp_directory_path(e)/(L"hailu-photo-"+std::to_wstring(GetCurrentProcessId()));const bool ok=!e&&fs::copy_file(wd(at),to,fs::copy_options::overwrite_existing,e)&&!e;fprintf(stderr,"[晒船图] 收 %s，%s\n",at.c_str(),ok?"抄来了":e.message().c_str());cwDone(then,ok?u8(to):" ");});}
static void cwGive(NSString *path,void(^then)(NSString*)){
 const fs::path from=wd(path.fileSystemRepresentation);dispatch_async(dispatch_get_global_queue(0,0),^{std::error_code e;fs::create_directories(cwPics,e);const std::wstring n=from.stem().wstring();fs::path to;for(int i=1;i<1000;i++){to=cwPics/(i>1?n+L" "+std::to_wstring(i)+L".jpg":n+L".jpg");if(!fs::exists(to,e))break;}
  e.clear();const bool ok=fs::copy_file(from,to,e)&&!e;fprintf(stderr,"[晒船图] %s，%s\n",u8(to).c_str(),ok?"存好了":e.message().c_str());if(ok)dispatch_async(dispatch_get_main_queue(),^{cwShow(u8(to));});cwDone(then,ok?"存在“图片”里的 小航海时代 夹子":"图存不进“图片”夹子");});}
// “存档和日志”那一页要的几样；上回没正常退出，标题出来以后问一次
static void cwDoor(const std::string &app){core_door((void*)carry_do,(void*)carry_bags,(void*)carry_restore,(void*)carry_can,(app+"　资源包 第 "+std::to_string(pack_need.version)+" 版").c_str());core_fresh((void*)fresh_get,(void*)fresh_open,"windows");core_photos((void*)cwPick,(void*)cwGive);}
static void cwCrash(){if(!box::crashed())return;fprintf(stderr,"[搬] 上回没正常退出，问一声\n");if(cwAsk(@"上回游戏没有正常退出。\n要不要把日志发给我们？好查是哪里坏了。",MB_OKCANCEL)==IDOK)carry_do(CARRY_LOGS,^(NSString *w){if(w)cwTell(w);});}
// 双击资源包、存档备份就开游戏。.zip 是系统的类型，不登记。LINK_AT：走查用，写到别处看看写得对不对。只写当前用户那一份登记，不要管理员权限；游戏挪了地方，下回打开自己改过来
static void cwLink(const wchar_t *exe){
 const std::wstring run=L"\""+std::wstring(exe)+L"\" \"%1\"",ico=std::wstring(exe)+L",0";bool fresh=false;const wchar_t *at=_wgetenv(L"LINK_AT");const std::wstring K=at?at:L"Software\\Classes\\";
 for(auto &x:{std::pair<std::wstring,std::wstring>{K+L".hailu",L"hailu.res"},{K+L"hailu.res",L"小航海时代资源包"},{K+L"hailu.res\\DefaultIcon",ico},{K+L"hailu.res\\shell\\open\\command",run},{K+L".hlsave",L"hailu.save"},{K+L"hailu.save",L"小航海时代存档备份"},{K+L"hailu.save\\DefaultIcon",ico},{K+L"hailu.save\\shell\\open\\command",run}}){wchar_t was[2048]=L"";DWORD n=sizeof was;if(!RegGetValueW(HKEY_CURRENT_USER,x.first.c_str(),0,RRF_RT_REG_SZ,0,was,&n)&&x.second==was)continue;fresh=true;RegSetKeyValueW(HKEY_CURRENT_USER,x.first.c_str(),0,REG_SZ,x.second.c_str(),DWORD((x.second.size()+1)*2));}
 if(fresh)SHChangeNotify(SHCNE_ASSOCCHANGED,SHCNF_IDLIST,0,0);}
// 日志开头写清是什么机器
static std::string cwReg(const wchar_t *k,const wchar_t *v){wchar_t b[256]=L"";DWORD n=sizeof b;RegGetValueW(HKEY_LOCAL_MACHINE,k,v,RRF_RT_REG_SZ,0,b,&n);std::string s=u8(fs::path(b));while(!s.empty()&&s.back()==' ')s.pop_back();return s;}
static box::Facts cwFacts(const std::string &app){
 box::Facts a;a.app=app;if(pack_need.version>0)a.pack="要第 "+std::to_string(pack_need.version)+" 版";const wchar_t *B=L"HARDWARE\\DESCRIPTION\\System\\BIOS";MEMORYSTATUSEX m{sizeof m};GlobalMemoryStatusEx(&m);
 a.device=cwReg(B,L"SystemManufacturer")+" "+cwReg(B,L"SystemProductName")+"，"+cwReg(L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",L"ProcessorNameString")+"，内存 "+std::to_string((m.ullTotalPhys+(1ull<<29))>>30)+" GB";for(DWORD i=0;;i++){DISPLAY_DEVICEW d{sizeof d};if(!EnumDisplayDevicesW(0,i,&d,0))break;const std::string n=u8(fs::path(d.DeviceString));if(a.device.find(n)==std::string::npos)a.device+="，"+n;}
 const wchar_t *V=L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";const std::string n=cwReg(V,L"CurrentBuildNumber");a.system=std::string(atoi(n.c_str())>=22000?"Windows 11 ":"Windows 10 ")+cwReg(V,L"DisplayVersion")+"（"+n+"）";return a;}      // 画质不在这儿问：那一问要把显卡叫起来，起不来就连日志都没有
