// 头一次打开：手上还没有这版 app 要的资源包，在准备那一页上导入（样子和文字照 app/ios/intake.inc）。抄和核在 bring.cpp，选文件在 Sea.java。
// 选来的那份只读不动，抄好以后问一句要不要删。抄到一半退出去了，下回打开自己接着来，不用再选；是那份文件自己不行，就停在这一页，写清上回为什么没成。
// 页上只有这几样（作者 2026-12-26 嫌选项多，太复杂）：自己找到对的，不问，直接导；没有，一句话，一颗“选资源包”；拿来的不对，一句话说差在哪，一颗“换一个”；“发日志”小小的放在角上。
// 只有选文件时没选就退回来的，才多一颗“帮我找”：安卓要全部文件的权限才翻得了“下载”，点了才要。拿文件的都在 Hold.java。
#include "parcels.h"
#include "app/carry.h"
#include "app/carry_do.h"
#define BOX_HERE
#include "app/box.h"
static Carry::Need bringNeed(){return {pack_need.version,pack_need.sum};}
// 认一个打开了的文件。从头往后读的管子（网盘给的）看不了开头，回 SHUT，只好边抄边认
static Carry::Look bringLook(int fd,int64_t size,const std::string &name){return Carry::look([fd](void *to,int64_t at,size_t n)->int64_t{size_t k=0;while(k<n){const auto g=pread(fd,(char*)to+k,n-k,at+int64_t(k));if(g<0&&errno==EINTR)continue;if(g<0)return -1;if(!g)break;k+=g;}return int64_t(k);},size>0?size:-1,name,bringNeed());}
static Prep *bringPage;static void(^bringThen)(void);static bool bringing;
// 页面上问一句，也记进日志：说了什么、有哪几颗按钮
static void bringPut(NSString *words,NSArray<NSString*> *picks,void(^then)(int)){fprintf(stderr,"[资源包] 说：%s［%s］\n",[words stringByReplacingOccurrencesOfString:@"\n" withString:@" "].UTF8String,[picks componentsJoinedByString:@"｜"].UTF8String);[bringPage ask:words picks:picks then:then];}
enum{BRING_FIRST,BRING_OTHER,BRING_LOST};static void bringAsk(NSString *no,int how=BRING_OTHER);      // 按钮：选资源包；换一个；选资源包、帮我找
extern "C" void shell_choose(int what);extern "C" void shell_fetch(const char *uri);extern "C" void shell_say(const char *words);
enum{BRING_FILE,BRING_AGAIN,BRING_DROP,BRING_FORGET,BRING_SEARCH,BRING_BOOK,BRING_PHOTO};      // 选文件；上回没抄完的那份再拿来；删掉选来的那份；不删，忘了它；帮我找；选存档备份；挑一张图。和 Hold.java 同一套数
enum{BRING_GONE=-1,BRING_SHUT=-2,BRING_NONE=-3,BRING_NOLEAVE=-4};      // 没有文件号时：没选；打不开；找过了，没有；没给权限
static bool bringHas;static std::string bringDir;static bool bringUp();          // 手上有没有；资源包在哪个夹子；重认两个包，齐了回真
@implementation Prep(Hand) -(void)touchesBegan:(NSSet<UITouch*>*)s withEvent:(UIEvent*)e{} -(void)touchesMoved:(NSSet<UITouch*>*)s withEvent:(UIEvent*)e{}
-(void)touchesEnded:(NSSet<UITouch*>*)s withEvent:(UIEvent*)e{const CGPoint p=[s.anyObject locationInView:self];[self tapped:CGPointMake(p.x,self.bounds.size.height-p.y)];} @end
// 上回没导成、怪那份文件自己（坏了、没下完、不是这一版）：记下哪一份、说过什么。下回打开先把这句说出来，不再自动拿它去试；玩家自己再选，哪怕还是它，照样试。原来那份不删。中途退出、没空间不记，下回自己接着抄
static std::string bringId,sourId,sourWords;static bool bringAuto;      // 正在导哪一份；上回不行的是哪一份、什么话；眼下这一份是程序自己拿来的，不是玩家选的
static std::string bringName(int fd,int64_t size,const std::string &name){struct stat s;return name+"|"+std::to_string((long long)size)+"|"+(!fstat(fd,&s)&&S_ISREG(s.st_mode)?std::to_string((long long)s.st_mtime):"");}
static void sourRead(){std::string t;sourId=sourWords="";const std::string for_=pack_need.sum+"\n";if(Carry::slurp(bringDir+".why",t)&&!t.compare(0,for_.size(),for_)){t=t.substr(for_.size());const size_t k=t.find('\n');if(k!=t.npos)sourId=t.substr(0,k),sourWords=t.substr(k+1);}}      // 换了版、要的不是那一版了，那句话就作废
static void sourKeep(const std::string &no){sourId=bringId;for(char &c:sourId)if(c=='\n')c=' ';sourWords=no;Carry::spill(bringDir+".why",pack_need.sum+"\n"+sourId+"\n"+no);}
static NSString *sourSaid(){return [@"上回没导成。\n" stringByAppendingString:@(sourWords.c_str())];}
static void bringLeave(){void(^go)(void)=bringThen;bringThen=nil;Prep *p=bringPage;bringPage=nil;bringHas=true;p.meter=nullptr;go();[p removeFromSuperview];}
static void carryGot(int fd);
static struct{int fd=-1;int64_t size;bool drop;std::string name;} bringLate;      // 点着资源包开起来的，页面还没出来，先拿着
// 抄完了。no 是给玩家看的话，空着就是好了；candrop：那边许不许删
static void bringOver(std::string no,double t,bool candrop){
    bringPage.second=NO;    if(no.empty()&&!bringUp())bring_ours=true,no="资源包没能装好，请重新导入一次。";fprintf(stderr,"[资源包] 导入 %.1f 秒：%s\n",CACurrentMediaTime()-t,no.empty()?"好了":no.c_str());NSString *said=no.empty()?nil:@(no.c_str());
    dispatch_async(dispatch_get_main_queue(),^{bringing=false;if(said){if(!bring_ours){sourKeep(no);shell_choose(BRING_FORGET);}bringAsk(said);return;}unlink((bringDir+".why").c_str());if(!candrop){shell_choose(BRING_FORGET);bringLeave();return;}
        bringPut(@"资源包导入好了，原来那个文件用不着了。\n删掉它，能腾出约 2.9 GB。",@[@"删掉",@"留着"],^(int k){shell_choose(k?BRING_FORGET:BRING_DROP);bringLeave();});});}
static void bringGo(std::string(^work)(void),bool candrop){bringing=true;bring_done=0;[bringPage ask:nil picks:nil then:nil];dispatch_async(dispatch_get_global_queue(0,0),^{const double t=CACurrentMediaTime();bringOver(work(),t,candrop);});}
// Java 那头拿到了：fd 归我们
static void bringGot(int fd,int64_t size,bool candrop,std::string name){dispatch_async(dispatch_get_main_queue(),^{
    if(char h[38];fd>=0&&pread(fd,h,38,0)==38&&!memcmp(h,"PK\3\4",4)&&!memcmp(h+30,"save.tsv",8)){shell_choose(BRING_FORGET);carryGot(fd);return;}      // 是存档备份，不是资源包
    if(!bringPage){if(fd<0){if(fd==BRING_SHUT)shell_say("打不开这个文件，请重新选一次。");return;}if(!bringHas){if(bringLate.fd>=0)close(bringLate.fd);bringLate={fd,size,candrop,name};return;}      // 页面还没出来；已经导过了就说一声
        if(bringLook(fd,size,name).kind==Carry::GOOD)shell_say("资源包早就导入好了，这个文件可以删掉。");shell_choose(BRING_FORGET);close(fd);return;}
    if(bringing){if(fd>=0)close(fd);return;}
    if(fd<0){if(fd==BRING_GONE)bringAsk(@"还没有选资源包。\n忘了放在哪儿，就点“帮我找”。",BRING_LOST);else if(fd==BRING_NONE)bringAsk([NSString stringWithFormat:@"手机里没有找到第 %d 版资源包。\n下载好以后，再来选它。",pack_need.version],BRING_FIRST);else if(fd==BRING_NOLEAVE)bringAsk(@"没有这个权限，就没法帮你找。\n点“选资源包”自己选，也一样能导入。",BRING_FIRST);else bringAsk(@"打不开这个文件，请重新选一次。");return;}
    bringId=bringName(fd,size,name);if(bringAuto&&!sourWords.empty()&&bringId==sourId){fprintf(stderr,"[资源包] 还是上回不行的那份，不再试\n");close(fd);shell_choose(BRING_FORGET);bringAsk(sourSaid());return;}
    struct stat s;if(!fstat(fd,&s)&&S_ISREG(s.st_mode)){const auto k=bringLook(fd,size,name);const std::string no=Carry::say(k,bringNeed());if(!no.empty()){close(fd);sourKeep(no);shell_choose(BRING_FORGET);fprintf(stderr,"[资源包] 导入 0.0 秒：%s\n",no.c_str());bringAsk(@(no.c_str()));return;}}      // 网盘给的可能是一根管子，看不了开头，边抄边认
    bringGo(^{return bring(fd,size,bringDir);},candrop);});}
// 按路径翻：帮我找、看应用自己的夹子。找到对的直接导，解压开的一样；不对的说差在哪。aloud：玩家点的，没有也要说一声
static void bringHunt(std::string root,bool aloud){dispatch_async(dispatch_get_global_queue(0,0),^{
    Carry::Hunt h;h.roots={root};const auto L=Carry::hunt(h,bringNeed());if(L.empty()){if(aloud)bringGot(BRING_NONE,0,false,"");return;}const auto k=L[0];const std::string p=k.path,no=Carry::say(k,bringNeed());fprintf(stderr,"[资源包] 找到 %s\n",p.c_str());
    dispatch_async(dispatch_get_main_queue(),^{if(!bringPage||bringing)return;if(!no.empty())bringAsk(@(no.c_str()));else if(k.kind==Carry::OPENED){bringId=p;if(bringAuto&&p==sourId&&!sourWords.empty()){fprintf(stderr,"[资源包] 还是上回不行的那份，不再试\n");bringAsk(sourSaid());return;}bringGo(^{return bring_loose([p](const char *n){return open((p+"/"+n).c_str(),O_RDONLY|O_CLOEXEC);},bringDir);},false);}else{[bringPage ask:@"正在打开" picks:nil then:nil];shell_fetch(p.c_str());}});});}
static void bringAsk(NSString *no,int how){
    bringPage.second=how==BRING_LOST;
    bringPut(no?:[NSString stringWithFormat:@"还要导入资源包才能开始玩。\n要用第 %d 版，约 2.9 GB，下载好以后在这里选它。",pack_need.version],how==BRING_LOST?@[@"选资源包",@"帮我找"]:how==BRING_OTHER?@[@"换一个"]:@[@"选资源包"],^(int k){bringAuto=false;if(k)[bringPage ask:@"正在找资源包" picks:nil then:nil];shell_choose(k?BRING_SEARCH:BRING_FILE);});}
static void bringCry(Prep *p){[p corner:@"发日志" then:^{carry_do(CARRY_LOGS,^(NSString *s){if(s)shell_say(s.UTF8String);});}];}static void carryCrash(void);
static void bringOpen(NSView *in,void(^then)(void)){bringThen=then;bringPage=[[Prep alloc]initWithFrame:in.bounds];bringPage.what=@"正在导入资源包";bringPage.meter=&bring_done;[in addSubview:bringPage];bringCry(bringPage);sourRead();if(sourWords.empty())bringAsk(nil,BRING_FIRST);else bringAsk(sourSaid());carryCrash();
    if(bringLate.fd>=0){auto l=bringLate;bringLate={};bringGot(l.fd,l.size,l.drop,l.name);}else{bringAuto=true;shell_choose(BRING_AGAIN);}}
