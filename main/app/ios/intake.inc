// 头一次打开：手上还没有资源包，在准备那一页上导入。先翻自己的夹子（“文件”里看得见的那个，电脑上“访达”里也能往里拖），几层都翻；翻到对的就直接导，不问（作者 2026-12-26：两个选项太复杂）。没翻到才出一个钮，不对的才说一句差在哪。
// 别的路：在“文件”里点它、从别处分享过来、隔空投送、这一页上选，选文件、选它在的夹子都行。都只看内容，不看名字和后缀。
// 认包、找包、怎么说在 ../carry.h，解包、接着上回的在 ../parcel.h。放在自己夹子里的边解边截，不占两份；别处的只读不动，解完问一句要不要删。
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include "../parcel.h"
#include "../carry_apple.inc"
static Parcel *parcel;static NSString *parcelRoot;           // 树搭好了就有
static bool parcelUp(void){std::string r;if(!parcel->have()||!parcel->tree(r))return false;parcelRoot=[@(r.c_str()) stringByAppendingString:@"/main/coasts/sailing"];return !chdir(parcelRoot.fileSystemRepresentation);}
@interface Intake:NSObject{Loading *page;std::atomic<float> done;BOOL busy;NSURL *other;}
@property(weak) UIViewController *on;@property(copy) void(^then)(void);
-(void)begin:(NSString*)words;-(void)take:(NSURL*)u;
@end
static Intake *intake;static NSMutableArray<NSURL*> *intakeLate;      // 点着文件开起来的，页面还没出来，先记着
static bool intakeMine(NSURL *u){return [u.URLByResolvingSymlinksInPath.path hasPrefix:[NSURL fileURLWithPath:NSHomeDirectory()].URLByResolvingSymlinksInPath.path];}
static bool intakeCopy(NSURL *u){return intakeMine(u)&&[u.path containsString:@"/tmp/"];}      // 选文件时抄进来的那份（见 carryOdd）：玩家自己那份还在原处，我们删不着
static void intakeTidy(NSURL *u){if(intakeMine(u)&&([u.path containsString:@"/Documents/Inbox/"]||intakeCopy(u)))[NSFileManager.defaultManager removeItemAtURL:u error:nil];}      // 系统替我们抄进来的那份，用不上就删；玩家自己放的不碰
// 从外头点进来、分享进来的：存档备份就恢复，资源包就导入
static void intakeOpen(NSURL *u){
    if(intake){[intake take:u];return;}if(!parcelRoot){if(!intakeLate)intakeLate=[NSMutableArray new];[intakeLate addObject:u];return;}
    dispatch_async(carryLine(),^{__block bool bag=false;__block Carry::Look L;carryRead(u,^(const std::string &p){Carry::Files F;bag=Carry::peek(p,F).no.empty();if(!bag)L=Carry::look(p,parcel->want());});dispatch_async(dispatch_get_main_queue(),^{
        void(^say)(NSString*)=^(NSString *w){intakeTidy(u);if(w)carryAsk(carryApp(),w,@[@"知道了"],^(int){});};if(bag)carryBring(u,say);else say(L.kind==Carry::GOOD?@"资源包已经导入过了，不用再导。":@(Carry::say(L,parcel->want()).c_str()));});});}
@implementation Intake
-(void)begin:(NSString*)words{
    UIView *v=_on.view;if(!page){page=[[Loading alloc]initWithFrame:v.bounds];page.what=@"正在导入资源包";page.meter=&done;[v addSubview:page];[NSNotificationCenter.defaultCenter addObserver:self selector:@selector(back) name:UIApplicationDidBecomeActiveNotification object:nil];}
    if(!words)if(NSURL *u=intakeLate.firstObject){[intakeLate removeObject:u];[self take:u];return;}
    NSString *mine=@(parcel->inbox().c_str());if(!words&&[NSFileManager.defaultManager fileExistsAtPath:mine]){[self take:[NSURL fileURLWithPath:mine]];return;}      // 上回解到一半的，自己接着
    if(words)[self ask:words pick:@"换一个"];else{[page ask:@"正在找资源包" picks:nil then:nil];[self seek:YES];}
}
-(void)ask:(NSString*)words pick:(NSString*)name{__weak Intake *me=self;[page ask:words picks:@[name] then:^(int){carryChoose(nil,^(NSURL *u){if(u)[me take:u];});}];}
// 翻自己的夹子：对的直接导，不对的说为什么。first：头一回，什么也没翻到就请玩家选；切出去又回来的，没翻到就不动
-(void)seek:(BOOL)first{
    if(busy||other)return;NSString *d=carryUser(NSDocumentDirectory);dispatch_async(carryLine(),^{Carry::Hunt h;h.roots={d.fileSystemRepresentation};const auto L=Carry::hunt(h,parcel->want());
        dispatch_async(dispatch_get_main_queue(),^{if(self->busy||self->other||!self->page)return;
            if(L.empty()){if(first)[self ask:[NSString stringWithFormat:@"还要导入资源包才能开始玩。\n要用第 %d 版，约 2.9 GB，下载好以后在这里选它。",parcel->need.version] pick:@"选资源包"];return;}
            const auto &x=L[0];if(x.kind==Carry::GOOD||x.kind==Carry::OPENED)[self take:[NSURL fileURLWithPath:@(x.path.c_str())]];else [self ask:@(Carry::say(x,parcel->want()).c_str()) pick:@"换一个"];});});}
-(void)back{[self seek:NO];}
-(void)take:(NSURL*)u{
    if(busy)return;busy=YES;done=0;[page ask:@"正在找资源包" picks:nil then:nil];const BOOL ours=intakeMine(u);
    __block UIBackgroundTaskIdentifier more=[UIApplication.sharedApplication beginBackgroundTaskWithName:@"导入资源包" expirationHandler:^{[UIApplication.sharedApplication endBackgroundTask:more];more=UIBackgroundTaskInvalid;}];      // 切出去也尽量做完；做不完，回来接着
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{
        __block NSString *no=nil,*from=nil;const double t=CACurrentMediaTime();const auto want=parcel->want();const BOOL door=!ours&&[u startAccessingSecurityScopedResource];
        auto go=^(const std::string &f,BOOL mine){from=@(f.c_str());dispatch_async(dispatch_get_main_queue(),^{[self->page ask:nil picks:nil then:nil];});no=parcel->take(f,mine,[self](double d){self->done=float(d);});};
        // 认：点的是文件就看文件，是夹子就往里翻
        auto at=^(const std::string &p){
            if(p==parcel->inbox()){go(p,YES);return;}auto L=Carry::look(p,want);if(L.kind==Carry::ALIEN&&Carry::isdir(p)){Carry::Hunt h;h.roots={p};const auto v=Carry::hunt(h,want);if(v.empty()){no=@(Carry::nothing(want).c_str());return;}L=v[0];}
            if(L.kind!=Carry::GOOD&&L.kind!=Carry::OPENED){Carry::Files F;no=L.kind==Carry::ALIEN&&Carry::peek(p,F).no.empty()?@"这是存档备份。先把资源包导入好，进了游戏再恢复它。":@(Carry::say(L,want).c_str());return;}
            if(ours&&L.kind==Carry::GOOD){const std::string mine=parcel->inbox();if(rename(L.path.c_str(),mine.c_str()))no=@(Carry::say({Carry::SHUT},want).c_str());else go(mine,YES);}else go(L.path,ours);};
        if(ours)at(u.path.fileSystemRepresentation);
        else{__block BOOL got=NO;[[[NSFileCoordinator alloc]initWithFilePresenter:nil] coordinateReadingItemAtURL:u options:0 error:nil byAccessor:^(NSURL *q){got=YES;at(q.fileSystemRepresentation);}];if(!got)no=@"没能取到这个文件，请重新选一次。";}      // 在云盘里的，系统先下载
        const bool up=!no&&parcel->have()&&parcelUp();if(!no&&!up)no=@"资源包没能装好，请重新导入一次。";fprintf(stderr,"[资源包] 导入 %.1f 秒：%s\n",CACurrentMediaTime()-t,no?no.UTF8String:"好了");
        dispatch_async(dispatch_get_main_queue(),^{self->busy=NO;if(more!=UIBackgroundTaskInvalid)[UIApplication.sharedApplication endBackgroundTask:more];
            if(no){if(door)[u stopAccessingSecurityScopedResource];intakeTidy(u);[self begin:no];return;}
            if(ours&&intakeCopy(u)){intakeTidy(u);self->other=u;[self->page ask:@"资源包导入好了。\n你选的那份还在“文件”里，用不着了，可以去删掉，能腾出约 2.9 GB。" picks:@[@"知道了"] then:^(int){[self leave];}];return;}
            if(ours){[self leave];return;}self->other=u;
            [self->page ask:@"资源包导入好了，原来那份用不着了。\n删掉它，能腾出约 2.9 GB。" picks:@[@"删掉",@"留着"] then:^(int k){
                if(!k)[[[NSFileCoordinator alloc]initWithFilePresenter:nil] coordinateWritingItemAtURL:[NSURL fileURLWithPath:from] options:NSFileCoordinatorWritingForDeleting error:nil byAccessor:^(NSURL *q){[NSFileManager.defaultManager removeItemAtURL:q error:nil];}];
                if(door)[u stopAccessingSecurityScopedResource];[self leave];}];});});
}
-(void)leave{[NSNotificationCenter.defaultCenter removeObserver:self];Loading *was=page;page=nil;intake=nil;_then();[was.superview bringSubviewToFront:was];[UIView animateWithDuration:.8 animations:^{was.alpha=0;} completion:^(BOOL){[was removeFromSuperview];}];}
@end
