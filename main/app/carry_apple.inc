// “存档和日志”按下去做的事，iPhone、iPad、Mac 的真身（carry_do.h）。存档怎么装、怎么换在 carry.h，日志在 box.h；这里只管放在哪、弹什么框、怎么交到玩家手上。
// 备份放在玩家看得见的地方：iPhone 是“文件”里本应用的夹子，Mac 是“文稿”。读写都在 carryLine 上，一件一件来，不占画面那条线
#include <dlfcn.h>
#include "carry_do.h"
#include "carry.h"
#include "box.h"
#include "link.h"
#include "fresh_apple.inc"
#if TARGET_OS_IPHONE
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import <PhotosUI/PhotosUI.h>
#endif
static dispatch_queue_t carryLine(void){static dispatch_queue_t q;static dispatch_once_t o;dispatch_once(&o,^{q=dispatch_queue_create("搬进搬出",dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,QOS_CLASS_UTILITY,0));});return q;}
static NSString *carryApp(void){return [NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleDisplayName"]?:@"小航海时代";}
static std::string carryWho(void){NSDictionary *d=NSBundle.mainBundle.infoDictionary;return [NSString stringWithFormat:@"%@ %@.%@",TARGET_OS_IPHONE?@"iPhone":@"Mac",d[@"CFBundleShortVersionString"]?:@"0",d[@"CFBundleVersion"]?:@"0"].UTF8String;}
static std::string carryVoyage(void){const char *v=getenv("SEA_VOYAGE");return v?v:"";}
static NSString *carryUser(NSSearchPathDirectory d){return NSSearchPathForDirectoriesInDomains(d,NSUserDomainMask,YES)[0];}
// 这份备份是谁的、玩到哪天：“拉斐尔·卡斯特罗，第 7 日”
static NSString *carryHero(const Carry::Bag &b){return (NSString*)CFBridgingRelease(CFStringCreateWithBytes(NULL,(const UInt8*)b.hero.data(),b.hero.size(),kCFStringEncodingGB_18030_2000,false))?:@"";}
// 备份的夹子；carryPlace 是跟玩家说的那句“在哪”。Mac 上“文稿”要玩家点头才让写，不点头就留在应用自己的夹子里，按“打开夹子”照样看得见
static std::string carryDir(void){static std::string d;static dispatch_once_t o;dispatch_once(&o,^{
#if TARGET_OS_IPHONE
    d=[carryUser(NSDocumentDirectory) stringByAppendingPathComponent:@"存档备份"].fileSystemRepresentation;
#else
    const char *t=getenv("HAILU_HOME");NSString *own=t&&*t?@(t):[carryUser(NSApplicationSupportDirectory) stringByAppendingPathComponent:@"小航海时代"];d=[(t&&*t?own:[carryUser(NSDocumentDirectory) stringByAppendingPathComponent:@"小航海时代"]) stringByAppendingPathComponent:@"存档备份"].fileSystemRepresentation;
    if(!Carry::make(d)||Carry::put(d,"试写",".").empty()){fprintf(stderr,"[备份] “文稿”写不进去：%s，改放应用自己的夹子\n",strerror(errno));d=[own stringByAppendingPathComponent:@"存档备份"].fileSystemRepresentation;}unlink((d+"/试写").c_str());
#endif
    });return d;}
static NSString *carryPlace(void){
#if TARGET_OS_IPHONE
    return [NSString stringWithFormat:@"“文件”里的 %@ › %@ › 存档备份",UIDevice.currentDevice.userInterfaceIdiom==UIUserInterfaceIdiomPad?@"我的 iPad":@"我的 iPhone",carryApp()];
#else
    return carryDir().find("/Documents/")!=std::string::npos?@"“文稿”里的 小航海时代 › 存档备份":@"应用自己的夹子里，按“打开夹子”就能看到";
#endif
}
// 存完盘以后叫：有变化就留一份。没成只记日志，不拦人
static void carryAuto(void(^then)(void)){const std::string v=carryVoyage();if(v.empty()||getenv("NO_BACKUP")){      // NO_BACKUP：测试局用，别往玩家的“存档备份”里留
    if(then)then();return;}dispatch_async(carryLine(),^{const double t=CFAbsoluteTimeGetCurrent();const auto b=Carry::pack(v,carryDir(),carryWho(),false);if(!b.same&&!b.none)fprintf(stderr,"[备份] %s %.0f 毫秒\n",b.no.empty()?Carry::leaf(b.path).c_str():b.no.c_str(),1e3*(CFAbsoluteTimeGetCurrent()-t));if(then)then();});}
// ---------- 弹框 ----------
#if TARGET_OS_IPHONE
static UIViewController *carryTop(void){UIWindow *w=nil;for(UIScene *s in UIApplication.sharedApplication.connectedScenes)if([s isKindOfClass:UIWindowScene.class])for(UIWindow *x in ((UIWindowScene*)s).windows)if(x.isKeyWindow||!w)w=x;UIViewController *c=w.rootViewController;while(c.presentedViewController&&!c.presentedViewController.isBeingDismissed)c=c.presentedViewController;return c;}
static void carryShow(UIViewController *c){UIViewController *t=carryTop();if(!t.view.window||t.isBeingPresented){dispatch_after(dispatch_time(DISPATCH_TIME_NOW,300*NSEC_PER_MSEC),dispatch_get_main_queue(),^{carryShow(c);});return;}      // 刚点着文件开起来，画面还没出来
    if(c.popoverPresentationController){c.popoverPresentationController.sourceView=t.view;c.popoverPresentationController.sourceRect=CGRectMake(CGRectGetMidX(t.view.bounds),CGRectGetMidY(t.view.bounds),1,1);c.popoverPresentationController.permittedArrowDirections=UIPopoverArrowDirection(0);}[t presentViewController:c animated:YES completion:nil];}
#endif
// 问一句，picks 的最后一个是“算了”那种；回第几个
static void carryAsk(NSString *title,NSString *words,NSArray<NSString*> *picks,void(^then)(int)){
#if TARGET_OS_IPHONE
    UIAlertController *a=[UIAlertController alertControllerWithTitle:title message:words preferredStyle:UIAlertControllerStyleAlert];
    for(int i=0;i<(int)picks.count;i++)[a addAction:[UIAlertAction actionWithTitle:picks[i] style:picks.count>1&&i==(int)picks.count-1?UIAlertActionStyleCancel:UIAlertActionStyleDefault handler:^(UIAlertAction*){then(i);}]];carryShow(a);
#else
    NSAlert *a=[NSAlert new];a.messageText=title;a.informativeText=words?:@"";for(NSString *n in picks)[a addButtonWithTitle:n];void(^done)(NSModalResponse)=^(NSModalResponse r){then(int(r-NSAlertFirstButtonReturn));};
    if(NSWindow *w=NSApp.mainWindow?:NSApp.keyWindow)[a beginSheetModalForWindow:w completionHandler:done];else{[NSApp activateIgnoringOtherApps:YES];done([a runModal]);}
#endif
}
// 交到玩家手上：手机弹分享；电脑在访达里把它选中，拖进聊天就能发
static void carryHand(NSString *path,void(^then)(void)){NSURL *u=[NSURL fileURLWithPath:path];
#if TARGET_OS_IPHONE
    UIActivityViewController *c=[[UIActivityViewController alloc]initWithActivityItems:@[u] applicationActivities:nil];c.completionWithItemsHandler=^(UIActivityType,BOOL,NSArray*,NSError*){then();};carryShow(c);
#else
    [NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:@[u]];then();
#endif
}
#if TARGET_OS_IPHONE
@interface CarryPick:NSObject<UIDocumentPickerDelegate>@property(copy) void(^then)(NSURL *u);@end
static CarryPick *carryPick;                               // 系统不替我们留着它
@implementation CarryPick
-(void)documentPicker:(UIDocumentPickerViewController*)c didPickDocumentsAtURLs:(NSArray<NSURL*>*)L{void(^t)(NSURL*)=_then;carryPick=nil;t(L.firstObject);}
-(void)documentPickerWasCancelled:(UIDocumentPickerViewController*)c{void(^t)(NSURL*)=_then;carryPick=nil;t(nil);}
@end
// 签名里写的编号和应用自己的编号对不对得上。有的签名工具（拿别人证书签的）、LiveContainer 借壳跑，都对不上；对不上时系统的“原地打开”点了没反应，也不报错，抄一份进来的才行（2026-12-26 两位玩家碰到，模拟器上造出来过）。平常对得上，不抄，2.9 GB 不占两份
// 自签后编号对不上，文件窗口不认；这个原因是从 LiveContainer 项目得知的，代码是自己写的
static BOOL carryOdd(void){
    static BOOL odd;static dispatch_once_t once;dispatch_once(&once,^{CFTypeRef(*me)(CFAllocatorRef)=(CFTypeRef(*)(CFAllocatorRef))dlsym(RTLD_DEFAULT,"SecTaskCreateFromSelf");CFTypeRef(*ask)(CFTypeRef,CFStringRef,CFErrorRef*)=(CFTypeRef(*)(CFTypeRef,CFStringRef,CFErrorRef*))dlsym(RTLD_DEFAULT,"SecTaskCopyValueForEntitlement");
        if(!me||!ask)return;const CFTypeRef t=me(NULL);if(!t)return;id s=CFBridgingRelease(ask(t,CFSTR("application-identifier"),NULL));CFRelease(t);if(![s isKindOfClass:NSString.class])return;
        const NSRange dot=[s rangeOfString:@"."];odd=dot.location==NSNotFound||![[s substringFromIndex:dot.location+1] isEqual:NSBundle.mainBundle.bundleIdentifier];if(odd)fprintf(stderr,"[选文件] 签名编号 %s，应用编号 %s，对不上，改成抄一份进来\n",[s UTF8String],NSBundle.mainBundle.bundleIdentifier.UTF8String);});return odd;}
#endif
static void carryChoose(NSString *what,void(^then)(NSURL *u)){      // 选文件，选夹子也行，没选回 nil
#if TARGET_OS_IPHONE
    UIDocumentPickerViewController *c=[[UIDocumentPickerViewController alloc]initForOpeningContentTypes:@[UTTypeItem,UTTypeFolder] asCopy:carryOdd()];if(NSURL *d=[NSFileManager.defaultManager URLsForDirectory:NSDownloadsDirectory inDomains:NSUserDomainMask].firstObject)c.directoryURL=d;c.shouldShowFileExtensions=YES;
    carryPick=[CarryPick new];carryPick.then=then;c.delegate=carryPick;carryShow(c);
#else
    NSOpenPanel *p=[NSOpenPanel openPanel];p.message=what;p.canChooseFiles=YES;p.canChooseDirectories=YES;p.treatsFilePackagesAsDirectories=YES;p.directoryURL=[NSFileManager.defaultManager URLsForDirectory:NSDownloadsDirectory inDomains:NSUserDomainMask].firstObject;then([p runModal]==NSModalResponseOK?p.URL:nil);
#endif
}
// 要读玩家选来的东西：先跟系统要准许，在网盘里的等它取下来。在 carryLine 上叫
static bool carryRead(NSURL *u,void(^go)(const std::string &path)){
    const BOOL door=[u startAccessingSecurityScopedResource];__block bool got=false;[[[NSFileCoordinator alloc]initWithFilePresenter:nil] coordinateReadingItemAtURL:u options:0 error:nil byAccessor:^(NSURL *at){got=true;go(at.fileSystemRepresentation);}];if(door)[u stopAccessingSecurityScopedResource];return got;}
// ---------- 恢复 ----------
static void carryAgain(void){                              // 换上要重开：电脑自己重开；iPhone 不许自己重开，只能关掉，玩家再点一下
    box_state('Q');
#if !TARGET_OS_IPHONE
    NSTask *t=[NSTask new];t.executableURL=[NSURL fileURLWithPath:@"/bin/sh"];t.arguments=@[@"-c",@"while kill -0 $0 2>/dev/null;do sleep .1;done;open \"$1\"",@(getpid()).stringValue,NSBundle.mainBundle.bundlePath];[t launchAndReturnError:nil];
#endif
    _exit(0);}
static void carryBring(NSURL *u,void(^then)(NSString*)){
    dispatch_async(carryLine(),^{__block Carry::Bag b;b.no="打不开这个文件，请重新选一次。";carryRead(u,^(const std::string &p){Carry::Files F;b=Carry::peek(p,F);});
        dispatch_async(dispatch_get_main_queue(),^{if(!b.no.empty()){then(@(b.no.c_str()));return;}
            NSDateFormatter *f=[NSDateFormatter new];f.locale=[NSLocale localeWithLocaleIdentifier:@"zh_CN"];f.dateFormat=@"y 年 M 月 d 日 HH:mm";NSString *from=[@(b.from.c_str()) componentsSeparatedByString:@" "][0];
            carryAsk(@"恢复这份存档吗？",[NSString stringWithFormat:@"%@，第 %d 日，共 %d 格存档。\n%@ 在 %@ 上备份的。\n现在的存档会全部换掉，换之前会先替你备份一份。",carryHero(b),b.day,b.slots,[f stringFromDate:[NSDate dateWithTimeIntervalSince1970:b.when]],from],@[@"恢复",@"不恢复"],^(int k){if(k){then(nil);return;}
                dispatch_async(carryLine(),^{__block Carry::Bag r;r.no="打不开这个文件，请重新选一次。";carryRead(u,^(const std::string &p){r=Carry::restore(p,carryVoyage(),carryDir(),carryWho());});fprintf(stderr,"[备份] 恢复 %s：%s\n",Carry::leaf(u.fileSystemRepresentation).c_str(),r.no.empty()?"装好了，等重开":r.no.c_str());
                    dispatch_async(dispatch_get_main_queue(),^{if(!r.no.empty()){then(@(r.no.c_str()));return;}
                        carryAsk(@"存档装好了",TARGET_OS_IPHONE?@"要重新打开游戏才会换上。按下面的按钮关掉游戏，再点一次图标，进来以后从“载入存档”接着玩。":@"要重新打开游戏才会换上。进来以后从“载入存档”接着玩。",@[TARGET_OS_IPHONE?@"关掉游戏":@"重新打开"],^(int){carryAgain();});});});});});});}
void carry_restore(NSString *path,void(^then)(NSString*)){carryBring([NSURL fileURLWithPath:path],then);}
void carry_bags(void(^then)(NSArray<NSDictionary*>*)){dispatch_async(carryLine(),^{NSMutableArray *L=[NSMutableArray new];for(auto &b:Carry::bags(carryDir()))[L addObject:@{@"path":@(b.path.c_str()),@"when":[NSDate dateWithTimeIntervalSince1970:b.when],@"from":[@(b.from.c_str()) componentsSeparatedByString:@" "][0],@"slots":@(b.slots),@"hero":carryHero(b),@"day":@(b.day),@"before":@(b.path.find(Carry::BEFORE)!=std::string::npos)}];dispatch_async(dispatch_get_main_queue(),^{then(L);});});}
// ---------- 捏船的图：挑一张、交一张 ----------
#if TARGET_OS_IPHONE
@interface CarryPhoto:NSObject<PHPickerViewControllerDelegate>@property(copy) void(^then)(NSString *path);@end
static CarryPhoto *carryPhoto_;
@implementation CarryPhoto
-(void)picker:(PHPickerViewController*)c didFinishPicking:(NSArray<PHPickerResult*>*)R{void(^t)(NSString*)=_then;carryPhoto_=nil;[c dismissViewControllerAnimated:YES completion:nil];NSItemProvider *p=R.firstObject.itemProvider;if(!p){t(nil);return;}
    [p loadDataRepresentationForTypeIdentifier:@"public.image" completionHandler:^(NSData *d,NSError*){NSString *f=[NSTemporaryDirectory() stringByAppendingPathComponent:@"收来的图"];const BOOL ok=[d writeToFile:f atomically:YES];dispatch_async(dispatch_get_main_queue(),^{t(ok?f:@"");});}];}      // 空字：挑了，可是取不出来
@end
#endif
static void carryPhoto(void(^then)(NSString *path)){
#if TARGET_OS_IPHONE
    PHPickerConfiguration *c=[PHPickerConfiguration new];c.filter=PHPickerFilter.imagesFilter;PHPickerViewController *v=[[PHPickerViewController alloc]initWithConfiguration:c];carryPhoto_=[CarryPhoto new];carryPhoto_.then=then;v.delegate=carryPhoto_;v.modalPresentationStyle=UIModalPresentationFullScreen;carryShow(v);      // 整屏出：卡片能往下划掉，划掉的那种不回话，页面会一直等
#else
    carryChoose(@"选一张图",^(NSURL *u){if(!u){then(nil);return;}dispatch_async(carryLine(),^{__block NSString *f=@"";carryRead(u,^(const std::string &p){NSString *to=[NSTemporaryDirectory() stringByAppendingPathComponent:@"收来的图"];[NSFileManager.defaultManager removeItemAtPath:to error:nil];if([NSFileManager.defaultManager copyItemAtPath:@(p.c_str()) toPath:to error:nil])f=to;});dispatch_async(dispatch_get_main_queue(),^{then(f);});});});
#endif
}
static void carryGive(NSString *path,void(^then)(NSString*)){
#if TARGET_OS_IPHONE
    carryHand(path,^{then(nil);});
#else
    // 电脑上存进“图片”，在访达里替他选中；同名的往后排号
    NSFileManager *m=NSFileManager.defaultManager;NSString *d=[carryUser(NSPicturesDirectory) stringByAppendingPathComponent:@"小航海时代"],*n=path.lastPathComponent.stringByDeletingPathExtension;[m createDirectoryAtPath:d withIntermediateDirectories:YES attributes:nil error:nil];NSString *to=nil;for(int i=1;i<1000;i++){to=[d stringByAppendingPathComponent:i>1?[NSString stringWithFormat:@"%@ %d.jpg",n,i]:[n stringByAppendingString:@".jpg"]];if(![m fileExistsAtPath:to])break;}
    if(![m copyItemAtPath:path toPath:to error:nil]){then(@"图存不进“图片”夹子");return;}carryHand(to,^{then(@"存在“图片”里的 小航海时代 夹子");});
#endif
}
// 标题出来以后叫：上回没正常退出就问一次。box 只答一次“是”，不会问第二回
static void carryCrash(void){if(box::crashed())carryAsk(@"上回游戏没有正常退出",@"要不要把日志发给我们？好查是哪里坏了。",@[@"发日志",@"不用了"],^(int k){if(!k)carry_do(CARRY_LOGS,^(NSString *w){if(w)carryAsk(carryApp(),w,@[@"知道了"],^(int){});});});}
static void carryDoor(int pack){NSString *v=NSBundle.mainBundle.infoDictionary[@"HailuVersion"]?:@"工作区里直接跑的";core_door((void*)carry_do,(void*)carry_bags,(void*)carry_restore,(void*)carry_can,[NSString stringWithFormat:@"%@　资源包 第 %d 版",v,pack].UTF8String);core_fresh((void*)fresh_get,(void*)fresh_open,freshWho);core_photos((void*)carryPhoto,(void*)carryGive);}      // 交给“存档和日志”那一页，不交就不出那一页
bool carry_can(int what){return what!=CARRY_FOLDER||!TARGET_OS_IPHONE;}
void carry_do(int what,void(^then)(NSString*)){
    if(what==CARRY_BACKUP){[NSNotificationCenter.defaultCenter postNotificationName:@"备份前存盘" object:nil];      // 海上的先记下来，听的人在 encounter.inc
        dispatch_async(carryLine(),^{const auto b=Carry::pack(carryVoyage(),carryDir(),carryWho(),true);dispatch_async(dispatch_get_main_queue(),^{if(!b.no.empty()){then(@(b.no.c_str()));return;}NSString *w=[NSString stringWithFormat:@"备份好了，在%@。",carryPlace()];carryHand(@(b.path.c_str()),^{then(w);});});});}
    else if(what==CARRY_RESTORE)carryChoose(@"选一份存档备份",^(NSURL *u){if(u)carryBring(u,then);else then(nil);});
    else if(what==CARRY_LOGS){
        box::crashed();      // 已经在发了，“上回没正常退出”那一问就不用再问
        dispatch_async(carryLine(),^{Carry::Files F;for(auto &p:box::pages())F.push_back({p.name,p.text});NSString *d=[NSTemporaryDirectory() stringByAppendingPathComponent:@"日志"];[NSFileManager.defaultManager removeItemAtPath:d error:nil];const auto b=Carry::logs(F,d.fileSystemRepresentation);      // 只有日志，不问要不要带存档：玩家不知道该选哪个。真要存档，再请 TA 从“备份存档”发
            dispatch_async(dispatch_get_main_queue(),^{if(!b.no.empty()){then(@(b.no.c_str()));return;}carryHand(@(b.path.c_str()),^{then(TARGET_OS_IPHONE?nil:@"日志装好了，已经在访达里替你选中，把它发给我们就行。");});});});}
    else if(what==CARRY_FOLDER){
#if !TARGET_OS_IPHONE
        const std::string d=carryDir();Carry::make(d);[NSWorkspace.sharedWorkspace openURL:[NSURL fileURLWithPath:@(d.c_str())]];
#endif
        then(nil);}
}
