// “存档和日志”那一页按下去的几样，安卓这头（接口见 main/app/carry_do.h）。弹框、选文件、分享、写“下载”都在 Hold.java，怎么装、怎么认、怎么换上都在共用的 main/app/carry.h。
// 备份出两份：files/存档备份/ 里一份（列得出、随时能恢复），“下载/小航海时代/存档备份”里一份（卸载了还在）。只留哪几份由 carry.h 的 stale 定，两处一样。
#include "app/carry_do.h"
#include "app/box.h"
#include "app/link.h"
#include "fresh.inc"
extern "C" void shell_share(const char *file,const char *title);extern "C" void shell_keep(const char *file,const char *name);extern "C" void shell_reopen(void);extern "C" void shell_picture(const char *file);
static std::string carryOwn,carryTmp,carryWho;               // 应用自己的夹子、缓存夹、“安卓 版本”
static std::string carryVoyage(){return carryOwn+"/voyage";}static std::string carryBox(){return carryOwn+"/存档备份";}
static bool carryLive;                                      // 游戏开起来了：恢复要重开才换得上。还在导入页，当场就能换
// 问一句，回第几个按钮，点了别处是 -1。用系统的框：在哪一页上都弹得出来
static void(^carryAnswer)(int);
static void carryAsk(const std::string &words,std::initializer_list<const char*> picks,void(^then)(int));
static void carryMain(void(^go)(void)){dispatch_async(dispatch_get_main_queue(),go);}
static void carryBack(void(^go)(void)){dispatch_async(dispatch_get_global_queue(0,0),go);}
static NSString *carryWords(const std::string &s){return s.empty()?nil:@(s.c_str());}
// 自动的那份：退到后台、存完盘以后叫，后台线程上做。没变化不出
static void carryAuto(){static std::mutex one;std::unique_lock<std::mutex> l(one,std::try_to_lock);if(!l)return;const auto b=Carry::pack(carryVoyage(),carryBox(),carryWho,false);if(!b.path.empty())shell_keep(b.path.c_str(),Carry::leaf(b.path).c_str());else if(!b.no.empty()&&!b.none)fprintf(stderr,"[备份] %s\n",b.no.c_str());}
static void carrySave(void){if(carryLive)[NSNotificationCenter.defaultCenter postNotificationName:@"备份前存盘" object:nil];}      // 海上的先记下来，听的人在 encounter.inc
static void carryBackup(void(^then)(NSString*)){carrySave();carryBack(^{const auto b=Carry::pack(carryVoyage(),carryBox(),carryWho,true);if(!b.path.empty()){shell_keep(b.path.c_str(),Carry::leaf(b.path).c_str());shell_share(b.path.c_str(),"存档备份");}
    NSString *s=b.no.empty()?@"备份好了，在“下载”里的 小航海时代 › 存档备份。":@(b.no.c_str());carryMain(^{then(s);});});}
// 这份备份是谁的：“拉斐尔·卡斯特罗”“李华梅”，怎么拼在 carry.h。原存档里是国标码
static std::string carryHero(const Carry::Bag &b){CFStringRef c=CFStringCreateWithCString(NULL,b.hero.c_str(),kCFStringEncodingGB_18030_2000);if(!c)return "";char u[256]="";CFStringGetCString(c,u,sizeof u,kCFStringEncodingUTF8);CFRelease(c);return u;}
static std::string carryDay(time_t t){char s[64];struct tm q;localtime_r(&t,&q);strftime(s,sizeof s,"%Y 年 %-m 月 %-d 日 %H:%M",&q);return s;}
void carry_restore(NSString *path,void(^then)(NSString*)){
    const std::string p=path.UTF8String;carryBack(^{Carry::Files F;const auto b=Carry::peek(p,F);const std::string no=b.no,ask="恢复这份存档吗？\n"+(b.no.empty()?carryHero(b):"")+"，第 "+std::to_string(b.day)+" 日，共 "+std::to_string(b.slots)+" 格存档。\n"+carryDay(b.when)+" 在 "+b.from.substr(0,b.from.find(' '))+" 上备份的。\n现在的存档会全部换掉，换之前会先替你备份一份。";
        carryMain(^{if(!no.empty()){then(@(no.c_str()));return;}
            carryAsk(ask,{"恢复","不恢复"},^(int k){if(k){then(nil);return;}carrySave();
                carryBack(^{const auto r=Carry::restore(p,carryVoyage(),carryBox(),carryWho);for(auto &n:Carry::list(carryBox()))if(n.find(Carry::BEFORE)!=n.npos)shell_keep((carryBox()+"/"+n).c_str(),n.c_str());const std::string bad=r.no;
                    const bool now=bad.empty()&&!carryLive&&Carry::settle(carryVoyage());fprintf(stderr,"[恢复] %s\n",bad.empty()?now?"换上了":"装好了，等重开":bad.c_str());
                    carryMain(^{if(!bad.empty()){then(@(bad.c_str()));return;}if(now){then(@"存档恢复好了。");return;}
                        carryAsk("存档装好了。\n要重新打开游戏才会换上。进来以后从“载入存档”接着玩。",{"重新打开"},^(int){then(nil);shell_reopen();});});});});});});}
void carry_bags(void(^then)(NSArray<NSDictionary*>*)){carryBack(^{NSMutableArray *a=[NSMutableArray new];for(auto &b:Carry::bags(carryBox()))[a addObject:@{@"path":@(b.path.c_str()),@"when":[NSDate dateWithTimeIntervalSince1970:double(b.when)],@"from":@(b.from.substr(0,b.from.find(' ')).c_str()),@"slots":@(b.slots),@"hero":@(carryHero(b).c_str()),@"day":@(b.day),@"before":@(b.path.find(Carry::BEFORE)!=b.path.npos)}];carryMain(^{then(a);});});}
static void(^carryPicked)(NSString*);
// 只有日志，不带存档，也不问：玩家不知道该选哪个。真要存档，请 TA 从“备份存档”发
static void carryLogs(void(^then)(NSString*)){box::crashed();carryBack(^{Carry::Files F;for(auto &p:box::pages())F.push_back({p.name,p.text});const auto b=Carry::logs(F,carryTmp+"/日志");if(!b.path.empty())shell_share(b.path.c_str(),"小航海时代日志");NSString *s=carryWords(b.no);carryMain(^{then(s);});});}      // box::crashed：已经在发了，“上回没正常退出”那一问就不用再问
// 上回没正常退出，问一次。导入页一开就问；平常等标题出来
static void carryCrash(void){if(box::crashed())carryAsk("上回游戏没有正常退出。\n要不要把日志发给我们？好查是哪里坏了。",{"发日志","不用了"},^(int k){if(!k)carry_do(CARRY_LOGS,^(NSString *s){if(s)shell_say(s.UTF8String);});});}
// ---------- 捏船的“收图纸”“晒船图”（core_photos，说明在 main/app/link.h） ----------
static void(^photoThen)(NSString*);static void(^photoSaid)(NSString*);
// 挑来的只有文件号：抄成自己的临时文件再交进去，那边认完会删。没挑回 nil，挑了打不开回空字
static void photoGot(int fd){
    void(^then)(NSString*)=photoThen;photoThen=nil;if(!then){if(fd>=0)close(fd);return;}if(fd<0){then(fd==BRING_GONE?nil:@"");return;}
    carryBack(^{const std::string p=carryTmp+"/收来的图";std::string b(1<<20,0),all;bool ok=true;for(ssize_t n;(n=read(fd,b.data(),b.size()))!=0;){if(n<0&&errno==EINTR)continue;if(n<0||all.size()>(64u<<20)){ok=false;break;}all.append(b.data(),n);}close(fd);ok=ok&&Carry::spill(p,all);carryMain(^{then(ok?@(p.c_str()):@"");});});}
static void photoKept(bool ok){void(^then)(NSString*)=photoSaid;photoSaid=nil;if(then)then(ok?@"存进相册了，在“小航海时代”里":@"图没能存进相册，看看还有没有空地方");}
static void photoPick(void(^then)(NSString*)){photoThen=then;shell_choose(BRING_PHOTO);}
static void photoGive(NSString *path,void(^then)(NSString*)){photoSaid=then;shell_picture(path.fileSystemRepresentation);}
static void carryDoor(void){core_photos((void*)photoPick,(void*)photoGive);const char *v=getenv("APP_VERSION");core_door((void*)carry_do,(void*)carry_bags,(void*)carry_restore,(void*)carry_can,((v&&*v?std::string(v):std::string("自己编的"))+"　资源包 第 "+std::to_string(pack_need.version)+" 版").c_str());core_fresh((void*)fresh_get,(void*)fresh_open,"android");}      // 交给“存档和日志”那一页，不交就不出那一页
bool carry_can(int what){return what!=CARRY_FOLDER;}
void carry_do(int what,void(^then)(NSString*)){
    if(what==CARRY_BACKUP)carryBackup(then);else if(what==CARRY_LOGS)carryLogs(then);else if(what==CARRY_RESTORE){carryPicked=then;shell_choose(BRING_BOOK);}else then(nil);}
// 系统选文件选来的一份，或者在别的应用里点了、分享过来的存档备份。先抄成自己的临时文件：选来的只有文件号
static void carryGot(int fd){
    void(^then)(NSString*)=carryPicked?:^(NSString *s){if(s)carryAsk(s.UTF8String,{"好"},^(int){});};carryPicked=nil;if(fd<0){then(fd==BRING_GONE?nil:@"打不开这个文件，请重新选一次。");return;}
    carryBack(^{const std::string p=carryTmp+"/收来的备份.hlsave";std::string b(1<<20,0),all;bool ok=true;for(ssize_t n;(n=read(fd,b.data(),b.size()))!=0;){if(n<0&&errno==EINTR)continue;if(n<0||all.size()>(256u<<20)){ok=false;break;}all.append(b.data(),n);}close(fd);ok=ok&&Carry::spill(p,all);
        carryMain(^{if(ok)carry_restore(@(p.c_str()),then);else then(@"打不开这个文件，请重新选一次。");});});}
