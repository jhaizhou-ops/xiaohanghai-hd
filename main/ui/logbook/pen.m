// 写字用系统自己的输入框：盖在画面里要改的那一栏上，字体、字号、墨色照画面来，候选词、粘贴、听写都由系统管。
// 没有窗口时（自动测试）写进去的字取环境变量 DM_KBD。
#import "../../app/view.h"
#import <CoreText/CoreText.h>
#import <QuartzCore/QuartzCore.h>
#include "bridge.h"
static __weak id host;void lb_pen_desk(void *view){host=(__bridge id)view;}      // 海面上写大本营的名字：盖在海面那块上；NULL 回到城里
static LBPen at;static _Atomic int said;static NSString *(*tidy)(NSString*,int);static NSString *plain;
extern void *front_metal_layer(void),*front_glass_layer(void);extern _Atomic int lbGlass;      // 海上翻开的页画在另一块透明的画面上，城里那块这时藏着：输入框得跟着眼下这块，不然写的字看不见（2026-12-28）
static id pane(void){void *g=atomic_load(&lbGlass)?front_glass_layer():NULL;return ((__bridge CALayer*)(g?:front_metal_layer())).delegate;}
static int windowed(void){return host||front_metal_layer()!=NULL;}
int lb_pen_said(void){return atomic_exchange(&said,0);}
#if !TARGET_OS_IPHONE
static NSTextField *box;
static NSView *desk(void){if(host)return host;NSView *v=pane();return [v isKindOfClass:NSView.class]&&v.window?v:nil;}
static void place(void){                                   // 画布坐标 → 窗口坐标，画布正好铺满窗口
    if(!box)return;NSSize b=box.superview.bounds.size;CGFloat s=b.width/at.wide;
    box.font=CFBridgingRelease(CTFontCreateCopyWithAttributes((CTFontRef)at.font,at.size*s,NULL,NULL));
    CGFloat h=ceil(box.intrinsicContentSize.height),top=at.y*s-box.firstBaselineOffsetFromTop;   // 与画面上的字同一条基线
    box.frame=NSMakeRect(at.x*s-2,b.height-top-h,at.w*s+4,h);   // 系统输入框左右各留两点
}
static NSTextView *editor(void){return (NSTextView*)box.currentEditor;}
static void clean(void){                                   // 拼音还没选定时不动它；定了再滤字、截长
    NSTextView *e=editor();if(e.hasMarkedText)return;NSString *s=box.stringValue,*t=tidy(s,at.max);if([s isEqualToString:t])return;
    NSUInteger tail=s.length-MIN(s.length,e.selectedRange.location);box.stringValue=t;e.selectedRange=NSMakeRange(t.length-MIN(t.length,tail),0);
}
@interface LBPenEar:NSObject<NSTextFieldDelegate>@end
@implementation LBPenEar
-(void)controlTextDidChange:(NSNotification*)n{clean();}
-(BOOL)control:(NSControl*)c textView:(NSTextView*)v doCommandBySelector:(SEL)s{
    int k=s==@selector(insertNewline:)?PEN_DONE:s==@selector(cancelOperation:)?PEN_QUIT:s==@selector(insertTab:)?PEN_NEXT:s==@selector(insertBacktab:)?PEN_BACK:0;
    if(k)atomic_store(&said,k);return k!=0;
}
@end
void lb_pen_open(const LBPen *p,NSString *text,NSString *hint,unsigned rgb,NSString *(*fit)(NSString*,int)){
    NSColor *ink=[NSColor colorWithSRGBRed:(rgb>>16&255)/255. green:(rgb>>8&255)/255. blue:(rgb&255)/255. alpha:1];LBPen q=*p;CFRetain(q.font);atomic_store(&said,0);
    if(!windowed()){at=q;tidy=fit;plain=text;return;}
    dispatch_sync(dispatch_get_main_queue(),^{
        static LBPenEar *ear;NSView *v=desk();NSWindow *w=v.window;if(!w)return;at=q;tidy=fit;
        if(!ear)ear=[LBPenEar new];static __weak id heard[2];id had=heard[0],too=heard[1];if(v!=had&&v!=too){heard[had?1:0]=v;[NSNotificationCenter.defaultCenter addObserverForName:NSViewFrameDidChangeNotification object:v queue:nil usingBlock:^(NSNotification *n){place();}];v.postsFrameChangedNotifications=YES;}
        if(!box){box=[NSTextField textFieldWithString:@""];box.bordered=NO;box.bezeled=NO;box.drawsBackground=NO;box.focusRingType=NSFocusRingTypeNone;box.usesSingleLineMode=YES;box.cell.scrollable=YES;box.cell.wraps=NO;box.delegate=ear;[v addSubview:box];}
        else{[editor() unmarkText];[w makeFirstResponder:nil];}
        box.stringValue=text;box.textColor=ink;box.alignment=q.center?NSTextAlignmentCenter:NSTextAlignmentLeft;place();
        box.placeholderAttributedString=[[NSAttributedString alloc]initWithString:hint attributes:@{NSFontAttributeName:box.font,NSForegroundColorAttributeName:[ink colorWithAlphaComponent:.35]}];
        [w makeFirstResponder:box];NSTextView *e=editor();e.insertionPointColor=ink;e.markedTextAttributes=@{NSForegroundColorAttributeName:ink,NSUnderlineStyleAttributeName:@(NSUnderlineStyleSingle)};   // 没选定的拼音只加下划线
        e.selectedRange=NSMakeRange(text.length,0);
    });
}
NSString *lb_pen_text(int finish){                         // finish：要收笔了，没选定的拼音丢掉
    if(!windowed()){const char *s=getenv("DM_KBD");return s&&*s?tidy(@(s),at.max):plain;}
    __block NSString *s=@"";dispatch_sync(dispatch_get_main_queue(),^{
        NSTextView *e=editor();if(!e.hasMarkedText)s=tidy(box.stringValue,at.max);
        else if(finish){[e insertText:@"" replacementRange:e.markedRange];[e.inputContext discardMarkedText];s=tidy(box.stringValue,at.max);}
        else s=nil;
    });return s;
}
void lb_pen_close(void){if(windowed())dispatch_sync(dispatch_get_main_queue(),^{NSWindow *w=box.window;[w makeFirstResponder:box.superview];[box removeFromSuperview];box=nil;});}
#else
@interface LBPenEar:NSObject<UITextFieldDelegate>@end
static UITextField *box;static LBPenEar *ear;static BOOL kbUp,front=YES;      // 键盘正弹着；人在这个游戏里（切出去也会收键盘，那不算写好）
static UIView *desk(void){if(host)return host;UIView *v=pane();return [v isKindOfClass:UIView.class]&&v.window?v:nil;}
static void place(void){                                   // 画布坐标 → 屏幕坐标，画布正好铺满
    if(!box)return;const CGFloat s=box.superview.bounds.size.width/at.wide;box.font=CFBridgingRelease(CTFontCreateCopyWithAttributes((CTFontRef)at.font,at.size*s,NULL,NULL));
    const CGFloat h=ceil(box.font.lineHeight);box.frame=CGRectMake(at.x*s,at.y*s-box.font.ascender,at.w*s,h);
}
static void clean(void){                                   // 拼音还没选定时不动它；定了再滤字、截长
    if(box.markedTextRange)return;NSString *s=box.text,*t=tidy(s,at.max);if([s isEqualToString:t])return;
    const NSInteger tail=[box offsetFromPosition:box.selectedTextRange.start toPosition:box.endOfDocument];box.text=t;UITextPosition *q=[box positionFromPosition:box.endOfDocument offset:-MIN(tail,(NSInteger)t.length)];if(q)box.selectedTextRange=[box textRangeFromPosition:q toPosition:q];
}
@implementation LBPenEar
#ifdef __ANDROID__
// 打字途中不往输入框里写回：一写回，输入法就断开重连，正在打的字全丢，连着敲只进得去头一个；不标拼音的输入法连拼音都打不成（2026-12-30 内测 某位玩家）。
// 带着半角字母的多半是没打完的拼音，不动，收笔时 lb_pen_text 再滤字、截长；没有字母又要滤、要截的，停手一会儿再改
-(void)changed{[NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(settle) object:nil];[self performSelector:@selector(settle) withObject:nil afterDelay:.6];}
-(void)settle{if(box&&[box.text rangeOfCharacterFromSet:[NSCharacterSet characterSetWithRange:NSMakeRange(0x20,0x5f)]].location==NSNotFound)clean();}
#else
-(void)changed{clean();}
#endif
-(BOOL)textFieldShouldReturn:(UITextField*)f{atomic_store(&said,PEN_DONE);return NO;}
-(void)folded{if(box&&front&&!kbUp)atomic_store(&said,PEN_HIDE);}-(void)leave{front=NO;}-(void)come{front=YES;}
-(void)keys:(NSNotification*)n{                             // 键盘挡住要写的那一栏就把整个画面往上推，收了再放回来
    UIView *v=box.superview,*whole=v.window.rootViewController.view;if(!whole)return;const CGRect k=[n.userInfo[UIKeyboardFrameEndUserInfoKey] CGRectValue];
    const CGFloat low=CGRectGetMaxY([v convertRect:box.frame toView:whole])+22,up=k.origin.y<whole.window.bounds.size.height?MAX(0,low-k.origin.y):0;
    const BOOL was=kbUp;kbUp=k.origin.y<whole.window.bounds.size.height-80;if(kbUp)[NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(folded) object:nil];else if(was)[self performSelector:@selector(folded) withObject:nil afterDelay:.35];      // 接着实体键盘时底下只剩窄窄一条，不算弹着
    [UIView animateWithDuration:[n.userInfo[UIKeyboardAnimationDurationUserInfoKey] doubleValue] animations:^{whole.transform=CGAffineTransformMakeTranslation(0,-up);}];
}
@end
void lb_pen_open(const LBPen *p,NSString *text,NSString *hint,unsigned rgb,NSString *(*fit)(NSString*,int)){
    LBPen q=*p;CFRetain(q.font);atomic_store(&said,0);if(!windowed()){at=q;tidy=fit;plain=text;return;}
    dispatch_sync(dispatch_get_main_queue(),^{
        UIView *v=desk();if(!v)return;at=q;tidy=fit;UIColor *ink=[UIColor colorWithSRGBRed:(rgb>>16&255)/255. green:(rgb>>8&255)/255. blue:(rgb&255)/255. alpha:1];
        if(!ear){ear=[LBPenEar new];[NSNotificationCenter.defaultCenter addObserver:ear selector:@selector(keys:) name:UIKeyboardWillChangeFrameNotification object:nil];[NSNotificationCenter.defaultCenter addObserver:ear selector:@selector(leave) name:UIApplicationWillResignActiveNotification object:nil];[NSNotificationCenter.defaultCenter addObserver:ear selector:@selector(come) name:UIApplicationDidBecomeActiveNotification object:nil];}
        if(!box){box=[UITextField new];box.borderStyle=UITextBorderStyleNone;box.delegate=ear;box.returnKeyType=UIReturnKeyDone;box.autocorrectionType=UITextAutocorrectionTypeNo;[box addTarget:ear action:@selector(changed) forControlEvents:UIControlEventEditingChanged];[v addSubview:box];}
        else [box unmarkText];
        box.text=text;box.textColor=box.tintColor=ink;box.textAlignment=q.center?NSTextAlignmentCenter:NSTextAlignmentLeft;place();
        box.attributedPlaceholder=[[NSAttributedString alloc]initWithString:hint attributes:@{NSFontAttributeName:box.font,NSForegroundColorAttributeName:[ink colorWithAlphaComponent:.35]}];[box becomeFirstResponder];
    });
}
NSString *lb_pen_text(int finish){                         // finish：要收笔了，没选定的拼音丢掉
    if(!windowed()){const char *s=getenv("DM_KBD");return s&&*s?tidy(@(s),at.max):plain;}
    __block NSString *s=@"";dispatch_sync(dispatch_get_main_queue(),^{
        if(box.markedTextRange){if(!finish){s=nil;return;}[box replaceRange:box.markedTextRange withText:@""];}s=tidy(box.text,at.max);
    });return s;
}
void lb_pen_close(void){if(windowed())dispatch_sync(dispatch_get_main_queue(),^{UIView *v=box.superview;[box resignFirstResponder];[box removeFromSuperview];box=nil;[v.window makeFirstResponder:v];});}
#endif
