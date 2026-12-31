// 手机上的入口：定好素材和存档在哪，开一个铺满的画面，交给航行那一层（海面、城镇、海战都在它里面）。
#import "../view.h"
#include "../link.h"
#include "../pipes.h"
#include "../away.h"
#include "../play.h"
#include <unistd.h>
#include <vector>
#include <algorithm>
#import <CoreText/CoreText.h>
MTKView *seaView(CGRect at);                                 // coasts/sailing/source/voyage.inc
void warmPipes();
@interface NSObject(Voyage)
-(void)prepareVoyage;-(void)beginClock;
@end
#define BOX_HERE
#include "../box_apple.inc"
#include "loading.inc"
#include "intake.inc"
#include "../screen.h"
@interface Deck:UIViewController{UIView *sea;Loading *page;}@end
@implementation Deck
-(void)viewDidLoad{[super viewDidLoad];self.view.backgroundColor=UIColor.blackColor;}
// 横过来、量好大小才造海：画布的比例从这里定
-(void)viewDidLayoutSubviews{
    [super viewDidLayoutSubviews];const CGSize z=self.view.bounds.size;if(sea||intake||z.width<z.height||!self.view.window)return;
    if(!parcelRoot){intake=[Intake new];intake.on=self;__weak Deck *me=self;intake.then=^{[me launch];};[intake begin:nil];return;}[self launch];
}
-(void)launch{
    sea=seaView(self.view.bounds);sea.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;[self.view addSubview:sea];warmPipes();[self open:0];
}
// 着色器全备好了、人也在跟前，再造海、进游戏：准备页要放一阵，人多半切走了，后台不许用显卡。备过的不到半秒，直接进；头一次要一分来钟，放准备页（loading.inc）
-(void)open:(int)n{
    if(pipesWarm<99||UIApplication.sharedApplication.applicationState==UIApplicationStateBackground){if(n==12&&!page){page=[[Loading alloc]initWithFrame:self.view.bounds];page.alpha=0;[self.view addSubview:page];[UIView animateWithDuration:.4 animations:^{self->page.alpha=1;}];}
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,50*NSEC_PER_MSEC),dispatch_get_main_queue(),^{[self open:n+1];});return;}
    void(^go)(void)=^{[(id)self->sea prepareVoyage];[self.view.window makeFirstResponder:self->sea];[(id)self->sea beginClock];if(self->page)[self lift:0];};
    if(page)[page finish:^{Away::home(go);}];else go();dispatch_after(dispatch_time(DISPATCH_TIME_NOW,5*NSEC_PER_SEC),dispatch_get_main_queue(),^{carryCrash();});      // 等标题出来
}
// 海面自己的黑幕（标题才有）揭了，再把准备页淡出去
-(void)lift:(int)n{
    if(n<10||[sea valueForKey:@"cover"]){dispatch_after(dispatch_time(DISPATCH_TIME_NOW,50*NSEC_PER_MSEC),dispatch_get_main_queue(),^{[self lift:n+1];});return;}
    Loading *was=page;page=nil;[UIView animateWithDuration:1.2 animations:^{was.alpha=0;} completion:^(BOOL){[was removeFromSuperview];}];
}
// 我们一直请系统收起状态栏，可有的壳子不听（LiveContainer，内测 某位玩家）。露没露着不问系统：折叠机展开时露着它报“收了”，合上以后没画它反倒报“露着”，都在 screen.h 里照让出的边认。
// 让出的边变了、屏幕大小没变，也要重排。SHOW_BAR=1：走查用，叫它露出来
-(void)viewSafeAreaInsetsDidChange{[super viewSafeAreaInsetsDidChange];for(UIView *v in self.view.subviews)[v setNeedsLayout];}
-(BOOL)prefersStatusBarHidden{return !getenv("SHOW_BAR");}-(BOOL)prefersHomeIndicatorAutoHidden{return YES;}
-(UIRectEdge)preferredScreenEdgesDeferringSystemGestures{return UIRectEdgeAll;}
-(UIInterfaceOrientationMask)supportedInterfaceOrientations{return UIInterfaceOrientationMaskLandscape;}
@end
@interface Harbour:UIResponder<UIWindowSceneDelegate>@property(strong) UIWindow *window;@end
@implementation Harbour
-(void)scene:(UIScene*)s willConnectToSession:(UISceneSession*)a options:(UISceneConnectionOptions*)b{for(UIOpenURLContext *u in b.URLContexts)intakeOpen(u.URL);self.window=[[UIWindow alloc]initWithWindowScene:(UIWindowScene*)s];self.window.rootViewController=[Deck new];[self.window makeKeyAndVisible];}
// 先存档（要内核还醒着），等后台线程手上用显卡的活停稳，再停声、停画、停钟。出了这个函数就不许再用显卡，系统总共给几秒
-(void)sceneDidEnterBackground:(UIScene*)s{
    const double a=CACurrentMediaTime();[NSNotificationCenter.defaultCenter postNotificationName:NSApplicationWillTerminateNotification object:nil];
    const double b=CACurrentMediaTime();if(!Away::one().depart(2.5))NSLog(@"退到后台：造海的活没停稳");
    const double c=CACurrentMediaTime();core_away(true);box_state('A');{__block UIBackgroundTaskIdentifier k=[UIApplication.sharedApplication beginBackgroundTaskWithName:@"备份存档" expirationHandler:^{[UIApplication.sharedApplication endBackgroundTask:k];k=UIBackgroundTaskInvalid;}];carryAuto(^{dispatch_async(dispatch_get_main_queue(),^{if(k!=UIBackgroundTaskInvalid)[UIApplication.sharedApplication endBackgroundTask:k];k=UIBackgroundTaskInvalid;});});}fprintf(stderr,"[退后台] 存盘 %.0f 毫秒，等造海 %.0f，停声停画 %.0f\n",1e3*(b-a),1e3*(c-b),1e3*(CACurrentMediaTime()-c));}
-(void)scene:(UIScene*)s openURLContexts:(NSSet<UIOpenURLContext*>*)L{for(UIOpenURLContext *u in L)intakeOpen(u.URL);}      // 在“文件”里点了资源包，或者隔空投送过来的
-(void)sceneWillEnterForeground:(UIScene*)s{box_state('R');Away::one().back();core_away(false);}
@end
@interface Helm:UIResponder<UIApplicationDelegate>@end
@implementation Helm
-(BOOL)application:(UIApplication*)a didFinishLaunchingWithOptions:(NSDictionary*)o{
    a.idleTimerDisabled=YES;return YES;}
-(UISceneConfiguration*)application:(UIApplication*)a configurationForConnectingSceneSession:(UISceneSession*)s options:(UISceneConnectionOptions*)o{UISceneConfiguration *c=[[UISceneConfiguration alloc]initWithName:nil sessionRole:s.role];c.delegateClass=Harbour.class;return c;}
@end
int main(int argc,char **argv){@autoreleasepool{
    NSString *const mine=NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory,NSUserDomainMask,YES)[0];
    // 素材分两处：常改的随 app，在应用包的 game/ 里；大的在资源包里，头一次打开时导入。两边合成一棵树，摆法和电脑上的 main/ 一样，程序照旧从 coasts/sailing 往外找。没有资源包就先待在应用自己的 game/ 里，把导入那一页画出来
    NSString *own=[NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"game"],*home=[NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory,NSUserDomainMask,YES)[0] stringByAppendingPathComponent:@"res"];
    parcel=new Parcel(own,home);if(parcel->need.version<0){NSLog(@"应用包里没有 res.txt");abort();}boxApple(mine,parcel->need.version);const double t0=CACurrentMediaTime();if(!parcelUp())chdir([own stringByAppendingPathComponent:@"main/coasts/sailing"].fileSystemRepresentation);fprintf(stderr,"[资源包] 要第 %d 版，%s，%.0f 毫秒\n",parcel->need.version,parcelRoot?"有":"没有",1e3*(CACurrentMediaTime()-t0));
    NSString *const v=[mine stringByAppendingPathComponent:@"voyage"];if(Carry::settle(v.fileSystemRepresentation))fprintf(stderr,"[备份] 恢复的存档换上了\n");playSet(v);carryDoor(parcel->need.version);extern void (*goods_say)();goods_say=[]{carryAsk(@"读不到素材",@"请关掉游戏，再点一次图标打开。",@[@"关掉游戏"],^(int){carryAgain();});};
    return UIApplicationMain(argc,argv,nil,NSStringFromClass(Helm.class));
}}
